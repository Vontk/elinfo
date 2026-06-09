#include "actuators.h"
#include "config.h"

bool   g_pump_on       = false;
bool   g_humidifier_on = false;
bool   g_fan1_on       = false;
bool   g_fan2_on       = false;
bool   g_led_on        = false;
String g_peltier_state = "off";

static unsigned long peltierOffTime   = 0;
static bool          peltierWasCooling = false;
static bool          peltierWasHeating = false;

void actuatorsSetup() {
    pinMode(PIN_RELAY_PUMP,  OUTPUT); digitalWrite(PIN_RELAY_PUMP,  HIGH);
    pinMode(PIN_RELAY_HUMID, OUTPUT); digitalWrite(PIN_RELAY_HUMID, HIGH);
    pinMode(PIN_RELAY_FAN1,  OUTPUT); digitalWrite(PIN_RELAY_FAN1,  HIGH);
    pinMode(PIN_RELAY_FAN2,  OUTPUT); digitalWrite(PIN_RELAY_FAN2,  HIGH);
    pinMode(PIN_LED_RELAY,   OUTPUT); digitalWrite(PIN_LED_RELAY,   HIGH);

    pinMode(PIN_PELTIER_EN,   OUTPUT); digitalWrite(PIN_PELTIER_EN,  LOW);
    pinMode(PIN_PELTIER_RPWM, OUTPUT); analogWrite(PIN_PELTIER_RPWM, 0);
    pinMode(PIN_PELTIER_LPWM, OUTPUT); analogWrite(PIN_PELTIER_LPWM, 0);

    // Ventilador de circulación siempre activo
    digitalWrite(PIN_RELAY_FAN2, LOW);
    g_fan2_on = true;

    Serial.println("[ACTUATORS] Setup OK");
}

void peltierCool() {
    // Esperar 10s si venía calentando (protección de inversión de polaridad)
    if (peltierWasHeating && millis() - peltierOffTime < 10000) return;
    digitalWrite(PIN_PELTIER_EN,  HIGH);
    analogWrite(PIN_PELTIER_RPWM, 200);
    analogWrite(PIN_PELTIER_LPWM, 0);
    digitalWrite(PIN_RELAY_FAN1,  LOW);
    g_fan1_on       = true;
    g_peltier_state = "cooling";
    peltierWasCooling = true;
    peltierWasHeating = false;
}

void peltierHeat() {
    if (peltierWasCooling && millis() - peltierOffTime < 10000) return;
    digitalWrite(PIN_PELTIER_EN,  HIGH);
    analogWrite(PIN_PELTIER_RPWM, 0);
    analogWrite(PIN_PELTIER_LPWM, 200);
    digitalWrite(PIN_RELAY_FAN1,  LOW);
    g_fan1_on       = true;
    g_peltier_state = "heating";
    peltierWasCooling = false;
    peltierWasHeating = true;
}

void peltierOff() {
    digitalWrite(PIN_PELTIER_EN,  LOW);
    analogWrite(PIN_PELTIER_RPWM, 0);
    analogWrite(PIN_PELTIER_LPWM, 0);
    peltierOffTime  = millis();
    g_peltier_state = "off";
}

void pumpOn()        { digitalWrite(PIN_RELAY_PUMP,  LOW);  g_pump_on       = true;  }
void pumpOff()       { digitalWrite(PIN_RELAY_PUMP,  HIGH); g_pump_on       = false; }
void humidifierOn()  { digitalWrite(PIN_RELAY_HUMID, LOW);  g_humidifier_on = true;  }
void humidifierOff() { digitalWrite(PIN_RELAY_HUMID, HIGH); g_humidifier_on = false; }
void fan1On()        { digitalWrite(PIN_RELAY_FAN1,  LOW);  g_fan1_on       = true;  }
void fan1Off()       { digitalWrite(PIN_RELAY_FAN1,  HIGH); g_fan1_on       = false; }
void fan2On()        { digitalWrite(PIN_RELAY_FAN2,  LOW);  g_fan2_on       = true;  }
void fan2Off()       { digitalWrite(PIN_RELAY_FAN2,  HIGH); g_fan2_on       = false; }
void ledOn()         { digitalWrite(PIN_LED_RELAY,   LOW);  g_led_on        = true;  }
void ledOff()        { digitalWrite(PIN_LED_RELAY,   HIGH); g_led_on        = false; }
