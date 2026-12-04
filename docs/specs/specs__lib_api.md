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
       .withProp(MeoProp::Temperature, nullptr, readTemp)
       .withProp(MeoProp::Button)
       .withAct(MeoAct::Identify, blink)
       .begin();
}

// meo.sendNotify(0, 2345);  // temperature changed
// meo.sendNotify(1, 2);     // button double press
```

## Device info

| Call | Does |
|------|------|
| `withModel(model)` | Sets the reported model, default `"MEO Device"` |
| `withFwVersion(version)` | Sets the reported firmware version, default `"0.0.0"` |

## Properties

`withProp(type, onWrite = nullptr, onRead = nullptr)` declares a property. A rejected property is logged and skipped.

| Param | Rule |
|-------|------|
| `type` | `MeoProp::*`; `MeoProp::Generic` if none fits. Types may repeat |
| `onWrite` | `bool fn(int16_t value)`; returning `false` replies `MEO_ERR_HANDLE_FAILED`. Without it, writes reply `MEO_ERR_OP_NOT_SUPPORTED`. Rejected if the type has no write access |
| `onRead` | `int16_t fn()`. Without it, reads return the last value written or sent (`0` after boot). Rejected if the type has no read access |

The declared access is the type's access, without write when `onWrite` is unset, e.g. `7` for a switch with `onWrite`, `5` without, `4` for a button.

`sendNotify(idx, value)` → `bool` pushes the value of the property at that index to the edge and, if it has read access, makes it the value reads return. Returns `false` while offline or for an undeclared index.

## Actions

`withAct(type, onInvoke)` declares an action. A rejected action is logged and skipped.

| Param | Rule |
|-------|------|
| `type` | `MeoAct::*`. Types may repeat |
| `onInvoke` | `bool fn(int16_t value)`, required; `value` is `0` when the edge sends none. Returning `false` replies `MEO_ERR_HANDLE_FAILED` |

## Declaration rules

- At most 16 properties and actions in total, and the declaration report must fit 512 bytes.
- Properties and actions are indexed separately, each in declaration order (`0`, `1`, …). With several of one kind, name the indexes with an `enum` in the same order.
- Values are `int16`; scale decimals by 100 (23.45 → `2345`).
- Changing any declaration requires re-provisioning.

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
