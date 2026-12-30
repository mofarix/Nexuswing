# Teileliste Quadrocopter und Wippe

Stand: 30.12.2026

Die Texte in `dieser Schrift` sind Suchbegriffe für AliExpress. Einzelne Angebote und Preise sind nicht geprüft, deshalb auf die Angaben unter „Wichtig“ achten.

## Reihenfolge

1. Zuerst den Bausatz festlegen.
2. Kugellager, Step-down-Wandler, Schrauben und Netzteil können sofort bestellt werden.
3. Reservemotoren, Propeller und Kabel erst bestellen, wenn Wellenstärke, Propellermaß und Stecker aus der Beschreibung klar sind. Fehlen die Angaben, den Händler fragen oder nach der Lieferung nachmessen.

## 1. Drohne (AliExpress)

- [ ] **1 × ESP32-Bausatz**
  - Link: [Angebot auf AliExpress](https://www.aliexpress.us/item/3256813291871412.html)
  - Wichtig: Variante mit ESP32, Platine, MPU6500, Motoren und Propellern, möglichst mit Akku. Shop auf Deutschland stellen.
- [ ] **1 × Motorsatz als Reserve**
  - Suche: `8520 coreless motor 3.7V CW CCW MX1.25`
  - Wichtig: 2 × CW und 2 × CCW, Welle und Stecker wie im Bausatz.
- [ ] **2 × Propellersatz als Reserve**
  - Suche: `8520 motor propeller 65mm CW CCW`
  - Wichtig: Durchmesser und Bohrung wie im Bausatz. 65 mm nur, wenn der Bausatz das auch hat.
- [ ] **1 × Ladegerät**
  - Suche: `1S LiPo charger PH2.0 4.2V USB`
  - Wichtig: Abschaltung bei 4,2 V, höchstens 0,9 A für den 900-mAh-Akku, Polung prüfen.

## 2. Wippe (AliExpress)

- [ ] **4 × Kugellager** (davon 2 Reserve)
  - Suche: `623ZZ 3x10x4`
- [ ] **1 × Step-down-Wandler**
  - Suche: `step down adjustable 5A CC CV`
  - Wichtig: auf 3,7 V einstellbar.
- [ ] **2 × Motorverlängerung**
  - Suche: `MX1.25 2P extension cable 20cm`
  - Wichtig: möglichst dicke Litze. Alternativ selbst löten.
- [ ] **1 × Anschlusskabel zur Platine**
  - Suche: `PH2.0 2P cable male female`
  - Wichtig: Gegenstück zur Akkubuchse, Polung mit dem Multimeter prüfen.
- [ ] **Schraubensatz M3 mit Muttern**
  - Suche: `M3 screw set M3x16 nuts`
- [ ] **Schraube M3x50 mit Stoppmutter** (einzeln)
  - Suche: `M3x50`

## 3. Lieber in Deutschland kaufen

- [ ] **Netzteil 12 V, 3 A**
  - Wichtig: mit CE-Zeichen vom Fachhändler, denn es hängt an 230 V. 3 A statt der bisherigen 2 A geben Reserve.
- [ ] **LiPo-Akku**, falls er im Bausatz fehlt
  - Wichtig: 1S, 3,7 V, etwa 900 mAh, mindestens 25C, Stecker PH2.0
- [ ] **Schutzbrille**
- [ ] **Feuerfeste Unterlage zum Laden**

## 4. Test des digitalen Zwillings (Cirkit Designer)

Ziel: Physik, Filter und PID laufen auf einem simulierten ESP32 und liefern dieselben Ergebnisse wie am PC. Dafür muss nichts bestellt werden.

- [ ] Auf [app.cirkitdesigner.com/project](https://app.cirkitdesigner.com/project) ein leeres Projekt anlegen („Blank project“).
- [ ] Bauteil **ESP32 DevKitC V4** auf die Fläche ziehen. Eine Verdrahtung ist nicht nötig.
- [ ] Im Code-Editor den Inhalt von `wippe-zwilling/cirkit/wippe_cirkit.ino` einfügen und „Verify“ klicken.
- [ ] Im „Simulator“ auf „Play“ klicken und den „Serial monitor“ öffnen (115200 Baud).
- [ ] Block „Ergebnis Referenz“ mit der Tabelle vergleichen.
- [ ] Eigenen Filter und PID schreiben, `python cirkit.py` aufrufen, den Sketch neu einfügen und „Ergebnis Mein Code“ prüfen.

| Größe | Sollwert der Referenz (PC) | Grenze |
|---|---|---|
| Sprung auf 10° eingeschwungen | 0,26 s | unter 1 s |
| Stoß ausgeregelt | 0,24 s | unter 1 s |
| Überschwingen | 0,7° | keine |
| Auslenkung durch Stoß | 5,9° | keine |
| Filterfehler | 0,10° | keine |

```
┌──────────────────────────────────────────────────────┐
│ Sketch in Cirkit Designer starten                    │
├──────────────────────────────────────────────────────┤
│ Referenz wie in der Tabelle?                         │
│ ja                       │ nein                      │
├──────────────────────────┼───────────────────────────┤
│ Weiter mit "Mein Code"   │ Unterschied PC/ESP32      │
│                          │ klären                    │
├──────────────────────────┴───────────────────────────┤
│ Wiederhole, bis "Mein Code" zweimal OK zeigt         │
│   ┌──────────────────────────────────────────────────┤
│   │ mein_filter.h oder mein_pid.h ändern             │
│   │ python cirkit.py, Sketch neu einfügen, starten   │
└───┴──────────────────────────────────────────────────┘
```

Hinweise:

- „Mein Code“ ist rot, solange Filter und PID noch das leere Gerüst sind. 3,00 s bedeutet dort „schwingt nicht ein“.
- Der simulierte ESP32 läuft standardmäßig mit 8 MHz. Für die ausgegebene Rechenzeit „Max“ (240 MHz) einstellen. Sie ist nur ein Anhaltspunkt und ersetzt keine Messung am echten ESP32.
- Nicht geprüft werden Verdrahtung, I2C zum MPU6500 und PWM zu den Motoren. Das folgt mit der Firmware.
