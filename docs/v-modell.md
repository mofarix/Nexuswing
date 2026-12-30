# V-Modell

Vier Arbeitspakete legen fest, was gebaut wird, drei testen es. Anders als im klassischen V läuft das Projekt nicht nur einmal durch: Die Wippe liefert Messwerte zurück, mit denen der Zwilling genauer wird.

| Entwerfen | wird geprüft durch |
|---|---|
| [AP1 Anforderungen](#ap1-anforderungen) | [AP7 Zimmerflug](#ap7-testebene-3-zimmerflug) |
| [AP2 Systemkonzept](#ap2-systemkonzept) | [AP6 Wippe](#ap6-testebene-2-wippe) |
| [AP3 Entwurf](#ap3-entwurf) | [AP5 Digitaler Zwilling](#ap5-testebene-1-digitaler-zwilling) |

Dazwischen liegt die [Umsetzung (AP4)](#ap4-umsetzung).

## AP1 Anforderungen

Ziel ist, Mechatronik an einem eigenen Quadrocopter zu vertiefen: Mikrocontroller, Sensoren, Kalibrierung und eigene Regelalgorithmen. Lernen hat Vorrang vor einem schnellen Erstflug.

| Nr. | Anforderung | Stand | Nachweis |
|---|---|---|---|
| A1 | Lagefilter und PID sind selbst in C++ geschrieben. Derselbe Code läuft im Zwilling und auf dem ESP32. | festgelegt | AP5, AP6 |
| A2 | Nach einem Sprung auf 10° bleibt der Winkel nach weniger als 1 s innerhalb von ±1°. | Startwert, wird an Messungen angepasst | AP5, AP6 |
| A3 | Ein Stoß (0,03 Nm über 50 ms) ist in weniger als 1 s ausgeregelt. | Vorschlag | AP5, AP6 |
| A4 | Winkel, Sollwert und Motorstellung erscheinen per WLAN live im Browser. | festgelegt | AP6 |
| A5 | Die Wippe hat einen Not-Aus als echten Schalter. | festgelegt | AP6 |
| A6 | Geflogen wird zunächst nur im Innenraum. | festgelegt | AP7 |
| A7 | Der Copter hebt ab, bleibt 30 s waagerecht in der Luft und landet kontrolliert. Langsames Wegdriften ist erlaubt. | Vorschlag | AP7 |
| A8 | Der Copter wiegt weniger als 250 g. | Vorschlag | AP7 |
| A9 | Die Teile kosten bis zum Erstflug höchstens 100 €, ohne Werkzeug, ToF-Sensor und Kamera. | festgelegt | AP4 |

Spätere Ausbaustufen: Höhe halten mit ToF-Sensor, Position halten mit Optical Flow, Hindernisse erkennen mit ToF-Sensor, danach Kamera und Raspberry Pi Zero 2.

## AP2 Systemkonzept

Die Elektronik wird fertig gekauft, die Mechanik gedruckt und der Regler selbst geschrieben. Wippe und Copter teilen sich Motoren, Treiber und IMU, damit Messwerte weiter gelten.

| Thema | Gewählt | Grund | Preis dafür |
|---|---|---|---|
| Vorgehen | Zwilling, dann Wippe, dann Flug | Fehler bleiben lange ungefährlich | Erstflug kommt später |
| Aufbau | Module kaufen, Mechanik drucken | Schneller Erfolg, Bruchteile nachdruckbar | Mehr Löten und Fehlersuche als beim Komplettbausatz |
| Rechner | ESP32 regelt, Raspberry Pi Zero 2 kommt später dazu | Regelung braucht ein festes Zeitraster | Kamera und KI erst in einer späteren Stufe |
| Antrieb | Bürstenmotoren 8520 an einer LiPo-Zelle | Billig und einfach anzusteuern | Verschleiß, wenig Schubreserve |
| Energie der Wippe | Netzteil statt Akku | Sicherer, gleichbleibende Messbedingungen | Einbruch der Akkuspannung bleibt ungetestet |
| Software | VS Code, PlatformIO, Arduino-Framework, C++ | Schneller Einstieg, vergleichbar mit [Flix](https://github.com/okalachev/flix) | Weniger Kontrolle als mit dem Hersteller-Framework |

**Schnittstellen**

- IMU zum Filter: Drehrate und zwei Beschleunigungen
- Filter zum PID: Winkel und Drehrate
- PID zum Mischer: ein Stellwert von −1 bis +1, daraus zwei Motorstellungen von 0 bis 1
- ESP32 zum Browser: Winkel, Sollwert und Motorstellung per WLAN

**Offen:** Rahmen des Copters (Platine als Rahmen oder gedruckt) und Fernsteuerung.

## AP3 Entwurf

- **Regler:** 500 Hz Regeltakt. Filter und PID sind austauschbar, siehe [Schnittstelle](../wippe-zwilling/lib/Regler/src/regler_schnittstelle.h).
- **Mechanik:** vier Druckteile, rund 150 g PETG, ohne Stützen, Druckbett ab 180 × 180 mm. Anschlag bei ±35°, in der CAD-Prüfung ohne Kollision. Sicherheit 2,5 bei 10 N am Armende, nur simuliert.
- **Elektronik:** ESP32, IMU, je Motor ein MOSFET-Treiber, Netzteil 12 V mit Wandler auf 3,7 V.

**Offen:** Schaltplan und Pinbelegung. Der Motorstrom ist mit 2 bis 2,5 A je Motor angenommen, nicht gemessen.

## AP4 Umsetzung

- [ ] Eigener Lagefilter `mein_filter.h`
- [ ] Eigener PID `mein_pid.h`: erst P, dann D, dann I
- [ ] Firmware für den ESP32: IMU lesen, Motoren stellen, Live-Daten senden
- [ ] Teile beschaffen und nachmessen
- [ ] Passprobe drucken, CAD-Maße anpassen, Teile drucken
- [ ] Wippe aufbauen und verdrahten

| Risiko | Gegenmaßnahme |
|---|---|
| Der Code des Bausatzes ist nicht offen, der eigene Regler lässt sich nicht aufspielen | Vor dem Kauf Quellcode und Schaltplan verlangen |
| 100 € reichen nicht | Bausatz ersetzt Motoren, MOSFETs und IMU, Preis vor dem Kauf gegenrechnen |
| Propeller sind nicht 65 mm groß | Maß im CAD ändern, bevor gedruckt wird |

## AP5 Testebene 1: Digitaler Zwilling

Der Zwilling prüft den Reglercode am PC, bevor Hardware im Spiel ist (Software-in-the-Loop).

| Prüfung | Grenze | Referenzregler | Eigener Regler |
|---|---|---|---|
| Sprung auf 10°, dann ±1° (A2) | unter 1 s | 0,26 s | offen |
| Stoß ausgeregelt (A3) | unter 1 s | 0,24 s | offen |
| Automatische Tests für Physik, Filter, PID und Abnahme | 21 von 21 | 21 von 21 | 5 von 21 |

- **Belegt:** Der Referenzregler rechnet richtig und erfüllt die Grenzen im Modell.
- **Nicht belegt:** Verhalten an echter Hardware. Rechenzeit, I2C-Verzögerung und Taktschwankungen fehlen im Modell.

**Tests mit [Cirkit Designer](https://www.cirkitdesigner.com/esp32-simulator)**

- **Test A, Zwilling auf dem simulierten ESP32:** Physik, Filter und PID laufen im geschlossenen Regelkreis. Der [Sketch](../wippe-zwilling/cirkit/wippe_cirkit.ino) ist am PC geprüft, in Cirkit Designer noch nicht ausgeführt.
- **Test B, Schaltung:** Verdrahtung und IMU über I2C sind [vorbereitet](../wippe-zwilling/cirkit/test-b-imu.md) und am PC geprüft, in Cirkit Designer noch nicht ausgeführt. Motorausgänge, Not-Aus und WLAN-Anzeige fehlen noch. Der Test soll vor dem ersten Einschalten der Wippe bestanden sein.

## AP6 Testebene 2: Wippe

Die Wippe prüft an einer Achse, ob Sensor, Regler, Treiber und Motoren zusammen funktionieren. Außerdem liefert sie die Messwerte, die dem Zwilling fehlen.

```
┌────────────────────────────────────────────┐
│ Ohne Propeller: IMU, Drehrichtung, Not-Aus │
├────────────────────────────────────────────┤
│ Einzeln messen: Schub, Masse, Reibung,     │
│ Motorzeit, Rauschen der IMU                │
├────────────────────────────────────────────┤
│ Messwerte in den Zwilling eintragen        │
├────────────────────────────────────────────┤
│ Wiederhole, bis Wippe und Zwilling         │
│ übereinstimmen und die Grenzen halten      │
│   ┌────────────────────────────────────────┤
│   │ Sprung und Stoß an der Wippe fahren    │
│   ├────────────────────────────────────────┤
│   │ Verlauf mit dem Zwilling vergleichen   │
│   ├────────────────────────────────────────┤
│   │ Modell oder PID anpassen               │
└───┴────────────────────────────────────────┘
```

| Prüfung | Grenze |
|---|---|
| Sprung auf 10°, dann ±1° (A2) | unter 1 s |
| Stoß ausgeregelt (A3) | unter 1 s |
| Live-Daten im Browser (A4) | Winkel, Sollwert, Motorstellung sichtbar |
| Not-Aus (A5) | beide Motoren stehen sofort ohne Strom |
| Zwilling gegen Messung | Abweichung noch festzulegen |

Die Wippe prüft nur eine Achse und läuft am Netzteil. Gieren, das Zusammenspiel aller vier Motoren und der Spannungseinbruch am Akku zeigen sich erst beim Copter.

## AP7 Testebene 3: Zimmerflug

Der Zimmerflug ist die Abnahme gegen AP1. Vorher ist der Regler auf alle Achsen erweitert und in Gazebo getestet.

1. **Tisch, ohne Propeller:** Sensoren, Drehrichtungen und Abschalten bei Funkverlust prüfen.
2. **Gefesselt:** alle Achsen regeln, Akkuspannung unter Last beobachten.
3. **Kurzer Hüpfer:** abheben und sofort wieder landen.
4. **Schweben:** 30 s in der Luft bleiben.

Die nächste Stufe beginnt erst, wenn die vorige ohne Auffälligkeit wiederholt wurde.

| Prüfung | Grenze (Vorschlag) |
|---|---|
| Schweben (A7) | 30 s waagerecht, kontrollierte Landung |
| Gewicht (A8) | unter 250 g flugfertig |
| Funkverlust | Motoren schalten von selbst ab |
| Stabile Versorgung | kein Neustart des ESP32 bei Vollgas |
