#pragma once
#include <Arduino.h>

void actuatorsSetup();
void peltierCool();
void peltierHeat();
void peltierOff();
void pumpOn();
void pumpOff();
void humidifierOn();
void humidifierOff();
void fan1On();
void fan1Off();
void fan2On();
void fan2Off();
void ledOn();
void ledOff();

extern bool   g_pump_on;
extern bool   g_humidifier_on;
extern bool   g_fan1_on;
extern bool   g_fan2_on;
extern bool   g_led_on;
extern String g_peltier_state;
