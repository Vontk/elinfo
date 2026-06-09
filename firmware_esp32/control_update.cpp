// ============================================================
// control_update.cpp — PARCHE para control.cpp / control.h
// ============================================================
// Este archivo NO se compila directamente. Contiene los cambios
// que Bauti debe integrar manualmente en su control.cpp existente.
// ============================================================

// ────────────────────────────────────────────────────────────
// CAMBIO 1: en control.h — agregar al struct ControlSetpoints
// ────────────────────────────────────────────────────────────
//
//   bool led_on          = DEFAULT_LED_ON;
//   char luz_desde[6]    = DEFAULT_LUZ_DESDE;   // "HH:MM"
//   char luz_hasta[6]    = DEFAULT_LUZ_HASTA;   // "HH:MM"
//   bool system_enabled  = true;
//
// ────────────────────────────────────────────────────────────


// ────────────────────────────────────────────────────────────
// CAMBIO 2: nueva función — pegar en control.cpp
// ────────────────────────────────────────────────────────────
//
// Necesita: #include <time.h>  (ya incluido si usás NTP)
//
// Retorna true si la hora actual está dentro del rango [desde, hasta].

#include "config.h"
#include <time.h>
#include <stdio.h>

bool checkLedSchedule(const char* desde, const char* hasta) {
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    int currentMinutes = t->tm_hour * 60 + t->tm_min;

    int h1, m1, h2, m2;
    sscanf(desde, "%d:%d", &h1, &m1);
    sscanf(hasta, "%d:%d", &h2, &m2);
    int desdeMinutes = h1 * 60 + m1;
    int hastaMinutes = h2 * 60 + m2;

    return currentMinutes >= desdeMinutes && currentMinutes <= hastaMinutes;
}


// ────────────────────────────────────────────────────────────
// CAMBIO 3: reemplazar el control del LED en control.cpp
// ────────────────────────────────────────────────────────────
//
// ANTES (PWM):
//   if (sp.led_on) setLedBrightness(sp.led_brightness);
//   else           setLedBrightness(0);
//
// DESPUÉS (relay active-low + schedule):
//   bool ledActivo = sp.led_on && checkLedSchedule(sp.luz_desde, sp.luz_hasta);
//   digitalWrite(PIN_LED_RELAY, ledActivo ? LOW : HIGH);
//
// Si el relay es active-HIGH en tu placa, cambiá LOW↔HIGH arriba.
// ────────────────────────────────────────────────────────────


// ────────────────────────────────────────────────────────────
// CAMBIO 4: en setup() de main.cpp o control.cpp
// ────────────────────────────────────────────────────────────
//
//   pinMode(PIN_LED_RELAY, OUTPUT);
//   digitalWrite(PIN_LED_RELAY, HIGH);  // relay apagado al inicio (active-low)
//
// ────────────────────────────────────────────────────────────
