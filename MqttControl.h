// WiFiManager + MQTT Broker + Key Auth + Failsafe Reset (Zero Ghost Command on Reconnect)
#pragma once

#include <cstring>
#include <WiFi.h>
#include <WiFiManager.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "Konfigurasi.h"

#ifndef FAILSAFE_TIMEOUT_MS
  #define FAILSAFE_TIMEOUT_MS 1800UL
#endif

extern portMUX_TYPE _muxRobot;
extern volatile int cmdGerak;
extern volatile int cmdServo;
extern volatile int cmdCapit;
extern volatile int targetPwm;
extern volatile int langkahServoAktif;
extern volatile unsigned long lastCmdMs;
extern volatile bool failsafeAktif;

static const char* MQTT_BROKER = "broker.emqx.io";
static const uint16_t MQTT_PORT = 1883;
static const char* TOPIC_CMD = "TOPIC_CMD"; // Misal: taksaka/u1-k9p4/cmd
static const char* TOPIC_TELEMETRY = "NAMA_TOPIC"; // Misal: taksaka/u1-k9p4/telemetry
static const char* MQTT_CMD_KEY = "KEY_RAHASIA"; // Ganti dengan kunci rahasia yang kamu mau

inline WiFiClient _mqttNetClient;
inline PubSubClient _mqttClient(_mqttNetClient);
inline WiFiManager _wifiManager;
inline unsigned long _lastMqttTryMs = 0;

inline void picuFailsafeKontrol() {
  portENTER_CRITICAL(&_muxRobot);
  cmdGerak = 0;
  cmdServo = 0;
  cmdCapit = 0;
  failsafeAktif = true;
  portEXIT_CRITICAL(&_muxRobot);
}

inline void resetPerintahSaatReconnect() {
  portENTER_CRITICAL(&_muxRobot);
  cmdGerak = 0;
  cmdServo = 0;
  cmdCapit = 0;
  lastCmdMs = millis();
  failsafeAktif = false;
  portEXIT_CRITICAL(&_muxRobot);
}

inline int parseGerak(const char* val) {
  if (!val) return 0;
  if (strcmp(val, "maju") == 0 || strcmp(val, "1") == 0) return 1;
  if (strcmp(val, "mundur") == 0 || strcmp(val, "2") == 0) return 2;
  if (strcmp(val, "kiri") == 0 || strcmp(val, "3") == 0) return 3;
  if (strcmp(val, "kanan") == 0 || strcmp(val, "4") == 0) return 4;
  return 0;
}

inline int parseServo(const char* val) {
  if (!val) return 0;
  if (strcmp(val, "naik") == 0 || strcmp(val, "1") == 0) return 1;
  if (strcmp(val, "turun") == 0 || strcmp(val, "2") == 0) return 2;
  return 0;
}

inline int parseCapit(const char* val) {
  if (!val) return 0;
  if (strcmp(val, "buka") == 0 || strcmp(val, "1") == 0) return 1;
  if (strcmp(val, "tutup") == 0 || strcmp(val, "2") == 0) return 2;
  return 0;
}

inline bool kirimTelemetriKeMQTT(bool sdAktif, bool rtcAktif, const String& tanggal, const String& waktu,
                                 float suhuObj, float suhuAmb, const String& namaLog, bool ledAktif = false) {
  if (WiFi.status() != WL_CONNECTED || !_mqttClient.connected()) {
    return false;
  }

  StaticJsonDocument<256> doc;
  doc["ip"] = WiFi.localIP().toString();
  doc["date"] = tanggal;
  doc["time"] = waktu;
  doc["obj"] = round(suhuObj * 100.0f) / 100.0f;
  doc["amb"] = round(suhuAmb * 100.0f) / 100.0f;
  doc["sd"] = sdAktif ? 1 : 0;
  doc["rtc"] = rtcAktif ? 1 : 0;
  doc["led"] = ledAktif ? 1 : 0;
  doc["log"] = namaLog;

  char buf[256];
  size_t len = serializeJson(doc, buf);
  return _mqttClient.publish(TOPIC_TELEMETRY, buf, len);
}

inline void onMqttPesanMasuk(char* topic, byte* payload, unsigned int length) {
  if (strcmp(topic, TOPIC_CMD) != 0) return;

  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, payload, length)) return;

  const char* incomingKey = doc["key"] | "";
  if (strcmp(incomingKey, MQTT_CMD_KEY) != 0) {
    Serial.println("[MQTT] Perintah ditolak: key tidak valid");
    return;
  }

  const char* action = doc["action"] | "";
  if (strcmp(action, "wifi_setup") == 0) {
    picuFailsafeKontrol();
    mintaGantiWiFi = true;
    Serial.println("[MQTT] Perintah ganti hotspot diterima -> masuk portal setup");
    return;
  }

  int g = parseGerak(doc["dir"] | "stop");
  int s = parseServo(doc["arm"] | "netral");
  int c = parseCapit(doc["arm"] | "netral");
  if (doc.containsKey("capit")) {
    c = parseCapit(doc["capit"] | "netral");
  }
  int pwm = constrain((int)(doc["pwm"] | 200), 0, 255);
  int step = constrain((int)(doc["step"] | 2), 1, 15);

  portENTER_CRITICAL(&_muxRobot);
  cmdGerak = g;
  cmdServo = s;
  cmdCapit = c;
  targetPwm = pwm;
  langkahServoAktif = step;
  lastCmdMs = millis();
  failsafeAktif = false;
  portEXIT_CRITICAL(&_muxRobot);
}

inline void mulaiWiFiManager(const char* apName = WIFIMANAGER_AP_NAME,
                             const char* apPass = WIFIMANAGER_AP_PASS) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  _wifiManager.setConfigPortalTimeout(180);

  bool tersambung = (apPass && strlen(apPass) >= 8)
                      ? _wifiManager.autoConnect(apName, apPass)
                      : _wifiManager.autoConnect(apName);

  if (!tersambung) {
    ESP.restart();
  }

  WiFi.setSleep(false);
  wifiSiap = (WiFi.status() == WL_CONNECTED);
  Serial.println("WiFi terhubung! IP: " + WiFi.localIP().toString());
}

inline bool jalankanPortalGantiWiFi(const char* apName = WIFIMANAGER_AP_NAME,
                                    const char* apPass = WIFIMANAGER_AP_PASS) {
  mintaGantiWiFi = false;
  picuFailsafeKontrol();

  if (_mqttClient.connected()) {
    _mqttClient.disconnect();
  }

  WiFi.disconnect(false);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  _wifiManager.setConfigPortalTimeout(180);

  Serial.printf("[WIFI] Membuka portal setup paksa: %s\n", apName);
  bool tersambung = (apPass && strlen(apPass) >= 8)
                      ? _wifiManager.startConfigPortal(apName, apPass)
                      : _wifiManager.startConfigPortal(apName);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  if (tersambung && WiFi.status() == WL_CONNECTED) {
    wifiSiap = true;
    _lastMqttTryMs = 0;
    Serial.println("WiFi hotspot baru terhubung! IP: " + WiFi.localIP().toString());
    return true;
  }

  wifiSiap = (WiFi.status() == WL_CONNECTED);
  Serial.println("[WIFI] Portal setup selesai/timeout tanpa koneksi baru.");
  return false;
}

inline void mulaiMQTT() {
  _mqttNetClient.setNoDelay(true);
  _mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  _mqttClient.setKeepAlive(10);
  _mqttClient.setSocketTimeout(1);
  _mqttClient.setCallback(onMqttPesanMasuk);
  resetPerintahSaatReconnect();
}

inline void periksaKoneksiMQTT() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiSiap = false;
    if (!failsafeAktif) {
      picuFailsafeKontrol();
    }
    return;
  }
  wifiSiap = true;

  if (!_mqttClient.connected()) {
    if (!failsafeAktif) {
      picuFailsafeKontrol();
    }
    unsigned long now = millis();
    if (now - _lastMqttTryMs >= 1500UL) {
      _lastMqttTryMs = now;
      String clientId = "taksaka-esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
      if (_mqttClient.connect(clientId.c_str())) {
        _mqttNetClient.setNoDelay(true);
        resetPerintahSaatReconnect();
        _mqttClient.subscribe(TOPIC_CMD, 0);
        Serial.println("[MQTT] Terhubung & perintah di-reset netral | IP: " + WiFi.localIP().toString());
        kirimTelemetriKeMQTT(
            sdSiap, rtcSiap, tanggalTerakhir, waktuTerakhir,
            suhuObjekTerakhir, suhuSekitarTerakhir, namaBerkasAktif, ledSuhuAktif);
      }
    }
    return;
  }

  _mqttClient.loop();
}
