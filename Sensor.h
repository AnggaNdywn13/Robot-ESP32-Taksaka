// Persiapan dan pembacaan sensor suhu MLX90614 serta LED suhu
#pragma once

#include "Konfigurasi.h"

inline void mulaiLED() {
  pinMode(PIN_LED_SUHU, OUTPUT);
  digitalWrite(PIN_LED_SUHU, LOW);
  ledSuhuAktif = false;
}

inline void perbaruiLEDsuhu() {
  if (!sensorSiap) {
    ledSuhuAktif = false;
    digitalWrite(PIN_LED_SUHU, LOW);
    return;
  }

  if (suhuObjekTerakhir >= SUHU_NYALA_LED) {
    ledSuhuAktif = true;
  } else if (suhuObjekTerakhir <= SUHU_MATI_LED) {
    ledSuhuAktif = false;
  }

  digitalWrite(PIN_LED_SUHU, ledSuhuAktif ? HIGH : LOW);
}

inline void mulaiSensor() {
  mlxSiap = mlx.begin(0x5A, &Wire);
  Serial.println(mlxSiap ? "MLX90614 BERHASIL" : "MLX90614 GAGAL");
}

inline bool bacaSensor() {
  static int gagalBeruntun = 0;

  if (!mlxSiap) {
    mlxSiap = mlx.begin(0x5A, &Wire);
    if (!mlxSiap) {
      sensorSiap = false;
      return false;
    }
  }

  float suhuObjek = mlx.readObjectTempC();
  float suhuSekitar = mlx.readAmbientTempC();

  bool tidakWajar = isnan(suhuObjek) || isnan(suhuSekitar) ||
                    suhuObjek < -70.0f || suhuObjek > 380.0f ||
                    suhuSekitar < -40.0f || suhuSekitar > 125.0f;

  if (tidakWajar) {
    gagalBeruntun++;
    Serial.println("Gagal membaca MLX90614! (" +
                   String(gagalBeruntun) + "x berturut-turut)");
    sensorSiap = false;

    if (gagalBeruntun >= 5) {
      mlxSiap = false;
      gagalBeruntun = 0;
    }
    return false;
  }

  gagalBeruntun = 0;
  suhuObjekTerakhir = suhuObjek;
  suhuSekitarTerakhir = suhuSekitar;
  sensorSiap = true;

  Serial.print("Suhu objek: ");
  Serial.print(suhuObjekTerakhir, 2);
  Serial.print(" C | Suhu sekitar: ");
  Serial.print(suhuSekitarTerakhir, 2);
  Serial.println(" C");
  return true;
}