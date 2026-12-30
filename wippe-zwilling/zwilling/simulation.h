// Verbindet Physik und Regelkette, so wie es spaeter die Hauptschleife am ESP32 tut.
#pragma once
#include "regelkette.h"
#include "wippe_physik.h"

const int KALIBRIERTAKTE = 500;  // 1 s waagerecht festgehalten, Motoren aus
const float STOSS_NM = 0.03f;    // Annahme, entspricht 0,2 N am Balkenende
const float STOSS_DAUER_S = 0.05f;

class Simulation {
 public:
  WippePhysik wippe;
  Regelkette kette;
  float soll_grad = 0.0f;
  bool motorenAus = false;

  Simulation(Lagefilter& f, Winkelregler& r) : kette(f, r) {}

  void starten(uint32_t saat) {
    wippe.zuruecksetzen(saat);
    kette.zuruecksetzen();
    soll_grad = 0.0f;
    motorenAus = false;
    zeit_s = 0.0f;
    takte_ = 0;
    stellung = Motorstellung();
    for (int i = 0; i < KALIBRIERTAKTE; ++i) {
      physik(true);
      messung = wippe.messen();
      kette.kalibrieren(messung);
    }
  }

  void takt() {
    messung = wippe.messen();
    stellung = kette.schritt(messung, soll_grad, REGELTAKT_S);
    if (motorenAus) stellung = Motorstellung();
    physik(false);
    zeit_s = static_cast<float>(++takte_) * REGELTAKT_S;
  }

  float zeit_s = 0.0f;
  ImuMessung messung = ImuMessung();
  Motorstellung stellung = Motorstellung();

 private:
  void physik(bool fest) {
    const int n = static_cast<int>(REGELTAKT_S / PHYSIKTAKT_S + 0.5f);
    for (int i = 0; i < n; ++i) wippe.schritt(stellung, fest);
  }
  uint32_t takte_ = 0;
};
