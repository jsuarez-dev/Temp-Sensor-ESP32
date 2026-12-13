# TempSensor1Wire

ESP32 (ESP-IDF) application that reads temperature from DS18B20 sensor(s) over a 1-Wire bus, prints it to the serial console and publishes it to an MQTT broker over WiFi.

## Hardware

- **Board:** ESP32 DevKit (standard ESP32)
- **Sensor:** DS18B20 temperature sensor

### Wiring (normal powered mode)

| DS18B20 pin | ESP32 connection                     |
|-------------|--------------------------------------|
| VDD         | 3.3V                                 |
| GND         | GND                                  |
| DATA (DQ)   | GPIO 15 + **4.7 kΩ pull-up to 3.3V** |

> The 4.7 kΩ pull-up resistor between DATA and 3.3V is **required** for reliable
> operation. Multiple DS18B20 sensors can share the same bus (all on GPIO 15).

## Software

- ESP-IDF **v5.5** (installed at `C:\Espressif`)
- Components (downloaded automatically by the IDF Component Manager):
  - [`espressif/ds18b20`](https://components.espressif.com/components/espressif/ds18b20)
  - [`espressif/onewire_bus`](https://components.espressif.com/components/espressif/onewire_bus) (dependency)
- WiFi (station mode, blocking connect with auto-reconnect) and MQTT publishing use
  components built into ESP-IDF (`esp_wifi`, `esp_event`, `esp_netif`, `nvs_flash`, `mqtt`).
- The MQTT client uses **protocol version 5** over **plain TCP (no TLS)**.

## Configuration

**Credentials are not stored in git.** Set them up once, locally:

```bat
copy main\secrets.example.h main\secrets.h
```

Then edit `main/secrets.h` with your real values (this file is gitignored — never commit it):

| Constant           | Placeholder in template       | Meaning                                |
|--------------------|-------------------------------|----------------------------------------|
| `WIFI_SSID`        | `your_wifi_ssid`              | WiFi network name (2.4 GHz)            |
| `WIFI_PASSWORD`    | `your_wifi_password`          | WiFi password                          |
| `MQTT_BROKER_URI`  | `mqtt://your.broker.ip:1883`  | Broker address (scheme://host:port)    |
| `MQTT_USERNAME`    | `your_mqtt_username`          | Broker username                        |
| `MQTT_PASSWORD`    | `your_mqtt_password`          | Broker password                        |

Non-secret settings live in **`main/config.h`** (committed):

| Constant           | Default                      | Meaning                                |
|--------------------|------------------------------|----------------------------------------|
| `MQTT_BASE_TOPIC`  | `home/esp32/temperature`     | Base topic; sensor `i` → `<base>/<i>`  |
| `MQTT_PUBLISH_QOS` | 1                            | MQTT QoS level                         |
| `STATUS_LED_ENABLED` | 1                          | 1 = LED feedback on, 0 = off (GPIO 2 free) |

Sensor constants are at the top of `main/main.c`:

| Constant            | Default   | Meaning                          |
|---------------------|-----------|----------------------------------|
| `ONEWIRE_BUS_GPIO`  | GPIO 15   | 1-Wire data pin                  |
| `MAX_DS18B20_COUNT` | 4         | Max sensors handled on the bus   |
| `READ_INTERVAL_MS`  | 2000      | Delay between readings           |

## LED feedback (onboard LED, GPIO 2)

| LED pattern                    | Meaning                              |
|--------------------------------|--------------------------------------|
| **Solid ON**                   | No WiFi, no MQTT connection          |
| **Quick blink** (0.5 s on / 0.5 s off) | WiFi connected, MQTT not connected   |
| **Slow blink** (1 s on / 1 s off)      | WiFi + MQTT connected                |

Driven by a dedicated FreeRTOS task (`main/status_led.c`), so the blink rate
stays constant while the main loop is busy with sensor reads or network waits.
Set `STATUS_LED_ENABLED` to `0` in `main/config.h` to disable the feature
entirely (no task is created and GPIO 2 is left untouched).

## Build, flash and monitor

Open a terminal with the ESP-IDF environment (ESP-IDF 5.5 PowerShell / CMD from the Start Menu, or run `C:\Espressif\idf_cmd_init.bat` in cmd), then:

```bat
cd C:\Users\jhoan\Documents\Projects\TempSensor1Wire
idf.py build
idf.py -p COMx flash monitor
```

Replace `COMx` with the serial port of your board (e.g. `COM3`). Exit the monitor with `Ctrl+]`.

## Expected output

```
I (xxx) wifi: connecting to SSID "your_wifi_ssid"...
I (xxx) wifi: got IP: 10.10.10.xx
I (xxx) wifi: WiFi connected
I (xxx) TempSensor1Wire: MQTT connected to broker
I (xxx) TempSensor1Wire: Found DS18B20[0], address: 2B00000D4C3A1F28
DS18B20[0] temperature: 23.44 C
I (xxx) TempSensor1Wire: published home/esp32/temperature/0 -> 23.44 (msg_id=...)
```

- If WiFi never connects: check SSID/password in `main/secrets.h` (2.4 GHz network required — ESP32 does not support 5 GHz).
- If MQTT shows errors: verify broker IP/port and credentials with `mosquitto_sub` from a PC.
- If no sensor is found, the app logs an error and restarts after 5 seconds (expected behavior).

## Watching the data

Subscribe from any MQTT client, e.g.:

```bat
mosquitto_sub -h <broker_ip> -p 1883 -u <username> -P <password> -t "home/esp32/temperature/#" -v
```

Each sensor publishes its temperature in °C as a plain string (e.g. `23.44`) to
`home/esp32/temperature/<index>` every 2 seconds.
