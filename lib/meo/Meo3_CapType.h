#pragma once

#include <stdint.h>

// Capability type; numbers match the edge's capability spec
enum class MeoCap : uint8_t {
    // General
    Generic = 0,
    Switch = 1,
    Button = 2,
    Trigger = 3,

    // Light
    Brightness = 10,
    Hue = 11,
    Saturation = 12,
    ColorTemp = 13,

    // Climate
    Temperature = 20,
    Humidity = 21,
    Pressure = 22,
    Setpoint = 23,

    // Environment
    Illuminance = 30,
    SoilMoisture = 31,
    Co2 = 32,
    Pm25 = 33,

    // Presence
    Motion = 40,
    Contact = 41,

    // Position
    Angle = 50,
    Speed = 51,
    Distance = 52,

    // Sound
    Volume = 60,
    SoundLevel = 61,

    // Power
    Battery = 70,
    Voltage = 71,
    Current = 72,
    Power = 73,
};
