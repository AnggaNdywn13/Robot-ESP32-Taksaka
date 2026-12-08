#include "Konfigurasi.h"
#include "Sensor.h"
#include "Waktu.h"
#include "PenyimpananSD.h"
#include "MqttControl.h"
#include "Robotkarier.h"
#include "HotspotDosen.h"
#include "LogWeb.h"

static unsigned long milisTelemetriMQTT = 0;
static unsigned long milisStatusMQTT = 0;

void tugasSensorDanRTC() {
  if (!bacaSensor()) {
    perbaruiLEDsuhu();
    return;
  }

  perbaruiLEDsuhu();

  DateTime sekarang;
  perbaruiWaktu(sekarang);
}

void tugasKirimDanSimpan() {
  bool microSDAktif = periksaMicroSD();

  if (!microSDAktif && sdSiap && namaBerkasAktif.length() == 0) {
    buatBerkasBaru();
    microSDAktif = sdSiap && namaBerkasAktif.length() > 0;
  }

  Serial.println();
  Serial.println("===== PENCATATAN DATA =====");

  bool online = kirimTelemetriKeMQTT(
      microSDAktif, rtcSiap, tanggalTerakhir, waktuTerakhir,
      suhuObjekTerakhir, suhuSekitarTerakhir, namaBerkasAktif, ledSuhuAktif);

  if (sensorSiap && microSDAktif) {
    const char* statusKirim =
        online ? "Terkirim ke Server" : "Belum terkirim - offline";

    simpanData(tanggalTerakhir, waktuTerakhir,
               suhuObjekTerakhir, suhuSekitarTerakhir, statusKirim);
  } else if (!sensorSiap) {
    Serial.println("Data sensor dilewati karena sensor belum valid");
  } else {
    Serial.println("Data tidak disimpan karena MicroSD tidak siap");
  }

  if (rtcWaktuMungkinSalah) {
    Serial.println("PERINGATAN: waktu RTC diatur dari waktu kompilasi, mungkin tidak akurat");
  }

  Serial.println("Status MicroSD: " + String(microSDAktif ? 1 : 0));
  Serial.println("Status RTC: " + String(rtcSiap ? 1 : 0));
  Serial.println("Status LED Suhu: " + String(ledSuhuAktif ? "NYALA" : "MATI"));
  Serial.println("===========================");
}

void periksaFailsafe() {
  bool adaAksiAktif = false;
  unsigned long selisihCmd = 0;

  portENTER_CRITICAL(&_muxRobot);
  adaAksiAktif = (cmdGerak != 0 || cmdServo != 0 || cmdCapit != 0);
  selisihCmd = millis() - lastCmdMs;
  portEXIT_CRITICAL(&_muxRobot);

  if (adaAksiAktif && selisihCmd > FAILSAFE_TIMEOUT_MS) {
    picuFailsafeKontrol();
    Serial.println("[FAILSAFE] Perintah habis waktu / tidak diperbarui -> aktuator netral");
  }
}

void setup() {
  Serial.begin(115200);

  mulaiLED();

  Wire.begin(SDA_MLX, SCL_MLX);
  Wire.setClock(100000);

  I2C_RTC.begin(SDA_RTC, SCL_RTC);
  I2C_RTC.setClock(100000);

  mulaiWiFiManager();
  mulaiMQTT();
  mulaiRobot();
  mulaiSensor();
  mulaiRTC();
  mulaiSD();
  mulaiWebLogSD();

  if (sdSiap) {
    buatBerkasBaru();
  }

  milisSensorSebelumnya = millis() - INTERVAL_SENSOR;
  milisKirimSebelumnya = millis();

  Serial.println("SISTEM SIAP (WIFIMANAGER + MQTT BROKER + HOTSPOT DOSEN + FAILSAFE + RTC/SD)");
  Serial.println("Berkas aktif: " + namaBerkasAktif);
}

void loop() {
  unsigned long sekarangMs = millis();

  if (mintaGantiWiFi) {
    if (jalankanPortalGantiWiFi()) {
      periksaKoneksiMQTT();
      kirimTelemetriKeMQTT(
          sdSiap, rtcSiap, tanggalTerakhir, waktuTerakhir,
          suhuObjekTerakhir, suhuSekitarTerakhir, namaBerkasAktif, ledSuhuAktif);
    }
    sekarangMs = millis();
  }

  periksaKoneksiMQTT();
  prosesWebLogSD();
  periksaFailsafe();

  if (sekarangMs - milisSensorSebelumnya >= INTERVAL_SENSOR) {
    milisSensorSebelumnya = sekarangMs;
    tugasSensorDanRTC();
  }

  periksaKoneksiMQTT();

  if (sekarangMs - milisKirimSebelumnya >= INTERVAL_KIRIM) {
    milisKirimSebelumnya = sekarangMs;
    tugasKirimDanSimpan();
    milisTelemetriMQTT = sekarangMs;
  } else if (sekarangMs - milisTelemetriMQTT >= TELEMETRY_INTERVAL_MS) {
    milisTelemetriMQTT = sekarangMs;
    kirimTelemetriKeMQTT(
        sdSiap, rtcSiap, tanggalTerakhir, waktuTerakhir,
        suhuObjekTerakhir, suhuSekitarTerakhir, namaBerkasAktif, ledSuhuAktif);
  }

  periksaKoneksiMQTT();
  prosesHotspotDosen(suhuObjekTerakhir, sensorSiap);

  if (sekarangMs - milisStatusMQTT >= 5000UL) {
    milisStatusMQTT = sekarangMs;
    Serial.printf("[STATUS] STA IP: %s | Failsafe: %s | Free Heap: %u\n",
                  (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString().c_str() : "OFFLINE",
                  failsafeAktif ? "AKTIF" : "AMAN",
                  (unsigned int)ESP.getFreeHeap());
  }

  delay(2);
}