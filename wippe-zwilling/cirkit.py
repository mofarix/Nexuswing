#!/usr/bin/env python3
"""Schreibt die Sketche fuer Cirkit Designer, jeweils mit deinem Filter und PID.

  python cirkit.py     schreibt cirkit/wippe_cirkit.ino      Test A: Zwilling auf dem ESP32
                       und     cirkit/wippe_cirkit_imu.ino  Test B: ESP32 mit IMU

Nach jeder Aenderung an mein_filter.h oder mein_pid.h neu aufrufen und den
Inhalt des jeweiligen Sketches in Cirkit Designer ersetzen.
"""
import re
from pathlib import Path

WURZEL = Path(__file__).resolve().parent
ORDNER = [WURZEL / o for o in ("lib/Regler/src", "referenz", "zwilling", "firmware")]
KOPFDATEIEN = ["mein_filter.h", "mein_pid.h", "referenz_filter.h", "referenz_pid.h", "abnahme.h"]

ANFANG = """\
// ERZEUGT VON cirkit.py, NICHT HIER AENDERN.
// Rechnet Physik, Filter und PID auf einem simulierten ESP32 (DevKitC V4).
// Es ist keine Verdrahtung noetig. Serieller Monitor: 115200 Baud.
#include <Arduino.h>
#include <math.h>
#include <stdint.h>

// Der Namensraum verhindert, dass die Arduino-Umgebung eigene Prototypen
// vor die Klassendefinitionen setzt.
namespace wippe {
"""

ENDE = """
static Abnahmepunkt spur[ABNAHME_TAKTE];  // 64 kB

static void pruefling(const char* name, Lagefilter& f, Winkelregler& r) {
  Simulation s(f, r);
  const Abnahmeergebnis e = abnahmeFahren(s, 1, spur);

  Serial.printf("\\nVerlauf %s (alle 40 ms)\\nzeit_s;soll;ist;schaetzung;stellwert\\n", name);
  for (int k = 0; k < ABNAHME_TAKTE; k += 20) {
    Serial.printf("%.2f;%.1f;%.2f;%.2f;%.3f\\n", static_cast<double>(static_cast<float>(k) * REGELTAKT_S),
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

  Serial.printf("\\nErgebnis %s\\n", name);
  Serial.printf("  [%s] Sprung eingeschwungen nach  %.2f s\\n", e.sprungOk ? " OK " : "ROT ", static_cast<double>(e.einschwingen_s));
  Serial.printf("  [%s] Stoss ausgeregelt nach      %.2f s\\n", e.stossOk ? " OK " : "ROT ", static_cast<double>(e.stoss_erholung_s));
  Serial.printf("  Ueberschwingen %.1f Grad, Auslenkung durch Stoss %.1f Grad, Filterfehler %.2f Grad\\n",
                static_cast<double>(e.ueberschwingen_grad), static_cast<double>(e.stoss_auslenkung_grad),
                static_cast<double>(e.filterfehler_grad));
  Serial.printf("  Rechenzeit je Regeltakt %.1f us (Takt: %.0f us)\\n",
                static_cast<double>(dauer) / n, static_cast<double>(REGELTAKT_S) * 1e6);
}

static void alles() {
  static ReferenzFilter rf;
  static ReferenzPid rp;
  static MeinFilter mf;
  static MeinPid mp;
  pruefling("Referenz", rf, rp);
  pruefling("Mein Code", mf, mp);
  Serial.println("\\nFertig.");
}

}  // namespace wippe

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("Zwilling der Wippe auf dem ESP32, bitte warten ...");
  wippe::alles();
}

void loop() { delay(1000); }
"""

ANFANG_IMU = """\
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
"""

ENDE_IMU = """
}  // namespace wippe

void setup() { wippe::einrichten(); }

void loop() {
  if (wippe::laeuft) wippe::takt();
  else wippe::vorbereiten();
}
"""


def einfuegen(name, schon):
    """Kopfdatei mit allen eigenen #includes, jede genau einmal."""
    if name in schon:
        return ""
    schon.add(name)
    pfad = next(o / name for o in ORDNER if (o / name).exists())
    aus = [f"\n// ---- {name} ----"]
    for zeile in pfad.read_text(encoding="utf-8").splitlines():
        eigen = re.match(r'\s*#include\s+"([^"]+)"', zeile)
        if eigen:
            aus.append(einfuegen(eigen.group(1), schon))
        elif not re.match(r"\s*#(include\s*<|pragma once)", zeile):
            aus.append(zeile)
    return "\n".join(aus)


def schreibe(datei, anfang, kopfdateien, ende):
    schon = set()
    text = anfang + "\n".join(einfuegen(n, schon) for n in kopfdateien) + "\n" + ende
    ziel = WURZEL / "cirkit" / datei
    ziel.parent.mkdir(exist_ok=True)
    ziel.write_text(text, encoding="utf-8")
    print("Geschrieben:", ziel)


if __name__ == "__main__":
    schreibe("wippe_cirkit.ino", ANFANG, KOPFDATEIEN, ENDE)
    schreibe("wippe_cirkit_imu.ino", ANFANG_IMU, ["imu_test.h"], ENDE_IMU)
