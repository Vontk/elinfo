#include "sensors.h"
#include "config.h"
#include <DHT.h>

static DHT dht(PIN_DHT22, DHT22);

void sensorsSetup() {
    dht.begin();
    pinMode(PIN_SOIL_ADC,   INPUT);
    pinMode(PIN_MQ135_ADC,  INPUT);
    Serial.println("[SENSORS] Setup OK");
}

SensorData sensorsRead() {
    SensorData d;

    d.temp    = dht.readTemperature();
    d.hum_air = dht.readHumidity();
    if (isnan(d.temp) || isnan(d.hum_air)) {
        delay(100);
        d.temp    = dht.readTemperature();
        d.hum_air = dht.readHumidity();
    }

    int soilRaw = analogRead(PIN_SOIL_ADC);
    soilRaw     = constrain(soilRaw, SOIL_ADC_WET, SOIL_ADC_DRY);
    d.hum_soil  = map(soilRaw, SOIL_ADC_DRY, SOIL_ADC_WET, 0, 100);

    d.air_raw = analogRead(PIN_MQ135_ADC);
    d.air_ppm = (d.air_raw / 4095.0f) * 1000.0f;

    d.valid = !isnan(d.temp) && !isnan(d.hum_air);

    Serial.printf("[SENSORS] Temp:%.1f°C | HumAir:%.1f%% | HumSoil:%.1f%% | Air:%d(%.0fPPM) | %s\n",
        d.temp, d.hum_air, d.hum_soil, d.air_raw, d.air_ppm,
        d.valid ? "OK" : "ERROR");

    return d;
}
