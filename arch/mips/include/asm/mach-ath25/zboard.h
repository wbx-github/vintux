/*
 * Copyright (C) 2009 Lukas Kuna, Evkanet, s.r.o.
 * Copyright (C) 2012 Gabor Dee, dtech(.hu)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#ifndef _ZBOARD_H
#define _ZBOARD_H


#define ZBOARD_BOARD_STRING_OFFSET	16
#define ZBOARD_BOARD_STRING_LENGTH	52

#define ZBOARD_KERNEL_INFO_OFFSET	86

#define ZBOARD_LOADER_MAC_OFFSET	68


enum zboard_device_list
{
	ZBOARD_OVISLINK_WLA5000AP = 0,
	ZBOARD_WNC_RDAA81,
};

struct zboard_device
{
	enum zboard_device_list device;
	char *device_name;
	char *board_string;
};

#define ZBOARD_DEV_DEF(a, b, c) { \
				.device = a, \
				.device_name = b, \
				.board_string = c \
			     }

static struct zboard_device zboard_devices[] = {

	/* Ovislink */
	ZBOARD_DEV_DEF(ZBOARD_OVISLINK_WLA5000AP, "Ovislink WLA-5000AP",
		    "OVISCA401 Atheors 2312 11a/g Wireless EA"),

	/* WNC */
	ZBOARD_DEV_DEF(ZBOARD_WNC_RDAA81, "Wistron RDAA-81 (CA8-PRO)",
		    "CA804.SOB Atheors 2312 11a/g Wireless AP"),

	ZBOARD_DEV_DEF(0, NULL, NULL)
};



struct zboard_kernel_info
{
	u32 kernel_length;
	u32 kernel_crc;
};


#endif
