# MEO Open Specification: Arduino library API

`#include <Meo3.h>`, one `MeoDevice` per sketch.

## Lifecycle

| Call | Where | Does |
|------|-------|------|
| `MeoDevice()` / `MeoDevice(model)` | global | Creates the device |
| `addCap(...)` | `setup()`, before `begin()` | Declares a capability |
| `begin()` → `bool` | `setup()` | Starts storage, BLE and provisioning; connects if Wi-Fi is stored. `false` if storage or BLE init fails |
| `loop()` | every `loop()` | Drives provisioning, Wi-Fi and messaging |

## Device info

| Call | Does |
|------|------|
| `setDeviceInfo(model, manufacturer)` | Sets the reported model and manufacturer |
| `setFirmwareVersion(version)` | Sets the reported firmware version, default `"0.0.0"` |

## Capabilities

`addCap(key, type, onWrite = nullptr, onRead = nullptr)` → idx, or `-1` if rejected.

| Param | Rule |
|-------|------|
| `key` | `[a-z0-9_]{1,32}`, unique |
| `type` | `MEO_CAP_*` from `Meo3_CapType.h`; `MEO_CAP_GENERIC` if none fits |
| `onWrite` | `bool fn(int16_t value)`; returning `false` replies `MEO_ERR_HANDLE_FAILED`. Without it, writes reply `MEO_ERR_OP_NOT_SUPPORTED` |
| `onRead` | `int16_t fn()`. Without it, reads return the last value written or sent (`0` after boot) |

- At most 16 caps, and the capability report must fit 512 bytes.
- A cap's idx is its declaration order.
- Values are `int16`; scale decimals by 100 (23.45 → `2345`).
- Changing the cap list requires re-provisioning.

## Events

`sendEvent(key, value)` → `bool` pushes a cap's value to the edge and makes it the value reads return. Returns `false` while offline or for an unknown key.

## Status

| Call | True when |
|------|-----------|
| `isProvisioned()` | Wi-Fi is connected and the MAC identity is set |
| `isWifiConnected()` | Wi-Fi is connected |
| `isMqttConnected()` | the broker connection is up |

## Development only

| Call | Does |
|------|------|
| `beginWifi(ssid, pass)` | Connects directly, skipping BLE provisioning |
| `setBroker(host, port = 1883)` | Overrides the broker; pairs with `beginWifi` |
