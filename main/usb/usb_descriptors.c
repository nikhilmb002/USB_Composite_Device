/*
 * USB descriptors for the composite CDC-ACM + MSC device.
 *
 * The descriptor bytes are assembled from the TinyUSB templates so that the
 * class-specific sections stay in sync with the library. See
 * docs/descriptors.md for the resulting byte map and endpoint allocation.
 */

#include "usb_descriptors.h"

#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "esp_mac.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "version.h"

static const char *TAG = "usb_desc";

/* Interface numbering: MSC first so that the mass-storage function is easy to
 * identify in host tools; the CDC function occupies the following two. */
enum {
    ITF_NUM_MSC = APP_USB_ITF_MSC,
    ITF_NUM_CDC = APP_USB_ITF_CDC,
    ITF_NUM_CDC_DATA = APP_USB_ITF_CDC_DATA,
    ITF_NUM_TOTAL = APP_USB_ITF_COUNT,
};

/* String indices. */
enum {
    STR_IDX_LANGID = 0,
    STR_IDX_MANUFACTURER = 1,
    STR_IDX_PRODUCT = 2,
    STR_IDX_SERIAL = 3,
    STR_IDX_MSC = 4,
    STR_IDX_CDC = 5,
    STR_IDX_COUNT = 6,
};

#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_MSC_DESC_LEN + TUD_CDC_DESC_LEN)

/* esp_tinyusb truncates strings at 31 characters (MAX_DESC_BUF_SIZE - 1).
 * Catch accidental overlong Kconfig values at build time. */
_Static_assert(sizeof(CONFIG_APP_USB_MANUFACTURER) - 1 <= 31,
               "CONFIG_APP_USB_MANUFACTURER must be at most 31 characters");
_Static_assert(sizeof(CONFIG_APP_USB_PRODUCT) - 1 <= 31,
               "CONFIG_APP_USB_PRODUCT must be at most 31 characters");
_Static_assert(STR_IDX_COUNT <= 8, "esp_tinyusb supports at most 8 string descriptors");

static const tusb_desc_device_t s_device_descriptor = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = CONFIG_APP_USB_VID,
    .idProduct = CONFIG_APP_USB_PID,
    .bcdDevice = FW_USB_BCD_DEVICE,
    .iManufacturer = STR_IDX_MANUFACTURER,
    .iProduct = STR_IDX_PRODUCT,
    .iSerialNumber = STR_IDX_SERIAL,
    .bNumConfigurations = 1,
};

static const uint8_t s_configuration_descriptor[] = {
    /* Configuration: 1 configuration, 3 interfaces, bus powered, 500 mA. */
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, STR_IDX_LANGID, CONFIG_TOTAL_LEN, 0x00, 250),

    /* Interface 0: mass storage, bulk-only transport, two bulk endpoints. */
    TUD_MSC_DESCRIPTOR(ITF_NUM_MSC, STR_IDX_MSC, APP_USB_EP_MSC_OUT, APP_USB_EP_MSC_IN,
                       APP_USB_EP_BULK_SIZE),

    /* Interfaces 1-2: CDC-ACM with IAD, notification endpoint and data pair. */
    TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, STR_IDX_CDC, APP_USB_EP_CDC_NOTIF, APP_USB_EP_NOTIF_SIZE,
                       APP_USB_EP_CDC_OUT, APP_USB_EP_CDC_IN, APP_USB_EP_BULK_SIZE),
};

_Static_assert(sizeof(s_configuration_descriptor) == CONFIG_TOTAL_LEN,
               "Configuration descriptor length mismatch with TinyUSB templates");

static char s_serial_number[16] = "000000000000";

static const char *s_string_descriptors[STR_IDX_COUNT] = {
    (const char[]){0x09, 0x04},       /* 0: English (United States) */
    CONFIG_APP_USB_MANUFACTURER,      /* 1 */
    CONFIG_APP_USB_PRODUCT,           /* 2 */
    s_serial_number,                  /* 3: filled from eFuse at boot */
    "Mass Storage",                   /* 4 */
    "CDC ACM Console",                /* 5 */
};

void usb_descriptors_init(void)
{
#if CONFIG_APP_USB_SERIAL_FROM_MAC
    uint8_t mac[6] = {0};
    esp_err_t err = esp_efuse_mac_get_default(mac);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "factory MAC unavailable (%s), using placeholder serial",
                 esp_err_to_name(err));
        return;
    }
    snprintf(s_serial_number, sizeof(s_serial_number), "%02X%02X%02X%02X%02X%02X", mac[0], mac[1],
             mac[2], mac[3], mac[4], mac[5]);
#else
    snprintf(s_serial_number, sizeof(s_serial_number), "000000000000");
#endif
}

const tusb_desc_device_t *usb_descriptors_device(void)
{
    return &s_device_descriptor;
}

const uint8_t *usb_descriptors_configuration(uint16_t *length)
{
    if (length != NULL) {
        *length = sizeof(s_configuration_descriptor);
    }
    return s_configuration_descriptor;
}

const char **usb_descriptors_strings(size_t *count)
{
    if (count != NULL) {
        *count = STR_IDX_COUNT;
    }
    return (const char **)s_string_descriptors;
}

const char *usb_descriptors_serial(void)
{
    return s_serial_number;
}
