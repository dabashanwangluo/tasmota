// Host-only test harness. verify.py replaces marked sections from the current source tree.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <map>
#include <string>
#include <vector>
#include <LList.h>
#define PSTR(s) (s)
#define AddLog(...) ((void)0)
#define snprintf_P snprintf
#ifdef FIRMWARE_ZB_GW03
constexpr bool gw = true;
#else
constexpr bool gw = false;
#endif
static uint32_t now_ms;
static uint32_t millis() { return now_ms; }
constexpr uint32_t USE_ZIGBEE_COALESCE_ATTR_TIMER = 350, ZIGBEE_POLLING = 100;
constexpr int localShortAddr = 0;
//GW_CLOCK
enum { ZCL_DEFAULT_RESPONSE, ZCL_REPORT_ATTRIBUTES, ZCL_WRITE_ATTRIBUTES,
       ZCL_READ_ATTRIBUTES_RESPONSE, ZCL_READ_ATTRIBUTES,
       ZCL_READ_REPORTING_CONFIGURATION_RESPONSE, ZCL_CONFIGURE_REPORTING_RESPONSE,
       ZCL_WRITE_ATTRIBUTES_RESPONSE };
struct SBuffer {
    std::vector<uint8_t> bytes;
    unsigned capacity;
    SBuffer(unsigned cap = 256): capacity(cap) {}
    uint32_t len() const { return bytes.size(); }
    void setLen(unsigned n) { assert(n <= capacity); bytes.resize(n); }
    void add8(uint8_t b) { assert(bytes.size() < capacity); bytes.push_back(b); }
    uint8_t get8(size_t i) const { return bytes.at(i); }
    void set8(size_t i, uint8_t v) { bytes.at(i) = v; }
    SBuffer subBuffer(size_t start, size_t n) {
        SBuffer out(n);
        for (size_t i = 0; i < n; ++i) { out.add8(get8(start+i)); }
        return out;
    }
};
struct Z_attribute_list {
    uint8_t src_ep = 0, lqi = 0;
    uint16_t group_id = 0;
    std::map<std::string,int> values;
    bool isEmpty() const { return values.empty(); }
    bool findAttribute(const char *name) const { return values.count(name); }
    void reset() { values.clear(); }
    void setBattPercent(int) {}
    Z_attribute_list& addAttributeCmd(int,int,int,bool) { return *this; }
    void setBuf(const SBuffer&,int,int) {}
};
struct Message { int device; std::string key; int value; };
static std::vector<Message> out;
struct Z_Device {
    Z_attribute_list attr_list;
    uint16_t addr = 0;
    unsigned batt_percent = 0;
    bool valid() const { return addr != 0; }
    bool validBatteryPercent() const { return false; }
    void setLQI(uint8_t) {}
    void setLastSeenNow() {}
    void jsonPublishAttrList(const char *, const Z_attribute_list &a, bool) {
        for (const auto &e: a.values) out.push_back({addr, e.first, e.second});
    }
};
struct { int device, groupaddr, endpoint; } gZbLastMessage;
struct Config { struct { bool zigbee_include_time = false; } flag5; } config;
static Config *Settings = &config;
#define D_JSON_ZIGBEE_RECEIVED "ZbReceived"
Z_Device device_unk;
void saveZigbeeDevices() { assert(false); }
//GW_TIMER_TYPES
struct Z_Devices {
    std::map<uint16_t,Z_Device> devices;
    LList<Z_Deferred> _deferred;
    uint32_t _saveTimer = 0;
    Z_Device &findShortAddr(uint16_t a) {
        auto it = devices.find(a);
        return it == devices.end() ? device_unk : it->second;
    }
    Z_Device &getShortAddr(uint16_t a) { devices[a].addr = a; return devices[a]; }
    //GW_PENDING
    void deviceWasReached(uint16_t) {}
    void resetTimersForDevice(uint16_t,uint16_t,uint8_t,uint16_t=0xFFFF,uint8_t=0xFF);
    void setTimer(uint16_t,uint16_t,uint32_t,uint16_t,uint8_t,uint8_t,uint32_t,Z_DeviceTimer);
    void runTimer();
    bool jsonIsConflict(uint16_t a, const Z_attribute_list &incoming) {
        auto &pending = findShortAddr(a).attr_list;
        if (!pending.isEmpty() && pending.src_ep != incoming.src_ep) return true;
        for (const auto &kv : incoming.values) {
            if (pending.values.count(kv.first) && pending.values.at(kv.first) != kv.second) return true;
        }
        return false;
    }
    void jsonAppend(uint16_t a, const Z_attribute_list &incoming) {
        auto &p = getShortAddr(a).attr_list;
        p.src_ep = incoming.src_ep;
        p.values.insert(incoming.values.begin(), incoming.values.end());
    }
    void jsonPublishNow(uint16_t, Z_attribute_list &);
    void jsonPublishFlush(uint16_t);
} zigbee_devices;
//GW_TIMER_DEFS
//GW_PUBLISH_FLUSH
//GW_PUBLISH_NOW
static unsigned probes;
void Z_Query_Battery(uint16_t) { ++probes; }
void Z_postProcessAttributes(uint16_t, uint8_t, Z_attribute_list &) {}
class ZCLFrame { public:
    uint16_t src = 1, cluster = 0x0101;
    uint8_t ep = 1;
    int cmd = ZCL_REPORT_ATTRIBUTES;
    std::string key = "LockState";
    int value = 1;
    bool specific = false;
    SBuffer payload;
    void log() {}
    uint16_t getSrcAddr() const {return src;}
    uint16_t getGroupAddr() const {return 0;}
    uint16_t getClusterId() const {return cluster;}
    uint8_t getLinkQuality() const {return 100;}
    uint8_t getSrcEndpoint() const {return ep;}
    int getCmdId() const {return cmd;}
    int getDirection() const {return 0;}
    bool isClusterSpecificCommand() const {return specific;}
    void parseResponse() {if (payload.len()>=2) out.push_back({src,"response",0});}
    void parseReportAttributes(Z_attribute_list &a) { if (!key.empty()) a.values[key]=value; }
    void parseReadAttributesResponse(Z_attribute_list &a) {parseReportAttributes(a);}
    void parseClusterSpecificCommand(Z_attribute_list &a) {parseReportAttributes(a);}
    void parseReadAttributes(uint16_t, Z_attribute_list &) {}
    void parseReadConfigAttributes(uint16_t, Z_attribute_list &) {}
    void parseConfigAttributes(uint16_t, Z_attribute_list &) {}
    void parseWriteAttributesResponse(Z_attribute_list &) {}
    void generateSyntheticAttributes(Z_attribute_list &) {}
    void removeInvalidAttributes(Z_attribute_list &) {}
    void applySynonymAttributes(Z_attribute_list &) {}
    void computeSyntheticAttributes(Z_attribute_list &) {}
    void generateCallBacks(Z_attribute_list &) {}
};
//GW_INCOMING

//GW_SERIAL_CONST
#endif
enum { GPIO_ZIGBEE_RX, GPIO_ZIGBEE_TX, GPIO_ZIGBEE_RST, OUTPUT };
bool PinUsed(int pin, int=0) { return pin != GPIO_ZIGBEE_RST; }
int Pin(int id, int=0) { return id; }
void digitalWrite(int,int) {}
void pinMode(int,int) {}
void Z_LedStatusSet(bool) {}
void yield() {}
struct { bool active, init_phase, state_machine; } zigbee;
struct { int seriallog_level; } TasmotaGlobal;
static bool uart_valid = true, uart_begin = true, uart_installed = true;
struct TasmotaSerial {
    std::deque<uint8_t> fifo;
    unsigned requested;
    TasmotaSerial(int,int,int,int,unsigned n): requested(n) {}
    bool isValid() const { return uart_valid; }
    bool begin(int speed) { assert(speed==115200); return uart_begin; }
    const bool *getesp32hws() const { return &uart_installed; }
    void flush() { assert(uart_valid && uart_begin && uart_installed); }
    bool available() const { return !fifo.empty(); }
    int read() { auto b=fifo.front(); fifo.pop_front(); return b; }
    void enqueue(uint8_t b) { if (fifo.size()<requested) fifo.push_back(b); }
};
TasmotaSerial *ZigbeeSerial = nullptr;
SBuffer *zigbee_buffer = nullptr;
static unsigned complete;
void ZigbeeProcessInputRaw(const SBuffer&) {++complete;}
//GW_SERIAL_INIT
//GW_SERIAL_READ

static void reset() {zigbee_devices.devices.clear(); zigbee_devices._deferred.reset(); out.clear(); probes = 0; now_ms = 0;}
static void tick(uint32_t t) { now_ms = t; zigbee_devices.runTimer(); }
static void receive(ZCLFrame &f, uint32_t t) { tick(t); Z_IncomingMessage(f); }

static void test_reports() {
    ZCLFrame f;
    reset();
    for (auto t : {0,60,180,300,349}) receive(f,t);
    assert(out.empty() && probes == 5);
    tick(350);
    assert(out.size() == (gw ? 1U : 0U));
    tick(699);
    assert(out.size()==1 && out[0].value==1 && zigbee_devices._deferred.isEmpty());
    reset();
    f.key="DoorState"; f.cmd=ZCL_READ_ATTRIBUTES_RESPONSE;
    receive(f,0);
    f.key="BatteryPercentage"; f.cluster=1; f.value=96;
    receive(f,300);
    tick(350);
    assert(out.size()==(gw ? 2U : 0U) && probes==0);
    tick(650); assert(out.size()==2);
    reset();
    f=ZCLFrame{};
    receive(f,0); f.value=0; receive(f,100); f.value=1; receive(f,120);
    assert(out.size()==2 && out[0].value==1 && out[1].value==0);
    tick(469); assert(out.size()==2); tick(470); assert(out.size()==3 && out[2].value==1);
    reset();
    f.ep=1; receive(f,0); f.ep=2; receive(f,100);
    assert(out.size()==1); tick(450); assert(out.size()==2);
    reset();
    f.key="Temperature"; f.cluster=0x0402;
    receive(f,0); receive(f,340); tick(350); assert(out.empty());
    tick(690); assert(out.size()==1);
    reset();
    f=ZCLFrame{}; receive(f,0); f.cmd=ZCL_DEFAULT_RESPONSE; f.payload.setLen(1);
    receive(f,5); assert(out.empty()); f.payload.setLen(2);
    f.src=2; receive(f,10); assert(out.size()==1 && out[0].device==2);
    f.src=1; f.cluster=6; receive(f,15); assert(out.size()==2 && out[1].key=="response");
    f.cluster=0x0101; receive(f,20);
    assert(out.size()==(gw ? 4U : 3U));
    tick(400); assert(out.size()==4);
    assert(out[2].key==(gw ? "LockState" : "response"));
    assert(out[3].key==(gw ? "response" : "LockState"));
    assert(probes==1 && zigbee_devices._deferred.isEmpty());
    reset();
    f=ZCLFrame{}; receive(f,0); f.specific=true; f.key="Event"; receive(f,10);
    assert(out.size()==2 && out[0].key=="LockState" && out[1].key=="Event");
    tick(500); assert(out.size()==2);
    reset();
    f=ZCLFrame{}; receive(f,0);
    zigbee_devices._deferred.reset();
    zigbee_devices.setTimer(1,0,Z_CAT_REACHABILITY_TIMEOUT,0,1,Z_CAT_REACHABILITY,0,&Z_PublishAttributes);
    receive(f,40); assert(zigbee_devices._deferred.length()==2);
    tick(390); assert(out.size()==1);
    reset();
    receive(f,UINT32_MAX-49); receive(f,100); tick(299); assert(out.empty());
    tick(300); assert(out.size()==(gw ? 1U : 0U));
    tick(450); assert(out.size()==1);
}
static void test_uart() {
    if (gw) {
        for (auto *flag : {&uart_valid, &uart_begin, &uart_installed}) {
            *flag = false;
            ZigbeeInitSerial();
            assert(!zigbee.active && !zigbee.state_machine && !ZigbeeSerial && !zigbee_buffer);
            *flag = true;
        }
    }
    ZigbeeInitSerial();
    assert(zigbee.active && ZigbeeSerial->requested == (gw ? 1024U : 256U));
    assert(zigbee_buffer->capacity==256);
    // Deterministic FIFO model. Only how much data fits is asserted here.
    for (size_t i=0; i<768; ++i) ZigbeeSerial->enqueue(0);
    assert(ZigbeeSerial->fifo.size()==(gw ? 768U : 256U));
    ZigbeeSerial->fifo.clear();
    now_ms=UINT32_MAX-49;
    ZigbeeSerial->enqueue(2);
    ZigbeeInputLoop();
    assert(zigbee_buffer->len()==(gw ? 1U : 0U));
    now_ms=50; ZigbeeInputLoop(); assert(zigbee_buffer->len()==(gw ? 1U : 0U));
    now_ms=51; ZigbeeInputLoop(); assert(zigbee_buffer->len()==0);
    now_ms=1000; ZigbeeSerial->enqueue(2); ZigbeeInputLoop();
    now_ms=1100; ZigbeeInputLoop(); assert(zigbee_buffer->len()==1);
    now_ms=1101; ZigbeeInputLoop(); assert(zigbee_buffer->len()==0 && complete==0);
    delete zigbee_buffer;
    delete ZigbeeSerial;
}
int main() {
    test_reports(); test_uart();
    puts(gw ? "GW03: report timing, order, coalescing and UART limits passed."
            : "Upstream flags: original timings and UART limits preserved.");
}
