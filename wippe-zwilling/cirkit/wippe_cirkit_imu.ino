// ERZEUGT VON cirkit.py, NICHT HIER AENDERN (Ausnahme: MEIN_CODE zum Ausprobieren).
// Test B: ESP32 DevKitC V4 liest eine MPU6050, Filter und PID rechnen mit.
// Verdrahtung: VCC-3V3, GND-GND, SDA-GPIO21, SCL-GPIO22, AD0-GND.
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <stdint.h>

// Der Namensraum verhindert, dass die Arduino-Umgebung eigene Prototypen
// vor die Klassendefinitionen setzt.
namespace wippe {

// ---- imu_test.h ----
// Cirkit-Test B: ESP32 liest die IMU, Filter und PID rechnen mit, Motoren bleiben unbenutzt.

// ---- imu_mpu.h ----
// Treiber fuer MPU6050 und MPU6500 ueber I2C, liefert ImuMessung fuer die Regelkette.
//
// Einbaulage: Z zeigt nach oben, X zeigt zum rechten Arm.
//   Rechter Arm oben (Winkel > 0): X misst +sin(Winkel), Z misst +cos(Winkel).
//   Diese Drehung laeuft nach der Rechte-Hand-Regel um -Y, deshalb das Minus beim Gyro.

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

class ImuMpu {
 public:
  // Sucht den Chip auf 0x68 und 0x69 und stellt ihn ein. false: nicht gefunden oder Fehler.
  bool starten() {
    adresse = 0;
    for (uint8_t a = 0x68; a <= 0x69 && !adresse; ++a) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) adresse = a;
    }
    if (!adresse || !lesen(0x75, &kennung, 1)) return false;
    bool ok = schreiben(0x6B, 0x00);  // aufwecken
    delay(50);
    ok = schreiben(0x6B, 0x01) && ok;  // Takt vom Gyro
    ok = schreiben(0x19, 0x00) && ok;  // 1 kHz Abtastrate
    ok = schreiben(0x1A, 0x01) && ok;  // Tiefpass etwa 184 Hz
    ok = schreiben(0x1B, 0x10) && ok;  // Gyro +-1000 Grad/s
    ok = schreiben(0x1C, 0x08) && ok;  // Beschleunigung +-4 g
    if (kennung != 0x68) ok = schreiben(0x1D, 0x01) && ok;  // eigener Tiefpass, nur MPU6500 und Verwandte
    delay(50);
    return ok;
  }

  // Stehen die Messbereiche wirklich so im Chip?
  bool messbereichOk() {
    uint8_t r[2] = {0, 0};
    return lesen(0x1B, r, 2) && (r[0] & 0x18) == 0x10 && (r[1] & 0x18) == 0x08;
  }

  bool messen(ImuMessung& m) {
    uint8_t b[14];
    if (!lesen(0x3B, b, 14)) return false;
    for (int i = 0; i < 3; ++i) beschl_g[i] = static_cast<float>(wort(b + 2 * i)) / 8192.0f;
    for (int i = 0; i < 3; ++i) drehrate[i] = static_cast<float>(wort(b + 8 + 2 * i)) / 32.8f;
    m.beschl_quer_g = beschl_g[0];
    m.beschl_hoch_g = beschl_g[2];
    m.drehrate_grad_s = -drehrate[1];
    return true;
  }

  const char* name() const {
    return kennung == 0x68 ? "MPU6050" : kennung == 0x70 ? "MPU6500" : kennung == 0x71 ? "MPU9250" : "unbekannt";
  }

  uint8_t adresse = 0, kennung = 0;
  float beschl_g[3] = {0, 0, 0};  // Rohachsen X, Y, Z
  float drehrate[3] = {0, 0, 0};

 private:
  static int16_t wort(const uint8_t* b) { return static_cast<int16_t>(static_cast<uint16_t>(b[0]) << 8 | b[1]); }

  bool schreiben(uint8_t reg, uint8_t wert) {
    Wire.beginTransmission(adresse);
    Wire.write(reg);
    Wire.write(wert);
    return Wire.endTransmission() == 0;
  }

  bool lesen(uint8_t reg, uint8_t* ziel, int n) {
    Wire.beginTransmission(adresse);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (static_cast<int>(Wire.requestFrom(static_cast<int>(adresse), n)) != n) return false;
    for (int i = 0; i < n; ++i) ziel[i] = static_cast<uint8_t>(Wire.read());
    return true;
  }
};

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

const bool MEIN_CODE = false;  // true: dein Filter und PID statt der Referenz
const int PIN_SDA = 21, PIN_SCL = 22;
const unsigned long TAKT_US = 2000;  // 500 Hz wie REGELTAKT_S

static ImuMpu imu;
static ReferenzFilter refFilter;
static ReferenzPid refPid;
static MeinFilter meinFilter;
static MeinPid meinPid;
static Regelkette kette(MEIN_CODE ? static_cast<Lagefilter&>(meinFilter) : refFilter,
                        MEIN_CODE ? static_cast<Winkelregler&>(meinPid) : refPid);

static bool laeuft = false, rechtsOk = false, linksOk = false;
static int lesefehler = 0;
static unsigned long letzter = 0, letzteAusgabe = 0, takte = 0, zuSpaet = 0;

static void melde(bool ok, const char* text) { Serial.printf("[%s] %s\n", ok ? " OK " : "ROT ", text); }

// 1 s Mittelwert. Erst wenn der Betrag 1 g ergibt, wird der Regler freigegeben.
static bool kalibrieren() {
  kette.zuruecksetzen();
  float summe[3] = {0, 0, 0}, dreh = 0;
  const int n = 500;
  for (int i = 0; i < n; ++i) {
    ImuMessung m;
    if (!imu.messen(m)) return false;
    kette.kalibrieren(m);
    for (int k = 0; k < 3; ++k) summe[k] += imu.beschl_g[k] / n;
    dreh += m.drehrate_grad_s / n;
    delay(2);
  }
  const float betrag = sqrtf(summe[0] * summe[0] + summe[1] * summe[1] + summe[2] * summe[2]);
  Serial.printf("Ruhe: X %.2f g, Y %.2f g, Z %.2f g, Betrag %.2f g, Drehrate %.2f Grad/s\n",
                static_cast<double>(summe[0]), static_cast<double>(summe[1]), static_cast<double>(summe[2]),
                static_cast<double>(betrag), static_cast<double>(dreh));
  const bool ok = betrag > 0.9f && betrag < 1.1f && summe[2] > 0.9f && fabsf(dreh) < 5.0f;
  melde(ok, "Ruhelage: Z etwa 1 g, Drehrate etwa 0");
  if (betrag > 1.8f && betrag < 2.2f) {
    Serial.println("       2 g statt 1 g: Das Bauteil uebernimmt den Messbereich +-4 g vermutlich nicht.");
  }
  if (!ok) Serial.println("       Am Bauteil X und Y auf 0, Z auf 1 g (9,81 m/s2), Drehraten auf 0 stellen.");
  return ok;
}

static void einrichten() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nCirkit-Test B: ESP32 und IMU");
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
}

static void vorbereiten() {
  const bool da = imu.starten();
  melde(da, "IMU antwortet auf dem I2C-Bus");
  if (!da) {
    Serial.println("       SDA an GPIO21? SCL an GPIO22? VCC an 3V3? GND verbunden?");
    delay(2000);
    return;
  }
  Serial.printf("       Adresse 0x%02X, WHO_AM_I 0x%02X (%s)\n", imu.adresse, imu.kennung, imu.name());
  melde(imu.messbereichOk(), "Messbereiche +-1000 Grad/s und +-4 g eingestellt");
  if (!kalibrieren()) {
    delay(2000);
    return;
  }
  Serial.println("Jetzt die Beschleunigung am Bauteil aendern.");
  Serial.println("zeit_s;beschl_grad;schaetzung;drehrate;stellwert;links;rechts");
  lesefehler = 0;
  letzter = letzteAusgabe = micros();
  laeuft = true;
}

static void takt() {
  const unsigned long jetzt = micros();
  if (jetzt - letzter < TAKT_US) return;
  if (jetzt - letzter >= 2 * TAKT_US) ++zuSpaet;
  const float dt_s = static_cast<float>(jetzt - letzter) * 1e-6f;  // gemessen, da der Simulator haken kann
  letzter = jetzt;
  ++takte;

  ImuMessung m;
  if (!imu.messen(m)) {
    if (++lesefehler >= 5) {
      laeuft = false;
      melde(false, "IMU antwortet nicht mehr, Regler gestoppt, Neustart der IMU");
    }
    return;
  }
  lesefehler = 0;
  const Motorstellung stellung = kette.schritt(m, 0.0f, dt_s);
  const float ausBeschl = atan2f(m.beschl_quer_g, m.beschl_hoch_g) * 57.29578f;
  const float winkel = kette.lage().winkel_grad;

  const bool ruhig = fabsf(winkel - ausBeschl) < 1.0f;
  if (!rechtsOk && ruhig && winkel > 20.0f && stellung.links > stellung.rechts) {
    rechtsOk = true;
    melde(true, "Rechter Arm oben: Winkel positiv, linker Motor staerker");
  }
  if (!linksOk && ruhig && winkel < -20.0f && stellung.rechts > stellung.links) {
    linksOk = true;
    melde(true, "Linker Arm oben: Winkel negativ, rechter Motor staerker");
  }

  if (jetzt - letzteAusgabe >= 500000UL) {
    letzteAusgabe = jetzt;
    Serial.printf("%.1f;%.1f;%.1f;%.1f;%.2f;%.2f;%.2f\n", static_cast<double>(jetzt) * 1e-6,
                  static_cast<double>(ausBeschl), static_cast<double>(winkel),
                  static_cast<double>(kette.lage().drehrate_grad_s), static_cast<double>(kette.stellwert()),
                  static_cast<double>(stellung.links), static_cast<double>(stellung.rechts));
  }
  if (takte % 5000 == 0) Serial.printf("[INFO] %lu Takte, davon %lu zu spaet\n", takte, zuSpaet);
}

}  // namespace wippe

void setup() { wippe::einrichten(); }

void loop() {
  if (wippe::laeuft) wippe::takt();
  else wippe::vorbereiten();
}
