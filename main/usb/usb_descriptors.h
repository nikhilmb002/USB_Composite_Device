#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tusb.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Build the runtime parts of the descriptor set (the serial number string).
 * Must be called once before usb_device_start().
 */
void usb_descriptors_init(void);

/** Device descriptor passed to esp_tinyusb. */
const tusb_desc_device_t *usb_descriptors_device(void);

/** Configuration descriptor and its length in bytes. */
const uint8_t *usb_descriptors_configuration(uint16_t *length);

/** String descriptor array (index 0 is the LANGID) and its entry count. */
const char **usb_descriptors_strings(size_t *count);

/** Serial number string, for display in the console. */
const char *usb_descriptors_serial(void);

#ifdef __cplusplus
}
#endif
