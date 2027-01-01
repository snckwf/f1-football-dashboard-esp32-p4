/* ============================================================================
 *  Etichette - texts of the display and of the web page (the words are in
 *  Testi.h) and names of the competitions. League and time zone: Paese.h
 * ========================================================================== */
#pragma once

#include <Arduino.h>

enum Testo : uint16_t {
#define TESTO(nome, testo) TX_##nome,
#include "Testi.h"
#undef TESTO
    N_TESTI
};

const char *trad(Testo t);
/* name used as a key by the web page ("W_VOLUME") */
const char *nomeTesto(Testo t);

/* competitions: 0 = national league, then the cups */
const char *compTab(uint8_t c);
const char *compNome(uint8_t c);

/* codes kept in the data ("FT", "HT", "Practice 1"...) -> text to show;
 * anything else comes back unchanged */
const char *tradStato(const char *codice);
const char *tradSessione(const char *nome);

/* vsnprintf/strncpy can cut a UTF-8 letter in half: removes the stump */
void tagliaUtf8(char *s);
