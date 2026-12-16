# maker-lab

A personal collection of my electronics, 3D printing and soldering projects.

Most of them start with a real problem — at home, in the trailer, on the bench —
and end up as a small build with some firmware, a printed case and a few wires
soldered together.

> Work in progress: this list grows as projects get finished.

## Projects

| Project | What it does | Stack |
| --- | --- | --- |
| [ESP32 Water level to NE324 / NE274 + temperature for trailer](capteur_eau_temp_esp32/) | Water tank gauge for the trailer: 4 level probes (25 / 50 / 75 / 100 %), optocoupler outputs into the NE324 charger/converter (JP9) so the NE274 control panel displays the level, DHT21 temperature & humidity, embedded web dashboard, Home Assistant webhooks | ESP32-S3, Arduino C++, OpenSCAD |

### ESP32 Water level to NE324 / NE274 + temperature for trailer

- **Board**: Waveshare ESP32-S3-Zero
- **Level sensing**: 4 probes at 25 / 50 / 75 / 100 %, each switching a PC817
  optocoupler to report a 10 kΩ load to port **JP9** of the **NE324**
  charger/converter, which forwards the level to the **NE274** control panel for
  display
- **Climate**: DHT21 on GPIO 1 (temperature + humidity, sent every 30 s)
- **Network**: `WiFiMulti` across two known networks, automatic fallback to a
  `Caravane-Eau-Secours` access point when none is reachable
- **UI**: web dashboard served on port 80, auto-refreshing every 10 s
- **Integration**: Home Assistant webhooks — on level change and every 30 s for
  climate
- **Mechanics**: 3D printed enclosure and lid (`boitier.scad` / `boitier.stl`,
  `couvercle.scad` / `couvercle.stl`)

## Repository layout

```
maker-lab/
├── capteur_eau_temp_esp32/   # one folder per project
└── .gitignore
```

Each project folder is self-contained: firmware, OpenSCAD sources and exported
STL files live together.

## Notes

Credentials (Wi-Fi SSIDs/passwords, Home Assistant webhook URLs) are kept out of
the repository. Copy `secrets.h.example` to `secrets.h` and fill in your own
values before building.
