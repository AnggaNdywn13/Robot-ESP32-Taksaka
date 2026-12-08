// Eksekusi motor DC PWM, servo angkat & capit, serta failsafe kontrol.
#pragma once

#include "Konfigurasi.h"
#include "MqttControl.h"

#ifndef DURASI_MIN_MS
  #define DURASI_MIN_MS 80UL
#endif

#ifndef KICK_MS
  #define KICK_MS 45UL
#endif

#ifndef PWM_TAP_MIN
  #define PWM_TAP_MIN 110
#endif

#ifndef PWM_TAP_BELOK_MIN
  #define PWM_TAP_BELOK_MIN 100
#endif

#ifndef FAILSAFE_WS_MS
  #ifdef FAILSAFE_TIMEOUT_MS
    #define FAILSAFE_WS_MS FAILSAFE_TIMEOUT_MS
  #else
    #define FAILSAFE_WS_MS 1800UL
  #endif
#endif

inline int kecepatan = 200;
inline int kecepatanBelok = 150;
inline int kecNow = 200;
inline int kecBelokNow = 170;

inline int sudutNaik = 55;
inline int sudutCapit = SUDUT_CAPIT_BUKA;

inline void aturKecepatanMotor(int kanan, int kiri) {
  kanan = constrain(kanan, 0, 255);
  kiri  = constrain(kiri, 0, 255);
  ledcWrite(PWM_A, kanan);
  ledcWrite(PWM_B, kiri);
}

inline void berhentiMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  aturKecepatanMotor(0, 0);
}

inline void majuMotor() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  aturKecepatanMotor(kecNow, kecNow);
}

inline void mundurMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  aturKecepatanMotor(kecNow, kecNow);
}

inline void kiriMotor() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  aturKecepatanMotor(kecBelokNow, kecBelokNow);
}

inline void kananMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  aturKecepatanMotor(kecBelokNow, kecBelokNow);
}

inline void jalankanRobotLoop() {
  int gCmd, sCmd, cCmd, pwmCmd, stepCmd;
  unsigned long lastCmd;
  bool fsAktif;

  portENTER_CRITICAL(&_muxRobot);
  gCmd = cmdGerak;
  sCmd = cmdServo;
  cCmd = cmdCapit;
  pwmCmd = targetPwm;
  stepCmd = langkahServoAktif;
  lastCmd = lastCmdMs;
  fsAktif = failsafeAktif;
  portEXIT_CRITICAL(&_muxRobot);

  unsigned long sekarang = millis();

  if (!fsAktif && (sekarang - lastCmd > FAILSAFE_WS_MS)) {
    picuFailsafeKontrol();
    gCmd = 0;
    sCmd = 0;
    cCmd = 0;
    fsAktif = true;
    Serial.println("[FAILSAFE] Timeout kontrol MQTT -> motor & aktuator dihentikan");
  }

  kecepatan = pwmCmd;
  kecepatanBelok = constrain((int)(kecepatan * 0.75f), 0, 255);

  static int gAktif = 0;
  static unsigned long mulaiGerak = 0;
  static bool sedangTapSingkat = false;

  if (gCmd != 0) {
    if (gCmd != gAktif) {
      gAktif = gCmd;
      mulaiGerak = sekarang;
      sedangTapSingkat = false;
    }
  } else {
    if (gAktif != 0 && (sekarang - mulaiGerak < (unsigned long)DURASI_MIN_MS)) {
      sedangTapSingkat = true;
    } else {
      gAktif = 0;
      sedangTapSingkat = false;
    }
  }

  unsigned long lamaJalan = (gAktif != 0) ? (sekarang - mulaiGerak) : 0;
  bool kick = (gAktif != 0) && (!sedangTapSingkat) && (lamaJalan < (unsigned long)KICK_MS);

  if (sedangTapSingkat) {
    kecNow = min(kecepatan, (int)PWM_TAP_MIN);
    kecBelokNow = min(kecepatanBelok, (int)PWM_TAP_BELOK_MIN);
  } else {
    kecNow = kick ? 255 : kecepatan;
    kecBelokNow = kick ? 255 : kecepatanBelok;
  }

  static int gTerapan = -1;
  static int pwmTerapan = -1;
  if (gAktif != gTerapan || kecNow != pwmTerapan) {
    gTerapan = gAktif;
    pwmTerapan = kecNow;
    switch (gAktif) {
      case 1: majuMotor();   break;
      case 2: mundurMotor(); break;
      case 3: kiriMotor();   break;
      case 4: kananMotor();  break;
      default: berhentiMotor(); break;
    }
  }

  static unsigned long lastServoMs = 0;
  if (sekarang - lastServoMs >= 20) {
    lastServoMs = sekarang;

    if (sCmd == 1) {
      sudutNaik = constrain(sudutNaik - stepCmd, SUDUT_NAIK_MIN, SUDUT_NAIK_MAX);
    } else if (sCmd == 2) {
      sudutNaik = constrain(sudutNaik + stepCmd, SUDUT_NAIK_MIN, SUDUT_NAIK_MAX);
    }

    int bawah = min(SUDUT_CAPIT_BUKA, SUDUT_CAPIT_TUTUP);
    int atas  = max(SUDUT_CAPIT_BUKA, SUDUT_CAPIT_TUTUP);
    int arahBuka = (SUDUT_CAPIT_BUKA < SUDUT_CAPIT_TUTUP) ? -stepCmd : stepCmd;
    if (cCmd == 1) {
      sudutCapit = constrain(sudutCapit + arahBuka, bawah, atas);
    } else if (cCmd == 2) {
      sudutCapit = constrain(sudutCapit - arahBuka, bawah, atas);
    }

    static int naikTerapan = -1;
    static int capitTerapan = -1;
    if (sudutNaik != naikTerapan) {
      servoNaik.write(sudutNaik);
      naikTerapan = sudutNaik;
    }
    if (sudutCapit != capitTerapan) {
      servoCapit.write(sudutCapit);
      capitTerapan = sudutCapit;
    }
  }

  static int gLama = -1;
  if (gAktif != gLama) {
    gLama = gAktif;
    const char *namaGerak[] = {"berhenti", "maju", "mundur", "kiri", "kanan"};
    Serial.printf("[ROBOT] Gerak: %s | Failsafe: %s\n", namaGerak[gLama], fsAktif ? "YA" : "TIDAK");
  }

  delay(15);
}

inline void tugasRobot(void *param) {
  for (;;) {
    jalankanRobotLoop();
  }
}

inline void mulaiRobot() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  servoNaik.setPeriodHertz(50);
  servoCapit.setPeriodHertz(50);
  servoNaik.attach(PIN_SERVO_NAIK, 500, 2400);
  servoCapit.attach(PIN_SERVO_CAPIT, 500, 2400);
  servoNaik.write(sudutNaik);
  servoCapit.write(sudutCapit);

  PWM_SETUP();
  berhentiMotor();

  xTaskCreatePinnedToCore(tugasRobot, "robot", 6144, NULL, 1, NULL, 1);
  Serial.println("Robot siap (Task Core 1 aktif)");
}