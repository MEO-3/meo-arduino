#pragma once

#include <stdint.h>

// ThingBot actuators on the PCA9685. Setters return false for an out-of-range index or value.

void pcaBegin();

bool pcaMotor(uint8_t idx, int16_t speed);    // -100..100 %, negative is reverse
bool pcaServo(uint8_t idx, int16_t angle);    // 0..180 deg
bool pcaBuzzer(int16_t volume);               // 0..100 %, the level the next beep plays at
void pcaBeep();                               // one short beep at the set volume
void pcaLoop();                               // ends a beep once its time is up
bool pcaLed(uint8_t idx, int16_t brightness); // 0..100 %
