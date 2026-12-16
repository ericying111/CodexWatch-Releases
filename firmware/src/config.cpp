#include "config.hpp"
#include "station.hpp"
#include "presets.hpp"
#include <atomic>
#include <WiFi.h>
#include <esp_wifi.h>
#include <mbedtls/md.h>

namespace cw {
Computer devices[maxDevices];
int deviceCount=0, active=-1;
SoundSettings sound;

namespace {
// A single NVS blob gives each edit (including USB Wi-Fi + PC) one commit.
// Fixed bounds avoid a JSON string exceeding the NVS string limit, and keep
// credentials and temporary copies off the small Arduino loop-task stack.
struct Network { char ssid[33], password[64]; };
struct Machine { char name[21]; uint8_t key[32], address[4]; };
struct Store {
    uint32_t magic;
    uint8_t count, paired, seeded;
    char last[33], target[17];
    char imported[maxDevices][17];
    Network networks[maxNetworks];
    Machine pcs[maxDevices];
};
constexpr uint32_t format = 0x43573201;
static_assert(sizeof(Store)<2048, "Keep room in NVS for atomic updates");
Store saved{}, edit{}, check{};
Preferences *storage=nullptr;
bool writable=false, paused=false, wasConnected=false;
String requested, verifyingWifi;
bool savedWifiEvent=false;
enum class Phase { Start, Trying, Scan };
Phase phase=Phase::Start;
StationRetry retry;
uint32_t since=0;
uint16_t tried=0;
int cursor=0;
bool fullScan=false, joining=false;
wifi_ps_type_t normalSleep=WIFI_PS_MIN_MODEM;
unsigned attempts=0;
std::atomic<unsigned> lastFailure{0}, associations{0};

void stationEvent(arduino_event_t *event) {
    if (event->event_id==ARDUINO_EVENT_WIFI_STA_CONNECTED) ++associations;
    if (event->event_id==ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
        const unsigned reason=event->event_info.wifi_sta_disconnected.reason;
        if (reason!=WIFI_REASON_ASSOC_LEAVE) lastFailure=reason;
    }
}

void endAttempt() {
    if (joining) WiFi.setSleep(normalSleep);
    joining=false;
}

// Keep the original network/PC blob ABI stable. Store the audio sliders
// and toggles together as a tagged NVS integer, separate from credentials.
constexpr uint32_t audioTag=0x534e0000;
void loadSound(uint32_t flags) {
    if ((flags&0xfffff800U)!=audioTag || (flags&127)>100) return;
    sound.volume=flags&127;
    sound.touch=flags&(1U<<7);
    sound.notifications=flags&(1U<<8);
    sound.vibration=flags&(1U<<9);
    sound.silent=flags&(1U<<10);
}

const char *saveSound(JsonObjectConst obj) {
    if (!obj["volume"].is<int>() || obj["volume"].is<bool>() ||
        !obj["touch"].is<bool>() || !obj["notifications"].is<bool>() ||
        !obj["vibration"].is<bool>() || !obj["silent"].is<bool>())
        return "Invalid sound settings.";
    int volume=obj["volume"].as<int>();
    if (volume<0 || volume>100) return "Choose a volume between 0 and 100.";
    uint32_t flags=audioTag|uint32_t(volume)|
        (uint32_t(obj["touch"].as<bool>())<<7)|
        (uint32_t(obj["notifications"].as<bool>())<<8)|
        (uint32_t(obj["vibration"].as<bool>())<<9)|
        (uint32_t(obj["silent"].as<bool>())<<10);
    if (storage->getUInt("audio",0)!=flags &&
        (storage->putUInt("audio",flags)!=sizeof(flags) || storage->getUInt("audio",0)!=flags))
        return "Could not save sound settings.";
    loadSound(flags);
    return nullptr;
}

String hex(const uint8_t *bytes, size_t n) {
    static const char digits[]="0123456789abcdef";
    String result;
    result.reserve(n*2);
    for (size_t i=0;i<n;++i) {
        result+=digits[bytes[i]>>4];
        result+=digits[bytes[i]&15];
    }
    return result;
}

String identity(const Machine &pc) {
    uint8_t out[32];
    if (mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
            pc.key,32,reinterpret_cast<const uint8_t *>("CW-ID"),5,out)) return "";
    return hex(out,8);
}

int findPC(const Store &s,const String &id) {
    if (id.length()!=16) return -1;
    for (int i=0;i<s.paired;++i) if (identity(s.pcs[i])==id) return i;
    return -1;
}

int findNetwork(const Store &s,const String &ssid) {
    for (int i=0;i<s.count;++i) if (ssid==s.networks[i].ssid) return i;
    return -1;
}

bool validName(const String &name) {
    if (!name.length() || name.length()>20 || name[0]==' ' || name[name.length()-1]==' ') return false;
    for (unsigned i=0;i<name.length();++i) if (name[i]<32 || name[i]>126) return false;
    return true;
}

// Reject non-string JSON and embedded NULs before copying into fixed buffers.
String field(JsonObjectConst obj,const char *name) {
    JsonString text=obj[name].as<JsonString>();
    if (!text || strlen(text.c_str())!=text.size()) return "";
    return String(text.c_str());
}

bool validStore(const Store &s) {
    if (s.magic!=format || s.count>maxNetworks || s.paired>maxDevices || s.seeded>maxDevices ||
        s.target[16] || s.last[32]) return false;
    for (int i=0;i<s.seeded;++i) if (s.imported[i][16]) return false;
    for (int i=0;i<s.count;++i) {
        const Network &n=s.networks[i];
        if (n.ssid[32] || n.password[63] || !settings::validSSID(n.ssid) ||
            strlen(n.password)<8 || findNetwork(s,n.ssid)!=i) return false;
    }
    for (int i=0;i<s.paired;++i) if (s.pcs[i].name[20]) return false;
    for (int i=0;i<s.paired;++i) {
        const Machine &m=s.pcs[i];
        if (!validName(m.name) || findPC(s,identity(m))!=i) return false;
    }
    return !s.target[0] || findPC(s,s.target)>=0;
}

void publish() {
    active=-1;
    deviceCount=saved.paired;
    for (int i=0;i<maxDevices;++i) {
        Computer &pc=devices[i];
        if (i>=deviceCount) { pc=Computer{}; continue; }
        const Machine &m=saved.pcs[i];
        pc.id=identity(m);
        pc.key=hex(m.key,32);
        pc.name=m.name;
        const uint8_t *a=m.address;
        pc.host=a[0] ? IPAddress(a[0],a[1],a[2],a[3]).toString() : String();
        if (pc.id==saved.target) active=i;
    }
}

bool commit() {
    if (!writable || !validStore(edit)) return false;
    if (memcmp(&edit,&saved,sizeof(Store))==0) return true;
    if (storage->putBytes("cw2",&edit,sizeof(Store))!=sizeof(Store) ||
        storage->getBytes("cw2",&check,sizeof(Store))!=sizeof(Store) ||
        memcmp(&check,&edit,sizeof(Store))) return false;
    saved=edit;
    publish();
    return true;
}

bool parseComputer(Machine &m,const String &name,const String &key,const String &host) {
    if (!validName(name) || key.length()!=64) return false;
    m=Machine{};
    name.toCharArray(m.name,sizeof(m.name));
    bool nonzero=false;
    for (int i=0;i<64;++i) {
        if (!isxdigit(static_cast<unsigned char>(key[i]))) return false;
        int digit=key[i]<='9' ? key[i]-'0' : tolower(key[i])-'a'+10;
        m.key[i/2]=(m.key[i/2]<<4)|digit;
        nonzero|=digit!=0;
    }
    if (!nonzero) return false;
    if (host.length()) {
        IPAddress ip;
        if (!ip.fromString(host) || ip.toString()!=host ||
            !(ip[0]==10 || (ip[0]==192 && ip[1]==168) ||
              (ip[0]==172 && ip[1]>=16 && ip[1]<=31))) return false;
        for (int i=0;i<4;++i) m.address[i]=ip[i];
    }
    return true;
}

bool addPC(const Machine &pc) {
    String id=identity(pc);
    if (id.length()!=16 || edit.paired>=maxDevices || findPC(edit,id)>=0) return false;
    if (!edit.paired) id.toCharArray(edit.target,sizeof(edit.target));
    edit.pcs[edit.paired++]=pc;
    return true;
}

const char *saveNetwork(const String &ssid,const String &pwd) {
    if (!settings::validSSID(ssid.c_str())) return "Use an SSID of 1 to 32 UTF-8 bytes.";
    if (pwd.length()<8 || pwd.length()>63) return "Use a password of 8 to 63 bytes.";
    int i=findNetwork(edit,ssid);
    if (i<0) {
        if (edit.count>=maxNetworks) return "Network list full. Remove a saved network first.";
        i=edit.count++;
    }
    Network &n=edit.networks[i];
    n=Network{};
    ssid.toCharArray(n.ssid,sizeof(n.ssid));
    pwd.toCharArray(n.password,sizeof(n.password));
    return nullptr;
}

bool stageUsb(const String &raw) {
    JsonDocument doc;
    if (raw.length()>768 || deserializeJson(doc,raw,DeserializationOption::NestingLimit(2))) return false;
    JsonObjectConst obj=doc.as<JsonObjectConst>();
    String host=field(obj,"host");
    Machine pc;
    if (!host.length() || !parseComputer(pc,"MY PC",field(obj,"key"),host) ||
        saveNetwork(field(obj,"ssid"),field(obj,"password"))) return false;
    int i=findPC(edit,identity(pc));
    if (i>=0) {
        // USB may refresh the address but never silently replace a name/key.
        memcpy(edit.pcs[i].address,pc.address,4);
        return true;
    }
    if (edit.paired) snprintf(pc.name,sizeof(pc.name),"PC %d",edit.paired+1);
    return addPC(pc);
}

void importPresets() {
    edit=saved;
    for (const auto &preset:presets) {
        if (!preset.name || edit.seeded>=maxDevices) break;
        Machine pc;
        if (!parseComputer(pc,preset.name,preset.key,preset.host)) continue;
        const String id=identity(pc);
        bool imported=false;
        for (int i=0;i<edit.seeded;++i) if (id==edit.imported[i]) imported=true;
        if (imported || (findPC(edit,id)<0 && !addPC(pc))) continue;
        // Remember deletions even after a power cycle or firmware update.
        id.toCharArray(edit.imported[edit.seeded++],17);
    }
    if (edit.seeded!=saved.seeded) commit();
}

void attempt(int i,uint32_t now) {
    const Network &n=saved.networks[i];
    tried|=1U<<i;
    cursor=(i+1)%saved.count;
    ++attempts;
    WiFi.setScanMethod(fullScan ? WIFI_ALL_CHANNEL_SCAN : WIFI_FAST_SCAN);
    normalSleep=WiFi.getSleep();
    joining=true;
    WiFi.setSleep(false);
    WiFi.begin(n.ssid,n.password);
    phase=Phase::Trying;
    since=now;
}

void roundFailed(uint32_t now) {
    retry.roundFailed(now);
    phase=Phase::Start;
}
} // namespace

void beginConfig(Preferences &prefs) {
    storage=&prefs;
    loadSound(prefs.getUInt("audio",0));
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.onEvent(stationEvent);
    if (prefs.isKey("cw2")) {
        // Unknown/corrupt formats must not be replaced with an empty store.
        if (prefs.getBytesLength("cw2")!=sizeof(Store) ||
            prefs.getBytes("cw2",&check,sizeof(Store))!=sizeof(Store) || !validStore(check)) return;
        saved=check;
        writable=true;
        publish();
    } else {
        saved.magic=format;
        writable=true;
        const String legacy=prefs.getString("wifi","");
        if (legacy.length()) {
            edit=saved;
            if (!stageUsb(legacy)) { writable=false; return; }
            if (!commit()) {
                // Keep the original key on disk and use the legacy data in RAM.
                saved=edit;
                publish();
                writable=false;
            } else prefs.remove("wifi");
        }
    }
    if (writable) importPresets();
    if (hasWifi()) WiFi.mode(WIFI_STA);
}

bool hasWifi() { return saved.count>0; }
void reportStation() {
    // Only numeric, volatile diagnostics. Never export a network identifier.
    Serial.printf("CW/1 STA tries=%u joins=%u assoc=%u status=%u reason=%u wide=%u\r\n",
        attempts,associations.load(),unsigned(bool(WiFi.getStatusBits() & STA_CONNECTED_BIT)),
        unsigned(WiFi.status()),lastFailure.load(),unsigned(fullScan));
}
bool takeWifiSaved() {
    const bool event=savedWifiEvent;
    savedWifiEvent=false;
    return event;
}
bool saveUsb(const String &rawJson) {
    edit=saved;
    return stageUsb(rawJson) && commit();
}

// Enroll this PC independently of Wi-Fi. Re-enrolling the same key can
// change its label, but cannot replace another PC or change the target.
bool saveUsbComputer(const String &rawJson) {
    if (!writable || rawJson.length()>192) return false;
    JsonDocument doc;
    if (deserializeJson(doc,rawJson,DeserializationOption::NestingLimit(2))) return false;
    JsonObjectConst obj=doc.as<JsonObjectConst>();
    Machine pc;
    if (obj.size()!=2 || !parseComputer(pc,field(obj,"name"),field(obj,"key"),"")) return false;
    edit=saved;
    const int index=findPC(edit,identity(pc));
    for (int i=0;i<edit.paired;++i)
        if (i!=index && String(pc.name).equalsIgnoreCase(edit.pcs[i].name)) return false;
    if (index>=0) {
        if (memcmp(edit.pcs[index].key,pc.key,sizeof(pc.key))) return false;
        memcpy(edit.pcs[index].name,pc.name,sizeof(pc.name));
    } else if (!addPC(pc)) return false;
    return commit();
}

bool selectDevice(int index) {
    if (index<0 || index>=deviceCount) return false;
    edit=saved;
    devices[index].id.toCharArray(edit.target,sizeof(edit.target));
    return commit();
}

void retryWifiOnInput() {
    if (!paused && phase==Phase::Start) retry.retryNow();
}

// Try the last successful SSID first. Then scan asynchronously and try
// visible saved networks by signal strength, with round-robin fallback
// for hidden SSIDs. Each failed candidate can run only once per round.
void networkTick() {
    if (paused || !hasWifi()) return;
    const uint32_t now=millis();
    if (WiFi.status()==WL_CONNECTED) {
        if (!wasConnected) {
            endAttempt();
            retry.reset();
            fullScan=false;
            wasConnected=true;
            const String name=WiFi.SSID();
            // Only the first attempt explicitly requested by the phone can
            // produce a success chime. A restore/fallback never arms it.
            if (verifyingWifi.length() && name==verifyingWifi) savedWifiEvent=true;
            verifyingWifi="";
            if (name!=saved.last && findNetwork(saved,name)>=0) {
                edit=saved;
                name.toCharArray(edit.last,sizeof(edit.last));
                commit();
            }
        }
        return;
    }
    if (wasConnected) { phase=Phase::Start; wasConnected=false; }
    if (phase==Phase::Start) {
        if (!retry.ready(now)) return;
        int i=findNetwork(saved,requested);
        verifyingWifi=i>=0 ? requested : String();
        requested="";
        if (i<0) i=findNetwork(saved,saved.last);
        tried=0;
        attempt(i<0 ? 0 : i,now);
    } else if (phase==Phase::Trying) {
        if (!stationExpired(now,since,WiFi.getStatusBits() & STA_CONNECTED_BIT)) return;
        endAttempt();
        fullScan=true;
        verifyingWifi="";
        WiFi.disconnect(false,false);
        since=now;
        if (tried==((1U<<saved.count)-1)) { roundFailed(now); return; }
        WiFi.scanNetworks(true,false,false,180);
        phase=Phase::Scan;
    } else if (phase==Phase::Scan) {
        const int count=WiFi.scanComplete();
        if (count==WIFI_SCAN_RUNNING && now-since<5000) return;
        if (count==WIFI_SCAN_RUNNING) esp_wifi_scan_stop();
        int best=-1, signal=-1000;
        for (int n=0;n<count && n<256;++n) {
            int i=findNetwork(saved,WiFi.SSID(n));
            if (i>=0 && !(tried&(1U<<i)) && WiFi.RSSI(n)>signal) {
                best=i;
                signal=WiFi.RSSI(n);
            }
        }
        WiFi.scanDelete();
        if (best<0) {
            for (int n=0;n<saved.count;++n) {
                int i=(cursor+n)%saved.count;
                if (!(tried&(1U<<i))) { best=i; break; }
            }
        }
        if (best>=0) attempt(best,now);
        else roundFailed(now);
    }
}

namespace settings {
int networkCount() { return saved.count; }
const char *ssid(int i) { return i>=0 && i<saved.count ? saved.networks[i].ssid : ""; }
bool validSSID(const char *text) {
    if (!text || !*text || strlen(text)>32) return false;
    const auto *s=reinterpret_cast<const uint8_t *>(text);
    while (*s) {
        uint8_t c=*s++;
        if (c<32 || c==127) return false;
        if (c<128) continue;
        if (c<194 || c>244 || (c==224 && *s<160) || (c==237 && *s>=160) ||
            (c==240 && *s<144) || (c==244 && *s>=144)) return false;
        int left=c<224 ? 1 : c<240 ? 2 : 3;
        while (left--) if ((*s++ & 192)!=128) return false;
    }
    return true;
}

void pauseStation() {
    endAttempt();
    paused=true;
    verifyingWifi="";
    savedWifiEvent=false;
    if (WiFi.scanComplete()==WIFI_SCAN_RUNNING) esp_wifi_scan_stop();
    WiFi.scanDelete();
    if (WiFi.status()!=WL_CONNECTED) WiFi.disconnect(false,false);
}

void resumeStation() {
    if (WiFi.scanComplete()==WIFI_SCAN_RUNNING) esp_wifi_scan_stop();
    WiFi.scanDelete();
    if (!hasWifi()) WiFi.mode(WIFI_OFF);
    else if (requested.length() || findNetwork(saved,WiFi.SSID())<0) WiFi.disconnect(false,true);
    retry.reset();
    phase=Phase::Start;
    wasConnected=false;
    paused=false;
}

const char *apply(JsonObjectConst obj) {
    if (!writable) return "Storage unavailable. Existing settings were preserved.";
    const String action=field(obj,"action"), ssid=field(obj,"ssid"), name=field(obj,"name");
    if (action=="soundSave") return saveSound(obj);
    edit=saved;
    if (action=="wifiSave") {
        const char *err=saveNetwork(ssid,field(obj,"password"));
        if (err) return err;
    } else if (action=="wifiDelete") {
        int i=findNetwork(edit,ssid);
        if (i<0) return "Unknown network.";
        if (ssid==edit.last) memset(edit.last,0,sizeof(edit.last));
        for (;i+1<edit.count;++i) edit.networks[i]=edit.networks[i+1];
        edit.networks[--edit.count]=Network{};
    } else if (action=="deviceAdd") {
        Machine pc;
        if (!parseComputer(pc,name,field(obj,"key"),"")) return "Check the name and pairing key.";
        if (!addPC(pc)) return "Device already paired or list full.";
    } else {
        const String id=field(obj,"id");
        int i=findPC(edit,id);
        if (i<0) return "Unknown device.";
        if (action=="deviceRename") {
            if (!validName(name)) return "Use 1 to 20 printable ASCII characters.";
            name.toCharArray(edit.pcs[i].name,sizeof(edit.pcs[i].name));
        } else if (action=="deviceDelete") {
            if (id==edit.target) memset(edit.target,0,sizeof(edit.target));
            for (;i+1<edit.paired;++i) edit.pcs[i]=edit.pcs[i+1];
            edit.pcs[--edit.paired]=Machine{};
        } else if (action=="deviceMove") {
            int dir=obj["dir"]|0;
            if ((dir!=1 && dir!=-1) || i+dir<0 || i+dir>=edit.paired) return "Invalid device position.";
            std::swap(edit.pcs[i],edit.pcs[i+dir]);
        } else return "Unknown action.";
    }
    if (!commit()) return "Could not save settings.";
    if (action=="wifiSave") requested=ssid;
    if (action=="wifiDelete" && requested==ssid) requested="";
    return nullptr;
}
} // namespace settings
} // namespace cw
