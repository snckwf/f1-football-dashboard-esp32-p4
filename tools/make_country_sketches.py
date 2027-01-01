#!/usr/bin/env python3
"""Write one complete sketch for each country (two for Belgium), ready to download.

The sketches are the same except for three files:
    Paese.h    league and time zone        from COUNTRIES below
    Testi.h    texts in one language       from texts.txt
    Nazioni.h  names of the national teams from national_teams.txt

sport_p4/ is the Italian sketch and the source of all the other files.

    python3 tools/make_country_sketches.py           writes sport_p4/ and downloads/*.zip
    python3 tools/make_country_sketches.py --check   fails if they are not up to date
    python3 tools/make_country_sketches.py --dir X   writes the sketches as folders in X

To add a league: one line in COUNTRIES (ESPN code, tab of about 11 letters).
To add a language: one entry in LANGUAGES and one column in the two .txt files.
"""
import re
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / "tools"
SKETCH = ROOT / "sport_p4"
DOWNLOADS = ROOT / "downloads"

CET = "CET-1CEST,M3.5.0,M10.5.0/3"
UK = "GMT0BST,M3.5.0/1,M10.5.0"

# in the order of the columns; separator of the dates
LANGUAGES = {"it": "/", "en": "/", "es": "/", "de": ".", "fr": "/", "pt": "/", "nl": "-", "tr": ".", "el": "/"}

# file name, comment, country, ESPN code, tab, league, language, time zone
COUNTRIES = [
    ("italy", "Italy, Serie A", "Italia", "ita.1", "SERIE A", "Serie A", "it", CET),
    ("england", "England, Premier League", "England", "eng.1", "PREMIER L.", "Premier League", "en", UK),
    ("spain", "Spain, LaLiga", "España", "esp.1", "LALIGA", "LaLiga", "es", CET),
    ("germany", "Germany, Bundesliga", "Deutschland", "ger.1", "BUNDESLIGA", "Bundesliga", "de", CET),
    ("france", "France, Ligue 1", "France", "fra.1", "LIGUE 1", "Ligue 1", "fr", CET),
    ("portugal", "Portugal, Primeira Liga", "Portugal", "por.1", "1.ª LIGA", "Primeira Liga", "pt",
     "WET0WEST,M3.5.0/1,M10.5.0"),
    ("netherlands", "Netherlands, Eredivisie", "Nederland", "ned.1", "EREDIVISIE", "Eredivisie", "nl", CET),
    ("belgium", "Belgium (Dutch), Pro League", "België", "bel.1", "PRO LEAGUE", "Belgian Pro League", "nl", CET),
    ("belgium_french", "Belgium (French), Pro League", "Belgique", "bel.1", "PRO LEAGUE", "Belgian Pro League", "fr", CET),
    ("turkey", "Turkey, Süper Lig", "Türkiye", "tur.1", "SÜPER LİG", "Süper Lig", "tr", "<+03>-3"),
    ("scotland", "Scotland, Premiership", "Scotland", "sco.1", "PREMIERSHIP", "Scottish Premiership", "en", UK),
    ("austria", "Austria, Bundesliga", "Österreich", "aut.1", "BUNDESLIGA", "Österreichische Bundesliga", "de", CET),
    ("greece", "Greece, Super League", "Ελλάδα", "gre.1", "SUPER L.", "Super League Greece", "el",
     "EET-2EEST,M3.5.0/3,M10.5.0/4"),
]
# colours of the standings when ESPN gives none, one letter for each position
ZONES = {"ita.1": "CCCCEK...........RRR"}

ARTICLE = {
    "it": "https://www.emgi.it/2026/10/04/dashboard-formula-1-calcio-tempo-reale-esp32-p4-case-3d/#respond",
    "en": "https://www.emgi.it/en/2026/10/04/formula-1-football-dashboard-esp32-p4/#respond",
}
BAR = "=" * 76


def read(path):
    return path.read_text(encoding="utf-8")


def paese_h(c):
    _, label, country, slug, tab, league, lang, tz = c
    return f'''/* {BAR}
 *  Paese - the country of this sketch: {label}
 * {BAR[:-2]} */
#pragma once

static constexpr char PAESE_NOME[]     = "{country}";
static constexpr char LEGA_SLUG[]      = "{slug}";              /* ESPN code            */
static constexpr char LEGA_TAB[]       = "{tab}";
static constexpr char LEGA_NOME[]      = "{league}";
/* POSIX time zone, with daylight saving where there is one */
static constexpr char FUSO_ORARIO[]    = "{tz}";
static constexpr char CODICE_LINGUA[]  = "{lang}";                 /* of the web page      */
static constexpr char SEPARATORE_DATA  = '{LANGUAGES[lang]}';
/* Colours of the standings when ESPN gives none, one letter for each position:
 * C Champions, E Europa, K Conference, P relegation play-off, R relegation */
static constexpr char ZONE_RISERVA[]   = "{ZONES.get(slug, "")}";
/* "Is your league missing?": comments of the article */
static constexpr char RICHIESTE_URL[]  =
    "{ARTICLE.get(lang, ARTICLE["en"])}";
'''


def strings(text):
    return re.findall(r'"((?:[^"\\]|\\.)*)"', text)


def testi_h(lang):
    col = list(LANGUAGES).index(lang)
    out = [f"/* {BAR}", " *  Testi - every text shown on the display and on the web page",
           " *    TESTO(name, text)", " *", " *  The %s %u %d %lu must stay, in the same order.",
           " *  Texts starting with W_ go to the web page: no \" and no \\ inside.", f" * {BAR[:-2]} */"]
    for line in read(TOOLS / "texts.txt").split("*/", 1)[1].strip("\n").split("\n"):
        m = re.match(r"TESTO\((\w+), (.*)\)$", line)
        if m:
            cells = strings(m[2])
            spec = [re.findall(r"%[-0-9.]*l?[a-z]", x) for x in cells]
            if len(cells) != len(LANGUAGES) or any(s != spec[0] for s in spec):
                sys.exit(f"texts.txt: check the columns of {m[1]}")
            line = f'TESTO({m[1]}, "{cells[col]}")'
        elif line and not line.startswith("/*"):
            sys.exit(f"texts.txt: line not understood: {line}")
        out.append(line)
    return "\n".join(out) + "\n"


def nazioni_h(lang):
    col = list(LANGUAGES).index(lang)
    out = ["/* National teams: name used by ESPN, in ASCII -> name to show.",
           " * Names from Unicode CLDR, shortened where they are too long. */", "#pragma once", "",
           "struct Nazione { const char *espn; const char *nome; };", "static const Nazione NAZIONI[] = {"]
    for line in read(TOOLS / "national_teams.txt").split("*/", 1)[1].strip().split("\n"):
        cells = strings(line)
        if len(cells) != 1 + len(LANGUAGES):
            sys.exit(f"national_teams.txt: {line}")
        out.append(f'    {{ "{cells[0]}", "{cells[1 + col]}" }},')
    return "\n".join(out + ["};"]) + "\n"


def sketch(c):
    """file name -> content of the whole sketch of a country"""
    name = f"sport_p4_{c[0]}"
    files = {f.name: f.read_bytes() for f in sorted(SKETCH.iterdir()) if f.is_file()}
    files[f"{name}.ino"] = files.pop("sport_p4.ino")     # Arduino wants the name of the folder
    files["Paese.h"] = paese_h(c).encode()
    files["Testi.h"] = testi_h(c[6]).encode()
    files["Nazioni.h"] = nazioni_h(c[6]).encode()
    files["LICENSE.txt"] = (ROOT / "LICENSE").read_bytes()
    return name, files


def main():
    args = sys.argv[1:]
    check = args == ["--check"]
    italy = COUNTRIES[0]
    for name, text in (("Paese.h", paese_h(italy)), ("Testi.h", testi_h("it")), ("Nazioni.h", nazioni_h("it"))):
        path = SKETCH / name
        if check:
            if not path.exists() or read(path) != text:
                sys.exit(f"sport_p4/{name} is not up to date: run tools/make_country_sketches.py")
        else:
            path.write_text(text, encoding="utf-8", newline="\n")

    if len(args) == 2 and args[0] == "--dir":
        for c in COUNTRIES:
            name, files = sketch(c)
            folder = Path(args[1]) / name
            folder.mkdir(parents=True, exist_ok=True)
            for f, data in files.items():
                (folder / f).write_bytes(data)
        return

    DOWNLOADS.mkdir(exist_ok=True)
    for c in COUNTRIES:
        name, files = sketch(c)
        target = DOWNLOADS / f"{name}.zip"
        wanted = {f"{name}/{f}": data for f, data in sorted(files.items())}
        if target.exists():
            with zipfile.ZipFile(target) as z:
                if {i: z.read(i) for i in z.namelist()} == wanted:
                    continue
        if check:
            sys.exit(f"{target.name} is not up to date: run tools/make_country_sketches.py")
        with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as z:
            for f, data in wanted.items():
                z.writestr(zipfile.ZipInfo(f, (2027, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
        print(target.relative_to(ROOT))


main()
