#pragma once
#include <Arduino.h>
#include "sensors.h"

struct ControlSetpoints {
    float temp_target     = 25.0f;
    float hum_air_target  = 60.0f;
    float hum_soil_target = 45.0f;
    bool  led_on          = true;
    char  luz_desde[6]    = "00:00";
    char  luz_hasta[6]    = "23:59";
    bool  system_enabled  = true;
};

void controlSetup();
void controlLoop(const SensorData& data, ControlSetpoints& sp);
bool checkLedSchedule(const char* desde, const char* hasta);
