/*
 * Copyright 2004-2008 Analog Devices Inc.
 *
 * Licensed under the GPL-2 or later.
 */

#ifndef _ASM_BFIN_MODULE_H
#define _ASM_BFIN_MODULE_H

#include <asm-generic/module.h>

struct mod_arch_specific {
	void	*text_l1;
	void	*data_a_l1;
	void	*bss_a_l1;
	void	*data_b_l1;
	void	*bss_b_l1;
	void	*text_l2;
	void	*data_l2;
	void	*bss_l2;
};
#endif				/* _ASM_BFIN_MODULE_H */
