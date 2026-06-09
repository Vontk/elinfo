#include <Arduino.h>
#include <DHT.h>
#define PIN_DHT   4
#define PIN_SOIL 34
#define PIN_MQ   35
DHT dht(PIN_DHT, DHT22);
void setup() {
  Serial.begin(115200);
  delay(300);
  dht.begin();
  analogReadResolution(12);
  Serial.println();
  Serial.println("[TEST sensores] Leyendo cada 1s...");
}
void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int soil = analogRead(PIN_SOIL);
  int mq = analogRead(PIN_MQ);
  Serial.printf("DHT22 T=%.1fC H=%.1f%%  |  SOIL(adc)=%4d  |  MQ135(adc)=%4d\n", t, h, soil, mq);
  if (isnan(t) || isnan(h)) Serial.println("   ^ DHT=NaN -> revisar 4.7k y cableado");
  delay(1000);
}
