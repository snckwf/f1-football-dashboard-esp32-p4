/* ============================================================================
 *  WebConfig - configuration page on http://<ip>/ and http://sport-p4.local
 *
 *    GET  /             page
 *    GET  /api/testi    texts in the current language, countries and languages
 *    GET  /api/stato    settings + board status (JSON)
 *    POST /api/imposta  key=value&...  (salva=1 to write to NVS)
 *    POST /api/prova    s=gol|rosso|inizio|intervallo|fine|passaggio|partenza|tutti
 *    POST /api/riavvia  (reboot)
 *
 *  The sliders send the values while you move them (salva=0, immediate effect)
 *  and save them when you release them (salva=1): no continuous NVS writes.
 * ========================================================================== */
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "AppConfig.h"
#include "Audio.h"
#include "BoardLvgl.h"
#include "DataModel.h"
#include "Lingue.h"
#include "Settings.h"
#include "Notify.h"
#include "esp_heap_caps.h"

static WebServer s_server(80);

static const char PAGINA[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sport P4</title>
<style>
:root{--bg:#f6f8f8;--card:#fff;--ink:#16181d;--mut:#5b6470;--acc:#0f766e;--bor:#dfe5e5}
@media (prefers-color-scheme:dark){:root{--bg:#0d1117;--card:#161b22;--ink:#e6edf3;--mut:#8b949e;--acc:#2dd4bf;--bor:#30363d}}
*{box-sizing:border-box}body{margin:0;font:16px/1.45 system-ui,Segoe UI,sans-serif;background:var(--bg);color:var(--ink)}
main{max-width:720px;margin:0 auto;padding:16px}
h1{font-size:22px;margin:4px 0 2px}h2{font-size:14px;letter-spacing:.06em;text-transform:uppercase;color:var(--mut);margin:0 0 12px}
.sub{color:var(--mut);margin:0 0 16px}
section{background:var(--card);border:1px solid var(--bor);border-radius:12px;padding:16px;margin-bottom:14px}
.riga{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:8px 0;border-top:1px solid var(--bor)}
.riga:first-of-type{border-top:0}
input[type=range]{width:100%;accent-color:var(--acc)}
.val{min-width:48px;text-align:right;font-variant-numeric:tabular-nums;color:var(--acc);font-weight:600}
select{min-width:0;max-width:100%;font:inherit;padding:6px 8px;border-radius:8px;border:1px solid var(--bor);background:var(--card);color:var(--ink)}
.sw{position:relative;width:46px;height:26px;flex:none}.sw input{opacity:0;width:0;height:0}
.sw span{position:absolute;inset:0;background:var(--bor);border-radius:26px;transition:.2s;cursor:pointer}
.sw span:before{content:"";position:absolute;width:20px;height:20px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.2s}
.sw input:checked+span{background:var(--acc)}.sw input:checked+span:before{transform:translateX(20px)}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px}
.grid label{overflow-wrap:anywhere;display:flex;gap:8px;align-items:center;padding:8px 10px;border:1px solid var(--bor);border-radius:8px;cursor:pointer}
.grid input{flex:none;accent-color:var(--acc);width:18px;height:18px}
button{font:inherit;padding:8px 12px;border-radius:8px;border:1px solid var(--bor);background:var(--card);color:var(--ink);cursor:pointer}
a{color:var(--acc)}button:hover{border-color:var(--acc)}.btns{display:flex;flex-wrap:wrap;gap:8px}
dl{display:grid;grid-template-columns:max-content 1fr;gap:4px 16px;margin:0}dt{color:var(--mut)}dd{margin:0}
#msg{position:fixed;left:50%;bottom:16px;transform:translateX(-50%);background:var(--acc);color:#fff;padding:8px 14px;border-radius:8px;opacity:0;transition:.3s}
</style></head><body><main>
<h1>Sport P4</h1><p class="sub" data-t="W_SOTTO">Formula 1 and football on the ESP32-P4 display: settings</p>

<section><h2 data-t="W_PAESE">League and language</h2>
<div class="riga"><span data-t="W_CAMPIONATO">League</span><select id="paese"></select></div>
<div class="riga"><span data-t="W_LINGUA">Language</span><select id="lingua"></select></div>
<div class="btns" style="margin:8px 0 12px"><button id="applica" data-t="W_APPLICA">Save and restart</button></div>
<p class="sub" style="margin:0"><span data-t="W_RICHIESTA">Is your league missing?</span>
<a id="richiesta" target="_blank" rel="noopener" data-t="W_CHIEDILO">Ask for it in the article comments</a></p>
</section>

<section><h2 data-t="W_SCHERMO">Screen and audio</h2>
<div class="riga"><span data-t="W_VOLUME">Volume</span><span class="val" id="v_volume"></span></div>
<input type="range" id="volume" min="0" max="100" step="1">
<div class="riga"><span data-t="W_LUCE">Brightness</span><span class="val" id="v_luce"></span></div>
<input type="range" id="luce" min="5" max="100" step="1">
<div class="riga"><span data-t="W_STANDBY">Screen standby</span>
<select id="standby"><option value="0" data-t="W_MAI">never</option><option value="1">1 min</option><option value="2">2 min</option>
<option value="5">5 min</option><option value="10">10 min</option><option value="30">30 min</option></select></div>
</section>

<section><h2 data-t="W_AVVISI">Alerts</h2>
<div class="riga"><span data-t="W_AVV_SUONI">Alert sounds</span><label class="sw"><input type="checkbox" id="suoni"><span></span></label></div>
<div class="riga"><span data-t="W_AVV_CALCIO">Football alerts (goals, whistles)</span><label class="sw"><input type="checkbox" id="avvCalcio"><span></span></label></div>
<div class="riga"><span data-t="W_AVV_ROSSI">Red card alerts</span><label class="sw"><input type="checkbox" id="avvRossi"><span></span></label></div>
<div class="riga"><span data-t="W_AVV_F1">Formula 1 alerts</span><label class="sw"><input type="checkbox" id="avvF1"><span></span></label></div>
</section>

<section><h2 data-t="W_COMP">Competitions shown</h2><div class="grid" id="comp"></div></section>

<section><h2 data-t="W_PROVA">Sound test</h2><div class="btns">
<button data-s="gol" data-t="W_S_GOL">Goal</button><button data-s="rosso" data-t="W_S_ROSSO">Red card</button><button data-s="inizio" data-t="W_S_INIZIO">Kick-off whistle</button>
<button data-s="intervallo" data-t="W_S_INT">Half time</button><button data-s="fine" data-t="W_S_FINE">Full time</button>
<button data-s="partenza" data-t="W_S_PART">F1 start</button><button data-s="passaggio" data-t="W_S_PASS">F1 pass-by</button><button data-s="tutti" data-t="W_S_TUTTI">All</button>
</div></section>

<section><h2 data-t="W_STATO">Status</h2><dl id="info"></dl>
<div class="btns" style="margin-top:12px"><button id="riavvia" data-t="W_RIAVVIA">Reboot the board</button></div></section>
</main><div id="msg"></div>
<script>
const $=id=>document.getElementById(id);
let COMP=[],TX={};
const tx=k=>TX[k]||k;
let comp=63;
function msg(t){const m=$("msg");m.textContent=t;m.style.opacity=1;clearTimeout(m._t);m._t=setTimeout(()=>m.style.opacity=0,1500)}
function invia(o,salva){const b=new URLSearchParams(o);b.set("salva",salva?1:0);
 return fetch("/api/imposta",{method:"POST",body:b}).then(r=>{if(salva)msg(tx(r.ok?"W_SALVATO":"W_ERRORE"))})}
function slider(id,key,suff){const s=$(id),v=$("v_"+id);
 s.oninput=()=>{v.textContent=s.value+suff;invia({[key]:s.value},0)};
 s.onchange=()=>invia({[key]:s.value},1)}
slider("volume","volume","");slider("luce","luce","%");
$("standby").onchange=e=>invia({standby:e.target.value},1);
for(const k of ["suoni","avvCalcio","avvRossi","avvF1"])$(k).onchange=e=>invia({[k]:e.target.checked?1:0},1);
document.querySelectorAll("[data-s]").forEach(b=>b.onclick=()=>fetch("/api/prova",{method:"POST",body:new URLSearchParams({s:b.dataset.s})}).then(()=>msg(tx("W_INVIATO"))));
$("riavvia").onclick=()=>{if(confirm(tx("W_RIAVVIA_D")))fetch("/api/riavvia",{method:"POST"}).then(()=>msg(tx("W_RIAVVIO")))};
function opzioni(id,v,scelta){const s=$(id);s.innerHTML="";v.forEach(([k,n])=>s.add(new Option(n,k,false,k==scelta)))}
function testi(){return fetch("/api/testi").then(r=>r.json()).then(j=>{TX=j.testi;COMP=j.comp;document.documentElement.lang=j.codice;
 document.querySelectorAll("[data-t]").forEach(e=>{if(TX[e.dataset.t])e.textContent=TX[e.dataset.t]});
 opzioni("paese",j.paesi,j.paese);opzioni("lingua",[[255,tx("W_AUTO")],...j.lingue],j.lingua);$("richiesta").href=j.richieste})}
$("applica").onclick=()=>invia({paese:$("paese").value,lingua:$("lingua").value},1)
 .then(()=>fetch("/api/riavvia",{method:"POST"})).then(()=>{msg(tx("W_RIAVVIO"));setTimeout(()=>location.reload(),20000)});
function disegnaComp(){const g=$("comp");g.innerHTML="";COMP.forEach((n,i)=>{const l=document.createElement("label");
 const c=document.createElement("input");c.type="checkbox";c.checked=!!(comp&(1<<i));
 c.onchange=()=>{let nv=c.checked?comp|(1<<i):comp&~(1<<i);if(!nv){c.checked=true;msg(tx("W_ALMENO"));return}comp=nv;invia({comp:comp},1)};
 l.append(c,document.createTextNode(n));g.append(l)})}
function stato(primo){fetch("/api/stato").then(r=>r.json()).then(j=>{
 if(primo){$("volume").value=j.volume;$("v_volume").textContent=j.volume;$("luce").value=j.luce;$("v_luce").textContent=j.luce+"%";
  $("standby").value=j.standby;for(const k of ["suoni","avvCalcio","avvRossi","avvF1"])$(k).checked=j[k];comp=j.comp;disegnaComp()}
 const i=j.info;$("info").innerHTML=Object.entries(i).map(([k,v])=>"<dt>"+k+"</dt><dd>"+v+"</dd>").join("")})}
testi().finally(()=>stato(true));setInterval(()=>stato(false),5000);
</script></body></html>)HTML";

static bool argBool(const char *k, bool attuale)
{
    if (!s_server.hasArg(k)) return attuale;
    const String v = s_server.arg(k);
    return v == "1" || v == "true" || v == "on";
}

/* the texts of Testi.h never contain " or \ : nothing to escape */
static void inviaTesti()
{
    String o;
    o.reserve(6144);
    char b[192];
    snprintf(b, sizeof(b), "{\"codice\":\"%s\",\"paese\":\"%s\",\"lingua\":%u,\"richieste\":\"%s\",",
             codiceLingua(lingua()), imp().paese, imp().lingua, lingua() == L_IT ? RICHIESTE_URL_IT : RICHIESTE_URL_EN);
    o += b;
    o += "\"paesi\":[";
    for (uint8_t i = 0; i < N_PAESI; ++i) {
        snprintf(b, sizeof(b), "%s[\"%s\",\"%s - %s\"]", i ? "," : "", PAESI[i].codice, PAESI[i].nome, PAESI[i].campionato);
        o += b;
    }
    o += "],\"lingue\":[";
    for (uint8_t i = 0; i < N_LINGUE; ++i) {
        snprintf(b, sizeof(b), "%s[%u,\"%s\"]", i ? "," : "", i, nomeLingua((Lingua)i));
        o += b;
    }
    o += "],\"comp\":[";
    for (uint8_t c = 0; c < CALCIO_COMP_COUNT; ++c) {
        snprintf(b, sizeof(b), "%s\"%s\"", c ? "," : "", compNome(c));
        o += b;
    }
    o += "],\"testi\":{";
    bool primo = true;
    for (uint16_t t = 0; t < N_TESTI; ++t) {
        if (strncmp(nomeTesto((Testo)t), "W_", 2) != 0) continue;
        if (!primo) o += ",";
        primo = false;
        o += "\""; o += nomeTesto((Testo)t); o += "\":\""; o += trad((Testo)t); o += "\"";
    }
    o += "}}";
    s_server.sendHeader("Cache-Control", "no-store");
    s_server.send(200, "application/json", o);
}

static void inviaStato()
{
    Impostazioni &I = imp();
    char f1[128] = "-";
    uint8_t live = 0;
    if (dataLock(200)) {
        const F1Live &L = *g_f1live;
        if (L.meeting[0]) snprintf(f1, sizeof(f1), "%s - %s (%s)%s", L.meeting, tradSessione(L.sessione), L.stato, L.connesso ? ", online" : "");
        for (uint8_t c = 0; c < CALCIO_COMP_COUNT; ++c) live += g_comp[c].live;
        dataUnlock();
    }
    tagliaUtf8(f1);
    for (char *p = f1; *p; ++p) if (*p == '"' || *p == '\\') *p = '\'';
    const uint32_t s = millis() / 1000;
    char out[1400];
    snprintf(out, sizeof(out),
             "{\"volume\":%u,\"luce\":%u,\"standby\":%u,\"suoni\":%s,\"avvCalcio\":%s,\"avvRossi\":%s,\"avvF1\":%s,\"comp\":%u,"
             "\"info\":{\"%s\":\"%s  (sport-p4.local)\",\"%s\":\"%lu h %02lu min\",\"%s\":\"%s\","
             "\"%s\":\"%u KB\",\"%s\":\"%u KB\",\"%s\":\"%u\",\"F1\":\"%s\"}}",
             I.volume, I.luminosita, I.standbyMin, I.suoni ? "true" : "false", I.avvisiCalcio ? "true" : "false",
             I.avvisiRossi ? "true" : "false", I.avvisiF1 ? "true" : "false", I.compAttive,
             trad(TX_W_I_IND), WiFi.localIP().toString().c_str(),
             trad(TX_W_I_ACCESO), (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60),
             trad(TX_W_I_SCHERMO), boardIsScreenOn() ? trad(TX_W_I_ON) : "standby",
             trad(TX_W_I_RAM), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             trad(TX_W_I_PSRAM), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
             trad(TX_W_I_CORSO), live, f1);
    s_server.sendHeader("Cache-Control", "no-store");
    s_server.send(200, "application/json", out);
}

static void imposta()
{
    Impostazioni &I = imp();
    if (s_server.hasArg("volume")) {
        I.volume = (uint8_t)constrain(s_server.arg("volume").toInt(), 0, 100);
        audioSetVolume(I.volume);
    }
    if (s_server.hasArg("luce")) {
        I.luminosita = (uint8_t)constrain(s_server.arg("luce").toInt(), 5, 100);
        if (lvglLock(500)) { boardSetBrightness(I.luminosita); boardResetScreenTimeout(); lvglUnlock(); }
    }
    if (s_server.hasArg("standby")) {
        I.standbyMin = (uint16_t)constrain(s_server.arg("standby").toInt(), 0, 600);
        if (lvglLock(500)) { boardSetScreenTimeoutMs((uint32_t)I.standbyMin * 60000UL); lvglUnlock(); }
    }
    I.suoni        = argBool("suoni", I.suoni);
    I.avvisiCalcio = argBool("avvCalcio", I.avvisiCalcio);
    I.avvisiRossi  = argBool("avvRossi", I.avvisiRossi);
    I.avvisiF1     = argBool("avvF1", I.avvisiF1);
    if (s_server.hasArg("comp")) {
        const uint8_t c = (uint8_t)(s_server.arg("comp").toInt() & 0x3F);
        if (c != 0) I.compAttive = c;
    }
    /* country and language: they need a restart, asked by the page */
    if (s_server.hasArg("paese")) {
        const int p = trovaPaese(s_server.arg("paese").c_str());
        if (p < 0) { s_server.send(400, "text/plain", "country"); return; }
        snprintf(I.paese, sizeof(I.paese), "%s", PAESI[p].codice);
    }
    if (s_server.hasArg("lingua")) {
        const long l = s_server.arg("lingua").toInt();
        I.lingua = l >= 0 && l < N_LINGUE ? (uint8_t)l : LINGUA_AUTO;
    }
    if (s_server.arg("salva") == "1") {
        impostazioniSalva();
        Serial.println("[WEB] settings saved");
    }
    s_server.send(200, "text/plain", "ok");
}

static void prova()
{
    const String s = s_server.arg("s");
    if (s == "gol")             audioPlay(SND_GOL);
    else if (s == "rosso")      audioPlay(SND_ESPULSIONE);
    else if (s == "inizio")     audioPlay(SND_FISCHIO_INIZIO);
    else if (s == "intervallo") audioPlay(SND_FISCHIO_INTERVALLO);
    else if (s == "fine")       audioPlay(SND_FISCHIO_FINE);
    else if (s == "partenza")   audioPlay(SND_F1_PARTENZA);
    else if (s == "passaggio")  audioPlay(SND_F1_PASSAGGIO);
    else if (s == "tutti")      notifyDemoSuoni();
    s_server.send(200, "text/plain", "ok");
}

static void webTask(void *arg)
{
    (void)arg;
    /* wait for the Wi-Fi */
    while (WiFi.status() != WL_CONNECTED) vTaskDelay(pdMS_TO_TICKS(1000));

    s_server.on("/", HTTP_GET, []() { s_server.send_P(200, "text/html; charset=utf-8", PAGINA); });
    s_server.on("/api/testi", HTTP_GET, inviaTesti);
    s_server.on("/api/stato", HTTP_GET, inviaStato);
    s_server.on("/api/imposta", HTTP_POST, imposta);
    s_server.on("/api/prova", HTTP_POST, prova);
    s_server.on("/api/riavvia", HTTP_POST, []() {
        s_server.send(200, "text/plain", "ok");
        delay(500);
        ESP.restart();
    });
    s_server.onNotFound([]() { s_server.send(404, "text/plain", "not found"); });
    s_server.begin();
    if (MDNS.begin("sport-p4")) MDNS.addService("http", "tcp", 80);
    Serial.printf("[WEB] configuration on http://%s/  (http://sport-p4.local/)\n", WiFi.localIP().toString().c_str());

    while (true) {
        s_server.handleClient();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void webBegin()
{
    xTaskCreatePinnedToCore(webTask, "web", 8192, nullptr, 1, nullptr, 0);
}
