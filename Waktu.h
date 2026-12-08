// RTC DS3231 pada bus I2C_RTC 
#pragma once

#include "Konfigurasi.h"

inline void mulaiRTC() {
  if (rtc.begin(&I2C_RTC)) {
    rtcSiap = true;
    Serial.println("RTC BERHASIL");

#if ATUR_PAKSA_RTC
    rtc.adjust(DateTime(2026, 12, 03, 20, 57, 0));
    rtcWaktuMungkinSalah = false;
    Serial.println("RTC diatur paksa dari waktu kompilasi");
#else
    if (rtc.lostPower()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      rtcWaktuMungkinSalah = true;
      Serial.println("RTC kehilangan daya, diatur dari waktu kompilasi");
    }
#endif
  } else {
    rtcSiap = false;
    Serial.println("RTC GAGAL");
  }
}

inline bool perbaruiWaktu(DateTime &sekarang) {
  static unsigned long cobaTerakhir = 0;

  if (!rtcSiap && (millis() - cobaTerakhir >= 5000)) {
    cobaTerakhir = millis();
    rtcSiap = rtc.begin(&I2C_RTC);
    if (rtcSiap) {
      Serial.println("RTC TERDETEKSI KEMBALI");
      if (rtc.lostPower()) {
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
        rtcWaktuMungkinSalah = true;
      }
    }
  }

  if (!rtcSiap) {
    strcpy(tanggalTerakhir, "RTC_ERROR");
    strcpy(waktuTerakhir, "--:--:--");
    return false;
  }

  sekarang = rtc.now();

  if (sekarang.year() < 2024 || sekarang.year() > 2100) {
    Serial.println("Pembacaan RTC tidak masuk akal, mencoba lagi...");
    rtcSiap = false;
    strcpy(tanggalTerakhir, "RTC_ERROR");
    strcpy(waktuTerakhir, "--:--:--");
    return false;
  }

  snprintf(tanggalTerakhir, sizeof(tanggalTerakhir), "%04d-%02d-%02d",
           sekarang.year(), sekarang.month(), sekarang.day());
  snprintf(waktuTerakhir, sizeof(waktuTerakhir), "%02d:%02d:%02d",
           sekarang.hour(), sekarang.minute(), sekarang.second());
  return true;
}