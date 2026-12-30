// Physikmodell der Wippe: Motoren, Mechanik, IMU.
//
//   J * w' = L*(F_rechts - F_links) - m*g*s*sin(phi) - d*w - Reibung + Stoermoment
//   n'     = (Stellung - n) / tau          Motordrehzahl, bezogen auf Vollgas
//   F      = F_max * n^2                   Schub
#pragma once
#include <math.h>
#include <stdint.h>
#include "regler_schnittstelle.h"
#include "wippe_parameter.h"

const float GRAD = 57.29578f;
const float ERDBESCHL = 9.81f;
const float PHYSIKTAKT_S = 0.00025f;  // 4 kHz, 8 Schritte je Regeltakt

// Eigener Zufallsgenerator: gleicher Startwert, gleicher Verlauf auf jedem Rechner.
class Zufall {
 public:
  explicit Zufall(uint32_t saat = 1) { neu(saat); }
  void neu(uint32_t saat) { z_ = saat * 2654435769u ^ 0x6d2b79f5u; if (!z_) z_ = 1; }
  float gleich() {  // 0..1
    z_ ^= z_ << 13; z_ ^= z_ >> 17; z_ ^= z_ << 5;
    return static_cast<float>(z_ >> 8) * (1.0f / 16777216.0f);
  }
  float normal() {  // naeherungsweise Normalverteilung, Standardabweichung 1
    float s = -6.0f;
    for (int i = 0; i < 12; ++i) s += gleich();
    return s;
  }
 private:
  uint32_t z_;
};

class WippePhysik {
 public:
  WippeParameter p;

  void zuruecksetzen(uint32_t saat) {
    zufall_.neu(saat);
    phi_ = w_ = wPunkt_ = nl_ = nr_ = gyroLp_ = querLp_ = 0.0f;
    hochLp_ = 1.0f;
    stoss_ = 0.0f;
    stossRest_ = 0.0f;
  }

  void stossen(float moment_nm, float dauer_s) { stoss_ = moment_nm; stossRest_ = dauer_s; }
  void setzeWinkel(float grad) { phi_ = grad / GRAD; w_ = 0.0f; }

  void schritt(const Motorstellung& u, bool festgehalten) {
    const float dt = PHYSIKTAKT_S;
    nl_ += (u.links - nl_) * dt / p.motor_tau;
    nr_ += (u.rechts - nr_) * dt / p.motor_tau;

    if (festgehalten) {
      w_ = wPunkt_ = 0.0f;
    } else {
      float m = p.armlaenge * (schubRechts() - schubLinks());
      m -= p.masse() * ERDBESCHL * p.schwerpunkt_tief * sinf(phi_);
      m -= p.daempfung * w_;
      m -= p.reibung * tanhf(w_ / 0.02f);
      if (stossRest_ > 0.0f) { m += stoss_; stossRest_ -= dt; }
      wPunkt_ = m / p.traegheit();
      w_ += wPunkt_ * dt;
      phi_ += w_ * dt;
      const float grenze = ANSCHLAG_GRAD / GRAD;
      if (phi_ > grenze) { phi_ = grenze; if (w_ > 0.0f) w_ = 0.0f; }
      if (phi_ < -grenze) { phi_ = -grenze; if (w_ < 0.0f) w_ = 0.0f; }
    }

    // Wahre Messgroessen am Einbauort, danach Tiefpass des IMU-Chips.
    const float k = dt / (p.imu_tau + dt);
    gyroLp_ += (w_ * GRAD - gyroLp_) * k;
    querLp_ += (sinf(phi_) - p.imu_hoehe * wPunkt_ / ERDBESCHL - querLp_) * k;
    hochLp_ += (cosf(phi_) - p.imu_hoehe * w_ * w_ / ERDBESCHL - hochLp_) * k;
  }

  ImuMessung messen() {
    const float vib = p.vibration * 0.5f * (nl_ * nl_ + nr_ * nr_);
    const float s = sqrtf(p.beschl_rauschen * p.beschl_rauschen + vib * vib);
    ImuMessung m;
    m.drehrate_grad_s = gyroLp_ + p.gyro_bias + p.gyro_rauschen * zufall_.normal();
    m.beschl_quer_g = querLp_ + s * zufall_.normal();
    m.beschl_hoch_g = hochLp_ + s * zufall_.normal();
    return m;
  }

  float winkelGrad() const { return phi_ * GRAD; }
  float drehrateGradS() const { return w_ * GRAD; }
  float schubLinks() const { return p.schub_max * nl_ * nl_; }
  float schubRechts() const { return p.schub_max * (1.0f - p.motor_ungleich) * nr_ * nr_; }

 private:
  Zufall zufall_;
  float phi_ = 0, w_ = 0, wPunkt_ = 0;
  float nl_ = 0, nr_ = 0;
  float gyroLp_ = 0, querLp_ = 0, hochLp_ = 1;
  float stoss_ = 0, stossRest_ = 0;
};
