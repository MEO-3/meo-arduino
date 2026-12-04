#pragma once

#include "../Meo3_Logger.h"
#include "../Meo3_Types.h"
#include "../mqtt/Meo3_Mqtt.h"
#include <Arduino.h>
#include <ArduinoJson.h>

class MeoMsg {
  public:
    typedef bool (*MeoWriteHandler)(int16_t value);
    typedef int16_t (*MeoReadHandler)();
    typedef bool (*MeoInvokeHandler)(int16_t value);

    // Properties and actions together
    static const uint8_t MEO_MAX_DECLS = 16;

    void addProp(MeoProp type, MeoWriteHandler onWrite, MeoReadHandler onRead);
    void addAct(MeoAct type, MeoInvokeHandler onInvoke);

    uint8_t propCount() const {
        return _propCount;
    }
    uint8_t propType(uint8_t idx) const {
        return idx < _propCount ? _props[idx].type : 0;
    }
    uint8_t propAccess(uint8_t idx) const {
        return idx < _propCount ? _props[idx].access : 0;
    }
    uint8_t actCount() const {
        return _actCount;
    }
    uint8_t actType(uint8_t idx) const {
        return idx < _actCount ? _acts[idx].type : 0;
    }

    bool begin(MeoMqttClient *mqtt, const char *deviceId);
    void loop();

    bool isConnected();
    bool sendNotify(uint8_t idx, int16_t value);

  private:
    static const uint32_t RECONNECT_INTERVAL_MS = 5000;

    // Request ops; see specs__device_mqtt.md in the meo repo
    static const int OP_READ = 1;
    static const int OP_WRITE = 2;
    static const int OP_INVOKE = 3;

    struct Prop {
        uint8_t type;
        uint8_t access;
        MeoWriteHandler onWrite;
        MeoReadHandler onRead;
        int16_t last;
    };

    struct Act {
        uint8_t type;
        MeoInvokeHandler onInvoke;
    };

    MeoMqttClient *_mqtt = nullptr;

    char _topicReq[40] = {0};
    char _topicRes[40] = {0};
    char _topicNotify[40] = {0};

    Prop _props[MEO_MAX_DECLS];
    uint8_t _propCount = 0;
    Act _acts[MEO_MAX_DECLS];
    uint8_t _actCount = 0;

    uint32_t _lastConnectAttempt = 0;
    bool _subscribed = false;

    static void _onMessageStatic(const char *topic, const uint8_t *payload, unsigned int length,
                                 void *ctx);
    void _handleMessage(const uint8_t *payload, unsigned int length);
    void _handleProp(uint32_t seq, int op, uint8_t idx, int16_t value);
    void _handleAct(uint32_t seq, uint8_t idx, int16_t value);
    bool _replyOk(uint32_t seq);
    bool _replyOk(uint32_t seq, int16_t value);
    bool _replyErr(uint32_t seq, uint8_t code);
    bool _publish(const char *topic, const JsonDocument &doc);
};
