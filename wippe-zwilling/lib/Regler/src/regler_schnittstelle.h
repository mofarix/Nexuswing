// Schnittstelle zwischen Wippe (echt oder simuliert) und Regler.
// Diese Datei und alles in lib/Regler laeuft unveraendert im Zwilling und
// spaeter auf dem ESP32. Deshalb: nur C++11, nur float, keine Arduino-Aufrufe.
//
// Vorzeichen: Winkel > 0 heisst "rechter Arm oben".
//             Stellwert > 0 heisst "rechter Motor staerker", Winkel waechst.
#pragma once

struct ImuMessung {
  float drehrate_grad_s;  // Gyro um die Kippachse, mit Bias und Rauschen
  float beschl_quer_g;    // Beschleunigung laengs des Balkens (nach rechts), in Ruhe = sin(Winkel)
  float beschl_hoch_g;    // Beschleunigung senkrecht zum Balken, in Ruhe = cos(Winkel)
};

struct Lage {
  float winkel_grad;
  float drehrate_grad_s;
};

struct Motorstellung {
  float links;   // 0..1
  float rechts;  // 0..1
};

// Aufgabe 1: aus verrauschten IMU-Werten eine Lage schaetzen.
class Lagefilter {
 public:
  float zeitkonstante_s = 0.0f;  // im Browser einstellbar, Bedeutung legst du fest

  virtual void zuruecksetzen() {}
  // Wird vor dem Start wiederholt aufgerufen, waehrend die Wippe
  // waagerecht festgehalten wird und die Motoren stehen.
  virtual void kalibrieren(const ImuMessung& messung) { (void)messung; }
  // Wird in jedem Regeltakt genau einmal aufgerufen.
  virtual Lage schritt(const ImuMessung& messung, float dt_s) = 0;
};

// Aufgabe 2: aus Soll und Ist einen Stellwert von -1 bis +1 berechnen.
class Winkelregler {
 public:
  float kp = 0.0f;  // Stellwert je Grad
  float ki = 0.0f;  // Stellwert je Grad und Sekunde
  float kd = 0.0f;  // Stellwert je Grad/s

  virtual void zuruecksetzen() {}
  virtual float schritt(float soll_grad, const Lage& ist, float dt_s) = 0;
};
