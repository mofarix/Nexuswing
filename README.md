# Nexuswing

Ein selbst gebauter Quadrocopter mit ESP32 als Lernprojekt der Mechatronik, entwickelt nach dem V-Modell: erst am digitalen Zwilling, dann auf einer einachsigen Wippe, zuletzt im Zimmerflug.

*Quadcopter as a mechatronics learning project following the V-model: digital twin, 3D-printed test rig, indoor flight. ESP32, custom filter and PID, built with AI assistance. Work in progress, documentation in German.*

![Digitaler Zwilling der Wippe im Browser](docs/bilder/zwilling.png)

## Stand

| Baustein | Stand |
|---|---|
| Digitaler Zwilling mit Tests | läuft, der Referenzregler besteht 21 von 21 Tests |
| Eigener Lagefilter und PID | in Arbeit, bisher nur das Gerüst (5 von 21 Tests, das sind die Physiktests) |
| Mechanik der Wippe | entworfen, noch nicht gedruckt |
| Firmware | IMU-Treiber geschrieben, am PC gegen eine nachgebildete IMU geprüft |
| Elektronik | Bausteine ausgewählt, Hardware noch nicht aufgebaut |
| Messwerte und Zimmerflug | offen |

Alle Physikwerte im Zwilling sind bisher **Annahmen**. Die Wippe soll die Messwerte liefern, mit denen er genauer wird.

## Vorgehen

```mermaid
flowchart LR
  AP1[AP1 Anforderungen] --> AP2[AP2 Systemkonzept] --> AP3[AP3 Entwurf] --> AP4[AP4 Umsetzung]
  AP4 --> AP5[AP5 Test: Zwilling] --> AP6[AP6 Test: Wippe] --> AP7[AP7 Test: Zimmerflug]
  AP3 -. geprüft durch .- AP5
  AP2 -. geprüft durch .- AP6
  AP1 -. geprüft durch .- AP7
  AP6 -- Messwerte --> AP5
```

Anforderungen, Entscheidungen und Prüfungen stehen im [V-Modell](docs/v-modell.md).

## Zwilling ausprobieren

Voraussetzung ist Python ab 3.9. Der C++-Compiler kommt als Python-Paket mit.

```
cd wippe-zwilling
pip install -r requirements.txt
python wippe.py start             # Live-Ansicht im Browser
python wippe.py test --referenz   # Tests mit dem Referenzregler
python wippe.py test              # Tests mit dem eigenen Filter und PID
```

## Regelung

Der Regeltakt läuft mit 500 Hz. Derselbe C++-Code soll unverändert im Zwilling und auf dem ESP32 laufen.

```
┌──────────────────────────────────────────┐
│ IMU kalibrieren (Wippe steht still)      │
├──────────────────────────────────────────┤
│ Wiederhole alle 2 ms                     │
│   ┌──────────────────────────────────────┤
│   │ IMU lesen                            │
│   ├──────────────────────────────────────┤
│   │ Filter: Winkel und Drehrate schätzen │
│   ├──────────────────────────────────────┤
│   │ PID: Stellwert berechnen             │
│   ├──────────────────────────────────────┤
│   │ Mischer: 50 % Grundschub ± Stellwert │
│   ├──────────────────────────────────────┤
│   │ Motoren stellen                      │
└───┴──────────────────────────────────────┘
```

| Prüfung am Zwilling | Grenze | Referenzregler |
|---|---|---|
| Sprung auf 10°, danach innerhalb ±1° | unter 1 s | 0,26 s |
| Stoß von 0,03 Nm über 50 ms ausgeregelt | unter 1 s | 0,24 s |

## Mechanik

![CAD-Entwurf der einachsigen Wippe](docs/bilder/wippe-cad.png)

Vier gedruckte Teile, ausgelegt für Motoren 8520 und Propeller mit 65 mm, Anschlag bei ±35°.

## Inhalt

| Ordner | Inhalt |
|---|---|
| [docs](docs/v-modell.md) | V-Modell mit Anforderungen, Konzept und Testebenen |
| [wippe-zwilling](wippe-zwilling/README.md) | Simulation, Reglercode, Tests, Live-Ansicht, IMU-Treiber, Sketche für Cirkit Designer |
| [wippe-cad](wippe-cad) | STEP-Baugruppe, STL-Teile und Druckprojekt (3MF) |
| [teileliste](teileliste/teileliste.md) | Einkaufsliste für Copter und Wippe |

## Einsatz von KI

Zwilling, Tests, Referenzregler, CAD-Entwurf und Dokumentation sind mit KI-Unterstützung (Claude) entstanden. Lagefilter und PID in [`wippe-zwilling/lib/Regler/src`](wippe-zwilling/lib/Regler/src) schreibe ich bewusst selbst. Das Projekt untersucht nebenbei, wo KI im mechatronischen Engineering Zeit spart und wo sie durch Fehler und Nacharbeit Zeit kostet.

## Lizenz

[MIT](LICENSE)
