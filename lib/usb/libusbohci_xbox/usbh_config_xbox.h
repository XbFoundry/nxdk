/**
 * @file usbh_config_xbox.h
 * @version V1.00
 * @brief Xbox configuration for the USB host library.
 *
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (C) 2018 Nuvoton Technology Corp. All rights reserved.
 * Copyright (C) 2021 Ryan Wendland (Xbox port)
 */

#ifndef _USBH_CONFIG_H_
#define _USBH_CONFIG_H_

/* Hardware settings */
#define NON_CACHE_MASK 0
#define USB_IRQ 1
#define ENABLE_OHCI_IRQ() _ohci->HcInterruptEnable |= USBH_HcInterruptEnable_MIE_Msk
#define DISABLE_OHCI_IRQ() _ohci->HcInterruptDisable = USBH_HcInterruptDisable_MIE_Msk
#define IS_OHCI_IRQ_ENABLED() ((_ohci->HcInterruptEnable & USBH_HcInterruptEnable_MIE_Msk) != 0)
#define ENABLE_EHCI_IRQ()
#define DISABLE_EHCI_IRQ()
#define IS_EHCI_IRQ_ENABLED() 0

#define ENABLE_OHCI /**< Enable the OHCI host controller. */
#define OHCI_PORT_CNT 4 /**< Number of OHCI root hub ports. */
// #define OHCI_PER_PORT_POWER /* Enable per-port power for the OHCI root hub. */

/** Number of frames reserved when scheduling OHCI isochronous transfers. */
#define OHCI_ISO_DELAY 4

/**
 * Bytes reserved for each connected device's configuration descriptor.
 * The USB core releases the buffer when the device disconnects.
 */
#define MAX_DESC_BUFF_SIZE 4096

/* Memory allocation settings */
#ifndef MAX_UDEV_DRIVER
  #define MAX_UDEV_DRIVER 8 /*!< Maximum number of registered drivers. */
#endif
#ifndef MAX_ALT_PER_IFACE
  #define MAX_ALT_PER_IFACE 12 /*!< Maximum number of alternate settings per interface. */
#endif
#ifndef MAX_EP_PER_IFACE
  #define MAX_EP_PER_IFACE 15 /*!< Maximum number of endpoints per interface. */
#endif
#ifndef MAX_HUB_DEVICE
  #define MAX_HUB_DEVICE 8 /*!< Maximum number of hub devices. */
#endif

/**
 * Fixed allocation unit size for the OHCI hardware descriptor pool.
 * EDs, TDs, and ITDs may require one or more units.
 */
#define MEM_POOL_UNIT_SIZE 128
#ifndef MEM_POOL_UNIT_NUM
  // Four Controller S gamepads and their internal hubs use about 50 units.
  // The default reserves roughly twice that.
  #define MEM_POOL_UNIT_NUM 96 /*!< Increase this or the heap size if allocation fails. */
#endif

/* USB library memory pool for device descriptors and pipe transfer buffers. */
#ifndef USB_MEMORY_POOL_SIZE
  #define USB_MEMORY_POOL_SIZE (512 * 1024)
#endif

/* Debug settings */
// #define ENABLE_ERROR_MSG /* Enable error messages. */
// #define ENABLE_DEBUG_MSG /* Enable debug messages. */
// #define ENABLE_VERBOSE_DEBUG /* Enable verbose debug messages. */
// #define DUMP_DESCRIPTOR /* Dump descriptors. */

#ifdef ENABLE_ERROR_MSG
  #define USB_error sysprintf
#else
  #define USB_error(...)
#endif

#ifdef ENABLE_DEBUG_MSG
  #define USB_debug sysprintf
  #ifdef ENABLE_VERBOSE_DEBUG
    #define USB_vdebug sysprintf
  #else
    #define USB_vdebug(...)
  #endif
#else
  #define USB_debug(...)
  #define USB_vdebug(...)
#endif

#define USBH ((USBH_T *) 0xFED00000)
#define HSUSBH ((HSUSBH_T *) NULL)
#endif /* _USBH_CONFIG_H_ */
