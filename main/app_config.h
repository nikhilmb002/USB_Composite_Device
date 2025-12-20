#pragma once

#include "sdkconfig.h"

/** Human-readable application identity. */
#define APP_NAME "USB Composite Device"
#define APP_TAG  "app"

/** USB class layout. */
#define APP_USB_ITF_MSC       0
#define APP_USB_ITF_CDC       1
#define APP_USB_ITF_CDC_DATA  2
#define APP_USB_ITF_COUNT     3
#define APP_USB_CDC_INSTANCE  0

/** Endpoint addresses (must stay unique across all functions). */
#define APP_USB_EP_MSC_OUT    0x01
#define APP_USB_EP_MSC_IN     0x81
#define APP_USB_EP_CDC_NOTIF  0x82
#define APP_USB_EP_CDC_OUT    0x02
#define APP_USB_EP_CDC_IN     0x83

/** Full-Speed bulk packet size; see docs/descriptors.md. */
#define APP_USB_EP_BULK_SIZE  64
#define APP_USB_EP_NOTIF_SIZE 16

/** Storage geometry. */
#define APP_SECTOR_SIZE       512
#define APP_MSC_CACHE_SECTORS CONFIG_APP_MSC_CACHE_SECTORS
#define APP_MSC_CACHE_BYTES   (APP_MSC_CACHE_SECTORS * APP_SECTOR_SIZE)

/** Console stream buffer sizes. */
#define APP_CDC_RX_BUFFER_SIZE CONFIG_APP_CDC_RX_BUFFER_SIZE
#define APP_CDC_TX_BUFFER_SIZE CONFIG_APP_CDC_TX_BUFFER_SIZE
