/* ============================================================================
 *  WifiSetup - WiFi network set from the phone, without rebuilding the sketch
 *
 *  The network comes from, in this order:
 *    1. the one saved from the web page (NVS, namespace "sport_wifi")
 *    2. WIFI_SSID / WIFI_PASSWORD in AppConfig.h
 *    3. none: the board opens its own protected access point and shows its
 *       name, password and address on the display
 *
 *  A network is saved only after the board has really connected to it, and is
 *  replaced only by another one that works: a router that is off never erases
 *  it. If the network is missing for WIFI_AP_DOPO_MS the access point opens as
 *  well, while the board keeps looking for the known network.
 *
 *  Only the WiFi task talks to the radio (every call is an RPC to the C6): the
 *  web page and the display read a copy of the state and leave requests.
 * ========================================================================== */
#pragma once

#include <Arduino.h>

#define WIFI_MAX_RETI 20

struct WifiRete {
    char   ssid[33];
    int8_t rssi;
    bool   protetta;
};

/* copy of the state for the web page and the display: it never contains the
 * password of the home network */
struct WifiStato {
    bool     ap;              /* access point open                          */
    bool     prova;           /* trying a new network                       */
    bool     scansione;       /* searching for networks                     */
    bool     configurata;     /* there is a saved network or AppConfig.h    */
    char     ssid[33];        /* network in use, "" if none                 */
    char     esito[220];      /* outcome of the last attempt                */
    char     apSsid[33];
    char     apPassword[16];
    char     apIp[16];
    uint8_t  nReti;
    WifiRete reti[WIFI_MAX_RETI];
};

/* first connection (waits up to 30 s) or access point, then starts the task */
void wifiAvvia();
void wifiLeggiStato(WifiStato &out);
bool wifiApAperto();
/* requests from the web page; nullptr = accepted, otherwise the error text */
const char *wifiChiediProva(const String &ssid, const String &password);
void wifiChiediScansione();
/* someone is using the setup page: do not disturb the access point */
void wifiPaginaInUso();
