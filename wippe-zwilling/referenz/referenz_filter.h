// REFERENZ, enthaelt die Loesung zu Aufgabe 1. Erst selbst versuchen.
// Einfaches Komplementaerfilter mit Bias-Kalibrierung.
#pragma once
#include <math.h>
#include "regler_schnittstelle.h"

class ReferenzFilter : public Lagefilter {
 public:
  ReferenzFilter() { zeitkonstante_s = 0.5f; }

  void zuruecksetzen() override {
    winkel_ = 0.0f;
    summe_ = 0.0f;
    anzahl_ = 0;
  }

  void kalibrieren(const ImuMessung& m) override {
    summe_ += m.drehrate_grad_s;
    ++anzahl_;
  }

  Lage schritt(const ImuMessung& m, float dt_s) override {
    const float bias = anzahl_ > 0 ? summe_ / static_cast<float>(anzahl_) : 0.0f;
    const float rate = m.drehrate_grad_s - bias;
    const float ausBeschl = atan2f(m.beschl_quer_g, m.beschl_hoch_g) * 57.29578f;
    const float a = zeitkonstante_s / (zeitkonstante_s + dt_s);
    winkel_ = a * (winkel_ + rate * dt_s) + (1.0f - a) * ausBeschl;
    Lage l;
    l.winkel_grad = winkel_;
    l.drehrate_grad_s = rate;
    return l;
  }

 private:
  float winkel_ = 0.0f;
  float summe_ = 0.0f;
  int anzahl_ = 0;
};
