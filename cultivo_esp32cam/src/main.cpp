#include <Arduino.h>
#include <WiFiMulti.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "esp_camera.h"

// ─── Configuración ───────────────────────────────────────────
const char* API_URL    = "https://ns1pav67l5.execute-api.us-east-1.amazonaws.com/prod/photo";
const char* THING_NAME = "cultivo-esp32";
const unsigned long PHOTO_INTERVAL_MS = 300000UL;  // 5 minutos

// Redes WiFi (en orden de prioridad)
#define WIFI_SSID_1  "Fliaperezmenendez 2.4GHz"
#define WIFI_PASS_1  "13mecagoenlaleche"
#define WIFI_SSID_2  "UA-Alumnos"
#define WIFI_PASS_2  "1p2e3p4i5n6o7sixseven"
#define WIFI_SSID_3  "Hotspot-Demo"   // ← cambiar el día de la demo
#define WIFI_PASS_3  "12345678"        // ← cambiar

static WiFiMulti wifiMulti;
static bool      wifiMultiInit = false;

// ─── Pines AI-Thinker ESP32-CAM ──────────────────────────────
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define LED_GPIO_NUM       4  // Flash LED

static unsigned long lastPhotoMs = 0;
static int           failStreak  = 0;
static unsigned long bootTime    = 0;

// ─── Base64 ───────────────────────────────────────────────────
static const char B64[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

String base64Encode(const uint8_t* data, size_t len) {
    String out;
    out.reserve(((len + 2) / 3) * 4 + 4);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t b = (uint32_t)data[i] << 16;
        if (i + 1 < len) b |= (uint32_t)data[i+1] << 8;
        if (i + 2 < len) b |= data[i+2];
        out += B64[(b >> 18) & 0x3F];
        out += B64[(b >> 12) & 0x3F];
        out += (i + 1 < len) ? B64[(b >> 6) & 0x3F] : '=';
        out += (i + 2 < len) ? B64[ b        & 0x3F] : '=';
    }
    return out;
}

// ─── WiFi ─────────────────────────────────────────────────────
void connectWifi() {
    if (!wifiMultiInit) {
        wifiMulti.addAP(WIFI_SSID_1, WIFI_PASS_1);
        wifiMulti.addAP(WIFI_SSID_2, WIFI_PASS_2);
        wifiMulti.addAP(WIFI_SSID_3, WIFI_PASS_3);
        wifiMultiInit = true;
    }
    if (wifiMulti.run() == WL_CONNECTED) {
        Serial.printf("[WiFi] Conectado a: %s | IP: %s\n",
            WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
    } else {
        Serial.println("[WiFi] Sin conexión disponible");
    }
}

// ─── Cámara ───────────────────────────────────────────────────
bool initCamera() {
    camera_config_t cfg;
    cfg.ledc_channel = LEDC_CHANNEL_0;
    cfg.ledc_timer   = LEDC_TIMER_0;
    cfg.pin_d0       = Y2_GPIO_NUM;
    cfg.pin_d1       = Y3_GPIO_NUM;
    cfg.pin_d2       = Y4_GPIO_NUM;
    cfg.pin_d3       = Y5_GPIO_NUM;
    cfg.pin_d4       = Y6_GPIO_NUM;
    cfg.pin_d5       = Y7_GPIO_NUM;
    cfg.pin_d6       = Y8_GPIO_NUM;
    cfg.pin_d7       = Y9_GPIO_NUM;
    cfg.pin_xclk     = XCLK_GPIO_NUM;
    cfg.pin_pclk     = PCLK_GPIO_NUM;
    cfg.pin_vsync    = VSYNC_GPIO_NUM;
    cfg.pin_href     = HREF_GPIO_NUM;
    cfg.pin_sccb_sda = SIOD_GPIO_NUM;
    cfg.pin_sccb_scl = SIOC_GPIO_NUM;
    cfg.pin_pwdn     = PWDN_GPIO_NUM;
    cfg.pin_reset    = RESET_GPIO_NUM;
    cfg.xclk_freq_hz = 20000000;
    cfg.pixel_format = PIXFORMAT_JPEG;
    cfg.frame_size   = FRAMESIZE_SVGA;
    cfg.jpeg_quality = 15;
    cfg.fb_count     = 1;
    cfg.fb_location  = CAMERA_FB_IN_PSRAM;
    cfg.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;

    esp_err_t err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
        Serial.printf("[CAM] Init falló: 0x%x\n", err);
        return false;
    }
    Serial.println("[CAM] Init OK");
    return true;
}

// ─── Subir foto ───────────────────────────────────────────────
bool uploadPhoto() {
    if (WiFi.status() != WL_CONNECTED) {
        connectWifi();
        return false;
    }

    pinMode(LED_GPIO_NUM, OUTPUT);
    digitalWrite(LED_GPIO_NUM, HIGH);

    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("[CAM] Error capturando frame");
        digitalWrite(LED_GPIO_NUM, LOW);
        return false;
    }

    Serial.printf("[CAM] Frame capturado: %u bytes\n", fb->len);
    String b64 = base64Encode(fb->buf, fb->len);
    esp_camera_fb_return(fb);
    digitalWrite(LED_GPIO_NUM, LOW);

    JsonDocument doc;
    doc["thingName"] = THING_NAME;
    doc["timestamp"] = (long)(millis() / 1000);
    doc["image"]     = b64;
    String body;
    serializeJson(doc, body);

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.begin(client, API_URL);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(20000);

    int code = http.POST(body);
    Serial.printf("[CAM] POST status: %d\n", code);
    http.end();

    return (code == 200 || code == 201);
}

// ─── Setup ────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("[MAIN] ESP32-CAM Cultivo iniciando...");
    bootTime = millis();

    connectWifi();
    if (!initCamera()) {
        Serial.println("[MAIN] Cámara falló — reiniciando en 5s");
        delay(5000);
        ESP.restart();
    }

    lastPhotoMs = millis() - PHOTO_INTERVAL_MS;
}

// ─── Loop ─────────────────────────────────────────────────────
void loop() {
    // Watchdog: reiniciar después de 7 días
    if (millis() - bootTime > 604800000UL) {
        Serial.println("[MAIN] 7 días encendida — reiniciando preventivamente");
        ESP.restart();
    }

    if (WiFi.status() != WL_CONNECTED) connectWifi();

    if (millis() - lastPhotoMs >= PHOTO_INTERVAL_MS) {
        lastPhotoMs = millis();
        bool ok = uploadPhoto();
        if (ok) {
            failStreak = 0;
            Serial.println("[CAM] Foto subida OK");
        } else {
            failStreak++;
            Serial.printf("[CAM] Fallo #%d\n", failStreak);
            if (failStreak >= 3) {
                Serial.println("[CAM] 3 fallos seguidos — reiniciando");
                delay(2000);
                ESP.restart();
            }
        }
    }

    delay(1000);
}
