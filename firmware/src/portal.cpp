#include "config.hpp"
#include "controls.hpp"
#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <qrcode.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <esp_netif_sta_list.h>
#include <atomic>
#include <new>

namespace cw {
namespace {
constexpr uint32_t idleMs=300000;
constexpr uint32_t finishGraceMs=900;
constexpr int qrLimit=41; // QR version 6
struct QrImage {
    uint8_t pixels[qrLimit][qrLimit];
    int size;
};
QrImage joinCode{}, pageCode{};
QrImage *encoding=nullptr;
SetupQr codeStage;
uint32_t checkedPhone=0;

class LocalServer : public WebServer {
public:
    explicit LocalServer(IPAddress ip):WebServer(ip,80) {}
    bool listening() { return bool(_server); }
    void tick() {
        // One speculative browser socket can otherwise occupy the only
        // handler for 5 s. Only retire a connection before its first byte.
        if (_currentStatus==HC_WAIT_READ && millis()-_statusChange>450 &&
            !_currentClient.available()) {
            _currentClient.stop();
            _currentStatus=HC_NONE;
        }
        if (_currentStatus==HC_NONE) _hostHeader="";
        handleClient();
    }
};
LocalServer *http=nullptr;
IPAddress apIP;
String authority, token;
bool started=false, finishing=false, opened=false, showCode=false;
uint32_t lastAction=0, finished=0;
wifi_ps_type_t previousSleep=WIFI_PS_MIN_MODEM;
uint32_t surveyAt=0;
int surveyResult=WIFI_SCAN_FAILED;
// Aggregate counts for this session only. The event task never handles
// HTTP or serial I/O. No addresses, names, keys or form fields are logged.
std::atomic<unsigned> joins{0}, leases{0}, drops{0};
std::atomic<bool> phoneHasIP{false};
unsigned landings=0, reads=0, scans=0, refreshes=0, rejected=0;
unsigned writes=0, savedNetworks=0, denyCode=0, denyRoute=0;
void countEvent(arduino_event_id_t event) {
    if (event==ARDUINO_EVENT_WIFI_AP_STACONNECTED) { ++joins; phoneHasIP=false; }
    else if (event==ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) { ++leases; phoneHasIP=true; }
    else if (event==ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) { ++drops; phoneHasIP=false; }
}

String randomHex(unsigned bytes) {
    static const char digits[]="0123456789abcdef";
    String result;
    result.reserve(bytes*2);
    for (unsigned i=0;i<bytes;++i) {
        uint8_t b=esp_random();
        result+=digits[b>>4];
        result+=digits[b&15];
    }
    return result;
}

void collectQR(esp_qrcode_handle_t code) {
    int n=esp_qrcode_get_size(code);
    if (!encoding || n<21 || n>qrLimit) return;
    for (int y=0;y<n;++y)
        for (int x=0;x<n;++x) encoding->pixels[y][x]=esp_qrcode_get_module(code,x,y);
    encoding->size=n;
}

bool encodeQR(QrImage &image,const String &payload) {
    esp_qrcode_config_t qr={collectQR,6,ESP_QRCODE_ECC_MED};
    encoding=&image;
    image.size=0;
    const auto status=esp_qrcode_generate(&qr,payload.c_str());
    encoding=nullptr;
    return status==ESP_OK && image.size>0;
}

bool hotspotPeer(IPAddress peer) {
    return peer[0]==apIP[0] && peer[1]==apIP[1] && peer[2]==apIP[2] &&
           peer[3]>1 && peer[3]<255;
}

bool phoneChanged(uint32_t now) {
    if (now-checkedPhone<250) return false;
    checkedPhone=now;
    wifi_sta_list_t clients{};
    if (esp_wifi_ap_get_sta_list(&clients)!=ESP_OK) return false;
    bool ready=phoneHasIP.load();
    // Rejoining with an unexpired lease need not generate a new event.
    if (clients.num && !ready) {
        esp_netif_sta_list_t assigned{};
        if (esp_netif_get_sta_list(&clients,&assigned)==ESP_OK && assigned.num)
            ready=hotspotPeer(IPAddress(assigned.sta[0].ip.addr));
    }
    return codeStage.update(clients.num>0,ready,now);
}

void headers() {
    http->sendHeader("Cache-Control","no-store");
    http->sendHeader("Referrer-Policy","same-origin");
    http->sendHeader("X-Content-Type-Options","nosniff");
    http->sendHeader("X-Frame-Options","DENY");
    http->sendHeader("Content-Security-Policy",
        "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; "
        "img-src 'self' data:; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'");
}

void json(const JsonDocument &response,int status=200) {
    String text;
    serializeJson(response,text);
    headers();
    http->send(status,"application/json; charset=utf-8",text);
}

void result(const char *err=nullptr,int code=200) {
    JsonDocument doc;
    doc["ok"]=!err;
    if (err) doc["error"]=err;
    json(doc,code);
}

bool deny(unsigned reason,const char *message) {
    ++rejected;
    denyCode=reason;
    denyRoute=http->uri()=="/api/action" ? 4 : http->uri()=="/api/scan" ? 3 :
              http->uri()=="/api/state" ? 2 : 1;
    result(message,403);
    return false;
}

bool allowed() {
    String host=http->hostHeader(), origin=http->header("Origin");
    host.trim();
    origin.trim();
    const WiFiClient client=http->client();
    if (client.localIP()!=apIP) return deny(1,"Connect to StopWatch_01 and scan Open Setup again. (A1)");
    if (!hotspotPeer(client.remoteIP())) return deny(2,"Reconnect to StopWatch_01. (A2)");
    if (host!=authority && host!=authority+":80")
        return deny(3,"Scan Open Setup to use the current watch address. (A3)");
    if (origin=="null")
        return deny(4,"Browser hid the page origin. Reopen Open Setup in Safari. (A4)");
    if (origin.length() && origin!="http://"+authority && origin!="http://"+authority+":80")
        return deny(5,"Close the old tab and scan Open Setup again. (A5)");
    if (finishing) { result("Session closed.",409); return false; }
    return true;
}

void landing() {
    // Only a direct visit to the local address opens setup. Connectivity
    // probes and foreign hosts never receive a redirect or a session token.
    if (http->method()!=HTTP_GET && http->method()!=HTTP_HEAD) {
        http->send(405,"text/plain",""); return;
    }
    if (http->uri()!="/") { http->send(404,"text/plain",""); return; }
    if (!allowed()) return;
    if (http->method()==HTTP_HEAD) {
        headers();
        http->setContentLength(strlen(portalHtml()));
        http->send(200,"text/html; charset=utf-8","");
        return;
    }
    ++landings;
    if (!opened) { opened=true; lastAction=millis(); }
    headers();
    http->send_P(200,"text/html; charset=utf-8",portalHtml());
}

void state() {
    if (!allowed()) return;
    ++reads;
    JsonDocument response;
    const bool connected=WiFi.status()==WL_CONNECTED;
    response["connected"]=connected ? WiFi.SSID() : String();
    response["active"]=active>=0 ? devices[active].id : String();
    response["token"]=token;
    JsonArray networks=response["networks"].to<JsonArray>();
    for (int i=0;i<settings::networkCount();++i) {
        networks.add<JsonObject>()["ssid"]=settings::ssid(i);
    }
    JsonArray computers=response["devices"].to<JsonArray>();
    for (int i=0;i<deviceCount;++i) {
        JsonObject computer=computers.add<JsonObject>();
        computer["id"]=devices[i].id;
        computer["name"]=devices[i].name;
    }
    JsonObject info=response["info"].to<JsonObject>();
    info["name"]="Codex Watch";
    info["version"]=firmwareVersion;
    const int level=M5.Power.getBatteryLevel();
    info["battery"]=level>=0 && level<=100 ? level : -1;
    info["status"]=connected ? "Connected" : "Offline";
    JsonObject audio=response["sound"].to<JsonObject>();
    audio["volume"]=sound.volume;
    audio["touch"]=sound.touch;
    audio["notifications"]=sound.notifications;
    audio["vibration"]=sound.vibration;
    audio["silent"]=sound.silent;
    json(response);
}

// Arduino-ESP32 2.0.17 collects the records on WIFI_EVENT_SCAN_DONE,
// including for scans started via ESP-IDF. Never read the driver list twice.
void beginSurvey(bool refresh) {
    if (surveyResult==WIFI_SCAN_RUNNING) return;
    WiFi.scanDelete();
    wifi_scan_config_t cfg{};
    cfg.scan_type=WIFI_SCAN_TYPE_ACTIVE;
    cfg.scan_time.active.min=0;
    cfg.scan_time.active.max=refresh ? 55 : 42;
    cfg.home_chan_dwell_time=refresh ? 125 : 32;
    surveyAt=millis();
    surveyResult=esp_wifi_scan_start(&cfg,false)==ESP_OK ? WIFI_SCAN_RUNNING : WIFI_SCAN_FAILED;
    if (refresh) ++refreshes;
}

void surveyTick() {
    if (surveyResult!=WIFI_SCAN_RUNNING) return;
    // A native async scan doesn't set Arduino's WIFI_SCANNING_BIT. Wait for
    // the completion event rather than interpreting an early -2 as failure.
    if (WiFi.getStatusBits() & WIFI_SCAN_DONE_BIT) {
        surveyResult=WiFi.scanComplete();
    } else if (millis()-surveyAt>4500) {
        esp_wifi_scan_stop();
        WiFi.scanDelete();
        surveyResult=WIFI_SCAN_FAILED;
    }
}

void scan() {
    if (!allowed()) return;
    ++scans;
    // Browser visits, reloads and polls read this session's cached
    // results. Only an explicit Refresh may start another radio scan.
    if (http->arg("refresh")=="1" && surveyResult!=WIFI_SCAN_RUNNING &&
        (!refreshes || millis()-surveyAt>=1200)) {
        lastAction=millis();
        beginSurvey(true);
    }
    const int count=surveyResult;
    if (count==WIFI_SCAN_FAILED) { result("Scan failed. Please try again."); return; }
    JsonDocument response;
    response["busy"]=count==WIFI_SCAN_RUNNING;
    JsonArray entries=response["networks"].to<JsonArray>();
    if (count!=WIFI_SCAN_RUNNING) {
        for (int i=0;i<count && i<256 && entries.size()<32;++i) {
            const auto auth=WiFi.encryptionType(i);
            if (auth!=WIFI_AUTH_OPEN && auth!=WIFI_AUTH_WPA2_PSK && auth!=WIFI_AUTH_WPA_WPA2_PSK &&
                auth!=WIFI_AUTH_WPA3_PSK && auth!=WIFI_AUTH_WPA2_WPA3_PSK) continue;
            const String ssid=WiFi.SSID(i);
            if (!settings::validSSID(ssid.c_str())) continue;
            bool found=false;
            for (JsonObject item:entries) if (ssid==item["ssid"].as<const char *>()) {found=true;break;}
            if (found) continue;
            JsonObject item=entries.add<JsonObject>();
            item["ssid"]=ssid;
            item["rssi"]=WiFi.RSSI(i);
            item["secure"]=auth!=WIFI_AUTH_OPEN;
        }
    }
    json(response);
}

void action() {
    ++writes;
    if (!allowed()) return;
    if (!http->header("Content-Type").startsWith("application/json") ||
        http->clientContentLength()<=0 || http->clientContentLength()>1024 ||
        http->arg("plain").length()!=size_t(http->clientContentLength())) {
        result("Expected a short JSON request.",400); return;
    }
    JsonDocument request;
    if (deserializeJson(request,http->arg("plain"),DeserializationOption::NestingLimit(2)) ||
        !request.is<JsonObject>()) { result("Invalid request.",400); return; }
    const JsonString supplied=request["token"].as<JsonString>();
    if (!supplied || supplied.size()!=token.length() || token!=supplied.c_str()) {
        deny(6,"Setup session changed. Scan Open Setup again. (A6)"); return;
    }
    lastAction=millis();
    if (request["action"]=="finish") {
        finishing=true;
        finished=millis();
        result();
    } else if (request["action"]=="activity") result();
    else {
        const char *error=settings::apply(request.as<JsonObjectConst>());
        if (!error && request["action"]=="wifiSave") ++savedNetworks;
        result(error);
    }
}

IPAddress chooseIP() {
    const IPAddress first(192,168,4,1), second(192,168,5,1);
    if (WiFi.status()!=WL_CONNECTED) return first;
    uint32_t mask=WiFi.subnetMask(), network=uint32_t(WiFi.localIP())&mask;
    if ((uint32_t(first)&mask)!=network) return first;
    if ((uint32_t(second)&mask)!=network) return second;
    return IPAddress(172,23,4,1);
}
} // namespace

bool startPortal() {
    if (started) return true;
    settings::pauseStation();
    static const wifi_event_id_t counter=WiFi.onEvent(countEvent);
    (void)counter;
    joins=0; leases=0; drops=0;
    phoneHasIP=false;
    codeStage=SetupQr{};
    checkedPhone=0;
    landings=reads=scans=refreshes=rejected=0;
    writes=savedNetworks=denyCode=denyRoute=0;
    previousSleep=WiFi.getSleep();
    started=true;
    if (!WiFi.mode(WIFI_AP_STA)) { stopPortal(); return false; }
    WiFi.setSleep(false);
    // ESP hardware RNG has RF entropy while Wi-Fi is running. One client
    // is admitted at a time; no credentials or bearer tokens are logged.
    const String ssid="StopWatch_01";
    const String password=randomHex(16);
    token=randomHex(24);
    apIP=chooseIP();
    authority=apIP.toString();
    // A local-only accessory has no Internet gateway. With gateway zero
    // the ESP-IDF DHCP server omits the default router option.
    if (password.length()!=32 || token.length()!=48 ||
        !WiFi.softAP(ssid.c_str(),password.c_str(),1,0,1) ||
        WiFi.softAPSSID()!=ssid ||
        !WiFi.softAPConfig(apIP,IPAddress(0,0,0,0),IPAddress(255,255,255,0))) {
        stopPortal(); return false;
    }
    String payload="WIFI:T:WPA;S:"+ssid+";P:"+password+";;";
    if (!encodeQR(joinCode,payload) || !encodeQR(pageCode,"http://"+authority+"/")) {
        stopPortal(); return false;
    }
    http=new (std::nothrow) LocalServer(apIP);
    if (!http) { stopPortal(); return false; }
    const char *keys[]={"Origin","Content-Type"};
    http->collectHeaders(keys,2);
    http->on("/",HTTP_GET,landing);
    http->on("/api/state",HTTP_GET,state);
    http->on("/api/scan",HTTP_GET,scan);
    http->on("/api/action",HTTP_POST,action);
    http->onNotFound(landing);
    http->begin();
    if (!http->listening()) { stopPortal(); return false; }
    // Finish the initial scan before revealing this session's code. The
    // main loop continues servicing buttons, USB and the speaker throughout.
    beginSurvey(false);
    showCode=true;
    lastAction=millis();
    return true;
}

void drawQR() {
    const QrImage &image=codeStage.browser ? pageCode : joinCode;
    const int qrSize=image.size;
    const auto &qrPixels=image.pixels;
    if (!started || !qrSize) return;
    auto &display=M5.Display;
    // On the 466 px dial the 25-module browser code needs the widest quiet
    // zone. Its 40 px margin on each side fits inside the round screen.
    int edge[qrLimit+1];
    for (int i=0;i<=qrSize;++i) edge[i]=qrEdge(i,qrSize);
    const int left=(display.width()-qrSide)/2, top=(display.height()-qrSide)/2;
    display.startWrite();
    display.fillScreen(TFT_WHITE);
    for (int row=0;row<qrSize;++row) {
        int col=0;
        while (col<qrSize) {
            if (!qrPixels[row][col]) { ++col; continue; }
            int start=col;
            while (col<qrSize && qrPixels[row][col]) ++col;
            display.fillRect(left+edge[start],top+edge[row],
                             edge[col]-edge[start],edge[row+1]-edge[row],TFT_BLACK);
        }
    }
    display.setTextDatum(middle_center);
    display.setFont(&fonts::FreeSans9pt7b);
    display.setTextSize(1);
    display.setTextColor(display.color565(54,62,73),TFT_WHITE);
    display.drawString(codeStage.browser ? "Open Setup" : "Join Wi-Fi",display.width()/2,qrLabelY);
    display.endWrite();
}

void stopPortal() {
    if (!started) return;
    started=false;
    if (http) {
        http->client().stop();
        http->stop();
        delete http;
        http=nullptr;
    }
    token="";
    authority="";
    memset(&joinCode,0,sizeof(joinCode));
    memset(&pageCode,0,sizeof(pageCode));
    phoneHasIP=false;
    codeStage=SetupQr{};
    opened=finishing=showCode=false;
    if (surveyResult==WIFI_SCAN_RUNNING) esp_wifi_scan_stop();
    surveyResult=WIFI_SCAN_FAILED;
    WiFi.scanDelete();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(previousSleep);
    settings::resumeStation();
}

bool portalTick() {
    if (!started) return false;
    const uint32_t now=millis();
    if (finishing ? now-finished>=finishGraceMs : now-lastAction>=idleMs) {
        stopPortal();
        return false;
    }
    surveyTick();
    if (showCode && surveyResult!=WIFI_SCAN_RUNNING) {
        showCode=false;
        drawQR();
        lastAction=millis();
    }
    if (!showCode && !finishing && phoneChanged(now)) drawQR();
    http->tick();
    return true;
}

void reportPortal(bool freshReply) {
    const bool wifi=WiFi.status()==WL_CONNECTED;
    Serial.printf("CW/1 AP open=%u clients=%u joined=%u leases=%u left=%u page=%u state=%u list=%u refresh=%u blocked=%u webqr=%u post=%u saved=%u deny=%u route=%u wifi=%u link=%u scan=%s up=%lu reset=%u vol=%u\r\n",
        unsigned(started),started ? unsigned(WiFi.softAPgetStationNum()) : 0U,
        joins.load(),leases.load(),drops.load(),landings,reads,scans,refreshes,rejected,
        unsigned(codeStage.browser),writes,savedNetworks,denyCode,denyRoute,
        unsigned(wifi),unsigned(!started && wifi && freshReply),
        surveyResult==WIFI_SCAN_RUNNING ? "busy" : surveyResult>=0 ? "ready" : started ? "failed" : "idle",
        millis()/1000,unsigned(esp_reset_reason()),unsigned(sound.volume));
}
} // namespace cw
