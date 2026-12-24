# SPDX-License-Identifier: GPL-2.0
obj-y := board.o board_mac.o bootargs.o cachectl.o flash.o ubi32-gpio.o
obj-$(CONFIG_PCI) += pcibios.o pcie.o pcie_io.o pcie_phy.o
obj-$(CONFIG_PCI_MSI) += pcie_msi.o
ifneq ($(CONFIG_USB_DWC2),)
obj-y += usb_dwc.o
endif
obj-$(CONFIG_UBICOM_INPUT) += ubicom32input.o
