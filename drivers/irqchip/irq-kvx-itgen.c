// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Clement Leger
 *            Julian Vetter
 *            Vincent Chardon
 */

#include <linux/irqchip/irq-kvx-itgen.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/irqdomain.h>
#include <linux/module.h>
#include <linux/msi.h>
#include <linux/of.h>

#define MB_ADDR_MAILBOX_SHIFT	9

/**
 * struct kvx_itgen - kvx interrupt generator (MSI gateway)
 * @base: base address of the itgen controller
 * @pdev: parent platform device
 *
 * The itgen converts wired interrupts into writes to the apic mailbox.
 */
struct kvx_itgen {
	void __iomem *base;
	struct platform_device *pdev;
};

static void __iomem *get_itgen_cfg_offset(struct kvx_itgen *itgen,
						irq_hw_number_t hwirq)
{
	return itgen->base + KVX_ITGEN_CFG_TARGET_OFFSET +
				hwirq * KVX_ITGEN_CFG_ELEM_SIZE;
}

static void __iomem *get_itgen_param_offset(struct kvx_itgen *itgen)
{
	return itgen->base + KVX_ITGEN_PARAM_OFFSET;
}

static void kvx_itgen_enable(struct irq_data *data, u32 value)
{
	struct kvx_itgen *itgen = irq_data_get_irq_chip_data(data);
	void __iomem *enable_reg =
		get_itgen_cfg_offset(itgen, irqd_to_hwirq(data)) +
		KVX_ITGEN_CFG_ENABLE_OFFSET;

	dev_dbg(&itgen->pdev->dev, "%sabling hwirq %d, addr %p\n",
		 value ? "En" : "Dis",
		 (int) irqd_to_hwirq(data),
		 enable_reg);
	writel(value, enable_reg);
}

static void kvx_itgen_mask(struct irq_data *data)
{
	kvx_itgen_enable(data, 0x0);
	irq_chip_mask_parent(data);
}

static void kvx_itgen_unmask(struct irq_data *data)
{
	kvx_itgen_enable(data, 0x1);
	irq_chip_unmask_parent(data);
}

static int kvx_itgen_set_type(struct irq_data *data, unsigned int type)
{
	switch (type) {
	case IRQ_TYPE_LEVEL_HIGH:
		irq_set_handler_locked(data, handle_level_irq);
		break;
	case IRQ_TYPE_EDGE_RISING:
		irq_set_handler_locked(data, handle_simple_irq);
		break;
	default:
		return -EINVAL;
	}

	return IRQ_SET_MASK_OK;
}

static void kvx_itgen_write_msi_msg(struct irq_data *d, struct msi_msg *msg)
{
	struct kvx_itgen *itgen = irq_data_get_irq_chip_data(d);
	void __iomem *cfg = get_itgen_cfg_offset(itgen, irqd_to_hwirq(d));
	u64 dest_addr = ((u64) msg->address_hi << 32) | msg->address_lo;
	u32 cfg_val = 0;

	/* The message is cleared when the interrupt is deactivated */
	if (!dest_addr)
		return;

	/*
	 * Address in the msi data is the address of the targeted mailbox.
	 * To save a few cells of hw, itgen configuration expects the
	 * target of the write using mppa id, cluster id and mailbox id instead
	 * of address.
	 * We extract these information from mailbox address.
	 */

	cfg_val |= (((kvx_sfr_get(PCR) & KVX_SFR_PCR_CID_MASK) >>
				 KVX_SFR_PCR_CID_SHIFT)
				<< KVX_ITGEN_CFG_TARGET_CLUSTER_SHIFT);
	cfg_val |= ((dest_addr >> MB_ADDR_MAILBOX_SHIFT) &
		     KVX_ITGEN_CFG_TARGET_MAILBOX_MASK)
		    << KVX_ITGEN_CFG_TARGET_MAILBOX_SHIFT;

	/*
	 * msg->data contains the bit number to be written and is included in
	 * the itgen config
	 */
	cfg_val |= ((msg->data << KVX_ITGEN_CFG_TARGET_SELECT_BIT_SHIFT)
		    & KVX_ITGEN_CFG_TARGET_SELECT_BIT_MASK);

	dev_dbg(&itgen->pdev->dev,
		"Writing dest_addr %llx, value %x to cfg %p\n",
		dest_addr, cfg_val, cfg);

	writel(cfg_val, cfg);
}

static int kvx_itgen_translate(struct irq_domain *d, struct irq_fwspec *fwspec,
			       unsigned long *hwirq, unsigned int *type)
{
	const struct msi_domain_info *info = d->host_data;

	if (fwspec->param_count < 1 || fwspec->param[0] >= info->hwsize)
		return -EINVAL;

	*hwirq = fwspec->param[0];
	*type = IRQ_TYPE_NONE;
	if (fwspec->param_count >= 2)
		*type = fwspec->param[1] & IRQ_TYPE_SENSE_MASK;

	return 0;
}

static void kvx_itgen_set_desc(msi_alloc_info_t *arg, struct msi_desc *desc)
{
	arg->desc = desc;
	arg->hwirq = (u32) desc->data.icookie.value;
}

static const struct msi_domain_template kvx_itgen_msi_template = {
	.chip = {
		.name			= "itgen",
		.irq_mask		= kvx_itgen_mask,
		.irq_unmask		= kvx_itgen_unmask,
		.irq_set_type		= kvx_itgen_set_type,
		.irq_write_msi_msg	= kvx_itgen_write_msi_msg,
	},

	.ops = {
		.set_desc		= kvx_itgen_set_desc,
		.msi_translate		= kvx_itgen_translate,
	},

	.info = {
		.bus_token		= DOMAIN_BUS_WIRED_TO_MSI,
		.flags			= MSI_FLAG_USE_DEV_FWNODE,
	},
};

static int kvx_itgen_device_probe(struct platform_device *pdev)
{
	struct kvx_itgen *itgen;
	u32 it_count;

	itgen = devm_kzalloc(&pdev->dev, sizeof(*itgen), GFP_KERNEL);
	if (!itgen)
		return -ENOMEM;

	itgen->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(itgen->base)) {
		dev_err(&pdev->dev, "Failed to ioremap itgen\n");
		return PTR_ERR(itgen->base);
	}

	/* This is the domain of the apic mailbox */
	if (!pdev->dev.msi.domain)
		return dev_err_probe(&pdev->dev, -EPROBE_DEFER,
				     "No MSI parent domain\n");

	itgen->pdev = pdev;
	it_count = readl(get_itgen_param_offset(itgen) +
				KVX_ITGEN_PARAM_IT_NUM_OFFSET);

	if (!msi_create_device_irq_domain(&pdev->dev, MSI_DEFAULT_DOMAIN,
					  &kvx_itgen_msi_template, it_count,
					  NULL, itgen)) {
		dev_err(&pdev->dev, "Failed to create device domain\n");
		return -ENOMEM;
	}

	dev_info(&pdev->dev, "Probed with %d interrupts\n", it_count);

	platform_set_drvdata(pdev, itgen);

	return 0;
}

static const struct of_device_id itgen_of_match[] = {
	{ .compatible = "kalray,kvx-itgen" },
	{ /* END */ }
};
MODULE_DEVICE_TABLE(of, itgen_of_match);

static struct platform_driver itgen_platform_driver = {
	.driver = {
		.name		= "kvx-itgen",
		.of_match_table	= itgen_of_match,
	},
	.probe			= kvx_itgen_device_probe,
};

static int __init kvx_itgen_init(void)
{
	return platform_driver_register(&itgen_platform_driver);
}

arch_initcall(kvx_itgen_init);
