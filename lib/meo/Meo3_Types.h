#pragma once

#include <stdint.h>

// Property type; numbers match specs__dev_prop.md in the meo repo
enum class MeoProp : uint8_t {
    // General
    Generic = 0,
    Switch = 1,
    Button = 2,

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

// Action type; numbers match specs__dev_act.md in the meo repo
enum class MeoAct : uint8_t {
    Identify = 0,
};

// Property access bits; added together into a mask
#define MEO_ACCESS_READ 1
#define MEO_ACCESS_WRITE 2
#define MEO_ACCESS_NOTIFY 4

// The most access a property type allows
inline uint8_t meoPropMaxAccess(MeoProp type) {
    switch (type) {
    case MeoProp::Button:
        return MEO_ACCESS_NOTIFY;
    case MeoProp::Temperature:
    case MeoProp::Humidity:
    case MeoProp::Pressure:
    case MeoProp::Illuminance:
    case MeoProp::SoilMoisture:
    case MeoProp::Co2:
    case MeoProp::Pm25:
    case MeoProp::Motion:
    case MeoProp::Contact:
    case MeoProp::Distance:
    case MeoProp::SoundLevel:
    case MeoProp::Battery:
    case MeoProp::Voltage:
    case MeoProp::Current:
    case MeoProp::Power:
        return MEO_ACCESS_READ | MEO_ACCESS_NOTIFY;
    default:
        return MEO_ACCESS_READ | MEO_ACCESS_WRITE | MEO_ACCESS_NOTIFY;
    }
}
