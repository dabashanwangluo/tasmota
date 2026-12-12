// 使用仓库内的 LList、SBuffer、设备类和身份处理函数，不依赖真实串口或网络。
#include <cassert>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <tuple>
#include <vector>
#include <LList.h>
#define pgm_read_byte(p) (*(p))
#include <SBuffer.hpp>

using String = std::string;
using Z_IEEEAddress = uint64_t;
using Z_ShortAddress = uint16_t;
struct JsonParserObject;
struct Z_Data_Light;
enum class Z_Data_Type : uint8_t { Lamp = 1 };
class Z_Data {
public:
    uint8_t ep = 0, config = 0;
    uint8_t getEndpoint() const { return ep; }
    uint8_t getConfigByte() const { return config | 0x10; }
    void setConfig(uint8_t value) { config = value; }
};
class Z_Data_Set : public LList<Z_Data> {
public:
    Z_Data &getByType(Z_Data_Type, uint8_t ep) { auto &item = addHead(); item.ep = ep; return item; }
    static void updateData(Z_Data &) {}
    Z_Data &createFromBuffer(const SBuffer &, size_t, size_t) { return addHead(); }
};
struct Z_attribute_list : LList<int> {
    bool findAttribute(const char*) const { return !isEmpty(); }
    void mergeList(const Z_attribute_list &other) {
        for (auto v : other) { addToLast() = v; }
    }
};
constexpr uint16_t BAD_SHORTADDR = 0xFFFE;
constexpr uint32_t START_VALID_TIME = 1577836800;
constexpr uint32_t day = 86400, start = 1780000000;
constexpr uint64_t lock_id = 0xa991200145558877ULL, sensor_id = 0x8010557788990022ULL;
struct { uint32_t uptime = 0; } TasmotaGlobal;
struct { uint32_t utc_time = start; } Rtc;
struct Radio {
    bool active = true, init_phase = false, mapping_in_progress = false;
    uint32_t permit_end_time = 0;
    bool eeprom_ready = true;
} zigbee;
uint32_t ms_offset;
uint32_t millis() { return TasmotaGlobal.uptime * 1000 + ms_offset; }
bool TimeReached(uint32_t target) { return int32_t(millis() - target) >= 0; }
void saveZigbeeDevices(void);
void Z_Set_Save_Data_Timer_Once(int) {}
std::vector<uint16_t> probes;
uint32_t last_probe;
void Z_SendIEEEAddrReq(uint16_t addr) { probes.push_back(addr); }
enum { LOG_LEVEL_INFO, LOG_LEVEL_ERROR };
unsigned errors = 0;
#define AddLog(level, fmt, ...) do { if (level == LOG_LEVEL_ERROR) ++errors; (void)std::make_tuple(__VA_ARGS__); } while (0)
#define PSTR(x) x
#define nitems(a) (sizeof(a) / sizeof(a[0]))
#define strlen_P strlen
#ifndef __APPLE__
size_t strlcpy(char *dst, const char *src, size_t n) {
    if (n) std::snprintf(dst, n, "%s", src);
    return std::strlen(src);
}
#endif

//GW_CLASSES
bool no_memory = false;
#define malloc(n) (no_memory ? nullptr : std::malloc(n))
//GW_IMPL
#undef malloc

#ifdef FIRMWARE_ZB_GW03
// 用内存替代存储介质，运行固件实际的计时、序列化和写入结果处理。
unsigned saves = 0;
bool write_failed = false;
using Bytes = std::vector<uint8_t>;
Bytes saved;
constexpr int ZIGB_NAME4 = 4, ZIGB_NAME2 = 2;
constexpr auto TASM_FILE_ZIGBEE = "/zbv4", TASM_FILE_ZIGBEE_LEGACY_V2 = "/zb";
struct File {
    Bytes *data = nullptr;
    explicit operator bool() const { return data != nullptr; }
};
struct FileSystem {
    bool readonly = false;
    std::map<String, Bytes> files;
    bool exists(const char *path) const { return files.count(path); }
    File open(const char *path, const char *mode) {
        if (*mode == 'r' ? !exists(path) : readonly) return {};
        return { &files[path] };
    }
} fs, *dfsp = &fs;
class Univ_Read_File {
    const Bytes *data = nullptr;
    size_t cursor = 0;
public:
    size_t len = 0;
    bool valid() const { return data != nullptr; }
    void init(int key) { if (key == ZIGB_NAME4 && !saved.empty()) { data = &saved; len = saved.size(); } }
    void init(File *file) { data = file->data; len = data->size(); }
    int32_t readBytes(uint8_t *p, size_t n) {
        assert(data && cursor + n <= len);
        std::memcpy(p, data->data() + cursor, n);
        cursor += n;
        return int32_t(n);
    }
};
class Univ_Write_File {
    Bytes *target = nullptr;
public:
    void init(int key) { assert(key == ZIGB_NAME4); target = &saved; }
    void init(File *file) { target = file->data; }
    bool valid() const { return target != nullptr; }
    int32_t writeBytes(uint8_t *p, size_t n) {
        if (write_failed) { return 0; }
        bytes.insert(bytes.end(), p, p + n);
        return int32_t(n);
    }
    int32_t getCursor() const { return int32_t(bytes.size()); }
    void close() {
        ++saves;
        if (!write_failed) { *target = bytes; }
    }
private:
    std::vector<uint8_t> bytes;
};
// 仅旧版存储代码中的 class/struct 声明混用、符号比较和引用空值判断保留上游写法。
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmismatched-tags"
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wtautological-undefined-compare"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Waddress"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
//GW_STORAGE
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
//GW_REPLY

void reset() {
    auto &dev = zigbee_devices;
    dev._devices.reset();
    dev._deferred.reset();
    dev.clean();
    dev.gw03_ready_since = dev.gw03_last_scan = dev.gw03_last_sweep = 0;
    localIEEEAddr = 0x0055000111222233ULL;
    localShortAddr = TasmotaGlobal.uptime = 0;
    Rtc.utc_time = start;
    zigbee = Radio{};
    probes.clear();
    last_probe = 0;
    saves = ms_offset = 0;
    write_failed = false;
    saved.clear();
    errors = 0;
    fs = FileSystem{};
    dfsp = &fs;
}

void advance(uint32_t seconds) {
    for (uint32_t i = 0; i < seconds; ++i) {
        ++TasmotaGlobal.uptime;
        if (Rtc.utc_time) ++Rtc.utc_time;
        size_t before = probes.size();
        zigbee_devices.gw03Maintenance();
        assert(probes.size() <= before + 1);
        if (probes.size() > before) {
            assert(TasmotaGlobal.uptime - last_probe >= 10);
            last_probe = TasmotaGlobal.uptime;
        }
    }
}

void reply(uint16_t addr, uint64_t ieee, uint16_t sender, uint8_t status = 0) {
    SBuffer buf(13);
    buf.add8(status);
    buf.add64(ieee);
    buf.add16(addr);
    buf.add16(sender);
    Z_ReceiveIEEEAddr(0, buf);
}

void restore(uint16_t addr, uint64_t ieee, const char *name) {
    SBuffer buf(96);
    buf.add16(addr);
    buf.add64(ieee);
    buf.add8(0);
    buf.add8(0);
    buf.addBuffer(name, std::strlen(name) + 1);
    hydrateSingleDevice(buf, 4);
}

void identity() {
    reset();
    auto &dev = zigbee_devices;
    auto &lock = dev.updateDevice(1, lock_id);
    lock.setFriendlyName("门锁");
    lock.setModelId("model");
    assert(&dev.updateDevice(1, 0) == &lock && lock.longaddr == lock_id);
    assert(&dev.updateDevice(1, UINT64_MAX) == &lock && lock.longaddr == lock_id);
    assert(&dev.updateDevice(1, lock_id) == &lock);
    auto &temp = dev.getShortAddr(2);
    temp.addEndpoint(1);
    temp.setFriendlyEPName(1, "门磁");
    temp.setManufId("factory");
    temp.attr_list.addHead() = 12;
    dev.setTimer(1, 5, 100, 0, 0, Z_CAT_ALWAYS, 0, nullptr);
    dev.setTimer(2, 0, 100, 0, 0, Z_CAT_READ_ATTR, 0, nullptr);
    assert(&dev.updateDevice(2, lock_id) == &lock);
    assert(dev.devicesSize() == 1 && dev._deferred.length() == 1);
    assert(!dev.findShortAddr(1).valid() && lock.shortaddr == 2);
    assert(!std::strcmp(lock.friendlyName, "门锁") && !std::strcmp(lock.modelId, "model"));
    assert(!std::strcmp(lock.ep_names.getEPName(1), "门磁") && !std::strcmp(lock.manufacturerId, "factory"));
    assert(dev.hasPendingLockReport(2) && *lock.attr_list.head() == 12);
    assert(!dev.removeByIEEE(lock_id, 1));
    auto &sensor = dev.updateDevice(2, sensor_id);
    assert(dev.devicesSize() == 2 && !lock.valid() && !sensor.validFriendlyName());
    assert(dev._deferred.isEmpty() && &dev.findShortAddr(BAD_SHORTADDR) == &device_unk);
    assert(!dev.removeByIEEE(lock_id, 2) && !dev.removeByIEEE(0, 2));
    assert(!dev.removeByIEEE(UINT64_MAX, 2) && !dev.removeByIEEE(localIEEEAddr, 2));
    assert(!dev.removeByIEEE(lock_id, BAD_SHORTADDR));
    assert(&dev.updateDevice(3, lock_id) == &lock && dev.devicesSize() == 2);
    assert(&dev.updateDevice(2, lock_id) == &lock && !sensor.valid());
    assert(dev.removeByIEEE(lock_id, 2) && !dev.removeByIEEE(lock_id, 2));
    assert(dev.devicesSize() == 1);
    assert(&dev.updateDevice(3, sensor_id) == &sensor);
    assert(dev.removeByIEEE(sensor_id, 3) && dev.devicesSize() == 0);
}

void manualDeletion() {
    reset();
    auto &dev = zigbee_devices;
    dev.updateDevice(1, lock_id);
    dev.updateDevice(2, sensor_id);
    dev.gw03FlushPending();
    assert(!saves);  // other pending changes keep their existing behavior
    dev.clean();
    dev.setTimer(1, 42, 5000, 0, 0, Z_CAT_ALWAYS, 0, nullptr);
    assert(!dev.removeByIEEE(lock_id, 2));
    dev.gw03FlushPending();
    assert(!saves && !dev._saveTimer && dev._deferred.length() == 1);
    assert(dev.removeByIEEE(lock_id, 1));
    assert(dev._deferred.isEmpty() && dev._saveTimer == 2000);
    dev.gw03FlushPending();  // immediate software restart
    assert(saves == 1 && !dev._saveTimer && !dev.gw03_edit_pending);
    assert(saved.at(0) == 1);
    auto record = SBuffer::SBufferFromBytes(saved.data() + 1, saved.size() - 1);
    assert(record.get16(2) == 2 && record.get64(4) == sensor_id);
    dev.gw03FlushPending();
    ms_offset = 2500;
    dev.runTimer();
    assert(saves == 1);
    assert(dev.removeByIEEE(sensor_id, 2));
    write_failed = true;
    ms_offset += 2000;
    dev.runTimer();
    assert(saves == 2 && dev.gw03_edit_pending && dev.gw03SaveFailed() && saved.at(0) == 1);
    dev.runTimer();
    assert(saves == 2);  // no busy retry on every tick
    write_failed = false;
    dev.gw03FlushPending();
    assert(saves == 3 && !dev.gw03SaveFailed() && saved.size() == 1 && !saved.at(0));
    dev.gw03FlushPending();
    assert(saves == 3);

    reset();
    dev.updateDevice(1, lock_id);
    dev.updateDevice(2, sensor_id);
    dev.clean();
    assert(dev.removeByIEEE(sensor_id, 2));
    ms_offset = 1999;
    assert(dev.removeByIEEE(lock_id, 1));
    dev.runTimer();
    assert(!saves && dev._saveTimer == 2000);
    ++ms_offset;
    dev.runTimer();
    assert(saves == 1 && saved.size() == 1 && !saved.at(0));
    dev.gw03FlushPending();
    assert(saves == 1);

    reset();
    dev.updateDevice(1, lock_id);
    dev.clean();
    ms_offset = UINT32_MAX - 1999;
    assert(dev.removeByIEEE(lock_id, 1));
    dev.runTimer();
    assert(!saves && dev._saveTimer == 1);
    ms_offset = 1;
    dev.runTimer();
    assert(saves == 1 && !dev.gw03_edit_pending);
}

void storageChoice() {
    auto &dev = zigbee_devices;
    for (int version : {2, 4}) {
        reset();
        dev.updateDevice(1, lock_id);
        dev.updateDevice(2, sensor_id);
        saveZigbeeDevices();
        assert(fs.files.empty() && saved.at(0) == 2);  // new devices use EEPROM first
        const Bytes old = saved;
        fs.files["/zb"] = { 0 };  // preserve the v2 file verbatim
        if (version == 4) fs.files["/zbv4"] = old;
        assert(dev.removeByIEEE(lock_id, 1));
        dev.gw03FlushPending();
        assert(saved == old && fs.files.at("/zb") == Bytes{0});
        assert(fs.files.at("/zbv4").at(0) == 1 && !dev.gw03_edit_pending);
        dev._devices.reset();
        assert(loadZigbeeDevices() && dev.devicesSize() == 1);
        assert(dev.findShortAddr(2).longaddr == sensor_id && !dev.findShortAddr(1).valid());
        fs.readonly = true;
        assert(dev.removeByIEEE(sensor_id, 2));
        dev.gw03FlushPending();
        assert(errors == 1 && dev.gw03_edit_pending && saved == old);
        fs.readonly = false;
        dev.gw03FlushPending();
        assert(fs.files.at("/zbv4") == Bytes{0} && !dev.gw03_edit_pending);
        assert(!loadZigbeeDevices() && !dev.devicesSize());
    }
    reset();
    zigbee.eeprom_ready = false;
    dev.updateDevice(2, sensor_id);
    saveZigbeeDevices();
    assert(saved.empty() && fs.files.at("/zbv4").at(0) == 1);
    reset();
    dfsp = nullptr;
    dev.updateDevice(2, sensor_id);
    saveZigbeeDevices();
    assert(saved.at(0) == 1 && fs.files.empty());
}

void persistence() {
    reset();
    auto &dev = zigbee_devices;
    for (size_t n = 0; n < 10; ++n) {
        SBuffer truncated(n);
        truncated.setLen(n);
        hydrateSingleDevice(truncated, 4);
    }
    assert(!dev.devicesSize());
    restore(5, lock_id, "锁");
    restore(5, 0, "");
    assert(!std::strcmp(dev.findShortAddr(5).friendlyName, "锁"));
    restore(6, lock_id, "锁");
    restore(6, lock_id, "锁");
    restore(BAD_SHORTADDR, sensor_id, "温度");
    restore(BAD_SHORTADDR, sensor_id, "温度");
    assert(dev.devicesSize() == 2 && !dev.findShortAddr(5).valid());
    assert(!dev.findLongAddr(sensor_id).valid() && dev.findShortAddr(6).longaddr == lock_id);
    assert(!std::strcmp(dev.updateDevice(7, sensor_id).friendlyName, "温度"));
    auto &original = dev.findLongAddr(lock_id);
    original.addEndpoint(1);
    original.setFriendlyEPName(1, "门磁");
    original.data.getByType(Z_Data_Type::Lamp, 1).setConfig(3);
    SBuffer packed = hibernateDevice(original);
    assert(packed.get16(0) == packed.len());
    assert(dev.removeByIEEE(lock_id, 6));
    hydrateSingleDevice(packed.subBuffer(2, packed.len() - 2), 4);
    const auto &recovered = dev.findShortAddr(6);
    assert(recovered.longaddr == lock_id && recovered.countEndpoints() == 1);
    assert(!std::strcmp(recovered.friendlyName, "锁"));
    assert(!std::strcmp(recovered.ep_names.getEPName(1), "门磁"));
    assert(recovered.data.head()->config == 3);
    SBuffer buf(20);
    buf.add8(19);
    buf.add16(6);
    buf.add8(11);
    buf.add32(start);
    buf.add8(55);
    buf.add8(66);
    buf.add32(start);
    buf.add8(0);
    buf.add8(4);
    buf.add32(0x01020304);
    assert(hydrateSingleDeviceData(buf.subBuffer(1, 19)) == 19);
    auto &lock = dev.findLongAddr(lock_id);
    assert(lock.last_seen == start && lock.batt_percent == 66);
    Gw03TagSnapshot(buf, lock_id);
    assert(buf.len() == 28 && buf.get8(0) == 27 && buf.get8(3) == 19);
    assert(buf.get64(15) == lock_id && buf.get32(24) == 0x01020304);
    lock.last_seen = 0;
    dev.updateDevice(9, lock_id);
    auto &sensor = dev.updateDevice(6, sensor_id);
    assert(hydrateSingleDeviceData(buf.subBuffer(1, 27)) == 27);
    assert(!sensor.validLastSeen() && lock.last_seen == start);
    assert(dev.removeByIEEE(lock_id, 9));
    assert(hydrateSingleDeviceData(buf.subBuffer(1, 27)) == 27 && !sensor.validLastSeen());
    assert(!device_unk.validLastSeen());
}

void labelsAndActivity() {
    reset();
    auto &dev = zigbee_devices;
    auto &lock = dev.updateDevice(1, lock_id);
    lock.setFriendlyName("门锁");
    dev.clean();
    no_memory = true;
    lock.setFriendlyName("新标签");
    no_memory = false;
    assert(errors == 1 && !dev._saveTimer && !std::strcmp(lock.friendlyName, "门锁"));
    lock.setFriendlyName("大门");
    dev.gw03MarkPending();
    dev.gw03FlushPending();
    assert(saves == 1 && !dev.gw03SaveFailed() && !dev._saveTimer);
    lock.setFriendlyName("大门");
    assert(!dev._saveTimer);
    Rtc.utc_time = 0;
    TasmotaGlobal.uptime = 300;
    dev.getShortAddr(2).setLastSeenNow();
    assert(&dev.updateDevice(2, lock_id) == &lock);
    assert(lock.gw03_heard && lock.gw03_activity == 300 && !lock.validLastSeen());
    dev.getShortAddr(3).setLastSeenNow();
    TasmotaGlobal.uptime = 500;
    lock.setLastSeenNow();
    assert(&dev.updateDevice(3, lock_id) == &lock && lock.gw03_activity == 500);
    assert(!std::strcmp(lock.friendlyName, "大门"));
}

void storageCapacity() {
    reset();
    auto &dev = zigbee_devices;
    zigbee.eeprom_ready = false;
    for (unsigned i=1; i<=12; ++i) dev.getShortAddr(i);
    dev.getShortAddr(13).setFriendlyName("未解析门锁");
    for (unsigned i=1; i<=249; ++i) dev.updateDevice(100+i, sensor_id+i);
    saveZigbeeDevices();
    assert(!dev.gw03SaveFailed() && saves == 1 && dev.devicesSize() == 262);
    Bytes before = fs.files.at("/zbv4");
    assert(before.at(0) == 250);
    dev.updateDevice(350, lock_id);
    dev.gw03MarkPending();
    dev.gw03FlushPending();
    assert(dev.gw03SaveFailed() && errors == 1 && saves == 1);
    assert(fs.files.at("/zbv4") == before && dev.devicesSize() == 263);
    assert(dev.removeByIEEE(lock_id, 350));
    dev.gw03FlushPending();
    assert(!dev.gw03SaveFailed() && saves == 2);
    dev._devices.reset();
    assert(loadZigbeeDevices() && dev.devicesSize() == 250);
    assert(!std::strcmp(dev.findShortAddr(13).friendlyName, "未解析门锁"));
    for (unsigned i=1; i<=249; ++i) assert(dev.findShortAddr(100+i).longaddr == sensor_id+i);
}

void restoredRecords() {
    reset();
    auto &dev = zigbee_devices;
    for (unsigned i=1; i<=150; ++i) dev.getShortAddr(i);
    dev.getShortAddr(151).setFriendlyName("未知");
    dev.getShortAddr(152).setManufId("Vendor");
    dev.getShortAddr(153).setModelId("unknown");
    dev.getShortAddr(153).setManufId("N/A");
    dev.getShortAddr(154).addEndpoint(1);
    dev.getShortAddr(155).addEndpoint(1);
    dev.getShortAddr(155).setFriendlyEPName(1, "走廊");
    dev.getShortAddr(156).addEndpoint(1);
    dev.getShortAddr(156).setModelId("?");
    for (unsigned i=157; i<=163; ++i) dev.getShortAddr(i);
    dev.updateDevice(164, sensor_id);
    saveZigbeeDevices();
    dev._devices.reset();
    zigbee.init_phase = true;
    assert(loadZigbeeDevices() && dev.devicesSize() == 164);
    zigbee.init_phase = false;
    assert(dev.findShortAddr(1).gw03_restored);
    dev.findShortAddr(155).last_seen = start - 20 * day;
    dev.findShortAddr(156).last_seen = start - 20 * day;
    dev.findShortAddr(157).setLQI(90);
    dev.findShortAddr(158).last_seen = start - day;
    dev.findShortAddr(159).setBatteryPercent(90);
    dev.findShortAddr(160).attr_list.addHead();
    dev.findShortAddr(161).setGP();
    dev.getShortAddr(165); // new at runtime, not restored
    for (unsigned i=0; i<200; ++i) dev.setTimer(162, i, 8000000, 0, 0, Z_CAT_ALWAYS, 0, nullptr);
    dev.clean();
    for (unsigned i=0; i<24; ++i) {
        dev.findShortAddr(163).setLastSeenNow();
        advance(300);
        if (i < 12) assert(dev.devicesSize() == 165 && !dev._saveTimer);
        dev.runTimer();
    }
    for (unsigned i=1; i<=150; ++i) assert(!dev.findShortAddr(i).valid());
    for (int i : {153,156}) assert(!dev.findShortAddr(i).valid());
    for (int i : {151,152,154,155,157,158,159,160,161,162,163,164,165}) assert(dev.findShortAddr(i).valid());
    assert(dev.devicesSize() == 13 && dev._deferred.length() == 200);
    unsigned counts[166] = {};
    for (auto addr : probes) {
        assert(addr && addr <= 165 && addr != 160 && addr != 161 && addr != 162 && addr != 164);
        assert(++counts[addr] <= 3);
    }
    for (unsigned i=1; i<=150; ++i) assert(counts[i] == 3);
    assert(saves > 1 && saves <= 13);  // coalesced batches, never one write per address
}

void maintenance() {
    reset();
    auto &dev = zigbee_devices;
    auto &ghost = dev.getShortAddr(1);
    ghost.last_seen = start - 11 * day;
    dev.getShortAddr(2);
    dev.getShortAddr(3).setFriendlyName("已命名");
    dev.getShortAddr(4).addEndpoint(1);
    dev.getShortAddr(5).setGP();
    dev.getShortAddr(6).setBatteryPercent(35);
    dev.getShortAddr(7).data.addHead();
    dev.getShortAddr(8).attr_list.addHead();
    dev.getShortAddr(9);
    dev.setTimer(9, 2, 300, 0, 0, Z_CAT_ALWAYS, 0, nullptr);
    dev.getShortAddr(10).last_seen = start - 3 * day;
    dev.getShortAddr(11).last_seen = start + 500 * day;
    dev.getShortAddr(12).setModelId("abc");
    dev.updateDevice(13, lock_id);
    dev.getShortAddr(14).last_seen = start - 11 * day;
    dev.getShortAddr(15).last_seen = start - 11 * day;
    dev.getShortAddr(0);
    dev.clean();
    advance(119);
    assert(probes.empty() && dev._saveTimer == 0);
    advance(1);
    assert(probes.size() == 1 && probes.front() == 1);
    Rtc.utc_time = 0;
    dev.getShortAddr(14).setLastSeenNow();
    advance(4000);
    assert(dev.findShortAddr(1).valid() && dev._saveTimer == 0);
    Rtc.utc_time = start;
    advance(1800);
    assert(!dev.findShortAddr(1).valid() && !dev.findShortAddr(15).valid() && dev._saveTimer);
    assert(dev.findShortAddr(14).valid() && dev.findShortAddr(10).valid());
    for (unsigned i = 2; i <= 13; ++i) assert(dev.findShortAddr(i).valid());
    for (auto addr : probes) assert(addr && addr != 5 && addr != 8 && addr != 9 && addr != 13);
    size_t sent = probes.size();
    advance(day);
    assert(probes.size() == sent);
    dev.getShortAddr(14).setLastSeenNow();
    advance(9 * day);
    assert(!dev.findShortAddr(2).valid() && !dev.findShortAddr(10).valid());
    for (auto i : {0,3,4,5,6,7,8,9,11,12,13,14}) assert(dev.findShortAddr(i).valid());
    assert(probes.size() == sent + 1);
}

void readiness() {
    reset();
    auto &dev = zigbee_devices;
    dev.getShortAddr(1).last_seen = start - 20 * day;
    zigbee.init_phase = true;
    advance(3600);
    zigbee.init_phase = false;
    zigbee.permit_end_time = 1;
    advance(3600);
    zigbee.permit_end_time = 0;
    zigbee.mapping_in_progress = true;
    advance(3600);
    zigbee.mapping_in_progress = false;
    localIEEEAddr = 0;
    advance(3600);
    assert(probes.empty() && dev.findShortAddr(1).valid());
    localIEEEAddr = 11;
    advance(3300);
    assert(dev.findShortAddr(1).valid() && probes.size() == 3);
    zigbee.permit_end_time = UINT32_MAX;
    advance(700);
    zigbee.permit_end_time = 0;
    advance(3540);
    assert(dev.findShortAddr(1).valid());
    advance(120);
    assert(!dev.findShortAddr(1).valid());
}

void replies() {
    reset();
    auto &dev = zigbee_devices;
    dev.getShortAddr(1);
    advance(120);
    for (size_t n = 0; n < 13; ++n) {
        SBuffer truncated(n);
        truncated.setLen(n);
        Z_ReceiveIEEEAddr(0, truncated);
    }
    reply(1, lock_id, 2);
    reply(1, lock_id, 1, 1);
    reply(1, UINT64_MAX, 1);
    reply(1, 0, 1);
    reply(1, localIEEEAddr, 1);
    assert(!dev.findShortAddr(1).validLongaddr());
    reply(1, lock_id, 1);
    assert(dev.findShortAddr(1).longaddr == lock_id);
    reply(1, sensor_id, 1);
    assert(dev.findShortAddr(1).longaddr == lock_id);
    dev.updateDevice(2, lock_id).setLastSeenNow();
    reply(1, lock_id, 1);
    assert(dev.findLongAddr(lock_id).shortaddr == 2);
    advance(7200);
    assert(dev.devicesSize() == 1 && probes.size() == 1);
}
#endif

int main() {
#ifdef FIRMWARE_ZB_GW03
    identity();
    manualDeletion();
    storageChoice();
    persistence();
    labelsAndActivity();
    storageCapacity();
    restoredRecords();
    maintenance();
    readiness();
    replies();
    std::puts("GW03 设备身份、重命名、删除、存储容量、恢复、批量清理、限流和保护测试通过");
#else
    auto &d = zigbee_devices.updateDevice(1, lock_id);
    assert(d.longaddr == lock_id && zigbee_devices.removeDevice(1));
    std::puts("官方设备表分支编译与基础测试通过");
#endif
}
