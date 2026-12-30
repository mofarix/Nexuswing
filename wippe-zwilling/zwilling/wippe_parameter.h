// ALLE PHYSIKPARAMETER DER WIPPE, NUR HIER AENDERN.
//
// Achtung: Kein Wert ist gemessen. Alles sind plausible Annahmen fuer eine
// kleine Wippe mit zwei Buerstenmotoren und Propellern. Sobald die Hardware
// steht, ersetzt du sie durch Messwerte (Spalte "Messen" als Vorschlag).
// Die Regler im Browser entstehen automatisch aus dieser Tabelle.
#pragma once

//  X(Name, Startwert, Min, Max, Einheit, Beschreibung, Messen)
#define WIPPE_PARAMETER(X)                                                                                   \
  X(armlaenge, 0.15f, 0.08f, 0.30f, "m", "Drehachse bis Motor", "Lineal")                                    \
  X(masse_balken, 0.040f, 0.010f, 0.150f, "kg", "Balken mit Elektronik, gleichmäßig verteilt", "Waage")      \
  X(masse_motor, 0.010f, 0.003f, 0.040f, "kg", "Motor, Propeller und Halter, je Seite", "Waage")             \
  X(schwerpunkt_tief, 0.005f, -0.010f, 0.030f, "m", "Schwerpunkt unter der Drehachse", "Pendelversuch")      \
  X(daempfung, 0.0008f, 0.0f, 0.005f, "Nm s/rad", "Luft- und Lagerdämpfung", "Ausschwingversuch")            \
  X(reibung, 0.0003f, 0.0f, 0.003f, "Nm", "Trockene Lagerreibung", "Ausschwingversuch")                      \
  X(schub_max, 0.35f, 0.10f, 1.00f, "N", "Schub je Motor bei Vollgas", "Küchenwaage")                        \
  X(motor_tau, 0.050f, 0.005f, 0.150f, "s", "Zeitkonstante der Motordrehzahl", "Sprungantwort")              \
  X(motor_ungleich, 0.05f, -0.20f, 0.20f, "", "Rechter Motor schwächer um Anteil", "Küchenwaage")            \
  X(gyro_bias, 1.5f, -5.0f, 5.0f, "°/s", "Konstanter Gyrofehler", "IMU still liegen lassen")                 \
  X(gyro_rauschen, 0.10f, 0.0f, 2.0f, "°/s", "Gyrorauschen (Standardabweichung)", "IMU still liegen lassen") \
  X(beschl_rauschen, 0.005f, 0.0f, 0.1f, "g", "Rauschen der Beschleunigung", "IMU still liegen lassen")      \
  X(vibration, 0.15f, 0.0f, 1.0f, "g", "Zusatzrauschen bei Vollgas", "Wippe festhalten, Motoren an")         \
  X(imu_hoehe, 0.010f, 0.0f, 0.050f, "m", "IMU über der Drehachse", "Lineal")                                \
  X(imu_tau, 0.002f, 0.0005f, 0.020f, "s", "Tiefpass im IMU-Chip", "Datenblatt")

struct WippeParameter {
#define X(name, wert, min, max, einheit, text, messen) float name = wert;
  WIPPE_PARAMETER(X)
#undef X

  float traegheit() const {  // kg m^2, duenner Stab plus zwei Punktmassen
    const float l = 2.0f * armlaenge;
    return masse_balken * l * l / 12.0f + 2.0f * masse_motor * armlaenge * armlaenge;
  }
  float masse() const { return masse_balken + 2.0f * masse_motor; }
};

const float ANSCHLAG_GRAD = 35.0f;  // mechanischer Endanschlag
