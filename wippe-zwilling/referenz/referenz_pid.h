// REFERENZ, enthaelt die Loesung zu Aufgabe 2. Erst selbst versuchen.
// PID, D-Anteil auf der Messung, I-Anteil haelt an, solange der Ausgang begrenzt ist.
#pragma once
#include "regler_schnittstelle.h"

class ReferenzPid : public Winkelregler {
 public:
  ReferenzPid() {
    kp = 0.030f;
    ki = 0.020f;
    kd = 0.0055f;
  }

  void zuruecksetzen() override { integral_ = 0.0f; }

  float schritt(float soll_grad, const Lage& ist, float dt_s) override {
    const float fehler = soll_grad - ist.winkel_grad;
    const float pd = kp * fehler - kd * ist.drehrate_grad_s;
    const float neu = integral_ + ki * fehler * dt_s;
    const float roh = pd + neu;
    const bool sattVerstaerkend = (roh > 1.0f && fehler > 0.0f) || (roh < -1.0f && fehler < 0.0f);
    if (!sattVerstaerkend) integral_ = neu;
    const float u = pd + integral_;
    return u > 1.0f ? 1.0f : (u < -1.0f ? -1.0f : u);
  }

 private:
  float integral_ = 0.0f;
};
