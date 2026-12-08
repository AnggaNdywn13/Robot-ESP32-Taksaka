// Akses, lihat, dan kelola semua file log microSD lewat port 8080 (dipanggil otomatis oleh tombol File di gamepad).
#pragma once

#include "Konfigurasi.h"
#include <WebServer.h>
#include <ArduinoJson.h>
#include <vector>

inline WebServer serverLogSD(8080);

inline void setCorsHeader() {
  serverLogSD.sendHeader("Access-Control-Allow-Origin", "*");
  serverLogSD.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  serverLogSD.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

inline String bersihkanNamaFileSD(String nama) {
  nama.trim();
  if (!nama.startsWith("/")) {
    nama = "/" + nama;
  }
  return nama;
}

inline void tanganiDaftarJson() {
  setCorsHeader();
  if (!sdSiap) {
    serverLogSD.send(503, "application/json; charset=utf-8", "{\"error\":\"MicroSD belum siap.\"}");
    return;
  }

  File root = SD.open("/");
  if (!root || !root.isDirectory()) {
    serverLogSD.send(500, "application/json; charset=utf-8", "{\"error\":\"Gagal membuka direktori SD.\"}");
    return;
  }

  DynamicJsonDocument doc(4096);
  doc["active"] = namaBerkasAktif;
  JsonArray arr = doc.createNestedArray("files");

  File berkas = root.openNextFile();
  while (berkas) {
    if (!berkas.isDirectory()) {
      String nama = String(berkas.name());
      if (!nama.startsWith("/")) nama = "/" + nama;
      if (nama.endsWith(".csv") || nama.endsWith(".CSV")) {
        JsonObject item = arr.createNestedObject();
        item["name"] = nama;
        item["size"] = (uint32_t)berkas.size();
      }
    }
    berkas = root.openNextFile();
  }

  String out;
  serializeJson(doc, out);
  serverLogSD.send(200, "application/json; charset=utf-8", out);
}

inline void tanganiLihatLog() {
  setCorsHeader();
  if (!sdSiap) {
    serverLogSD.send(503, "text/plain; charset=utf-8", "MicroSD belum siap.");
    return;
  }
  if (!serverLogSD.hasArg("file")) {
    serverLogSD.send(400, "text/plain; charset=utf-8", "Parameter 'file' wajib ada.");
    return;
  }

  String path = bersihkanNamaFileSD(serverLogSD.arg("file"));
  File f = SD.open(path, FILE_READ);
  if (!f || f.isDirectory()) {
    serverLogSD.send(404, "text/plain; charset=utf-8", "Berkas tidak ditemukan: " + path);
    return;
  }

  serverLogSD.setContentLength(f.size());
  serverLogSD.send(200, "text/plain; charset=utf-8", "");
  while (f.available()) {
    uint8_t buf[256];
    size_t n = f.read(buf, sizeof(buf));
    serverLogSD.sendContent((const char *)buf, n);
  }
  f.close();
}

inline void tanganiHapusLog() {
  setCorsHeader();
  if (!sdSiap) {
    serverLogSD.send(503, "text/plain; charset=utf-8", "MicroSD belum siap.");
    return;
  }

  std::vector<String> targets;
  int totalArgs = serverLogSD.args();
  for (int i = 0; i < totalArgs; i++) {
    if (serverLogSD.argName(i) == "file") {
      String p = bersihkanNamaFileSD(serverLogSD.arg(i));
      if (p.length() > 1) {
        bool sudahAda = false;
        for (const String &existing : targets) {
          if (existing == p) {
            sudahAda = true;
            break;
          }
        }
        if (!sudahAda) {
          targets.push_back(p);
        }
      }
    }
  }

  if (targets.empty()) {
    serverLogSD.send(400, "text/plain; charset=utf-8", "Minimal satu parameter 'file' wajib ada.");
    return;
  }

  int dihapus = 0;
  int gagal = 0;
  String logHasil = "";

  for (const String &path : targets) {
    if (!SD.exists(path.c_str())) {
      gagal++;
      logHasil += "- Tidak ditemukan: " + path + "\n";
      continue;
    }
    if (SD.remove(path.c_str())) {
      dihapus++;
      logHasil += "- Terhapus: " + path + "\n";
      if (namaBerkasAktif == path) {
        namaBerkasAktif = "";
        nomorData = 0;
      }
    } else {
      gagal++;
      logHasil += "- Gagal hapus: " + path + "\n";
    }
  }

  int statusCode = (dihapus > 0) ? 200 : 500;
  String ringkasan = "Selesai: " + String(dihapus) + " terhapus, " + String(gagal) + " gagal.\n" + logHasil;
  serverLogSD.send(statusCode, "text/plain; charset=utf-8", ringkasan);
}

inline void mulaiWebLogSD() {
  serverLogSD.on("/daftar", tanganiDaftarJson);
  serverLogSD.on("/lihat", tanganiLihatLog);
  serverLogSD.on("/hapus", HTTP_ANY, tanganiHapusLog);
  serverLogSD.onNotFound([]() {
    setCorsHeader();
    if (serverLogSD.method() == HTTP_OPTIONS) {
      serverLogSD.send(204);
      return;
    }
    serverLogSD.send(404, "text/plain; charset=utf-8", "Tidak ditemukan.");
  });
  serverLogSD.begin();
  Serial.println("[LOG_WEB] Aktif di port 8080");
}

inline void prosesWebLogSD() {
  if (WiFi.status() == WL_CONNECTED) {
    serverLogSD.handleClient();
  }
}