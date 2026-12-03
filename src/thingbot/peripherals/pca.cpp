#include "pca.h"

#include <Adafruit_PWMServoDriver.h>
#include <Arduino.h>

#include "../pins.h"

static Adafruit_PWMServoDriver pwm;

static const uint16_t PWM_MAX = 4095; // 12-bit duty

static uint16_t percentToDuty(int16_t percent) {
    return (uint16_t)map(percent, 0, 100, 0, PWM_MAX);
}

void pcaBegin() {
    pwm.begin();
    pwm.setPWMFreq(60); // analog servos expect ~60 Hz
}

bool pcaMotor(uint8_t idx, int16_t speed) {
    if (idx >= MOTOR_COUNT || speed < -100 || speed > 100) {
        return false;
    }
    // One channel of the pair carries the duty, the other is held low.
    uint16_t duty = percentToDuty(abs(speed));
    pwm.setPWM(MOTOR_CH[idx][0], 0, speed >= 0 ? duty : 0);
    pwm.setPWM(MOTOR_CH[idx][1], 0, speed >= 0 ? 0 : duty);
    return true;
}

bool pcaServo(uint8_t idx, int16_t angle) {
    if (idx >= SERVO_COUNT || angle < 0 || angle > 180) {
        return false;
    }
    // 0..180 deg maps to 150..600 ticks of the 60 Hz period.
    pwm.setPWM(SERVO_CH[idx], 0, (uint16_t)map(angle, 0, 180, 150, 600));
    return true;
}

static const unsigned long BEEP_MS = 200;

static int16_t buzzerVolume = 50;
static unsigned long beepStart = 0;
static bool beeping = false;

bool pcaBuzzer(int16_t volume) {
    if (volume < 0 || volume > 100) {
        return false;
    }
    buzzerVolume = volume;
    return true;
}

void pcaBeep() {
    pwm.setPWM(BUZZER_CH, 0, percentToDuty(buzzerVolume));
    beepStart = millis();
    beeping = true;
}

void pcaLoop() {
    // Ended from the loop rather than with delay(), so a beep never stalls MQTT or the button.
    if (beeping && millis() - beepStart >= BEEP_MS) {
        pwm.setPWM(BUZZER_CH, 0, 0);
        beeping = false;
    }
}

bool pcaLed(uint8_t idx, int16_t brightness) {
    if (idx >= LED_COUNT || brightness < 0 || brightness > 100) {
        return false;
    }
    pwm.setPWM(LED_CH[idx], 0, percentToDuty(brightness));
    return true;
}
