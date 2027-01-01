/* ============================================================================
 *  Lingue - country of the user: league, language and time zone
 *
 *  The country is chosen on the web page (http://sport-p4.local) and saved in
 *  NVS. Until then PAESE_PREDEFINITO of AppConfig.h is used.
 *
 *  To add a league: one line in PAESI (Lingue.cpp).
 *  To add a language: one value here and one column in Testi.h and Nazioni.h.
 * ========================================================================== */
#pragma once

#include <Arduino.h>

enum Lingua : uint8_t { L_IT = 0, L_EN, L_ES, L_DE, L_FR, L_PT, L_NL, L_TR, L_EL, N_LINGUE };
static constexpr uint8_t LINGUA_AUTO = 255;      /* the one of the country */

enum Testo : uint16_t {
#define TESTO(nome, ...) TX_##nome,
#include "Testi.h"
#undef TESTO
    N_TESTI
};

struct Paese {
    const char *codice;      /* two letters, the value saved in NVS       */
    const char *nome;        /* in its own language, for the web page     */
    const char *slug;        /* ESPN code of the league                   */
    const char *tab;         /* tab on the display, about 11 letters      */
    const char *campionato;  /* full name                                 */
    Lingua      lingua;
    const char *fuso;        /* POSIX time zone with daylight saving      */
};

extern const Paese   PAESI[];
extern const uint8_t N_PAESI;

/* country and language from the settings; called once at startup */
void         lingueBegin(const char *paese, uint8_t lingua);
const Paese &paese();
Lingua       lingua();
int          trovaPaese(const char *codice);       /* index in PAESI or -1 */

/* text in the current language. Never nullptr. */
const char *trad(Testo t);
const char *tradIn(Testo t, Lingua l);
/* name used as a key by the web page ("W_VOLUME") */
const char *nomeTesto(Testo t);
const char *nomeLingua(Lingua l);                  /* "Italiano"           */
const char *codiceLingua(Lingua l);                /* "it"                 */

/* competitions: 0 = league of the country, then the same cups for everybody */
const char *compSlug(uint8_t c);
const char *compTab(uint8_t c);
const char *compNome(uint8_t c);

/* codes kept in the data ("FT", "HT", "Practice 1"...) -> text to show;
 * anything else comes back unchanged */
const char *tradStato(const char *codice);
const char *tradSessione(const char *nome);

/* vsnprintf/strncpy can cut a UTF-8 letter in half: removes the stump */
void tagliaUtf8(char *s);
