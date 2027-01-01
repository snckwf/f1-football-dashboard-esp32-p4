/* ============================================================================
 *  WebConfig - configuration page on http://<ip>/ and http://sport-p4.local
 *
 *    GET  /             page
 *    GET  /api/stato    settings + board status (JSON)
 *    POST /api/imposta  key=value&...  (salva=1 to write to NVS)
 *    POST /api/prova    s=gol|rosso|inizio|intervallo|fine|passaggio|partenza|tutti
 *    POST /api/riavvia  (reboot)
 *    GET  /api/wifi     WiFi state and networks found (never the password)
 *    POST /api/wifi     ssid=...&pass=...  tries the network, saves it if it works
 *    POST /api/wifi/scan
 *
 *  The sliders send the values while you move them (salva=0, immediate effect)
 *  and save them when you release them (salva=1): no continuous NVS writes.
 * ========================================================================== */
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "AppConfig.h"
#include "Audio.h"
#include "BoardLvgl.h"
#include "DataModel.h"
#include "Settings.h"
#include "Notify.h"
#include "WifiSetup.h"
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
select,input[type=text],input[type=password]{font:inherit;padding:6px 8px;border-radius:8px;border:1px solid var(--bor);background:var(--card);color:var(--ink)}
.sw{position:relative;width:46px;height:26px;flex:none}.sw input{opacity:0;width:0;height:0}
.sw span{position:absolute;inset:0;background:var(--bor);border-radius:26px;transition:.2s;cursor:pointer}
.sw span:before{content:"";position:absolute;width:20px;height:20px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.2s}
.sw input:checked+span{background:var(--acc)}.sw input:checked+span:before{transform:translateX(20px)}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px}
.grid label{display:flex;gap:8px;align-items:center;padding:8px 10px;border:1px solid var(--bor);border-radius:8px;cursor:pointer}
.grid input{accent-color:var(--acc);width:18px;height:18px}
button{font:inherit;padding:8px 12px;border-radius:8px;border:1px solid var(--bor);background:var(--card);color:var(--ink);cursor:pointer}
button:hover{border-color:var(--acc)}.btns{display:flex;flex-wrap:wrap;gap:8px}
dl{display:grid;grid-template-columns:max-content 1fr;gap:4px 16px;margin:0}dt{color:var(--mut)}dd{margin:0}
[hidden]{display:none!important}#wifi input[type=text],#wifi input[type=password]{flex:1;min-width:0;max-width:340px}
#msg{position:fixed;left:50%;bottom:16px;transform:translateX(-50%);background:var(--acc);color:#fff;padding:8px 14px;border-radius:8px;opacity:0;transition:.3s}
</style></head><body><main>
<h1>Sport P4</h1><p class="sub">Formula 1 and football on the ESP32-P4 display &mdash; settings</p>

<section><h2>Screen and audio</h2>
<div class="riga"><span>Volume</span><span class="val" id="v_volume"></span></div>
<input type="range" id="volume" min="0" max="100" step="1">
<div class="riga"><span>Brightness</span><span class="val" id="v_luce"></span></div>
<input type="range" id="luce" min="5" max="100" step="1">
<div class="riga"><span>Screen standby</span>
<select id="standby"><option value="0">never</option><option value="1">1 minute</option><option value="2">2 minutes</option>
<option value="5">5 minutes</option><option value="10">10 minutes</option><option value="30">30 minutes</option></select></div>
</section>

<section><h2>Alerts</h2>
<div class="riga"><span>Alert sounds</span><label class="sw"><input type="checkbox" id="suoni"><span></span></label></div>
<div class="riga"><span>Football alerts (goals, whistles)</span><label class="sw"><input type="checkbox" id="avvCalcio"><span></span></label></div>
<div class="riga"><span>Red card alerts</span><label class="sw"><input type="checkbox" id="avvRossi"><span></span></label></div>
<div class="riga"><span>Formula 1 alerts</span><label class="sw"><input type="checkbox" id="avvF1"><span></span></label></div>
</section>

<section><h2>Competitions shown</h2><div class="grid" id="comp"></div></section>

<section><h2>Sound test</h2><div class="btns">
<button data-s="gol">Goal</button><button data-s="rosso">Red card</button><button data-s="inizio">Kick-off whistle</button>
<button data-s="intervallo">Half time</button><button data-s="fine">Full time</button>
<button data-s="partenza">F1 start</button><button data-s="passaggio">F1 pass-by</button><button data-s="tutti">All</button>
</div></section>

<section id="wifi"><h2>WiFi network</h2>
<p class="sub" id="w_ora"></p>
<div class="riga"><span>Network</span><select id="w_lista" style="min-width:0;flex:1;max-width:340px"></select></div>
<div class="riga" id="w_altra" hidden><span>Name</span><input type="text" id="w_ssid" maxlength="32" autocapitalize="none" autocomplete="off" spellcheck="false"></div>
<div class="riga"><span>Password</span><input type="password" id="w_pass" maxlength="64" autocomplete="off"></div>
<div class="riga"><span>Show the password</span><label class="sw"><input type="checkbox" id="w_vedi"><span></span></label></div>
<div class="btns" style="margin-top:8px"><button id="w_vai">Connect</button><button id="w_cerca">Search networks</button></div>
<p id="w_esito" role="status" style="margin:12px 0 0;font-weight:600"></p></section>

<section><h2>Status</h2><dl id="info"></dl>
<div class="btns" style="margin-top:12px"><button id="riavvia">Reboot the board</button></div></section>
</main><div id="msg"></div>
<script>
const $=id=>document.getElementById(id);
const COMP=["Serie A","Nations League","Champions League","Europa League","Euros","World Cup"];
let comp=63;
function msg(t){const m=$("msg");m.textContent=t;m.style.opacity=1;clearTimeout(m._t);m._t=setTimeout(()=>m.style.opacity=0,1500)}
function invia(o,salva){const b=new URLSearchParams(o);b.set("salva",salva?1:0);
 return fetch("/api/imposta",{method:"POST",body:b}).then(r=>{if(salva)msg(r.ok?"Saved":"Error")})}
function slider(id,key,suff){const s=$(id),v=$("v_"+id);
 s.oninput=()=>{v.textContent=s.value+suff;invia({[key]:s.value},0)};
 s.onchange=()=>invia({[key]:s.value},1)}
slider("volume","volume","");slider("luce","luce","%");
$("standby").onchange=e=>invia({standby:e.target.value},1);
for(const k of ["suoni","avvCalcio","avvRossi","avvF1"])$(k).onchange=e=>invia({[k]:e.target.checked?1:0},1);
document.querySelectorAll("[data-s]").forEach(b=>b.onclick=()=>fetch("/api/prova",{method:"POST",body:new URLSearchParams({s:b.dataset.s})}).then(()=>msg("Sound sent")));
$("riavvia").onclick=()=>{if(confirm("Reboot the board?"))fetch("/api/riavvia",{method:"POST"}).then(()=>msg("Rebooting..."))};
function disegnaComp(){const g=$("comp");g.innerHTML="";COMP.forEach((n,i)=>{const l=document.createElement("label");
 const c=document.createElement("input");c.type="checkbox";c.checked=!!(comp&(1<<i));
 c.onchange=()=>{let nv=c.checked?comp|(1<<i):comp&~(1<<i);if(!nv){c.checked=true;msg("At least one");return}comp=nv;invia({comp:comp},1)};
 l.append(c,document.createTextNode(n));g.append(l)})}
function stato(primo){fetch("/api/stato").then(r=>r.json()).then(j=>{
 if(primo){$("volume").value=j.volume;$("v_volume").textContent=j.volume;$("luce").value=j.luce;$("v_luce").textContent=j.luce+"%";
  $("standby").value=j.standby;for(const k of ["suoni","avvCalcio","avvRossi","avvF1"])$(k).checked=j[k];comp=j.comp;disegnaComp()}
 const i=j.info;$("info").innerHTML=Object.entries(i).map(([k,v])=>"<dt>"+k+"</dt><dd>"+v+"</dd>").join("")})}
let wLista=null,wAltra=false,wUso=0;
for(const e of ["input","pointerdown"])$("wifi").addEventListener(e,()=>wUso=Date.now());
const wPost=(u,o)=>fetch(u,{method:"POST",headers:{"X-Sport-P4":"1"},body:new URLSearchParams(o)});
function wScelta(){$("w_altra").hidden=$("w_lista").value!=="1"}
function wifi(){return fetch(Date.now()-wUso<60000?"/api/wifi?uso=1":"/api/wifi").then(r=>r.json()).then(j=>{
 $("w_ora").textContent=j.ap?(j.ssid?j.ssid+" is not answering. It stays saved: choose another network only if you want to change it.":"Choose your home network.")
  :"In use: "+j.ssid+". If the new network does not work the board goes back to this one.";
 if(j.ap&&!wAltra){wAltra=true;document.querySelector("main").insertBefore($("wifi"),document.querySelector("section"))}
 $("w_esito").textContent=j.esito;$("w_vai").disabled=j.prova;$("w_cerca").disabled=j.scansione||j.prova;
 $("w_cerca").textContent=j.scansione?"Searching...":"Search networks";
 const k=JSON.stringify(j.reti.map(r=>r.ssid));
 if(k!==wLista){wLista=k;const s=$("w_lista"),o=s.selectedOptions[0],prima=o&&s.value!=="1"?o.dataset.ssid:null,altra=s.value==="1"&&s.options.length>1;s.textContent="";
  for(const r of j.reti){const e=new Option(r.ssid+"  ("+r.rssi+" dBm"+(r.protetta?"":", open")+")","0");e.dataset.ssid=r.ssid;if(r.ssid===prima)e.selected=true;s.add(e)}
  s.add(new Option("Other network (type the name)","1",false,altra));wScelta()}
 }).catch(()=>{})}
$("w_lista").onchange=wScelta;
$("w_vedi").onchange=e=>$("w_pass").type=e.target.checked?"text":"password";
$("w_cerca").onclick=()=>wPost("/api/wifi/scan",{}).then(wifi);
$("w_vai").onclick=()=>{const s=$("w_lista"),n=s.value==="1"?$("w_ssid").value:s.selectedOptions[0].dataset.ssid;
 $("w_vai").disabled=true;
 wPost("/api/wifi",{ssid:n,pass:$("w_pass").value}).then(async r=>{if(r.ok){$("w_pass").value="";$("w_esito").textContent="Connecting... The result is also on the display."}
  else{$("w_vai").disabled=false;$("w_esito").textContent=await r.text()}}).catch(()=>{$("w_vai").disabled=false;msg("Error")})};
wifi();setInterval(wifi,2000);
stato(true);setInterval(()=>stato(false),5000);
</script></body></html>)HTML";

static bool argBool(const char *k, bool attuale)
{
    if (!s_server.hasArg(k)) return attuale;
    const String v = s_server.arg(k);
    return v == "1" || v == "true" || v == "on";
}

static void inviaStato()
{
    Impostazioni &I = imp();
    char f1[96] = "-";
    uint8_t live = 0;
    if (dataLock(200)) {
        const F1Live &L = *g_f1live;
        if (L.meeting[0]) snprintf(f1, sizeof(f1), "%s - %s (%s)%s", L.meeting, L.sessione, L.stato, L.connesso ? ", connected" : "");
        for (uint8_t c = 0; c < CALCIO_COMP_COUNT; ++c) live += g_comp[c].live;
        dataUnlock();
    }
    for (char *p = f1; *p; ++p) if (*p == '"' || *p == '\\') *p = '\'';
    const uint32_t s = millis() / 1000;
    char out[900];
    snprintf(out, sizeof(out),
             "{\"volume\":%u,\"luce\":%u,\"standby\":%u,\"suoni\":%s,\"avvCalcio\":%s,\"avvRossi\":%s,\"avvF1\":%s,\"comp\":%u,"
             "\"info\":{\"Address\":\"%s  (sport-p4.local)\",\"Up for\":\"%lu h %02lu min\",\"Screen\":\"%s\","
             "\"Free internal RAM\":\"%u KB\",\"Free PSRAM\":\"%u KB\",\"Matches in progress\":\"%u\",\"F1\":\"%s\"}}",
             I.volume, I.luminosita, I.standbyMin, I.suoni ? "true" : "false", I.avvisiCalcio ? "true" : "false",
             I.avvisiRossi ? "true" : "false", I.avvisiF1 ? "true" : "false", I.compAttive,
             (wifiApAperto() ? WiFi.softAPIP() : WiFi.localIP()).toString().c_str(), (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60),
             boardIsScreenOn() ? "on" : "standby",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024), live, f1);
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

/* ---- WiFi ---------------------------------------------------------------- */
static void inviaWifi()
{
    /* uso=1: someone has touched the WiFi section in the last minute. An open
     * page alone is not enough, or a forgotten one would stop the board from
     * going back to the saved network. */
    if (s_server.hasArg("uso")) wifiPaginaInUso();
    static WifiStato w;                  /* only the web task uses it */
    wifiLeggiStato(w);
    JsonDocument d;
    d["ap"]        = w.ap;
    d["prova"]     = w.prova;
    d["scansione"] = w.scansione;
    d["ssid"]      = (const char *)w.ssid;
    d["esito"]     = (const char *)w.esito;
    JsonArray reti = d["reti"].to<JsonArray>();
    for (uint8_t i = 0; i < w.nReti; ++i) {
        JsonObject r = reti.add<JsonObject>();
        r["ssid"]     = (const char *)w.reti[i].ssid;
        r["rssi"]     = w.reti[i].rssi;
        r["protetta"] = w.reti[i].protetta;
    }
    String out;
    serializeJson(d, out);
    s_server.sendHeader("Cache-Control", "no-store");
    s_server.send(200, "application/json", out);
}

/* The header can only be sent by this page: another site open in the same
 * browser cannot change the network. */
static bool richiestaNostra()
{
    if (s_server.hasHeader("X-Sport-P4") && s_server.header("X-Sport-P4") == "1") return true;
    s_server.send(403, "text/plain", "forbidden");
    return false;
}

static void impostaWifi()
{
    if (!richiestaNostra()) return;
    const char *errore = wifiChiediProva(s_server.arg("ssid"), s_server.arg("pass"));
    if (errore != nullptr) s_server.send(400, "text/plain", errore);
    else                   s_server.send(202, "text/plain", "ok");
}

static void webTask(void *arg)
{
    (void)arg;
    /* wait for the Wi-Fi, or for the setup access point */
    while (WiFi.status() != WL_CONNECTED && !wifiApAperto()) vTaskDelay(pdMS_TO_TICKS(1000));

    s_server.on("/", HTTP_GET, []() {
        if (wifiApAperto()) wifiPaginaInUso();
        s_server.send_P(200, "text/html; charset=utf-8", PAGINA);
    });
    s_server.on("/api/stato", HTTP_GET, inviaStato);
    s_server.on("/api/imposta", HTTP_POST, imposta);
    s_server.on("/api/prova", HTTP_POST, prova);
    s_server.on("/api/riavvia", HTTP_POST, []() {
        s_server.send(200, "text/plain", "ok");
        delay(500);
        ESP.restart();
    });
    s_server.on("/api/wifi", HTTP_GET, inviaWifi);
    s_server.on("/api/wifi", HTTP_POST, impostaWifi);
    s_server.on("/api/wifi/scan", HTTP_POST, []() {
        if (!richiestaNostra()) return;
        wifiChiediScansione();
        s_server.send(202, "text/plain", "ok");
    });
    s_server.onNotFound([]() {
        if (wifiApAperto()) {            /* the phone checks for the Internet: show it the page */
            s_server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
            s_server.send(302, "text/plain", "");
            return;
        }
        s_server.send(404, "text/plain", "not found");
    });
    static const char *INTESTAZIONI[] = { "X-Sport-P4" };
    s_server.collectHeaders(INTESTAZIONI, 1);
    s_server.begin();
    bool mdns = false;

    while (true) {
        s_server.handleClient();
        if (!mdns && WiFi.status() == WL_CONNECTED) {
            mdns = true;
            if (MDNS.begin("sport-p4")) MDNS.addService("http", "tcp", 80);
            Serial.printf("[WEB] configuration on http://%s/  (http://sport-p4.local/)\n", WiFi.localIP().toString().c_str());
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void webBegin()
{
    xTaskCreatePinnedToCore(webTask, "web", 8192, nullptr, 1, nullptr, 0);
}
