idf_component_register(SRCS "main.c" "wifi_connect.c" "status_led.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_wifi esp_event esp_netif nvs_flash mqtt esp_driver_gpio
                                espressif__onewire_bus espressif__ds18b20)
