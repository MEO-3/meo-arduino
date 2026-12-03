#pragma once

#include "Meo3_CapType.h"
#include "Meo3_Logger.h"
#include <Arduino.h>
#include <WiFi.h>
#include <string>

#include "ble/Meo3_Ble.h"
#include "mqtt/Meo3_Mqtt.h"
#include "msg/Meo3_Msg.h"
#include "provision/Meo3_BleProvision.h"
#include "storage/Meo3_Storage.h"

class MeoDevice {
  public:
    // Model reported to the edge (default "MEO Device")
    MeoDevice &withModel(const char *model);

    // Firmware version reported to the edge (default "0.0.0")
    MeoDevice &withFwVersion(const char *version);

    // Declare a cap before begin(); its index is the declaration order. Either handler may be
    // null: a read without one answers the last value written or sent (0 after boot), a write
    // without one replies MEO_ERR_OP_NOT_SUPPORTED. Changing the caps after provisioning
    // requires re-provisioning.
    MeoDevice &withCap(MeoCap type, MeoMsg::MeoWriteHandler onWrite = nullptr,
                       MeoMsg::MeoReadHandler onRead = nullptr);

    // Wi-Fi credentials that bypass BLE provisioning (development)
    MeoDevice &withWifi(const char *ssid, const char *pass);

    // MQTT broker that overrides the provisioned one (development)
    MeoDevice &withBroker(const char *host, uint16_t port = 1883);

    // Serialize the {"macAddr","model","fwVersion","caps":[...]} report served over the BLE
    // capability characteristic into out. Returns length, or 0 if out is too small.
    size_t buildCapabilityPayload(char *out, size_t cap) const;

    // Publish the value of the cap at this index. Values are int16; send decimals scaled x100
    // (23.45 -> 2345). Returns false while offline or for an undeclared index.
    bool sendEvent(uint8_t idx, int16_t value);

    // Lifecycle
    bool begin(); // Init storage, BLE, provisioning service; connect if already provisioned
    void loop();  // Drive provisioning; detect Wi-Fi connect; stop BLE when online; run messaging

    // Status
    bool isProvisioned() const; // Wi-Fi connected and MAC identity set
    bool isWifiConnected() const {
        return _wifiReady;
    }
    bool isMqttConnected() {
        return _msg.isConnected();
    }

  private:
    const char *_model = "MEO Device";
    const char *_fwVersion = "0.0.0";

    const char *_wifiSsid = nullptr;
    const char *_wifiPass = nullptr;

    std::string _deviceId; // Wi-Fi MAC — stable device identity

    MeoStorage _storage;
    MeoBle _ble;
    MeoBleProvision _prov;
    MeoMqttClient _mqtt;
    MeoMsg _msg;

    // Development broker override (withBroker); normally loaded from storage
    const char *_brokerHostOverride = nullptr;
    uint16_t _brokerPortOverride = 1883;
    std::string _storedBrokerHost;

    bool _wifiReady = false;
    bool _bleActive = false;
    bool _msgStarted = false; // start attempted (one-shot)
    bool _msgActive = false;  // started successfully; _msg.loop() runs

    bool _connectWifi();
    void _ensureMacIdentity();
    void _startMsg();
};
