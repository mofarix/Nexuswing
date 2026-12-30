# Cirkit-Test B: ESP32 mit IMU

Ziel: Der simulierte ESP32 liest eine IMU über I2C aus. Filter und PID rechnen mit und steuern in die richtige Richtung gegen. Die Lage gibst du von Hand vor, der Regelkreis ist nicht geschlossen. Motoren werden noch nicht angesteuert.

Stand: am PC gegen eine nachgebildete IMU geprüft, in Cirkit Designer noch nicht ausgeführt.

## Verdrahtungsplan

| MPU6050 | ESP32 DevKitC V4 | Zweck | Kabelfarbe (Vorschlag) |
|---|---|---|---|
| VCC | 3V3 | Versorgung, nicht 5 V | rot |
| GND | GND | Masse | schwarz |
| SCL | GPIO22 | I2C-Takt | gelb |
| SDA | GPIO21 | I2C-Daten | blau |
| AD0 | GND | Adresse 0x68 | schwarz |
| XDA, XCL, INT | offen | nicht benutzt | |

```
  ESP32 DevKitC V4              MPU6050
 ┌────────────────┐          ┌────────────┐
 │            3V3 ├──────────┤ VCC        │
 │            GND ├────┬─────┤ GND        │
 │                │    └─────┤ AD0        │
 │         GPIO22 ├──────────┤ SCL        │
 │         GPIO21 ├──────────┤ SDA        │
 └────────────────┘          └────────────┘
```

Einbaulage: X zeigt zum rechten Arm, Z nach oben.

## Ablauf

- [ ] [Neues Projekt mit der simulierbaren MPU6050](https://app.cirkitdesigner.com/project?components=af2cf80f-453c-41f8-8594-20e774a10b35) öffnen und einen **ESP32 DevKitC V4** dazulegen.
- [ ] Nach Plan verdrahten.
- [ ] Inhalt von `wippe_cirkit_imu.ino` in den Code-Editor einfügen, „Verify“, dann im Simulator „Play“.
- [ ] „Serial monitor“ öffnen (115200 Baud). An der IMU X = 0, Y = 0, Z = 1 g und alle Drehraten 0 einstellen.
- [ ] Die Prüfpunkte aus der Tabelle durchgehen.

| Vorgabe an der IMU | Erwartung im seriellen Monitor |
|---|---|
| Start in Ruhelage | Dreimal `[ OK ]` für Bus, Messbereiche und Ruhelage |
| X = 0,6 g | Schätzung läuft in etwa 2 s auf 31°, Stellwert negativ, `Rechter Arm oben` |
| X = -0,6 g | Schätzung läuft auf -31°, Stellwert wird positiv, `Linker Arm oben` |
| X = 0, Gyro Y = -50 °/s | Spalte `drehrate` zeigt +50 |

Zeigt das Bauteil m/s² statt g, gilt 1 g = 9,81 m/s² und 0,6 g = 5,9 m/s².

```
┌──────────────────────────────────────────────────────┐
│ I2C starten, IMU suchen (0x68, 0x69)                 │
├──────────────────────────────────────────────────────┤
│ IMU gefunden und Ruhelage gemessen?                  │
│ nein                     │ ja                        │
├──────────────────────────┼───────────────────────────┤
│ Fehler melden,           │ Alle 2 ms:                │
│ nach 2 s neu versuchen   │   IMU lesen               │
│                          │   Filter, PID, Mischer    │
│                          │   Alle 0,5 s ausgeben     │
│                          │   5 Lesefehler in Folge:  │
│                          │   anhalten, neu suchen    │
└──────────────────────────┴───────────────────────────┘
```

## Eigenen Filter und PID testen

Oben im Sketch `MEIN_CODE` auf `true` stellen. Das lohnt sich erst, wenn beide am PC die Tests bestehen. Um den Sketch mit neuem Code zu erzeugen, `cirkit.py` und den Ordner `firmware/` neben `wippe.py` legen und `python cirkit.py` aufrufen.

## Grenzen

- **Sensor:** Welche Register das Cirkit-Bauteil nachbildet, ist nicht dokumentiert. Meldet der Sketch 2 g statt 1 g, übernimmt es den Messbereich nicht.
- **MPU6500:** Der Treiber erkennt ihn und stellt seinen eigenen Tiefpass ein. Der Test in Cirkit belegt das nicht.
- **Echte Platine:** Welche GPIOs der Bausatz für I2C nutzt, ist noch offen. Dann `PIN_SDA` und `PIN_SCL` anpassen.
- **Rechenzeit:** Der simulierte ESP32 läuft standardmäßig mit 8 MHz. Meldet `[INFO]` viele verspätete Takte, die Geschwindigkeit auf „Max“ stellen.
- **Fehlt noch in Test B:** Motorausgänge, Not-Aus und Live-Daten per WLAN.
