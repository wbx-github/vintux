// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-common/ubicom32input.c
 *   Ubicom32 Input driver
 *
 *   based on gpio-keys
 *
 * (C) Copyright 2009, Ubicom, Inc.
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
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 *
 *
 * TODO: add groups for inputs which can be sampled together (i.e. I2C)
 */

#include <linux/gpio.h>
#include <linux/input.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

#include <asm/ubicom32input.h>

struct ubicom32input_data {
	struct ubicom32input_platform_data	*pdata;
	u8					prev_state[];
};

static void ubicom32input_poll(struct input_dev *id)
{
	struct ubicom32input_data *ud = input_get_drvdata(id);
	struct ubicom32input_platform_data *pdata = ud->pdata;
	int sync_needed = 0;
	int i;

	for (i = 0; i < pdata->nbuttons; i++) {
		const struct ubicom32input_button *ub = &pdata->buttons[i];
		int val = gpio_get_value_cansleep(ub->gpio);

		if (val == ud->prev_state[i])
			continue;
		ud->prev_state[i] = val;

		input_event(id, ub->type ? ub->type : EV_KEY, ub->code,
			    val != ub->active_low);
		sync_needed = 1;
	}
	if (sync_needed)
		input_sync(id);
}

static int ubicom32input_probe(struct platform_device *pdev)
{
	struct ubicom32input_platform_data *pdata = dev_get_platdata(&pdev->dev);
	struct ubicom32input_data *ud;
	struct input_dev *input;
	int i, ret;

	if (!pdata)
		return -EINVAL;

	ud = devm_kzalloc(&pdev->dev, struct_size(ud, prev_state, pdata->nbuttons),
			  GFP_KERNEL);
	input = devm_input_allocate_device(&pdev->dev);
	if (!ud || !input)
		return -ENOMEM;

	ud->pdata = pdata;
	input_set_drvdata(input, ud);

	input->name = pdata->name ? pdata->name : "Ubicom32 Input";
	input->phys = "ubicom32input/input0";
	input->id.bustype = BUS_HOST;

	for (i = 0; i < pdata->nbuttons; i++) {
		const struct ubicom32input_button *ub = &pdata->buttons[i];

		ret = devm_gpio_request_one(&pdev->dev, ub->gpio, GPIOF_IN,
					    ub->desc ? ub->desc : "ubicom32input");
		if (ret)
			return dev_err_probe(&pdev->dev, ret,
					     "failed to request GPIO %d\n",
					     ub->gpio);

		/* There will be an event at the first poll if it is pressed. */
		ud->prev_state[i] = ub->active_low;
		input_set_capability(input, ub->type ? ub->type : EV_KEY,
				     ub->code);
	}

	ret = input_setup_polling(input, ubicom32input_poll);
	if (ret)
		return ret;
	input_set_poll_interval(input,
				pdata->poll_interval ? pdata->poll_interval : 50);

	return input_register_device(input);
}

static struct platform_driver ubicom32input_driver = {
	.driver	= {
		.name	= "ubicom32input",
	},
	.probe	= ubicom32input_probe,
};
module_platform_driver(ubicom32input_driver);

MODULE_AUTHOR("Pat Tjin <pattjin@ubicom.com>");
MODULE_DESCRIPTION("Ubicom32 Input Driver");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:ubicom32input");
