// ThingBot — PCA9685 motors, servos, buzzer and LEDs, board button and DHT11 on a MEO device.
#include "peripherals/dht.h"
#include "peripherals/pca.h"
#include "pins.h"
#include <Arduino.h>
#include <Meo3.h>

MeoDevice meo;

// Cap indexes, in withCap() order
enum {
    MOTOR_1,
    SERVO_1 = MOTOR_1 + MOTOR_COUNT,
    BUZZER = SERVO_1 + SERVO_COUNT,
    LED_1,
    BUTTON = LED_1 + LED_COUNT,
    TEMP,
    HUMID,
    BEEP
};

// Write handlers are plain function pointers, so each motor, servo and LED gets its own instance.
template <uint8_t I> static bool writeMotor(int16_t v) {
    return pcaMotor(I, v);
}

template <uint8_t I> static bool writeServo(int16_t v) {
    return pcaServo(I, v);
}

template <uint8_t I> static bool writeLed(int16_t v) {
    return pcaLed(I, v);
}

// Trigger: 1 fires one beep at the buzzer's volume.
static bool writeBeep(int16_t v) {
    if (v != 1) {
        return false;
    }
    pcaBeep();
    return true;
}

static const unsigned long DEBOUNCE_MS = 30;
static const unsigned long DOUBLE_MS = 300; // max gap between the two presses of a double press
static const unsigned long LONG_MS = 800;   // min hold for a long press

// Returns 1 (single), 2 (double) or 3 (long press) once a gesture on the board button completes,
// else 0. Must be polled every loop.
static int16_t pollButton() {
    static bool down = false;
    static unsigned long edgeAt = 0;
    static uint8_t presses = 0;

    unsigned long now = millis();
    bool pressed = digitalRead(SW_PIN) == LOW;
    if (pressed != down && now - edgeAt >= DEBOUNCE_MS) {
        down = pressed;
        if (!down && now - edgeAt >= LONG_MS) {
            presses = 0;
            edgeAt = now;
            return 3;
        }
        if (!down) {
            presses++;
        }
        edgeAt = now;
    }

    // A single press is only known once the double-press window has passed.
    if (!down && presses > 0 && now - edgeAt >= DOUBLE_MS) {
        int16_t gesture = presses >= 2 ? 2 : 1;
        presses = 0;
        return gesture;
    }
    return 0;
}

static void stopMotors() {
    for (uint8_t i = 0; i < MOTOR_COUNT; ++i) {
        pcaMotor(i, 0);
        meo.sendEvent(MOTOR_1 + i, 0); // offline, so this only resets the value a read returns
    }
}

// Values are x100 (23.45 °C -> 2345).
static int16_t readTemp() {
    return (int16_t)lroundf(dhtTemperature() * 100);
}

static int16_t readHumid() {
    return (int16_t)lroundf(dhtHumidity() * 100);
}

void setup() {
    Serial.begin(115200);
    delay(500); // let USB CDC enumerate before the first print

    // Must happen before begin(): the BLE capability characteristic is built
    // from the declared set.
    meo.withModel("ThingBot")
        .withFwVersion("1.0.0")
        .withCap(MeoCap::Speed, writeMotor<0>)
        .withCap(MeoCap::Speed, writeMotor<1>)
        .withCap(MeoCap::Speed, writeMotor<2>)
        .withCap(MeoCap::Speed, writeMotor<3>)
        .withCap(MeoCap::Angle, writeServo<0>)
        .withCap(MeoCap::Angle, writeServo<1>)
        .withCap(MeoCap::Angle, writeServo<2>)
        .withCap(MeoCap::Angle, writeServo<3>)
        .withCap(MeoCap::Angle, writeServo<4>)
        .withCap(MeoCap::Volume, pcaBuzzer)
        .withCap(MeoCap::Brightness, writeLed<0>)
        .withCap(MeoCap::Brightness, writeLed<1>)
        .withCap(MeoCap::Button)
        .withCap(MeoCap::Temperature, nullptr, readTemp)
        .withCap(MeoCap::Humidity, nullptr, readHumid)
        .withCap(MeoCap::Trigger, writeBeep);

    pcaBegin();
    pinMode(SW_PIN, INPUT_PULLUP);
    dhtBegin();

    if (!meo.begin()) {
        loge("BOT", "begin() failed - halting");
        while (true) {
            delay(1000);
        }
    }

    logi("BOT", "%s",
         meo.isProvisioned() ? "Provisioned - waiting for commands"
                             : "Not provisioned - BLE advertising");
}

void loop() {
    meo.loop();
    pcaLoop();

    // Stop the motors when the link to the edge drops, so the robot doesn't drive on unattended.
    // Wi-Fi loss shows up within seconds; a silent broker loss only after the MQTT keepalive.
    static bool wasOnline = false;
    bool online = WiFi.status() == WL_CONNECTED && meo.isMqttConnected();
    if (wasOnline && !online) {
        logw("BOT", "Offline - stopping motors");
        stopMotors();
    }
    wasOnline = online;

    // Sensors stay idle until the edge has provisioned the device.
    if (!meo.isProvisioned()) {
        return;
    }

    // A gesture made while offline is dropped rather than replayed late.
    int16_t gesture = pollButton();
    if (gesture != 0) {
        meo.sendEvent(BUTTON, gesture);
    }

    static unsigned long last = 0;
    if (millis() - last < 2000) {
        return;
    }
    last = millis();

    if (!dhtReady()) {
        dhtTemperature(); // keep sampling until the first good read
        return;
    }

    // Exact compare is right here: the DHT11 quantises to 1C / 1%RH, so a steady sensor yields
    // identical bits.
    static float pushedT = NAN, pushedH = NAN;
    float t = dhtTemperature();
    float h = dhtHumidity();
    if (t != pushedT && meo.sendEvent(TEMP, (int16_t)lroundf(t * 100))) {
        pushedT = t;
    }
    if (h != pushedH && meo.sendEvent(HUMID, (int16_t)lroundf(h * 100))) {
        pushedH = h;
    }
}
