# MEO Open Specification: Arduino library API

`#include <Meo3.h>`, one `MeoDevice` per sketch.

## Lifecycle

| Call | Where | Does |
|------|-------|------|
| `MeoDevice()` | global | Creates the device |
| `withX(...)` | `setup()`, before `begin()` | Configures the device; each returns the device, so calls chain |
| `begin()` → `bool` | `setup()` | Starts storage, BLE and provisioning; connects if Wi-Fi is stored. `false` if storage or BLE init fails |
| `loop()` | every `loop()` | Drives provisioning, Wi-Fi and messaging |

```cpp
MeoDevice meo;

void setup() {
    meo.withModel("Weather Station")
       .withCap(MeoCap::Temperature, nullptr, readTemp)
       .begin();
}

// meo.sendEvent(0, 2345);
```

## Device info

| Call | Does |
|------|------|
| `withModel(model)` | Sets the reported model, default `"MEO Device"` |
| `withFwVersion(version)` | Sets the reported firmware version, default `"0.0.0"` |

## Capabilities

`withCap(type, onWrite = nullptr, onRead = nullptr)` declares a cap. A rejected cap is logged and skipped.

| Param | Rule |
|-------|------|
| `type` | `MeoCap::*` from `Meo3_CapType.h`; `MeoCap::Generic` if none fits. Types may repeat |
| `onWrite` | `bool fn(int16_t value)`; returning `false` replies `MEO_ERR_HANDLE_FAILED`. Without it, writes reply `MEO_ERR_OP_NOT_SUPPORTED` |
| `onRead` | `int16_t fn()`. Without it, reads return the last value written or sent (`0` after boot) |

- At most 16 caps, and the capability report must fit 512 bytes.
- A cap's index is its declaration order (`0`, `1`, …). With several caps, name the indexes with an `enum` in the same order.
- Values are `int16`; scale decimals by 100 (23.45 → `2345`).
- Changing the cap list requires re-provisioning.

## Events

`sendEvent(idx, value)` → `bool` pushes the value of the cap at that index to the edge and makes it the value reads return. Returns `false` while offline or for an undeclared index.

## Status

| Call | True when |
|------|-----------|
| `isProvisioned()` | Wi-Fi is connected and the MAC identity is set |
| `isWifiConnected()` | Wi-Fi is connected |
| `isMqttConnected()` | the broker connection is up |

## Development only

| Call | Does |
|------|------|
| `withWifi(ssid, pass)` | Connects with these credentials in `begin()`, skipping BLE provisioning |
| `withBroker(host, port = 1883)` | Overrides the broker; pairs with `withWifi` |
