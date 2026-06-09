#include "config.h"
#include "sensors.h"
#include "control.h"
#include "actuators.h"
#include <WiFiMulti.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <time.h>

static WiFiMulti        wifiMulti;
static bool             wifiMultiInit = false;
static WiFiClientSecure wifiClient;
static PubSubClient     mqttClient(wifiClient);
static Preferences      prefs;
static unsigned long    lastPublish = 0;
bool mqttConnected = false;

extern ControlSetpoints setpoints;

static void onMqttMessage(char* topic, byte* payload, unsigned int length);
static void connectMQTT();

// ─────────────────────────────────────────────────────────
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
        configTime(-3 * 3600, 0, "pool.ntp.org");
        time_t now = time(nullptr);
        int tries = 0;
        while (now < 1000000000L && tries < 20) {
            delay(500); now = time(nullptr); tries++;
        }
    } else {
        Serial.println("[WiFi] Sin conexión disponible");
    }
}

// ─────────────────────────────────────────────────────────
static void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.printf("[MQTT] JSON parse error: %s\n", err.c_str());
        return;
    }

    JsonObject desired = doc["state"]["desired"].as<JsonObject>();
    if (desired.isNull()) return;

    prefs.begin("cultivo", false);

    if (!desired["temp_target"].isNull()) {
        setpoints.temp_target = desired["temp_target"].as<float>();
        prefs.putFloat("temp_target", setpoints.temp_target);
        Serial.printf("[Shadow] temp_target = %.1f\n", setpoints.temp_target);
    }
    if (!desired["hum_air_target"].isNull()) {
        setpoints.hum_air_target = desired["hum_air_target"].as<float>();
        prefs.putFloat("hum_air_target", setpoints.hum_air_target);
        Serial.printf("[Shadow] hum_air_target = %.1f\n", setpoints.hum_air_target);
    }
    if (!desired["hum_soil_target"].isNull()) {
        setpoints.hum_soil_target = desired["hum_soil_target"].as<float>();
        prefs.putFloat("hum_soil_target", setpoints.hum_soil_target);
        Serial.printf("[Shadow] hum_soil_target = %.1f\n", setpoints.hum_soil_target);
    }
    if (!desired["led_on"].isNull()) {
        setpoints.led_on = desired["led_on"].as<bool>();
        prefs.putBool("led_on", setpoints.led_on);
        Serial.printf("[Shadow] led_on = %d\n", setpoints.led_on);
    }
    if (!desired["luz_desde"].isNull()) {
        const char* v = desired["luz_desde"] | DEFAULT_LUZ_DESDE;
        strlcpy(setpoints.luz_desde, v, sizeof(setpoints.luz_desde));
        prefs.putString("luz_desde", setpoints.luz_desde);
        Serial.printf("[Shadow] luz_desde = %s\n", setpoints.luz_desde);
    }
    if (!desired["luz_hasta"].isNull()) {
        const char* v = desired["luz_hasta"] | DEFAULT_LUZ_HASTA;
        strlcpy(setpoints.luz_hasta, v, sizeof(setpoints.luz_hasta));
        prefs.putString("luz_hasta", setpoints.luz_hasta);
        Serial.printf("[Shadow] luz_hasta = %s\n", setpoints.luz_hasta);
    }
    if (!desired["system_enabled"].isNull()) {
        setpoints.system_enabled = desired["system_enabled"].as<bool>();
        prefs.putBool("system_enabled", setpoints.system_enabled);
        Serial.printf("[Shadow] system_enabled = %d\n", setpoints.system_enabled);
    }

    prefs.end();

    // ACK al shadow: publicar reported con los mismos valores
    JsonDocument ack;
    JsonObject reported = ack["state"]["reported"].to<JsonObject>();
    if (!desired["temp_target"].isNull())     reported["temp_target"]     = setpoints.temp_target;
    if (!desired["hum_air_target"].isNull())  reported["hum_air_target"]  = setpoints.hum_air_target;
    if (!desired["hum_soil_target"].isNull()) reported["hum_soil_target"] = setpoints.hum_soil_target;
    if (!desired["led_on"].isNull())          reported["led_on"]          = setpoints.led_on;
    if (!desired["luz_desde"].isNull())       reported["luz_desde"]       = setpoints.luz_desde;
    if (!desired["luz_hasta"].isNull())       reported["luz_hasta"]       = setpoints.luz_hasta;
    if (!desired["system_enabled"].isNull())  reported["system_enabled"]  = setpoints.system_enabled;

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
    JsonDocument doc;
    doc["thingName"]      = THING_NAME;
    doc["timestamp"]      = (long)time(nullptr);
    doc["temp"]           = data.temp;
    doc["hum_air"]        = data.hum_air;
    doc["hum_soil"]       = data.hum_soil;
    doc["air_ppm"]        = data.air_ppm;
    doc["peltier_state"]  = g_peltier_state;
    doc["pump"]           = g_pump_on;
    doc["humidifier"]     = g_humidifier_on;
    doc["fan1"]           = g_fan1_on;
    doc["fan2"]           = g_fan2_on;
    doc["led_on"]         = sp.led_on;
    doc["system_enabled"] = sp.system_enabled;

    char buf[512];
    size_t n = serializeJson(doc, buf, sizeof(buf));
    bool ok  = mqttClient.publish(TOPIC_READINGS, buf, n);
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
