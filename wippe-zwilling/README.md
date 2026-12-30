# Digitaler Zwilling der Wippe

Einachsige Wippe mit zwei Propellermotoren und IMU, simuliert am PC. Filter und PID sind C++-Dateien, die später unverändert auf den ESP32 sollen.

## Start

Voraussetzung ist nur Python ab 3.9. Der C++-Compiler kommt als Python-Paket mit.

```
pip install -r requirements.txt
python wippe.py start
```

Der erste Bau dauert etwa eine halbe Minute. Danach öffnet sich `http://localhost:8123`. Bei jedem Speichern wird neu gebaut, und der Browser übernimmt den Code ohne Neuladen. Compilerfehler erscheinen oben auf der Seite.

## Eigener Teil

| Datei | Aufgabe |
|---|---|
| `lib/Regler/src/mein_filter.h` | Winkel aus Gyro und Beschleunigung schätzen |
| `lib/Regler/src/mein_pid.h` | Stellwert aus Soll und Schätzung berechnen |

```
┌──────────────────────────────────────────────────────┐
│ Browser: Filter "Mein Code", PID "Referenz"          │
├──────────────────────────────────────────────────────┤
│ Wiederhole, bis die Filtertests grün sind            │
│   ┌──────────────────────────────────────────────────┤
│   │ mein_filter.h ändern, speichern, ansehen         │
│   │ python wippe.py test                             │
├───┴──────────────────────────────────────────────────┤
│ Browser: PID ebenfalls auf "Mein Code"               │
├──────────────────────────────────────────────────────┤
│ Wiederhole, bis die Abnahme bestanden ist            │
│   ┌──────────────────────────────────────────────────┤
│   │ mein_pid.h ändern: erst P, dann D, dann I        │
│   │ kp, ki, kd mit den Schiebern suchen              │
│   │ gute Werte in den Konstruktor eintragen          │
│   │ python wippe.py test                             │
└───┴──────────────────────────────────────────────────┘
```

Mit dem leeren Gerüst sind 16 Tests rot. Das ist richtig so, denn das Gerüst liefert nur 0. Die fünf Physiktests sind von Beginn an grün.

Eine Vergleichslösung liegt in `referenz/`. `python wippe.py test --referenz` prüft sie mit denselben Tests.

## Aufbau

| Ordner | Inhalt | Läuft später auf dem ESP32 |
|---|---|---|
| `lib/Regler/` | Schnittstelle, Regelkette, eigener Code | ja, im Bibliotheksformat von PlatformIO |
| `firmware/` | IMU-Treiber und Testprogramm für den ESP32 | ja |
| `cirkit/` | Erzeugte Sketche für Cirkit Designer | nein |
| `referenz/` | Vergleichslösung | nein |
| `zwilling/` | Physik, Simulation, Abnahmeversuch | nein |
| `tests/` | Testprogramm | nein |
| `web/` | Live-Ansicht | nein |

## Parameter und Abnahme

Alle Physikwerte stehen in `zwilling/wippe_parameter.h`. **Keiner davon ist gemessen.** Zu jedem Wert steht dort, wie du ihn an der echten Wippe bestimmst. Die Schieber im Browser ändern ihn nur vorübergehend.

Die Abnahmegrenzen stehen in `zwilling/abnahme.h`: Sprung auf 10°, in unter 1 s auf ±1°, danach ein Stoß von 0,03 Nm über 50 ms. Die Grenze von 1 s für die Erholung nach dem Stoß und die Stoßstärke sind Annahmen.

## Grenzen des Modells

- Der Code baut im Sprachstand `gnu++11`, aber noch nicht mit dem ESP32-Compiler. Das folgt im Firmware-Schritt.
- Rechenzeit, Verzögerung durch I2C und Schwankungen des Regeltakts sind nicht nachgebildet.
- Vibration ist als gleichmäßiges Rauschen angenähert. Echte Motoren erzeugen zusätzlich einzelne Frequenzen.
- Die Batteriespannung kommt nicht vor, die Wippe läuft am Netzteil.
