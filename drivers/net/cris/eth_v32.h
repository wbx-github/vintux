/*
 * Definitions for ETRAX FS ethernet driver.
 *
 * Copyright (C) 2003, 2004, 2005 Axis Communications.
 */

#ifndef _ETRAX_ETHERNET_H_
#define _ETRAX_ETHERNET_H_

#include <hwregs/dma.h>

#define MAX_MEDIA_DATA_SIZE 1522	/* Max packet size. */

#define NBR_RX_DESC 128		/* Number of RX descriptors. */
#define NBR_TX_DESC 16		/* Number of TX descriptors. */

/* Large packets are sent directly to upper layers while small packets
 * are copied (to reduce memory waste).  The following constant
 * decides the breakpoint.
 */
#define RX_COPYBREAK        (256)

#define ETHER_HEAD_LEN      (14)

/*
 * MDIO constants.
 */
#define MDIO_START                          0x1
#define MDIO_READ                           0x2
#define MDIO_WRITE                          0x1
#define MDIO_PREAMBLE              0xfffffffful

/* Broadcom specific */
#define MDIO_AUX_CTRL_STATUS_REG           0x18
#define MDIO_BC_FULL_DUPLEX_IND             0x1
#define MDIO_BC_SPEED                       0x2

/* TDK specific */
#define MDIO_TDK_DIAGNOSTIC_REG              18
#define MDIO_TDK_DIAGNOSTIC_RATE          0x400
#define MDIO_TDK_DIAGNOSTIC_DPLX          0x800

/*Intel LXT972A specific*/
#define MDIO_INT_STATUS_REG_2		   0x0011
#define MDIO_INT_FULL_DUPLEX_IND ( 0x0001 << 9  )
#define MDIO_INT_SPEED		 ( 0x0001 << 14 )

/*National Semiconductor DP83865 specific*/
#define MDIO_NAT_LINK_AN_REG              0x11
#define MDIO_NAT_1000            (0x0001 << 4)
#define MDIO_NAT_100             (0x0001 << 3)
#define MDIO_NAT_FULL_DUPLEX_IND (0x0001 << 1)

/* Vitesse VCS8641 specific */
#define MDIO_VIT_AUX_STAT 0x1c
#define MDIO_VIT_1000            (0x2 << 3)
#define MDIO_VIT_100             (0x1 << 3)
#define MDIO_VIT_10              0
#define MDIO_VIT_FD              (0x1 << 5)

/* Davicom DM9161 specific */
#define DM9161_OUI               0x606E
#define MII_DM9161_SCR           0x10
#define MII_DM9161_SCR_INIT      0x0610
#define MII_DM9161_SCR_RMII      0x0100
#define MII_DM9161_10BTCSR       0x12
#define MII_DM9161_10BTCSR_INIT  0x7800

/* Network flash constants */
#define NET_FLASH_TIME                  (HZ/50)	/* 20 ms */
#define NET_FLASH_PAUSE                 (HZ/100)	/* 10 ms */
#define NET_LINK_UP_CHECK_INTERVAL	(2*HZ)	/* 2 seconds. */
#define NET_DUPLEX_CHECK_INTERVAL	(2*HZ)	/* 2 seconds. */

/* Duplex settings. */
enum duplex {
	half,
	full,
	autoneg
};

/* Some transceivers requires special handling. */
struct transceiver_ops {
	unsigned int oui;
	void (*check_speed) (struct net_device * dev);
	void (*check_duplex) (struct net_device * dev);
};

typedef struct crisv32_eth_descr {
	dma_descr_data descr __attribute__ ((__aligned__(32)));
	struct sk_buff *skb;
	unsigned char *linearized_packet;
} crisv32_eth_descr;


/* LED stuff */
#define CRIS_LED_GRP_0 0
#define CRIS_LED_GRP_1 1
#define CRIS_LED_GRP_NONE 2

#define CRIS_LED_ACTIVITY   0
#define CRIS_LED_NOACTIVITY 1
#define CRIS_LED_LINK       2
#define CRIS_LED_NOLINK     3

struct crisv32_eth_leds {
	unsigned int ledgrp;
	int led_active;
	unsigned long led_next_time;
	struct timer_list clear_led_timer;
	struct net_device *dev;
	spinlock_t led_lock;	/* Protect LED state */
	int ifisup[2];
};

/* Information that need to be kept for each device. */
struct crisv32_ethernet_local {
	/* FIXME: These align attributes don't really help. If they are really
	 * needed alignment has to be enforced at runtime, these objects
	 * are dynamically allocated.  */
	dma_descr_context ctxt_in __attribute__ ((__aligned__(32)));
	dma_descr_context ctxt_out __attribute__ ((__aligned__(32)));

	crisv32_eth_descr dma_rx_descr_list[NBR_RX_DESC];
	crisv32_eth_descr dma_tx_descr_list[NBR_TX_DESC];
	/* Transmit data path.  */
	int dma_out_inst;
	int sender_started;

	/* TX-ring state.  */
	crisv32_eth_descr *active_tx_desc;
	crisv32_eth_descr *prev_tx_desc;
	crisv32_eth_descr *catch_tx_desc;
	int txpackets;
	int retrans;
	int do_tx_recovery;
	struct timer_list transmit_timer;

	/* Receive data path.  */
	struct napi_struct napi;
	int dma_in_inst;

	/* RX-ring state.  */
	crisv32_eth_descr *active_rx_desc;
	crisv32_eth_descr *prev_rx_desc;
	crisv32_eth_descr *last_rx_desc;

	unsigned long newbuf;
	u8 new_rx_package;
	u8 pending_overrun;
	u8 overrun_set;
	u8 link;
	int napi_processing;
	struct timer_list receive_timer;
	struct work_struct receive_work;
	reg_eth_rw_rec_ctrl saved_rec_ctrl;
	int saved_ga_lo;
	int saved_ga_hi;
	int do_rx_recovery;

	/* Control paths.  */
	spinlock_t lock;
	struct net_device *dev;
	int eth_inst;

	/* Toggle network LEDs usage at runtime */
	int use_leds;
	struct crisv32_eth_leds *leds;

	/* PHY control.  */
	int fixed_phy;
	spinlock_t transceiver_lock;	/* Protect transceiver state. */
	struct transceiver_ops *transceiver;
	struct mii_if_info mii_if;

	/* Specifies if we should do autonegotiation or not.
	 * TODO: This ad-hoc hack should be removed. Ethtool already supports
	 *       this kind of control.
	 */
	int autoneg_normal;

	struct timer_list duplex_timer;
	int full_duplex;
	enum duplex current_duplex;

	struct timer_list speed_timer;
	int current_speed;	/* Speed read from tranceiver */
	int current_speed_selection;	/* Speed selected by user */

	/* Statistics.  */
	u64 tx_dma_restarts;
	u64 tx_mac_resets;
	u64 rx_dma_restarts;
	u64 rx_dma_timeouts;
	u64 rx_restarts_dropped;

	struct net_device_stats stats;
};

/* Function prototypes. */
static int crisv32_ethernet_init(void);
static int crisv32_ethernet_device_init(struct net_device *dev);
static int crisv32_eth_open(struct net_device *dev);
static int crisv32_eth_close(struct net_device *dev);
static int crisv32_eth_set_mac_address(struct net_device *dev, void *vpntr);
static irqreturn_t crisv32rx_eth_interrupt(int irq, void *dev_id);
static irqreturn_t crisv32tx_eth_interrupt(int irq, void *dev_id);
static irqreturn_t crisv32nw_eth_interrupt(int irq, void *dev_id);
static netdev_tx_t crisv32_eth_send_packet(struct sk_buff *skb, struct net_device *dev);
static void crisv32_eth_hw_send_packet(unsigned char *buf, int length,
				       void *priv);
static void crisv32_eth_do_tx_recovery(struct net_device *dev);
static void crisv32_eth_set_rx_mode(struct net_device *dev);
static int crisv32_eth_ioctl(struct net_device *dev, struct ifreq *ifr,
			     int cmd);
static int crisv32_eth_set_config(struct net_device *dev, struct ifmap *map);
static void crisv32_eth_negotiate(struct net_device *dev);
static void crisv32_eth_set_speed(struct net_device *dev, unsigned long speed);
#ifndef CONFIG_ETRAX_NO_PHY
static void crisv32_eth_check_duplex(struct timer_list *t);
static void crisv32_eth_check_speed(struct timer_list *t);
#endif

static void crisv32_eth_set_duplex(struct net_device *dev, enum duplex);
static int crisv32_eth_probe_transceiver(struct net_device *dev);

static const struct ethtool_ops crisv32_ethtool_ops;

#ifndef CONFIG_ETRAX_NO_PHY
static void generic_check_speed(struct net_device *dev);
static void generic_check_duplex(struct net_device *dev);
static void broadcom_check_speed(struct net_device *dev);
static void broadcom_check_duplex(struct net_device *dev);
static void tdk_check_speed(struct net_device *dev);
static void tdk_check_duplex(struct net_device *dev);
static void intel_check_speed(struct net_device *dev);
static void intel_check_duplex(struct net_device *dev);
static void national_check_speed(struct net_device *dev);
static void national_check_duplex(struct net_device *dev);
static void vitesse_check_speed(struct net_device *dev);
static void vitesse_check_duplex(struct net_device *dev);
static void davicom_check_speed(struct net_device *dev);
static void davicom_check_duplex(struct net_device *dev);
#endif

#ifdef CONFIG_NET_POLL_CONTROLLER
static void crisv32_netpoll(struct net_device *dev);
#endif

static void crisv32_clear_network_leds(struct timer_list *t);
static void crisv32_set_network_leds(int active, struct net_device *dev);

static int crisv32_eth_get_mdio_reg(struct net_device *dev,
				    int phyid, int reg_num);
static void crisv32_eth_set_mdio_reg(struct net_device *dev,
				     int phyid, int reg_num, int val);
static void crisv32_eth_send_mdio_cmd(struct net_device *dev,
				      unsigned short cmd, int write_cmd);
static void crisv32_eth_send_mdio_bit(struct net_device *dev,
				      unsigned char bit);
static unsigned char crisv32_eth_receive_mdio_bit(struct net_device *dev);

static struct net_device_stats *crisv32_get_stats(struct net_device *dev);
static void crisv32_start_dma_out(struct crisv32_ethernet_local *np);

#endif /* _ETRAX_ETHERNET_H_ */
