// Treiber fuer MPU6050 und MPU6500 ueber I2C, liefert ImuMessung fuer die Regelkette.
//
// Einbaulage: Z zeigt nach oben, X zeigt zum rechten Arm.
//   Rechter Arm oben (Winkel > 0): X misst +sin(Winkel), Z misst +cos(Winkel).
//   Diese Drehung laeuft nach der Rechte-Hand-Regel um -Y, deshalb das Minus beim Gyro.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>
#include "regler_schnittstelle.h"

class ImuMpu {
 public:
  // Sucht den Chip auf 0x68 und 0x69 und stellt ihn ein. false: nicht gefunden oder Fehler.
  bool starten() {
    adresse = 0;
    for (uint8_t a = 0x68; a <= 0x69 && !adresse; ++a) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) adresse = a;
    }
    if (!adresse || !lesen(0x75, &kennung, 1)) return false;
    bool ok = schreiben(0x6B, 0x00);  // aufwecken
    delay(50);
    ok = schreiben(0x6B, 0x01) && ok;  // Takt vom Gyro
    ok = schreiben(0x19, 0x00) && ok;  // 1 kHz Abtastrate
    ok = schreiben(0x1A, 0x01) && ok;  // Tiefpass etwa 184 Hz
    ok = schreiben(0x1B, 0x10) && ok;  // Gyro +-1000 Grad/s
    ok = schreiben(0x1C, 0x08) && ok;  // Beschleunigung +-4 g
    if (kennung != 0x68) ok = schreiben(0x1D, 0x01) && ok;  // eigener Tiefpass, nur MPU6500 und Verwandte
    delay(50);
    return ok;
  }

  // Stehen die Messbereiche wirklich so im Chip?
  bool messbereichOk() {
    uint8_t r[2] = {0, 0};
    return lesen(0x1B, r, 2) && (r[0] & 0x18) == 0x10 && (r[1] & 0x18) == 0x08;
  }

  bool messen(ImuMessung& m) {
    uint8_t b[14];
    if (!lesen(0x3B, b, 14)) return false;
    for (int i = 0; i < 3; ++i) beschl_g[i] = static_cast<float>(wort(b + 2 * i)) / 8192.0f;
    for (int i = 0; i < 3; ++i) drehrate[i] = static_cast<float>(wort(b + 8 + 2 * i)) / 32.8f;
    m.beschl_quer_g = beschl_g[0];
    m.beschl_hoch_g = beschl_g[2];
    m.drehrate_grad_s = -drehrate[1];
    return true;
  }

  const char* name() const {
    return kennung == 0x68 ? "MPU6050" : kennung == 0x70 ? "MPU6500" : kennung == 0x71 ? "MPU9250" : "unbekannt";
  }

  uint8_t adresse = 0, kennung = 0;
  float beschl_g[3] = {0, 0, 0};  // Rohachsen X, Y, Z
  float drehrate[3] = {0, 0, 0};

 private:
  static int16_t wort(const uint8_t* b) { return static_cast<int16_t>(static_cast<uint16_t>(b[0]) << 8 | b[1]); }

  bool schreiben(uint8_t reg, uint8_t wert) {
    Wire.beginTransmission(adresse);
    Wire.write(reg);
    Wire.write(wert);
    return Wire.endTransmission() == 0;
  }

  bool lesen(uint8_t reg, uint8_t* ziel, int n) {
    Wire.beginTransmission(adresse);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (static_cast<int>(Wire.requestFrom(static_cast<int>(adresse), n)) != n) return false;
    for (int i = 0; i < n; ++i) ziel[i] = static_cast<uint8_t>(Wire.read());
    return true;
  }
};
