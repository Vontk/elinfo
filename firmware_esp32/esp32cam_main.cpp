#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "esp_camera.h"

// ─── Configuración ───────────────────────────────────────
const char* WIFI_SSID       = "TU_SSID";         // ← Bauti cambia
const char* WIFI_PASSWORD   = "TU_PASSWORD";     // ← Bauti cambia
const char* API_URL         = "https://ns1pav67l5.execute-api.us-east-1.amazonaws.com/prod/photo";
const char* THING_NAME      = "cultivo-esp32";
const int   PHOTO_INTERVAL_MS = 300000;          // 5 minutos

// ─── Pines AI-Thinker ────────────────────────────────────
#define PWDN_GPIO_NUM   32
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM   26
#define SIOC_GPIO_NUM   27
#define Y9_GPIO_NUM     35
#define Y8_GPIO_NUM     34
#define Y7_GPIO_NUM     39
#define Y6_GPIO_NUM     36
#define Y5_GPIO_NUM     21
#define Y4_GPIO_NUM     19
#define Y3_GPIO_NUM     18
#define Y2_GPIO_NUM      5
#define VSYNC_GPIO_NUM  25
#define HREF_GPIO_NUM   23
#define PCLK_GPIO_NUM   22

static unsigned long lastPhoto   = 0;
static int           failCount   = 0;
static unsigned long bootTime    = 0;

// ─────────────────────────────────────────────────────────
static const char B64_TABLE[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

String base64Encode(const uint8_t* data, size_t length) {
    String result;
    result.reserve(((length + 2) / 3) * 4 + 1);

    for (size_t i = 0; i < length; i += 3) {
        uint8_t b0 = data[i];
        uint8_t b1 = (i + 1 < length) ? data[i + 1] : 0;
        uint8_t b2 = (i + 2 < length) ? data[i + 2] : 0;

        result += B64_TABLE[b0 >> 2];
        result += B64_TABLE[((b0 & 0x03) << 4) | (b1 >> 4)];
        result += (i + 1 < length) ? B64_TABLE[((b1 & 0x0F) << 2) | (b2 >> 6)] : '=';
        result += (i + 2 < length) ? B64_TABLE[b2 & 0x3F] : '=';
    }
    return result;
}

// ─────────────────────────────────────────────────────────
static void connectWifi() {
    Serial.printf("[WiFi] Conectando a %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.printf("\n[WiFi] Conectado. IP: %s\n", WiFi.localIP().toString().c_str());
}

// ─────────────────────────────────────────────────────────
static bool initCamera() {
    camera_config_t config = {};
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;
    config.pin_d0       = Y2_GPIO_NUM;
    config.pin_d1       = Y3_GPIO_NUM;
    config.pin_d2       = Y4_GPIO_NUM;
    config.pin_d3       = Y5_GPIO_NUM;
    config.pin_d4       = Y6_GPIO_NUM;
    config.pin_d5       = Y7_GPIO_NUM;
    config.pin_d6       = Y8_GPIO_NUM;
    config.pin_d7       = Y9_GPIO_NUM;
    config.pin_xclk     = XCLK_GPIO_NUM;
    config.pin_pclk     = PCLK_GPIO_NUM;
    config.pin_vsync    = VSYNC_GPIO_NUM;
    config.pin_href     = HREF_GPIO_NUM;
    config.pin_sscb_sda = SIOD_GPIO_NUM;
    config.pin_sscb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn     = PWDN_GPIO_NUM;
    config.pin_reset    = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    if (psramFound()) {
        config.frame_size   = FRAMESIZE_VGA;
        config.jpeg_quality = 12;
        config.fb_count     = 2;
    } else {
        config.frame_size   = FRAMESIZE_QVGA;
        config.jpeg_quality = 15;
        config.fb_count     = 1;
    }

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("[CAM] Init error: 0x%x\n", err);
        return false;
    }
    Serial.println("[CAM] Cámara iniciada OK");
    return true;
}

// ─────────────────────────────────────────────────────────
static void takeAndSendPhoto() {
    camera_fb_t* frame = esp_camera_fb_get();
    if (!frame) {
        Serial.println("[CAM] Error al capturar frame");
        failCount++;
        if (failCount >= 3) {
            Serial.println("[CAM] 3 fallos consecutivos — reiniciando");
            ESP.restart();
        }
        return;
    }

    String b64 = base64Encode(frame->buf, frame->len);
    esp_camera_fb_return(frame);

    StaticJsonDocument<64> meta;
    meta["thingName"] = THING_NAME;
    meta["timestamp"] = (long)(millis() / 1000);

    // Construir body manualmente para no duplicar la imagen en RAM
    String body = "{\"thingName\":\"";
    body += THING_NAME;
    body += "\",\"timestamp\":";
    body += (long)(millis() / 1000);
    body += ",\"image\":\"";
    body += b64;
    body += "\"}";

    WiFiClientSecure client;
    client.setInsecure();  // sin validación de cert en la CAM (sin PSRAM para CA)

    HTTPClient http;
    http.begin(client, API_URL);
    http.addHeader("Content-Type", "application/json");

    int httpCode = http.POST(body);
    Serial.printf("[CAM] POST status: %d\n", httpCode);
    http.end();

    if (httpCode > 0 && httpCode < 500) {
        failCount = 0;
    } else {
        failCount++;
        if (failCount >= 3) {
            Serial.println("[CAM] 3 fallos consecutivos — reiniciando");
            ESP.restart();
        }
    }
}

// ─────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    bootTime = millis();

    if (!initCamera()) {
        Serial.println("[CAM] Error crítico — reiniciando en 5s");
        delay(5000);
        ESP.restart();
    }

    connectWifi();
}

// ─────────────────────────────────────────────────────────
void loop() {
    // Watchdog: reiniciar cada 7 días para prevenir memory leaks
    if (millis() - bootTime > 7UL * 24 * 60 * 60 * 1000) {
        Serial.println("[WDT] 7 días de uptime — reiniciando");
        ESP.restart();
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WiFi] Desconectado, reconectando...");
        connectWifi();
    }

    unsigned long now = millis();
    if (now - lastPhoto >= (unsigned long)PHOTO_INTERVAL_MS) {
        lastPhoto = now;
        takeAndSendPhoto();
    }

    delay(1000);
}
