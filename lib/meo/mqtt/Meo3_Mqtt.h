#pragma once

#include <Arduino.h>
// #include <WiFiClientSecure.h>
#include "../Meo3_Logger.h"
#include <PubSubClient.h>
#include <WiFiClient.h>

/**
 * MeoMqttClient: minimal MQTT transport wrapper around PubSubClient.
 * - Keeps RAM/flash low
 * - Clean separation from device/feature logic
 * - Delivers raw messages via a lightweight function pointer callback
 */
class MeoMqttClient {
  public:
    typedef void (*OnMessageFn)(const char *topic, const uint8_t *payload, unsigned int length,
                                void *ctx);

    MeoMqttClient();
    // Configure broker host and port
    void configure(const char *host, uint16_t port = 1883);

    // Set the MQTT client id
    void setClientId(const char *deviceId);

    // Optional: tune internal buffers/timeouts
    void setBufferSize(uint16_t bytes);      // default 1024
    void setKeepAlive(uint16_t seconds);     // default 15
    void setSocketTimeout(uint16_t seconds); // default 15

    // Connect to broker; returns true on success
    bool connect();

    // Must be called frequently to process incoming/outgoing MQTT traffic
    void loop();

    bool isConnected();

    // Raw publish/subscribe
    bool publish(const char *topic, const uint8_t *payload, size_t len, bool retained = false);
    bool publish(const char *topic, const char *payload, bool retained = false);
    bool subscribe(const char *topic, uint8_t qos = 0);

    // Set message handler (function pointer)
    void setMessageHandler(OnMessageFn fn, void *ctx);

    // Accessors
    const char *host() const {
        return _host;
    }
    uint16_t port() const {
        return _port;
    }
    const char *deviceId() const {
        return _deviceId;
    }

  private:
    const char *_host = nullptr;
    uint16_t _port = 1883;
    const char *_deviceId = nullptr;

    WiFiClient _wifiClient;
    PubSubClient _mqtt;

    OnMessageFn _onMessage = nullptr;
    void *_onMessageCtx = nullptr;
    static MeoMqttClient *_self;
    static void _pubsubThunk(char *topic, uint8_t *payload, unsigned int length);
    void _invokeMessageHandler(char *topic, uint8_t *payload, unsigned int length);
};