// Modul microSD: mulai, buat berkas, periksa, simpan data
#pragma once

#include "Konfigurasi.h"

inline void mulaiSD() {
  SPI.begin(18, 19, 23, SD_CS);

  if (SD.begin(SD_CS, SPI)) {
    sdSiap = true;
    Serial.println("SD CARD BERHASIL");
  } else {
    sdSiap = false;
    Serial.println("SD CARD GAGAL");
  }
}

inline void buatBerkasBaru() {
  if (!sdSiap) {
    Serial.println("SD card tidak siap!");
    return;
  }

  String namaBaru;
  int urutan = 1;

  do {
    namaBaru = "/log" + String(urutan) + ".csv";
    urutan++;
  } while (SD.exists(namaBaru.c_str()));

  File berkas = SD.open(namaBaru.c_str(), FILE_WRITE);

  if (berkas) {
    berkas.println("No,Tanggal,Waktu,Suhu_Objek_C,Suhu_Sekitar_C,Status_kirim");
    berkas.close();
    namaBerkasAktif = namaBaru;
    nomorData = 0;

    Serial.println("BERKAS SD CARD BERHASIL DIBUAT");
    Serial.println("Berkas aktif: " + namaBerkasAktif);
  } else {
    Serial.println("Gagal membuat berkas SD!");
    sdSiap = false;
  }
}

inline bool periksaMicroSD() {
  if (!sdSiap) {
    if (!SD.begin(SD_CS, SPI)) {
      Serial.println("MICROSD TIDAK TERDETEKSI");
      return false;
    }
    sdSiap = true;
    Serial.println("MICROSD TERDETEKSI KEMBALI");
  }

  if (namaBerkasAktif.length() == 0) {
    return false;
  }

  File berkasUji = SD.open(namaBerkasAktif.c_str(), FILE_APPEND);
  if (berkasUji) {
    berkasUji.close();
    return true;
  }

  Serial.println("Pemeriksaan berkas MicroSD gagal!");
  sdSiap = false;
  return false;
}

inline void simpanData(const char* tanggal, const char* waktu,
                       float suhuObjek, float suhuSekitar,
                       const char* statusUbidots) {
  if (!sdSiap || namaBerkasAktif.length() == 0) {
    Serial.println("MicroSD tidak siap menyimpan data!");
    return;
  }

  File berkas = SD.open(namaBerkasAktif.c_str(), FILE_APPEND);

  if (berkas) {
    unsigned long nomorBaru = nomorData + 1;

    berkas.print(nomorBaru);
    berkas.print(",");
    berkas.print(tanggal);
    berkas.print(",");
    berkas.print(waktu);
    berkas.print(",");
    berkas.print(suhuObjek, 2);
    berkas.print(",");
    berkas.print(suhuSekitar, 2);
    berkas.print(",");
    berkas.println(statusUbidots);
    berkas.flush();
    berkas.close();

    nomorData = nomorBaru;

    Serial.println("DATA DISIMPAN KE MICROSD");
    Serial.println("Berkas: " + namaBerkasAktif);
    Serial.println("Nomor data: " + String(nomorData));
  } else {
    Serial.println("Gagal membuka berkas MicroSD!");
    sdSiap = false;
  }
}