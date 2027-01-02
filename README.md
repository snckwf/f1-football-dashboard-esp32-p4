# Real-time Formula 1 and football dashboard on ESP32-P4

[![Real-time Formula 1 and football dashboard on ESP32-P4](images/cover.png)](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

A 7-inch touch screen for your desk with **live Formula 1** timing, standings and circuit map, and **live football** scores with match details. Goals, red cards, race starts and Safety Cars come with a sound made by the board itself. Public data sources, no account and no API key, plus a **web page** for the settings.

## 📖 [Read the full article on eMGi.it](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

Parts list, costs, 3D printed parts, assembly guide and settings are all there, in one complete download.

## 🌍 Download the sketch of your country

One complete Arduino sketch for each country, already set with its **league**, **language** and **time zone**. Download yours, unzip it and open the `.ino` file. They are also all together in the [electronics zip](#-download-the-electronics).

| Country | League | Language | Download |
|---|---|---|---|
| 🇮🇹 Italy | Serie A | Italian | [sport_p4_italy.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_italy.zip) |
| 🏴󠁧󠁢󠁥󠁮󠁧󠁿 England | Premier League | English | [sport_p4_england.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_england.zip) |
| 🇪🇸 Spain | LaLiga | Spanish | [sport_p4_spain.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_spain.zip) |
| 🇩🇪 Germany | Bundesliga | German | [sport_p4_germany.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_germany.zip) |
| 🇫🇷 France | Ligue 1 | French | [sport_p4_france.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_france.zip) |
| 🇵🇹 Portugal | Primeira Liga | Portuguese | [sport_p4_portugal.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_portugal.zip) |
| 🇳🇱 Netherlands | Eredivisie | Dutch | [sport_p4_netherlands.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_netherlands.zip) |
| 🇧🇪 Belgium | Pro League | Dutch | [sport_p4_belgium.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_belgium.zip) |
| 🇧🇪 Belgium | Pro League | French | [sport_p4_belgium_french.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_belgium_french.zip) |
| 🇹🇷 Turkey | Süper Lig | Turkish | [sport_p4_turkey.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_turkey.zip) |
| 🏴󠁧󠁢󠁳󠁣󠁴󠁿 Scotland | Premiership | English | [sport_p4_scotland.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_scotland.zip) |
| 🇦🇹 Austria | Bundesliga | German | [sport_p4_austria.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_austria.zip) |
| 🇬🇷 Greece | Super League | Greek | [sport_p4_greece.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/downloads/sport_p4_greece.zip) |

Formula 1, World Cup, Euros, Nations League, Champions League and Europa League are in every sketch, in the language of the country.

**Your league is not here?** Ask for it in the [comments of the article](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/#respond). It can be added when ESPN publishes its matches and standings. The Swiss Super League is out for now because ESPN stopped updating it in September 2025.

## 💻 Source code

[`sport_p4`](sport_p4) is the Italian sketch and the source of all the others: they differ only in `Paese.h`, `Testi.h` and `Nazioni.h`, written by [`tools/make_country_sketches.py`](tools/make_country_sketches.py). Every change is compiled by [GitHub Actions](.github/workflows/build.yml), which also lists the exact core, library versions and board options.

[![Build sketch](https://github.com/snckwf/f1-football-dashboard-esp32-p4/actions/workflows/build.yml/badge.svg)](https://github.com/snckwf/f1-football-dashboard-esp32-p4/actions/workflows/build.yml)

## 📶 WiFi setup

No need to write the network in the code:

1. At the first start the board opens its own protected access point and shows name, password, address and a QR code on the display.
2. Join it with your phone. If the page does not open by itself, go to the address on the display.
3. Choose your network (2.4 GHz), type its password and tap **Connect**. The network is saved only if the connection works.

To change network later, open `http://sport-p4.local`. If the saved network does not answer for 5 minutes the access point opens again, but the network stays saved and the board reconnects by itself when the router is back.

`WIFI_SSID` and `WIFI_PASSWORD` in `AppConfig.h` are optional: they are used only when no network has been saved.

## 📦 Download the electronics

**[f1-football-dashboard-electronics.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/f1-football-dashboard-electronics.zip)** (5.3 MB): the sketches of all 13 versions, with instructions, connection guide (PDF) and connection diagram in 9 languages.

1. Open `guides` and choose the folder of your language: 🇮🇹 Italiano, 🇬🇧 English, 🇪🇸 Español, 🇩🇪 Deutsch, 🇫🇷 Français, 🇵🇹 Português, 🇳🇱 Nederlands, 🇹🇷 Türkçe or 🇬🇷 Ελληνικά.
2. Follow `instructions.txt`: it lists the sketches by country and explains how to install the core and the libraries, set the board and upload.
3. Open `code` and load only the sketch of your country.

**Hardware:** Waveshare ESP32-P4-WIFI6-Touch-LCD-7B with its speaker, 5 V USB-C power supply (at least 2 A).

⚠️ Use the Espressif esp32 core 3.3.x: the display library does not build with core 4.0.

## License

Code: [MIT](LICENSE) · guides, diagrams and images: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

Accented and Turkish letters come from [Montserrat](https://github.com/JulietaUla/Montserrat) and Greek letters from [Manrope](https://github.com/sharanda/manrope), both under the [SIL Open Font License 1.1](https://openfontlicense.org).

**[eMGi.it](https://www.emgi.it/en/)**
