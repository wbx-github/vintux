/*
 * Driver for the ETRAX FS/Artpec-3 network controller.
 *
 * Copyright (c) 2003-2008 Axis Communications AB.
 *
 * TODO:
 *   *    Decrease the amount of code running with interrupts disabled.
 *   *    Rework the error handling so that we do not need to touch the tx
 *        ring from the error interrupts. When done, we should be able to
 *        do tx completition from the NAPI loop without disabling interrupts.
 */

#include <linux/module.h>

#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <linux/interrupt.h>
#include <linux/spinlock.h>
#include <linux/errno.h>
#include <linux/init.h>

#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/skbuff.h>
#include <linux/ethtool.h>
#include <linux/mii.h>

#include <asm/io.h>		/* CRIS_LED_* I/O functions */
#include <asm/irq.h>
#include <hwregs/reg_map.h>
#include <hwregs/reg_rdwr.h>
#include <hwregs/dma.h>
#include <hwregs/eth_defs.h>
#include <hwregs/config_defs.h>
#include <hwregs/intr_vect_defs.h>
#include <hwregs/strmux_defs.h>
#include <asm/bitops.h>
#include <mach/dma.h>
#include <pinmux.h>

#include "eth_v32.h"

#define DEBUG(x)
#define GET_BIT(bit,val)   (((val) >> (bit)) & 0x01)

#if defined(CONFIG_ETRAX_HAVE_PHY) || defined(CONFIG_ETRAX_PHY_FALLBACK)
#define RESET_PHY 1
#else
#define RESET_PHY 0
#endif

enum {
	HAVE_PHY,
	NO_PHY,
	FALLBACK_PHY,
};
#if defined(CONFIG_ETRAX_PHY_FALLBACK)
#define PHY_MODE (FALLBACK_PHY)
#elif defined(CONFIG_ETRAX_NO_PHY)
#define PHY_MODE (NO_PHY)
#elif defined(CONFIG_ETRAX_HAVE_PHY)
#define PHY_MODE (HAVE_PHY)
#else
#error Unknown PHY behaviour
#endif

static struct {
	const char str[ETH_GSTRING_LEN];
} const ethtool_stats_keys[] = {
	{ "tx_dma_restarts" },
	{ "tx_mac_resets" },
	{ "rx_dma_restarts" },
	{ "rx_dma_timeouts" },
	{ "  dropped_rx" }
};

static void crisv32_eth_check_speed(struct timer_list *t);
static void crisv32_eth_check_duplex(struct timer_list *t);
static void update_rx_stats(struct crisv32_ethernet_local *np);
static void update_tx_stats(struct crisv32_ethernet_local *np);
static int crisv32_eth_poll(struct napi_struct *napi, int budget);
static void crisv32_eth_setup_controller(struct net_device *dev);
static int crisv32_eth_request_irqdma(struct net_device *dev);
/*
 * The name of the card. Is used for messages and in the requests for
 * io regions, irqs and dma channels.
 */
static const char cardname[] = "ETRAX FS built-in ethernet controller";

/* Some chipset needs special care. */
#ifndef CONFIG_ETRAX_NO_PHY
struct transceiver_ops transceivers[] = {
	{0x1018, broadcom_check_speed, broadcom_check_duplex},
	{0x50EF, broadcom_check_speed, broadcom_check_duplex},
	/* TDK 2120 and TDK 2120C */
	{0xC039, tdk_check_speed, tdk_check_duplex},
	{0x039C, tdk_check_speed, tdk_check_duplex},
	/* Intel LXT972A*/
	{0x04de, intel_check_speed, intel_check_duplex},
	/* National Semiconductor DP83865 */
	{0x0017, national_check_speed, national_check_duplex},
	/* Vitesse VCS8641 */
	{0x01c1, vitesse_check_speed, vitesse_check_duplex},
	/* Davicom DM9161 */
	{0x606E, davicom_check_speed, davicom_check_duplex},
	/* Generic, must be last. */
	{0x0000, generic_check_speed, generic_check_duplex}
};
#endif

static struct net_device *crisv32_dev[2];
static struct crisv32_eth_leds *crisv32_leds[3];

/* Default MAC address for interface 0.
 * The real one will be set later. */
static struct sockaddr default_mac_iface0 =
  {0, { {0x00, 0x40, 0x8C, 0xCD, 0x00, 0x00} } };

static void receive_timeout(struct timer_list *t);
static void receive_timeout_work(struct work_struct* work);
static void transmit_timeout(struct timer_list *t);

/*
 * mask in and out tx/rx interrupts.
 */
static inline void crisv32_disable_tx_ints(struct crisv32_ethernet_local *np)
{
	reg_dma_rw_intr_mask intr_mask_tx = { .data = regk_dma_no };
	REG_WR(dma, np->dma_out_inst, rw_intr_mask, intr_mask_tx);
}

static inline void crisv32_enable_tx_ints(struct crisv32_ethernet_local *np)
{
	reg_dma_rw_intr_mask intr_mask_tx = { .data = regk_dma_yes };
	REG_WR(dma, np->dma_out_inst, rw_intr_mask, intr_mask_tx);
}

static inline void crisv32_disable_rx_ints(struct crisv32_ethernet_local *np)
{
	reg_dma_rw_intr_mask intr_mask_rx = { .in_eop = regk_dma_no };
	REG_WR(dma, np->dma_in_inst, rw_intr_mask, intr_mask_rx);
}

static inline void crisv32_enable_rx_ints(struct crisv32_ethernet_local *np)
{
	reg_dma_rw_intr_mask intr_mask_rx = { .in_eop = regk_dma_yes };
	REG_WR(dma, np->dma_in_inst, rw_intr_mask, intr_mask_rx);
}

static inline void crisv32_disable_eth_ints(struct crisv32_ethernet_local *np)
{
	int intr_mask_nw = 0x0;
	REG_WR_INT(eth, np->eth_inst, rw_intr_mask, intr_mask_nw);
}

static inline void crisv32_enable_eth_ints(struct crisv32_ethernet_local *np)
{
	int intr_mask_nw = 0x1800;
	REG_WR_INT(eth, np->eth_inst, rw_intr_mask, intr_mask_nw);
}

/* start/stop receiver */
static inline void crisv32_start_receiver(struct crisv32_ethernet_local *np)
{
	reg_eth_rw_rec_ctrl rec_ctrl;

	rec_ctrl = REG_RD(eth, np->eth_inst, rw_rec_ctrl);
	rec_ctrl.ma0 = regk_eth_yes;
	rec_ctrl.broadcast = regk_eth_rec;
	REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
}

static inline void crisv32_stop_receiver(struct crisv32_ethernet_local *np)
{
	reg_eth_rw_rec_ctrl rec_ctrl;

	rec_ctrl = REG_RD(eth, np->eth_inst, rw_rec_ctrl);
	rec_ctrl.ma0 = regk_eth_no;
	rec_ctrl.broadcast = regk_eth_discard;
	REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
}

static inline void crisv32_eth_reset(struct crisv32_ethernet_local *np)
{
	reg_eth_rw_gen_ctrl gen_ctrl = { 0 };

	gen_ctrl = REG_RD(eth, np->eth_inst, rw_gen_ctrl);
	gen_ctrl.en = regk_eth_no;
	REG_WR(eth, np->eth_inst, rw_gen_ctrl, gen_ctrl);
	gen_ctrl.en = regk_eth_yes;
	REG_WR(eth, np->eth_inst, rw_gen_ctrl, gen_ctrl);
}

static void crisv32_eth_tx_cancel_frame(struct crisv32_ethernet_local *np)
{
	reg_eth_rw_tr_ctrl tr_ctrl;

	/* Cancel any pending transmits.  This should bring us to the
	   excessive collisions state but it doesn't always do it.  */
	tr_ctrl = REG_RD(eth, np->eth_inst, rw_tr_ctrl);
	tr_ctrl.cancel = 1;
	REG_WR(eth, np->eth_inst, rw_tr_ctrl, tr_ctrl);
	tr_ctrl.cancel = 0;
	REG_WR(eth, np->eth_inst, rw_tr_ctrl, tr_ctrl);
}

/*
 * Hack to disconnect/reconnect the dma from the ethernet block while we reset
 * things. TODO: verify that we don't need to disconnect out channels and
 * remove that code.
 */
static inline void
crisv32_disconnect_eth_tx_dma(struct crisv32_ethernet_local *np)
{
	reg_strmux_rw_cfg strmux_cfg;

	strmux_cfg = REG_RD(strmux, regi_strmux, rw_cfg);
	if (np->eth_inst == regi_eth0)
		strmux_cfg.dma0 = regk_strmux_off;
	else
		strmux_cfg.dma6 = regk_strmux_off;
	REG_WR(strmux, regi_strmux, rw_cfg, strmux_cfg);
}

static inline void crisv32_connect_eth_tx_dma(struct crisv32_ethernet_local *np)
{
	reg_strmux_rw_cfg strmux_cfg;

	strmux_cfg = REG_RD(strmux, regi_strmux, rw_cfg);
	if (np->eth_inst == regi_eth0)
		strmux_cfg.dma0 = regk_strmux_eth0;
	else
		strmux_cfg.dma6 = regk_strmux_eth1;
	REG_WR(strmux, regi_strmux, rw_cfg, strmux_cfg);
}

static inline void
crisv32_disconnect_eth_rx_dma(struct crisv32_ethernet_local *np)
{
	reg_strmux_rw_cfg strmux_cfg;

	strmux_cfg = REG_RD(strmux, regi_strmux, rw_cfg);
	if (np->eth_inst == regi_eth0)
		strmux_cfg.dma1 = regk_strmux_off;
	else
		strmux_cfg.dma7 = regk_strmux_off;
	REG_WR(strmux, regi_strmux, rw_cfg, strmux_cfg);
}

static inline void crisv32_connect_eth_rx_dma(struct crisv32_ethernet_local *np)
{
	reg_strmux_rw_cfg strmux_cfg;

	strmux_cfg = REG_RD(strmux, regi_strmux, rw_cfg);
	if (np->eth_inst == regi_eth0)
		strmux_cfg.dma1 = regk_strmux_eth0;
	else
		strmux_cfg.dma7 = regk_strmux_eth1;
	REG_WR(strmux, regi_strmux, rw_cfg, strmux_cfg);
}

static int dma_wait_busy(int inst, int timeout)
{
	reg_dma_rw_stream_cmd dma_sc;

	do {
		dma_sc = REG_RD(dma, inst, rw_stream_cmd);
	} while (timeout-- > 0 && dma_sc.busy);
	return dma_sc.busy;
}

static int __init crisv32_eth_request_irqdma(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	/* Allocate IRQs and DMAs. */
	if (np->eth_inst == regi_eth0) {
		if (request_irq(DMA0_INTR_VECT, crisv32tx_eth_interrupt,
				0, "Ethernet TX", dev)) {
			return -EAGAIN;
		}

		if (request_irq(DMA1_INTR_VECT, crisv32rx_eth_interrupt,
				0, "Ethernet RX", dev))
			goto err0_1;

		if (crisv32_request_dma(0, cardname, DMA_VERBOSE_ON_ERROR,
					12500000, dma_eth0))
			goto err0_2;

		if (crisv32_request_dma(1, cardname, DMA_VERBOSE_ON_ERROR,
					12500000, dma_eth0))
			goto err0_3;

		if (request_irq(ETH0_INTR_VECT, crisv32nw_eth_interrupt, 0,
					cardname, dev)) {
			crisv32_free_dma(1);
err0_3:
			crisv32_free_dma(0);
err0_2:
			free_irq(DMA1_INTR_VECT, dev);
err0_1:
			free_irq(DMA0_INTR_VECT, dev);
			return -EAGAIN;
		}
	} else {
		if (request_irq(DMA6_INTR_VECT, crisv32tx_eth_interrupt,
				0, cardname, dev))
			return -EAGAIN;

		if (request_irq(DMA7_INTR_VECT, crisv32rx_eth_interrupt,
				0, cardname, dev))
			goto err1_1;

		if (crisv32_request_dma(6, cardname, DMA_VERBOSE_ON_ERROR,
					0, dma_eth1))
			goto err1_2;

		if (crisv32_request_dma(7, cardname, DMA_VERBOSE_ON_ERROR,
					0, dma_eth1))
			goto err1_3;

		if (request_irq(ETH1_INTR_VECT, crisv32nw_eth_interrupt, 0,
					cardname, dev)) {
			crisv32_free_dma(7);
err1_3:
			crisv32_free_dma(6);
err1_2:
			free_irq(DMA7_INTR_VECT, dev);
err1_1:
			free_irq(DMA6_INTR_VECT, dev);
			return -EAGAIN;
		}
	}
	return 0;
}

static int __init crisv32_eth_init_phy(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	if (RESET_PHY) {
		reg_config_rw_pad_ctrl pad_ctrl;
		pad_ctrl = REG_RD(config, regi_config, rw_pad_ctrl);
		pad_ctrl.phyrst_n = 0;
		REG_WR(config, regi_config, rw_pad_ctrl, pad_ctrl);

		udelay(500); /* RESET_LEN */

		pad_ctrl.phyrst_n = 1;
		REG_WR(config, regi_config, rw_pad_ctrl, pad_ctrl);

		udelay(200); /* RESET_WAIT */
	}

	switch (PHY_MODE) {
	case FALLBACK_PHY:
		/* Fall back on using fixed iff there is no PHY on */
		/* the MDIO bus */
		np->fixed_phy = crisv32_eth_probe_transceiver(dev) != 0;
		if (np->fixed_phy)
			printk(KERN_WARNING
				"eth: No transciever found, falling back "
				"to fixed phy mode\n");
		break;

	case NO_PHY:
		/* Don't even bother looking for a PHY, always rely */
		/* on fixed PHY */
		np->fixed_phy = 1;
		break;

	default: /* HAVE_PHY */
		/* Look for a PHY and abort if there is none, */
		/* otherwise just carry on */
		if (crisv32_eth_probe_transceiver(dev)) {
			printk(KERN_WARNING
				"eth: No transceiver found, "
				"removing interface\n");
			return -ENODEV;
		}
		np->fixed_phy = 0;
	}

	if (np->fixed_phy) {
		reg_eth_rw_rec_ctrl rec_ctrl;

		/* speed */
		np->current_speed = 100;
		np->current_speed_selection = 100;	/* Auto. */

		/* duplex */
		np->full_duplex = 1;
		np->current_duplex = full;

		rec_ctrl = REG_RD(eth, np->eth_inst, rw_rec_ctrl);
		rec_ctrl.duplex = regk_eth_full;
		REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
	} else {
		np->mii_if.supports_gmii = mii_check_gmii_support(&np->mii_if);

		/* speed */
		np->current_speed = 10;
		np->current_speed_selection = 0;	/* Auto. */
		timer_setup(&np->speed_timer, crisv32_eth_check_speed, 0);
		np->speed_timer.expires = jiffies + NET_LINK_UP_CHECK_INTERVAL;

		/* duplex */
		np->full_duplex = 0;
		np->current_duplex = autoneg;
		timer_setup(&np->duplex_timer, crisv32_eth_check_duplex, 0);
		np->duplex_timer.expires = jiffies + NET_DUPLEX_CHECK_INTERVAL;
	}

	return 0;
}

static void __init crisv32_eth_setup_controller(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	reg_eth_rw_gen_ctrl gen_ctrl;

	reg_eth_rw_tr_ctrl tr_ctrl = {
		/* SW retransmits to avoid transmitter bugs.  */
		.retry = regk_eth_no,
		.pad = regk_eth_yes,
		.crc = regk_eth_yes
	};

	reg_eth_rw_rec_ctrl rec_ctrl = {
		.ma0 = regk_eth_no,	/* enable at open() */
		.broadcast = regk_eth_no,
		.max_size = regk_eth_size1522
	};

	reg_eth_rw_ga_lo ga_lo = { 0 };
	reg_eth_rw_ga_hi ga_hi = { 0 };

	/*
	 * Initialize group address registers to make sure that no
	 * unwanted addresses are matched.
	 */
	REG_WR(eth, np->eth_inst, rw_ga_lo, ga_lo);
	REG_WR(eth, np->eth_inst, rw_ga_hi, ga_hi);

	/* Configure receiver and transmitter */
	REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
	REG_WR(eth, np->eth_inst, rw_tr_ctrl, tr_ctrl);

	/*
	 * Read from rw_gen_ctrl so that we don't override any previous
	 * configuration.
	 */
	gen_ctrl = REG_RD(eth, np->eth_inst, rw_gen_ctrl);
	gen_ctrl.phy = regk_eth_mii_clk;
	/* On ETRAX FS, this bit has reversed meaning */
	gen_ctrl.flow_ctrl = regk_eth_no;

	/* Enable ethernet controller with mii clk. */
	REG_WR(eth, np->eth_inst, rw_gen_ctrl, gen_ctrl);
	gen_ctrl.en = regk_eth_yes;
	REG_WR(eth, np->eth_inst, rw_gen_ctrl, gen_ctrl);
}

static void crisv32_eth_reset_rx_ring(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	int i;

	/* cleanup the rx-ring */
	for (i = 0; i < NBR_RX_DESC; i++) {
		struct sk_buff *skb;
		skb = np->dma_rx_descr_list[i].skb;
		if (!skb
		    || (np->dma_rx_descr_list[i].descr.buf !=
			(void *)virt_to_phys(skb->data))) {
			if (skb)
				dev_kfree_skb(skb);
			skb = dev_alloc_skb(MAX_MEDIA_DATA_SIZE);
			np->dma_rx_descr_list[i].skb = skb;
			np->dma_rx_descr_list[i].descr.buf =
				(char*)virt_to_phys(skb->data);
		}
		if (np->dma_rx_descr_list[i].descr.in_eop)
			np->rx_restarts_dropped++;
		np->dma_rx_descr_list[i].descr.after =
			(char*)virt_to_phys(skb->data
					    + MAX_MEDIA_DATA_SIZE);
		np->dma_rx_descr_list[i].descr.eol = 0;
		np->dma_rx_descr_list[i].descr.in_eop = 0;
		/* Workaround cache bug */
		flush_dma_descr(&np->dma_rx_descr_list[i].descr, 1);
	}

	/* reset rx-ring */
	np->active_rx_desc = &np->dma_rx_descr_list[0];
	np->prev_rx_desc = &np->dma_rx_descr_list[NBR_RX_DESC - 1];
	np->last_rx_desc = np->prev_rx_desc;
	np->dma_rx_descr_list[NBR_RX_DESC - 1].descr.eol = 1;
	flush_dma_descr(&np->dma_rx_descr_list[NBR_RX_DESC - 1].descr, 0);
	/* ready to accept new packets.  */
	np->new_rx_package = 1;

	/* Fill context descriptors. */
	np->ctxt_in.next = 0;
	np->ctxt_in.saved_data =
		(void *)virt_to_phys(&np->active_rx_desc->descr);
	np->ctxt_in.saved_data_buf = np->active_rx_desc->descr.buf;
}

static inline int crisv32_eth_tx_ring_full(struct crisv32_ethernet_local *np)
{
	crisv32_eth_descr *active = np->active_tx_desc;

	if (active == np->catch_tx_desc)
		return 1;
	return 0;
}

static void crisv32_eth_reset_tx_ring(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	/* free un-handled tx packets */
	while (np->txpackets || np->catch_tx_desc != np->active_tx_desc) {
		np->txpackets--;
		if (np->catch_tx_desc->skb)
			dev_kfree_skb(np->catch_tx_desc->skb);

		np->catch_tx_desc->skb = 0;
		np->catch_tx_desc =
			phys_to_virt((int)np->catch_tx_desc->descr.next);
	}

	WARN_ON(np->txpackets != 0);
	np->txpackets = 0;

	/* reset tx-ring */
	np->dma_tx_descr_list[0].descr.buf =
		np->dma_tx_descr_list[0].descr.after = 0;
	np->dma_tx_descr_list[0].descr.eol = 1;

	np->active_tx_desc = &np->dma_tx_descr_list[0];
	np->prev_tx_desc = &np->dma_tx_descr_list[NBR_TX_DESC - 1];
	np->catch_tx_desc = &np->dma_tx_descr_list[0];

	np->ctxt_out.next = 0;
	np->ctxt_out.saved_data =
		(void *)virt_to_phys(&np->dma_tx_descr_list[0].descr);

}

static void crisv32_eth_reset_rings(struct net_device *dev)
{
	crisv32_eth_reset_tx_ring(dev);
	crisv32_eth_reset_rx_ring(dev);
}

/*
 * Really advance the receive ring. RX interrupts must be off.
 */
static void __crisv32_eth_rx_ring_advance(struct crisv32_ethernet_local *np)
{
	if (np->newbuf)
		np->active_rx_desc->descr.buf = (void *) np->newbuf;
	np->active_rx_desc->descr.after =
		np->active_rx_desc->descr.buf + MAX_MEDIA_DATA_SIZE;
	np->active_rx_desc->descr.eol = 1;
	np->active_rx_desc->descr.in_eop = 0;
	np->active_rx_desc = phys_to_virt((int)np->active_rx_desc->descr.next);
	barrier();
	np->prev_rx_desc->descr.eol = 0;

	/* Workaround cache bug.  */
	flush_dma_descr(&np->prev_rx_desc->descr, 0);
	np->prev_rx_desc = phys_to_virt((int)np->prev_rx_desc->descr.next);
	flush_dma_descr(&np->prev_rx_desc->descr, 1);
}

/*
 * Advance the receive ring. RX interrupts must be off.
 */
static inline void
crisv32_eth_rx_ring_advance(struct crisv32_ethernet_local *np)
{
	/*
	 * When the input DMA reaches eol precaution must be taken, otherwise
	 * the DMA could stop. The problem occurs if the eol flag is re-placed
	 * on the descriptor that the DMA stands on before the DMA proceed to
	 * the next descriptor. This case could, for example, happen if there
	 * is a traffic burst and then the network goes silent. To prevent this
	 * we make sure that we do not set the eol flag on the descriptor that
	 * the DMA stands on.
	 */
	unsigned long dma_pos;

	/* Get the current input dma position. */
	dma_pos = REG_RD_INT(dma, np->dma_in_inst, rw_saved_data);

	if (virt_to_phys(&np->active_rx_desc->descr) != dma_pos) {
		crisv32_eth_descr *cur, *nxt;

		/* Now really advance the ring one step.  */
		__crisv32_eth_rx_ring_advance(np);

		cur = np->active_rx_desc;
		nxt = (void *)phys_to_virt((unsigned long)cur->descr.next);
		flush_dma_descr(&cur->descr, 0);
		flush_dma_descr(&nxt->descr, 0);
		if (!cur->descr.in_eop && nxt->descr.in_eop) {
			/* TODO: Investigate this more. The DMA seems to have
			   skipped a descriptor, possibly due to incoherence
			   between the CPU L1 cache and the DMA updates to the
			   descriptor.  */
			np->newbuf = (unsigned long) np->active_rx_desc->descr.buf;
			__crisv32_eth_rx_ring_advance(np);
		}
		/* flush after peek.  */
		flush_dma_descr(&cur->descr, 0);
		flush_dma_descr(&nxt->descr, 0);
	} else {
		/* delay the advancing of the ring.  */
		np->new_rx_package = 0;
	}
}

static void __init crisv32_eth_init_rings(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	int i;

	/* Initialise receive descriptors for interface. */
	for (i = 0; i < NBR_RX_DESC; i++) {
		struct sk_buff *skb = dev_alloc_skb(MAX_MEDIA_DATA_SIZE);

		np->dma_rx_descr_list[i].skb = skb;
		np->dma_rx_descr_list[i].descr.buf =
			(char*)virt_to_phys(skb->data);
		np->dma_rx_descr_list[i].descr.after =
		    (char*)virt_to_phys(skb->data + MAX_MEDIA_DATA_SIZE);

		np->dma_rx_descr_list[i].descr.eol = 0;
		np->dma_rx_descr_list[i].descr.in_eop = 0;
		np->dma_rx_descr_list[i].descr.next =
		    (void *) virt_to_phys(&np->dma_rx_descr_list[i + 1].descr);
	}
	/* bend the list into a ring */
	np->dma_rx_descr_list[NBR_RX_DESC - 1].descr.next =
		(void *) virt_to_phys(&np->dma_rx_descr_list[0].descr);

	/* Initialize transmit descriptors. */
	for (i = 0; i < NBR_TX_DESC; i++) {
		np->dma_tx_descr_list[i].descr.wait = 1;
		np->dma_tx_descr_list[i].descr.eol = 0;
		np->dma_tx_descr_list[i].descr.out_eop = 0;
		np->dma_tx_descr_list[i].descr.next =
			(void*)virt_to_phys(&np->dma_tx_descr_list[i+1].descr);
	}
	/* bend the list into a ring */
	np->dma_tx_descr_list[NBR_TX_DESC - 1].descr.next =
		(void *) virt_to_phys(&np->dma_tx_descr_list[0].descr);

	crisv32_eth_reset_rings(dev);
}

static void __init crisv32_init_leds(int ledgrp, struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	/* Use already allocated led grp if initialized */
	if (crisv32_leds[ledgrp] != NULL) {
		np->leds = crisv32_leds[ledgrp];
		return;
	}

	crisv32_leds[ledgrp] =
		kmalloc(sizeof(struct crisv32_eth_leds), GFP_KERNEL);

	crisv32_leds[ledgrp]->ledgrp = ledgrp;
	crisv32_leds[ledgrp]->led_active = 0;
	crisv32_leds[ledgrp]->ifisup[0] = 0;
	crisv32_leds[ledgrp]->ifisup[1] = 0;
	/* NOTE: Should this value be set to zero as the jiffies timer
	   can wrap? */
	crisv32_leds[ledgrp]->led_next_time = jiffies;

	timer_setup(&crisv32_leds[ledgrp]->clear_led_timer,
		    crisv32_clear_network_leds, 0);
	crisv32_leds[ledgrp]->dev = dev;

	spin_lock_init(&crisv32_leds[ledgrp]->led_lock);

	np->leds = crisv32_leds[ledgrp];
}

static int __init crisv32_ethernet_init(void)
{
	struct crisv32_ethernet_local *np;
	int ret = 0;

	printk("ETRAX FS 10/100MBit ethernet v0.01 (c)"
	       " 2003 Axis Communications AB\n");

{
	int iface0 = 0;


	if (!(crisv32_dev[iface0] = alloc_etherdev(sizeof *np)))
		return -ENOMEM;

	ret |= crisv32_ethernet_device_init(crisv32_dev[iface0]);

	crisv32_init_leds(CRIS_LED_GRP_NONE,crisv32_dev[iface0]);

	np = (struct crisv32_ethernet_local *) netdev_priv(crisv32_dev[iface0]);
	np->eth_inst = regi_eth0;
	np->dma_out_inst = regi_dma0;
	np->dma_in_inst = regi_dma1;

	np->mii_if.dev = crisv32_dev[iface0];
	np->mii_if.mdio_read = crisv32_eth_get_mdio_reg;
	np->mii_if.mdio_write = crisv32_eth_set_mdio_reg;
	np->mii_if.phy_id_mask = 0x1f;
	np->mii_if.reg_num_mask = 0x1f;

	np->use_leds = 1;
	np->autoneg_normal = 1;


	register_netdev(crisv32_dev[iface0]);

	/* Set up default MAC address */
	eth_hw_addr_set(crisv32_dev[iface0], default_mac_iface0.sa_data);
	crisv32_eth_set_mac_address(crisv32_dev[iface0], &default_mac_iface0);
	if (crisv32_eth_request_irqdma(crisv32_dev[iface0]))
		printk("%s: eth0 unable to allocate IRQ and DMA resources\n",
		       __func__);
	np->txpackets = 0;
	crisv32_eth_init_rings(crisv32_dev[iface0]);
	crisv32_eth_setup_controller(crisv32_dev[iface0]);
	ret |= crisv32_eth_init_phy(crisv32_dev[iface0]);
	if (ret) {
		unregister_netdev(crisv32_dev[iface0]);
		return ret;
	}
}

#ifdef CONFIG_ETRAX_ETHERNET_IFACE1
{
	int iface1 = 0;
	/* Default MAC address for interface 1.
	 * The real one will be set later. */
	static struct sockaddr default_mac_iface1 =
		{0, { {0x00, 0x40, 0x8C, 0xCD, 0x00, 0x01} } };

	if (crisv32_pinmux_alloc_fixed(pinmux_eth1))
		panic("Eth pinmux\n");

	/* interface 0 is always there */
	iface1++;
	if (!(crisv32_dev[iface1] = alloc_etherdev(sizeof *np)))
		return -ENOMEM;

	ret |= crisv32_ethernet_device_init(crisv32_dev[iface1]);

	crisv32_init_leds(CRIS_LED_GRP_NONE,crisv32_dev[iface1]);

	np = (struct crisv32_ethernet_local *) netdev_priv(crisv32_dev[iface1]);
	np->eth_inst = regi_eth1;
	np->dma_out_inst = regi_dma6;
	np->dma_in_inst = regi_dma7;

	np->mii_if.dev = crisv32_dev[iface1];
	np->mii_if.mdio_read = crisv32_eth_get_mdio_reg;
	np->mii_if.mdio_write = crisv32_eth_set_mdio_reg;
	np->mii_if.phy_id_mask = 0x1f;
	np->mii_if.reg_num_mask = 0x1f;


	register_netdev(crisv32_dev[iface1]);

	/* Set up default MAC address */
	eth_hw_addr_set(crisv32_dev[iface1], default_mac_iface1.sa_data);
	crisv32_eth_set_mac_address(crisv32_dev[iface1], &default_mac_iface1);

	if (crisv32_eth_request_irqdma(crisv32_dev[iface1]))
		printk("%s: eth1 unable to allocate IRQ and DMA resources\n",
		       __func__);
	np->txpackets = 0;
	crisv32_eth_init_rings(crisv32_dev[iface1]);
	crisv32_eth_setup_controller(crisv32_dev[iface1]);
	ret |= crisv32_eth_init_phy(crisv32_dev[iface1]);
	if (ret) {
		unregister_netdev(crisv32_dev[iface1]);
		return ret;
	}
}
#endif /* CONFIG_ETRAX_ETHERNET_IFACE1 */

	return ret;
}

static void crisv32_eth_tx_timeout(struct net_device *dev, unsigned int txqueue)
{
	crisv32_eth_do_tx_recovery(dev);
}

static const struct net_device_ops crisv32_netdev_ops = {
	.ndo_open = crisv32_eth_open,
	.ndo_stop = crisv32_eth_close,
	.ndo_start_xmit = crisv32_eth_send_packet,
	.ndo_set_rx_mode = crisv32_eth_set_rx_mode,
	.ndo_validate_addr = eth_validate_addr,
	.ndo_set_mac_address = crisv32_eth_set_mac_address,
	.ndo_eth_ioctl = crisv32_eth_ioctl,
	.ndo_get_stats = crisv32_get_stats,
	.ndo_tx_timeout = crisv32_eth_tx_timeout,
#ifdef CONFIG_NET_POLL_CONTROLLER
	.ndo_poll_controller = crisv32_netpoll,
#endif
	.ndo_set_config = crisv32_eth_set_config,
};

static int __init crisv32_ethernet_device_init(struct net_device *dev)
{
	struct crisv32_ethernet_local *np;

	dev->base_addr = 0;	/* Just to have something to show. */

	/* we do our own locking */
	dev->lltx = true;

	/* We use several IRQs and DMAs so just report 0 here. */
	dev->irq = 0;
	dev->dma = 0;

	/*
	 * Fill in our handlers so the network layer can talk to us in the
	 * future.
	 */
	dev->netdev_ops = &crisv32_netdev_ops;
	dev->ethtool_ops = &crisv32_ethtool_ops;
	dev->watchdog_timeo = HZ * 10;
	np = netdev_priv(dev);
	np->dev = dev;

	/*
	 * 8 skbs keeps the system very reponsive even under high load.
	 * At 64 the system locks, pretty much the same way as without NAPI.
	 *
	 * TODO: meassure with 2 interfaces
	 */
	netif_napi_add_weight(dev, &np->napi, crisv32_eth_poll, 8);

	spin_lock_init(&np->lock);
	spin_lock_init(&np->transceiver_lock);

	timer_setup(&np->receive_timer, receive_timeout, 0);

	INIT_WORK(&np->receive_work, receive_timeout_work);

	timer_setup(&np->transmit_timer, transmit_timeout, 0);

	return 0;
}

static int crisv32_eth_open(struct net_device *dev)
{
	struct sockaddr mac_addr;
	unsigned long flags;
	reg_dma_rw_ack_intr ack_intr = { .data = 1, .in_eop = 1 };
	reg_eth_rw_clr_err clr_err = {.clr = regk_eth_yes};
	/*
	 * dont interrupt us at any stat counter thresholds, only at urun
	 * and exc_col.
	 */
	int intr_mask_nw = 0x1800;
	int eth_ack_intr = 0xffff;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	napi_enable(&np->napi);

	spin_lock_irqsave(&np->lock, flags);
	crisv32_disable_tx_ints(np);
	crisv32_disable_rx_ints(np);

	REG_WR(eth, np->eth_inst, rw_clr_err, clr_err);
	REG_WR_INT(eth, np->eth_inst, rw_ack_intr, eth_ack_intr);
	REG_WR_INT(eth, np->eth_inst, rw_intr_mask, intr_mask_nw);
	crisv32_eth_reset_rings(dev);

	/* Give the hardware an idea of what MAC address we want. */
	memcpy(mac_addr.sa_data, dev->dev_addr, dev->addr_len);
	crisv32_eth_set_mac_address(dev, &mac_addr);

	/* Enable irq and make sure that the irqs are cleared. */
	REG_WR(dma, np->dma_out_inst, rw_ack_intr, ack_intr);
	REG_WR(dma, np->dma_in_inst, rw_ack_intr, ack_intr);

	crisv32_disconnect_eth_rx_dma(np);

	/* Prepare input DMA. */
	DMA_RESET(np->dma_in_inst);
	DMA_ENABLE(np->dma_in_inst);
	DMA_START_CONTEXT(np->dma_in_inst, virt_to_phys(&np->ctxt_in));
	DMA_CONTINUE(np->dma_in_inst);
	crisv32_enable_rx_ints(np);
	crisv32_start_receiver(np);

	/* Prepare output DMA. */
	DMA_RESET(np->dma_out_inst);
	DMA_ENABLE(np->dma_out_inst);
	crisv32_connect_eth_rx_dma(np);

	netif_start_queue(dev);
	crisv32_enable_tx_ints(np);

	if (!np->fixed_phy) {
		/* Start duplex/speed timers */
		if (!timer_pending(&np->speed_timer))
			add_timer(&np->speed_timer);
		if (!timer_pending(&np->duplex_timer))
			add_timer(&np->duplex_timer);
	}

	spin_unlock_irqrestore(&np->lock, flags);
	/*
	 * We are now ready to accept transmit requests from the queueing
	 * layer of the networking.
	 */
	np->link = 1;
	netif_carrier_on(dev);

	return 0;
}

static int crisv32_eth_close(struct net_device *dev)
{
	reg_dma_rw_ack_intr ack_intr = {0};

	struct crisv32_ethernet_local *np = netdev_priv(dev);
	unsigned long flags;

	/* these may sleep or wait for a handler that takes np->lock */
	netif_stop_queue(dev);
	timer_delete_sync(&np->receive_timer);
	cancel_work_sync(&np->receive_work);
	timer_delete_sync(&np->receive_timer);
	napi_disable(&np->napi);
	timer_delete_sync(&np->transmit_timer);
	if (!np->fixed_phy) {
		/* Stop speed/duplex timers */
		timer_delete_sync(&np->speed_timer);
		timer_delete_sync(&np->duplex_timer);
	}

	spin_lock_irqsave(&np->lock, flags);

	/* stop the receiver before the DMA channels to avoid overruns. */
	crisv32_disable_rx_ints(np);
	crisv32_stop_receiver(np);

	/* Reset the TX DMA in case it has hung on something. */
	DMA_RESET(np->dma_in_inst);

	/* Stop DMA */
	DMA_STOP(np->dma_in_inst);
	DMA_STOP(np->dma_out_inst);

	/* Disable irq and make sure that the irqs are cleared. */
	crisv32_disable_tx_ints(np);
	ack_intr.data = 1;
	REG_WR(dma, np->dma_out_inst, rw_ack_intr, ack_intr);

	ack_intr.in_eop = 1;
	REG_WR(dma, np->dma_in_inst, rw_ack_intr, ack_intr);

	np->sender_started = 0;
	spin_unlock_irqrestore(&np->lock, flags);

	/* Update the statistics. */
	update_rx_stats(np);
	update_tx_stats(np);

	return 0;
}

static int crisv32_eth_set_mac_address(struct net_device *dev, void *vpntr)
{
	static int first = 1;

	const u8 *addr = ((struct sockaddr *)vpntr)->sa_data;

	reg_eth_rw_ma0_lo ma0_lo =
	  { addr[0] | (addr[1] << 8) | (addr[2] << 16) | (addr[3] << 24)};

	reg_eth_rw_ma0_hi ma0_hi = { addr[4] | (addr[5] << 8) };

	struct crisv32_ethernet_local *np = netdev_priv(dev);

	/* Remember the address. */
	eth_hw_addr_set(dev, addr);

	/*
	 * Write the address to the hardware.
	 * Note the way the address is wrapped:
	 * ma0_l0 = a0_0 | (a0_1 << 8) | (a0_2 << 16) | (a0_3 << 24);
	 * ma0_hi = a0_4 | (a0_5 << 8);
	 */
	REG_WR(eth, np->eth_inst, rw_ma0_lo, ma0_lo);
	REG_WR(eth, np->eth_inst, rw_ma0_hi, ma0_hi);

	if (first) {
		netdev_info(dev, "changed MAC to %pM\n", dev->dev_addr);
		first = 0;
	}

	return 0;
}

static irqreturn_t crisv32rx_eth_interrupt(int irq, void *dev_id)
{
	struct net_device *dev = (struct net_device *) dev_id;
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	reg_dma_r_masked_intr masked_in;

	masked_in = REG_RD(dma, np->dma_in_inst, r_masked_intr);

	if (masked_in.in_eop) {
		reg_dma_rw_ack_intr ack_intr = {0};

		/*
		 * Ack the rx irq even if we are not prepared to start
		 * polling. This is needed to handle incomming packets
		 * during the stop sequence.
		 */
		ack_intr.in_eop = 1;
		REG_WR(dma, np->dma_in_inst, rw_ack_intr, ack_intr);

		mod_timer(&np->receive_timer, jiffies + HZ);
		np->do_rx_recovery = 0;

		if (napi_schedule_prep(&np->napi)) {
			crisv32_disable_rx_ints(np);
			crisv32_disable_tx_ints(np);
			/* put us onto the poll list */
			__napi_schedule(&np->napi);
		}
	} else {
		/* Unexpected, ACK it and hope for the best.  */
		reg_dma_rw_ack_intr ack_intr = {
			.group = 1,
			.ctxt = 1,
			.data = 1,
			.in_eop = 0,
			.stream_cmd = 1,
			.dummy1 = ~0
		};
		REG_WR(dma, np->dma_in_inst, rw_ack_intr, ack_intr);
	}

	return IRQ_HANDLED;
}

static inline void crisv32_eth_roll_tx_timer(struct crisv32_ethernet_local *np)
{
	/* If there are more packets in the ring, roll the tx timer.  */
	if (np->txpackets) {
		/* Eth pause frames may halt us for up to 320ms (100mbit).  */
		unsigned long timeout = jiffies + (HZ / 3) + 1;
		mod_timer(&np->transmit_timer, timeout);
	}
	else
		timer_delete(&np->transmit_timer);
}

/* Call with np->lock held.  */
static void _crisv32_tx_ring_advance(struct crisv32_ethernet_local *np,
				     int cleanup)
{
	reg_dma_rw_stat stat;
	dma_descr_data *dma_pos;
	struct net_device *dev = np->dev;
	int eol;

	/* Get the current output dma position. */
	dma_pos = phys_to_virt(REG_RD_INT(dma, np->dma_out_inst, rw_data));
	stat = REG_RD(dma, np->dma_out_inst, rw_stat);
	eol = stat.list_state == regk_dma_data_at_eol;
	if (cleanup || eol)
		dma_pos = &np->active_tx_desc->descr;

	/* Take care of transmited dma descriptors and report sent packet. */
	while (np->txpackets && (&np->catch_tx_desc->descr != dma_pos)) {
		/* Update sent packet statistics. */
		np->stats.tx_bytes += np->catch_tx_desc->skb->len;
		np->stats.tx_packets++;

		dev_kfree_skb_any(np->catch_tx_desc->skb);
		np->catch_tx_desc->skb = 0;
		np->txpackets--;
		np->catch_tx_desc->descr.buf = 0;
		np->catch_tx_desc =
			phys_to_virt((int)np->catch_tx_desc->descr.next);
		np->do_tx_recovery = 0;
		np->retrans = 0;

		netif_wake_queue(dev);
	}
}

static inline void crisv32_tx_ring_advance(struct crisv32_ethernet_local *np)
{
	unsigned long flags;

	spin_lock_irqsave(&np->lock, flags);
	_crisv32_tx_ring_advance(np, 0);
	crisv32_eth_roll_tx_timer(np);
	spin_unlock_irqrestore(&np->lock, flags);
}

static inline int crisv32_tx_complete(struct crisv32_ethernet_local *np)
{
	reg_dma_rw_ack_intr ack_intr = { .data = 1 };
	reg_dma_r_intr ints;
	int r = 0;

	/* We are interested in the unmasked raw interrupt source here. When
	   polling with tx interrupts masked off we still want to do
	   tx completition when the DMA makes progress.  */
	ints = REG_RD(dma, np->dma_out_inst, r_intr);
	if (ints.data)
	{
		/* ack the interrupt, if it was active */
		REG_WR(dma, np->dma_out_inst, rw_ack_intr, ack_intr);
		crisv32_tx_ring_advance(np);
		r = 1;
	}
	return r;
}

static irqreturn_t crisv32tx_eth_interrupt(int irq, void *dev_id)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev_id);

	crisv32_tx_complete(np);
	return IRQ_HANDLED;
}


/* Update receive errors. */
static void
update_rx_stats(struct crisv32_ethernet_local *np)
{
	reg_eth_rs_rec_cnt r;

	r = REG_RD(eth, np->eth_inst, rs_rec_cnt);

	np->stats.rx_over_errors += r.congestion;
	np->stats.rx_crc_errors += r.crc_err;
	np->stats.rx_frame_errors += r.align_err;
	np->stats.rx_length_errors += r.oversize;
	np->stats.rx_errors += r.crc_err + r.align_err +
			r.oversize + r.congestion;
}

/* Update transmit errors. */
static void update_tx_stats(struct crisv32_ethernet_local *np)
{
	reg_eth_rs_tr_cnt r;
	reg_eth_rs_phy_cnt rp;

	r = REG_RD(eth, np->eth_inst, rs_tr_cnt);
	rp = REG_RD(eth, np->eth_inst, rs_phy_cnt);

	/* r.deferred is not good for counting collisions because it also
	   includes frames that have to wait for the interframe gap. That
	   means we get deferred frames even when in full duplex.
	   Here we don't actually count the number of collisions that
	   occured (artpec3 seems to lack such a counter), instead we count
	   the number of frames that collide once or more.  */
	np->stats.collisions += r.mult_col + r.single_col;
	np->stats.tx_window_errors += r.late_col;
	np->stats.tx_carrier_errors += rp.carrier_loss;

	/* Ordinary collisions are not errors, they are just part of
	   ethernet's bus arbitration and congestion control mechanisms.
	   Late collisions are serious errors though.  */
	np->stats.tx_errors += r.late_col;
}

/* Get current statistics. */
static struct net_device_stats *crisv32_get_stats(struct net_device *dev)
{
	unsigned long flags;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	spin_lock_irqsave(&np->lock, flags);

	update_rx_stats(np);
	update_tx_stats(np);

	spin_unlock_irqrestore(&np->lock, flags);

	return &np->stats;
}

/* Check for network errors. This acknowledge the received interrupt. */
static irqreturn_t crisv32nw_eth_interrupt(int irq, void *dev_id)
{
	struct net_device *dev = (struct net_device *) dev_id;
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	reg_eth_r_masked_intr intr_mask;
	int ack_intr = 0xffff;
	reg_eth_rw_clr_err clr_err;

	intr_mask = REG_RD(eth, np->eth_inst, r_masked_intr);


	/*
	 * Check for underrun and/or excessive collisions. Note that the
	 * rw_clr_err register clears both underrun and excessive collision
	 * errors, so there's no need to check them separately.
	 */
	if (np->sender_started
	    && (intr_mask.urun || intr_mask.exc_col)) {
		unsigned long flags;

		/* Underrun are considered to be tx-errors.  */
		np->stats.tx_errors += intr_mask.urun;
		np->stats.tx_fifo_errors += intr_mask.urun;

		/*
		 * Protect against the tx-interrupt messing with
		 * the tx-ring.
		 */
		spin_lock_irqsave(&np->lock, flags);

		/* DMA should have stopped now, eat from the ring before
		   removing anything due to tx errors.  */
		_crisv32_tx_ring_advance(np, 0);

		/*
		 * Drop packets after 15 retries.
		 * TODO: Add backoff.
		 */
		if (np->retrans > 15 && np->txpackets) {
			dev_kfree_skb_irq(np->catch_tx_desc->skb);
			np->catch_tx_desc->skb = 0;
			np->catch_tx_desc->descr.buf = 0;
			np->catch_tx_desc =
				phys_to_virt((int)
					     np->catch_tx_desc->descr.next);
			flush_dma_descr(&np->catch_tx_desc->descr, 0);

			np->txpackets--;
			np->retrans = 0;
			netif_wake_queue(dev);
			np->stats.tx_dropped++;
		}
		np->ctxt_out.next = 0;
		if (np->txpackets) {
			np->retrans++;
			np->ctxt_out.saved_data = (void *)
				virt_to_phys(&np->catch_tx_desc->descr);
			np->ctxt_out.saved_data_buf =
				np->catch_tx_desc->descr.buf;
			WARN_ON(!np->ctxt_out.saved_data_buf);
			flush_dma_descr(&np->catch_tx_desc->descr, 0);
			cris_flush_cache_range(&np->ctxt_out,
					       sizeof np->ctxt_out);

			/* restart the DMA */
			DMA_START_CONTEXT(np->dma_out_inst,
					  (int) virt_to_phys(&np->ctxt_out));
			np->sender_started = 1;
		}
		else {
			/* Load dummy context but do not load the data
			   descriptor nor start the burst. This brings the
			   buggy eth transmitter back in sync with the DMA
			   avoiding malformed frames.  */
			REG_WR(dma, np->dma_out_inst, rw_group_down,
			       (int) virt_to_phys(&np->ctxt_out));
			DMA_WR_CMD(np->dma_out_inst, regk_dma_load_c);
			np->sender_started = 0;
		}
		crisv32_eth_roll_tx_timer(np);
		spin_unlock_irqrestore(&np->lock, flags);
	}

	ack_intr = *(u32 *)&intr_mask;
	REG_WR_INT(eth, np->eth_inst, rw_ack_intr, ack_intr);
	clr_err.clr = 1;
	REG_WR(eth, np->eth_inst, rw_clr_err, clr_err);

	update_rx_stats(np);
	update_tx_stats(np);

	return IRQ_HANDLED;
}

/* We have a good packet(s), get it/them out of the buffers. */
static int crisv32_eth_receive_packet(struct net_device *dev)
{
	int length;
	struct sk_buff *skb;
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	struct sk_buff *tmp;
	unsigned long flags;

	DEBUG(printk("crisv32_receive_packet\n"));

	/* Roll the rx bug timer.  */
	mod_timer(&np->receive_timer, jiffies + HZ);

	/* Activate LED */
	spin_lock_irqsave(&np->leds->led_lock, flags);
	if (!np->leds->led_active && time_after(jiffies,
						np->leds->led_next_time)) {
		/* light the network leds depending on the current speed. */
		crisv32_set_network_leds(CRIS_LED_ACTIVITY, dev);

		/* Set the earliest time we may clear the LED */
		np->leds->led_next_time = jiffies + NET_FLASH_TIME;
		np->leds->led_active = 1;
		np->leds->dev = dev;
		mod_timer(&np->leds->clear_led_timer, jiffies + HZ/10);
	}
	spin_unlock_irqrestore(&np->leds->led_lock, flags);

	/* Discard CRC (4 bytes). */
	length = (np->active_rx_desc->descr.after) -
		(np->active_rx_desc->descr.buf) - 4;

	tmp = dev_alloc_skb(MAX_MEDIA_DATA_SIZE);
	if (!tmp) {
		np->stats.rx_errors++;
		printk(KERN_NOTICE "%s: memory squeeze,"
		       " dropping packet.",
		       dev->name);
		return 0;
	}
	skb = np->active_rx_desc->skb;
	np->active_rx_desc->skb = tmp;
	skb_put(skb, length);

	np->newbuf = virt_to_phys(np->active_rx_desc->skb->data);

	skb->dev = dev;
	skb->protocol = eth_type_trans(skb, dev);
	skb->ip_summed = CHECKSUM_NONE;

	np->stats.multicast += skb->pkt_type == PACKET_MULTICAST;
	/* Send the packet to the upper layer. */
	netif_receive_skb(skb);
	np->last_rx_desc =
		phys_to_virt((int)
			     np->last_rx_desc->descr.next);

	/* Forward rotate the receive ring.  */
	crisv32_eth_rx_ring_advance(np);
	return length;
}

/* Must be called with the np-lock held.  */
static void
__crisv32_eth_restart_rx_dma(struct net_device* dev,
			     struct crisv32_ethernet_local *np)
{
	reg_dma_rw_ack_intr ack_intr = {0};
	reg_dma_rw_stream_cmd dma_sc = {0};
	reg_dma_rw_stat stat;
	int resets = 0;
	reg_eth_rw_intr_mask eth_intr_mask;

	np->rx_dma_restarts++;

	/* Bring down the receiver.  */
	crisv32_disable_rx_ints(np);
	crisv32_disconnect_eth_rx_dma(np);

	/* Stop DMA and ack possible ints.  */
	DMA_STOP(np->dma_in_inst);
	ack_intr.in_eop = 1;
	REG_WR(dma, np->dma_in_inst, rw_ack_intr, ack_intr);

	crisv32_stop_receiver(np);

	/* Disable overrun interrupts while receive is shut off. */
	eth_intr_mask = REG_RD(eth, np->eth_inst, rw_intr_mask);
	eth_intr_mask.orun = regk_eth_no;
	REG_WR(eth, np->eth_inst, rw_intr_mask, eth_intr_mask);
	/* ACK overrun.  */
	REG_WR_INT(eth, np->eth_inst, rw_ack_intr, 0x400);

	crisv32_eth_reset_rx_ring(dev);
  reset:
	/* TODO: if nr resets grows to high we should reboot.  */
	if (resets++ > 0)
		printk("reset DMA %d.\n", resets);

	DMA_RESET(np->dma_in_inst);
	/* Wait for the channel to reset.  */
	do {
		stat = REG_RD(dma, np->dma_in_inst, rw_stat);
	} while (stat.mode != regk_dma_rst);

	/* Now bring the rx path back up.  */
	DMA_ENABLE(np->dma_in_inst);
	if (dma_wait_busy(np->dma_in_inst, 100))
		goto reset;


//	DMA_START_CONTEXT(np->dma_in_inst, virt_to_phys(&np->ctxt_in));
	REG_WR_INT(dma, np->dma_in_inst, rw_group_down, (int)&np->ctxt_in);

//	DMA_WR_CMD(np->dma_in_inst, regk_dma_load_c);
	dma_sc.cmd = (regk_dma_load_c);
	REG_WR(dma, np->dma_in_inst, rw_stream_cmd, dma_sc);
	if (dma_wait_busy(np->dma_in_inst, 100))
		goto reset;

//	DMA_WR_CMD(np->dma_in_inst, regk_dma_load_d | regk_dma_burst);
	dma_sc.cmd = (regk_dma_load_d | regk_dma_burst);
	REG_WR(dma, np->dma_in_inst, rw_stream_cmd, dma_sc);

	if (dma_wait_busy(np->dma_in_inst, 100))
		goto reset;

	/* Now things get critical again. Don't give us any interrupts until
	   the following sequence is complete.  */
	DMA_CONTINUE(np->dma_in_inst);
	np->overrun_set = 0;
	crisv32_enable_rx_ints(np);
	crisv32_start_receiver(np);

	/* Reenable overrun interrupts when receive is started again. */
	eth_intr_mask = REG_RD(eth, np->eth_inst, rw_intr_mask);
	eth_intr_mask.orun = regk_eth_yes;
	REG_WR(eth, np->eth_inst, rw_intr_mask, eth_intr_mask);

	crisv32_connect_eth_rx_dma(np);
}


/*
 * Is there work to do in the rx-path?
 */
static inline int crisv32_has_rx_work(struct crisv32_ethernet_local *np,
				      dma_descr_data *active)
{
	int mw;
	mw = (active->in_eop && np->new_rx_package);
	return mw;
}

static void crisv32_eth_do_rx_recovery(struct net_device* dev,
				       struct crisv32_ethernet_local *np)
{
	unsigned long flags;
	static int r = 0;

	r++;

	napi_disable(&np->napi);

	/* Bring down the receiver.  */
	spin_lock_irqsave(&np->lock, flags);
	if (!np->do_rx_recovery)
		goto done;

	np->rx_dma_timeouts++;

	__crisv32_eth_restart_rx_dma(dev, np);

	np->do_rx_recovery = 0;
  done:
	spin_unlock_irqrestore(&np->lock, flags);

	napi_enable(&np->napi);

	WARN_ON(r != 1);
	r--;
}

static void receive_timeout_work(struct work_struct* work)
{
	struct dma_descr_data* descr;
	struct dma_descr_data* descr2;
	struct crisv32_ethernet_local *np =
		container_of(work, struct crisv32_ethernet_local, receive_work);
	struct net_device *dev = np->dev;
	reg_eth_r_intr intr_mask;

	descr = &np->active_rx_desc->descr;
	descr2 = phys_to_virt(REG_RD_INT(dma, np->dma_in_inst, rw_data));

	intr_mask = REG_RD(eth, np->eth_inst, r_intr);

	if (!np->overrun_set
	    && !intr_mask.orun
	    && !descr->in_eop
	    && !descr2->in_eop)
		return;

	crisv32_eth_do_rx_recovery(dev, np);
}

static void receive_timeout(struct timer_list *t)
{
	struct crisv32_ethernet_local *np =
		timer_container_of(np, t, receive_timer);

	np->do_rx_recovery++;
	schedule_work(&np->receive_work);
	mod_timer(&np->receive_timer, jiffies + 1*HZ);
}

static void transmit_timeout(struct timer_list *t)
{
	struct crisv32_ethernet_local *np =
		timer_container_of(np, t, transmit_timer);

	crisv32_eth_do_tx_recovery(np->dev);
}

/*
 * NAPI poll
 *
 * We are allowed to pull up to budget number of frames from the rx ring.
 * If we are done, remove us from the poll list and re-enable rx interrupts.
 * Always return number of pulled frames from the rx ring.
 */
static int crisv32_eth_poll(struct napi_struct *napi, int budget)
{
	struct crisv32_ethernet_local *np;
	int work_done = 0;
	int morework;
	int rx_bytes = 0;
	reg_dma_rw_ack_intr ack_intr = {0};

	np = container_of(napi, struct crisv32_ethernet_local, napi);
	crisv32_disable_eth_ints(np);
	np->napi_processing = 1;
	ack_intr.in_eop = 1;

	if (np->new_rx_package == 0) {
		/*
		 * In the previous round we pulled a packet from the ring but
		 * we didn't advance the ring due to hw DMA bug. Try to do it
		 * now.
		 */
		np->new_rx_package = 1;
		crisv32_eth_rx_ring_advance(np);
	}

	morework = crisv32_has_rx_work(np, &np->active_rx_desc->descr);

	/* See if tx needs attention.  */
	crisv32_tx_complete(np);

	while (morework)
	{
		rx_bytes += crisv32_eth_receive_packet(np->dev);
		work_done++;

		/* Ack irq and restart rx dma */
		REG_WR(dma, np->dma_in_inst, rw_ack_intr, ack_intr);
		DMA_CONTINUE_DATA(np->dma_in_inst);

		if (unlikely(work_done >= budget))
			break;

		/* See if tx needs attention.  */
		crisv32_tx_complete(np);

		morework = crisv32_has_rx_work(np, &np->active_rx_desc->descr);
	}
	crisv32_enable_eth_ints(np);

	if (!morework) {
		np->napi_processing = 0;
		if (irqs_disabled())
			printk("WARNING: %s irqs disabled!\n", __func__);

		if (work_done < budget) {
			/* first mark as done, then enable irq's */
			napi_complete_done(napi, work_done);
			crisv32_enable_rx_ints(np);
			crisv32_enable_tx_ints(np);
		}
	}
	np->napi_processing = 0;

	np->stats.rx_bytes += rx_bytes;
	np->stats.rx_packets += work_done;
	update_rx_stats(np);
	return work_done;
}

/*
 * This function (i.e. hard_start_xmit) is protected from concurent calls by a
 * spinlock (xmit_lock) in the net_device structure.
 */
static netdev_tx_t
crisv32_eth_send_packet(struct sk_buff *skb, struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	unsigned char *buf = skb->data;
	unsigned long flags;

	/*
	 * Need to disable irq to avoid updating pointer in interrupt while
	 * sending packets.
	 */
	spin_lock_irqsave(&np->lock, flags);

	np->active_tx_desc->skb = skb;
	crisv32_eth_hw_send_packet(buf, skb->len, np);

	/* Stop queue if full. */
	if (crisv32_eth_tx_ring_full(np))
		netif_stop_queue(dev);

	np->txpackets++;
	crisv32_eth_roll_tx_timer(np);
	spin_unlock_irqrestore(&np->lock, flags);

	spin_lock_irqsave(&np->leds->led_lock, flags);
	if (!np->leds->led_active && time_after(jiffies,
						np->leds->led_next_time)) {
		/* light the network leds depending on the current speed. */
		crisv32_set_network_leds(CRIS_LED_ACTIVITY, dev);

		/* Set the earliest time we may clear the LED */
		np->leds->led_next_time = jiffies + NET_FLASH_TIME;
		np->leds->led_active = 1;
		np->leds->dev = dev;
		mod_timer(&np->leds->clear_led_timer, jiffies + HZ/10);
	}
	spin_unlock_irqrestore(&np->leds->led_lock, flags);

	return NETDEV_TX_OK;
}


static void
crisv32_eth_hw_send_packet(unsigned char *buf, int length, void *priv)
{
	struct crisv32_ethernet_local *np =
		(struct crisv32_ethernet_local *) priv;

	/* Configure the tx dma descriptor. */
	np->active_tx_desc->descr.buf = (unsigned char *)virt_to_phys(buf);

	np->active_tx_desc->descr.after = np->active_tx_desc->descr.buf +
		length;
	np->active_tx_desc->descr.intr = 1;
	np->active_tx_desc->descr.out_eop = 1;

	/* Move eol. */
	np->active_tx_desc->descr.eol = 1;
	flush_dma_descr(&np->active_tx_desc->descr, 1);

	if (np->sender_started)
		WARN_ON(!np->prev_tx_desc->descr.eol);
	np->prev_tx_desc->descr.eol = 0;
	flush_dma_descr(&np->prev_tx_desc->descr, 0);

	/* Update pointers. */
	np->prev_tx_desc = np->active_tx_desc;
	np->active_tx_desc = phys_to_virt((int)np->active_tx_desc->descr.next);

	/* Start DMA. */
	crisv32_start_dma_out(np);
}

static void crisv32_start_dma_out(struct crisv32_ethernet_local *np)
{
	if (!np->sender_started) {
		/* Start DMA for the first time. */
		np->ctxt_out.saved_data =
			(void *)virt_to_phys(&np->prev_tx_desc->descr);
		np->ctxt_out.saved_data_buf = np->prev_tx_desc->descr.buf;
		WARN_ON(!np->ctxt_out.saved_data_buf);

		cris_flush_cache_range(&np->ctxt_out, sizeof np->ctxt_out);
		REG_WR(dma, np->dma_out_inst, rw_group_down,
		       (int) virt_to_phys(&np->ctxt_out));
		DMA_WR_CMD(np->dma_out_inst, regk_dma_load_c);
		DMA_WR_CMD(np->dma_out_inst, regk_dma_load_d | regk_dma_burst);
		np->sender_started = 1;
	} else {
		DMA_CONTINUE_DATA(np->dma_out_inst);
	}
}

/*
 * Bring the transmitter back to life.
 */
static void
crisv32_eth_do_tx_recovery(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	reg_eth_rw_clr_err clr_err;
	reg_dma_rw_stat stat = {0};
	unsigned long flags;
	/* ACK urun and exc_col.  */
	int ack_intr = 0x1800;
	int do_full;

	/* Give the tx recovery some time without link state polling.  */
	if (!np->fixed_phy)
		mod_timer(&np->speed_timer, jiffies + 4 * HZ);

	np->tx_dma_restarts++;

	spin_lock_irqsave(&np->lock, flags);

	do_full = 1;
	update_tx_stats(np);

	/* Cancel ongoing frame.  */
	crisv32_eth_tx_cancel_frame(np);

	/* In case TR 125 just hit us.  */
	DMA_WR_CMD(np->dma_out_inst, regk_dma_ack_pkt);
	dma_wait_busy(np->dma_out_inst, 100);

	/* At this point, the transmit block should be idle or waiting for us
	   to clear the excessive collision error. Let's reset the DMA.  */
	DMA_STOP(np->dma_out_inst);

	crisv32_disconnect_eth_tx_dma(np);

	/* Eat from the tx ring.  */
	_crisv32_tx_ring_advance(np, 1);
	np->do_tx_recovery++;

	DMA_RESET(np->dma_out_inst);
	do {
		stat = REG_RD(dma, np->dma_out_inst, rw_stat);
	} while (stat.mode != regk_dma_rst);

	/* Next packet will restart output DMA. */
	np->sender_started = 0;

	crisv32_enable_tx_ints(np);

	DMA_ENABLE(np->dma_out_inst);
	DMA_CONTINUE(np->dma_out_inst);

	/* Clear pending errors.  */
	REG_WR_INT(eth, np->eth_inst, rw_ack_intr, ack_intr);
	clr_err.clr = 1;
	REG_WR(eth, np->eth_inst, rw_clr_err, clr_err);

	/* Do a full reset of the MAC block.  */
	if (do_full) {
		np->tx_mac_resets++;
		crisv32_eth_reset(np);
	}

	crisv32_connect_eth_tx_dma(np);

	if (np->txpackets) {
		WARN_ON(!np->catch_tx_desc->skb);
		np->catch_tx_desc->descr.intr = 1;
		np->catch_tx_desc->descr.out_eop = 1;

		/* Start DMA for the first time. */
		np->ctxt_out.saved_data =
			(void *)virt_to_phys(&np->catch_tx_desc->descr);
		np->ctxt_out.saved_data_buf = np->catch_tx_desc->descr.buf;
		WARN_ON(!np->ctxt_out.saved_data_buf);
		flush_dma_descr(&np->catch_tx_desc->descr, 0);
		cris_flush_cache_range(&np->ctxt_out, sizeof np->ctxt_out);

		REG_WR(dma, np->dma_out_inst, rw_group_down,
		       (int) virt_to_phys(&np->ctxt_out));
		DMA_WR_CMD(np->dma_out_inst, regk_dma_load_c);
		DMA_WR_CMD(np->dma_out_inst, regk_dma_load_d | regk_dma_burst);
		crisv32_eth_roll_tx_timer(np);
		np->sender_started = 1;
	}

	if (np->txpackets && crisv32_eth_tx_ring_full(np))
		netif_stop_queue(dev);
	else
		netif_wake_queue(dev);

	spin_unlock_irqrestore(&np->lock, flags);
}

/*
 * Set or clear the multicast filter for this adaptor.
 * num_addrs == -1	Promiscuous mode, receive all packets
 * num_addrs == 0	Normal mode, clear multicast list
 * num_addrs > 0	Multicast mode, receive normal and MC packets,
 *			and do best-effort filtering.
 */
static void crisv32_eth_set_rx_mode(struct net_device *dev)
{
	int num_addr = netdev_mc_count(dev);
	unsigned long int lo_bits;
	unsigned long int hi_bits;
	reg_eth_rw_rec_ctrl rec_ctrl = {0};
	reg_eth_rw_ga_lo ga_lo = {0};
	reg_eth_rw_ga_hi ga_hi = {0};
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	if (dev->flags & IFF_PROMISC) {
		/* Promiscuous mode. */
		lo_bits = 0xfffffffful;
		hi_bits = 0xfffffffful;

		/* Enable individual receive. */
		rec_ctrl = (reg_eth_rw_rec_ctrl) REG_RD(eth, np->eth_inst,
							rw_rec_ctrl);
		rec_ctrl.individual = regk_eth_yes;
		REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
	} else if (dev->flags & IFF_ALLMULTI) {
		/* Enable all multicasts. */
		lo_bits = 0xfffffffful;
		hi_bits = 0xfffffffful;

		/* Disable individual receive */
		rec_ctrl =
		  (reg_eth_rw_rec_ctrl) REG_RD(eth, np->eth_inst, rw_rec_ctrl);
		rec_ctrl.individual = regk_eth_no;
		REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
	} else if (num_addr == 0) {
		/* Normal, clear the mc list. */
		lo_bits = 0x00000000ul;
		hi_bits = 0x00000000ul;

		/* Disable individual receive */
		rec_ctrl =
		  (reg_eth_rw_rec_ctrl) REG_RD(eth, np->eth_inst, rw_rec_ctrl);
		rec_ctrl.individual = regk_eth_no;
		REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
	} else {
		/* MC mode, receive normal and MC packets. */
		char hash_ix;
		struct netdev_hw_addr *ha;
		char *baddr;
		lo_bits = 0x00000000ul;
		hi_bits = 0x00000000ul;

		netdev_for_each_mc_addr(ha, dev) {
			/* Calculate the hash index for the GA registers. */
			hash_ix = 0;
			baddr = ha->addr;
			hash_ix ^= (*baddr) & 0x3f;
			hash_ix ^= ((*baddr) >> 6) & 0x03;
			++baddr;
			hash_ix ^= ((*baddr) << 2) & 0x03c;
			hash_ix ^= ((*baddr) >> 4) & 0xf;
			++baddr;
			hash_ix ^= ((*baddr) << 4) & 0x30;
			hash_ix ^= ((*baddr) >> 2) & 0x3f;
			++baddr;
			hash_ix ^= (*baddr) & 0x3f;
			hash_ix ^= ((*baddr) >> 6) & 0x03;
			++baddr;
			hash_ix ^= ((*baddr) << 2) & 0x03c;
			hash_ix ^= ((*baddr) >> 4) & 0xf;
			++baddr;
			hash_ix ^= ((*baddr) << 4) & 0x30;
			hash_ix ^= ((*baddr) >> 2) & 0x3f;

			hash_ix &= 0x3f;

			if (hash_ix > 32)
				hi_bits |= (1 << (hash_ix - 32));
			else
				lo_bits |= (1 << hash_ix);
		}

		/* Disable individual receive. */
		rec_ctrl =
		  (reg_eth_rw_rec_ctrl) REG_RD(eth, np->eth_inst, rw_rec_ctrl);
		rec_ctrl.individual = regk_eth_no;
		REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
	}

	ga_lo.table = (unsigned int) lo_bits;
	ga_hi.table = (unsigned int) hi_bits;

	REG_WR(eth, np->eth_inst, rw_ga_lo, ga_lo);
	REG_WR(eth, np->eth_inst, rw_ga_hi, ga_hi);
}

static int
crisv32_eth_ioctl(struct net_device *dev, struct ifreq *ifr, int cmd)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	int rc;

	spin_lock_bh(&np->transceiver_lock);
	rc = generic_mii_ioctl(&np->mii_if, if_mii(ifr), cmd, NULL);
	spin_unlock_bh(&np->transceiver_lock);
	return rc;
}

static int crisv32_eth_get_link_ksettings(struct net_device *dev,
					  struct ethtool_link_ksettings *cmd)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	u32 supported;

	spin_lock_bh(&np->transceiver_lock);
	mii_ethtool_get_link_ksettings(&np->mii_if, cmd);
	spin_unlock_bh(&np->transceiver_lock);

	/* The PHY may support 1000baseT, but the EtraxFS does not.  */
	ethtool_convert_link_mode_to_legacy_u32(&supported,
						cmd->link_modes.supported);
	supported &= ~(SUPPORTED_1000baseT_Half | SUPPORTED_1000baseT_Full);
	ethtool_convert_legacy_u32_to_link_mode(cmd->link_modes.supported,
						supported);
	return 0;
}

static int crisv32_eth_set_link_ksettings(struct net_device *dev,
				const struct ethtool_link_ksettings *ecmd)
{
	if (ecmd->base.autoneg == AUTONEG_ENABLE) {
		crisv32_eth_set_duplex(dev, autoneg);
		crisv32_eth_set_speed(dev, 0);
	} else {
		crisv32_eth_set_duplex(dev, ecmd->base.duplex);
		crisv32_eth_set_speed(dev, ecmd->base.speed);
	}

	return 0;
}

static void crisv32_eth_get_drvinfo(struct net_device *dev,
				    struct ethtool_drvinfo *info)
{
	strscpy(info->driver, "ETRAX FS", sizeof(info->driver));
}

static int crisv32_eth_get_ethtool_sset_count(struct net_device *dev,
					      int stringset)
{
	if (stringset != ETH_SS_STATS)
		return -EINVAL;

	return ARRAY_SIZE(ethtool_stats_keys);
}

static void crisv32_eth_get_ethtool_stats(struct net_device *dev,
					  struct ethtool_stats *stats,
					  u64 *data)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data[0] = np->tx_dma_restarts;
	data[1] = np->tx_mac_resets;
	data[2] = np->rx_dma_restarts;
	data[3] = np->rx_dma_timeouts;
	data[4] = np->rx_restarts_dropped;
}

static void crisv32_eth_get_strings(struct net_device *dev,
				    u32 stringset, u8 *data)
{
	switch (stringset) {
		case ETH_SS_STATS:
			memcpy(data, &ethtool_stats_keys,
			       sizeof(ethtool_stats_keys));
			break;
		default:
			WARN_ON(1);
			break;
	}
}

static int crisv32_eth_nway_reset(struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	if (np->current_duplex == autoneg && np->current_speed_selection == 0)
		crisv32_eth_negotiate(dev);
	return 0;
}
/* The FS/A3 ethernet block has 23 32-bit config registers.  */
/* plus 2 dma_descr_context */
/* plus 2 sets of ring pointers (active, prev, last) */
/* plus 2 sets of DMA registers 40*4 bytes = 0xA0 */
#define ETRAX_ETH_REGDUMP_LEN (23 * 4 + 2 * sizeof (dma_descr_context) + 2*3*4 + 2*0xA0)
static int crisv32_eth_get_regs_len(struct net_device *dev)
{
	return ETRAX_ETH_REGDUMP_LEN;
}

static void crisv32_eth_get_regs(struct net_device *dev,
				 struct ethtool_regs *regs, void *_p)
{
	u32 *p = _p;
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	int i;

	/* Let's call this major version 0, minor version 1 with some
	 * undecided field separation in the version data.  Previously
	 * only the eth regs were dumped (version=0: maj 0, min 0).*/
	regs->version = 1;
	memset(p, 0, ETRAX_ETH_REGDUMP_LEN);

#define GET_REG32_LOOP(base, len)				\
	do {							\
		for (i = 0; i < len; i += 4)			\
			*(p)++ = REG_READ(u32, (base) + i);	\
	 } while (0)

	GET_REG32_LOOP(np->eth_inst, 0x30);
	/* Do not dump registers with read side effects.  */
	GET_REG32_LOOP(np->eth_inst + 0x34, 1);
	GET_REG32_LOOP(np->eth_inst + 0x3c, 1);
	GET_REG32_LOOP(np->eth_inst + 0x44, 0x5c - 0x44);


	memcpy(p, &np->ctxt_out, sizeof (dma_descr_context));
	p += sizeof (dma_descr_context)/4;
	*(p++) = (u32) np->active_tx_desc;
	*(p++) = (u32) np->prev_tx_desc;
	*(p++) = (u32) np->catch_tx_desc;

	GET_REG32_LOOP(np->dma_out_inst, 0xa0);

	memcpy(p, &np->ctxt_in, sizeof (dma_descr_context));
	p += sizeof (dma_descr_context)/4;
	*(p++) = (u32)np->active_rx_desc;
	*(p++) = (u32)np->prev_rx_desc;
	*(p++) = (u32)np->last_rx_desc;

	GET_REG32_LOOP(np->dma_in_inst, 0xa0);
#undef GET_REG32_LOOP
}

static const struct ethtool_ops crisv32_ethtool_ops = {
	.get_link_ksettings	= crisv32_eth_get_link_ksettings,
	.set_link_ksettings	= crisv32_eth_set_link_ksettings,
	.get_drvinfo		= crisv32_eth_get_drvinfo,
	.get_regs_len		= crisv32_eth_get_regs_len,
	.get_regs		= crisv32_eth_get_regs,
	.nway_reset		= crisv32_eth_nway_reset,
	.get_link		= ethtool_op_get_link,
	.get_strings		= crisv32_eth_get_strings,
	.get_ethtool_stats	= crisv32_eth_get_ethtool_stats,
	.get_sset_count		= crisv32_eth_get_ethtool_sset_count
};

/* Is this function really needed? Use ethtool instead? */
static int crisv32_eth_set_config(struct net_device *dev, struct ifmap *map)
{
	switch (map->port) {
		case IF_PORT_UNKNOWN:
			/* Use autoneg */
			crisv32_eth_set_speed(dev, 0);
			crisv32_eth_set_duplex(dev, autoneg);
			break;
		case IF_PORT_10BASET:
			crisv32_eth_set_speed(dev, 10);
			crisv32_eth_set_duplex(dev, autoneg);
			break;
		case IF_PORT_100BASET:
		case IF_PORT_100BASETX:
			crisv32_eth_set_speed(dev, 100);
			crisv32_eth_set_duplex(dev, autoneg);
			break;
		case IF_PORT_100BASEFX:
		case IF_PORT_10BASE2:
		case IF_PORT_AUI:
			return -EOPNOTSUPP;
			break;
		default:
			printk(KERN_ERR "%s: Invalid media selected",
			       dev->name);
			return -EINVAL;
	}
	return 0;
}

static void crisv32_eth_negotiate(struct net_device *dev)
{
	unsigned short data;
	unsigned short ctrl1000;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_ADVERTISE);
	ctrl1000 = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					    MII_CTRL1000);

	/* Make all capabilities available */
	data |= ADVERTISE_10HALF | ADVERTISE_10FULL |
		ADVERTISE_100HALF | ADVERTISE_100FULL;
	ctrl1000 |= ADVERTISE_1000HALF | ADVERTISE_1000FULL;

	/* Remove the speed capabilities that we that do not want */
	switch (np->current_speed_selection) {
		case 10 :
			data &= ~(ADVERTISE_100HALF | ADVERTISE_100FULL);
			ctrl1000 &= ~(ADVERTISE_1000HALF | ADVERTISE_1000FULL);
			break;
		case 100 :
			data &= ~(ADVERTISE_10HALF | ADVERTISE_10FULL);
			ctrl1000 &= ~(ADVERTISE_1000HALF | ADVERTISE_1000FULL);
			break;
		case 1000 :
			data &= ~(ADVERTISE_10HALF | ADVERTISE_10FULL |
				  ADVERTISE_100HALF | ADVERTISE_100FULL);
			break;
	}

	/* Remove the duplex capabilites that we do not want */
	if (np->current_duplex == full) {
		data &= ~(ADVERTISE_10HALF | ADVERTISE_100HALF);
		ctrl1000 &= ~(ADVERTISE_1000HALF);
	}
	else if (np->current_duplex == half) {
		data &= ~(ADVERTISE_10FULL | ADVERTISE_100FULL);
		ctrl1000 &= ~(ADVERTISE_1000FULL);
	}

	crisv32_eth_set_mdio_reg(dev, np->mii_if.phy_id, MII_ADVERTISE, data);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_BMCR);
	if (np->autoneg_normal) {
		/* Renegotiate with link partner */
		data |= BMCR_ANENABLE | BMCR_ANRESTART;
	} else {
		/* Don't negitiate speed or duplex */
		data &= ~(BMCR_ANENABLE | BMCR_ANRESTART);

		/* Set speed and duplex static */
		if (np->current_speed_selection == 10) {
			data &= ~(BMCR_SPEED100 | BMCR_SPEED1000);
		}
		else {
			data |= BMCR_SPEED100;
			data &= ~BMCR_SPEED1000;
		}

		if (np->current_duplex != full) {
			data &= ~BMCR_FULLDPLX;
		} else {
			data |= BMCR_FULLDPLX;
		}
	}
	crisv32_eth_set_mdio_reg(dev, np->mii_if.phy_id, MII_BMCR, data);
}

static void crisv32_eth_check_speed(struct timer_list *t)
{
#ifndef CONFIG_ETRAX_NO_PHY
	struct crisv32_ethernet_local *np =
		timer_container_of(np, t, speed_timer);
	struct net_device *dev = np->dev;
	static int led_initiated = 0;

	unsigned long data;
	int old_speed;
	unsigned long flags;

	BUG_ON(!np->transceiver);

	spin_lock(&np->transceiver_lock);

	old_speed = np->current_speed;

	/* Do a fake read. This is needed for DM9161, otherwise the link will
	 * go up and down all the time.
	 */
	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_BMSR);
	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_BMSR);

	if (!(data & BMSR_LSTATUS))
		np->current_speed = 0;
	else
		np->transceiver->check_speed(dev);

	spin_lock_irqsave(&np->leds->led_lock, flags);
	if ((old_speed != np->current_speed) || !led_initiated) {
		led_initiated = 1;
		np->leds->dev = dev;
		if (np->current_speed) {
			if (!np->link)
				netif_carrier_on(dev);
			crisv32_set_network_leds(CRIS_LED_LINK, dev);
			np->link = 1;
		} else {
			if (np->link)
				netif_carrier_off(dev);
			crisv32_set_network_leds(CRIS_LED_NOLINK, dev);
			np->link = 0;
		}
	}
	spin_unlock_irqrestore(&np->leds->led_lock, flags);

	/* Reinitialize the timer. */
	np->speed_timer.expires = jiffies + NET_LINK_UP_CHECK_INTERVAL;
	add_timer(&np->speed_timer);

	spin_unlock(&np->transceiver_lock);
#endif
}

static void crisv32_eth_set_speed(struct net_device *dev, unsigned long speed)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	spin_lock_bh(&np->transceiver_lock);
	if (np->current_speed_selection != speed) {
		np->current_speed_selection = speed;
		crisv32_eth_negotiate(dev);
	}
	spin_unlock_bh(&np->transceiver_lock);
}

static void crisv32_eth_check_duplex(struct timer_list *t)
{
#ifndef CONFIG_ETRAX_NO_PHY
	struct crisv32_ethernet_local *np =
		timer_container_of(np, t, duplex_timer);
	struct net_device *dev = np->dev;
	reg_eth_rw_rec_ctrl rec_ctrl;
	int old_duplex = np->full_duplex;

	np->transceiver->check_duplex(dev);

	if (old_duplex != np->full_duplex) {
		/* Duplex changed. */
		rec_ctrl = (reg_eth_rw_rec_ctrl) REG_RD(eth, np->eth_inst,
							rw_rec_ctrl);
		rec_ctrl.duplex = np->full_duplex;
		REG_WR(eth, np->eth_inst, rw_rec_ctrl, rec_ctrl);
	}

	/* Reinitialize the timer. */
	np->duplex_timer.expires = jiffies + NET_DUPLEX_CHECK_INTERVAL;
	add_timer(&np->duplex_timer);
#endif
}

static void
crisv32_eth_set_duplex(struct net_device *dev, enum duplex new_duplex)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	spin_lock_bh(&np->transceiver_lock);
	if (np->current_duplex != new_duplex) {
		np->current_duplex = new_duplex;
		crisv32_eth_negotiate(dev);
	}
	spin_unlock_bh(&np->transceiver_lock);
}

static int crisv32_eth_probe_transceiver(struct net_device *dev)
{
#ifndef CONFIG_ETRAX_NO_PHY
	unsigned int phyid_high;
	unsigned int phyid_low;
	unsigned int oui;
	struct transceiver_ops *ops = NULL;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	/* Probe MDIO physical address. */
	for (np->mii_if.phy_id = 0;
	     np->mii_if.phy_id <= 31; np->mii_if.phy_id++) {
		if (crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_BMSR)
		    != 0xffff)
			break;
	}

	if (np->mii_if.phy_id == 32)
		return -ENODEV;

	/* Get manufacturer. */
	phyid_high = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					      MII_PHYSID1);
	phyid_low = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					     MII_PHYSID2);

	oui = (phyid_high << 6) | (phyid_low >> 10);

	for (ops = &transceivers[0]; ops->oui; ops++) {
		if (ops->oui == oui)
			break;
	}

	np->transceiver = ops;

	if (oui == DM9161_OUI) {
		/* Do not bypass the scrambler/descrambler, this is needed
		 * to make 10Mbit work.
		 */
		crisv32_eth_set_mdio_reg(dev, np->mii_if.phy_id,
					 MII_DM9161_SCR,MII_DM9161_SCR_INIT);
		/* Clear 10BTCSR to default */
		crisv32_eth_set_mdio_reg(dev, np->mii_if.phy_id,
					 MII_DM9161_10BTCSR,
					 MII_DM9161_10BTCSR_INIT);
	}
	return 0;
#else
	return -ENODEV;
#endif
}

#ifndef CONFIG_ETRAX_NO_PHY
static void generic_check_speed(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_ADVERTISE);
	if ((data & ADVERTISE_100FULL) ||
	    (data & ADVERTISE_100HALF))
		np->current_speed = 100;
	else
		np->current_speed = 10;
}

static void generic_check_duplex(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_ADVERTISE);
	if ((data & ADVERTISE_10FULL) ||
	    (data & ADVERTISE_100FULL))
		np->full_duplex = 1;
	else
		np->full_duplex = 0;
}

static void broadcom_check_speed(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_AUX_CTRL_STATUS_REG);
	np->current_speed = (data & MDIO_BC_SPEED ? 100 : 10);
}

static void broadcom_check_duplex(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_AUX_CTRL_STATUS_REG);
	np->full_duplex = (data & MDIO_BC_FULL_DUPLEX_IND) ? 1 : 0;
}

static void tdk_check_speed(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_TDK_DIAGNOSTIC_REG);
	np->current_speed = (data & MDIO_TDK_DIAGNOSTIC_RATE ? 100 : 10);
}

static void tdk_check_duplex(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_TDK_DIAGNOSTIC_REG);
	np->full_duplex = (data & MDIO_TDK_DIAGNOSTIC_DPLX) ? 1 : 0;

}

static void intel_check_speed(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_INT_STATUS_REG_2);
	np->current_speed = (data & MDIO_INT_SPEED ? 100 : 10);
}

static void intel_check_duplex(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_INT_STATUS_REG_2);
	np->full_duplex = (data & MDIO_INT_FULL_DUPLEX_IND) ? 1 : 0;
}

static void national_check_speed(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_NAT_LINK_AN_REG);
	if (data & MDIO_NAT_1000)
		np->current_speed = 1000;
	else if (data & MDIO_NAT_100)
		np->current_speed = 100;
	else
		np->current_speed = 10;
}

static void national_check_duplex(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_NAT_LINK_AN_REG);
	if (data & MDIO_NAT_FULL_DUPLEX_IND)
		np->full_duplex = 1;
	else
		np->full_duplex = 0;
}

static void vitesse_check_speed(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_VIT_AUX_STAT);
	if ((data & 0x18) == MDIO_VIT_1000)
		np->current_speed = 1000;
	else if ((data & 0x18) == MDIO_VIT_100)
		np->current_speed = 100;
	else
		np->current_speed = 10;
}

static void vitesse_check_duplex(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id,
					MDIO_VIT_AUX_STAT);
	if (data & 0x20)
		np->full_duplex = 1;
	else
		np->full_duplex = 0;
}

static void davicom_check_speed(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_BMCR);
	np->current_speed = (data & BMCR_SPEED100) ? 100 : 10;
}

static void davicom_check_duplex(struct net_device *dev)
{
	unsigned long data;
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	data = crisv32_eth_get_mdio_reg(dev, np->mii_if.phy_id, MII_BMCR);
	np->full_duplex = (data & BMCR_FULLDPLX) ? 1 : 0;
}
#endif

static int
crisv32_eth_get_mdio_reg(struct net_device *dev, int phyid, int reg_num)
{
	int i;
	unsigned short cmd;	/* Data to be sent on MDIO port. */
	unsigned short data;	/* Data read from MDIO. */

#ifdef CONFIG_ETRAX_NO_PHY
	return 0;
#endif

	/* Start of frame, OP Code, Physical Address, Register Address. */
	cmd = (MDIO_START << 14)
		| (MDIO_READ << 12)
		| (phyid << 7)
		| (reg_num << 2);

	crisv32_eth_send_mdio_cmd(dev, cmd, 0);

	data = 0;

	/* Receive data. Magic value is number of bits. */
	for (i = 15; i >= 0; i--)
		data |= (crisv32_eth_receive_mdio_bit(dev) << i);

	return data;
}

static void
crisv32_eth_set_mdio_reg(struct net_device *dev, int phyid, int reg, int value)
{
	int bitCounter;
	unsigned short cmd;

#ifdef CONFIG_ETRAX_NO_PHY
	return;
#endif
	cmd = (MDIO_START << 14)
		| (MDIO_WRITE << 12)
		| (phyid << 7)
		| (reg << 2);

	crisv32_eth_send_mdio_cmd(dev, cmd, 1);

	/* Data... */
	for (bitCounter=15; bitCounter>=0 ; bitCounter--) {
		crisv32_eth_send_mdio_bit(dev, GET_BIT(bitCounter, value));
	}
}

static void
crisv32_eth_send_mdio_cmd(struct net_device *dev, unsigned short cmd,
			  int write_cmd)
{
	int i;
	unsigned char data = 0x2;

	/* Preamble. Magic value is number of bits. */
	for (i = 31; i >= 0; i--)
		crisv32_eth_send_mdio_bit(dev, GET_BIT(i, MDIO_PREAMBLE));

	for (i = 15; i >= 2; i--)
		crisv32_eth_send_mdio_bit(dev, GET_BIT(i, cmd));

	/* Turnaround. */
	for (i = 1; i >= 0; i--)
		if (write_cmd)
			crisv32_eth_send_mdio_bit(dev, GET_BIT(i, data));
		else
			crisv32_eth_receive_mdio_bit(dev);
}

static void crisv32_eth_send_mdio_bit(struct net_device *dev, unsigned char bit)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	reg_eth_rw_mgm_ctrl mgm_ctrl = {
		.mdoe = regk_eth_yes,
		.mdio = bit & 1
	};

	REG_WR(eth, np->eth_inst, rw_mgm_ctrl, mgm_ctrl);

	udelay(1);

	mgm_ctrl.mdc = 1;
	REG_WR(eth, np->eth_inst, rw_mgm_ctrl, mgm_ctrl);

	udelay(1);
}

static unsigned char crisv32_eth_receive_mdio_bit(struct net_device *dev)
{
	reg_eth_r_stat stat;
	reg_eth_rw_mgm_ctrl mgm_ctrl = {0};
	struct crisv32_ethernet_local *np = netdev_priv(dev);

	REG_WR(eth, np->eth_inst, rw_mgm_ctrl, mgm_ctrl);
	stat = REG_RD(eth, np->eth_inst, r_stat);

	udelay(1);

	mgm_ctrl.mdc = 1;
	REG_WR(eth, np->eth_inst, rw_mgm_ctrl, mgm_ctrl);

	udelay(1);
	return stat.mdio;
}

static void crisv32_clear_network_leds(struct timer_list *t)
{
	struct crisv32_eth_leds *leds =
		timer_container_of(leds, t, clear_led_timer);
	struct net_device *dev = leds->dev;
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	unsigned long flags;

	spin_lock_irqsave(&np->leds->led_lock, flags);
	if (np->leds->led_active && time_after(jiffies,
					       np->leds->led_next_time)) {
		crisv32_set_network_leds(CRIS_LED_NOACTIVITY, dev);

		/* Set the earliest time we may set the LED */
		np->leds->led_next_time = jiffies + NET_FLASH_PAUSE;
		np->leds->led_active = 0;
	}
	spin_unlock_irqrestore(&np->leds->led_lock, flags);
}

static void crisv32_set_network_leds(int active, struct net_device *dev)
{
	struct crisv32_ethernet_local *np = netdev_priv(dev);
	int light_leds = 0;

	if (np->leds->ledgrp == CRIS_LED_GRP_NONE)
		return;

	if (!np->use_leds)
		return;

	if (active == CRIS_LED_NOLINK) {
		if (dev == crisv32_dev[0])
			np->leds->ifisup[0] = 0;
		else
			np->leds->ifisup[1] = 0;
	}
	else if (active == CRIS_LED_LINK) {
		if (dev == crisv32_dev[0])
			np->leds->ifisup[0] = 1;
		else
			np->leds->ifisup[1] = 1;
#if defined(CONFIG_ETRAX_NETWORK_LED_ON_WHEN_LINK)
		light_leds = 1;
	} else {
		light_leds = (active == CRIS_LED_NOACTIVITY);
#elif defined(CONFIG_ETRAX_NETWORK_LED_ON_WHEN_ACTIVITY)
		light_leds = 0;
	} else {
		light_leds = (active == CRIS_LED_ACTIVITY);
#else
#error "Define either CONFIG_ETRAX_NETWORK_LED_ON_WHEN_LINK or CONFIG_ETRAX_NETWORK_LED_ON_WHEN_ACTIVITY"
#endif
	}
}

#ifdef CONFIG_NET_POLL_CONTROLLER
static void crisv32_netpoll(struct net_device *netdev)
{
	crisv32rx_eth_interrupt(DMA0_INTR_VECT, netdev);
}
#endif

static int __init crisv32_boot_setup(char *str)
{
	struct sockaddr sa = {0};
	int i;

	/* Parse the colon separated Ethernet station address */
	for (i = 0; i <  ETH_ALEN; i++) {
		unsigned int tmp;
		if (sscanf(str + 3*i, "%2x", &tmp) != 1) {
			printk(KERN_WARNING "Malformed station address");
			return 0;
		}
		sa.sa_data[i] = (char)tmp;
	}

	default_mac_iface0 = sa;
	return 1;
}

__setup("crisv32_eth=", crisv32_boot_setup);

module_init(crisv32_ethernet_init);
