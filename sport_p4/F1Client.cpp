/* ============================================================================
 *  F1Client - Jolpica (https://api.jolpi.ca/ergast/f1/), no API key
 *
 *  Drivers' standings, constructors' standings, result of the last race and
 *  calendar of the next GP (also used by the live task to know when to
 *  connect). Jolpica limit: few requests per second, so the
 *  calls are spaced out.
 *
 *  Season change: from January until the first race the new season is empty.
 *  The standings answer 200 with an empty list, last/results answers 404. That is
 *  not an error: the previous season is downloaded (once) and shown instead.
 * ========================================================================== */
#include <ArduinoJson.h>
#include "PsramJson.h"
#include <HTTPClient.h>

#include "AppConfig.h"
#include "Clients.h"
#include "DataModel.h"
#include "Etichette.h"
#include "esp_heap_caps.h"

static const char BASE[] = "https://api.jolpi.ca/ergast/f1/";

enum Esito : uint8_t {
    ESITO_ERRORE,      /* network, HTTP or JSON error: retry soon          */
    ESITO_VUOTO,       /* valid answer, but the season has no data yet     */
    ESITO_OK
};

static F1Dati *s_nuovo = nullptr;   /* working copy in PSRAM */

/* anno: "current" or the year of the season. codice: HTTP code, if requested */
static bool scarica(const char *anno, const char *percorso, JsonDocument &doc, int *codice = nullptr)
{
    String body;
    const int code = httpGet(String(BASE) + anno + "/" + percorso, body);
    if (codice != nullptr) *codice = code;
    if (code != HTTP_CODE_OK) {
        Serial.printf("[F1] %s/%s HTTP %d\n", anno, percorso, code);
        return false;
    }
    DeserializationError err = deserializeJson(doc, body, DeserializationOption::NestingLimit(40));
    if (err) {
        Serial.printf("[F1] %s/%s JSON %s\n", anno, percorso, err.c_str());
        return false;
    }
    return true;
}

static void copia(char *dst, size_t n, const char *src)
{
    asciiFold(src != nullptr ? src : "", dst, n);
}

/* ---------------------------------------------------------------------------
 *  Drivers' standings
 * ------------------------------------------------------------------------- */
/* annoApi: the year "current" stands for, as told by the API (0 = unknown) */
static Esito leggiPiloti(F1Dati &d, const char *anno, int *annoApi)
{
    JsonDocument doc(PSRAM_JSON);
    if (!scarica(anno, "driverStandings.json", doc)) return ESITO_ERRORE;
    JsonObject tabella = doc["MRData"]["StandingsTable"];
    if (!tabella["StandingsLists"].is<JsonArray>()) return ESITO_ERRORE;
    if (annoApi != nullptr) *annoApi = atoi(tabella["season"] | "0");
    JsonObject lista = tabella["StandingsLists"][0];
    if (lista["DriverStandings"].size() == 0) return ESITO_VUOTO;
    copia(d.stagione, sizeof(d.stagione), lista["season"] | "");
    d.round = (uint8_t)atoi(lista["round"] | "0");
    d.nPiloti = 0;
    for (JsonObject s : lista["DriverStandings"].as<JsonArray>()) {
        if (d.nPiloti >= 26) break;
        F1PilotaClass &p = d.piloti[d.nPiloti++];
        p.pos      = (uint8_t)atoi(s["position"] | "0");
        p.punti    = atof(s["points"] | "0");
        p.vittorie = (uint8_t)atoi(s["wins"] | "0");
        copia(p.codice,  sizeof(p.codice),  s["Driver"]["code"] | "---");
        copia(p.cognome, sizeof(p.cognome), s["Driver"]["familyName"] | "");
        copia(p.team,    sizeof(p.team),    s["Constructors"][0]["name"] | "");
        p.colore = coloreTeam(s["Constructors"][0]["constructorId"] | "");
        if (p.pos == 0) p.pos = d.nPiloti;
    }
    return ESITO_OK;
}

/* ---------------------------------------------------------------------------
 *  Constructors' standings
 * ------------------------------------------------------------------------- */
static Esito leggiTeam(F1Dati &d, const char *anno)
{
    JsonDocument doc(PSRAM_JSON);
    if (!scarica(anno, "constructorStandings.json", doc)) return ESITO_ERRORE;
    JsonObject tabella = doc["MRData"]["StandingsTable"];
    if (!tabella["StandingsLists"].is<JsonArray>()) return ESITO_ERRORE;
    JsonObject lista = tabella["StandingsLists"][0];
    if (lista["ConstructorStandings"].size() == 0) return ESITO_VUOTO;
    copia(d.stagioneTeam, sizeof(d.stagioneTeam), lista["season"] | "");
    d.roundTeam = (uint8_t)atoi(lista["round"] | "0");
    d.nTeam = 0;
    for (JsonObject s : lista["ConstructorStandings"].as<JsonArray>()) {
        if (d.nTeam >= 12) break;
        F1TeamClass &t = d.team[d.nTeam++];
        t.pos      = (uint8_t)atoi(s["position"] | "0");
        t.punti    = atof(s["points"] | "0");
        t.vittorie = (uint8_t)atoi(s["wins"] | "0");
        copia(t.nome, sizeof(t.nome), s["Constructor"]["name"] | "");
        t.colore = coloreTeam(s["Constructor"]["constructorId"] | "");
        if (t.pos == 0) t.pos = d.nTeam;
    }
    return ESITO_OK;
}

/* ---------------------------------------------------------------------------
 *  Last race
 * ------------------------------------------------------------------------- */
/* true if the driver is out: retired, disqualified, not started */
static bool traduciStato(const char *st, char *out, size_t n)
{
    if (st == nullptr || *st == 0)              { snprintf(out, n, "--"); return false; }
    if (strncmp(st, "+", 1) == 0) {
        /* "+1 Lap", "+2 Laps" */
        const int giri = atoi(st + 1);
        snprintf(out, n, trad(giri == 1 ? TX_R_GIRO : TX_R_GIRI), giri);
        return false;
    }
    if (strstr(st, "Lapped"))                   { snprintf(out, n, "%s", trad(TX_R_DOPPIATO)); return false; }
    if (strstr(st, "Disqualified"))             { snprintf(out, n, "%s", trad(TX_R_SQUAL)); return true; }
    if (strstr(st, "Did not start") || strstr(st, "Withdrew")) { snprintf(out, n, "%s", trad(TX_R_DNS)); return true; }
    if (strstr(st, "Finished"))                 { snprintf(out, n, "%s", trad(TX_R_ARRIVATO)); return false; }
    if (strcmp(st, "Retired") == 0)             { snprintf(out, n, "%s", trad(TX_RIT)); return true; }
    snprintf(out, n, trad(TX_R_RIT), st);
    return true;
}

/* With no race run yet Jolpica answers 404 ("Race round not found"). It counts
 * as "empty" only if the standings are empty too: otherwise it is an error. */
static Esito leggiUltimaGara(F1Dati &d, const char *anno, bool stagioneVuota)
{
    JsonDocument doc(PSRAM_JSON);
    int code = 0;
    if (!scarica(anno, "last/results.json", doc, &code))
        return (code == HTTP_CODE_NOT_FOUND && stagioneVuota) ? ESITO_VUOTO : ESITO_ERRORE;
    JsonObject tabella = doc["MRData"]["RaceTable"];
    if (!tabella["Races"].is<JsonArray>()) return ESITO_ERRORE;
    JsonObject gara = tabella["Races"][0];
    if (gara["Results"].size() == 0) return ESITO_VUOTO;
    copia(d.garaStagione, sizeof(d.garaStagione), gara["season"] | "");

    char nome[64];
    copia(nome, sizeof(nome), gara["raceName"] | "");
    /* "Azerbaijan Grand Prix" -> "Azerbaijan GP" */
    char *gp = strstr(nome, "Grand Prix");
    if (gp != nullptr) { gp[0] = 'G'; gp[1] = 'P'; memmove(gp + 2, gp + 10, strlen(gp + 10) + 1); }
    snprintf(d.garaNome, sizeof(d.garaNome), "%s", nome);
    copia(d.garaData, sizeof(d.garaData), gara["date"] | "");

    d.nRis = 0;
    for (JsonObject r : gara["Results"].as<JsonArray>()) {
        if (d.nRis >= 26) break;
        F1Risultato &x = d.ris[d.nRis++];
        x.pos     = (uint8_t)atoi(r["position"] | "0");
        x.fuori   = false;
        x.griglia = (uint8_t)atoi(r["grid"] | "0");
        x.giri    = (uint8_t)atoi(r["laps"] | "0");
        x.punti   = atof(r["points"] | "0");
        copia(x.codice,  sizeof(x.codice),  r["Driver"]["code"] | "---");
        copia(x.cognome, sizeof(x.cognome), r["Driver"]["familyName"] | "");
        copia(x.team,    sizeof(x.team),    r["Constructor"]["name"] | "");
        x.colore = coloreTeam(r["Constructor"]["constructorId"] | "");
        x.giroVeloce = strcmp(r["FastestLap"]["rank"] | "", "1") == 0;
        const char *tempo = r["Time"]["time"] | "";
        if (tempo[0] != 0) copia(x.tempo, sizeof(x.tempo), tempo);
        else               x.fuori = traduciStato(r["status"] | "", x.tempo, sizeof(x.tempo));
    }
    return ESITO_OK;
}

/* ---------------------------------------------------------------------------
 *  Next GP and session times
 * ------------------------------------------------------------------------- */
static void aggiungiSessione(F1Dati &d, const char *nome, JsonObject s)
{
    if (s.isNull() || d.nSessioni >= 6) return;
    char iso[32];
    snprintf(iso, sizeof(iso), "%sT%s", s["date"] | "", s["time"] | "00:00:00Z");
    const time_t t = parseIsoUtc(iso);
    if (t == 0) return;
    F1Sessione &x = d.sessioni[d.nSessioni++];
    snprintf(x.nome, sizeof(x.nome), "%s", nome);
    x.inizio = t;
}

static bool leggiProssimo(F1Dati &d)
{
    JsonDocument doc(PSRAM_JSON);
    if (!scarica("current", "next.json", doc)) return false;
    d.nSessioni = 0;
    d.prossimoNome[0] = 0;
    d.prossimoLuogo[0] = 0;
    JsonObject g = doc["MRData"]["RaceTable"]["Races"][0];
    if (g.isNull()) return true;   /* season over or calendar not published yet */

    char nome[64];
    copia(nome, sizeof(nome), g["raceName"] | "");
    char *gp = strstr(nome, "Grand Prix");
    if (gp != nullptr) { gp[0] = 'G'; gp[1] = 'P'; memmove(gp + 2, gp + 10, strlen(gp + 10) + 1); }
    snprintf(d.prossimoNome, sizeof(d.prossimoNome), "%s", nome);

    char luogo[64];
    char loc[40], paese[40];
    copia(loc,   sizeof(loc),   g["Circuit"]["Location"]["locality"] | "");
    copia(paese, sizeof(paese), g["Circuit"]["Location"]["country"] | "");
    snprintf(luogo, sizeof(luogo), "%s, %s", loc, paese);
    snprintf(d.prossimoLuogo, sizeof(d.prossimoLuogo), "%s", luogo);

    aggiungiSessione(d, "Practice 1",  g["FirstPractice"]);
    aggiungiSessione(d, "Practice 2",  g["SecondPractice"]);
    aggiungiSessione(d, "Practice 3",  g["ThirdPractice"]);
    aggiungiSessione(d, "Sprint Q.",   g["SprintQualifying"].isNull() ? g["SprintShootout"] : g["SprintQualifying"]);
    aggiungiSessione(d, "Sprint",      g["Sprint"]);
    aggiungiSessione(d, "Qualifying",  g["Qualifying"]);
    JsonObject gara = g;
    if (d.nSessioni < 6) {
        char iso[32];
        snprintf(iso, sizeof(iso), "%sT%s", gara["date"] | "", gara["time"] | "00:00:00Z");
        const time_t t = parseIsoUtc(iso);
        if (t != 0) {
            F1Sessione &x = d.sessioni[d.nSessioni++];
            snprintf(x.nome, sizeof(x.nome), "RACE");
            x.inizio = t;
        }
    }
    /* in chronological order (the sprint weekend mixes up the order) */
    for (uint8_t i = 1; i < d.nSessioni; ++i) {
        F1Sessione x = d.sessioni[i];
        int j = i - 1;
        while (j >= 0 && d.sessioni[j].inizio > x.inizio) { d.sessioni[j + 1] = d.sessioni[j]; --j; }
        d.sessioni[j + 1] = x;
    }
    return true;
}

/* ---------------------------------------------------------------------------
 *  Full cycle
 * ------------------------------------------------------------------------- */
static void pausa() { vTaskDelay(pdMS_TO_TICKS(400)); }

/* true if the block already holds data of that season: no need to ask again */
static bool giaPresente(uint8_t n, const char *stagione, const char *anno)
{
    return n > 0 && strcmp(stagione, anno) == 0;
}

/* Blocks still empty in the new season: previous season. A season that is over no
 * longer changes, so each block is downloaded once per boot (s_precXxx = year
 * already downloaded) and then only "current" is asked. */
static bool completaConPrecedente(F1Dati &d, int annoNuovo, Esito piloti, Esito team, Esito gara)
{
    static int s_precPiloti = 0, s_precTeam = 0, s_precGara = 0;
    const int prec = annoNuovo - 1;
    char anno[12];
    snprintf(anno, sizeof(anno), "%d", prec);
    bool ok = true;

    if (piloti == ESITO_VUOTO) {
        if (s_precPiloti != prec || !giaPresente(d.nPiloti, d.stagione, anno)) {
            pausa();
            if (leggiPiloti(d, anno, nullptr) == ESITO_OK) s_precPiloti = prec;
            else ok = false;
        }
        d.pilotiPrec = giaPresente(d.nPiloti, d.stagione, anno);
    }
    if (team == ESITO_VUOTO) {
        if (s_precTeam != prec || !giaPresente(d.nTeam, d.stagioneTeam, anno)) {
            pausa();
            if (leggiTeam(d, anno) == ESITO_OK) s_precTeam = prec;
            else ok = false;
        }
        d.teamPrec = giaPresente(d.nTeam, d.stagioneTeam, anno);
    }
    if (gara == ESITO_VUOTO) {
        if (s_precGara != prec || !giaPresente(d.nRis, d.garaStagione, anno)) {
            pausa();
            if (leggiUltimaGara(d, anno, false) == ESITO_OK) s_precGara = prec;
            else ok = false;
        }
        d.garaPrec = giaPresente(d.nRis, d.garaStagione, anno);
    }
    return ok;
}

static bool pollF1Once()
{
    if (dataLock(500)) { memcpy(s_nuovo, g_f1, sizeof(F1Dati)); dataUnlock(); }
    else return false;

    int annoApi = 0;
    const Esito piloti = leggiPiloti(*s_nuovo, "current", &annoApi);
    if (piloti == ESITO_OK) s_nuovo->pilotiPrec = false;
    pausa();
    const Esito team = leggiTeam(*s_nuovo, "current");
    if (team == ESITO_OK) s_nuovo->teamPrec = false;
    pausa();
    const Esito gara = leggiUltimaGara(*s_nuovo, "current", piloti == ESITO_VUOTO);
    if (gara == ESITO_OK) s_nuovo->garaPrec = false;
    pausa();
    bool ok = leggiProssimo(*s_nuovo);
    ok &= piloti != ESITO_ERRORE && team != ESITO_ERRORE && gara != ESITO_ERRORE;

    if (piloti == ESITO_VUOTO || team == ESITO_VUOTO || gara == ESITO_VUOTO) {
        if (annoApi > 2000) ok &= completaConPrecedente(*s_nuovo, annoApi, piloti, team, gara);
        else ok = false;        /* year unknown: retry */
    }

    if (dataLock(1000)) {
        s_nuovo->ok = ok || g_f1->ok;
        s_nuovo->versione = g_f1->versione + 1;
        memcpy(g_f1, s_nuovo, sizeof(F1Dati));
        dataUnlock();
    }
    Serial.printf("[F1] Jolpica %s: %u drivers (%s), %u teams (%s), last race %s %s, next %s\n",
                  ok ? "ok" : "partial", s_nuovo->nPiloti, s_nuovo->stagione,
                  s_nuovo->nTeam, s_nuovo->stagioneTeam,
                  s_nuovo->garaNome, s_nuovo->garaStagione, s_nuovo->prossimoNome);
    return ok;
}

/* true if a race or sprint finished less than 4 hours ago: the official results
 * reach Jolpica a few tens of minutes late */
static bool garaAppenaFinita()
{
    bool si = false;
    const time_t ora = time(nullptr);
    if (dataLock(200)) {
        for (uint8_t i = 0; i < g_f1->nSessioni; ++i) {
            const F1Sessione &s = g_f1->sessioni[i];
            if ((strcmp(s.nome, "RACE") == 0 || strcmp(s.nome, "Sprint") == 0) &&
                ora > s.inizio + 3600 && ora < s.inizio + 6 * 3600) si = true;
        }
        dataUnlock();
    }
    return si;
}

void f1Task(void *arg)
{
    (void)arg;
    s_nuovo = static_cast<F1Dati *>(heap_caps_calloc(1, sizeof(F1Dati), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (s_nuovo == nullptr) s_nuovo = static_cast<F1Dati *>(calloc(1, sizeof(F1Dati)));

    uint32_t ultimo = 0;
    bool ultimoOk = false;
    while (true) {
        if (!reteOk()) { vTaskDelay(pdMS_TO_TICKS(2000)); continue; }
        uint32_t periodo = F1_JOLPICA_MS;
        if (!ultimoOk) periodo = 120000;                       /* error: retry in 2 min */
        else if (garaAppenaFinita()) periodo = F1_JOLPICA_POSTGARA_MS;
        if (ultimo == 0 || millis() - ultimo >= periodo) {
            ultimoOk = pollF1Once();
            ultimo = millis();
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
