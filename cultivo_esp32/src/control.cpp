#include "control.h"
#include "actuators.h"
#include "config.h"
#include <time.h>
#include <stdio.h>

static unsigned long pumpOnTime   = 0;
static bool          pumpActive   = false;
static unsigned long pumpCooldown = 0;

bool checkLedSchedule(const char* desde, const char* hasta) {
    time_t now = time(nullptr);
    if (now < 1000000000L) return true;  // NTP no sincronizado: LED encendido por defecto
    struct tm* t = localtime(&now);
    int cur = t->tm_hour * 60 + t->tm_min;
    int h1, m1, h2, m2;
    sscanf(desde, "%d:%d", &h1, &m1);
    sscanf(hasta,  "%d:%d", &h2, &m2);
    return cur >= (h1 * 60 + m1) && cur <= (h2 * 60 + m2);
}

void controlSetup() {
    Serial.println("[CONTROL] Setup OK");
}

void controlLoop(const SensorData& data, ControlSetpoints& sp) {
    if (!sp.system_enabled) {
        peltierOff(); pumpOff(); humidifierOff(); fan1Off(); ledOff();
        Serial.println("[CONTROL] Sistema desactivado");
        return;
    }
    if (!data.valid) {
        peltierOff(); pumpOff(); humidifierOff();
        Serial.println("[CONTROL] Sensores inválidos — actuadores apagados");
        return;
    }

    // Temperatura — histéresis ±1.5°C
    if      (data.temp > sp.temp_target + 1.5f) peltierCool();
    else if (data.temp < sp.temp_target - 1.5f) peltierHeat();
    else                                          peltierOff();

    // Humedad aire — histéresis ±5%
    if      (data.hum_air < sp.hum_air_target - 5.0f) humidifierOn();
    else if (data.hum_air > sp.hum_air_target + 5.0f) humidifierOff();

    // Riego — protección anti-inundación: máx 30s encendido, cooldown 60s
    if (data.hum_soil < sp.hum_soil_target - 10.0f && !pumpActive
        && millis() > pumpCooldown) {
        pumpOn();
        pumpOnTime = millis();
        pumpActive = true;
    }
    if (pumpActive) {
        if (data.hum_soil >= sp.hum_soil_target || millis() - pumpOnTime > 30000UL) {
            pumpOff();
            pumpActive   = false;
            pumpCooldown = millis() + 60000UL;
        }
    }

    // LED con horario
    bool ledActivo = sp.led_on && checkLedSchedule(sp.luz_desde, sp.luz_hasta);
    if (ledActivo) ledOn(); else ledOff();

    Serial.printf("[CONTROL] T:%.1f/%.1f H:%.1f/%.1f S:%.1f/%.1f LED:%s\n",
        data.temp,     sp.temp_target,
        data.hum_air,  sp.hum_air_target,
        data.hum_soil, sp.hum_soil_target,
        ledActivo ? "ON" : "OFF");
}
