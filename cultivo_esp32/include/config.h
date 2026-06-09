#pragma once
#include <Arduino.h>

// ─── WiFi — múltiples redes (en orden de prioridad) ─────
#define WIFI_SSID_1  "Fliaperezmenendez 2.4GHz"
#define WIFI_PASS_1  "13mecagoenlaleche"
#define WIFI_SSID_2  "UA-Alumnos"
#define WIFI_PASS_2  "1p2e3p4i5n6o7sixseven"
#define WIFI_SSID_3  "Hotspot-Demo"   // ← cambiar al nombre del hotspot el día de la demo
#define WIFI_PASS_3  "12345678"        // ← cambiar

// ─── AWS IoT Core ────────────────────────────────────────
static const char* IOT_ENDPOINT  = "a1eihkpfudq7d-ats.iot.us-east-1.amazonaws.com";
static const char* THING_NAME    = "cultivo-esp32";
static const int   MQTT_PORT     = 8883;

// Topics MQTT
#define TOPIC_READINGS        "cultivo/cultivo-esp32/readings"
#define TOPIC_SHADOW_DELTA    "$aws/things/cultivo-esp32/shadow/update/delta"
#define TOPIC_SHADOW_UPDATE   "$aws/things/cultivo-esp32/shadow/update"

// ─── Pines sensores ──────────────────────────────────────
#define PIN_DHT22        4
#define PIN_SOIL_ADC    34
#define PIN_MQ135_ADC   35

// ─── Pines actuadores ────────────────────────────────────
#define PIN_PELTIER_RPWM  25
#define PIN_PELTIER_LPWM  26
#define PIN_PELTIER_EN    27
#define PIN_RELAY_PUMP    16   // Bomba de agua (riego)
#define PIN_RELAY_HUMID   17   // Humidificador
#define PIN_RELAY_FAN1    18   // Ventilador disipador Peltier
#define PIN_RELAY_FAN2    19   // Ventilador circulación
#define PIN_LED_RELAY     22   // Tira LED (on/off via relay)

// ─── Calibración sensor de suelo ────────────────────────
#define SOIL_ADC_DRY  3200
#define SOIL_ADC_WET  1400

// ─── Intervalos ──────────────────────────────────────────
#define SENSOR_INTERVAL_MS    5000
#define PUBLISH_INTERVAL_MS   30000
#define SETPOINT_INTERVAL_MS  30500

// ─── Setpoints por defecto ───────────────────────────────
#define DEFAULT_TEMP_TARGET      25.0f
#define DEFAULT_HUM_AIR_TARGET   60.0f
#define DEFAULT_HUM_SOIL_TARGET  45.0f
#define DEFAULT_LED_ON           true
#define DEFAULT_LUZ_DESDE        "00:00"
#define DEFAULT_LUZ_HASTA        "23:59"

// ─── Certificados AWS IoT (embebidos) ───────────────────
static const char AWS_ROOT_CA[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv
b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj
ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM
9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw
IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6
VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L
93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm
jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC
AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA
A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI
U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs
N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv
o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU
5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy
rqXRfboQnoZsG4q5WTP468SQvvG5
-----END CERTIFICATE-----
)EOF";

static const char DEVICE_CERT[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDWTCCAkGgAwIBAgIUXFuq7PY/WmrTbzKZwk2X/b5RCdcwDQYJKoZIhvcNAQEL
BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g
SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI2MDUyOTIxMDgz
M1oXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0
ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAKOBOfuHb+eItY8tTw9H
mp8LMNvgSpLNFNzIXzIsIkkd8OKlmJDUxDaUUtvaMRhcAZ7fuwIcMeCdHvc8kaWQ
HjzUDutS+FNAskkQ77eI8I/gzojLJhoVihhQm2AoODR8DCcxFLVFwLkfW8swg5bh
d8LOuwhz6FwFln+FcXraRZn/y/oTzO1pnbk04Q13uZIHjnqWSim389u+jJIooWak
glDowGtMZUUpCDUjaRDuQ3Yu/TTIdkKuKTKKb7JbOLelKH/eZ9/YB0X+9kf6yvg2
Kr11uSOMRxVZPQKURL5467q4hXvapAv9ezliyb05nniKeaK/67fzz+a+nKpbPH6X
KZsCAwEAAaNgMF4wHwYDVR0jBBgwFoAUphERVe1lOdDJZvMj68xmqBIn+8gwHQYD
VR0OBBYEFH41zlovCOB0iJav5uiS1CMA4IZeMAwGA1UdEwEB/wQCMAAwDgYDVR0P
AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQBPmJxkncsnHhXLap1WjdK2kZX/
SikSb8RHoINSPMxZ4iKLUJGATB1vXdsozyASFt+aBK3bs97lyK4jT1JaXaNiSBKE
ryvakJpULIELiEJBRoEh5B1MHgntqWFiG6JPQgCjUfURd3exQfwaa57G2CX+wHGM
5P5PZpcWEwsi8h8m5ij6cD7gMAaxUY2rz/acPRAD3EdtPxmnmmdSvspvudYwRfyD
vEJBHj4naQBFPLmbdWnEDJIToeNQlEjPdFkQLEDTrKUhamBwie4J/Fe+Lh/3W+Qz
NCpsbUTFBjnN9Sc9ZsGeu3VWA5ZHaLZohQQV8BFDU37tJG3gF6zcSXFREYe7
-----END CERTIFICATE-----
)EOF";

static const char PRIVATE_KEY[] PROGMEM = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
MIIEogIBAAKCAQEAo4E5+4dv54i1jy1PD0eanwsw2+BKks0U3MhfMiwiSR3w4qWY
kNTENpRS29oxGFwBnt+7Ahwx4J0e9zyRpZAePNQO61L4U0CySRDvt4jwj+DOiMsm
GhWKGFCbYCg4NHwMJzEUtUXAuR9byzCDluF3ws67CHPoXAWWf4VxetpFmf/L+hPM
7WmduTThDXe5kgeOepZKKbfz276MkiihZqSCUOjAa0xlRSkINSNpEO5Ddi79NMh2
Qq4pMopvsls4t6Uof95n39gHRf72R/rK+DYqvXW5I4xHFVk9ApREvnjruriFe9qk
C/17OWLJvTmeeIp5or/rt/PP5r6cqls8fpcpmwIDAQABAoIBABdByGeYyjga4Ahv
n3FC9CFvTBHag4ECHteQwMm4MWBJG/yBJYRkX0yMKIURMi6O18QresRAEnAqqT7t
pKHyL/rjBwQ+FwhwiWuPNynaFq3AgmA+1Tqcmbn/rTouPmBozKm+d32ZYGJ0rW/n
hLAvfgN9uGjpY8HDIbcd2hhpd8EBwU5U1OhL1uwuQh22Mr418JRRvGH766KN5OL9
cwO8jEP7TlBRl1Ak7duqIykTzBBT/sSkVUttE3L7jjkEn2s8YIIzwbfwpeXiCtVa
9G/wcQ4fJH0xJ0/3hQd7D0b66+vifn9Q4zdDzWqd1YZzGNhNq/W766/Lj0dV/snZ
9jUs34ECgYEA1+ii587qTuq5BFiOKjgm2nfei92aUSA9GGU6oMtJIz5fV001MKu/
tXtn+u2KKvuL/s5bXqJ2Kd94xeWQLjZ/uJprfZDTW4RoYDyL3hFqKVd7h5509843
4wEbJMmlW/gQL0Y3jHrGshH0Rt5T99MTCDgySP6aw3PTkTtSH7D6M+ECgYEAwd2I
wLqD8WFtdsTU5WfPRUbsq6+TEsOXqIxu2oMXtIT0cvWPOWKJLczmk+R6FrfR+num
w5lX1EM5LOMtyDcdUL0SlL7jViuXxlbZe7vgkxiHfuX8jER4mSQEjj4I0Bvluyos
xYHAoDlpkG3Yw2NS92RLlAMhmdpqIo+Vt0XPzPsCgYBf5s9lU70zrILd8U/EZQit
BY1uZtJCsqUwjtZJ0cH8y5mht4OmyMLwo43+IUC78tuuJI7lLBh8ZOzKSjuOq1pz
7vNL5OZcwiVyibI+w1F6Z4dRKAsgfxLH3BfocUDn5vmZZgEKfwZ+1gbA68Q0Uick
AYIkdiLcKjiRS94ggYXBQQKBgAGSHPCK0lTbWDq1H5B4Rdqm13YQpx1ozkrEUIWe
uEtzJFPmH3H0lW30kg2ytTaH6MChzdkZ3fdPUCBH+u/7WlZ0Iblozoi9M66ct4hk
Hk6yzS4/CMvOJjf/bbYFVKbzAuqATfqPsZLaxDsyWKZEoMB2ZJJfcB9CAMgk566j
dyqPAoGAK6l2y7KveU09XD2XlI36BktNbXJMETVJQZJeHiOm9l9ZJdFlaOlCfYLJ
zCYDn417qb+JwJ82hK048MSyjVw0zo85bVCmc/io1onHKxU0+qMxCbxAW5fvKAH6
g0qQCFGDWpMjkvzj22l829oD/+9+6+N+W+3hWSEe9MUP7jlxAOo=
-----END RSA PRIVATE KEY-----
)EOF";
