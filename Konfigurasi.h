#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include <Adafruit_MLX90614.h>

#define PATH_KONTROL          "/robot/kontrol"
#define PATH_TELEMETRI        "/robot/telemetri"

// WIFIMANAGER (PORTAL KONFIGURASI) 
#define WIFIMANAGER_AP_NAME   "NAMA_WIFIMANAGER"
#define WIFIMANAGER_AP_PASS   "PASS_WIFIMANAGER"

#define SD_CS 5

#define SDA_MLX 4
#define SCL_MLX 32
#define SDA_RTC 21
#define SCL_RTC 22

#define PIN_LED_SUHU   15
#define SUHU_NYALA_LED 50.0f
#define SUHU_MATI_LED  49.0f

#define IN1 26
#define IN2 27
#define IN3 14
#define IN4 13
#define ENA 25
#define ENB 33

#define PIN_SERVO_NAIK  16
#define PIN_SERVO_CAPIT 17

#define SUDUT_NAIK_MIN    0
#define SUDUT_NAIK_MAX    180
#define SUDUT_CAPIT_BUKA  55
#define SUDUT_CAPIT_TUTUP 120
#define LANGKAH_SERVO_DEF 2
#define DURASI_MIN_MS     80
#define KICK_MS           45
#define PWM_TAP_MIN       110
#define PWM_TAP_BELOK_MIN 100

// FAILSAFE & POLLING 
#define FAILSAFE_TIMEOUT_MS   1800UL
#define FAILSAFE_WS_MS        FAILSAFE_TIMEOUT_MS
#define POLL_KONTROL_MS       250UL
#define TELEMETRY_INTERVAL_MS 2000UL

// INTERVAL & WAKTU 
#define INTERVAL_SENSOR             2000UL
#define INTERVAL_KIRIM              15000UL
#define INTERVAL_SAMBUNG_ULANG_WIFI 10000UL

#define ATUR_PAKSA_RTC              0
const long SELISIH_WIB = 7 * 3600;
#define PAKAI_STEMPEL_WAKTU_SINKRON 0

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define PWM_A ENA
  #define PWM_B ENB
  #define PWM_SETUP() do { ledcAttach(ENA, 1000, 8); ledcAttach(ENB, 1000, 8); } while (0)
#else
  #define PWM_A 4
  #define PWM_B 5
  #define PWM_SETUP() do { ledcSetup(PWM_A, 1000, 8); ledcAttachPin(ENA, PWM_A); \
                           ledcSetup(PWM_B, 1000, 8); ledcAttachPin(ENB, PWM_B); } while (0)
#endif

//  OBJEK MODUL
inline TwoWire I2C_RTC = TwoWire(1);
inline Adafruit_MLX90614 mlx = Adafruit_MLX90614();
inline RTC_DS3231 rtc;
inline Servo servoNaik, servoCapit;

// STATUS SISTEM 
inline bool rtcSiap = false;
inline bool rtcWaktuMungkinSalah = false;
inline bool mlxSiap = false;
inline bool sdSiap = false;
inline bool wifiSiap = false;
inline bool pernahOnline = false;
inline bool pernahPutus = false;
inline bool sensorSiap = false;
inline bool ledSuhuAktif = false;
inline volatile bool mintaGantiWiFi = false;

inline String namaBerkasAktif = "";
inline unsigned long nomorData = 0;

inline unsigned long milisSensorSebelumnya = 0;
inline unsigned long milisKirimSebelumnya = 0;
inline unsigned long milisSambungUlangWifi = 0;

inline float suhuObjekTerakhir = 0.0f;
inline float suhuSekitarTerakhir = 0.0f;
inline char tanggalTerakhir[11] = "";
inline char waktuTerakhir[9] = "";

// STATUS KONTROL & ROBOT 
inline portMUX_TYPE _muxRobot = portMUX_INITIALIZER_UNLOCKED;

inline volatile int cmdGerak = 0;
inline volatile int cmdServo = 0;
inline volatile int cmdCapit = 0;
inline volatile int targetPwm = 200;
inline volatile int langkahServoAktif = LANGKAH_SERVO_DEF;
inline volatile unsigned long lastCmdMs = 0;
inline volatile bool failsafeAktif = false;
