// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-common/usb_dwc.c
 *   Ubicom32 architecture usb support for Synopsys DWC OTG IP.
 *
 * (C) Copyright 2010, Ubicom, Inc.
 * Copyright (C) 2007 MontaVista Software, Inc. <source@mvista.com>
 * Author: Kevin Hilman
 *
 * This file is part of the Ubicom32 Linux Kernel Port.
 *
 * The Ubicom32 Linux Kernel Port is free software: you can
 * redistribute it and/or modify it under the terms of the GNU General
 * Public License as published by the Free Software Foundation, either
 * version 2 of the License, or (at your option) any later version.
 *
 * The Ubicom32 Linux Kernel Port is distributed in the hope that it
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with the Ubicom32 Linux Kernel Port.  If not, 
 * see <http://www.gnu.org/licenses/>.
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 */

#include <linux/bits.h>
#include <linux/dma-mapping.h>
#include <linux/export.h>
#include <linux/init.h>
#include <linux/ioport.h>
#include <linux/platform_device.h>

#include <asm/ubicom32.h>

/* status1 */
#define DWC_STATUS1_WCMDQ_EMPTY		BIT(0)

/* ctl0 */
#define DWC_CTL0_LOWLEAK_MEM_DIS	BIT(15)
#define DWC_CTL0_LOWLEAK_MODE_EN	BIT(14)
#define DWC_CTL0_SLV_AHB_BIGENDIAN	BIT(3)

/* ctl1 */
#define DWC_PHYENABLE			BIT(31)
#define DWC_PHYPORTRESET		BIT(25)
#define DWC_PHYOTG_DISABLE		BIT(24)
#define DWC_PHYOTG_OVRD			(0x1f << 8)
#define DWC_PHYOTG_SUSPENDM		BIT(5)
#define DWC_PHYOTG_SESSEND		BIT(4)
#define DWC_PHYOTG_VBUSVALID		BIT(3)
#define DWC_PHYOTG_IDDIG		BIT(2)
#define DWC_PHYOTG_BVALID		BIT(1)
#define DWC_PHYOTG_AVALID		BIT(0)

/* ctl3, tuning of the PHY */
#define DWC_PHYPARAM_OTGTUNE(x)		((x) << 20)
#define DWC_PHYPARAM_COMPDISTUNE(x)	((x) << 15)
#define DWC_PHYPARAM_SQRXTUNE(x)	((x) << 12)
#define DWC_PHYPARAM_TXFSLSTUNE(x)	((x) << 8)
#define DWC_PHYPARAM_TXVREFTUNE(x)	((x) << 4)
#define DWC_PHYPARAM_PREEMPHTUNE	BIT(3)
#define DWC_PHYPARAM_RISETUNE		BIT(2)
#define DWC_PHYPARAM_TXHSXVTUNE(x)	((x) << 0)

#define DWC_CLK(inst)			BIT(12 + (inst))
#define DWC_FN_RESET			BIT(4)

#define DWC_MAX_WAIT			20

static const struct {
	unsigned long base;
	int irq;
} dwc_ports[] __initconst = {
	{ IO_PORT_RF, RF_USB20_INT },	/* external port */
	{ IO_PORT_RG, RG_USB20_INT },	/* USB to SATA bridge */
};

static void __init dwc_bringup_port(int inst)
{
	struct ubicom32_io_port *io = (void *)dwc_ports[inst].base;
	volatile u32 *clk_dis = (u32 *)(GENERAL_CFG_BASE + GEN_CLK_IO_DISABLE);
	volatile u32 *clk_sel = (u32 *)(GENERAL_CFG_BASE + GEN_CLK_IO_SELECT);

	*clk_dis &= ~DWC_CLK(inst);
	*clk_sel |= DWC_CLK(inst);

	io->ctl3 = DWC_PHYPARAM_TXHSXVTUNE(3) | DWC_PHYPARAM_TXVREFTUNE(0xf) |
		   DWC_PHYPARAM_TXFSLSTUNE(0xf) | DWC_PHYPARAM_SQRXTUNE(7) |
		   DWC_PHYPARAM_COMPDISTUNE(7) | DWC_PHYPARAM_OTGTUNE(7) |
		   DWC_PHYPARAM_PREEMPHTUNE | DWC_PHYPARAM_RISETUNE;
	(void)io->ctl3;

	/* select the USB 2.0 function and hold it in reset */
	io->function = IO_PORTX_FUNC_USB2_0 | DWC_FN_RESET;

	io->ctl0 &= ~(DWC_CTL0_LOWLEAK_MODE_EN | DWC_CTL0_LOWLEAK_MEM_DIS |
		      DWC_CTL0_SLV_AHB_BIGENDIAN);

	/* The ports have no ID pin, always act as host. */
	io->ctl1 |= DWC_PHYOTG_OVRD;
	io->ctl1 |= DWC_PHYOTG_AVALID | DWC_PHYOTG_VBUSVALID;
	io->ctl1 &= ~(DWC_PHYOTG_BVALID | DWC_PHYOTG_IDDIG |
		      DWC_PHYOTG_SESSEND);

	io->ctl1 &= ~DWC_PHYPORTRESET;
	io->ctl1 &= ~DWC_PHYOTG_DISABLE;
	io->ctl1 |= DWC_PHYOTG_SUSPENDM;
	io->ctl1 |= DWC_PHYENABLE;

	io->int_mask = 1;

	/* release the reset */
	io->function = IO_PORTX_FUNC_USB2_0;
}

static int __init ubi32_dwc_init(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(dwc_ports); i++) {
		struct resource res[] = {
			DEFINE_RES_MEM(dwc_ports[i].base + IO_PORT_BR_OFFSET,
				       IO_PORT_BR_OFFSET),
			DEFINE_RES_IRQ(dwc_ports[i].irq),
		};
		struct platform_device_info info = {
			.name		= "dwc2",
			.id		= i,
			.res		= res,
			.num_res	= ARRAY_SIZE(res),
			.dma_mask	= DMA_BIT_MASK(32),
		};
		struct platform_device *pdev;

		dwc_bringup_port(i);
		pdev = platform_device_register_full(&info);
		if (IS_ERR(pdev))
			pr_err("USB 2.0 port %d: cannot register the device\n", i);
	}
	return 0;
}
subsys_initcall(ubi32_dwc_init);

/* see drivers/usb/dwc2/core.h */
void ubi32_dwc_dma_ready(void __iomem *regs);

/*
 * ubi32_dwc_dma_ready()
 *	Wait until the data that the core has received is in the memory.
 *
 * regs are the registers of the core, the ones of the port are in front of them.
 */
void ubi32_dwc_dma_ready(void __iomem *regs)
{
	struct ubicom32_io_port *io = (void __force *)regs - IO_PORT_BR_OFFSET;
	int i;

	for (i = 0; i < DWC_MAX_WAIT; i++) {
		if (io->status1 & DWC_STATUS1_WCMDQ_EMPTY)
			break;
	}
}
EXPORT_SYMBOL_GPL(ubi32_dwc_dma_ready);
