// SPDX-License-Identifier: GPL-2.0
/*
 * PC Card Controller driver for the Hitachi HD6446x series of Intelligent
 * Peripheral Controllers.
 *
 * Copyright (c) 2023 - 2024 Artur Rojek <contact@artur-rojek.eu>
 */

#include <linux/clk.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <pcmcia/hd6446x_pcc.h>
#include <pcmcia/ss.h>
#include <asm/hd64461.h>

#include "mach-common/mach/hp6xx.h"

#define	HD6446X_PCC_ISR				0x00
#define	HD6446X_PCC_GCR				0x02
#define	HD6446X_PCC_CSCR			0x04
#define	HD6446X_PCC_CSCIER			0x06
#define	HD6446X_PCC_SCR				0x08

#define	HD6446X_PCC_ISR_CD			(BIT(2) | BIT(3))
#define	HD6446X_PCC_ISR_VS1			BIT(4)
#define	HD6446X_PCC_ISR_VS2			BIT(5)
#define	HD6446X_PCC_ISR_MWP			BIT(6)
#define	HD6446X_PCC_ISR_READY			BIT(7)

#define	HD6446X_PCC_GCR_PMMOD			BIT(3)
#define	HD6446X_PCC_GCR_VCC0			BIT(4)
#define	HD6446X_PCC_GCR_PCCT			BIT(5)
#define	HD6446X_PCC_GCR_PCCR			BIT(6)
#define	HD6446X_PCC_GCR_DRV			BIT(7)

#define HD6446X_PCC_CSCR_BD			BIT(0)
#define HD6446X_PCC_CSCR_BW			BIT(1)
#define HD6446X_PCC_CSCR_RC			BIT(2)
#define HD6446X_PCC_CSCR_CDC			BIT(3)
#define HD6446X_PCC_CSCR_SC			BIT(4)
#define HD6446X_PCC_CSCR_IREQ			BIT(5)
#define HD6446X_PCC_CSCR_SCDI			BIT(7)

#define	HD6446X_PCC_CSCIER_BDE			BIT(0)
#define	HD6446X_PCC_CSCIER_BWE			BIT(1)
#define	HD6446X_PCC_CSCIER_RE			BIT(2)
#define	HD6446X_PCC_CSCIER_CDE			BIT(3)
#define	HD6446X_PCC_CSCIER_SCE			BIT(4)
#define	HD6446X_PCC_CSCIER_IREQE_FALLING	BIT(6)

#define	HD6446X_PCC_SCR_VCC1			BIT(1)

#define	HD6446X_PCC_WINDOW			0x1000000 /* 16 MiB */

struct hd6446x_pcc {
	const struct hd6446x_pcc_plat_data *pdata;
	void __iomem *reg;
	void __iomem *base;
	struct clk *clk;
	struct pcmcia_socket socket;
	struct socket_state_t state;
	bool memory_card;
};

static int hd64461_pcmcia_socket_set_voltage(struct hd6446x_pcc *pcc, int Vcc)
{
	int gcr, scr, stbcr;

	gcr = readb(pcc->reg + HD6446X_PCC_GCR);
	scr = readb(pcc->reg + HD6446X_PCC_SCR);

	switch (Vcc) {
	case 0:
		gcr |= HD6446X_PCC_GCR_VCC0;
		scr |= HD6446X_PCC_SCR_VCC1;
		break;
	case 33:
		gcr |= HD6446X_PCC_GCR_VCC0;
		scr &= ~HD6446X_PCC_SCR_VCC1;
		break;
	case 50:
		gcr &= ~HD6446X_PCC_GCR_VCC0;
		scr &= ~HD6446X_PCC_SCR_VCC1;
		break;
	default:
		printk("Unsupported voltage: %d\n", Vcc);
		return -EINVAL;
	}

	writeb(gcr, pcc->reg + HD6446X_PCC_GCR);
	writeb(scr, pcc->reg + HD6446X_PCC_SCR);

	if (Vcc > 0)
		clk_enable(pcc->clk);
	else
		clk_disable(pcc->clk);

	return 0;
}

static int hd64461_pcmcia_socket_init(struct pcmcia_socket *sock)
{
	struct hd6446x_pcc *pcc = sock->driver_data;
	int reg;

	printk("socket_init\n");

	(void)hd64461_pcmcia_socket_set_voltage(pcc, 0);

	reg = readb(HD64461_GPADR);
	reg &= ~HD64461_GPADR_PCMCIA0;
	writeb(reg, HD64461_GPADR);

	return 0;
}

static int hd64461_pcmcia_socket_get_status(struct pcmcia_socket *sock,
					    unsigned int *value)
{
	struct hd6446x_pcc *pcc = sock->driver_data;
	unsigned int status = 0;
	int reg;

	printk("get_status\n");

	reg = readb(pcc->reg + HD6446X_PCC_ISR);

	if (reg & HD6446X_PCC_ISR_CD)
		goto end; /* No card detected. */
	status |= SS_DETECT;

	if (pcc->memory_card) {
		if (reg & HD6446X_PCC_ISR_READY)
			status |= SS_READY;

		if (reg & HD6446X_PCC_ISR_MWP)
			status |= SS_WRPROT;
	} else
		status |= SS_STSCHG;

	if (!(reg & HD6446X_PCC_ISR_VS1)) {
		status |= SS_3VCARD;
		printk("3v3 card\n");
	}

	if (!(reg & HD6446X_PCC_ISR_VS2)) {
		status |= SS_XVCARD;
		printk("X.Xv card\n");
	}

	if (pcc->state.Vcc || pcc->state.Vpp)
		status |= SS_POWERON;

end:
	*value = status;

	return 0;
}

static int hd64461_pcmcia_socket_configure(struct pcmcia_socket *sock,
					   struct socket_state_t *state)
{
	struct hd6446x_pcc *pcc = sock->driver_data;
	int reg = 0;

	writeb(0x0, pcc->reg + HD6446X_PCC_CSCIER);

	if (state->Vcc != pcc->state.Vcc || state->Vpp != pcc->state.Vpp)
		if (hd64461_pcmcia_socket_set_voltage(pcc, state->Vcc)) {
			return -EINVAL;
		}

	reg = HD6446X_PCC_CSCIER_IREQE_FALLING;

	if (state->csc_mask & SS_DETECT)
		reg |= HD6446X_PCC_CSCIER_CDE;
	if (state->csc_mask & SS_READY)
		reg |= HD6446X_PCC_CSCIER_RE;
	if (state->csc_mask & SS_BATDEAD)
		reg |= HD6446X_PCC_CSCIER_BDE;
	if (state->csc_mask & SS_BATWARN)
		reg |= HD6446X_PCC_CSCIER_BWE;
	if (state->csc_mask & SS_STSCHG)
		reg |= HD6446X_PCC_CSCIER_SCE;

	writeb(reg, pcc->reg + HD6446X_PCC_CSCIER);

	reg = readb(pcc->reg + HD6446X_PCC_GCR) & ~(HD6446X_PCC_GCR_PCCT |
						    HD6446X_PCC_GCR_PCCR |
						    HD6446X_PCC_GCR_DRV);

	pcc->memory_card = !(state->flags & SS_IOCARD);
	if (!pcc->memory_card)
		reg |= HD6446X_PCC_GCR_PCCT;
	if (state->flags & SS_RESET)
		reg |= HD6446X_PCC_GCR_PCCR;
	if (state->flags & SS_OUTPUT_ENA)
		reg |= HD6446X_PCC_GCR_DRV;

	writeb(reg, pcc->reg + HD6446X_PCC_GCR);

	pcc->state = *state;

	return 0;
}

static int hd6446x_pcc_set_io_map(struct pcmcia_socket *socket,
				  struct pccard_io_map *io)
{
	/* We use a static map. */
	printk("hd6446x_pcc_set_io_map\n");
	return 0;
}

static int hd64461_pcmcia_socket_set_mem_map(struct pcmcia_socket *sock,
					     struct pccard_mem_map *map)
{
	struct hd6446x_pcc *pcc = sock->driver_data;

	if (map->map >= MAX_WIN)
		return -EINVAL;

	map->static_start = (uintptr_t)pcc->base + map->card_start;

	if (!(map->flags & MAP_ATTRIB))
		map->static_start += HD6446X_PCC_WINDOW;

	return 0;
}

static struct pccard_operations hd64461_pcmcia_socket_ops = {
	.init = hd64461_pcmcia_socket_init,
	.get_status = hd64461_pcmcia_socket_get_status,
	.set_socket = hd64461_pcmcia_socket_configure,
	.set_io_map = hd6446x_pcc_set_io_map,
	.set_mem_map = hd64461_pcmcia_socket_set_mem_map,
};

static irqreturn_t hd64461_pcmcia_socket_irq(int irq, void *data)
{
	struct hd6446x_pcc *pcc = data;
	int reg = readb(pcc->reg + HD6446X_PCC_CSCR) & ~HD6446X_PCC_CSCR_SCDI;
	unsigned int events = 0;

	if (reg & HD6446X_PCC_CSCR_IREQ) {
		reg &= ~HD6446X_PCC_CSCR_IREQ;
		writeb(reg, pcc->reg + HD6446X_PCC_CSCR);

		return IRQ_NONE;
	}

	if (reg & HD6446X_PCC_CSCR_CDC) {
		reg &= ~HD6446X_PCC_CSCR_CDC;
		events |= SS_DETECT;

		/* Card has been ejected. */
		if (readb(pcc->reg + HD6446X_PCC_ISR) & HD6446X_PCC_ISR_CD)
			reg &= ~(HD6446X_PCC_CSCR_RC | HD6446X_PCC_CSCR_BW |
				 HD6446X_PCC_CSCR_BD | HD6446X_PCC_CSCR_SC);
	}

	if (pcc->memory_card) {
		if (reg & HD6446X_PCC_CSCR_RC) {
			reg &= ~HD6446X_PCC_CSCR_RC;
			events |= SS_READY;
		}

		if (reg & HD6446X_PCC_CSCR_BW) {
			reg &= ~HD6446X_PCC_CSCR_BW;
			events |= SS_BATWARN;
		}

		if (reg & HD6446X_PCC_CSCR_BD) {
			reg &= ~HD6446X_PCC_CSCR_BD;
			events |= SS_BATDEAD;
		}
	} else if (reg & HD6446X_PCC_CSCR_SC) {
		reg &= ~HD6446X_PCC_CSCR_SC;
		events |= SS_STSCHG;
	}

	writeb(reg, pcc->reg + HD6446X_PCC_CSCR);

	if (events)
		pcmcia_parse_events(&pcc->socket, events);

	return IRQ_HANDLED;
}

static int hd64461_pcmcia_socket_probe(struct platform_device *pdev)
{
	struct hd6446x_pcc *pcc;
	struct device *dev = &pdev->dev;
	struct pcmcia_socket *sock;
	int irq;
	int reg, ret;

	printk("pcc probe\n");

	pcc = devm_kzalloc(dev, sizeof(*pcc), GFP_KERNEL);
	if (!pcc)
		return -ENOMEM;

	pcc->pdata = dev_get_platdata(dev);
	if (!pcc->pdata) {
		dev_err(dev, "Unable to get platform data\n");
		return -EINVAL;
	}

	pcc->memory_card = true;
	irq = platform_get_irq(pdev, 0);

	pcc->reg = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(pcc->reg)) {
		return PTR_ERR(pcc->reg);
	}

	pcc->base = devm_platform_ioremap_resource(pdev, 1);
	if (IS_ERR(pcc->base)) {
		return PTR_ERR(pcc->base);
	}

	sock = &pcc->socket;
	sock->driver_data = pcc;
	sock->resource_ops = &pccard_static_ops;
	sock->ops = &hd64461_pcmcia_socket_ops;
	sock->owner = THIS_MODULE;
	sock->dev.parent = &pdev->dev;
	sock->features = SS_CAP_STATIC_MAP | SS_CAP_PCCARD | SS_CAP_PAGE_REGS;
	sock->pci_irq = irq;
	sock->irq_mask = 0xffde;

	sock->map_size = HD6446X_PCC_WINDOW;
	sock->io_offset = (uintptr_t)pcc->base + sock->map_size * 2;

	printk("sh_io_port_base: %lx\n", sh_io_port_base);

	ret = pcmcia_register_socket(sock);
	if (ret) {
		dev_err(dev, "Unable to register socket\n");
		return ret;
	}

	/* Put the hardware in a known state. */
	writeb(HD6446X_PCC_CSCIER_IREQE_FALLING | HD6446X_PCC_CSCIER_CDE,
	       pcc->reg + HD6446X_PCC_CSCIER);
	writeb(0x0, pcc->reg + HD6446X_PCC_CSCR);
	writeb(HD6446X_PCC_GCR_PMMOD | HD6446X_PCC_GCR_DRV, pcc->reg + HD6446X_PCC_GCR);

	ret = devm_request_irq(dev, irq, hd64461_pcmcia_socket_irq,
			       IRQF_SHARED, dev_name(dev), pcc);
	if (ret < 0) {
		dev_err(dev, "Failed to request irq: %d\n", ret);
		return ret;
	}

	pcc->clk = devm_clk_get_prepared(dev,
					 pcc->pdata->slot_id ? "pcc0" : "pcc1");
	if (IS_ERR(pcc->clk)) {
		dev_err(dev, "Unable to get clock\n");
		return PTR_ERR(pcc->clk);
	}

	printk("reg: %lx, base: %lx, basep: %lx\n",
	       (uintptr_t)pcc->reg,
	       (uintptr_t)pcc->base,
	       virt_to_phys(pcc->base));

	return 0;
}

static void hd64461_pcmcia_socket_remove(struct platform_device *pdev)
{
	struct hd6446x_pcc *pcc = platform_get_drvdata(pdev);

	pcmcia_unregister_socket(&pcc->socket);
}

static struct platform_driver hd64461_pcmcia_socket_driver = {
	.driver = {
		.name = "hd6446x_pcc",
	},
	.probe = hd64461_pcmcia_socket_probe,
	.remove = hd64461_pcmcia_socket_remove,
};

module_platform_driver(hd64461_pcmcia_socket_driver);
