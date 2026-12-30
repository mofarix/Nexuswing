// AUFGABE 2: PID-Regler. Diese Datei schreibst du.
//
// Tipp: Im Browser "Filter: Referenz" und "PID: mein Code" waehlen. Dann kannst
// du den Regler entwickeln, auch wenn dein Filter noch nicht fertig ist.
//
// Fragen zum Einstieg:
//   - Welche Regelabweichung ergibt welches Vorzeichen? (siehe Schnittstelle)
//   - Was macht der D-Anteil im Moment eines Sollwertsprungs, wenn du die
//     Abweichung ableitest? ist.drehrate_grad_s liegt schon fertig vor.
//   - Was macht der I-Anteil, waehrend der Stellwert am Anschlag (+1/-1) haengt?
//
// Pruefen: python wippe.py test
#pragma once
#include "regler_schnittstelle.h"

class MeinPid : public Winkelregler {
 public:
  MeinPid() {
    kp = 0.0f;  // TODO: im Browser ausprobieren, dann hier eintragen
    ki = 0.0f;
    kd = 0.0f;
  }

  void zuruecksetzen() override {
    // TODO: alle eigenen Zustaende auf Anfang
  }

  float schritt(float soll_grad, const Lage& ist, float dt_s) override {
    (void)soll_grad;
    (void)ist;
    (void)dt_s;
    return 0.0f;  // TODO: Stellwert von -1 bis +1
  }

 private:
  // TODO: Zustaende, die von Takt zu Takt erhalten bleiben
};
