#include "Lingue.h"

#include "AppConfig.h"

#define FUSO_CET "CET-1CEST,M3.5.0,M10.5.0/3"
#define FUSO_UK  "GMT0BST,M3.5.0/1,M10.5.0"

const Paese PAESI[] = {
    { "IT", "Italia",         "ita.1", "SERIE A",     "Serie A",               L_IT,  FUSO_CET },
    { "EN", "England",        "eng.1", "PREMIER L.",  "Premier League",        L_EN, FUSO_UK  },
    { "ES", "España",         "esp.1", "LALIGA",      "LaLiga",                L_ES,  FUSO_CET },
    { "DE", "Deutschland",    "ger.1", "BUNDESLIGA",  "Bundesliga",            L_DE, FUSO_CET },
    { "FR", "France",         "fra.1", "LIGUE 1",     "Ligue 1",               L_FR,  FUSO_CET },
    { "PT", "Portugal",       "por.1", "1.ª LIGA",    "Primeira Liga",         L_PT,  "WET0WEST,M3.5.0/1,M10.5.0" },
    { "NL", "Nederland",      "ned.1", "EREDIVISIE",  "Eredivisie",            L_NL,  FUSO_CET },
    { "BE", "België",         "bel.1", "PRO LEAGUE",  "Belgian Pro League",    L_NL,  FUSO_CET },
    { "TR", "Türkiye",        "tur.1", "SÜPER LİG",   "Süper Lig",    L_TR,  "<+03>-3" },
    { "SC", "Scotland",       "sco.1", "PREMIERSHIP", "Scottish Premiership",  L_EN, FUSO_UK  },
    { "AT", "Österreich",     "aut.1", "BUNDESLIGA",  "Österreichische Bundesliga", L_DE, FUSO_CET },
    { "GR", "Ελλάδα",         "gre.1", "SUPER L.",    "Super League Greece",   L_EL,  "EET-2EEST,M3.5.0/3,M10.5.0/4" },
};
const uint8_t N_PAESI = sizeof(PAESI) / sizeof(PAESI[0]);

struct RigaTesto { const char *nome; const char *t[N_LINGUE]; };
static const RigaTesto TESTI[N_TESTI] = {
#define TESTO(nome, ...) { #nome, { __VA_ARGS__ } },
#include "Testi.h"
#undef TESTO
};

static uint8_t s_paese  = 0;
static Lingua  s_lingua = L_EN;

int trovaPaese(const char *codice)
{
    for (uint8_t i = 0; i < N_PAESI; ++i) if (strcasecmp(PAESI[i].codice, codice) == 0) return i;
    return -1;
}

void lingueBegin(const char *cod, uint8_t l)
{
    int p = trovaPaese(cod);
    if (p < 0) p = trovaPaese(PAESE_PREDEFINITO);
    s_paese  = p < 0 ? 0 : (uint8_t)p;
    s_lingua = l < N_LINGUE ? (Lingua)l : PAESI[s_paese].lingua;
    Serial.printf("[COUNTRY] %s, %s, language %s\n", paese().codice, paese().slug, codiceLingua(s_lingua));
}

const Paese &paese() { return PAESI[s_paese]; }
Lingua       lingua() { return s_lingua; }

const char *tradIn(Testo t, Lingua l)
{
    if (t >= N_TESTI || l >= N_LINGUE) return "";
    const char *s = TESTI[t].t[l];
    if (s == nullptr) s = TESTI[t].t[L_EN];       /* column not filled in yet */
    return s != nullptr ? s : "";
}
const char *trad(Testo t) { return tradIn(t, s_lingua); }
const char *nomeTesto(Testo t) { return t < N_TESTI ? TESTI[t].nome : ""; }

const char *nomeLingua(Lingua l)
{
    static const char *const N[N_LINGUE] = {
        "Italiano", "English", "Español", "Deutsch", "Français", "Português", "Nederlands", "Türkçe", "Ελληνικά" };
    return l < N_LINGUE ? N[l] : "";
}
const char *codiceLingua(Lingua l)
{
    static const char *const C[N_LINGUE] = { "it", "en", "es", "de", "fr", "pt", "nl", "tr", "el" };
    return l < N_LINGUE ? C[l] : "en";
}

/* ---- competitions --------------------------------------------------------- */
const char *compSlug(uint8_t c)
{
    return c == 0 || c >= CALCIO_COMP_COUNT ? paese().slug : CALCIO_SLUG[c];
}
const char *compTab(uint8_t c)
{
    switch (c) {
        case 1: return "NATIONS";
        case 2: return "CHAMPIONS";
        case 3: return "EUROPA L.";
        case 4: return trad(TX_CT_EURO);
        case 5: return trad(TX_CT_MONDIALI);
        default: return paese().tab;
    }
}
const char *compNome(uint8_t c)
{
    switch (c) {
        case 1: return "UEFA Nations League";
        case 2: return "UEFA Champions League";
        case 3: return "UEFA Europa League";
        case 4: return trad(TX_CN_EURO);
        case 5: return trad(TX_CN_MONDIALI);
        default: return paese().campionato;
    }
}

/* ---- codes kept in the data ----------------------------------------------- */
struct Codice { const char *cod; Testo t; };

static const char *cerca(const Codice *v, size_t n, const char *s)
{
    if (s == nullptr) return "";
    for (size_t i = 0; i < n; ++i) if (strcmp(v[i].cod, s) == 0) return trad(v[i].t);
    return s;
}

const char *tradStato(const char *s)
{
    static const Codice V[] = {
        { "FT", TX_S_FT }, { "AET", TX_S_AET }, { "PENS", TX_S_PENS }, { "HT", TX_S_HT },
        { "PPD", TX_S_PPD }, { "CANC", TX_S_CANC }, { "SUSP", TX_S_SUSP }, { "HALF TIME", TX_D_INTERVALLO },
    };
    return cerca(V, sizeof(V) / sizeof(V[0]), s);
}

const char *tradSessione(const char *s)
{
    static const Codice V[] = {
        { "Practice 1", TX_F_PROVE1 }, { "Practice 2", TX_F_PROVE2 }, { "Practice 3", TX_F_PROVE3 },
        { "Qualifying", TX_F_QUALI }, { "RACE", TX_F_GARA }, { "Race", TX_F_GARA },
    };
    return cerca(V, sizeof(V) / sizeof(V[0]), s);
}

void tagliaUtf8(char *s)
{
    const size_t n = strlen(s);
    size_t i = n;
    while (i > 0 && ((uint8_t)s[i - 1] & 0xC0) == 0x80) --i;     /* continuation bytes */
    if (i == 0) return;
    const uint8_t c = (uint8_t)s[i - 1];
    const size_t vuoi = c < 0x80 ? 1 : (c >= 0xF0 ? 4 : (c >= 0xE0 ? 3 : 2));
    if (n - (i - 1) < vuoi) s[i - 1] = 0;
}
