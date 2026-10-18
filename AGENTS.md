# AGENTS.md

ESP32 firmware (ESP-IDF, C) that reads DS18B20 temperature sensor(s) over 1-Wire and prints to serial. Single source file: `main/main.c`. No test suite — verification is a successful build.

## Environment (Windows-specific, non-obvious)

`idf.py` is NOT in PATH and there is no system-wide ESP-IDF activation. ESP-IDF v5.5.2 lives at `C:\Espressif\frameworks\esp-idf-v5.5.2`. Before any `idf.py` command, activate in PowerShell:

```powershell
. C:\Espressif\Initialize-Idf.ps1 -IdfId "esp-idf-b29c58f93b4ca0f49cdfc4c3ef43b562"
```

- Do NOT use `export.ps1` directly: system Python 3.13 shadows the installer venv (`C:\Espressif\python_env\idf5.5_py3.11_env`) and activation fails. `Initialize-Idf.ps1` resolves the correct Python from `C:\Espressif\esp_idf.json`.
- `idf_cmd_init.bat` only defines DOSKEY macros — useless in non-interactive shells.
- Activation lasts only for the current shell; re-run it in every new shell command/session.

## Commands (after activation, from repo root)

| Task | Command |
|------|---------|
| Build / verify | `idf.py build` |
| Flash + serial monitor | `idf.py -p COMx flash monitor` (exit monitor: `Ctrl+]`) |
| Add a managed component | `idf.py add-dependency "namespace/name^version"` |

- Target is already fixed to `esp32` via `sdkconfig.defaults` — never run `idf.py set-target` with a different chip unless the user changes boards (it triggers a full rebuild).
- Do NOT guess the COM port; ask the user. (At setup time: COM1, COM3, COM4 present.)
- First build after dependency changes needs network access (downloads from components.espressif.com).

## Dependencies

- `espressif/ds18b20` ^0.4.0 (+ transitive `espressif/onewire_bus`) declared in `main/idf_component.yml`.
- `managed_components/`, `dependencies.lock`, `sdkconfig`, `build/` are generated — never edit; they are gitignored except `dependencies.lock` is currently untracked-regenerable.
- The DS18B20 API in use (v0.4.0): enumerate with `onewire_new_device_iter` → `ds18b20_new_device_from_enumeration`, then loop `ds18b20_trigger_temperature_conversion_for_all` → `ds18b20_get_temperature`. Read the real headers in `managed_components/espressif__ds18b20/include/` before assuming API details — older docs show a different API.

## Hardware facts that affect the code

- 1-Wire data pin: **GPIO 15**, `MAX_DS18B20_COUNT` 4, `READ_INTERVAL_MS` 2000 — all `#define`s at top of `main/main.c`.
- Sensor requires 4.7 kΩ pull-up DATA→3.3V; the code enables the internal pull-up only as fallback.
- If no sensor is found at boot, the firmware intentionally logs and `esp_restart()`s after 5 s — this is expected behavior, not a crash.
