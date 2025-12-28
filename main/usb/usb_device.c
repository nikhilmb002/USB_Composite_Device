#include "usb_device.h"

#include <string.h>

#include "app_config.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "tusb.h"
#include "usb_descriptors.h"

static const char *TAG = "usb";

static usb_device_speed_t speed_from_tusb(tusb_speed_t speed)
{
    switch (speed) {
    case TUSB_SPEED_LOW:
        return USB_DEVICE_SPEED_LOW;
    case TUSB_SPEED_FULL:
        return USB_DEVICE_SPEED_FULL;
    case TUSB_SPEED_HIGH:
        return USB_DEVICE_SPEED_HIGH;
    default:
        return USB_DEVICE_SPEED_UNKNOWN;
    }
}

static struct {
    bool installed;
    volatile bool mounted;
    volatile bool suspended;
    volatile uint32_t mount_count;
    volatile int64_t mounted_since_us;
    volatile usb_device_speed_t speed;
} s_state;

esp_err_t usb_device_start(void)
{
    if (s_state.installed) {
        return ESP_ERR_INVALID_STATE;
    }

    usb_descriptors_init();

    size_t string_count = 0;
    const char **strings = usb_descriptors_strings(&string_count);
    uint16_t config_len = 0;
    const uint8_t *config = usb_descriptors_configuration(&config_len);

    const tinyusb_config_t config_usb = {
        .device_descriptor = usb_descriptors_device(),
        .string_descriptor = strings,
        .string_descriptor_count = (int)string_count,
        .external_phy = false,
        .configuration_descriptor = config,
        .self_powered = false,
        .vbus_monitor_io = -1,
    };

    esp_err_t err = tinyusb_driver_install(&config_usb);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "tinyusb_driver_install failed: %s", esp_err_to_name(err));
        return err;
    }

    s_state.installed = true;
    s_state.speed = USB_DEVICE_SPEED_UNKNOWN;
    ESP_LOGI(TAG, "%s %s, VID:PID %04X:%04X, config %u bytes, serial %s", APP_NAME,
             FW_VERSION_STRING, CONFIG_APP_USB_VID, CONFIG_APP_USB_PID, config_len,
             usb_descriptors_serial());
    return ESP_OK;
}

bool usb_device_is_mounted(void)
{
    return s_state.mounted;
}

bool usb_device_is_suspended(void)
{
    return s_state.suspended;
}

usb_device_speed_t usb_device_speed(void)
{
    return s_state.speed;
}

void usb_device_get_status(usb_device_status_t *out)
{
    if (out == NULL) {
        return;
    }
    out->installed = s_state.installed;
    out->mounted = s_state.mounted;
    out->suspended = s_state.suspended;
    out->mount_count = s_state.mount_count;
    out->mounted_since_us = s_state.mounted_since_us;
    out->speed = s_state.speed;
}

const char *usb_device_speed_name(usb_device_speed_t speed)
{
    switch (speed) {
    case USB_DEVICE_SPEED_LOW:
        return "low";
    case USB_DEVICE_SPEED_FULL:
        return "full";
    case USB_DEVICE_SPEED_HIGH:
        return "high";
    default:
        return "unknown";
    }
}

/* --- TinyUSB device callbacks ------------------------------------------- */

void tud_mount_cb(void)
{
    s_state.mounted = true;
    s_state.suspended = false;
    s_state.mount_count++;
    s_state.mounted_since_us = esp_timer_get_time();
    s_state.speed = speed_from_tusb(tud_speed_get());
    ESP_LOGI(TAG, "host connected (mount #%u)", (unsigned)s_state.mount_count);
}

void tud_umount_cb(void)
{
    s_state.mounted = false;
    s_state.mounted_since_us = 0;
    ESP_LOGI(TAG, "host disconnected");
}

void tud_suspend_cb(bool remote_wakeup_en)
{
    (void)remote_wakeup_en;
    s_state.suspended = true;
    ESP_LOGD(TAG, "bus suspend");
}

void tud_resume_cb(void)
{
    s_state.suspended = false;
    ESP_LOGD(TAG, "bus resume");
}
