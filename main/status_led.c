/*
 * Status LED feedback on GPIO 2 (onboard LED, active high).
 *
 * Runs in its own FreeRTOS task so the blink timing stays constant
 * even while app_main() is blocked on sensor reads or network waits.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#include "status_led.h" // brings in config.h with STATUS_LED_ENABLED

#if STATUS_LED_ENABLED

#define STATUS_LED_GPIO        GPIO_NUM_2  // onboard LED on most ESP32 DevKits
#define LED_SOLID_POLL_MS      100         // how often to re-check state while solid ON
#define LED_QUICK_TOGGLE_MS    500         // 0.5s on + 0.5s off = 1s cycle  (WiFi only)
#define LED_SLOW_TOGGLE_MS     1000        // 1s on + 1s off = 2s cycle      (WiFi + MQTT)

// Written by the WiFi/MQTT event handlers (other tasks), read by the LED task
static volatile bool s_wifi_connected = false;
static volatile bool s_mqtt_connected = false;

static void status_led_task(void *arg)
{
    bool level = false;
    while (1) {
        if (!s_wifi_connected) {
            // No WiFi (=> no MQTT): solid ON
            gpio_set_level(STATUS_LED_GPIO, 1);
            vTaskDelay(pdMS_TO_TICKS(LED_SOLID_POLL_MS));
            level = false;
        } else {
            // WiFi up: quick blink until MQTT connects, then slow blink
            uint32_t toggle_ms = s_mqtt_connected ? LED_SLOW_TOGGLE_MS : LED_QUICK_TOGGLE_MS;
            level = !level;
            gpio_set_level(STATUS_LED_GPIO, level);
            vTaskDelay(pdMS_TO_TICKS(toggle_ms));
        }
    }
}

void status_led_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << STATUS_LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    gpio_set_level(STATUS_LED_GPIO, 1); // start solid ON = nothing connected

    xTaskCreate(status_led_task, "status_led", 2048, NULL, tskIDLE_PRIORITY + 1, NULL);
}

void status_led_set_wifi(bool connected)
{
    s_wifi_connected = connected;
    if (!connected) {
        // Without WiFi the MQTT connection is gone too
        s_mqtt_connected = false;
    }
}

void status_led_set_mqtt(bool connected)
{
    s_mqtt_connected = connected;
}

#endif // STATUS_LED_ENABLED
