// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * MikroTik RouterBOARD NAND driver for MPC83xx/MPC85xx-based platforms
 * (RB333, RB600, RB800).
 *
 * Copyright (C) 2008-2011 Noah Fontes <nfontes@invectorate.com>
 * Copyright (C) 2009 Michael Guntsche <mike@it-loops.com>
 * Copyright (C) Mikrotik 2007
 *
 * The NAND data bus sits on a local bus chip select driven by UPM A; a
 * second chip select (UPM B, "nnand"/"sync") is only read to make sure the
 * local bus has finished the previous NAND cycle. R/B, nCE, CLE and ALE are
 * plain GPIOs on one QE parallel I/O port (port C on the RB333).
 *
 * Like MikroTik's own driver, the pin configuration is left as RouterBOOT
 * set it up; only the port data register is read and written.
 *
 * Ported to the raw NAND API of Linux 5.15.
 */

#include <linux/init.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/io.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/rawnand.h>
#include <linux/mtd/partitions.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#define DRV_NAME "rbppc_nand"
#define DRV_VERSION "0.3.1"

/* QE parallel I/O port registers (struct qe_pio_regs) */
#define QE_PIO_CPODR		0x00
#define QE_PIO_CPDATA		0x04
#define QE_PIO_CPDIR1		0x08
#define QE_PIO_CPDIR2		0x0c
#define QE_PIO_CPPAR1		0x10
#define QE_PIO_CPPAR2		0x14
#define QE_PIO_PINS		32

/* set to 1 to print the local bus and NAND port setup at probe time */
#define RBPPC_NAND_DEBUG	0

struct rbppc_nand_prv {
	struct nand_chip chip;

	/* all four control lines live on one QE parallel I/O port */
	void __iomem *gpio_base;
	u32 rnb_mask;
	u32 nce_mask;
	u32 cle_mask;
	u32 ale_mask;

	void __iomem *cmd_sync;

	struct device *dev;
};

/*
 * OOB layout of the NAND as written by RouterBOOT/RouterOS (checked on a
 * RouterOS 3.30 kernel partition of an RB333): the yaffs1 layout also used
 * by OpenWrt for the RB532. Software Hamming ECC, 3 bytes per 256 bytes,
 * kernel default (non-SmartMedia) byte order:
 *
 *   ECC bytes:  8, 9, 10 (first 256 bytes), 13, 14, 15 (second 256 bytes)
 *   free bytes: 0-3, 6-7, 11-12, 4   (byte 5 is the bad block marker)
 *
 * The order of the free regions is kept as in the original layout, because
 * yaffs packs its tags into the free bytes in that order.
 */
static const struct {
	u8 offset;
	u8 length;
} rbppc_nand_oob_16_ecc[] = {
	{ 8, 3 }, { 13, 3 },
}, rbppc_nand_oob_16_free[] = {
	{ 0, 4 }, { 6, 2 }, { 11, 2 }, { 4, 1 },
};

static int rbppc_nand_ooblayout_ecc(struct mtd_info *mtd, int section,
				    struct mtd_oob_region *oobregion)
{
	if (section >= ARRAY_SIZE(rbppc_nand_oob_16_ecc))
		return -ERANGE;

	oobregion->offset = rbppc_nand_oob_16_ecc[section].offset;
	oobregion->length = rbppc_nand_oob_16_ecc[section].length;

	return 0;
}

static int rbppc_nand_ooblayout_free(struct mtd_info *mtd, int section,
				     struct mtd_oob_region *oobregion)
{
	if (section >= ARRAY_SIZE(rbppc_nand_oob_16_free))
		return -ERANGE;

	oobregion->offset = rbppc_nand_oob_16_free[section].offset;
	oobregion->length = rbppc_nand_oob_16_free[section].length;

	return 0;
}

static const struct mtd_ooblayout_ops rbppc_nand_ooblayout_ops = {
	.ecc = rbppc_nand_ooblayout_ecc,
	.free = rbppc_nand_ooblayout_free,
};

static inline u32 rbppc_nand_gpio_read(struct rbppc_nand_prv *prv)
{
	return in_be32(prv->gpio_base + QE_PIO_CPDATA);
}

static int rbppc_nand_dev_ready(struct nand_chip *chip)
{
	struct rbppc_nand_prv *prv = nand_get_controller_data(chip);

	return !!(rbppc_nand_gpio_read(prv) & prv->rnb_mask);
}

static void rbppc_nand_cmd_ctrl(struct nand_chip *chip, int cmd,
				unsigned int ctrl)
{
	struct rbppc_nand_prv *prv = nand_get_controller_data(chip);

	if (ctrl & NAND_CTRL_CHANGE) {
		u32 val = rbppc_nand_gpio_read(prv);
		u32 ctrls = prv->nce_mask | prv->cle_mask | prv->ale_mask;

		/*
		 * While the chip is selected (nCE low), make sure the local
		 * bus has finished the previous NAND access before the
		 * control lines change.
		 */
		if (!(val & prv->nce_mask))
			readb(prv->cmd_sync);

		if (ctrl & NAND_CLE)
			val |= prv->cle_mask;
		else
			val &= ~prv->cle_mask;
		if (ctrl & NAND_ALE)
			val |= prv->ale_mask;
		else
			val &= ~prv->ale_mask;
		if (ctrl & NAND_NCE)
			val &= ~prv->nce_mask;
		else
			val |= prv->nce_mask;

		out_be32(prv->gpio_base + QE_PIO_CPDATA, val);

		/* make sure the GPIO outputs have changed */
		val ^= rbppc_nand_gpio_read(prv);
		if (val & ctrls)
			dev_err_ratelimited(prv->dev,
					    "NAND GPO change failed 0x%08x\n",
					    val);
	}

	if (cmd != NAND_CMD_NONE)
		writeb(cmd, chip->legacy.IO_ADDR_W);
}

static void rbppc_nand_read_buf(struct nand_chip *chip, u8 *buf, int len)
{
	readsb(chip->legacy.IO_ADDR_R, buf, len);
}

static void rbppc_nand_write_buf(struct nand_chip *chip, const u8 *buf,
				 int len)
{
	writesb(chip->legacy.IO_ADDR_W, buf, len);
}

/*
 * Look up control line @index ("gpios" property: R/B, nCE, CLE, ALE) and
 * return its bit mask in the port data register. All four lines must be on
 * the same port; the port registers are mapped on the first call.
 */
static int rbppc_nand_get_line(struct rbppc_nand_prv *prv,
			       struct device_node *dn, int index,
			       struct device_node **port, u32 *mask)
{
	struct device *dev = prv->dev;
	struct of_phandle_args args;
	int ret;

	ret = of_parse_phandle_with_args(dn, "gpios", "#gpio-cells", index,
					 &args);
	if (ret) {
		dev_err(dev, "No GPIO %d found in \"gpios\"\n", index);
		return ret;
	}

	if (args.args_count < 1 || args.args[0] >= QE_PIO_PINS) {
		dev_err(dev, "Bad GPIO specifier %d\n", index);
		ret = -EINVAL;
		goto out;
	}

	if (!*port) {
		*port = of_node_get(args.np);
		prv->gpio_base = of_iomap(args.np, 0);
		if (!prv->gpio_base) {
			dev_err(dev, "Could not map GPIO port %pOF\n",
				args.np);
			ret = -ENOMEM;
			goto out;
		}
	} else if (*port != args.np) {
		dev_err(dev, "All NAND GPIOs must be on one port\n");
		ret = -EINVAL;
		goto out;
	}

	*mask = 1u << (QE_PIO_PINS - 1 - args.args[0]);
out:
	of_node_put(args.np);
	return ret;
}

static void __iomem *rbppc_nand_map(struct rbppc_nand_prv *prv,
				    struct device_node *dn, int index,
				    const char *what)
{
	struct device *dev = prv->dev;
	struct resource res;

	if (of_address_to_resource(dn, index, &res)) {
		dev_err(dev, "No reg property found for %s (%d)\n", what, index);
		return IOMEM_ERR_PTR(-EINVAL);
	}

	if (!devm_request_mem_region(dev, res.start, resource_size(&res),
				     DRV_NAME)) {
		dev_err(dev, "Could not reserve %s memory\n", what);
		return IOMEM_ERR_PTR(-EBUSY);
	}

	return devm_ioremap(dev, res.start, resource_size(&res)) ?:
	       IOMEM_ERR_PTR(-ENOMEM);
}

#if RBPPC_NAND_DEBUG
/* local bus chip selects / UPM modes and the NAND port configuration */
static void rbppc_nand_dump_hw(struct rbppc_nand_prv *prv)
{
	struct device *dev = prv->dev;
	struct device_node *np;
	void __iomem *lbc;
	int i;

	np = of_find_compatible_node(NULL, NULL, "fsl,pq2pro-localbus");
	lbc = np ? of_iomap(np, 0) : NULL;
	of_node_put(np);
	if (lbc) {
		for (i = 0; i < 4; i++)
			dev_info(dev, "LBC BR%d %08x OR%d %08x\n", i,
				 in_be32(lbc + 8 * i), i,
				 in_be32(lbc + 8 * i + 4));
		dev_info(dev, "LBC MAMR %08x MBMR %08x MCMR %08x LBCR %08x LCRR %08x\n",
			 in_be32(lbc + 0x70), in_be32(lbc + 0x74),
			 in_be32(lbc + 0x78), in_be32(lbc + 0xd0),
			 in_be32(lbc + 0xd4));
		iounmap(lbc);
	}

	dev_info(dev, "port CPODR %08x CPDATA %08x CPDIR1 %08x CPDIR2 %08x CPPAR1 %08x CPPAR2 %08x\n",
		 in_be32(prv->gpio_base + QE_PIO_CPODR),
		 in_be32(prv->gpio_base + QE_PIO_CPDATA),
		 in_be32(prv->gpio_base + QE_PIO_CPDIR1),
		 in_be32(prv->gpio_base + QE_PIO_CPDIR2),
		 in_be32(prv->gpio_base + QE_PIO_CPPAR1),
		 in_be32(prv->gpio_base + QE_PIO_CPPAR2));
}
#else
static inline void rbppc_nand_dump_hw(struct rbppc_nand_prv *prv) { }
#endif

static int rbppc_nand_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *dn = dev->of_node;
	struct rbppc_nand_prv *prv;
	struct device_node *port;
	struct nand_chip *chip;
	struct mtd_info *mtd;
	void __iomem *io_addr;
	int ret;

	dev_info(dev, "MikroTik RouterBOARD NAND driver for "
		 "MPC83xx/MPC85xx-based platforms, version " DRV_VERSION "\n");

	prv = devm_kzalloc(dev, sizeof(*prv), GFP_KERNEL);
	if (!prv)
		return -ENOMEM;

	prv->dev = dev;

	port = NULL;
	ret = rbppc_nand_get_line(prv, dn, 0, &port, &prv->rnb_mask);
	if (!ret)
		ret = rbppc_nand_get_line(prv, dn, 1, &port, &prv->nce_mask);
	if (!ret)
		ret = rbppc_nand_get_line(prv, dn, 2, &port, &prv->cle_mask);
	if (!ret)
		ret = rbppc_nand_get_line(prv, dn, 3, &port, &prv->ale_mask);
	of_node_put(port);
	if (ret)
		goto err_unmap_gpio;

	io_addr = rbppc_nand_map(prv, dn, 0, "IO");
	if (IS_ERR(io_addr)) {
		ret = PTR_ERR(io_addr);
		goto err_unmap_gpio;
	}

	prv->cmd_sync = rbppc_nand_map(prv, dn, 1, "sync");
	if (IS_ERR(prv->cmd_sync)) {
		ret = PTR_ERR(prv->cmd_sync);
		goto err_unmap_gpio;
	}

	rbppc_nand_dump_hw(prv);

	chip = &prv->chip;
	mtd = nand_to_mtd(chip);

	nand_set_controller_data(chip, prv);
	mtd->name = DRV_NAME;
	mtd->owner = THIS_MODULE;
	mtd->dev.parent = dev;

	chip->legacy.IO_ADDR_R = io_addr;
	chip->legacy.IO_ADDR_W = io_addr;
	chip->legacy.dev_ready = rbppc_nand_dev_ready;
	chip->legacy.cmd_ctrl = rbppc_nand_cmd_ctrl;
	chip->legacy.read_buf = rbppc_nand_read_buf;
	chip->legacy.write_buf = rbppc_nand_write_buf;
	chip->legacy.chip_delay = 25;

	/* software Hamming ECC in the RouterBOOT OOB layout, see above */
	chip->ecc.engine_type = NAND_ECC_ENGINE_TYPE_SOFT;
	chip->ecc.algo = NAND_ECC_ALGO_HAMMING;
	mtd_set_ooblayout(mtd, &rbppc_nand_ooblayout_ops);

	/*
	 * The flash node is attached only after nand_scan(): with a node,
	 * 5.15 replaces chip->ecc.algo/size/strength by the (here absent)
	 * device tree ECC properties, and the scan then fails with -EINVAL.
	 */
	ret = nand_scan(chip, 1);
	if (!ret && mtd->oobsize != 16) {
		dev_err(dev, "unsupported OOB size %u, only 512 byte page "
			"NAND (16 byte OOB) is supported\n", mtd->oobsize);
		nand_cleanup(chip);
		ret = -EINVAL;
	}
	if (ret) {
		dev_err(dev, "RouterBOARD NAND device not found (%d)\n", ret);
		goto err_unmap_gpio;
	}

	/* partitions are in the "partitions" subnode of this node */
	nand_set_flash_node(chip, dn);

	ret = mtd_device_register(mtd, NULL, 0);
	if (ret) {
		dev_err(dev, "Could not register new MTD device\n");
		nand_cleanup(chip);
		goto err_unmap_gpio;
	}

	platform_set_drvdata(pdev, prv);

	return 0;

err_unmap_gpio:
	if (prv->gpio_base)
		iounmap(prv->gpio_base);
	return ret;
}

static void rbppc_nand_remove(struct platform_device *pdev)
{
	struct rbppc_nand_prv *prv = platform_get_drvdata(pdev);
	struct nand_chip *chip = &prv->chip;
	int ret;

	ret = mtd_device_unregister(nand_to_mtd(chip));
	WARN_ON(ret);
	nand_cleanup(chip);
	iounmap(prv->gpio_base);
}

static const struct of_device_id rbppc_nand_ids[] = {
	{ .compatible = "rb,nand", },
	{},
};
MODULE_DEVICE_TABLE(of, rbppc_nand_ids);

static struct platform_driver rbppc_nand_driver = {
	.probe	= rbppc_nand_probe,
	.remove = rbppc_nand_remove,
	.driver	= {
		.name = "rbppc-nand",
		.of_match_table = rbppc_nand_ids,
	},
};

module_platform_driver(rbppc_nand_driver);

MODULE_AUTHOR("Mikrotikls SIA");
MODULE_AUTHOR("Noah Fontes");
MODULE_AUTHOR("Michael Guntsche");
MODULE_DESCRIPTION("MikroTik RouterBOARD NAND driver for MPC83xx/MPC85xx-based platforms");
MODULE_LICENSE("GPL");
MODULE_VERSION(DRV_VERSION);
