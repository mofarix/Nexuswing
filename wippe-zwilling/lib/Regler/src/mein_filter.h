// AUFGABE 1: Lagefilter. Diese Datei schreibst du.
//
// Gesucht ist der Winkel. Du hast zwei Quellen, jede allein reicht nicht:
//   Gyro             ruhig und schnell, aber sein Bias laesst den Winkel wegdriften
//   Beschleunigung   kennt "unten", rauscht aber stark, sobald die Motoren laufen
//
// Fragen zum Einstieg:
//   - Wie wird aus einer Drehrate ein Winkel, wenn alle dt_s ein Wert kommt?
//   - Wie wird aus beschl_quer_g und beschl_hoch_g ein Winkel? (atan2f, Radiant!)
//   - Welcher Quelle vertraust du kurzfristig, welcher langfristig?
//   - Was lernst du in kalibrieren(), solange die Wippe garantiert still steht?
//
// Pruefen: python wippe.py test
#pragma once
#include <math.h>
#include "regler_schnittstelle.h"

class MeinFilter : public Lagefilter {
 public:
  MeinFilter() {
    zeitkonstante_s = 0.0f;  // TODO: dein Startwert
  }

  void zuruecksetzen() override {
    // TODO: alle eigenen Zustaende auf Anfang
  }

  void kalibrieren(const ImuMessung& messung) override {
    (void)messung;  // TODO
  }

  Lage schritt(const ImuMessung& messung, float dt_s) override {
    (void)messung;
    (void)dt_s;
    Lage lage;
    lage.winkel_grad = 0.0f;      // TODO
    lage.drehrate_grad_s = 0.0f;  // TODO
    return lage;
  }

 private:
  // TODO: Zustaende, die von Takt zu Takt erhalten bleiben
};
