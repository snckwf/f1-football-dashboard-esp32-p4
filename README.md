# Real-time Formula 1 and football dashboard on ESP32-P4

[![Real-time Formula 1 and football dashboard on ESP32-P4](images/cover.png)](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

A 7-inch touch screen for your desk with **live Formula 1** timing, standings and circuit map, and **live football** scores with match details. Goals, red cards, race starts and Safety Cars come with a sound made by the board itself. Public data sources, no account and no API key, plus a **web page** for the settings.

## 📖 [Read the full article on eMGi.it](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

Parts list, costs, 3D printed parts, assembly guide and settings are all there, in one complete download.

## 💻 Source code

The Arduino sketch is in [`sport_p4`](sport_p4): open `sport_p4/sport_p4.ino`. Every change is compiled by [GitHub Actions](.github/workflows/build.yml), which also lists the exact core, library versions and board options.

[![Build sketch](https://github.com/snckwf/f1-football-dashboard-esp32-p4/actions/workflows/build.yml/badge.svg)](https://github.com/snckwf/f1-football-dashboard-esp32-p4/actions/workflows/build.yml)

## 📶 WiFi setup

No need to write the network in the code:

1. At the first start the board opens its own protected access point and shows name, password, address and a QR code on the display.
2. Join it with your phone. If the page does not open by itself, go to the address on the display.
3. Choose your network (2.4 GHz), type its password and tap **Connect**. The network is saved only if the connection works.

To change network later, open `http://sport-p4.local`. If the saved network does not answer for 5 minutes the access point opens again, but the network stays saved and the board reconnects by itself when the router is back.

`WIFI_SSID` and `WIFI_PASSWORD` in `AppConfig.h` are optional: they are used only when no network has been saved.

## 📦 Download the electronics

**[f1-football-dashboard-electronics.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/f1-football-dashboard-electronics.zip)** (0.3 MB): the Arduino sketch (26 files, LVGL 9), the connection diagram and the connection guide (PDF).

**Hardware:** Waveshare ESP32-P4-WIFI6-Touch-LCD-7B with its speaker, 5 V USB-C power supply (at least 2 A).

⚠️ Use the Espressif esp32 core 3.3.x: the display library does not build with core 4.0.

## License

Code: [MIT](LICENSE) · guides, diagrams and images: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

**Massimiliano Sandrin** · [eMGi.it](https://www.emgi.it/en/)
