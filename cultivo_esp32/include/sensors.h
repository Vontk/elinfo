#pragma once
#include <Arduino.h>

struct SensorData {
    float  temp      = NAN;
    float  hum_air   = NAN;
    float  hum_soil  = NAN;
    float  air_ppm   = NAN;
    int    air_raw   = 0;
    bool   valid     = false;
};

void       sensorsSetup();
SensorData sensorsRead();
