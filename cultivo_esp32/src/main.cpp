#include <Arduino.h>
#include "config.h"
#include "sensors.h"
#include "actuators.h"
#include "control.h"

void apiSetup();
void apiLoop(SensorData& data, ControlSetpoints& sp);

SensorData       sensorData;
ControlSetpoints setpoints;

static unsigned long lastSensorRead = 0;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n[MAIN] === Cultivo Controlado ESP32 ===");

    actuatorsSetup();
    sensorsSetup();
    controlSetup();
    apiSetup();

    Serial.println("[MAIN] Setup completo — iniciando loop");
}

void loop() {
    if (millis() - lastSensorRead >= SENSOR_INTERVAL_MS) {
        lastSensorRead = millis();
        sensorData = sensorsRead();
        controlLoop(sensorData, setpoints);
    }

    apiLoop(sensorData, setpoints);

    delay(10);
}
