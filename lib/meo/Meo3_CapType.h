#pragma once

#include <stdint.h>

// Capability type; numbers match the edge's capability spec
enum class MeoCap : uint8_t {
    Generic = 0,
    Switch = 1,
    Brightness = 2,
    Hue = 3,
    Saturation = 4,
    Temperature = 5,
    Humidity = 6,
};
