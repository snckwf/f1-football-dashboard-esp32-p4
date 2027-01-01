# Real-time Formula 1 and football dashboard on ESP32-P4

[![Real-time Formula 1 and football dashboard on ESP32-P4](images/cover.png)](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

A 7-inch touch screen for your desk with **live Formula 1** timing, standings and circuit map, and **live football** scores with match details. Goals, red cards, race starts and Safety Cars come with a sound made by the board itself. Public data sources, no account and no API key, plus a **web page** for the settings.

## 📖 [Read the full article on eMGi.it](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

Parts list, costs, 3D printed parts, assembly guide and settings are all there, in one complete download.

## 💻 Source code

The Arduino sketch is in [`sport_p4`](sport_p4): open `sport_p4/sport_p4.ino`. Every change is compiled by [GitHub Actions](.github/workflows/build.yml), which also lists the exact core, library versions and board options.

[![Build sketch](https://github.com/snckwf/f1-football-dashboard-esp32-p4/actions/workflows/build.yml/badge.svg)](https://github.com/snckwf/f1-football-dashboard-esp32-p4/actions/workflows/build.yml)

## 🌍 Choose your country

One sketch for everybody: the country sets the **league**, the **language** and the **time zone**. Choose it on the web page `http://sport-p4.local` (League and language), or set the first-start value in `AppConfig.h`:

```cpp
#define PAESE_PREDEFINITO "IT"
```

| Code | League | Language |
|---|---|---|
| `IT` | Serie A (Italy) | Italian |
| `EN` | Premier League (England) | English |
| `ES` | LaLiga (Spain) | Spanish |
| `DE` | Bundesliga (Germany) | German |
| `FR` | Ligue 1 (France) | French |
| `PT` | Primeira Liga (Portugal) | Portuguese |
| `NL` | Eredivisie (Netherlands) | Dutch |
| `BE` | Pro League (Belgium) | Dutch |
| `TR` | Süper Lig (Turkey) | Turkish |
| `SC` | Premiership (Scotland) | English |
| `AT` | Bundesliga (Austria) | German |
| `GR` | Super League (Greece) | Greek |

The language can also be chosen on its own, for example French with the Belgian league. Nations League, Champions League, Europa League, Euros and World Cup are in every version.

`python3 tools/make_country_zips.py` makes one ready copy of the sketch for each country.

**Your league is not here?** Ask for it in the [comments of the article](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/#respond). It can be added when ESPN publishes its matches and standings. The Swiss Super League is out for now because ESPN stopped updating it in September 2025.

## 📦 Download the electronics

**[f1-football-dashboard-electronics.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/f1-football-dashboard-electronics.zip)** (0.3 MB): the Arduino sketch (Italian version, LVGL 9), the connection diagram and the connection guide (PDF).

**Hardware:** Waveshare ESP32-P4-WIFI6-Touch-LCD-7B with its speaker, 5 V USB-C power supply (at least 2 A).

⚠️ Use the Espressif esp32 core 3.3.x: the display library does not build with core 4.0. Write your WiFi network in `AppConfig.h` first.

## License

Code: [MIT](LICENSE) · guides, diagrams and images: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

Accented and Turkish letters come from [Montserrat](https://github.com/JulietaUla/Montserrat) and Greek letters from [Manrope](https://github.com/sharanda/manrope), both under the [SIL Open Font License 1.1](https://openfontlicense.org).

**Massimiliano Sandrin** · [eMGi.it](https://www.emgi.it/en/)
