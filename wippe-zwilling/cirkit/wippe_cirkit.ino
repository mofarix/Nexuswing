// ERZEUGT VON cirkit.py, NICHT HIER AENDERN.
// Rechnet Physik, Filter und PID auf einem simulierten ESP32 (DevKitC V4).
// Es ist keine Verdrahtung noetig. Serieller Monitor: 115200 Baud.
#include <Arduino.h>
#include <math.h>
#include <stdint.h>

// Der Namensraum verhindert, dass die Arduino-Umgebung eigene Prototypen
// vor die Klassendefinitionen setzt.
namespace wippe {

// ---- mein_filter.h ----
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

// ---- regler_schnittstelle.h ----
// Schnittstelle zwischen Wippe (echt oder simuliert) und Regler.
// Diese Datei und alles in lib/Regler laeuft unveraendert im Zwilling und
// spaeter auf dem ESP32. Deshalb: nur C++11, nur float, keine Arduino-Aufrufe.
//
// Vorzeichen: Winkel > 0 heisst "rechter Arm oben".
//             Stellwert > 0 heisst "rechter Motor staerker", Winkel waechst.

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

// ---- mein_pid.h ----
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

// ---- referenz_filter.h ----
// REFERENZ, enthaelt die Loesung zu Aufgabe 1. Erst selbst versuchen.
// Einfaches Komplementaerfilter mit Bias-Kalibrierung.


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

// ---- referenz_pid.h ----
// REFERENZ, enthaelt die Loesung zu Aufgabe 2. Erst selbst versuchen.
// PID, D-Anteil auf der Messung, I-Anteil haelt an, solange der Ausgang begrenzt ist.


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

// ---- abnahme.h ----
// Abnahmeversuch. Testprogramm und Browser benutzen genau diesen Code.

// ---- simulation.h ----
// Verbindet Physik und Regelkette, so wie es spaeter die Hauptschleife am ESP32 tut.

// ---- regelkette.h ----
// Ein Regeltakt: Filter, Regler, Mischer. Fertig, hier musst du nichts tun.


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

// ---- wippe_physik.h ----
// Physikmodell der Wippe: Motoren, Mechanik, IMU.
//
//   J * w' = L*(F_rechts - F_links) - m*g*s*sin(phi) - d*w - Reibung + Stoermoment
//   n'     = (Stellung - n) / tau          Motordrehzahl, bezogen auf Vollgas
//   F      = F_max * n^2                   Schub


// ---- wippe_parameter.h ----
// ALLE PHYSIKPARAMETER DER WIPPE, NUR HIER AENDERN.
//
// Achtung: Kein Wert ist gemessen. Alles sind plausible Annahmen fuer eine
// kleine Wippe mit zwei Buerstenmotoren und Propellern. Sobald die Hardware
// steht, ersetzt du sie durch Messwerte (Spalte "Messen" als Vorschlag).
// Die Regler im Browser entstehen automatisch aus dieser Tabelle.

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

static Abnahmepunkt spur[ABNAHME_TAKTE];  // 64 kB

static void pruefling(const char* name, Lagefilter& f, Winkelregler& r) {
  Simulation s(f, r);
  const Abnahmeergebnis e = abnahmeFahren(s, 1, spur);

  Serial.printf("\nVerlauf %s (alle 40 ms)\nzeit_s;soll;ist;schaetzung;stellwert\n", name);
  for (int k = 0; k < ABNAHME_TAKTE; k += 20) {
    Serial.printf("%.2f;%.1f;%.2f;%.2f;%.3f\n", static_cast<double>(static_cast<float>(k) * REGELTAKT_S),
                  static_cast<double>(spur[k].soll), static_cast<double>(spur[k].ist),
                  static_cast<double>(spur[k].schaetzung), static_cast<double>(spur[k].stellwert));
  }

  // Nur Filter, PID und Mischer, ohne Physik.
  const int n = 1000;
  const unsigned long start = micros();
  volatile float senke = 0.0f;  // sonst darf der Compiler die Schleife streichen
  for (int i = 0; i < n; ++i) senke = s.kette.schritt(s.messung, s.soll_grad, REGELTAKT_S).rechts;
  (void)senke;
  const unsigned long dauer = micros() - start;

  Serial.printf("\nErgebnis %s\n", name);
  Serial.printf("  [%s] Sprung eingeschwungen nach  %.2f s\n", e.sprungOk ? " OK " : "ROT ", static_cast<double>(e.einschwingen_s));
  Serial.printf("  [%s] Stoss ausgeregelt nach      %.2f s\n", e.stossOk ? " OK " : "ROT ", static_cast<double>(e.stoss_erholung_s));
  Serial.printf("  Ueberschwingen %.1f Grad, Auslenkung durch Stoss %.1f Grad, Filterfehler %.2f Grad\n",
                static_cast<double>(e.ueberschwingen_grad), static_cast<double>(e.stoss_auslenkung_grad),
                static_cast<double>(e.filterfehler_grad));
  Serial.printf("  Rechenzeit je Regeltakt %.1f us (Takt: %.0f us)\n",
                static_cast<double>(dauer) / n, static_cast<double>(REGELTAKT_S) * 1e6);
}

static void alles() {
  static ReferenzFilter rf;
  static ReferenzPid rp;
  static MeinFilter mf;
  static MeinPid mp;
  pruefling("Referenz", rf, rp);
  pruefling("Mein Code", mf, mp);
  Serial.println("\nFertig.");
}

}  // namespace wippe

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("Zwilling der Wippe auf dem ESP32, bitte warten ...");
  wippe::alles();
}

void loop() { delay(1000); }
