# TempSensor1Wire

ESP32 (ESP-IDF) application that reads temperature from DS18B20 sensor(s) over a 1-Wire bus.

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

## Build, flash and monitor

Open a terminal with the ESP-IDF environment (ESP-IDF 5.5 PowerShell / CMD from the Start Menu, or run `C:\Espressif\idf_cmd_init.bat` in cmd), then:

```bat
cd C:\Users\jhoan\Documents\Projects\TempSensor1Wire
idf.py build
idf.py -p COMx flash monitor
```

Replace `COMx` with the serial port of your board (e.g. `COM5`). Use `idf.py -p COMx monitor` to only view the output. Exit the monitor with `Ctrl+]`.

## Expected output

```
I (xxx) TempSensor1Wire: 1-Wire bus installed on GPIO 15
I (xxx) TempSensor1Wire: Searching for DS18B20 devices...
I (xxx) TempSensor1Wire: Found DS18B20[0], address: 2B00000D4C3A1F28
I (xxx) TempSensor1Wire: Search done, 1 DS18B20 device(s) found
DS18B20[0] temperature: 23.44 C
DS18B20[0] temperature: 23.50 C
```

If no sensor is found, the app logs an error and restarts after 5 seconds.

## Configuration

Constants at the top of `main/main.c`:

| Constant            | Default   | Meaning                          |
|---------------------|-----------|----------------------------------|
| `ONEWIRE_BUS_GPIO`  | GPIO 15   | 1-Wire data pin                  |
| `MAX_DS18B20_COUNT` | 4         | Max sensors handled on the bus   |
| `READ_INTERVAL_MS`  | 2000      | Delay between readings           |
