#!/usr/bin/env python3
"""Make one ready-to-open copy of the sketch for each country.

The code is the same for everybody: only PAESE_PREDEFINITO in AppConfig.h changes.
Usage:  python3 tools/make_country_zips.py [output folder]     (default: dist)
"""
import re
import sys
import zipfile
from pathlib import Path

SKETCH = Path(__file__).resolve().parent.parent / "sport_p4"
OUT = Path(sys.argv[1] if len(sys.argv) > 1 else "dist")

NAMES = {
    "IT": "Italy_Serie_A", "EN": "England_Premier_League", "ES": "Spain_LaLiga",
    "DE": "Germany_Bundesliga", "FR": "France_Ligue_1", "PT": "Portugal_Primeira_Liga",
    "NL": "Netherlands_Eredivisie", "BE": "Belgium_Pro_League", "TR": "Turkey_Super_Lig",
    "SC": "Scotland_Premiership", "AT": "Austria_Bundesliga", "GR": "Greece_Super_League",
}

table = (SKETCH / "Lingue.cpp").read_text(encoding="utf-8")
codes = re.findall(r'^\s*\{ "([A-Z]{2})",.*"[a-z]{3}\.1"', table, re.M)
if set(codes) != set(NAMES):
    sys.exit(f"Lingue.cpp and this script list different countries: {set(codes) ^ set(NAMES)}")

OUT.mkdir(parents=True, exist_ok=True)
for code in codes:
    target = OUT / f"sport_p4_{NAMES[code]}.zip"
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as z:
        for f in sorted(SKETCH.iterdir()):
            data = f.read_bytes()
            if f.name == "AppConfig.h":
                data, n = re.subn(rb'(#define PAESE_PREDEFINITO\s+)"[A-Z]{2}"', rb'\1"' + code.encode() + b'"', data)
                if n != 1:
                    sys.exit("PAESE_PREDEFINITO not found in AppConfig.h")
            z.writestr(f"sport_p4/{f.name}", data)
    print(target)
