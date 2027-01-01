/* ============================================================================
 *  UiWifi - setup screen: how to join the access point and choose the network
 * ========================================================================== */
#include "Ui.h"
#include "Font.h"
#include "Etichette.h"
#include "WifiSetup.h"

static lv_obj_t *g_pannello = nullptr;
static lv_obj_t *g_lblEsito = nullptr;
static bool      g_eraAp    = false;
static bool      g_nascosto = false;

/* in a QR code  \ ; , : "  must be preceded by \ : here the name and the
 * password are ours and never contain them */
static void creaQr(lv_obj_t *parent, const WifiStato &w)
{
#if LV_USE_QRCODE
    char testo[96];
    snprintf(testo, sizeof(testo), "WIFI:T:WPA;S:%s;P:%s;;", w.apSsid, w.apPassword);
    lv_obj_t *fondo = uiBox(parent, 700, 88, 264, 264, lv_color_white());
    lv_obj_t *qr = lv_qrcode_create(fondo);
    lv_qrcode_set_size(qr, 232);
    lv_qrcode_set_dark_color(qr, lv_color_black());
    lv_qrcode_set_light_color(qr, lv_color_white());
    lv_qrcode_update(qr, testo, strlen(testo));
    lv_obj_center(qr);
    lv_obj_t *l = uiCol(parent, 680, 362, 304, &uiFont16, C_MUTED, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(l, trad(TX_WIFI_QR));
#else
    (void)parent;
    (void)w;
#endif
}

static void chiudi()
{
    if (g_pannello != nullptr) lv_obj_delete(g_pannello);
    g_pannello = nullptr;
    g_lblEsito = nullptr;
}

static void nascondiCb(lv_event_t *e)
{
    (void)e;
    g_nascosto = true;                 /* closed at the next tick, not inside its own event */
}

static void riga(const char *nome, const char *valore, lv_coord_t y)
{
    lv_obj_t *a = uiLabel(g_pannello, nome, &uiFont18, C_MUTED);
    lv_obj_set_pos(a, 56, y + 10);
    lv_obj_t *b = uiLabel(g_pannello, valore, &lv_font_montserrat_36, C_TEXT);
    lv_obj_set_pos(b, 190, y);
}

static void crea(lv_obj_t *schermo, const WifiStato &w)
{
    char buf[200];
    char nome[33];
    g_pannello = uiCard(schermo, 0, UI_BANNER_Y, UI_W, UI_H - UI_BANNER_Y);
    lv_obj_set_style_bg_color(g_pannello, C_BG, 0);
    lv_obj_set_style_border_width(g_pannello, 0, 0);
    lv_obj_set_style_radius(g_pannello, 0, 0);
    lv_obj_set_style_pad_all(g_pannello, 0, 0);

    snprintf(buf, sizeof(buf), LV_SYMBOL_WIFI "  %s", trad(TX_WIFI_TITOLO));
    lv_obj_t *t = uiLabel(g_pannello, buf, &uiFont28, C_ORANGE);
    lv_obj_set_pos(t, 24, 16);

    if (w.configurata) {
        asciiFold(w.ssid, nome, sizeof(nome));
        snprintf(buf, sizeof(buf), trad(TX_WIFI_CERCO), nome);
        lv_obj_update_layout(t);
        const lv_coord_t x = 24 + lv_obj_get_width(t) + 24;       /* the title changes with the language */
        lv_obj_t *s = uiCol(g_pannello, x, 24, 870 - x, &uiFont16, C_MUTED, LV_TEXT_ALIGN_LEFT);
        uiSetText(s, buf);

        lv_obj_t *b = lv_button_create(g_pannello);
        lv_obj_set_pos(b, 890, 12);
        lv_obj_set_size(b, 110, 44);
        lv_obj_set_style_bg_color(b, C_CARD2, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_add_event_cb(b, nascondiCb, LV_EVENT_CLICKED, nullptr);
        lv_obj_center(uiLabel(b, trad(TX_WIFI_NASCONDI), &uiFont16, C_TEXT));
    }

    lv_obj_t *p1 = uiLabel(g_pannello, trad(TX_WIFI_P1), &uiFont20, C_CYAN);
    lv_obj_set_pos(p1, 24, 88);
    riga(trad(TX_WIFI_RETE), w.apSsid, 124);
    riga(trad(TX_WIFI_PASS), w.apPassword, 176);

    lv_obj_t *p2 = uiLabel(g_pannello, trad(TX_WIFI_P2),
                           &uiFont20, C_CYAN);
    lv_obj_set_pos(p2, 24, 248);
    snprintf(buf, sizeof(buf), "http://%s", w.apIp);
    riga(trad(TX_WIFI_IND), buf, 284);

    lv_obj_t *p3 = uiLabel(g_pannello, trad(TX_WIFI_P3),
                           &uiFont20, C_CYAN);
    lv_obj_set_pos(p3, 24, 356);

    creaQr(g_pannello, w);

    g_lblEsito = uiCol(g_pannello, 24, 440, UI_W - 48, &uiFont24, C_GOLD, LV_TEXT_ALIGN_CENTER);
}

bool uiWifiUpdate(lv_obj_t *schermo)
{
    static WifiStato w;                /* only the LVGL task uses it */
    static char esitoVisto[sizeof(w.esito)] = "";
    if (!wifiApAperto()) {
        if (g_eraAp) chiudi();
        g_eraAp = false;
        return false;
    }
    wifiLeggiStato(w);
    bool sveglia = false;
    if (!g_eraAp) {
        g_eraAp = true;
        g_nascosto = false;
        sveglia = true;
    }
    if (strcmp(esitoVisto, w.esito) != 0) {
        snprintf(esitoVisto, sizeof(esitoVisto), "%s", w.esito);
        if (w.esito[0] != '\0') { g_nascosto = false; sveglia = true; }
    }
    if (g_nascosto) { chiudi(); return sveglia; }
    if (g_pannello == nullptr) crea(schermo, w);
    uiSetText(g_lblEsito, w.esito);
    return sveglia;
}
