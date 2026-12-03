#pragma once

#include <stdint.h>

// ThingBot pin map — ESP32-C3-DevKitM-1.

// I2C bus to the PCA9685 PWM driver. Never drive these as plain GPIO: the bus stalls and every
// PCA9685 output (motors, servos, buzzer, LEDs) goes dead.
#define SDA_PIN 8
#define SCL_PIN 9

#define SW_PIN 3 // board switch, active low
#define DHT11_PIN 4

// PCA9685 channels
#define MOTOR_COUNT 4
#define SERVO_COUNT 5
#define LED_COUNT 2

static const uint8_t MOTOR_CH[MOTOR_COUNT][2] = {{2, 3}, {4, 5}, {7, 8}, {1, 0}}; // {fwd, rev}
static const uint8_t SERVO_CH[SERVO_COUNT] = {12, 11, 10, 9, 8};
static const uint8_t LED_CH[LED_COUNT] = {15, 13};
#define BUZZER_CH 14
