// Off-device NVS and radio doubles. No real device, flash or network access.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>

using nvs_handle_t = unsigned;
using esp_err_t = int;
constexpr int ESP_OK = 0, ESP_ERR_NVS_NOT_FOUND = 1, TYPE_MISMATCH = 2,
    IO_ERROR = 3, NO_SPACE = 4, NVS_READWRITE = 5;
constexpr uint64_t mac_a = 0xAB3412010002ULL, mac_b = 0xAB3412020002ULL;
struct {
  uint64_t mac = mac_a;
  uint64_t getEfuseMac() const { return mac; }
} ESP;

struct Store {
  std::optional<uint32_t> saved, pending;
  int open_err{}, get_err{}, set_err{}, commit_err{};
  bool opened{};
  uint32_t random = 0xDEADBEEF;
  std::string trace;
} s;

static void check(nvs_handle_t h) { assert(h == 42 && s.opened); }
int nvs_open(const char *ns, int access, nvs_handle_t *h) {
  assert(!s.opened && !std::strcmp(ns, "zb-gw03") && access == NVS_READWRITE);
  s.trace += "O";
  if (s.open_err) return s.open_err;
  *h = 42;
  s.opened = true;
  return ESP_OK;
}
int nvs_get_u32(nvs_handle_t h, const char *key, uint32_t *out) {
  check(h);
  assert(!std::strcmp(key, "setup_id"));
  s.trace += "G";
  if (s.get_err) return s.get_err;
  if (!s.saved) return ESP_ERR_NVS_NOT_FOUND;
  *out = *s.saved;
  return ESP_OK;
}
uint32_t esp_random() {
  s.trace += "R";
  return s.random;
}
int nvs_set_u32(nvs_handle_t h, const char *key, uint32_t val) {
  check(h);
  assert(!std::strcmp(key, "setup_id"));
  s.trace += "S";
  if (s.set_err) return s.set_err;
  s.pending = val;
  return ESP_OK;
}
int nvs_commit(nvs_handle_t h) {
  check(h);
  assert(s.pending);
  s.trace += "C";
  if (s.commit_err) return s.commit_err;
  s.saved = s.pending;
  s.pending.reset();
  return ESP_OK;
}
void nvs_close(nvs_handle_t h) {
  check(h);
  s.trace += "X";
  s.pending.reset();
  s.opened = false;
}

constexpr int WIFI_AP_PASSPHRASE = 1;  // placeholder only
struct {
  std::string ssid;
  void softAP(const char *name, int ap_option, int channel, int hidden, int clients) {
    assert(ap_option == WIFI_AP_PASSPHRASE && channel == 13 && hidden == 0 && clients == 1);
    assert(ssid.empty());
    ssid = name;
    assert(ssid.size() == 23 && ssid.size() <= 32);
    for (size_t i = 8; i < ssid.size(); ++i) {
      if (i == 14) { assert(ssid[i] == '-'); continue; }
      assert(std::strchr("0123456789ABCDEF", ssid[i]));
    }
  }
} WiFi;
#define PSTR(x) x
#define snprintf_P std::snprintf
#include "source.inc"

static unsigned cases;
static std::string run(const char *label, const char *trace, const char *wanted) {
  WiFi.ssid.clear();
  s.trace.clear();
  StartAp(13);
  assert(!s.opened && !s.pending);
  assert(s.trace == trace && WiFi.ssid == wanted);
  std::cout << "PASS " << ++cases << " " << label << " " << s.trace << " " << WiFi.ssid << "\n";
  return WiFi.ssid;
}
static void restart() {
  auto saved = s.saved;
  s = Store{};
  s.saved = saved;
  s.random = 0x12345678;
}

int main() {
  std::string initial = run("new", "OGRSCX", "DBS-IOT-1234AB-DEADBEEF");
  assert(s.saved && *s.saved == 0xDEADBEEF);
  restart();
  assert(run("restart", "OGX", "DBS-IOT-1234AB-DEADBEEF") == initial);
  assert(run("repeat", "OGX", "DBS-IOT-1234AB-DEADBEEF") == initial);
  s.saved.reset();
  run("key-missing-after-erase", "OGRSCX", "DBS-IOT-1234AB-12345678");
  assert(*s.saved == 0x12345678);
  ESP.mac = mac_b;
  s = Store{};
  s.random = 0x0000EF01;
  assert(run("same-chip-suffix", "OGRSCX", "DBS-IOT-1234AB-0000EF01") != initial);
  s = Store{};
  s.random = 0;
  ESP.mac = 0x000000040002ULL;
  run("all-zero", "OGRSCX", "DBS-IOT-000000-00000000");
  restart();
  run("zero-readback", "OGX", "DBS-IOT-000000-00000000");
  s = Store{};
  s.random = 0xFFFFFFFF;
  ESP.mac = 0xFFFFFF030002ULL;
  run("all-F", "OGRSCX", "DBS-IOT-FFFFFF-FFFFFFFF");
  restart();
  run("all-F-readback", "OGX", "DBS-IOT-FFFFFF-FFFFFFFF");
  // Independent expected CRC values: zlib.crc32(eFuseMac.to_bytes(8, 'little'), 0xffffffff).
  ESP.mac = mac_a;
  constexpr auto fallback = "DBS-IOT-1234AB-C6C232B2";
  s = Store{};
  s.open_err = IO_ERROR;
  run("open-unavailable", "O", fallback);
  run("fallback-repeat", "O", fallback);
  ESP.mac = mac_b;
  run("fallback-same-chip-suffix", "O", "DBS-IOT-1234AB-4056401C");
  ESP.mac = mac_a;
  s = Store{};
  s.saved = 0x77777777;
  s.get_err = TYPE_MISMATCH;
  run("wrong-type", "OGX", fallback);
  s.get_err = IO_ERROR;
  run("read-error", "OGX", fallback);
  assert(*s.saved == 0x77777777);
  s.get_err = ESP_OK;
  run("read-recovered", "OGX", "DBS-IOT-1234AB-77777777");
  s = Store{};
  s.set_err = NO_SPACE;
  run("no-space", "OGRSX", fallback);
  assert(!s.saved);
  s = Store{};
  s.commit_err = IO_ERROR;
  run("commit-error", "OGRSCX", fallback);
  assert(!s.saved);
  restart();
  run("empty-after-failed-commit", "OGRSCX", "DBS-IOT-1234AB-12345678");
  // Model the other possible storage outcome after a failed commit.
  restart();
  s.saved = 0xDEADBEEF;
  run("value-visible-after-failed-commit", "OGX", "DBS-IOT-1234AB-DEADBEEF");
  // Equal 24-bit suffixes and equal generated IDs yield the same SSID.
  ESP.mac = mac_b;
  s = Store{};
  assert(run("intentional-collision", "OGRSCX", "DBS-IOT-1234AB-DEADBEEF") == initial);
  assert(cases == 20);
  std::cout << "PASS " << cases << " cases, 23-byte SSID, 24-byte buffer, 32-byte cap\n";
}
