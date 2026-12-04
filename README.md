# MEO 3 Arduino Library

MEO 3 Arduino is an ESP32 firmware library for MEO 3 devices. It handles BLE provisioning against the MEO edge so a device can join Wi-Fi and report what it can do, without the sketch touching MQTT or BLE directly.

## Contents

- [What it does](#what-it-does)
- [Install](#install)
- [Quick start](#quick-start)
- [Examples](#examples)
- [Docs](#docs)

## What it does

- Advertises BLE provisioning and walks the MEO provisioning GATT contract
- Connects to Wi-Fi once the edge writes credentials (or via `withWifi()` for local development)
- Uses the board MAC as the stable device identity — no device IDs or MQTT credentials to configure
- Reports device model, firmware version, and declared properties and actions to the edge during provisioning

## Install

- Open the library in PlatformIO (or Arduino IDE)
- `#include <Meo3.h>`
- Give your device a model and declare its properties and actions

## Quick start

```cpp
#include <Meo3.h>

MeoDevice meo;

// Prop indexes, in withProp() order
enum { TEMP, MOTOR };

int16_t readTemp() { return 2345; }            // 23.45 °C, values are x100
bool setMotor(int16_t speed) { /* ... */ return true; }

void setup() {
  // Declare properties before begin() — the edge reads them off the BLE
  // device info characteristic during provisioning.
  meo.withModel("Classroom Weather Station")
     .withProp(MeoProp::Temperature, nullptr, readTemp)
     .withProp(MeoProp::Generic, setMotor)
     .begin();
}

void loop() {
  meo.loop();
}
```

## Examples

- `examples/01_blink_command`
- `examples/02_button_event`
- `examples/03_temperature_reading`

## Docs

- [docs/specs/specs__lib_api.md](docs/specs/specs__lib_api.md) — library API
- [.github/CONTRIBUTING.md](.github/CONTRIBUTING.md) — how to contribute
