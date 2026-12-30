// Ein Regeltakt: Filter, Regler, Mischer. Fertig, hier musst du nichts tun.
#pragma once
#include "regler_schnittstelle.h"

const float REGELTAKT_S = 0.002f;  // 500 Hz
const float GRUNDSCHUB = 0.5f;     // Motorstellung ohne Regeleingriff

inline float begrenze(float wert, float unten, float oben) {
  // Schreibweise so, dass auch NaN auf "unten" faellt statt durchzurutschen.
  if (!(wert > unten)) return unten;
  return wert < oben ? wert : oben;
}

class Regelkette {
 public:
  Regelkette(Lagefilter& filter, Winkelregler& regler) : filter_(&filter), regler_(&regler) {}

  void zuruecksetzen() {
    filter_->zuruecksetzen();
    regler_->zuruecksetzen();
    lage_ = Lage();
    stellwert_ = 0.0f;
  }
  void kalibrieren(const ImuMessung& messung) { filter_->kalibrieren(messung); }

  Motorstellung schritt(const ImuMessung& messung, float soll_grad, float dt_s) {
    lage_ = filter_->schritt(messung, dt_s);
    stellwert_ = begrenze(regler_->schritt(soll_grad, lage_, dt_s), -1.0f, 1.0f);
    Motorstellung m;
    m.links = begrenze(GRUNDSCHUB - 0.5f * stellwert_, 0.0f, 1.0f);
    m.rechts = begrenze(GRUNDSCHUB + 0.5f * stellwert_, 0.0f, 1.0f);
    return m;
  }

  const Lage& lage() const { return lage_; }
  float stellwert() const { return stellwert_; }

 private:
  Lagefilter* filter_;
  Winkelregler* regler_;
  Lage lage_ = Lage();
  float stellwert_ = 0.0f;
};
