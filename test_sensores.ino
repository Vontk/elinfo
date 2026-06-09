// ============================================================
// test_sensores.ino  — Paso 2 del bring-up
// Lee DHT22 + sensor de suelo + MQ135 e imprime por Serial.
// ============================================================
//
// CONEXION (todo por USB, masa comun):
//   DHT22 :  Pin1 VCC -> 3V3   (a 3.3V, para que el DATA no sea 5V)
//            Pin2 DATA -> GPIO4   + resistencia 4.7k entre Pin1 y Pin2
//            Pin4 GND  -> GND
//   SUELO :  VCC -> 5V   GND -> GND   AOUT -> GPIO34
//   MQ135 :  (solo si armaste el divisor a <=3.3V)
//            VCC -> 5V   GND -> GND   AO -> divisor -> GPIO35
//            Si no tenes divisor, deja el MQ135 SIN CONECTAR.
//
// QUE MIRAR:
//   - DHT22: T y H con valores razonables (no NaN).
//   - SUELO: anota el numero AL AIRE (seco) y EN AGUA/TIERRA MOJADA.
//            Esos dos valores son la calibracion del firmware.
//   - MQ135: tarda unos minutos en estabilizar; al soplarle cerca
//            el numero deberia cambiar.
// ============================================================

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
  analogReadResolution(12);   // 0..4095
  Serial.println();
  Serial.println("[TEST sensores] Leyendo cada 1s...");
  Serial.println("Calibracion suelo: anota SOIL al aire (seco) y en tierra mojada.");
}

void loop() {
  float t  = dht.readTemperature();
  float h  = dht.readHumidity();
  int soil = analogRead(PIN_SOIL);
  int mq   = analogRead(PIN_MQ);

  Serial.printf("DHT22 T=%.1fC H=%.1f%%  |  SOIL(adc)=%4d  |  MQ135(adc)=%4d\n",
                t, h, soil, mq);

  if (isnan(t) || isnan(h))
    Serial.println("   ^ DHT=NaN -> revisar la 4.7k y el cableado VCC/DATA/GND");

  delay(1000);
}
