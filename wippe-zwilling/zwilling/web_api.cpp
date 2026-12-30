// Bruecke zum Browser: einfache C-Funktionen, die als WebAssembly exportiert werden.
#include "abnahme.h"
#include "mein_filter.h"
#include "mein_pid.h"
#include "referenz_filter.h"
#include "referenz_pid.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static MeinFilter meinFilter;
static MeinPid meinPid;
static ReferenzFilter refFilter;
static ReferenzPid refPid;
static WippeParameter parameter;
static Simulation* sim = nullptr;

static Lagefilter& filter(int ref) { return ref ? static_cast<Lagefilter&>(refFilter) : meinFilter; }
static Winkelregler& pid(int ref) { return ref ? static_cast<Winkelregler&>(refPid) : meinPid; }

struct Eintrag { const char* name; const char* einheit; const char* text; const char* messen; float min, max; float* wert; };
static Eintrag tabelle[] = {
#define X(name, wert, min, max, einheit, text, messen) {#name, einheit, text, messen, min, max, &parameter.name},
    WIPPE_PARAMETER(X)
#undef X
};

EXPORT(param_anzahl) int param_anzahl() { return static_cast<int>(sizeof tabelle / sizeof tabelle[0]); }
EXPORT(param_text) const char* param_text(int i, int feld) {
  const Eintrag& e = tabelle[i];
  return feld == 0 ? e.name : feld == 1 ? e.einheit : feld == 2 ? e.text : e.messen;
}
EXPORT(param_wert) float param_wert(int i, int feld) {
  return feld == 0 ? *tabelle[i].wert : feld == 1 ? tabelle[i].min : tabelle[i].max;
}
EXPORT(param_setzen) void param_setzen(int i, float w) {
  *tabelle[i].wert = w;
  if (sim) sim->wippe.p = parameter;
}

// feld: 0 kp, 1 ki, 2 kd, 3 Zeitkonstante des Filters
static float& verstaerkung(int ref, int feld) {
  Winkelregler& r = pid(ref);
  return feld == 0 ? r.kp : feld == 1 ? r.ki : feld == 2 ? r.kd : filter(ref).zeitkonstante_s;
}
EXPORT(regler_wert) float regler_wert(int ref, int feld) { return verstaerkung(ref, feld); }
EXPORT(regler_setzen) void regler_setzen(int ref, int feld, float w) { verstaerkung(ref, feld) = w; }

static uint32_t saat = 1;
EXPORT(starten) void starten(int refF, int refP) {
  static Simulation alle[4] = {Simulation(filter(0), pid(0)), Simulation(filter(1), pid(0)),
                               Simulation(filter(0), pid(1)), Simulation(filter(1), pid(1))};
  sim = &alle[(refF ? 1 : 0) + (refP ? 2 : 0)];
  sim->wippe.p = parameter;
  sim->starten(saat++);
}
EXPORT(takte) void takte(int n) { while (n-- > 0) sim->takt(); }
EXPORT(soll) void soll(float grad) { sim->soll_grad = grad; }
EXPORT(motoren_aus) void motoren_aus(int aus) { sim->motorenAus = aus != 0; }
EXPORT(stoss) void stoss(int richtung) { sim->wippe.stossen(static_cast<float>(richtung) * STOSS_NM, STOSS_DAUER_S); }

static float z[10];
EXPORT(zustand) const float* zustand() {
  z[0] = sim->zeit_s;
  z[1] = sim->soll_grad;
  z[2] = sim->wippe.winkelGrad();
  z[3] = sim->kette.lage().winkel_grad;
  z[4] = sim->stellung.links;
  z[5] = sim->stellung.rechts;
  z[6] = sim->wippe.schubLinks();
  z[7] = sim->wippe.schubRechts();
  z[8] = sim->kette.stellwert();
  z[9] = atan2f(sim->messung.beschl_quer_g, sim->messung.beschl_hoch_g) * GRAD;
  return z;
}

// Eigene Reglerobjekte, damit die Abnahme die laufende Ansicht nicht stoert.
static Abnahmepunkt spur[ABNAHME_TAKTE];
EXPORT(abnahme) int abnahme(int refF, int refP) {
  static MeinFilter mf; static MeinPid mp; static ReferenzFilter rf; static ReferenzPid rp;
  Lagefilter& f = refF ? static_cast<Lagefilter&>(rf) : mf;
  Winkelregler& r = refP ? static_cast<Winkelregler&>(rp) : mp;
  f.zeitkonstante_s = filter(refF).zeitkonstante_s;
  r.kp = pid(refP).kp; r.ki = pid(refP).ki; r.kd = pid(refP).kd;
  Simulation s(f, r);
  s.wippe.p = parameter;
  const Abnahmeergebnis e = abnahmeFahren(s, 1, spur);
  z[0] = e.einschwingen_s;
  z[1] = e.ueberschwingen_grad;
  z[2] = e.stoss_auslenkung_grad;
  z[3] = e.stoss_erholung_s;
  z[4] = e.filterfehler_grad;
  return (e.sprungOk ? 1 : 0) + (e.stossOk ? 2 : 0);
}
EXPORT(abnahme_werte) const float* abnahme_werte() { return z; }
EXPORT(abnahme_spur) const float* abnahme_spur() { return &spur[0].soll; }
