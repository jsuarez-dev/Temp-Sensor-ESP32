/*
 * TempSensor1Wire - ESP32 + DS18B20 temperature reader (ESP-IDF)
 *
 * Reads temperature from one or more DS18B20 sensors on a 1-Wire bus,
 * prints it to the serial console and publishes it to an MQTT broker
 * over WiFi. Network settings live in config.h.
 *
 * Wiring (normal powered mode):
 *   DS18B20 VDD  -> 3.3V
 *   DS18B20 GND  -> GND
 *   DS18B20 DATA -> GPIO 15, with a 4.7k Ohm pull-up resistor to 3.3V
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_system.h"
#include "driver/gpio.h"
#include "mqtt_client.h"
#include "onewire_bus.h"
#include "ds18b20.h"

#include "config.h"
#include "wifi_connect.h"
#include "status_led.h"

#define ONEWIRE_BUS_GPIO   GPIO_NUM_15  // GPIO connected to the DS18B20 data line
#define MAX_DS18B20_COUNT  4            // Maximum number of sensors supported on the bus
#define READ_INTERVAL_MS   2000         // Delay between readings

static const char *TAG = "TempSensor1Wire";

static esp_mqtt_client_handle_t s_mqtt_client = NULL;
static bool s_mqtt_connected = false;

// ------------------------------------------------------------------
// MQTT client
// ------------------------------------------------------------------
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected to broker");
        s_mqtt_connected = true;
        status_led_set_mqtt(true);
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT disconnected from broker");
        s_mqtt_connected = false;
        status_led_set_mqtt(false);
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT error event, type=%d", event->error_handle->error_type);
        if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
            ESP_LOGE(TAG, "transport error: %s",
                     strerror(event->error_handle->esp_transport_sock_errno));
        } else if (event->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED) {
            ESP_LOGE(TAG, "connection refused by broker, reason code=0x%02x",
                     event->error_handle->connect_return_code);
        }
        break;
    default:
        break;
    }
}

static void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        // "mqtt://" = plain TCP, no TLS (use "mqtts://" for TLS)
        .broker.address.uri = MQTT_BROKER_URI,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,
        // Broker requires MQTT protocol version 5 (needs CONFIG_MQTT_PROTOCOL_5=y)
        .session.protocol_ver = MQTT_PROTOCOL_V_5,
    };
    s_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(s_mqtt_client, ESP_EVENT_ANY_ID,
                                                   mqtt_event_handler, NULL));
    ESP_ERROR_CHECK(esp_mqtt_client_start(s_mqtt_client));
}

static void mqtt_publish_temperature(int index, float temperature)
{
    if (!s_mqtt_connected) {
        ESP_LOGW(TAG, "MQTT not connected, measurement not published");
        return;
    }
    char topic[64];
    char payload[16];
    snprintf(topic, sizeof(topic), "%s/%d", MQTT_BASE_TOPIC, index);
    snprintf(payload, sizeof(payload), "%.2f", temperature);
    int msg_id = esp_mqtt_client_publish(s_mqtt_client, topic, payload, 0,
                                         MQTT_PUBLISH_QOS, 0);
    ESP_LOGI(TAG, "published %s -> %s (msg_id=%d)", topic, payload, msg_id);
}

// ------------------------------------------------------------------
// Application entry point
// ------------------------------------------------------------------
void app_main(void)
{
    // LED starts solid ON (nothing connected yet)
    status_led_init();

    // ------------------------------------------------------------------
    // 1. Network: connect WiFi (blocks until we have an IP), then MQTT
    // ------------------------------------------------------------------
    wifi_connect();
    mqtt_app_start();

    // ------------------------------------------------------------------
    // 2. Install the 1-Wire bus
    // ------------------------------------------------------------------
    onewire_bus_handle_t bus = NULL;
    onewire_bus_config_t bus_config = {
        .bus_gpio_num = ONEWIRE_BUS_GPIO,
        .flags = {
            // Enable the internal pull-up as a fallback.
            // An external 4.7k Ohm pull-up to 3.3V is still recommended!
            .en_pull_up = true,
        },
    };
    onewire_bus_rmt_config_t rmt_config = {
        .max_rx_bytes = 10, // 1byte ROM command + 8byte ROM number + 1byte device command
    };
    ESP_ERROR_CHECK(onewire_new_bus_rmt(&bus_config, &rmt_config, &bus));
    ESP_LOGI(TAG, "1-Wire bus installed on GPIO %d", ONEWIRE_BUS_GPIO);

    // ------------------------------------------------------------------
    // 3. Enumerate the bus and collect every DS18B20 found
    // ------------------------------------------------------------------
    int ds18b20_count = 0;
    ds18b20_device_handle_t ds18b20s[MAX_DS18B20_COUNT];
    onewire_device_iter_handle_t iter = NULL;
    onewire_device_t next_onewire_device;
    esp_err_t search_result = ESP_OK;

    ESP_ERROR_CHECK(onewire_new_device_iter(bus, &iter));
    ESP_LOGI(TAG, "Searching for DS18B20 devices...");
    do {
        search_result = onewire_device_iter_get_next(iter, &next_onewire_device);
        if (search_result == ESP_OK) { // found a device, check if it is a DS18B20
            ds18b20_config_t ds_cfg = {};
            onewire_device_address_t address;
            if (ds18b20_new_device_from_enumeration(&next_onewire_device, &ds_cfg,
                                                    &ds18b20s[ds18b20_count]) == ESP_OK) {
                ds18b20_get_device_address(ds18b20s[ds18b20_count], &address);
                ESP_LOGI(TAG, "Found DS18B20[%d], address: %016llX",
                         ds18b20_count, address);
                ds18b20_count++;
                if (ds18b20_count >= MAX_DS18B20_COUNT) {
                    ESP_LOGW(TAG, "Maximum sensor count reached, stopping search");
                    break;
                }
            } else {
                ESP_LOGW(TAG, "Found unknown device, address: %016llX",
                         next_onewire_device.address);
            }
        }
    } while (search_result != ESP_ERR_NOT_FOUND);
    ESP_ERROR_CHECK(onewire_del_device_iter(iter));

    if (ds18b20_count == 0) {
        ESP_LOGE(TAG, "No DS18B20 found! Check wiring and the 4.7k pull-up resistor.");
        ESP_LOGE(TAG, "Restarting in 5 seconds...");
        vTaskDelay(pdMS_TO_TICKS(5000));
        esp_restart();
    }
    ESP_LOGI(TAG, "Search done, %d DS18B20 device(s) found", ds18b20_count);

    // ------------------------------------------------------------------
    // 4. Periodically trigger a conversion, read and publish temperatures
    // ------------------------------------------------------------------
    float temperature = 0.0f;
    while (1) {
        // Trigger conversion on all sensors on the bus at once
        ESP_ERROR_CHECK(ds18b20_trigger_temperature_conversion_for_all(bus));
        for (int i = 0; i < ds18b20_count; i++) {
            // Blocks until the conversion is finished (max 750ms at 12-bit)
            ESP_ERROR_CHECK(ds18b20_get_temperature(ds18b20s[i], &temperature));
            printf("DS18B20[%d] temperature: %.2f C\n", i, temperature);
            mqtt_publish_temperature(i, temperature);
        }
        vTaskDelay(pdMS_TO_TICKS(READ_INTERVAL_MS));
    }
}
