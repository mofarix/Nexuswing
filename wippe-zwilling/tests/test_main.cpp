// Testprogramm am PC. Aufruf ueber: python wippe.py test [--referenz]
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "abnahme.h"
#include "mein_filter.h"
#include "mein_pid.h"
#include "referenz_filter.h"
#include "referenz_pid.h"

static int bestanden = 0, durchgefallen = 0;

static void pruefe(bool ok, const char* name, const char* format, double wert) {
  char text[96];
  snprintf(text, sizeof text, format, wert);
  printf("  [%s] %-52s %s\n", ok ? " OK " : "ROT ", name, text);
  if (ok) ++bestanden; else ++durchgefallen;
}

// ---------- Physik: gegen von Hand nachrechenbare Faelle ----------

static WippePhysik ruhigeWippe() {
  WippePhysik w;
  w.p.gyro_bias = w.p.gyro_rauschen = w.p.beschl_rauschen = w.p.vibration = 0.0f;
  w.zuruecksetzen(1);
  return w;
}

static void testePhysik() {
  printf("\nPhysikmodell\n");
  const int proSekunde = static_cast<int>(1.0f / PHYSIKTAKT_S + 0.5f);
  Motorstellung aus = Motorstellung();
  {
    WippePhysik w = ruhigeWippe();
    w.p.daempfung = w.p.reibung = 0.0f;
    w.setzeWinkel(3.0f);
    int nulldurchgaenge = 0, erster = 0, letzter = 0;
    float vorher = w.winkelGrad();
    for (int i = 1; i <= 20 * proSekunde; ++i) {
      w.schritt(aus, false);
      const float jetzt = w.winkelGrad();
      if ((vorher > 0.0f) != (jetzt > 0.0f)) { if (!nulldurchgaenge++) erster = i; letzter = i; }
      vorher = jetzt;
    }
    const float gemessen = 2.0f * static_cast<float>(letzter - erster) * PHYSIKTAKT_S / static_cast<float>(nulldurchgaenge - 1);
    const float soll = 6.2831853f * sqrtf(w.p.traegheit() / (w.p.masse() * ERDBESCHL * w.p.schwerpunkt_tief));
    pruefe(fabsf(gemessen / soll - 1.0f) < 0.01f, "Pendelperiode wie 2*pi*sqrt(J/(m*g*s))", "Abweichung %.2f %%", 100.0 * (gemessen / soll - 1.0f));
  }
  {
    WippePhysik w = ruhigeWippe();
    Motorstellung voll; voll.links = voll.rechts = 1.0f;
    const int n = static_cast<int>(w.p.motor_tau / PHYSIKTAKT_S + 0.5f);
    for (int i = 0; i < n; ++i) w.schritt(voll, true);
    const float drehzahl = sqrtf(w.schubLinks() / w.p.schub_max);
    pruefe(fabsf(drehzahl - 0.632f) < 0.01f, "Motor erreicht 63 % nach einer Zeitkonstante", "%.1f %%", 100.0 * drehzahl);
    for (int i = 0; i < proSekunde; ++i) w.schritt(voll, true);
    pruefe(fabsf(w.schubLinks() - w.p.schub_max) < 1e-3f, "Vollgas ergibt Maximalschub", "%.3f N", w.schubLinks());
  }
  {
    WippePhysik w = ruhigeWippe();
    w.setzeWinkel(20.0f);
    for (int i = 0; i < proSekunde; ++i) w.schritt(aus, true);
    const ImuMessung m = w.messen();
    const float winkel = atan2f(m.beschl_quer_g, m.beschl_hoch_g) * GRAD;
    pruefe(fabsf(winkel - 20.0f) < 0.05f, "IMU zeigt in Ruhe den wahren Winkel (20 Grad)", "%.2f Grad", winkel);
  }
  {
    WippePhysik w = ruhigeWippe();
    Motorstellung r; r.links = 0.0f; r.rechts = 1.0f;
    for (int i = 0; i < proSekunde; ++i) w.schritt(r, false);
    pruefe(w.winkelGrad() > ANSCHLAG_GRAD - 0.01f && w.winkelGrad() < ANSCHLAG_GRAD + 0.01f, "Rechter Motor hebt rechts, bis zum Anschlag", "%.1f Grad", w.winkelGrad());
  }
}

// ---------- Filter ----------

static ImuMessung ideal(float winkel, float rate) {
  ImuMessung m;
  m.drehrate_grad_s = rate;
  m.beschl_quer_g = sinf(winkel / GRAD);
  m.beschl_hoch_g = cosf(winkel / GRAD);
  return m;
}

static void testeFilter(Lagefilter& f) {
  printf("\nLagefilter\n");
  const float dt = REGELTAKT_S;
  Lage l = Lage();
  f.zuruecksetzen();
  for (int i = 0; i < 500; ++i) f.kalibrieren(ideal(0, 0));
  for (int i = 0; i < 5000; ++i) l = f.schritt(ideal(15, 0), dt);
  pruefe(fabsf(l.winkel_grad - 15.0f) < 0.5f, "Ruhelage 15 Grad wird gefunden", "%.2f Grad", l.winkel_grad);

  f.zuruecksetzen();
  for (int i = 0; i < 500; ++i) f.kalibrieren(ideal(0, 0));
  for (int i = 1; i <= 50; ++i) l = f.schritt(ideal(0.2f * static_cast<float>(i), 100), dt);
  pruefe(fabsf(l.winkel_grad - 10.0f) < 1.0f, "Schnelle Drehung wird sofort verfolgt (10 Grad)", "%.2f Grad", l.winkel_grad);
  pruefe(fabsf(l.drehrate_grad_s - 100.0f) < 5.0f, "Drehrate wird ausgegeben (100 Grad/s)", "%.1f Grad/s", l.drehrate_grad_s);

  f.zuruecksetzen();
  for (int i = 0; i < 500; ++i) f.kalibrieren(ideal(0, 3));
  for (int i = 0; i < 10000; ++i) l = f.schritt(ideal(5, 3), dt);
  pruefe(fabsf(l.winkel_grad - 5.0f) < 0.3f && fabsf(l.drehrate_grad_s) < 0.3f, "Gyro-Bias 3 Grad/s verfaelscht nichts", "Fehler %.2f Grad", l.winkel_grad - 5.0f);

  // Zurueckgesetzt heisst: kein Einfluss der Vorgeschichte mehr.
  for (int lauf = 0; lauf < 2; ++lauf) {
    static float erster;
    f.zuruecksetzen();
    for (int i = 0; i < 500; ++i) f.kalibrieren(ideal(0, 0));
    for (int i = 0; i < 100; ++i) l = f.schritt(ideal(0, 50), dt);
    if (lauf == 0) erster = l.winkel_grad;
    else pruefe(fabsf(l.winkel_grad - erster) < 1e-4f && erster != 0.0f, "zuruecksetzen() loescht alle Zustaende", "Unterschied %.4f Grad", l.winkel_grad - erster);
  }

  // Mitlaufen: die Referenz regelt, der Pruefling hoert dieselbe IMU ab.
  ReferenzFilter rf;
  ReferenzPid rp;
  Simulation s(rf, rp);
  s.starten(7);
  f.zuruecksetzen();
  {  // gleiche Kalibrierphase wie in Simulation::starten
    WippePhysik k = s.wippe;
    k.zuruecksetzen(7);
    Motorstellung aus = Motorstellung();
    for (int i = 0; i < KALIBRIERTAKTE; ++i) { for (int j = 0; j < 8; ++j) k.schritt(aus, true); f.kalibrieren(k.messen()); }
  }
  float q = 0.0f;
  const int n = 5000;
  for (int i = 0; i < n; ++i) {
    if (i % 1000 == 0) s.soll_grad = (i / 1000) % 2 ? 15.0f : -15.0f;
    const float wahr = s.wippe.winkelGrad();
    s.takt();
    const float d = f.schritt(s.messung, dt).winkel_grad - wahr;
    q += d * d;
  }
  q = sqrtf(q / n);
  pruefe(q < 0.5f, "Fehler im Betrieb mit Motorvibration unter 0,5 Grad", "%.2f Grad effektiv", q);
}

// ---------- PID ----------

static Lage lage(float w, float r) { Lage l; l.winkel_grad = w; l.drehrate_grad_s = r; return l; }

static void testePid(Winkelregler& r) {
  printf("\nPID-Regler (Verstaerkungen setzt der Test)\n");
  const float dt = REGELTAKT_S;
  const float kp = r.kp, ki = r.ki, kd = r.kd;
  float u = 0.0f;

  r.kp = 0.02f; r.ki = 0.0f; r.kd = 0.0f;
  r.zuruecksetzen();
  u = r.schritt(10, lage(0, 0), dt);
  pruefe(fabsf(u - 0.2f) < 1e-3f, "P: 10 Grad Abweichung mal 0,02 ergibt +0,2", "%.3f", u);
  r.zuruecksetzen();
  u = r.schritt(0, lage(10, 0), dt);
  pruefe(fabsf(u + 0.2f) < 1e-3f, "P: Vorzeichen dreht mit der Abweichung", "%.3f", u);

  r.kp = 0.0f; r.kd = 0.004f;
  r.zuruecksetzen();
  for (int i = 0; i < 50; ++i) u = r.schritt(0, lage(0.1f * static_cast<float>(i), 50), dt);
  pruefe(fabsf(u + 0.2f) < 0.02f, "D: bremst die Drehung (50 Grad/s ergibt -0,2)", "%.3f", u);
  r.zuruecksetzen();
  r.schritt(0, lage(0, 0), dt);
  u = r.schritt(10, lage(0, 0), dt);
  pruefe(fabsf(u) < 0.05f && r.schritt(10, lage(0.1f, 50), dt) < -0.1f, "D: kein Schlag beim Sollwertsprung", "%.3f", u);

  r.kd = 0.0f; r.ki = 0.05f;
  r.zuruecksetzen();
  for (int i = 0; i < 500; ++i) u = r.schritt(4, lage(0, 0), dt);
  pruefe(fabsf(u - 0.2f) < 5e-3f, "I: 1 s lang 4 Grad mal 0,05 ergibt +0,2", "%.3f", u);
  r.zuruecksetzen();
  const float nachReset = r.schritt(0, lage(0, 0), dt);
  pruefe(fabsf(nachReset) < 1e-6f && u > 0.1f, "zuruecksetzen() loescht das Integral", "%.3f", nachReset);

  r.kp = 0.1f; r.ki = 0.5f;
  r.zuruecksetzen();
  float groesster = 0.0f;
  for (int i = 0; i < 2500; ++i) { u = r.schritt(30, lage(0, 0), dt); if (fabsf(u) > groesster) groesster = fabsf(u); }
  pruefe(groesster <= 1.0f && u > 0.9f, "Ausgang bleibt in -1 bis +1", "Betrag max. %.2f", groesster);
  int k = 0;
  while (k < 5000 && r.schritt(0, lage(10, 0), dt) > 0.0f) ++k;
  pruefe(u > 0.9f && static_cast<float>(k) * dt < 0.3f, "Integral laeuft am Anschlag nicht voll (Windup)", "haengt %.2f s nach", static_cast<float>(k) * dt);

  r.kp = kp; r.ki = ki; r.kd = kd;
  r.zuruecksetzen();
}

// ---------- Gesamtsystem ----------

static void testeAbnahme(Lagefilter& f, Winkelregler& r) {
  printf("\nAbnahme an der simulierten Wippe (kp=%.4f ki=%.4f kd=%.4f T=%.2f s)\n",
         static_cast<double>(r.kp), static_cast<double>(r.ki), static_cast<double>(r.kd), static_cast<double>(f.zeitkonstante_s));
  Simulation s(f, r);
  const Abnahmeergebnis e = abnahmeFahren(s, 1, nullptr);
  if (e.sprungOk) pruefe(true, "Sprung auf 10 Grad, in unter 1 s auf +-1 Grad", "%.2f s", e.einschwingen_s);
  else pruefe(false, "Sprung auf 10 Grad, in unter 1 s auf +-1 Grad", e.einschwingen_s > 2.99f ? "schwingt nicht ein" : "%.2f s", e.einschwingen_s);
  pruefe(e.stossOk, "Stoss ausgeregelt in unter 1 s", e.stoss_erholung_s > 2.99f ? "erholt sich nicht" : "%.2f s", e.stoss_erholung_s);
  printf("         Ueberschwingen %.1f Grad, Auslenkung durch Stoss %.1f Grad, Filterfehler %.2f Grad\n",
         static_cast<double>(e.ueberschwingen_grad), static_cast<double>(e.stoss_auslenkung_grad), static_cast<double>(e.filterfehler_grad));

  // Nur Information: Wie empfindlich ist der Regler gegen falsche Annahmen?
  Zufall z(42);
  const int n = 200;
  int gut = 0;
  const WippeParameter nenn = s.wippe.p;
  for (int i = 0; i < n; ++i) {
    WippeParameter p = nenn;
    p.schub_max *= 0.8f + 0.4f * z.gleich();
    p.motor_tau *= 0.8f + 0.4f * z.gleich();
    p.masse_balken *= 0.8f + 0.4f * z.gleich();
    p.masse_motor *= 0.8f + 0.4f * z.gleich();
    p.vibration *= 0.5f + z.gleich();
    p.motor_ungleich = -0.1f + 0.2f * z.gleich();
    p.gyro_bias = -3.0f + 6.0f * z.gleich();
    s.wippe.p = p;
    const Abnahmeergebnis x = abnahmeFahren(s, static_cast<uint32_t>(100 + i), nullptr);
    if (x.sprungOk && x.stossOk) ++gut;
  }
  printf("  [INFO] Robustheit: %d von %d Wippen mit gestreuten Parametern bestehen ebenfalls\n", gut, n);
}

int main(int argc, char** argv) {
  const bool referenz = argc > 1 && strcmp(argv[1], "--referenz") == 0;
  MeinFilter mf; MeinPid mp;
  ReferenzFilter rf; ReferenzPid rp;
  Lagefilter& f = referenz ? static_cast<Lagefilter&>(rf) : mf;
  Winkelregler& r = referenz ? static_cast<Winkelregler&>(rp) : mp;
  printf("Pruefling: %s\n", referenz ? "Referenz" : "dein Code (lib/Regler/src/mein_filter.h, mein_pid.h)");
  testePhysik();
  testeFilter(f);
  testePid(r);
  testeAbnahme(f, r);
  printf("\n%d bestanden, %d offen\n", bestanden, durchgefallen);
  return durchgefallen ? 1 : 0;
}
