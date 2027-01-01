# Real-time Formula 1 and football dashboard on ESP32-P4

[![Real-time Formula 1 and football dashboard on ESP32-P4](images/cover.png)](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

A 7-inch touch screen for your desk with **live Formula 1** timing, standings and circuit map, and **live football** scores with match details. Goals, red cards, race starts and Safety Cars come with a sound made by the board itself. Public data sources, no account and no API key, plus a **web page** for the settings.

## 📖 [Read the full article on eMGi.it](https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/)

Parts list, costs, 3D printed parts, assembly guide and settings are all there, in one complete download.

## 📦 Download the electronics

**[f1-football-dashboard-electronics.zip](https://github.com/snckwf/f1-football-dashboard-esp32-p4/raw/main/f1-football-dashboard-electronics.zip)** (0.3 MB): the Arduino sketch (26 files, LVGL 9), the connection diagram and the connection guide (PDF).

**Hardware:** Waveshare ESP32-P4-WIFI6-Touch-LCD-7B with its speaker, 5 V USB-C power supply (at least 2 A).

⚠️ Use the Espressif esp32 core 3.3.x: the display library does not build with core 4.0. Write your WiFi network in `AppConfig.h` first.

## License

Code: [MIT](LICENSE) · guides, diagrams and images: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

**Massimiliano Sandrin** · [eMGi.it](https://www.emgi.it/en/)
