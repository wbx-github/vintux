// SPDX-License-Identifier: GPL-2.0+
/*
 * drivers/net/ubi32_na.c
 *	Ubicom32 Network Accelerator driver.
 *
 * (C) Copyright 2010, 2011, Ubicom, Inc.
 *
 * This file is part of the Ubicom32 Linux Kernel Port.
 *
 * The Ubicom32 Linux Kernel Port is free software: you can redistribute
 * it and/or modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Ubicom32 Linux Kernel Port is distributed in the hope that it
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 * the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with the Ubicom32 Linux Kernel Port.  If not,
 * see <http://www.gnu.org/licenses/>.
 */

/*
 * The Ethernet MACs belong to the network accelerator (NA), a firmware that runs
 * on other hardware threads of the processor.  Linux exchanges buffers with it
 * through four descriptor rings in shared memory:
 *
 *	push	empty receive buffers for the NA
 *	rx	received packets and messages (statistics) of the NA
 *	tx	packets and messages for the NA
 *	pop	buffers of the tx ring that can be freed
 *
 * The connection offload of the NA is not used.
 */

#include <linux/etherdevice.h>
#include <linux/ethtool.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/skbuff.h>

#include <asm/board_mac.h>
#include <asm/devtree.h>
#include <asm/ubicom32.h>

#include "ubi32_na.h"

#define UBI32_NA_TX_TIMEOUT	(10 * HZ)

#define NA_INT_ENABLE_ALL	(NA_IF_MAP_INT_ENABLE_RX | NA_IF_MAP_INT_ENABLE_POP | \
				 NA_IF_MAP_INT_ENABLE_PUSH | NA_IF_MAP_INT_ENABLE_TX)

struct ubi32_na_private {
	struct na_if_map_interface *nimi;
	int interface_num;
	struct rtnl_link_stats64 stats;	/* the NA reports the increments */
};

static struct ubi32_na_instance {
	struct napi_struct napi;
	spinlock_t lock;		/* tx ring, tx_stopped, statistics */
	struct na_if_map *regs;
	bool tx_stopped;
	int irq;
	int users;			/* number of open interfaces */
	struct net_device *devices[NA_MAX_INTERFACES];
} ubi32_na;

static inline void ubi32_na_interrupt_na(struct na_if_map *nim)
{
	/* the descriptor must be written before the index and the interrupt */
	barrier();
	ubicom32_set_interrupt_int_set0_with_mask(nim->na_int_bit);
}

/*
 * The NA sets bits in the status word at any time, clear ours with a single
 * instruction.
 */
static inline void ubi32_na_clear_status(struct na_if_map *nim, u32 bits)
{
	asm volatile (
	"	and.4	(%[status]), (%[status]), %[mask]	\n\t"
		:
		: [status] "a" (&nim->int_status), [mask] "d" (~bits)
		: "cc", "memory"
	);
}

static void ubi32_na_push(struct na_if_map *nim)
{
	int count;

	ubi32_na_clear_status(nim, NA_IF_MAP_INT_STATUS_PUSH);

	for (count = 0; count < NA_NUM_PUSH_DESCRIPTORS; count++) {
		u32 i = nim->push_host_index;
		u32 ni = (i + 1) & (NA_NUM_PUSH_DESCRIPTORS - 1);
		struct na_desc *desc = &nim->push_desc[i];
		struct sk_buff *skb;

		if (ni == nim->push_na_index)
			break;

		/*
		 * Don't use page fragments here.  The NA only got buffers of
		 * kmalloc() so far, those have a large alignment.
		 */
		skb = alloc_skb(NA_SKB_PAYLOAD_SIZE + NET_SKB_PAD,
				GFP_ATOMIC | __GFP_NOWARN);
		if (unlikely(!skb)) {
			struct ubi32_na_private *priv = netdev_priv(ubi32_na.devices[0]);

			spin_lock(&ubi32_na.lock);
			priv->stats.rx_dropped++;
			spin_unlock(&ubi32_na.lock);
			break;
		}

		desc->opaque = (u32)skb;
		desc->buffer = virt_to_phys(skb->head);
		barrier();
		nim->push_host_index = ni;
		ubi32_na_interrupt_na(nim);
	}
}

static void ubi32_na_pop(struct na_if_map *nim, int budget)
{
	ubi32_na_clear_status(nim, NA_IF_MAP_INT_STATUS_POP);

	while (nim->pop_host_index != nim->pop_na_index) {
		u32 i = nim->pop_host_index;
		struct sk_buff *skb = (struct sk_buff *)nim->pop_desc[i].opaque;

		nim->pop_host_index = (i + 1) & (NA_NUM_POP_DESCRIPTORS - 1);
		ubi32_na_interrupt_na(nim);

		napi_consume_skb(skb, budget);
	}
}

/*
 * The only message that matters without connection offload are the statistics of
 * the interfaces.
 */
static void ubi32_na_rx_metadata(struct sk_buff *skb)
{
	struct na_rx_metadata_object *nrmo = (void *)skb->data;
	struct na_interface_stats_sync *niss = &nrmo->sub.interface_stats_sync;
	struct rtnl_link_stats64 *stats;
	struct ubi32_na_private *priv;

	if (skb->len < sizeof(*nrmo) ||
	    nrmo->type != NA_RX_METADATA_TYPE_INTERFACE_STATS_SYNC)
		return;

	if (niss->interface < 0 || niss->interface >= NA_MAX_INTERFACES ||
	    !ubi32_na.devices[niss->interface])
		return;

	priv = netdev_priv(ubi32_na.devices[niss->interface]);
	stats = &priv->stats;

	spin_lock(&ubi32_na.lock);
	stats->rx_packets += niss->rx_packets;
	stats->tx_packets += niss->tx_packets;
	stats->rx_bytes += niss->rx_bytes;
	stats->tx_bytes += niss->tx_bytes;
	stats->rx_errors += niss->rx_errors;
	stats->tx_errors += niss->tx_errors;
	stats->tx_dropped += niss->tx_dropped;
	stats->collisions += niss->collisions;
	stats->rx_length_errors += niss->rx_length_errors;
	stats->rx_over_errors += niss->rx_overflow_errors;
	stats->rx_crc_errors += niss->rx_crc_errors;
	spin_unlock(&ubi32_na.lock);
}

static int ubi32_na_rx(struct na_if_map *nim, int budget)
{
	int count;

	ubi32_na_clear_status(nim, NA_IF_MAP_INT_STATUS_RX);

	for (count = 0; count < budget; count++) {
		u32 i = nim->rx_host_index;
		struct na_desc *desc = &nim->rx_desc[i];
		struct net_device *dev = NULL;
		struct sk_buff *skb;
		int interface_num;
		u32 status;

		if (i == nim->rx_na_index)
			break;

		interface_num = desc->interface_num;
		status = desc->status;
		skb = (struct sk_buff *)desc->opaque;
		skb->data = skb->head + desc->payload_offs;
		skb_reset_tail_pointer(skb);
		skb_put(skb, desc->payload_len);

		barrier();
		nim->rx_host_index = (i + 1) & (NA_NUM_RX_DESCRIPTORS - 1);
		ubi32_na_interrupt_na(nim);

		if (unlikely(!(status & NA_DESC_STATUS_PKT))) {
			ubi32_na_rx_metadata(skb);
			dev_kfree_skb_any(skb);
			continue;
		}

		if (interface_num >= 0 && interface_num < NA_MAX_INTERFACES)
			dev = ubi32_na.devices[interface_num];
		if (unlikely(!dev)) {
			dev_kfree_skb_any(skb);
			continue;
		}

		if (likely(status & NA_DESC_STATUS_IP_TRANSPORT_CHECKSUM_VALID))
			skb->ip_summed = CHECKSUM_UNNECESSARY;
		skb->protocol = eth_type_trans(skb, dev);
		netif_receive_skb(skb);
	}

	return count;
}

static void ubi32_na_wake_queues(void)
{
	int i;

	spin_lock(&ubi32_na.lock);
	if (ubi32_na.tx_stopped) {
		ubi32_na.tx_stopped = false;
		for (i = 0; i < NA_MAX_INTERFACES; i++) {
			struct net_device *dev = ubi32_na.devices[i];

			if (dev && netif_running(dev))
				netif_wake_queue(dev);
		}
	}
	spin_unlock(&ubi32_na.lock);
}

static int ubi32_na_poll(struct napi_struct *napi, int budget)
{
	struct na_if_map *nim = ubi32_na.regs;
	u32 int_status = nim->int_status;
	int count;

	if (int_status & NA_IF_MAP_INT_STATUS_PUSH)
		ubi32_na_push(nim);
	if (int_status & NA_IF_MAP_INT_STATUS_POP)
		ubi32_na_pop(nim, budget);
	if (int_status & NA_IF_MAP_INT_STATUS_TX)
		ubi32_na_wake_queues();

	count = ubi32_na_rx(nim, budget);

	if (count < budget && napi_complete_done(napi, count)) {
		nim->int_enable = NA_INT_ENABLE_ALL;

		/* Something may have arrived before the interrupt was enabled. */
		if (nim->rx_na_index != nim->rx_host_index ||
		    nim->pop_na_index != nim->pop_host_index) {
			nim->int_enable = 0;
			napi_schedule(napi);
		}
	}

	return count;
}

static void ubi32_na_link_state(struct net_device *dev)
{
	struct ubi32_na_private *priv = netdev_priv(dev);

	if (priv->nimi->status & NA_IF_MAP_INTERFACE_STATUS_LINK_UP) {
		if (!netif_carrier_ok(dev))
			netif_carrier_on(dev);
	} else if (netif_carrier_ok(dev)) {
		netif_carrier_off(dev);
	}
}

static irqreturn_t ubi32_na_interrupt(int irq, void *dev_id)
{
	struct na_if_map *nim = ubi32_na.regs;
	int i;

	for (i = 0; i < NA_MAX_INTERFACES; i++) {
		if (ubi32_na.devices[i])
			ubi32_na_link_state(ubi32_na.devices[i]);
	}

	if (nim->int_status & nim->int_enable) {
		nim->int_enable = 0;
		ubicom32_clear_interrupt(irq);
		napi_schedule(&ubi32_na.napi);
	}

	return IRQ_HANDLED;
}

static int ubi32_na_open(struct net_device *dev)
{
	struct na_if_map *nim = ubi32_na.regs;

	ubi32_na_link_state(dev);
	netif_start_queue(dev);

	if (!ubi32_na.users++) {
		napi_enable(&ubi32_na.napi);
		nim->int_enable = NA_INT_ENABLE_ALL;
		ubi32_na_interrupt_na(nim);

		/* there may be work left from the time without interrupts */
		local_bh_disable();
		napi_schedule(&ubi32_na.napi);
		local_bh_enable();
	}
	return 0;
}

static int ubi32_na_close(struct net_device *dev)
{
	netif_stop_queue(dev);

	/* both interfaces share the rings and the interrupt */
	if (!--ubi32_na.users) {
		napi_disable(&ubi32_na.napi);
		ubi32_na.regs->int_enable = 0;
		ubi32_na_interrupt_na(ubi32_na.regs);
	}
	return 0;
}

/* Is there room for count descriptors?  One is always left empty. */
static bool ubi32_na_tx_space(struct na_if_map *nim, unsigned int count)
{
	u32 used = (nim->tx_host_index - nim->tx_na_index) &
		   (NA_NUM_TX_DESCRIPTORS - 1);

	return used + count < NA_NUM_TX_DESCRIPTORS;
}

static void ubi32_na_fill_desc(struct na_desc *desc, u32 status,
			       int interface_num, struct sk_buff *skb,
			       phys_addr_t buffer, u32 buffer_len, u32 offs,
			       u32 len)
{
	desc->status = status;
	desc->interface_num = interface_num;
	desc->opaque = (u32)skb;
	desc->buffer = buffer;
	desc->buffer_len = buffer_len;
	desc->payload_offs = offs;
	desc->payload_len = len;
}

static netdev_tx_t ubi32_na_start_xmit(struct sk_buff *skb,
				       struct net_device *dev)
{
	struct ubi32_na_private *priv = netdev_priv(dev);
	unsigned int nr_frags = skb_shinfo(skb)->nr_frags;
	struct na_if_map *nim = ubi32_na.regs;
	u32 status = NA_DESC_STATUS_PKT;
	unsigned int j;
	u32 i;

	if (skb->ip_summed == CHECKSUM_PARTIAL)
		status |= NA_DESC_STATUS_GEN_IP_TRANSPORT_CHECKSUM;

	spin_lock_bh(&ubi32_na.lock);

	if (unlikely(!ubi32_na_tx_space(nim, nr_frags + 1))) {
		/*
		 * The NA sets the status bit when it takes the next descriptor.
		 * Look again, it can have emptied the ring just now.
		 */
		ubi32_na_clear_status(nim, NA_IF_MAP_INT_STATUS_TX);
		if (!ubi32_na_tx_space(nim, nr_frags + 1)) {
			ubi32_na.tx_stopped = true;
			netif_stop_queue(dev);
			spin_unlock_bh(&ubi32_na.lock);
			return NETDEV_TX_BUSY;
		}
	}

	/*
	 * Only the last descriptor refers to the skb, the NA doesn't return the
	 * others.
	 */
	i = nim->tx_host_index;
	ubi32_na_fill_desc(&nim->tx_desc[i],
			   status | NA_DESC_STATUS_FIRST_SEGMENT |
			   (nr_frags ? NA_DESC_STATUS_DISCARD :
				       NA_DESC_STATUS_LAST_SEGMENT),
			   priv->interface_num, nr_frags ? NULL : skb,
			   virt_to_phys(skb->head),
			   skb_end_pointer(skb) - skb->head,
			   skb_headroom(skb), skb_headlen(skb));
	i = (i + 1) & (NA_NUM_TX_DESCRIPTORS - 1);

	for (j = 0; j < nr_frags; j++) {
		skb_frag_t *frag = &skb_shinfo(skb)->frags[j];
		bool last = j == nr_frags - 1;

		ubi32_na_fill_desc(&nim->tx_desc[i],
				   status | (last ? NA_DESC_STATUS_LAST_SEGMENT :
						    NA_DESC_STATUS_DISCARD),
				   priv->interface_num, last ? skb : NULL,
				   page_to_phys(skb_frag_page(frag)) +
				   skb_frag_off(frag),
				   skb_frag_size(frag), 0, skb_frag_size(frag));
		i = (i + 1) & (NA_NUM_TX_DESCRIPTORS - 1);
	}

	skb_tx_timestamp(skb);
	barrier();
	nim->tx_host_index = i;
	ubi32_na_interrupt_na(nim);
	netif_trans_update(dev);

	spin_unlock_bh(&ubi32_na.lock);
	return NETDEV_TX_OK;
}

static void ubi32_na_tx_timeout(struct net_device *dev, unsigned int txqueue)
{
	struct ubi32_na_private *priv = netdev_priv(dev);
	struct na_if_map *nim = ubi32_na.regs;

	spin_lock_bh(&ubi32_na.lock);
	priv->stats.tx_errors++;
	spin_unlock_bh(&ubi32_na.lock);

	/* Poll again and make sure that the NA runs. */
	nim->int_enable |= NA_IF_MAP_INT_ENABLE_TX;
	ubicom32_set_interrupt(ubi32_na.irq);
	ubi32_na_interrupt_na(nim);
}

static void ubi32_na_get_stats64(struct net_device *dev,
				 struct rtnl_link_stats64 *stats)
{
	struct ubi32_na_private *priv = netdev_priv(dev);

	spin_lock_bh(&ubi32_na.lock);
	*stats = priv->stats;
	spin_unlock_bh(&ubi32_na.lock);
}

/*
 * Tell the NA about the new address with a message in the tx ring.
 */
static int ubi32_na_set_mac_addr(struct net_device *dev, void *addr)
{
	struct ubi32_na_private *priv = netdev_priv(dev);
	struct na_if_map *nim = ubi32_na.regs;
	struct na_tx_metadata_object *ntmo;
	struct sk_buff *skb;
	int ret;
	u32 i;

	ret = eth_prepare_mac_addr_change(dev, addr);
	if (ret)
		return ret;

	skb = alloc_skb(NA_SKB_PAYLOAD_SIZE + NET_SKB_PAD, GFP_KERNEL);
	if (!skb)
		return -ENOMEM;
	skb_reserve(skb, NET_SKB_PAD);

	ntmo = skb_put_zero(skb, sizeof(*ntmo));
	ntmo->type = NA_TX_METADATA_TYPE_MAC_ADDR_SET;
	ntmo->sub.mac_address_set.interface = priv->interface_num;
	ether_addr_copy(ntmo->sub.mac_address_set.mac_addr,
			((struct sockaddr *)addr)->sa_data);

	spin_lock_bh(&ubi32_na.lock);
	if (!ubi32_na_tx_space(nim, 1)) {
		spin_unlock_bh(&ubi32_na.lock);
		kfree_skb(skb);
		return -EBUSY;
	}

	i = nim->tx_host_index;
	ubi32_na_fill_desc(&nim->tx_desc[i], 0, 0, skb, virt_to_phys(skb->head),
			   skb_end_pointer(skb) - skb->head, skb_headroom(skb),
			   skb->len);
	barrier();
	nim->tx_host_index = (i + 1) & (NA_NUM_TX_DESCRIPTORS - 1);
	ubi32_na_interrupt_na(nim);
	spin_unlock_bh(&ubi32_na.lock);

	eth_commit_mac_addr_change(dev, addr);
	return 0;
}

static const struct net_device_ops ubi32_na_netdev_ops = {
	.ndo_open		= ubi32_na_open,
	.ndo_stop		= ubi32_na_close,
	.ndo_start_xmit		= ubi32_na_start_xmit,
	.ndo_tx_timeout		= ubi32_na_tx_timeout,
	.ndo_get_stats64	= ubi32_na_get_stats64,
	.ndo_set_mac_address	= ubi32_na_set_mac_addr,
	.ndo_validate_addr	= eth_validate_addr,
};

static void ubi32_na_get_drvinfo(struct net_device *dev,
				 struct ethtool_drvinfo *info)
{
	strscpy(info->driver, "ubi32_na", sizeof(info->driver));
	strscpy(info->bus_info, "Ubicom32: ultra", sizeof(info->bus_info));
}

static const struct ethtool_ops ubi32_na_ethtool_ops = {
	.get_link		= ethtool_op_get_link,
	.get_drvinfo		= ubi32_na_get_drvinfo,
};

static struct net_device * __init ubi32_na_alloc_netdev(int interface_num)
{
	struct ubi32_na_private *priv;
	struct net_device *dev;
	u8 mac[ETH_ALEN] = { 0x00, 0x03, 0x64, 0xf3, 0x6c, 0x09 + interface_num };

	dev = alloc_etherdev(sizeof(*priv));
	if (!dev)
		return NULL;

	priv = netdev_priv(dev);
	priv->interface_num = interface_num;
	priv->nimi = &ubi32_na.regs->per_if[interface_num];

	/* changes the default if the board has an address */
	ubicom32_board_mac(interface_num, mac);
	eth_hw_addr_set(dev, mac);

	dev->netdev_ops = &ubi32_na_netdev_ops;
	dev->ethtool_ops = &ubi32_na_ethtool_ops;
	dev->watchdog_timeo = UBI32_NA_TX_TIMEOUT;
	dev->features |= NETIF_F_SG | NETIF_F_IP_CSUM | NETIF_F_IPV6_CSUM;
	dev->hw_features |= dev->features;

	netif_carrier_off(dev);
	return dev;
}

static int __init ubi32_na_init(void)
{
	struct na_devtree_node *node;
	int i, num, err;

	node = (struct na_devtree_node *)devtree_find_node("NA");
	if (!node || !node->num_interfaces)
		return -ENODEV;

	num = min_t(int, node->num_interfaces, NA_MAX_INTERFACES);
	spin_lock_init(&ubi32_na.lock);
	ubi32_na.regs = node->map;
	ubi32_na.irq = node->map->host_int;
	node->map->int_enable = 0;

	for (i = 0; i < num; i++) {
		ubi32_na.devices[i] = ubi32_na_alloc_netdev(i);
		if (!ubi32_na.devices[i]) {
			err = -ENOMEM;
			goto err_free;
		}
	}
	netif_napi_add(ubi32_na.devices[0], &ubi32_na.napi, ubi32_na_poll);

	err = request_irq(ubi32_na.irq, ubi32_na_interrupt, 0, "ubi32_na",
			  &ubi32_na);
	if (err)
		goto err_free;

	for (i = 0; i < num; i++) {
		err = register_netdev(ubi32_na.devices[i]);
		if (err)
			goto err_unregister;
	}

	pr_info("ubi32_na: %d interfaces, irq %d\n", num, ubi32_na.irq);
	return 0;

err_unregister:
	while (i--)
		unregister_netdev(ubi32_na.devices[i]);
	free_irq(ubi32_na.irq, &ubi32_na);
err_free:
	for (i = 0; i < num; i++) {
		if (ubi32_na.devices[i])
			free_netdev(ubi32_na.devices[i]);
		ubi32_na.devices[i] = NULL;
	}
	return err;
}
device_initcall(ubi32_na_init);
