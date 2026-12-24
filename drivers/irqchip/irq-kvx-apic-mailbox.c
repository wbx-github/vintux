// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Clement Leger
 *            Jules Maselbas
 */

#define pr_fmt(fmt)	"kvx_apic_mailbox: " fmt

#include <linux/irqchip/irq-kvx-apic-mailbox.h>
#include <linux/of_address.h>
#include <linux/bitmap.h>
#include <linux/interrupt.h>
#include <linux/irqdomain.h>
#include <linux/irqchip.h>
#include <linux/iommu.h>
#include <linux/module.h>
#include <linux/of_irq.h>
#include <linux/init.h>
#include <linux/msi.h>
#include <linux/of.h>

#include <linux/irqchip/irq-msi-lib.h>

#define MAILBOXES_MAX_COUNT 128

/* Mailboxes are 64 bits wide */
#define MAILBOXES_BIT_SIZE 64

/* Maximum number of mailboxes available */
#define MAILBOXES_MAX_BIT_COUNT (MAILBOXES_MAX_COUNT * MAILBOXES_BIT_SIZE)

/* Mailboxes are grouped by 8 in a single page */
#define MAILBOXES_BITS_PER_PAGE (8 * MAILBOXES_BIT_SIZE)

/**
 * struct mb_data - per mailbox data
 * @cpu: CPU on which the mailbox is routed
 * @parent_irq: Parent IRQ on the GIC
 */
struct mb_data {
	unsigned int cpu;
	unsigned int parent_irq;
};

/**
 * struct kvx_apic_mailbox - kvx apic mailbox
 * @base: base address of the controller
 * @phys_base: physical base address of the controller
 * @domain: MSI parent domain
 * @mb_count: Count of mailboxes we are handling
 * @available: bitmap of the allocated bits in mailboxes
 * @virq: Linux interrupt associated to each mailbox bit
 * @mailboxes_lock: lock for bits allocation and mailboxes routing
 * @mask_lock: lock for irq masking
 * @mb_data: data associated to each mailbox
 */
struct kvx_apic_mailbox {
	void __iomem *base;
	phys_addr_t phys_base;
	struct irq_domain *domain;
	/* Start and count of device mailboxes */
	unsigned int mb_count;
	/* Bitmap of allocated bits in mailboxes */
	DECLARE_BITMAP(available, MAILBOXES_MAX_BIT_COUNT);
	unsigned int virq[MAILBOXES_MAX_BIT_COUNT];
	raw_spinlock_t mailboxes_lock;
	raw_spinlock_t mask_lock;
	struct mb_data mb_data[MAILBOXES_MAX_COUNT];
};

/**
 * struct kvx_irq_data - per irq data
 * @mb: Mailbox structure
 * @bit: Mailbox bit that is currently used by the device
 * @old_bit: Mailbox bit used before the last affinity change or -1
 *
 * A mailbox is routed to only one CPU, thus the mailbox bit has to be changed
 * when the affinity changes. As the bits are recycled, they can't be used as
 * hwirq. The hwirq is only an opaque and unique identifier.
 *
 * The device can still send an interrupt on the previous bit until the new MSI
 * message is written. So this bit is kept allocated, and handled, until the
 * next affinity change. Any in-flight interrupt is long gone by then.
 */
struct kvx_irq_data {
	struct kvx_apic_mailbox *mb;
	int bit;
	int old_bit;
};

static void kvx_mailbox_split_bit(unsigned int bit,
				  unsigned int *mailbox_num,
				  unsigned int *mailbox_bit)
{
	*mailbox_num = bit / MAILBOXES_BIT_SIZE;
	*mailbox_bit = bit % MAILBOXES_BIT_SIZE;
}

static void __iomem *kvx_mailbox_get_addr(struct kvx_apic_mailbox *mb,
				   unsigned int num)
{
	return mb->base + (num * KVX_MAILBOX_ELEM_SIZE);
}

static phys_addr_t kvx_mailbox_get_phys_addr(struct kvx_apic_mailbox *mb,
				   unsigned int num)
{
	return mb->phys_base + (num * KVX_MAILBOX_ELEM_SIZE);
}

static void kvx_mailbox_msi_compose_msg(struct irq_data *data,
					struct msi_msg *msg)
{
	struct kvx_irq_data *kd = irq_data_get_irq_chip_data(data);
	unsigned int mb_num, mb_bit;
	phys_addr_t mb_addr;

	kvx_mailbox_split_bit(kd->bit, &mb_num, &mb_bit);
	mb_addr = kvx_mailbox_get_phys_addr(kd->mb, mb_num);

	msi_msg_set_addr(irq_data_get_msi_desc(data), msg, mb_addr);
	msg->data = mb_bit;
}

static void kvx_mailbox_set_bit_enable(struct kvx_apic_mailbox *mb, int bit,
				       bool enabled)
{
	unsigned int mb_num, mb_bit;
	void __iomem *mb_addr;
	u64 mask_value, mb_value;

	kvx_mailbox_split_bit(bit, &mb_num, &mb_bit);
	mb_addr = kvx_mailbox_get_addr(mb, mb_num);

	raw_spin_lock(&mb->mask_lock);
	mask_value = readq(mb_addr + KVX_MAILBOX_MASK_OFFSET);
	if (enabled)
		mask_value |= BIT_ULL(mb_bit);
	else
		mask_value &= ~BIT_ULL(mb_bit);

	writeq(mask_value, mb_addr + KVX_MAILBOX_MASK_OFFSET);

	raw_spin_unlock(&mb->mask_lock);

	/**
	 * Since interrupts on mailboxes are edge triggered and are only
	 * triggered when writing the value, we need to trigger it manually
	 * after updating the mask if enabled. If the interrupt was triggered by
	 * the device just after the mask write, we can trigger a spurious
	 * interrupt but that is still better than missing one...
	 * Moreover, the mailbox is configured in OR mode which means that even
	 * if we write a single bit, all other bits will be kept intact.
	 */
	if (enabled) {
		mb_value = readq(mb_addr + KVX_MAILBOX_VALUE_OFFSET);
		if (mb_value & BIT_ULL(mb_bit))
			writeq(BIT_ULL(mb_bit),
			       mb_addr + KVX_MAILBOX_VALUE_OFFSET);
	}
}

static void kvx_mailbox_set_irq_enable(struct irq_data *data, bool enabled)
{
	struct kvx_irq_data *kd = irq_data_get_irq_chip_data(data);

	if (kd->old_bit >= 0)
		kvx_mailbox_set_bit_enable(kd->mb, kd->old_bit, enabled);
	kvx_mailbox_set_bit_enable(kd->mb, kd->bit, enabled);
}

static void kvx_mailbox_mask(struct irq_data *data)
{
	kvx_mailbox_set_irq_enable(data, false);
}

static void kvx_mailbox_unmask(struct irq_data *data)
{
	kvx_mailbox_set_irq_enable(data, true);
}

static void kvx_mailbox_set_cpu(struct kvx_apic_mailbox *mb, int mb_id,
				int new_cpu)
{
	struct irq_data *parent_data = irq_get_irq_data(mb->mb_data[mb_id].parent_irq);

	lockdep_assert_held(&mb->mailboxes_lock);

	if (parent_data->chip->irq_set_affinity)
		parent_data->chip->irq_set_affinity(parent_data,
						    cpumask_of(new_cpu), true);
	mb->mb_data[mb_id].cpu = new_cpu;
}

static void kvx_mailbox_free_bit(struct kvx_apic_mailbox *mb, int bit)
{
	unsigned int mb_num, mb_bit;

	lockdep_assert_held(&mb->mailboxes_lock);

	kvx_mailbox_set_bit_enable(mb, bit, false);
	WRITE_ONCE(mb->virq[bit], 0);
	bitmap_clear(mb->available, bit, 1);

	/* If there is no more IRQ on this mailbox, reset it to CPU 0 */
	kvx_mailbox_split_bit(bit, &mb_num, &mb_bit);
	if (mb->available[mb_num] == 0)
		kvx_mailbox_set_cpu(mb, mb_num, 0);
}

static int kvx_mailbox_get_mailbox_for_cpu(struct kvx_apic_mailbox *mb,
					   int new_cpu, unsigned int *new_mb)
{
	int i;

	/*
	 * First, try to find a mailbox already routed to the requested CPU
	 * and with free bits
	 */
	for (i = 0; i < mb->mb_count; i++) {
		if (mb->mb_data[i].cpu == new_cpu
		    && mb->available[i] != -1UL) {
			*new_mb = i;
			return 0;
		}
	}

	/*
	 * If we are here, this means we did not found a mailbox already
	 * allocated and routed to the required cpu so find a free one and
	 * set its affinity
	 */
	for (i = 0; i < mb->mb_count; i++) {
		if (mb->available[i] == 0) {
			kvx_mailbox_set_cpu(mb, i, new_cpu);
			*new_mb = i;
			return 0;
		}
	}

	return -ENOSPC;
}

static int kvx_mailbox_set_affinity(struct irq_data *data,
				    const struct cpumask *cpumask,
				    bool force)
{
	struct kvx_irq_data *kd = irq_data_get_irq_chip_data(data);
	struct kvx_apic_mailbox *mb = kd->mb;
	unsigned int new_cpu, new_mb;
	unsigned long flags;
	int err = 0, new_bit;

	if (force)
		new_cpu = cpumask_first(cpumask);
	else
		new_cpu = cpumask_first_and(cpumask, cpu_online_mask);

	if (new_cpu >= nr_cpu_ids)
		return -EINVAL;

	raw_spin_lock_irqsave(&mb->mailboxes_lock, flags);

	/* Mailbox is already routed on the requested CPU */
	if (mb->mb_data[kd->bit / MAILBOXES_BIT_SIZE].cpu == new_cpu)
		goto out;

	err = kvx_mailbox_get_mailbox_for_cpu(mb, new_cpu, &new_mb);
	if (err)
		goto out;

	/* This can't fail since the mailbox was selected because of that */
	new_bit = new_mb * MAILBOXES_BIT_SIZE + ffz(mb->available[new_mb]);
	__set_bit(new_bit, mb->available);
	WRITE_ONCE(mb->virq[new_bit], data->irq);

	/* The device stopped using it at the previous affinity change */
	if (kd->old_bit >= 0)
		kvx_mailbox_free_bit(mb, kd->old_bit);

	kd->old_bit = kd->bit;
	kd->bit = new_bit;

	/* Unmask the new bit before it gets used by the device */
	if (!irqd_irq_masked(data))
		kvx_mailbox_set_bit_enable(mb, new_bit, true);
out:
	raw_spin_unlock_irqrestore(&mb->mailboxes_lock, flags);
	if (err)
		return err;

	irq_data_update_effective_affinity(data, cpumask_of(new_cpu));

	/* The MSI layer composes and writes the new message */
	return IRQ_SET_MASK_OK;
}

/*
 * The interrupt is acknowledged by the load and clear of the mailbox. This is
 * needed because msi-lib unconditionally forwards the ack to the parent.
 */
static void kvx_mailbox_ack(struct irq_data *data)
{
}

static struct irq_chip kvx_apic_mailbox_irq_chip = {
	.name = "kvx apic mailbox",
	.irq_ack = kvx_mailbox_ack,
	.irq_compose_msi_msg = kvx_mailbox_msi_compose_msg,
	.irq_mask = kvx_mailbox_mask,
	.irq_unmask = kvx_mailbox_unmask,
	.irq_set_affinity = kvx_mailbox_set_affinity,
};

static int kvx_mailbox_allocate_bits(struct kvx_apic_mailbox *mb, int num_req)
{
	unsigned int max_bit = mb->mb_count * MAILBOXES_BIT_SIZE;
	int first, align_mask = 0;
	unsigned long flags;

	/* This must be a power of 2 for bitmap_find_next_zero_area to work */
	BUILD_BUG_ON((MAILBOXES_BITS_PER_PAGE & (MAILBOXES_BITS_PER_PAGE - 1)));

	/*
	 * If user requested more than 1 mailbox, we must make sure it will be
	 * aligned on a page size for iommu_dma_prepare_msi to be correctly
	 * mapped in a single page.
	 */
	if (num_req > 1)
		align_mask = (MAILBOXES_BITS_PER_PAGE - 1);

	raw_spin_lock_irqsave(&mb->mailboxes_lock, flags);

	first = bitmap_find_next_zero_area(mb->available, max_bit, 0, num_req,
					   align_mask);
	if (first >= max_bit)
		first = -ENOSPC;
	else
		bitmap_set(mb->available, first, num_req);

	raw_spin_unlock_irqrestore(&mb->mailboxes_lock, flags);

	return first;
}

static void kvx_apic_mailbox_msi_free(struct irq_domain *domain,
				      unsigned int virq,
				      unsigned int nr_irqs)
{
	struct kvx_apic_mailbox *mb = domain->host_data;
	struct kvx_irq_data *kd;
	unsigned long flags;
	struct irq_data *d;
	int i;

	for (i = 0; i < nr_irqs; i++) {
		d = irq_domain_get_irq_data(domain, virq + i);
		kd = irq_data_get_irq_chip_data(d);

		raw_spin_lock_irqsave(&mb->mailboxes_lock, flags);
		if (kd->old_bit >= 0)
			kvx_mailbox_free_bit(mb, kd->old_bit);
		kvx_mailbox_free_bit(mb, kd->bit);
		raw_spin_unlock_irqrestore(&mb->mailboxes_lock, flags);

		irq_domain_reset_irq_data(d);
		kfree(kd);
	}
}

static int kvx_apic_mailbox_msi_alloc(struct irq_domain *domain,
				      unsigned int virq,
				      unsigned int nr_irqs, void *args)
{
	struct kvx_apic_mailbox *mb = domain->host_data;
	msi_alloc_info_t *msi_info = args;
	struct kvx_irq_data *kd;
	unsigned long flags;
	int i, err, first;
	phys_addr_t mb_addr;

	/* We will not be able to guarantee page alignment ! */
	if (nr_irqs > MAILBOXES_BITS_PER_PAGE)
		return -EINVAL;

	first = kvx_mailbox_allocate_bits(mb, nr_irqs);
	if (first < 0)
		return first;

	mb_addr = kvx_mailbox_get_phys_addr(mb, first / MAILBOXES_BIT_SIZE);
	err = iommu_dma_prepare_msi(msi_info->desc, mb_addr);
	if (err) {
		i = 0;
		goto free_bits;
	}

	for (i = 0; i < nr_irqs; i++) {
		int bit = first + i;

		kd = kmalloc(sizeof(*kd), GFP_KERNEL);
		if (!kd) {
			err = -ENOMEM;
			goto free_irqs;
		}

		kd->mb = mb;
		kd->bit = bit;
		kd->old_bit = -1;
		WRITE_ONCE(mb->virq[bit], virq + i);
		irq_domain_set_info(domain, virq + i, virq + i,
				    &kvx_apic_mailbox_irq_chip,
				    kd, handle_simple_irq,
				    NULL, NULL);
		irq_data_update_effective_affinity(
			irq_domain_get_irq_data(domain, virq + i),
			cpumask_of(mb->mb_data[bit / MAILBOXES_BIT_SIZE].cpu));
	}

	return 0;

free_irqs:
	kvx_apic_mailbox_msi_free(domain, virq, i);
free_bits:
	raw_spin_lock_irqsave(&mb->mailboxes_lock, flags);
	for (; i < nr_irqs; i++)
		kvx_mailbox_free_bit(mb, first + i);
	raw_spin_unlock_irqrestore(&mb->mailboxes_lock, flags);

	return err;
}

static const struct irq_domain_ops kvx_apic_mailbox_domain_ops = {
	.select = msi_lib_irq_domain_select,
	.alloc  = kvx_apic_mailbox_msi_alloc,
	.free	= kvx_apic_mailbox_msi_free
};

#define KVX_MSI_FLAGS_REQUIRED	(MSI_FLAG_USE_DEF_DOM_OPS | \
				 MSI_FLAG_USE_DEF_CHIP_OPS)

#define KVX_MSI_FLAGS_SUPPORTED	(MSI_GENERIC_FLAGS_MASK)

static const struct msi_parent_ops kvx_apic_mailbox_msi_parent_ops = {
	.supported_flags	= KVX_MSI_FLAGS_SUPPORTED,
	.required_flags		= KVX_MSI_FLAGS_REQUIRED,
	.bus_select_token	= DOMAIN_BUS_GENERIC_MSI,
	.bus_select_mask	= MATCH_PLATFORM_MSI,
	.prefix			= "KVX-",
	.init_dev_msi_info	= msi_lib_init_dev_msi_info,
};

static void kvx_apic_mailbox_handle_irq(struct irq_desc *desc)
{
	struct irq_data *data = irq_desc_get_irq_data(desc);
	struct kvx_apic_mailbox *mb = irq_desc_get_handler_data(desc);
	void __iomem *mb_addr = kvx_mailbox_get_addr(mb, irqd_to_hwirq(data));
	unsigned int first_bit = irqd_to_hwirq(data) * MAILBOXES_BIT_SIZE;
	unsigned int cascade_irq, bit;
	u64 mask_value, masked_its;
	u64 mb_value;

	mb_value = readq(mb_addr + KVX_MAILBOX_LAC_OFFSET);
	mask_value = readq(mb_addr + KVX_MAILBOX_MASK_OFFSET);

	/**
	 * Write all pending ITs that are masked to process them later
	 * Since the mailbox is in OR mode, these bits will be merged with any
	 * already set bits and thus avoid losing any interrupts.
	 */
	masked_its = (~mask_value) & mb_value;

	/* Mask any disabled interrupts */
	mb_value &= mask_value;
	if (masked_its)
		writeq(masked_its, mb_addr + KVX_MAILBOX_VALUE_OFFSET);

	for_each_set_bit(bit, (unsigned long *) &mb_value, BITS_PER_LONG) {
		cascade_irq = READ_ONCE(mb->virq[first_bit + bit]);
		if (likely(cascade_irq))
			generic_handle_irq(cascade_irq);
	}
}

static void __init
apic_mailbox_reset(struct kvx_apic_mailbox *mb)
{
	unsigned int i;
	unsigned int mb_end = mb->mb_count;
	void __iomem *mb_addr;
	u64 funct_val = (KVX_MAILBOX_MODE_OR << KVX_MAILBOX_FUNCT_MODE_SHIFT) |
		(KVX_MAILBOX_TRIG_DOORBELL << KVX_MAILBOX_FUNCT_TRIG_SHIFT);

	for (i = 0; i < mb_end; i++) {
		mb_addr = kvx_mailbox_get_addr(mb, i);
		/* Disable all interrupts */
		writeq(0ULL, mb_addr + KVX_MAILBOX_MASK_OFFSET);
		/* Set mailbox to OR mode + trigger */
		writeq(funct_val, mb_addr + KVX_MAILBOX_FUNCT_OFFSET);
		/* Load & Clear mailbox value */
		readq(mb_addr + KVX_MAILBOX_LAC_OFFSET);
	}
}

static int __init
kvx_init_apic_mailbox(struct device_node *node,
		      struct device_node *parent)
{
	struct kvx_apic_mailbox *mb;
	unsigned int parent_irq, irq_count;
	struct resource res;
	int ret, i;

	mb = kzalloc(sizeof(*mb), GFP_KERNEL);
	if (!mb)
		return -ENOMEM;

	ret = of_address_to_resource(node, 0, &res);
	if (ret)
		goto err_kfree;

	mb->phys_base = res.start;
	mb->base = of_io_request_and_map(node, 0, node->name);
	if (!mb->base) {
		ret = -EINVAL;
		goto err_kfree;
	}

	raw_spin_lock_init(&mb->mailboxes_lock);
	raw_spin_lock_init(&mb->mask_lock);

	irq_count = of_irq_count(node);
	if (irq_count == 0 || irq_count > MAILBOXES_MAX_COUNT) {
		ret = -EINVAL;
		goto err_iounmap;
	}
	mb->mb_count = irq_count;

	apic_mailbox_reset(mb);

	/* Get all the parent interrupts first, it can fail */
	for (i = 0; i < irq_count; i++) {
		parent_irq = irq_of_parse_and_map(node, i);
		if (parent_irq == 0) {
			pr_err("unable to parse irq\n");
			ret = -EINVAL;
			goto err_iounmap;
		}
		mb->mb_data[i].parent_irq = parent_irq;
	}

	mb->domain = irq_domain_create_tree(of_fwnode_handle(node),
					    &kvx_apic_mailbox_domain_ops, mb);
	if (!mb->domain) {
		pr_err("Failed to setup MSI parent domain\n");
		ret = -ENOMEM;
		goto err_iounmap;
	}

	irq_domain_update_bus_token(mb->domain, DOMAIN_BUS_GENERIC_MSI);
	mb->domain->flags |= IRQ_DOMAIN_FLAG_MSI_PARENT;
	mb->domain->msi_parent_ops = &kvx_apic_mailbox_msi_parent_ops;

	/* Chain all interrupts from gic to mailbox */
	for (i = 0; i < irq_count; i++)
		irq_set_chained_handler_and_data(mb->mb_data[i].parent_irq,
						 kvx_apic_mailbox_handle_irq,
						 mb);

	pr_info("Init with %d device interrupt\n",
					mb->mb_count * MAILBOXES_BIT_SIZE);

	return 0;

err_iounmap:
	iounmap(mb->base);
err_kfree:
	kfree(mb);

	return ret;
}

IRQCHIP_DECLARE(kvx_apic_mailbox, "kalray,kvx-apic-mailbox",
		kvx_init_apic_mailbox);
