#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    USB_DEVICE_SPEED_UNKNOWN = 0,
    USB_DEVICE_SPEED_LOW,
    USB_DEVICE_SPEED_FULL,
    USB_DEVICE_SPEED_HIGH,
} usb_device_speed_t;

typedef struct {
    bool installed;
    bool mounted;
    bool suspended;
    uint32_t mount_count;
    int64_t mounted_since_us;
    usb_device_speed_t speed;
} usb_device_status_t;

/** Install the USB PHY and the TinyUSB device stack with the custom descriptors. */
esp_err_t usb_device_start(void);

bool usb_device_is_mounted(void);
bool usb_device_is_suspended(void);
usb_device_speed_t usb_device_speed(void);

/** Copy a coherent-enough snapshot for display; safe to call from any task. */
void usb_device_get_status(usb_device_status_t *out);

const char *usb_device_speed_name(usb_device_speed_t speed);

#ifdef __cplusplus
}
#endif
