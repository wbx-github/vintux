/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * drivers/net/ubi32_na.h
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
#ifndef _UBI32_NA_H
#define _UBI32_NA_H

#include <linux/types.h>
#include <asm/devtree.h>

/*
 * This is the interface of the firmware that runs on the other hardware threads
 * of the processor.  Don't change any of the structures.
 */

/*
 * sk_buff buffer size allocated and handed to the NA.
 */
#define NA_SKB_PAYLOAD_SIZE 1792

/*
 * The NA IPv4 rule creation structure.
 */
struct na_ipv4_rule_create {
	u8 protocol;		/* Protocol number */
	s32 flow_interface_num;	/* Flow interface number */
	u32 flow_ip;		/* Flow IP address */
	u32 flow_ip_xlate;		/* Translated flow IP address */
	u32 flow_ident;		/* Flow ident (e.g. port) */
	u32 flow_ident_xlate;	/* Translated flow ident (e.g. port) */
	u16 flow_mac[3];		/* Flow MAC address */
	u8 flow_window_scale;	/* Flow direction's window scaling factor */
	u32 flow_max_window;	/* Flow direction's largest seen window */
	u32 flow_end;		/* Flow direction's largest seen sequence + segment length */
	u32 flow_max_end;		/* Flow direction's largest seen ack + max(1, win) */
	s32 return_interface_num;	/* Return interface number */
	u32 return_ip;		/* Return IP address */
	u32 return_ip_xlate;	/* Translated return IP address */
	u32 return_ident;		/* Return ident (e.g. port) */
	u32 return_ident_xlate;	/* Translated return ident (e.g. port) */
	u16 return_mac[3];		/* Return MAC address */
	u8 return_window_scale;	/* Return direction's window scaling factor */
	u32 return_max_window;	/* Return direction's largest seen window */
	u32 return_end;		/* Return direction's largest seen sequence + segment length */
	u32 return_max_end;	/* Return direction's largest seen ack + max(1, win) */
	u8 flags;			/* Bit flags associated with the rule */
};

/*
 * NA IPv4 rule creation flags.
 */
#define NA_IPV4_RULE_CREATE_FLAG_NO_SEQ_CHECK 0x01
					/* Do not perform sequence number checks */

/*
 * The NA IPv4 rule destruction structure.
 */
struct na_ipv4_rule_destroy {
	u8 protocol;		/* Protocol number */
	u32 flow_ip;		/* Flow IP address */
	u32 flow_ident;		/* Flow ident (e.g. port) */
	u32 return_ip;		/* Return IP address */
	u32 return_ident;		/* Return ident (e.g. port) */
};

/*
 * The NA IPv6 rule creation structure.
 */
struct na_ipv6_rule_create {
	u8 protocol;		/* Protocol number */
	s32 flow_interface_num;	/* Flow interface number */
	u32 flow_ip[4];		/* Flow IP address */
	u32 flow_ident;		/* Flow ident (e.g. port) */
	u16 flow_mac[3];		/* Flow MAC address */
	u8 flow_window_scale;	/* Flow direction's window scaling factor */
	u32 flow_max_window;	/* Flow direction's largest seen window */
	u32 flow_end;		/* Flow direction's largest seen sequence + segment length */
	u32 flow_max_end;		/* Flow direction's largest seen ack + max(1, win) */
	s32 return_interface_num;	/* Return interface number */
	u32 return_ip[4];		/* Return IP address */
	u32 return_ident;		/* Return ident (e.g. port) */
	u16 return_mac[3];		/* Return MAC address */
	u8 return_window_scale;	/* Return direction's window scaling factor */
	u32 return_max_window;	/* Return direction's largest seen window */
	u32 return_end;		/* Return direction's largest seen sequence + segment length */
	u32 return_max_end;	/* Return direction's largest seen ack + max(1, win) */
	u8 flags;			/* Bit flags associated with the rule */
};

/*
 * NA IPv6 rule creation flags.
 */
#define NA_IPV6_RULE_CREATE_FLAG_NO_SEQ_CHECK 0x01
					/* Do not perform sequence number checks */

/*
 * The NA IPv6 rule destruction structure.
 */
struct na_ipv6_rule_destroy {
	u8 protocol;		/* Protocol number */
	u32 flow_ip[4];		/* Flow IP address */
	u32 flow_ident;		/* Flow ident (e.g. port) */
	u32 return_ip[4];		/* Return IP address */
	u32 return_ident;		/* Return ident (e.g. port) */
};

/*
 * The NA MAC address structure.
 */
struct na_mac_address_set {
	u8 mac_addr[6];		/* MAC address */
	s32 interface;		/* Interface for which MAC address will be set */
};

/*
 * Types of TX metadata.
 */
enum na_tx_metadata_types {
	NA_TX_METADATA_TYPE_IPV4_RULE_CREATE,
	NA_TX_METADATA_TYPE_IPV4_RULE_DESTROY,
	NA_TX_METADATA_TYPE_IPV6_RULE_CREATE,
	NA_TX_METADATA_TYPE_IPV6_RULE_DESTROY,
	NA_TX_METADATA_TYPE_MAC_ADDR_SET,
	NA_TX_METADATA_TYPE_DESTROY_ALL_RULES
};

/*
 * Structure that describes all TX metadata objects.
 */
struct na_tx_metadata_object {
	enum na_tx_metadata_types type;	/* Object type */
	union {				/* Sub-message type */
		struct na_ipv4_rule_create ipv4_rule_create;
		struct na_ipv4_rule_destroy ipv4_rule_destroy;
		struct na_ipv6_rule_create ipv6_rule_create;
		struct na_ipv6_rule_destroy ipv6_rule_destroy;
		struct na_mac_address_set mac_address_set;
	} sub;
};

/*
 * The NA IPv4 rule establish structure.
 */
struct na_ipv4_rule_establish {
	u32 index;			/* Slot ID for cache stats to host OS */
	u8 protocol;		/* Protocol number */
	s32 flow_interface;		/* Flow interface number */
	u32 flow_ip;		/* Flow IP address */
	u32 flow_ip_xlate;		/* Translated flow IP address */
	u32 flow_ident;		/* Flow ident (e.g. port) */
	u32 flow_ident_xlate;	/* Translated flow ident (e.g. port) */
	s32 return_interface;	/* Return interface number */
	u32 return_ip;		/* Return IP address */
	u32 return_ip_xlate;	/* Translated return IP address */
	u32 return_ident;		/* Return ident (e.g. port) */
	u32 return_ident_xlate;	/* Translated return ident (e.g. port) */
};

/*
 * The NA IPv4 rule sync structure.
 */
struct na_ipv4_rule_sync {
	u32 index;			/* Slot ID for cache stats to host OS */
	u32 flow_max_window;	/* Flow direction's largest seen window */
	u32 flow_end;		/* Flow direction's largest seen sequence + segment length */
	u32 flow_max_end;		/* Flow direction's largest seen ack + max(1, win) */
	u32 flow_rx_packet_count;	/* Flow interface's RX packet count */
	u32 flow_rx_byte_count;	/* Flow interface's RX byte count */
	u32 flow_tx_packet_count;	/* Flow interface's TX packet count */
	u32 flow_tx_byte_count;	/* Flow interface's TX byte count */
	u32 return_max_window;	/* Return direction's largest seen window */
	u32 return_end;		/* Return direction's largest seen sequence + segment length */
	u32 return_max_end;	/* Return direction's largest seen ack + max(1, win) */
	u32 return_rx_packet_count;
					/* Return interface's RX packet count */
	u32 return_rx_byte_count;	/* Return interface's RX byte count */
	u32 return_tx_packet_count;
					/* Return interface's TX packet count */
	u32 return_tx_byte_count;	/* Return interface's TX byte count */
	u32 inc_ticks;		/* Number of ticks since the last sync */
	u32 reason;		/* Reason for the sync */
};

/*
 * Rule sync reasons.
 */
#define NA_IPV4_RULE_SYNC_REASON_STATS 0
					/* Sync is to synchronize stats */
#define NA_IPV4_RULE_SYNC_REASON_FLUSH 1
					/* Sync is to flush a cache entry */
#define NA_IPV4_RULE_SYNC_REASON_EVICT 2
					/* Sync is to evict a cache entry */
#define NA_IPV4_RULE_SYNC_REASON_DESTROY 3
					/* Sync is to destroy a cache entry (requested by host OS) */

/*
 * The NA IPv6 rule establish structure.
 */
struct na_ipv6_rule_establish {
	u32 index;			/* Slot ID for cache stats to host OS */
	u8 protocol;		/* Protocol number */
	s32 flow_interface;		/* Flow interface number */
	u32 flow_ip[4];		/* Flow IP address */
	u32 flow_ident;		/* Flow ident (e.g. port) */
	s32 return_interface;	/* Return interface number */
	u32 return_ip[4];		/* Return IP address */
	u32 return_ident;		/* Return ident (e.g. port) */
};

/*
 * The NA IPv6 rule sync structure.
 */
struct na_ipv6_rule_sync {
	u32 index;			/* Slot ID for cache stats to host OS */
	u32 flow_max_window;	/* Flow direction's largest seen window */
	u32 flow_end;		/* Flow direction's largest seen sequence + segment length */
	u32 flow_max_end;		/* Flow direction's largest seen ack + max(1, win) */
	u32 flow_rx_packet_count;	/* Flow interface's RX packet count */
	u32 flow_rx_byte_count;	/* Flow interface's RX byte count */
	u32 flow_tx_packet_count;	/* Flow interface's TX packet count */
	u32 flow_tx_byte_count;	/* Flow interface's TX byte count */
	u32 return_max_window;	/* Return direction's largest seen window */
	u32 return_end;		/* Return direction's largest seen sequence + segment length */
	u32 return_max_end;	/* Return direction's largest seen ack + max(1, win) */
	u32 return_rx_packet_count;
					/* Return interface's RX packet count */
	u32 return_rx_byte_count;	/* Return interface's RX byte count */
	u32 return_tx_packet_count;
					/* Return interface's TX packet count */
	u32 return_tx_byte_count;	/* Return interface's TX byte count */
	u32 inc_ticks;		/* Number of ticks since the last sync */
	u32 reason;		/* Reason for the sync */
};

/*
 * Rule sync reasons.
 */
#define NA_IPV6_RULE_SYNC_REASON_STATS 0
					/* Sync is to synchronize stats */
#define NA_IPV6_RULE_SYNC_REASON_FLUSH 1
					/* Sync is to flush a cache entry */
#define NA_IPV6_RULE_SYNC_REASON_EVICT 2
					/* Sync is to evict a cache entry */
#define NA_IPV6_RULE_SYNC_REASON_DESTROY 3
					/* Sync is to destroy a cache entry (requested by host OS) */

/*
 * The NA per-GMAC statistics sync structure.
 */
struct na_gmac_stats_sync {
	s32 interface;		/* Interface number */
	u32 rx_bytes;		/* Number of RX bytes */
	u32 rx_packets;		/* Number of RX packets */
	u32 rx_errors;		/* Number of RX errors */
	u32 rx_receive_errors;	/* Number of RX receive errors */
	u32 rx_overflow_errors;	/* Number of RX overflow errors */
	u32 rx_descriptor_errors;	/* Number of RX descriptor errors */
	u32 rx_watchdog_timeout_errors;
					/* Number of RX watchdog timeout errors */
	u32 rx_crc_errors;		/* Number of RX CRC errors */
	u32 rx_late_collision_errors;
					/* Number of RX late collision errors */
	u32 rx_dribble_bit_errors;	/* Number of RX dribble bit errors */
	u32 rx_length_errors;	/* Number of RX length errors */
	u32 rx_ip_header_errors;	/* Number of RX IP header errors */
	u32 rx_ip_payload_errors;	/* Number of RX IP payload errors */
	u32 rx_no_buffer_errors;	/* Number of RX no-buffer errors */
	u32 rx_transport_csum_bypassed;
					/* Number of RX packets where the transport checksum was bypassed */
	u32 tx_bytes;		/* Number of TX bytes */
	u32 tx_packets;		/* Number of TX packets */
	u32 tx_collisions;		/* Number of TX collisions */
	u32 tx_errors;		/* Number of TX errors */
	u32 tx_jabber_timeout_errors;
					/* Number of TX jabber timeout errors */
	u32 tx_frame_flushed_errors;
					/* Number of TX frame flushed errors */
	u32 tx_loss_of_carrier_errors;
					/* Number of TX loss of carrier errors */
	u32 tx_no_carrier_errors;	/* Number of TX no carrier errors */
	u32 tx_late_collision_errors;
					/* Number of TX late collision errors */
	u32 tx_excessive_collision_errors;
					/* Number of TX excessive collision errors */
	u32 tx_excessive_deferral_errors;
					/* Number of TX excessive deferral errors */
	u32 tx_underflow_errors;	/* Number of TX underflow errors */
	u32 tx_ip_header_errors;	/* Number of TX IP header errors */
	u32 tx_ip_payload_errors;	/* Number of TX IP payload errors */
	u32 tx_dropped;		/* Number of TX dropped packets */
	u32 hw_errs[10];		/* GMAC DMA error counters */
	u32 rx_missed;		/* Number of RX packets missed by the DMA */
	u32 fifo_overflows;	/* Number of RX FIFO overflows signalled by the DMA */
	u32 gmac_total_ticks;	/* Total clock ticks spend inside the GMAC */
	u32 gmac_worst_case_ticks;	/* Worst case iteration of the GMAC in ticks */
	u32 gmac_iterations;	/* Number of iterations around the GMAC */
};

/*
 * Exeption events from PE
 */
enum exception_events_unknown {
	NA_EXCEPTION_EVENT_UNKNOWN_L2_PROTOCOL,
	NA_EXCEPTION_EVENT_UNKNOWN_LAST
};

/*
 * Exeption events from PE
 */
enum exception_events_ipv4 {
	NA_EXCEPTION_EVENT_IPV4_ICMP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_ICMP_UNHANDLED_TYPE,
	NA_EXCEPTION_EVENT_IPV4_ICMP_IPV4_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_ICMP_IPV4_UDP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_ICMP_IPV4_TCP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_ICMP_IPV4_UNKNOWN_PROTOCOL,
	NA_EXCEPTION_EVENT_IPV4_ICMP_NO_ICME,
	NA_EXCEPTION_EVENT_IPV4_ICMP_FLUSH_TO_HOST,
	NA_EXCEPTION_EVENT_IPV4_TCP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_TCP_NO_ICME,
	NA_EXCEPTION_EVENT_IPV4_TCP_IP_OPTION,
	NA_EXCEPTION_EVENT_IPV4_TCP_IP_FRAGMENT,
	NA_EXCEPTION_EVENT_IPV4_TCP_SMALL_TTL,
	NA_EXCEPTION_EVENT_IPV4_TCP_NEEDS_FRAGMENTATION,
	NA_EXCEPTION_EVENT_IPV4_TCP_FLAGS,
	NA_EXCEPTION_EVENT_IPV4_TCP_SEQ_EXCEEDS_RIGHT_EDGE,
	NA_EXCEPTION_EVENT_IPV4_TCP_SMALL_DATA_OFFS,
	NA_EXCEPTION_EVENT_IPV4_TCP_BAD_SACK,
	NA_EXCEPTION_EVENT_IPV4_TCP_BIG_DATA_OFFS,
	NA_EXCEPTION_EVENT_IPV4_TCP_SEQ_BEFORE_LEFT_EDGE,
	NA_EXCEPTION_EVENT_IPV4_TCP_ACK_EXCEEDS_RIGHT_EDGE,
	NA_EXCEPTION_EVENT_IPV4_TCP_ACK_BEFORE_LEFT_EDGE,
	NA_EXCEPTION_EVENT_IPV4_UDP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_UDP_NO_ICME,
	NA_EXCEPTION_EVENT_IPV4_UDP_IP_OPTION,
	NA_EXCEPTION_EVENT_IPV4_UDP_IP_FRAGMENT,
	NA_EXCEPTION_EVENT_IPV4_UDP_SMALL_TTL,
	NA_EXCEPTION_EVENT_IPV4_UDP_NEEDS_FRAGMENTATION,
	NA_EXCEPTION_EVENT_IPV4_WRONG_TARGET_MAC,
	NA_EXCEPTION_EVENT_IPV4_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_BAD_TOTAL_LENGTH,
	NA_EXCEPTION_EVENT_IPV4_BAD_CHECKSUM,
	NA_EXCEPTION_EVENT_IPV4_NON_INITIAL_FRAGMENT,
	NA_EXCEPTION_EVENT_IPV4_DATAGRAM_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_OPTIONS_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV4_UNKNOWN_PROTOCOL,
	NA_EXCEPTION_EVENT_IPV4_LAST
};

/*
 * Exeption events from PE
 */
enum exception_events_ipv6 {
	NA_EXCEPTION_EVENT_IPV6_ICMP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV6_ICMP_UNHANDLED_TYPE,
	NA_EXCEPTION_EVENT_IPV6_ICMP_IPV6_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV6_ICMP_IPV6_UDP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV6_ICMP_IPV6_TCP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV6_ICMP_IPV6_UNKNOWN_PROTOCOL,
	NA_EXCEPTION_EVENT_IPV6_ICMP_NO_ICME,
	NA_EXCEPTION_EVENT_IPV6_ICMP_FLUSH_TO_HOST,
	NA_EXCEPTION_EVENT_IPV6_TCP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV6_TCP_NO_ICME,
	NA_EXCEPTION_EVENT_IPV6_TCP_SMALL_HOP_LIMIT,
	NA_EXCEPTION_EVENT_IPV6_TCP_NEEDS_FRAGMENTATION,
	NA_EXCEPTION_EVENT_IPV6_TCP_FLAGS,
	NA_EXCEPTION_EVENT_IPV6_TCP_SEQ_EXCEEDS_RIGHT_EDGE,
	NA_EXCEPTION_EVENT_IPV6_TCP_SMALL_DATA_OFFS,
	NA_EXCEPTION_EVENT_IPV6_TCP_BAD_SACK,
	NA_EXCEPTION_EVENT_IPV6_TCP_BIG_DATA_OFFS,
	NA_EXCEPTION_EVENT_IPV6_TCP_SEQ_BEFORE_LEFT_EDGE,
	NA_EXCEPTION_EVENT_IPV6_TCP_ACK_EXCEEDS_RIGHT_EDGE,
	NA_EXCEPTION_EVENT_IPV6_TCP_ACK_BEFORE_LEFT_EDGE,
	NA_EXCEPTION_EVENT_IPV6_UDP_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV6_UDP_NO_ICME,
	NA_EXCEPTION_EVENT_IPV6_UDP_SMALL_HOP_LIMIT,
	NA_EXCEPTION_EVENT_IPV6_UDP_NEEDS_FRAGMENTATION,
	NA_EXCEPTION_EVENT_IPV6_WRONG_TARGET_MAC,
	NA_EXCEPTION_EVENT_IPV6_HEADER_INCOMPLETE,
	NA_EXCEPTION_EVENT_IPV6_UNKNOWN_PROTOCOL,
	NA_EXCEPTION_EVENT_IPV6_LAST
};

/*
 * The NA per-interface statistics sync structure.
 */
struct na_interface_stats_sync {
	s32 interface;		/* Interface number */
	u32 rx_packets;		/* Number of packets received */
	u32 rx_bytes;		/* Number of bytes received */
	u32 tx_packets;		/* Number of packets transmitted */
	u32 tx_bytes;		/* Number of bytes transmitted */
	u32 rx_errors;		/* Number of receive errors */
	u32 tx_errors;		/* Number of transmit errors */
	u32 tx_dropped;		/* Number of TX dropped packets */
	u32 collisions;		/* Number of TX and RX collisions */
	u32 host_rx_packets;	/* Number of RX packets received by host OS */
	u32 host_rx_bytes;		/* Number of RX bytes received by host OS */
	u32 host_tx_packets;	/* Number of TX packets sent by host OS */
	u32 host_tx_bytes;		/* Number of TX bytes sent by host OS */
	u32 rx_length_errors;	/* Number of RX length errors */
	u32 rx_overflow_errors;	/* Number of RX overflow errors */
	u32 rx_crc_errors;		/* Number of RX CRC errors */
	u32 exception_events_unknown[NA_EXCEPTION_EVENT_UNKNOWN_LAST];
					/* Number of unknown protocol exception events */
	u32 exception_events_ipv4[NA_EXCEPTION_EVENT_IPV4_LAST];
					/* Number of IPv4 exception events */
	u32 exception_events_ipv6[NA_EXCEPTION_EVENT_IPV6_LAST];
					/* Number of IPv6 exception events */
};

/*
 * The NA NA statistics sync structure.
 */
struct na_na_stats_sync {
	u32 ipv4_connection_create_requests;
					/* Number of IPv4 connection create requests */
	u32 ipv4_connection_create_collisions;
					/* Number of IPv4 connection create requests that collided with existing entries */
	u32 ipv4_connection_destroy_requests;
					/* Number of IPv4 connection destroy requests */
	u32 ipv4_connection_destroy_misses;
					/* Number of IPv4 connection destroy requests that missed the cache */
	u32 ipv4_connection_hash_hits;
					/* Number of IPv4 connection hash hits */
	u32 ipv4_connection_hash_reorders;
					/* Number of IPv4 connection hash reorders */
	u32 ipv4_connection_flushes;
					/* Number of IPv4 connection flushes */
	u32 ipv4_connection_evictions;
					/* Number of IPv4 connection evictions */
	u32 ipv6_connection_create_requests;
					/* Number of IPv6 connection create requests */
	u32 ipv6_connection_create_collisions;
					/* Number of IPv6 connection create requests that collided with existing entries */
	u32 ipv6_connection_destroy_requests;
					/* Number of IPv6 connection destroy requests */
	u32 ipv6_connection_destroy_misses;
					/* Number of IPv6 connection destroy requests that missed the cache */
	u32 ipv6_connection_hash_hits;
					/* Number of IPv6 connection hash hits */
	u32 ipv6_connection_hash_reorders;
					/* Number of IPv6 connection hash reorders */
	u32 ipv6_connection_flushes;
					/* Number of IPv6 connection flushes */
	u32 ipv6_connection_evictions;
					/* Number of IPv6 connection evictions */
	u32 pe_queue_dropped;	/* Number of packets dropped because the PE queue is too full */
	u32 pe_total_ticks;	/* Total clock ticks spend inside the PE */
	u32 pe_worst_case_ticks;	/* Worst case iteration of the PE in ticks */
	u32 pe_iterations;		/* Number of iterations around the PE */
	u32 except_queue_dropped;	/* Number of packets dropped because the exception queue is too full */
	u32 except_total_ticks;	/* Total clock ticks spend inside the PE */
	u32 except_worst_case_ticks;
					/* Worst case iteration of the exception path in ticks */
	u32 except_iterations;	/* Number of iterations around the PE */
	u32 pbuf_alloc_fails;	/* Number of pbuf allocations that have failed */
	u32 pbuf_payload_alloc_fails;
					/* Number of pbuf allocations that have failed because there were no free payloads */
};

/*
 * Types of RX metadata.
 */
enum na_rx_metadata_types {
	NA_RX_METADATA_TYPE_IPV4_RULE_ESTABLISH,
	NA_RX_METADATA_TYPE_IPV4_RULE_SYNC,
	NA_RX_METADATA_TYPE_IPV6_RULE_ESTABLISH,
	NA_RX_METADATA_TYPE_IPV6_RULE_SYNC,
	NA_RX_METADATA_TYPE_GMAC_STATS_SYNC,
	NA_RX_METADATA_TYPE_INTERFACE_STATS_SYNC,
	NA_RX_METADATA_TYPE_NA_STATS_SYNC
};

/*
 * Structure that describes all RX metadata objects.
 */
struct na_rx_metadata_object {
	enum na_rx_metadata_types type;	/* Object type */
	union {				/* Sub-message type */
		struct na_ipv4_rule_establish ipv4_rule_establish;
		struct na_ipv4_rule_sync ipv4_rule_sync;
		struct na_ipv6_rule_establish ipv6_rule_establish;
		struct na_ipv6_rule_sync ipv6_rule_sync;
		struct na_gmac_stats_sync gmac_stats_sync;
		struct na_interface_stats_sync interface_stats_sync;
		struct na_na_stats_sync na_stats_sync;
	} sub;
};

#define NA_MAX_INTERFACES 2		/* Maximum number of interfaces we support */
#define NA_NUM_TX_DESCRIPTORS 128	/* Number of transmit descriptors */
#define NA_NUM_RX_DESCRIPTORS 128	/* Number of receive descriptors */
#define NA_NUM_PUSH_DESCRIPTORS 128	/* Number of push (new) buffer descriptors */
#define NA_NUM_POP_DESCRIPTORS 128	/* Number of pop (old) buffer descriptors */

/*
 * The NA per-interface fields of the NA memory map.
 */
struct na_if_map_interface {
	volatile u32 status;	/* Per-interface status words */
	volatile u32 control;	/* Control word */
};

/*
 * na_if_map status "register" bit definitions.
 */
#define NA_IF_MAP_INTERFACE_STATUS_LINK_UP 0x00000001
					/* Interface link is up */

/*
 * The NA descriptor structure.  This structure is common for both transmit and receive.
 */
struct na_desc {
	volatile u16 status;	/* Status */
	volatile u16 buffer_len;	/* Length of buffer */
	volatile u32 buffer;	/* Buffer address */
	volatile u16 payload_offs;	/* Offset from the start of the buffer to the payload */
	volatile u16 payload_len;	/* Offset from the start of the buffer to the payload */
	volatile u32 opaque;	/* Opaque reference used by host OS */
	volatile u16 reserved;	/* Unused by the host OS */
	volatile s16 interface_num;	/* Interface number */
};

/*
 * The NA firmware of the WD My Net N900 (Ultra SDK used for firmware
 * 1.07.16) uses this 20 byte descriptor layout (16 bit status, interface
 * number at offset 18); with the old 16 byte layout every field after the
 * descriptor arrays (na_int, host_int, ...) is read from the wrong place.
 */

#define NA_DESC_STATUS_PKT 0x01		/* Descriptor is for packet data (0x01) or metadata (0x00) */
#define NA_DESC_STATUS_IPV4_IP_CHECKSUM_VALID 0x02
					/* Descriptor is for packet data where IPv4 header checksum is valid */
#define NA_DESC_STATUS_GEN_IPV4_IP_CHECKSUM 0x04
					/* Descriptor is for packet data where the IPv4 header checksum should be generated */
#define NA_DESC_STATUS_IP_TRANSPORT_CHECKSUM_VALID 0x08
					/* Descriptor is for packet data where the IP transport checksum is valid */
#define NA_DESC_STATUS_GEN_IP_TRANSPORT_CHECKSUM 0x10
					/* Descriptor is for packet data where the IP transport checksum should be generated */
#define NA_DESC_STATUS_FIRST_SEGMENT 0x20
					/* Descriptor contains the first segment of a frame */
#define NA_DESC_STATUS_LAST_SEGMENT 0x40
					/* Descriptor contains the last segment of a frame */
#define NA_DESC_STATUS_DISCARD 0x80	/* Descriptor is for a packet payload that should be discarded by the NA */

/*
 * The NA memory map.  This is a set of pseudo registers and descriptor
 * arrays exposed to the host OS.
 */
struct na_if_map {
	/*
	 * Per-interface info.
	 */
	struct na_if_map_interface per_if[NA_MAX_INTERFACES];

	/*
	 * NA status info.
	 */
	volatile u32 int_status;	/* Summary interrupt status word */
	volatile u32 int_enable;	/* Interrupt enable mask */

	/*
	 * Descriptor indicies and arrays used for packet processing.
	 */
	volatile u32 push_host_index;
					/* Push descriptor index for the next packet buffer to be pushed (host view) */
	const volatile u32 push_na_index;
					/* Push descriptor index for the next packet buffer to be pushed (NA view) */
	volatile u32 tx_host_index;
					/* TX descriptor index for the next packet to be sent (host view) */
	const volatile u32 tx_na_index;
					/* TX descriptor index for the next packet to be send (NA view) */
	const volatile u32 rx_na_index;
					/* RX descriptor index for the next packet to be received (NA view) */
	volatile u32 rx_host_index;
					/* RX descriptor index for the next packet to be received (host view) */
	const volatile u32 pop_na_index;
					/* Pop descriptor index for the next packet buffer to be popped (NA view) */
	volatile u32 pop_host_index;
					/* Pop descriptor index for the next packet buffer to be popped (host view) */

	struct na_desc rx_desc[NA_NUM_RX_DESCRIPTORS];
	struct na_desc tx_desc[NA_NUM_TX_DESCRIPTORS];
	struct na_desc push_desc[NA_NUM_PUSH_DESCRIPTORS];
	struct na_desc pop_desc[NA_NUM_POP_DESCRIPTORS];

	/*
	 * Info used by the host OS.
	 */
	const u32 na_int;		/* Interrupt used by the host OS to signal the NA */
	const u32 na_int_bit;	/* Interrupt bit that matches na_int */
	const u32 host_int;	/* Interrupt used by the NA to signal the host OS */
	const u32 host_int_bit;	/* Interrupt bit that matches host_int */
};

/*
 * na_if_map int_status "register" bit definitions.
 */
#define NA_IF_MAP_INT_STATUS_RX 0x00000001
					/* RX packets available */
#define NA_IF_MAP_INT_STATUS_POP 0x00000002
					/* Packet buffers available to be popped */
#define NA_IF_MAP_INT_STATUS_PUSH 0x00000004
					/* Packet buffers need to be pushed */
#define NA_IF_MAP_INT_STATUS_TX 0x00000008
					/* TX slots available */

/*
 * na_if_map int_enable "register" bit definitions.
 */
#define NA_IF_MAP_INT_ENABLE_RX 0x00000001
					/* RX packets available */
#define NA_IF_MAP_INT_ENABLE_POP 0x00000002
					/* Packet buffers available to be popped */
#define NA_IF_MAP_INT_ENABLE_PUSH 0x00000004
					/* Packet buffers need to be pushed */
#define NA_IF_MAP_INT_ENABLE_TX 0x00000008
					/* TX slots available */

/*
 * na_if_map control "register" bit definitions.
 */
#define NA_IF_MAP_CONTROL_RX_ENABLE 0x00000001
					/* RX enabled */
#define NA_IF_MAP_CONTROL_TX_ENABLE 0x00000002
					/* TX enabled */

/*
 * NA device tree node definition.
 */
struct na_devtree_node {
	struct devtree_node dn;		/* Base class (must be first) */
	u32 num_interfaces;	/* Number of interfaces */
	struct na_if_map *map;		/* Pointer to the NA interface memory map */
};

#endif /* _UBI32_NA_H */
