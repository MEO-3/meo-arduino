#include "Meo3_Device.h"
#include <esp_system.h>
#include <stdarg.h>
#include <string.h>

MeoDevice &MeoDevice::withModel(const char *model) {
    if (model && model[0])
        _model = model;
    return *this;
}

MeoDevice &MeoDevice::withFwVersion(const char *version) {
    if (version && version[0])
        _fwVersion = version;
    return *this;
}

MeoDevice &MeoDevice::withProp(MeoProp type, MeoMsg::MeoWriteHandler onWrite,
                               MeoMsg::MeoReadHandler onRead) {
    _msg.addProp(type, onWrite, onRead);
    return *this;
}

MeoDevice &MeoDevice::withAct(MeoAct type, MeoMsg::MeoInvokeHandler onInvoke) {
    _msg.addAct(type, onInvoke);
    return *this;
}

MeoDevice &MeoDevice::withWifi(const char *ssid, const char *pass) {
    _wifiSsid = ssid;
    _wifiPass = pass;
    return *this;
}

MeoDevice &MeoDevice::withBroker(const char *host, uint16_t port) {
    _brokerHostOverride = host;
    _brokerPortOverride = port;
    return *this;
}

size_t MeoDevice::buildInfoPayload(char *out, size_t size) const {
    if (!out || size == 0)
        return 0;

    DynamicJsonDocument doc(1536);
    doc["macAddr"] = _deviceId.c_str();
    doc["model"] = _model;
    doc["fwVersion"] = _fwVersion;
    JsonArray props = doc.createNestedArray("props");
    for (uint8_t i = 0; i < _msg.propCount(); ++i) {
        JsonArray prop = props.createNestedArray();
        prop.add(_msg.propType(i));
        prop.add(_msg.propAccess(i));
    }
    JsonArray acts = doc.createNestedArray("acts");
    for (uint8_t i = 0; i < _msg.actCount(); ++i)
        acts.add(_msg.actType(i));

    if (doc.overflowed() || measureJson(doc) >= size)
        return 0;
    return serializeJson(doc, out, size);
}

bool MeoDevice::sendNotify(uint8_t idx, int16_t value) {
    return _msg.sendNotify(idx, value);
}

bool MeoDevice::begin() {
    if (!_storage.begin()) {
        loge("DEVICE", "Storage init failed");
        return false;
    }

    std::string setupName = "MEO-Setup-";
    setupName += _model ? _model : "Device";
    if (!_ble.begin(setupName.c_str())) {
        loge("DEVICE", "BLE init failed");
        return false;
    }

    // The device info report carries the MAC, so read it first
    _ensureMacIdentity();

    // 512 B is the BLE attribute max; an oversized report is served empty, so the
    // edge cannot provision the device.
    char infoPayload[513];
    if (buildInfoPayload(infoPayload, sizeof(infoPayload)) == 0) {
        loge("DEVICE", "Device info report over 512 B; shorten the model name");
        infoPayload[0] = '\0';
    }
    _prov.setDeviceInfo(infoPayload);

    if (!_prov.begin(&_ble, &_storage, _model)) {
        loge("DEVICE", "BLE provisioning init failed");
        return false;
    }

    _wifiReady = _connectWifi();

    if (_wifiReady) {
        _prov.setProvisionState("connected");
        _prov.stopAdvertising();
        logi("DEVICE", "Already provisioned [%s]; skipping BLE advertising", _deviceId.c_str());
    } else {
        _prov.startAdvertising();
        _bleActive = true;
        logi("DEVICE", "BLE provisioning started; waiting for Wi-Fi config");
    }

    return true;
}

void MeoDevice::loop() {
    if (_bleActive) {
        _prov.loop();
    }

    // Wi-Fi came up from BLE provisioning write
    if (!_wifiReady && WiFi.status() == WL_CONNECTED) {
        _wifiReady = true;
        _ensureMacIdentity();
        _prov.setProvisionState("connected");
        _prov.stopAdvertising();
        _bleActive = false;
        logi("DEVICE", "Provisioned [%s]; BLE advertising stopped", _deviceId.c_str());
    }

    // Once online, start MQTT messaging (one attempt) and keep driving it
    if (_wifiReady && !_msgStarted) {
        _startMsg();
    }
    if (_msgActive) {
        _msg.loop();
    }
}

// Wire the MQTT transport + messaging once Wi-Fi is up. Broker comes from the
// withBroker() override (development) or storage, written during BLE
// provisioning. Missing broker info leaves messaging off — the device still
// runs, so a re-provision can fix it.
void MeoDevice::_startMsg() {
    _msgStarted = true;

    const char *host = _brokerHostOverride;
    uint16_t port = _brokerPortOverride;
    if (!host) {
        if (!_storage.loadString("mq_host", _storedBrokerHost) || _storedBrokerHost.empty()) {
            logw("DEVICE", "No broker info stored; messaging disabled (re-provision or withBroker)");
            return;
        }
        host = _storedBrokerHost.c_str();
        int16_t storedPort = 0;
        port = _storage.loadShort("mq_port", storedPort) ? (uint16_t)storedPort : 1883;
    }
    _mqtt.configure(host, port);
    _mqtt.setCredentials(_deviceId.c_str(), nullptr); // MAC as MQTT client id; no auth yet
    if (!_msg.begin(&_mqtt, _deviceId.c_str())) {
        loge("DEVICE", "Messaging init failed");
        return;
    }

    _msgActive = true;
    logi("DEVICE", "Messaging starting (broker %s:%u)", host, (unsigned)port);
}

bool MeoDevice::isProvisioned() const {
    return _wifiReady && _deviceId.length() > 0;
}

// Connect with the withWifi() credentials, else the ones stored by BLE provisioning.
// Blocks up to 15 s; false if there are no credentials or the connect times out.
bool MeoDevice::_connectWifi() {
    std::string ssid, pass;
    if (_wifiSsid) {
        ssid = _wifiSsid;
        pass = _wifiPass ? _wifiPass : "";
    } else if (!_storage.loadString("wifi_ssid", ssid) || ssid.empty()) {
        return false;
    } else {
        _storage.loadString("wifi_pass", pass);
    }

    logi("DEVICE", "Connecting WiFi SSID=%s", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start) < 15000) {
        delay(100);
    }
    bool connected = (WiFi.status() == WL_CONNECTED);
    if (connected) {
        logi("DEVICE", "WiFi connected");
    } else {
        logw("DEVICE", "WiFi failed");
    }
    return connected;
}

void MeoDevice::_ensureMacIdentity() {
    if (_deviceId.length())
        return;
    uint8_t mac[6] = {0};
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) != ESP_OK) {
        esp_read_mac(mac, ESP_MAC_ETH);
    }
    // Lowercase hex, no separators — used as the device id in MQTT topics
    char buf[13];
    snprintf(buf, sizeof(buf), "%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4],
             mac[5]);
    _deviceId = buf;
}
