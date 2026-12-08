#pragma once

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

static const char* DOSEN_FIREBASE_URL =
  "https://garudaoperationiot-default-rtdb.asia-southeast1.firebasedatabase.app/missions/team03.json";

static const float BATAS_SUHU_HOTSPOT_C = 45.0f;
static const unsigned long JEDA_KIRIM_HOTSPOT_MS = 2000UL;

inline unsigned long _lastKirimHotspotDosenMs = 0;
inline bool _statusHotspotTerakhir = false;

inline bool kirimPatchHotspotDosen(bool aktif) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[DOSEN-FB] WiFi belum terhubung, lewati kirim hotspot");
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(3000);
  http.begin(client, DOSEN_FIREBASE_URL);
  http.addHeader("Content-Type", "application/json");

  String payload = aktif ? "{\"hotspot\":true}" : "{\"hotspot\":false}";
  int httpResponseCode = http.PATCH(payload);

  bool ok = false;
  if (httpResponseCode > 0) {
    Serial.printf("[DOSEN-FB] HTTP %d (%s)\n", httpResponseCode, payload.c_str());
    ok = (httpResponseCode >= 200 && httpResponseCode < 300);
  } else {
    Serial.printf("[DOSEN-FB] Gagal kirim: %s (%d)\n",
                  http.errorToString(httpResponseCode).c_str(), httpResponseCode);
  }

  http.end();
  return ok;
}

inline void prosesHotspotDosen(float suhuObjek, bool sensorValid) {
  if (!sensorValid) return;

  bool kondisiHotspot = (suhuObjek >= BATAS_SUHU_HOTSPOT_C);
  unsigned long sekarang = millis();

  if (kondisiHotspot) {
    if (!_statusHotspotTerakhir || (sekarang - _lastKirimHotspotDosenMs >= JEDA_KIRIM_HOTSPOT_MS)) {
      _lastKirimHotspotDosenMs = sekarang;
      if (kirimPatchHotspotDosen(true)) {
        _statusHotspotTerakhir = true;
      }
    }
  } else {
    if (_statusHotspotTerakhir && (sekarang - _lastKirimHotspotDosenMs >= 2000UL)) {
      _lastKirimHotspotDosenMs = sekarang;
      if (kirimPatchHotspotDosen(false)) {
        _statusHotspotTerakhir = false;
      }
    }
  }
}