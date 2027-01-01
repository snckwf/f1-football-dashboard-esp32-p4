#include "WifiSetup.h"

#include <DNSServer.h>
#include <Preferences.h>
#include <WiFi.h>

#if CONFIG_ESP_HOSTED_ENABLED
#include "esp32-hal-hosted.h"
#endif

#include "AppConfig.h"
#include "DataModel.h"
#include "Notify.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/* saved as a single blob: name and password can never get out of step */
struct Credenziali {
    char ssid[33];
    char password[65];
};

static constexpr uint32_t PROVA_MS         = 25000;    /* new network from the page   */
static constexpr uint32_t RITENTA_MS       = 60000;    /* known network, AP free      */
static constexpr uint32_t RITENTA_USO_MS   = 300000;   /* known network, AP in use    */
static constexpr uint32_t RITENTA_DURATA_MS = 15000;

static SemaphoreHandle_t s_mutex = nullptr;
static WifiStato         s_stato;              /* protected by s_mutex */
static Credenziali       s_richiesta;          /* protected by s_mutex */
static bool              s_provaChiesta = false;
static bool              s_scanChiesta  = false;
static volatile bool     s_apAperto     = false;
static volatile uint32_t s_usoMs        = 0;
static volatile uint8_t  s_motivo       = 0;   /* reason of the last disconnection */

/* used only by the WiFi task (and by setup() before it starts) */
static Credenziali s_attuale;
static uint32_t    s_cadutaMs   = 0;
static uint32_t    s_ritentaMs  = 0;
static DNSServer   s_dns;

static void blocca()  { xSemaphoreTake(s_mutex, portMAX_DELAY); }
static void sblocca() { xSemaphoreGive(s_mutex); }

/* ---------------------------------------------------------------------------
 *  Saved network
 * ------------------------------------------------------------------------- */
static void caricaCredenziali()
{
    memset(&s_attuale, 0, sizeof(s_attuale));
    Preferences p;
    if (p.begin("sport_wifi", true)) {
        if (p.isKey("rete") &&
            p.getBytes("rete", &s_attuale, sizeof(s_attuale)) != sizeof(s_attuale)) {
            memset(&s_attuale, 0, sizeof(s_attuale));
        }
        p.end();
    }
    s_attuale.ssid[sizeof(s_attuale.ssid) - 1] = '\0';
    s_attuale.password[sizeof(s_attuale.password) - 1] = '\0';
    if (s_attuale.ssid[0] != '\0') {
        Serial.printf("[WIFI] saved network: %s\n", s_attuale.ssid);
        return;
    }
    if (WIFI_SSID[0] != '\0' && strcmp(WIFI_SSID, "YOUR_NETWORK") != 0) {
        snprintf(s_attuale.ssid, sizeof(s_attuale.ssid), "%s", WIFI_SSID);
        snprintf(s_attuale.password, sizeof(s_attuale.password), "%s", WIFI_PASSWORD);
        Serial.printf("[WIFI] network from AppConfig.h: %s\n", s_attuale.ssid);
        return;
    }
    Serial.println("[WIFI] no network set");
}

static bool salvaCredenziali(const Credenziali &c)
{
    Preferences p;
    if (!p.begin("sport_wifi", false)) return false;
    const bool ok = p.putBytes("rete", &c, sizeof(c)) == sizeof(c);
    p.end();
    return ok;
}

/* name and password of the access point: random password, different on every
 * board, always the same so that the phone remembers it */
static void preparaNomeAp()
{
    static const char ALFABETO[] = "abcdefghjkmnpqrstuvwxyz23456789";   /* no i l o 0 1 */
    const uint64_t mac = ESP.getEfuseMac();
    snprintf(s_stato.apSsid, sizeof(s_stato.apSsid), "Sport-P4-%02X%02X",
             (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));

    Preferences p;
    const bool nvs = p.begin("sport_wifi", false);
    String salvata = nvs && p.isKey("appass") ? p.getString("appass") : String();
    if (salvata.length() != 10) {
        salvata = "";
        for (uint8_t i = 0; i < 10; ++i) salvata += ALFABETO[esp_random() % (sizeof(ALFABETO) - 1)];
        if (nvs) p.putString("appass", salvata);
    }
    if (nvs) p.end();
    snprintf(s_stato.apPassword, sizeof(s_stato.apPassword), "%s", salvata.c_str());
}

/* ---------------------------------------------------------------------------
 *  State
 * ------------------------------------------------------------------------- */
static void setEsito(const char *testo)
{
    blocca();
    snprintf(s_stato.esito, sizeof(s_stato.esito), "%s", testo);
    sblocca();
    if (testo[0] != '\0') Serial.printf("[WIFI] %s\n", testo);
}

static void pubblicaRete()
{
    blocca();
    s_stato.configurata = s_attuale.ssid[0] != '\0';
    memcpy(s_stato.ssid, s_attuale.ssid, sizeof(s_stato.ssid));
    sblocca();
}

/* The RSSI goes through an RPC call to the C6 (ESP-Hosted): if the C6 is
 * busy the reply is late and the call blocks for seconds. So it is read
 * rarely and the last value is kept. */
static void aggiornaStatoWifi()
{
    static int8_t   rssi = 0;
    static uint32_t ultimoRssi = 0;
    char nome[33];
    char text[80];
    asciiFold(s_attuale.ssid, nome, sizeof(nome));
    if (WiFi.status() == WL_CONNECTED) {
        if (ultimoRssi == 0 || millis() - ultimoRssi >= 60000) {
            rssi = (int8_t)WiFi.RSSI();
            ultimoRssi = millis() | 1;
        }
        const IPAddress ip = WiFi.localIP();
        if (rssi != 0) snprintf(text, sizeof(text), "%s  %u.%u.%u.%u  %d dBm", nome, ip[0], ip[1], ip[2], ip[3], rssi);
        else           snprintf(text, sizeof(text), "%s  %u.%u.%u.%u", nome, ip[0], ip[1], ip[2], ip[3]);
    } else if (s_apAperto) {
        snprintf(text, sizeof(text), "WiFi setup: %s", s_stato.apSsid);
    } else {
        snprintf(text, sizeof(text), "connecting to %s", nome);
    }
    setWifiStatusText(text);
}

/* Local time with automatic daylight saving (also needed for the ESPN dates).
 * Started again at every new connection: after a long time without a network
 * the NTP client would retry only every few minutes. */
static void avviaOra()
{
    configTzTime(TZ_ITALIA, "it.pool.ntp.org", "pool.ntp.org", "time.google.com");
}

static void evento(arduino_event_id_t id, arduino_event_info_t info)
{
    if (id != ARDUINO_EVENT_WIFI_STA_DISCONNECTED) return;
    const uint8_t m = info.wifi_sta_disconnected.reason;
    /* ASSOC_LEAVE = disconnection asked by us */
    if (m != WIFI_REASON_ASSOC_LEAVE) s_motivo = m != 0 ? m : (uint8_t)WIFI_REASON_UNSPECIFIED;
}

static void testoErrore(const char *ssid, char *out, size_t n)
{
    switch (s_motivo) {
        case WIFI_REASON_NO_AP_FOUND:
            snprintf(out, n, "%s not found: check the name and the distance (2.4 GHz only)", ssid);
            break;
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_AUTH_EXPIRE:
        case WIFI_REASON_MIC_FAILURE:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT:
            snprintf(out, n, "%s refused the connection: check the password", ssid);
            break;
        case 0:
            snprintf(out, n, "%s: no answer from the router", ssid);
            break;
        default:
            snprintf(out, n, "%s: connection failed (reason %u)", ssid, (unsigned)s_motivo);
            break;
    }
}

/* ---------------------------------------------------------------------------
 *  Radio: only from the WiFi task
 * ------------------------------------------------------------------------- */

/* Controlled attempt, without the automatic reconnection of the core: that one
 * searches all the channels without a pause and would make the access point
 * unusable. Two tries, because the first one can fail by chance. */
static bool provaConnessione(const Credenziali &c, uint32_t durataMs)
{
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false, 1000);
    vTaskDelay(pdMS_TO_TICKS(300));
    const uint32_t inizio = millis();
    for (uint8_t i = 0; i < 2; ++i) {
        s_motivo = 0;
        WiFi.begin(c.ssid, c.password);
        while (millis() - inizio < durataMs) {
            /* the name is checked too: the status of the previous network may
             * still be there for a moment */
            if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == c.ssid) return true;
            if (s_motivo != 0) break;
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        if (s_motivo == 0) break;              /* time over */
        if (i == 0) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    const uint8_t motivo = s_motivo;
    WiFi.disconnect(false, false, 1000);
    s_motivo = motivo;
    return false;
}

static void eseguiScansione()
{
    blocca();
    s_stato.scansione = true;
    sblocca();

    static WifiRete reti[WIFI_MAX_RETI];
    uint8_t n = 0;
    const int16_t trovate = WiFi.scanNetworks();
    for (int16_t i = 0; i < trovate; ++i) {
        const String ssid = WiFi.SSID(i);
        if (ssid.length() == 0 || ssid.length() > 32) continue;
        const int8_t rssi = (int8_t)WiFi.RSSI(i);
        /* the same name on several access points: keep the strongest */
        uint8_t k = 0;
        while (k < n && ssid != reti[k].ssid) ++k;
        if (k == n) {
            if (n == WIFI_MAX_RETI) continue;
            snprintf(reti[n].ssid, sizeof(reti[n].ssid), "%s", ssid.c_str());
            reti[n].rssi = rssi;
            reti[n].protetta = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
            ++n;
        } else if (rssi > reti[k].rssi) {
            reti[k].rssi = rssi;
        }
    }
    WiFi.scanDelete();
    for (uint8_t i = 1; i < n; ++i) {          /* strongest first */
        const WifiRete r = reti[i];
        uint8_t k = i;
        for (; k > 0 && reti[k - 1].rssi < r.rssi; --k) reti[k] = reti[k - 1];
        reti[k] = r;
    }
    Serial.printf("[WIFI] scan: %d, %u networks\n", trovate, n);

    blocca();
    if (trovate >= 0) {
        memcpy(s_stato.reti, reti, sizeof(reti));
        s_stato.nReti = n;
    }
    s_stato.scansione = false;
    sblocca();
}

static bool apriAp()
{
    Serial.println("[WIFI] opening the access point");
    WiFi.setAutoReconnect(false);
    if (!WiFi.mode(WIFI_STA)) {
        setWifiStatusText("WiFi module not responding");
        return false;
    }
    WiFi.disconnect(false, false, 1000);
    eseguiScansione();                         /* list ready before the phone arrives */
    if (!WiFi.softAP(s_stato.apSsid, s_stato.apPassword)) {
        Serial.println("[WIFI] access point failed");
        setWifiStatusText("WiFi access point failed");
        WiFi.softAPdisconnect(true);
        return false;
    }
    const IPAddress ip = WiFi.softAPIP();
    /* Every name leads to the board, so the phone opens the page by itself.
     * The address must be given: on the P4 start() without it does nothing. */
    if (!s_dns.start(53, "*", ip)) Serial.println("[WIFI] DNS failed: open the address by hand");

    blocca();
    snprintf(s_stato.apIp, sizeof(s_stato.apIp), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    s_stato.ap = true;
    sblocca();
    s_apAperto = true;
    s_ritentaMs = millis();
    Serial.printf("[WIFI] access point %s on http://%s/\n", s_stato.apSsid, s_stato.apIp);
    aggiornaStatoWifi();
    return true;
}

static void chiudiAp()
{
    s_dns.stop();
    WiFi.softAPdisconnect(true);
    s_apAperto = false;
    blocca();
    s_stato.ap = false;
    sblocca();
    Serial.println("[WIFI] access point closed");
}

/* connected (again): normal operation */
static void collegata()
{
    if (s_apAperto) chiudiAp();
    WiFi.setAutoReconnect(true);
    s_cadutaMs = 0;
    avviaOra();
    aggiornaStatoWifi();
}

static void eseguiProva(const Credenziali &nuova)
{
    char nome[33];
    char testo[120];
    asciiFold(nuova.ssid, nome, sizeof(nome));
    snprintf(testo, sizeof(testo), "Connecting to %s...", nome);
    setEsito(testo);
    vTaskDelay(pdMS_TO_TICKS(1000));           /* lets the reply reach the browser */

    const bool ok = provaConnessione(nuova, PROVA_MS);
    if (ok) {
        const bool salvata = salvaCredenziali(nuova);
        s_attuale = nuova;
        pubblicaRete();
        const IPAddress ip = WiFi.localIP();
        snprintf(testo, sizeof(testo), "Connected to %s: http://%u.%u.%u.%u/%s", nome, ip[0], ip[1], ip[2], ip[3],
                 salvata ? "" : " (NOT SAVED: memory error)");
        setEsito(testo);
    } else {
        testoErrore(nome, testo, sizeof(testo));
        setEsito(testo);
    }
    blocca();
    s_stato.prova = false;
    sblocca();

    if (ok) {
        if (s_apAperto) vTaskDelay(pdMS_TO_TICKS(6000));   /* the page shows the new address */
        collegata();
        notifica(NOT_OK, SND_COUNT, "%s", testo);
    } else if (s_apAperto) {
        s_ritentaMs = millis();
    } else if (s_attuale.ssid[0] != '\0') {
        /* network change failed: back to the previous one, still saved */
        WiFi.setAutoReconnect(true);
        WiFi.begin(s_attuale.ssid, s_attuale.password);
    }
}

static void gestisciAp()
{
    if (s_attuale.ssid[0] == '\0') return;
    if (WiFi.status() == WL_CONNECTED) { collegata(); return; }
    /* every 10 s: counting the phones is an RPC call to the C6 */
    static uint32_t ultimoControllo = 0;
    if (millis() - ultimoControllo < 10000) return;
    ultimoControllo = millis();
    /* The known network is tried again rarely if a phone is connected: the
     * search moves the radio to other channels. It must be tried anyway: a
     * phone that remembers the access point could stay on it forever. */
    const uint32_t pausa = WiFi.softAPgetStationNum() > 0 ? RITENTA_USO_MS : RITENTA_MS;
    if (millis() - s_ritentaMs < pausa) return;
    if (s_usoMs != 0 && millis() - s_usoMs < RITENTA_USO_MS) return;
    Serial.printf("[WIFI] looking for %s again\n", s_attuale.ssid);
    if (provaConnessione(s_attuale, RITENTA_DURATA_MS)) {
        setEsito("");
        collegata();
    }
    s_ritentaMs = millis();
}

static void wifiTask(void *arg)
{
    (void)arg;
    uint32_t ultimoStato = 0;
    uint32_t ultimoRitento = millis();
    while (true) {
        Credenziali nuova;
        blocca();
        const bool prova = s_provaChiesta;
        const bool scan  = s_scanChiesta;
        if (prova) nuova = s_richiesta;
        s_provaChiesta = false;
        if (!prova) s_scanChiesta = false;
        sblocca();

        if (prova) {
            eseguiProva(nuova);
            ultimoRitento = millis();
        } else if (scan) {
            eseguiScansione();
        } else if (s_apAperto) {
            gestisciAp();
        } else if (WiFi.status() == WL_CONNECTED) {
            if (s_cadutaMs != 0) collegata();
        } else {
            if (s_cadutaMs == 0) s_cadutaMs = millis() | 1;
            const bool nessuna = s_attuale.ssid[0] == '\0';
            if (nessuna || millis() - s_cadutaMs >= WIFI_AP_DOPO_MS) {
                if (!apriAp()) vTaskDelay(pdMS_TO_TICKS(30000));
            } else if (millis() - ultimoRitento >= 5000) {
                ultimoRitento = millis();
                WiFi.reconnect();
            }
        }
        if (millis() - ultimoStato >= 3000) {
            ultimoStato = millis();
            aggiornaStatoWifi();
        }
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

/* ---------------------------------------------------------------------------
 *  API
 * ------------------------------------------------------------------------- */
void wifiAvvia()
{
    s_mutex = xSemaphoreCreateMutex();
    caricaCredenziali();
    preparaNomeAp();
    pubblicaRete();

    WiFi.onEvent(evento);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
#if CONFIG_ESP_HOSTED_ENABLED
    /* firmware of the C6: the first thing to look at if the WiFi misbehaves */
    uint32_t v1 = 0, v2 = 0, v3 = 0;
    hostedGetSlaveVersion(&v1, &v2, &v3);
    Serial.printf("[WIFI] ESP32-C6 firmware %lu.%lu.%lu\n", (unsigned long)v1, (unsigned long)v2, (unsigned long)v3);
#endif

    if (s_attuale.ssid[0] != '\0') {
        WiFi.begin(s_attuale.ssid, s_attuale.password);
        Serial.printf("Connecting to %s\n", s_attuale.ssid);
        setWifiStatusText("connecting WiFi...");
        const uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 30000) {
            delay(500);
            Serial.print('.');
        }
        Serial.println();
        aggiornaStatoWifi();
        if (WiFi.status() != WL_CONNECTED) s_cadutaMs = start | 1;
    } else {
        apriAp();                              /* if it fails the task tries again */
    }
    Serial.printf("WiFi: %s\n", getWifiStatusText());

    avviaOra();
    if (WiFi.status() == WL_CONNECTED) {
        struct tm t;
        for (uint8_t i = 0; i < 20 && !getLocalTime(&t, 500); ++i) delay(100);
    }
    xTaskCreatePinnedToCore(wifiTask, "wifi", 6144, nullptr, 1, nullptr, 0);
}

void wifiLeggiStato(WifiStato &out)
{
    if (s_mutex == nullptr) { memset(&out, 0, sizeof(out)); return; }
    blocca();
    out = s_stato;
    sblocca();
}

bool wifiApAperto() { return s_apAperto; }

void wifiPaginaInUso() { s_usoMs = millis() | 1; }

const char *wifiChiediProva(const String &ssid, const String &password)
{
    const size_t np = password.length();
    if (ssid.length() == 0 || ssid.length() > 32) return "Network name: 1 to 32 characters";
    if (np != 0 && (np < 8 || np > 64)) return "Password: 8 to 64 characters, empty for an open network";
    wifiPaginaInUso();
    const char *errore = nullptr;
    blocca();
    if (s_stato.prova) {
        errore = "Already connecting, wait a moment";
    } else {
        memset(&s_richiesta, 0, sizeof(s_richiesta));
        memcpy(s_richiesta.ssid, ssid.c_str(), ssid.length());
        memcpy(s_richiesta.password, password.c_str(), np);
        s_provaChiesta = true;
        s_stato.prova = true;
        s_stato.esito[0] = '\0';
    }
    sblocca();
    return errore;
}

void wifiChiediScansione()
{
    wifiPaginaInUso();
    blocca();
    s_scanChiesta = true;
    s_stato.scansione = true;
    sblocca();
}
