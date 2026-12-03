#pragma once

#include "../Meo3_Logger.h"
#include "../mqtt/Meo3_Mqtt.h"
#include <Arduino.h>
#include <ArduinoJson.h>

class MeoMsg {
  public:
    typedef bool (*MeoWriteHandler)(int16_t value);
    typedef int16_t (*MeoReadHandler)();

    static const uint8_t MEO_MAX_CAPS = 16;

    void addCap(uint8_t type, MeoWriteHandler onWrite, MeoReadHandler onRead);
    uint8_t capCount() const {
        return _capCount;
    }
    uint8_t capType(uint8_t idx) const {
        return idx < _capCount ? _caps[idx].type : 0;
    }

    bool begin(MeoMqttClient *mqtt, const char *deviceId);
    void loop();

    bool isConnected();
    bool sendEvent(uint8_t idx, int16_t value);

  private:
    static const uint32_t RECONNECT_INTERVAL_MS = 5000;

    struct Cap {
        uint8_t type;
        MeoWriteHandler onWrite;
        MeoReadHandler onRead;
        int16_t last;
    };

    MeoMqttClient *_mqtt = nullptr;

    char _topicReq[40] = {0};
    char _topicRes[40] = {0};
    char _topicEvent[40] = {0};

    Cap _caps[MEO_MAX_CAPS];
    uint8_t _capCount = 0;

    uint32_t _lastConnectAttempt = 0;
    bool _subscribed = false;

    static void _onMessageStatic(const char *topic, const uint8_t *payload, unsigned int length,
                                 void *ctx);
    void _handleMessage(const uint8_t *payload, unsigned int length);
    bool _replyOk(uint32_t seq, int16_t value);
    bool _replyErr(uint32_t seq, uint8_t code);
    bool _publish(const char *topic, const JsonDocument &doc);
};
