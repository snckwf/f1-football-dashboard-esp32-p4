#include "Etichette.h"

#include "AppConfig.h"

struct RigaTesto { const char *nome; const char *testo; };
static const RigaTesto TESTI[N_TESTI] = {
#define TESTO(nome, testo) { #nome, testo },
#include "Testi.h"
#undef TESTO
};

const char *trad(Testo t)      { return t < N_TESTI ? TESTI[t].testo : ""; }
const char *nomeTesto(Testo t) { return t < N_TESTI ? TESTI[t].nome : ""; }

/* ---- competitions --------------------------------------------------------- */
const char *compTab(uint8_t c)
{
    switch (c) {
        case 1: return "NATIONS";
        case 2: return "CHAMPIONS";
        case 3: return "EUROPA L.";
        case 4: return trad(TX_CT_EURO);
        case 5: return trad(TX_CT_MONDIALI);
        default: return LEGA_TAB;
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
        default: return LEGA_NOME;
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
