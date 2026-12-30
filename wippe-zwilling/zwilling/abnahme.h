// Abnahmeversuch. Testprogramm und Browser benutzen genau diesen Code.
#pragma once
#include "simulation.h"

// Startwerte, nicht endgueltig. Werden an echte Messungen angepasst.
const float ABNAHME_SPRUNG_GRAD = 10.0f;
const float ABNAHME_BAND_GRAD = 1.0f;
const float ABNAHME_EINSCHWINGEN_S = 1.0f;
const float ABNAHME_STOSS_ERHOLUNG_S = 1.0f;  // Annahme, war noch nicht vereinbart

const float T_SPRUNG = 2.0f, T_STOSS = 5.0f, T_ENDE = 8.0f;
const int ABNAHME_TAKTE = 4000;

struct Abnahmeergebnis {
  float einschwingen_s;       // ab Sprung bis dauerhaft im Band
  float ueberschwingen_grad;  // ueber den Sollwert hinaus
  float stoss_auslenkung_grad;
  float stoss_erholung_s;
  float filterfehler_grad;  // Effektivwert Schaetzung minus wahrer Winkel
  bool sprungOk, stossOk;
};

struct Abnahmepunkt { float soll, ist, schaetzung, stellwert; };

inline Abnahmeergebnis abnahmeFahren(Simulation& s, uint32_t saat, Abnahmepunkt* spur) {
  s.starten(saat);
  Abnahmeergebnis e = Abnahmeergebnis();
  float fehler2 = 0.0f;
  const int kSprung = static_cast<int>(T_SPRUNG / REGELTAKT_S + 0.5f);
  const int kStoss = static_cast<int>(T_STOSS / REGELTAKT_S + 0.5f);
  for (int k = 0; k < ABNAHME_TAKTE; ++k) {
    if (k == kSprung) s.soll_grad = ABNAHME_SPRUNG_GRAD;
    if (k == kStoss) s.wippe.stossen(-STOSS_NM, STOSS_DAUER_S);
    s.takt();
    const float ist = s.wippe.winkelGrad();
    const float ab = ist - s.soll_grad;
    const bool draussen = !(fabsf(ab) <= ABNAHME_BAND_GRAD);
    const float d = s.kette.lage().winkel_grad - ist;
    fehler2 += d * d;
    if (k >= kSprung && k < kStoss) {
      if (draussen) e.einschwingen_s = static_cast<float>(k + 1 - kSprung) * REGELTAKT_S;
      if (ab > e.ueberschwingen_grad) e.ueberschwingen_grad = ab;
    } else if (k >= kStoss) {
      if (draussen) e.stoss_erholung_s = static_cast<float>(k + 1 - kStoss) * REGELTAKT_S;
      if (fabsf(ab) > e.stoss_auslenkung_grad) e.stoss_auslenkung_grad = fabsf(ab);
    }
    if (spur) {
      spur[k].soll = s.soll_grad;
      spur[k].ist = ist;
      spur[k].schaetzung = s.kette.lage().winkel_grad;
      spur[k].stellwert = s.kette.stellwert();
    }
  }
  e.filterfehler_grad = sqrtf(fehler2 / ABNAHME_TAKTE);
  e.sprungOk = e.einschwingen_s < ABNAHME_EINSCHWINGEN_S;
  e.stossOk = e.stoss_erholung_s < ABNAHME_STOSS_ERHOLUNG_S;
  return e;
}
