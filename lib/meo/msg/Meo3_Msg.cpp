#include "Meo3_Msg.h"
#include "Meo3_MsgErr.h"
#include <string.h>

void MeoMsg::addProp(MeoProp type, MeoWriteHandler onWrite, MeoReadHandler onRead) {
    if (_propCount + _actCount >= MEO_MAX_DECLS) {
        loge("MSG", "Declaration table full (%u); ignoring prop type %u", MEO_MAX_DECLS,
             (uint8_t)type);
        return;
    }
    uint8_t access = meoPropMaxAccess(type);
    if ((onWrite && !(access & MEO_ACCESS_WRITE)) || (onRead && !(access & MEO_ACCESS_READ))) {
        loge("MSG", "Prop type %u does not allow this handler; ignoring", (uint8_t)type);
        return;
    }
    // Without a write handler the property is read-only
    if (!onWrite)
        access &= ~MEO_ACCESS_WRITE;
    _props[_propCount++] = {(uint8_t)type, access, onWrite, onRead, 0};
}

void MeoMsg::addAct(MeoAct type, MeoInvokeHandler onInvoke) {
    if (_propCount + _actCount >= MEO_MAX_DECLS) {
        loge("MSG", "Declaration table full (%u); ignoring act type %u", MEO_MAX_DECLS,
             (uint8_t)type);
        return;
    }
    if (!onInvoke) {
        loge("MSG", "Act type %u has no invoke handler; ignoring", (uint8_t)type);
        return;
    }
    _acts[_actCount++] = {(uint8_t)type, onInvoke};
}

bool MeoMsg::begin(MeoMqttClient *mqtt, const char *deviceId) {
    if (!mqtt || !deviceId || !deviceId[0])
        return false;
    _mqtt = mqtt;
    snprintf(_topicReq, sizeof(_topicReq), "meo/v1/device/%s/req", deviceId);
    snprintf(_topicRes, sizeof(_topicRes), "meo/v1/device/%s/res", deviceId);
    snprintf(_topicNotify, sizeof(_topicNotify), "meo/v1/device/%s/notify", deviceId);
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

bool MeoMsg::sendNotify(uint8_t idx, int16_t value) {
    if (idx >= _propCount) {
        logw("MSG", "sendNotify: no prop at index %u", idx);
        return false;
    }
    // Only a readable property holds a value; a notify-only one is an event
    if (_props[idx].access & MEO_ACCESS_READ)
        _props[idx].last = value;
    if (!isConnected())
        return false;
    StaticJsonDocument<64> doc;
    doc["prop"] = idx;
    doc["value"] = value;
    return _publish(_topicNotify, doc);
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
    int op = doc["op"] | 0;
    const char *key = op == OP_INVOKE ? "act" : "prop";
    // Write needs a value; for invoke it is optional, and read ignores it
    bool valueOk = op == OP_WRITE ? doc["value"].is<int16_t>()
                                  : doc["value"].isNull() || doc["value"].is<int16_t>();
    if (op < OP_READ || op > OP_INVOKE || !doc[key].is<uint8_t>() || !valueOk) {
        logw("MSG", "Bad request seq=%u", (unsigned)seq);
        _replyErr(seq, MEO_ERR_BAD_REQUEST);
        return;
    }

    uint8_t idx = doc[key];
    int16_t value = doc["value"] | 0;
    if (op == OP_INVOKE)
        _handleAct(seq, idx, value);
    else
        _handleProp(seq, op, idx, value);
}

void MeoMsg::_handleProp(uint32_t seq, int op, uint8_t idx, int16_t value) {
    if (idx >= _propCount) {
        logw("MSG", "Unknown prop idx %u", idx);
        _replyErr(seq, MEO_ERR_UNKNOWN_INDEX);
        return;
    }

    Prop &prop = _props[idx];
    uint8_t needed = op == OP_READ ? MEO_ACCESS_READ : MEO_ACCESS_WRITE;
    if (!(prop.access & needed)) {
        _replyErr(seq, MEO_ERR_OP_NOT_SUPPORTED);
        return;
    }

    if (op == OP_READ) {
        if (prop.onRead)
            prop.last = prop.onRead();
        _replyOk(seq, prop.last);
        return;
    }

    if (!prop.onWrite(value)) {
        _replyErr(seq, MEO_ERR_HANDLE_FAILED);
        return;
    }
    prop.last = value;
    _replyOk(seq, value);
}

void MeoMsg::_handleAct(uint32_t seq, uint8_t idx, int16_t value) {
    if (idx >= _actCount) {
        logw("MSG", "Unknown act idx %u", idx);
        _replyErr(seq, MEO_ERR_UNKNOWN_INDEX);
        return;
    }
    if (!_acts[idx].onInvoke(value)) {
        _replyErr(seq, MEO_ERR_HANDLE_FAILED);
        return;
    }
    _replyOk(seq);
}

bool MeoMsg::_replyOk(uint32_t seq) {
    StaticJsonDocument<64> doc;
    doc["seq"] = seq;
    doc["ok"] = true;
    return _publish(_topicRes, doc);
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
