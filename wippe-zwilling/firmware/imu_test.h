// Cirkit-Test B: ESP32 liest die IMU, Filter und PID rechnen mit, Motoren bleiben unbenutzt.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "imu_mpu.h"
#include "mein_filter.h"
#include "mein_pid.h"
#include "referenz_filter.h"
#include "referenz_pid.h"
#include "regelkette.h"

const bool MEIN_CODE = false;  // true: dein Filter und PID statt der Referenz
const int PIN_SDA = 21, PIN_SCL = 22;
const unsigned long TAKT_US = 2000;  // 500 Hz wie REGELTAKT_S

static ImuMpu imu;
static ReferenzFilter refFilter;
static ReferenzPid refPid;
static MeinFilter meinFilter;
static MeinPid meinPid;
static Regelkette kette(MEIN_CODE ? static_cast<Lagefilter&>(meinFilter) : refFilter,
                        MEIN_CODE ? static_cast<Winkelregler&>(meinPid) : refPid);

static bool laeuft = false, rechtsOk = false, linksOk = false;
static int lesefehler = 0;
static unsigned long letzter = 0, letzteAusgabe = 0, takte = 0, zuSpaet = 0;

static void melde(bool ok, const char* text) { Serial.printf("[%s] %s\n", ok ? " OK " : "ROT ", text); }

// 1 s Mittelwert. Erst wenn der Betrag 1 g ergibt, wird der Regler freigegeben.
static bool kalibrieren() {
  kette.zuruecksetzen();
  float summe[3] = {0, 0, 0}, dreh = 0;
  const int n = 500;
  for (int i = 0; i < n; ++i) {
    ImuMessung m;
    if (!imu.messen(m)) return false;
    kette.kalibrieren(m);
    for (int k = 0; k < 3; ++k) summe[k] += imu.beschl_g[k] / n;
    dreh += m.drehrate_grad_s / n;
    delay(2);
  }
  const float betrag = sqrtf(summe[0] * summe[0] + summe[1] * summe[1] + summe[2] * summe[2]);
  Serial.printf("Ruhe: X %.2f g, Y %.2f g, Z %.2f g, Betrag %.2f g, Drehrate %.2f Grad/s\n",
                static_cast<double>(summe[0]), static_cast<double>(summe[1]), static_cast<double>(summe[2]),
                static_cast<double>(betrag), static_cast<double>(dreh));
  const bool ok = betrag > 0.9f && betrag < 1.1f && summe[2] > 0.9f && fabsf(dreh) < 5.0f;
  melde(ok, "Ruhelage: Z etwa 1 g, Drehrate etwa 0");
  if (betrag > 1.8f && betrag < 2.2f) {
    Serial.println("       2 g statt 1 g: Das Bauteil uebernimmt den Messbereich +-4 g vermutlich nicht.");
  }
  if (!ok) Serial.println("       Am Bauteil X und Y auf 0, Z auf 1 g (9,81 m/s2), Drehraten auf 0 stellen.");
  return ok;
}

static void einrichten() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nCirkit-Test B: ESP32 und IMU");
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
}

static void vorbereiten() {
  const bool da = imu.starten();
  melde(da, "IMU antwortet auf dem I2C-Bus");
  if (!da) {
    Serial.println("       SDA an GPIO21? SCL an GPIO22? VCC an 3V3? GND verbunden?");
    delay(2000);
    return;
  }
  Serial.printf("       Adresse 0x%02X, WHO_AM_I 0x%02X (%s)\n", imu.adresse, imu.kennung, imu.name());
  melde(imu.messbereichOk(), "Messbereiche +-1000 Grad/s und +-4 g eingestellt");
  if (!kalibrieren()) {
    delay(2000);
    return;
  }
  Serial.println("Jetzt die Beschleunigung am Bauteil aendern.");
  Serial.println("zeit_s;beschl_grad;schaetzung;drehrate;stellwert;links;rechts");
  lesefehler = 0;
  letzter = letzteAusgabe = micros();
  laeuft = true;
}

static void takt() {
  const unsigned long jetzt = micros();
  if (jetzt - letzter < TAKT_US) return;
  if (jetzt - letzter >= 2 * TAKT_US) ++zuSpaet;
  const float dt_s = static_cast<float>(jetzt - letzter) * 1e-6f;  // gemessen, da der Simulator haken kann
  letzter = jetzt;
  ++takte;

  ImuMessung m;
  if (!imu.messen(m)) {
    if (++lesefehler >= 5) {
      laeuft = false;
      melde(false, "IMU antwortet nicht mehr, Regler gestoppt, Neustart der IMU");
    }
    return;
  }
  lesefehler = 0;
  const Motorstellung stellung = kette.schritt(m, 0.0f, dt_s);
  const float ausBeschl = atan2f(m.beschl_quer_g, m.beschl_hoch_g) * 57.29578f;
  const float winkel = kette.lage().winkel_grad;

  const bool ruhig = fabsf(winkel - ausBeschl) < 1.0f;
  if (!rechtsOk && ruhig && winkel > 20.0f && stellung.links > stellung.rechts) {
    rechtsOk = true;
    melde(true, "Rechter Arm oben: Winkel positiv, linker Motor staerker");
  }
  if (!linksOk && ruhig && winkel < -20.0f && stellung.rechts > stellung.links) {
    linksOk = true;
    melde(true, "Linker Arm oben: Winkel negativ, rechter Motor staerker");
  }

  if (jetzt - letzteAusgabe >= 500000UL) {
    letzteAusgabe = jetzt;
    Serial.printf("%.1f;%.1f;%.1f;%.1f;%.2f;%.2f;%.2f\n", static_cast<double>(jetzt) * 1e-6,
                  static_cast<double>(ausBeschl), static_cast<double>(winkel),
                  static_cast<double>(kette.lage().drehrate_grad_s), static_cast<double>(kette.stellwert()),
                  static_cast<double>(stellung.links), static_cast<double>(stellung.rechts));
  }
  if (takte % 5000 == 0) Serial.printf("[INFO] %lu Takte, davon %lu zu spaet\n", takte, zuSpaet);
}
