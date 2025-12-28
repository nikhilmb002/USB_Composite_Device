/*
 * Application entry point.
 *
 * Bring-up order matters:
 *   1. console transport and command registry (so early failures are visible),
 *   2. storage (the LUN reports NOT READY until the card is initialised),
 *   3. the USB device stack, which starts enumeration immediately.
 */

#include "app_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "usb_device.h"
#include "version.h"

static const char *TAG = APP_TAG;

void app_main(void)
{
    ESP_LOGI(TAG, "booting %s %s (%s %s)", APP_NAME, FW_VERSION_STRING, FW_BUILD_DATE,
             FW_BUILD_TIME);

    ESP_ERROR_CHECK(usb_device_start());

    ESP_LOGI(TAG, "USB composite device ready; console attaches when the host opens the port");

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
