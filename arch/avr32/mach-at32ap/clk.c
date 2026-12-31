// SPDX-License-Identifier: GPL-2.0-only
/*
 * Clocks of the power manager (PM) of the AT32AP7000
 *
 * The PLLs and the dividers of the buses are left as the boot loader has set
 * them, only the clocks of the modules get switched on and off.
 *
 * Based on the clock code of the previous AVR32 port:
 * Copyright (C) 2005-2006 Atmel Corporation
 */
#include <linux/bitfield.h>
#include <linux/clk-provider.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/of_address.h>
#include <linux/slab.h>
#include <linux/spinlock.h>

#include <dt-bindings/clock/at32ap7000.h>

#define PM_MCCTRL		0x0000
#define  PM_MCCTRL_PLLSEL	BIT(1)
#define PM_CKSEL		0x0004
#define  PM_CKSEL_SEL		GENMASK(2, 0)
#define  PM_CKSEL_DIV		BIT(7)
#define PM_HSB_MASK		0x000c
#define PM_PBA_MASK		0x0010
#define PM_PBB_MASK		0x0014
#define PM_PLL0			0x0020
#define PM_PLL1			0x0024
#define  PM_PLL_OSC		BIT(1)
#define  PM_PLL_DIV		GENMASK(15, 8)
#define  PM_PLL_MUL		GENMASK(23, 16)

struct at32_clk {
	struct clk_hw	hw;
	void __iomem	*reg;
	unsigned int	shift;
};

#define to_at32_clk(_hw)	container_of(_hw, struct at32_clk, hw)

struct at32_gate {
	unsigned int	id;
	const char	*name;
	unsigned long	flags;
};

static DEFINE_SPINLOCK(pm_lock);

static unsigned long at32_pll_recalc_rate(struct clk_hw *hw,
					  unsigned long parent_rate)
{
	u32 control = __raw_readl(to_at32_clk(hw)->reg);
	unsigned long div = FIELD_GET(PM_PLL_DIV, control) + 1;
	unsigned long mul = FIELD_GET(PM_PLL_MUL, control) + 1;

	return DIV_ROUND_CLOSEST(parent_rate, div) * mul;
}

static const struct clk_ops at32_pll_ops = {
	.recalc_rate	= at32_pll_recalc_rate,
};

static unsigned long at32_bus_recalc_rate(struct clk_hw *hw,
					  unsigned long parent_rate)
{
	struct at32_clk *clk = to_at32_clk(hw);
	u32 cksel = __raw_readl(clk->reg) >> clk->shift;

	if (cksel & PM_CKSEL_DIV)
		parent_rate >>= FIELD_GET(PM_CKSEL_SEL, cksel) + 1;

	return parent_rate;
}

static const struct clk_ops at32_bus_ops = {
	.recalc_rate	= at32_bus_recalc_rate,
};

/*
 * The clocks that are needed for the CPU to run, and the one of the PDC, which
 * does not belong to a single device.
 */
static const struct at32_gate at32_gates[] __initconst = {
	{ AT32_CLK_EBI,		"ebi",		CLK_IS_CRITICAL },
	{ AT32_CLK_PBA_BRIDGE,	"pba_bridge",	CLK_IS_CRITICAL },
	{ AT32_CLK_PBB_BRIDGE,	"pbb_bridge",	CLK_IS_CRITICAL },
	{ AT32_CLK_HRAMC,	"hramc",	CLK_IS_CRITICAL },
	{ AT32_CLK_PDC_HCLK,	"pdc_hclk",	CLK_IS_CRITICAL },
	{ AT32_CLK_USBA_HCLK,	"usba_hclk" },
	{ AT32_CLK_LCDC_HCLK,	"lcdc_hclk" },
	{ AT32_CLK_MACB0_HCLK,	"macb0_hclk" },
	{ AT32_CLK_MACB1_HCLK,	"macb1_hclk" },
	{ AT32_CLK_DMAC,	"dmac" },

	{ AT32_CLK_SPI0,	"spi0" },
	{ AT32_CLK_SPI1,	"spi1" },
	{ AT32_CLK_TWI,		"twi" },
	{ AT32_CLK_USART0,	"usart0" },
	{ AT32_CLK_USART1,	"usart1" },
	{ AT32_CLK_USART2,	"usart2" },
	{ AT32_CLK_USART3,	"usart3" },
	{ AT32_CLK_SSC0,	"ssc0" },
	{ AT32_CLK_SSC1,	"ssc1" },
	{ AT32_CLK_SSC2,	"ssc2" },
	{ AT32_CLK_PIOA,	"pioa" },
	{ AT32_CLK_PIOB,	"piob" },
	{ AT32_CLK_PIOC,	"pioc" },
	{ AT32_CLK_PIOD,	"piod" },
	{ AT32_CLK_PIOE,	"pioe" },
	{ AT32_CLK_PSIF,	"psif" },
	{ AT32_CLK_PDC_PCLK,	"pdc_pclk",	CLK_IS_CRITICAL },

	{ AT32_CLK_PM,		"pm",		CLK_IS_CRITICAL },
	{ AT32_CLK_INTC,	"intc",		CLK_IS_CRITICAL },
	{ AT32_CLK_HMATRIX,	"hmatrix",	CLK_IS_CRITICAL },
	{ AT32_CLK_TCB0,	"tcb0" },
	{ AT32_CLK_TCB1,	"tcb1" },
	{ AT32_CLK_PWM,		"pwm" },
	{ AT32_CLK_MACB0_PCLK,	"macb0_pclk" },
	{ AT32_CLK_MACB1_PCLK,	"macb1_pclk" },
	{ AT32_CLK_ABDAC,	"abdac" },
	{ AT32_CLK_MCI,		"mci" },
	{ AT32_CLK_AC97C,	"ac97c" },
	{ AT32_CLK_USBA_PCLK,	"usba_pclk" },
	{ AT32_CLK_SMC,		"smc",		CLK_IS_CRITICAL },
	{ AT32_CLK_SDRAMC,	"sdramc",	CLK_IS_CRITICAL },
};

static struct clk_hw * __init at32_clk_register(const char *name,
						const char *parent,
						const struct clk_ops *ops,
						void __iomem *reg,
						unsigned int shift)
{
	struct clk_init_data init = {
		.name		= name,
		.ops		= ops,
		.parent_names	= &parent,
		.num_parents	= 1,
	};
	struct at32_clk *clk;
	int ret;

	clk = kzalloc(sizeof(*clk), GFP_KERNEL);
	if (!clk)
		return ERR_PTR(-ENOMEM);

	clk->reg = reg;
	clk->shift = shift;
	clk->hw.init = &init;

	ret = clk_hw_register(NULL, &clk->hw);
	if (ret) {
		kfree(clk);
		return ERR_PTR(ret);
	}
	return &clk->hw;
}

/* clocks: the 32 kHz oscillator, oscillator 0 and oscillator 1 */
static void __init at32ap7000_pm_init(struct device_node *np)
{
	struct clk_hw_onecell_data *data;
	const char *osc0, *osc1, *main_clk;
	void __iomem *regs;
	struct clk_hw *hw;
	unsigned int i;
	u32 val;

	regs = of_iomap(np, 0);
	osc0 = of_clk_get_parent_name(np, 1);
	osc1 = of_clk_get_parent_name(np, 2);
	if (!regs || !osc0 || !osc1)
		panic("%pOF: no registers or oscillators\n", np);

	data = kzalloc(struct_size(data, hws, AT32_CLK_NR), GFP_KERNEL);
	if (!data)
		panic("%pOF: out of memory\n", np);

	data->num = AT32_CLK_NR;
	for (i = 0; i < AT32_CLK_NR; i++)
		data->hws[i] = ERR_PTR(-ENOENT);

	val = __raw_readl(regs + PM_PLL0);
	data->hws[AT32_CLK_PLL0] =
		at32_clk_register("pll0", val & PM_PLL_OSC ? osc1 : osc0,
				  &at32_pll_ops, regs + PM_PLL0, 0);
	val = __raw_readl(regs + PM_PLL1);
	data->hws[AT32_CLK_PLL1] =
		at32_clk_register("pll1", val & PM_PLL_OSC ? osc1 : osc0,
				  &at32_pll_ops, regs + PM_PLL1, 0);

	/* the synchronous clocks are all derived from the main clock */
	val = __raw_readl(regs + PM_MCCTRL);
	main_clk = val & PM_MCCTRL_PLLSEL ? "pll0" : osc0;
	data->hws[AT32_CLK_CPU] = at32_clk_register("cpu", main_clk,
						    &at32_bus_ops,
						    regs + PM_CKSEL, 0);
	data->hws[AT32_CLK_HSB] = at32_clk_register("hsb", main_clk,
						    &at32_bus_ops,
						    regs + PM_CKSEL, 8);
	data->hws[AT32_CLK_PBA] = at32_clk_register("pba", main_clk,
						    &at32_bus_ops,
						    regs + PM_CKSEL, 16);
	data->hws[AT32_CLK_PBB] = at32_clk_register("pbb", main_clk,
						    &at32_bus_ops,
						    regs + PM_CKSEL, 24);

	for (i = 0; i < ARRAY_SIZE(at32_gates); i++) {
		const struct at32_gate *gate = &at32_gates[i];
		static const struct {
			const char *parent;
			unsigned int reg;
		} buses[] __initconst = {
			[AT32_CLK_HSB_GATE(0) / 32] = { "hsb", PM_HSB_MASK },
			[AT32_CLK_PBA_GATE(0) / 32] = { "pba", PM_PBA_MASK },
			[AT32_CLK_PBB_GATE(0) / 32] = { "pbb", PM_PBB_MASK },
		};
		unsigned int bus = gate->id / 32;

		hw = clk_hw_register_gate(NULL, gate->name, buses[bus].parent,
					  gate->flags, regs + buses[bus].reg,
					  gate->id % 32, CLK_GATE_BIG_ENDIAN,
					  &pm_lock);
		if (IS_ERR(hw))
			pr_err("%pOF: failed to register clock %s\n", np,
			       gate->name);
		data->hws[gate->id] = hw;
	}

	if (of_clk_add_hw_provider(np, of_clk_hw_onecell_get, data))
		pr_err("%pOF: failed to add the clock provider\n", np);
}
CLK_OF_DECLARE(at32ap7000_pm, "atmel,at32ap7000-pm", at32ap7000_pm_init);
