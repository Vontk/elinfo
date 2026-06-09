#include <Arduino.h>
#define PIN_RELAY 18

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, HIGH);   // HIGH = apagado (active-low)
  Serial.println();
  Serial.println("[TEST] Arranque. El relay deberia estar APAGADO ahora.");
  Serial.println("[TEST] Si hizo click o se prendio el LED al bootear -> glitch de arranque, avisar.");
  Serial.println("[TEST] Empieza el toggle en 2 segundos...");
  delay(2000);
}

void loop() {
  Serial.println("[TEST] RELAY ON   (pin en LOW)");
  digitalWrite(PIN_RELAY, LOW);
  delay(1500);
  Serial.println("[TEST] RELAY OFF  (pin en HIGH)");
  digitalWrite(PIN_RELAY, HIGH);
  delay(1500);
}
