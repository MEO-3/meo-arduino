#include "Meo3_Msg.h"
#include "../Meo3_CapType.h"
#include "Meo3_MsgErr.h"
#include <string.h>

void MeoMsg::addCap(uint8_t type, MeoWriteHandler onWrite, MeoReadHandler onRead) {
    if (_capCount >= MEO_MAX_CAPS) {
        loge("MSG", "Cap table full (%u); ignoring type %u", MEO_MAX_CAPS, type);
        return;
    }
    _caps[_capCount++] = {type, onWrite, onRead, 0};
}

bool MeoMsg::begin(MeoMqttClient *mqtt, const char *deviceId) {
    if (!mqtt || !deviceId || !deviceId[0])
        return false;
    _mqtt = mqtt;
    snprintf(_topicReq, sizeof(_topicReq), "meo/v1/device/%s/req", deviceId);
    snprintf(_topicRes, sizeof(_topicRes), "meo/v1/device/%s/res", deviceId);
    snprintf(_topicEvent, sizeof(_topicEvent), "meo/v1/device/%s/event", deviceId);
    _mqtt->setMessageHandler(&MeoMsg::_onMessageStatic, this);
    return true;
}

void MeoMsg::loop() {
    if (!_mqtt)
        return;

    if (!_mqtt->isConnected()) {
        _subscribed = false;
        uint32_t now = millis();
        if (_lastConnectAttempt != 0 && now - _lastConnectAttempt < RECONNECT_INTERVAL_MS)
            return;
        _lastConnectAttempt = now;
        if (!_mqtt->connect())
            return;
    }

    if (!_subscribed) {
        // Clean session on every connect, so (re)subscribe each time
        _subscribed = _mqtt->subscribe(_topicReq, 1);
        if (_subscribed)
            logi("MSG", "Messaging online (%s)", _topicReq);
    }

    _mqtt->loop();
}

bool MeoMsg::isConnected() {
    return _mqtt && _mqtt->isConnected() && _subscribed;
}

bool MeoMsg::sendEvent(uint8_t idx, int16_t value) {
    if (idx >= _capCount) {
        logw("MSG", "sendEvent: no cap at index %u", idx);
        return false;
    }
    _caps[idx].last = value;
    if (!isConnected())
        return false;
    StaticJsonDocument<64> doc;
    doc["cap"] = idx;
    doc["value"] = value;
    return _publish(_topicEvent, doc);
}

void MeoMsg::_onMessageStatic(const char *topic, const uint8_t *payload, unsigned int length,
                              void *ctx) {
    MeoMsg *self = reinterpret_cast<MeoMsg *>(ctx);
    if (!self || !topic || strcmp(topic, self->_topicReq) != 0)
        return;
    self->_handleMessage(payload, length);
}

void MeoMsg::_handleMessage(const uint8_t *payload, unsigned int length) {
    StaticJsonDocument<128> doc;
    if (deserializeJson(doc, payload, length) || !doc["seq"].is<uint32_t>()) {
        logw("MSG", "Dropped message without valid seq");
        return;
    }
    uint32_t seq = doc["seq"];
    const char *op = doc["op"] | "";
    bool isRead = strcmp(op, "read") == 0;
    bool isWrite = strcmp(op, "write") == 0;
    if ((!isRead && !isWrite) || !doc["cap"].is<uint8_t>() ||
        (isWrite && !doc["value"].is<int16_t>())) {
        logw("MSG", "Bad request seq=%u", (unsigned)seq);
        _replyErr(seq, MEO_ERR_BAD_REQUEST);
        return;
    }
    uint8_t idx = doc["cap"];
    if (idx >= _capCount) {
        logw("MSG", "Unknown cap idx %u", idx);
        _replyErr(seq, MEO_ERR_UNKNOWN_CAP);
        return;
    }

    Cap &cap = _caps[idx];
    if (isRead) {
        if (cap.onRead)
            cap.last = cap.onRead();
        _replyOk(seq, cap.last);
        return;
    }

    int16_t value = doc["value"];
    if (!cap.onWrite) {
        _replyErr(seq, MEO_ERR_OP_NOT_SUPPORTED);
        return;
    }
    if (!cap.onWrite(value)) {
        _replyErr(seq, MEO_ERR_HANDLE_FAILED);
        return;
    }
    // A trigger is an action, not a state: it reads back 0 once it has fired.
    cap.last = cap.type == (uint8_t)MeoCap::Trigger ? 0 : value;
    _replyOk(seq, value);
}

bool MeoMsg::_replyOk(uint32_t seq, int16_t value) {
    StaticJsonDocument<64> doc;
    doc["seq"] = seq;
    doc["ok"] = true;
    doc["value"] = value;
    return _publish(_topicRes, doc);
}

bool MeoMsg::_replyErr(uint32_t seq, uint8_t code) {
    StaticJsonDocument<64> doc;
    doc["seq"] = seq;
    doc["ok"] = false;
    doc["error"] = code;
    return _publish(_topicRes, doc);
}

bool MeoMsg::_publish(const char *topic, const JsonDocument &doc) {
    char buf[96];
    size_t n = serializeJson(doc, buf, sizeof(buf));
    return n > 0 && n < sizeof(buf) && _mqtt->publish(topic, buf, false);
}
