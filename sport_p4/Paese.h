/* ============================================================================
 *  Paese - the country of this sketch: Italy, Serie A
 * ========================================================================== */
#pragma once

static constexpr char PAESE_NOME[]     = "Italia";
static constexpr char LEGA_SLUG[]      = "ita.1";              /* ESPN code            */
static constexpr char LEGA_TAB[]       = "SERIE A";
static constexpr char LEGA_NOME[]      = "Serie A";
/* POSIX time zone, with daylight saving where there is one */
static constexpr char FUSO_ORARIO[]    = "CET-1CEST,M3.5.0,M10.5.0/3";
static constexpr char CODICE_LINGUA[]  = "it";                 /* of the web page      */
static constexpr char SEPARATORE_DATA  = '/';
/* Colours of the standings when ESPN gives none, one letter for each position:
 * C Champions, E Europa, K Conference, P relegation play-off, R relegation */
static constexpr char ZONE_RISERVA[]   = "CCCCEK...........RRR";
/* "Is your league missing?": comments of the article */
static constexpr char RICHIESTE_URL[]  =
    "https://www.emgi.it/2026/10/04/dashboard-formula-1-calcio-tempo-reale-esp32-p4-case-3d/#respond";
