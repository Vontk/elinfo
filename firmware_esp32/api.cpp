#include "config.h"
#include "sensors.h"
#include "control.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <time.h>

static WiFiClientSecure wifiClient;
static PubSubClient mqttClient(wifiClient);
static Preferences prefs;
static unsigned long lastPublish = 0;
bool mqttConnected = false;

extern ControlSetpoints setpoints;

// ─── Declaraciones forward ────────────────────────────────
static void onMqttMessage(char* topic, byte* payload, unsigned int length);
static void connectMQTT();

// ─────────────────────────────────────────────────────────
void connectWifi() {
    Serial.printf("[WiFi] Conectando a %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.printf("\n[WiFi] Conectado. IP: %s\n", WiFi.localIP().toString().c_str());

    configTime(0, 0, "pool.ntp.org");
    Serial.print("[NTP] Sincronizando hora");
    time_t now = time(nullptr);
    while (now < 1000000000UL) {
        delay(500);
        Serial.print(".");
        now = time(nullptr);
    }
    Serial.printf("\n[NTP] Hora OK: %s", ctime(&now));
}

// ─────────────────────────────────────────────────────────
static void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    StaticJsonDocument<1024> doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.printf("[MQTT] JSON parse error: %s\n", err.c_str());
        return;
    }

    JsonObject desired = doc["state"]["desired"];
    if (desired.isNull()) return;

    prefs.begin("cultivo", false);

    if (desired.containsKey("temp_target")) {
        setpoints.temp_target = desired["temp_target"].as<float>();
        prefs.putFloat("temp_target", setpoints.temp_target);
        Serial.printf("[Shadow] temp_target = %.1f\n", setpoints.temp_target);
    }
    if (desired.containsKey("hum_air_target")) {
        setpoints.hum_air_target = desired["hum_air_target"].as<float>();
        prefs.putFloat("hum_air_target", setpoints.hum_air_target);
        Serial.printf("[Shadow] hum_air_target = %.1f\n", setpoints.hum_air_target);
    }
    if (desired.containsKey("hum_soil_target")) {
        setpoints.hum_soil_target = desired["hum_soil_target"].as<float>();
        prefs.putFloat("hum_soil_target", setpoints.hum_soil_target);
        Serial.printf("[Shadow] hum_soil_target = %.1f\n", setpoints.hum_soil_target);
    }
    if (desired.containsKey("led_on")) {
        setpoints.led_on = desired["led_on"].as<bool>();
        prefs.putBool("led_on", setpoints.led_on);
        Serial.printf("[Shadow] led_on = %d\n", setpoints.led_on);
    }
    if (desired.containsKey("luz_desde")) {
        strlcpy(setpoints.luz_desde, desired["luz_desde"] | DEFAULT_LUZ_DESDE, sizeof(setpoints.luz_desde));
        prefs.putString("luz_desde", setpoints.luz_desde);
        Serial.printf("[Shadow] luz_desde = %s\n", setpoints.luz_desde);
    }
    if (desired.containsKey("luz_hasta")) {
        strlcpy(setpoints.luz_hasta, desired["luz_hasta"] | DEFAULT_LUZ_HASTA, sizeof(setpoints.luz_hasta));
        prefs.putString("luz_hasta", setpoints.luz_hasta);
        Serial.printf("[Shadow] luz_hasta = %s\n", setpoints.luz_hasta);
    }
    if (desired.containsKey("system_enabled")) {
        setpoints.system_enabled = desired["system_enabled"].as<bool>();
        prefs.putBool("system_enabled", setpoints.system_enabled);
        Serial.printf("[Shadow] system_enabled = %d\n", setpoints.system_enabled);
    }

    prefs.end();

    // Publicar reported al shadow para cerrar el delta
    StaticJsonDocument<512> ack;
    JsonObject reported = ack["state"].createNestedObject("reported");
    if (desired.containsKey("temp_target"))     reported["temp_target"]     = setpoints.temp_target;
    if (desired.containsKey("hum_air_target"))  reported["hum_air_target"]  = setpoints.hum_air_target;
    if (desired.containsKey("hum_soil_target")) reported["hum_soil_target"] = setpoints.hum_soil_target;
    if (desired.containsKey("led_on"))          reported["led_on"]          = setpoints.led_on;
    if (desired.containsKey("luz_desde"))       reported["luz_desde"]       = setpoints.luz_desde;
    if (desired.containsKey("luz_hasta"))       reported["luz_hasta"]       = setpoints.luz_hasta;
    if (desired.containsKey("system_enabled"))  reported["system_enabled"]  = setpoints.system_enabled;

    char buf[512];
    serializeJson(ack, buf, sizeof(buf));
    mqttClient.publish(TOPIC_SHADOW_UPDATE, buf);
    Serial.println("[Shadow] ACK publicado");
}

// ─────────────────────────────────────────────────────────
static void connectMQTT() {
    wifiClient.setCACert(AWS_ROOT_CA);
    wifiClient.setCertificate(DEVICE_CERT);
    wifiClient.setPrivateKey(PRIVATE_KEY);

    mqttClient.setServer(IOT_ENDPOINT, MQTT_PORT);
    mqttClient.setCallback(onMqttMessage);
    mqttClient.setBufferSize(2048);

    unsigned long retryDelay = 1000;
    while (!mqttClient.connected()) {
        Serial.printf("[MQTT] Conectando como %s...\n", THING_NAME);
        if (mqttClient.connect(THING_NAME)) {
            mqttConnected = true;
            mqttClient.subscribe(TOPIC_SHADOW_DELTA);
            Serial.println("[MQTT] Conectado y suscripto a shadow delta");
        } else {
            Serial.printf("[MQTT] Fallo (state=%d). Reintento en %lu ms\n",
                          mqttClient.state(), retryDelay);
            delay(retryDelay);
            retryDelay = min(retryDelay * 2, 30000UL);
        }
    }
}

// ─────────────────────────────────────────────────────────
void publishReadings(SensorData& data, ControlSetpoints& sp) {
    StaticJsonDocument<512> doc;
    doc["thingName"]       = THING_NAME;
    doc["timestamp"]       = (long)time(nullptr);
    doc["temp"]            = data.temperature;
    doc["hum_air"]         = data.humidity;
    doc["hum_soil"]        = data.soilMoisture;
    doc["air_ppm"]         = data.airPpm;
    doc["peltier_state"]   = data.peltierState;
    doc["pump"]            = data.pumpOn;
    doc["humidifier"]      = data.humidifierOn;
    doc["fan1"]            = data.fan1On;
    doc["fan2"]            = data.fan2On;
    doc["led_on"]          = sp.led_on;
    doc["system_enabled"]  = sp.system_enabled;

    char buf[512];
    size_t n = serializeJson(doc, buf, sizeof(buf));
    bool ok = mqttClient.publish(TOPIC_READINGS, buf, n);
    Serial.printf("[MQTT] Publish readings: %s\n", ok ? "OK" : "FAIL");
}

// ─────────────────────────────────────────────────────────
void loadSavedSetpoints(ControlSetpoints& sp) {
    prefs.begin("cultivo", true);
    sp.temp_target     = prefs.getFloat("temp_target",     DEFAULT_TEMP_TARGET);
    sp.hum_air_target  = prefs.getFloat("hum_air_target",  DEFAULT_HUM_AIR_TARGET);
    sp.hum_soil_target = prefs.getFloat("hum_soil_target", DEFAULT_HUM_SOIL_TARGET);
    sp.led_on          = prefs.getBool("led_on",           DEFAULT_LED_ON);
    sp.system_enabled  = prefs.getBool("system_enabled",   true);
    String ld = prefs.getString("luz_desde", DEFAULT_LUZ_DESDE);
    String lh = prefs.getString("luz_hasta", DEFAULT_LUZ_HASTA);
    strlcpy(sp.luz_desde, ld.c_str(), sizeof(sp.luz_desde));
    strlcpy(sp.luz_hasta, lh.c_str(), sizeof(sp.luz_hasta));
    prefs.end();
    Serial.println("[NVS] Setpoints cargados desde flash");
}

// ─────────────────────────────────────────────────────────
void apiSetup() {
    connectWifi();
    connectMQTT();
    loadSavedSetpoints(setpoints);
}

// ─────────────────────────────────────────────────────────
void apiLoop(SensorData& data, ControlSetpoints& sp) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WiFi] Desconectado, reconectando...");
        connectWifi();
    }

    if (!mqttClient.connected()) {
        mqttConnected = false;
        connectMQTT();
    }

    mqttClient.loop();

    unsigned long now = millis();
    if (now - lastPublish >= PUBLISH_INTERVAL_MS) {
        lastPublish = now;
        publishReadings(data, sp);
    }
}
