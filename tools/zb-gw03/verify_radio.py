"""Run the firmware's EZSP state machine against synthetic coordinator replies."""
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

if len(sys.argv) != 2:
    raise SystemExit("python3 verify_radio.py /path/to/Tasmota")
root = Path(sys.argv[1]).resolve()
driver = root / 'tasmota/tasmota_xdrv_driver'


def source(suffix):
    return (driver / ('xdrv_23_zigbee_' + suffix + '.ino')).read_text(encoding='utf-8')


def between(text, first, stop):
    start = text.index(first)
    return text[start:text.index(stop, start)]


parser = source('8_parsers')
serial = source('9_serial')
code = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <initializer_list>
enum { LOG_LEVEL_ERROR, LOG_LEVEL_INFO };
#define USE_ZIGBEE
#define USE_ZIGBEE_EZSP
#define FIRMWARE_ZB_GW03
#define USE_ZIGBEE_CHANNEL 11
#define USE_ZIGBEE_TXRADIO_DBM 20
#define PROGMEM
#define pgm_read_byte(p) (*(p))
#define pgm_read_word(p) (*(p))
#define nitems(a) (sizeof(a)/sizeof(*(a)))
#define D_LOG_ZIGBEE ""
#define AddLog(...)
#define Response_P(...)
#define MqttPublishPrefixTopicRulesProcess_P(...)
#include "SBuffer.hpp"
'''
code += between(source('0_constants'), 'enum EZSPNodeType', '#endif // USE_ZIGBEE_EZSP')
code += between(source('0_constants'), 'enum Z_App_Profiles', 'enum Z_Device_Ids')
code += between(source('1_headers'), '#define USE_ZIGBEE_CHANNEL_MIN', 'void zigbeeZCLSendCmd')
code += r'''
static uint32_t now, resets, loads, timers, forms, security, devices;
uint32_t millis() { return now; }
struct { uint32_t devicesSize() const { return devices; } } zigbee_devices;
struct { uint32_t restart_flag; } TasmotaGlobal;
static uint64_t localIEEEAddr;
static uint16_t localShortAddr;
int32_t EZ_Reset_Device(uint8_t value) { resets += value; return 0; }
int32_t EZ_Recv_Default(int32_t, const SBuffer &) { return -1; }
int32_t Z_Prepare_Storage(uint8_t) { return 0; }
int32_t Z_Load_Devices(uint8_t) { ++loads; return 0; }
int32_t Z_Load_Data(uint8_t) { return 0; }
int32_t Z_Set_Save_Data_Timer(uint8_t) { ++timers; return 0; }
int32_t Z_ZbAutoload(uint8_t) { return 0; }
int32_t Z_Query_Bulbs(uint8_t) { return 0; }
void ZigbeeEZSPSendCmd(uint8_t *p, size_t len) {
  assert(len>=2 && p[0]!=EZSP_leaveNetwork);
  forms += p[0]==EZSP_formNetwork;
  security += p[0]==EZSP_setInitialSecurityState;
}
'''
# Use the production state table, dispatcher, reset flag and response validators.
code += between(parser, 'int32_t Z_State_Ready(', '// Auto-responder')
callbacks = (between(parser, 'int32_t EZ_GetEUI64(', '// Handle a "incomingRouteErrorHandler"')
             + between(parser, 'int32_t EZ_ReceiveCheckVersion(', '#endif // USE_ZIGBEE_EZSP'))
code += ''.join(line.split('{')[0] + ';\n' for line in callbacks.splitlines()
                if line.startswith('int32_t '))
code += source('7_0_statemachine')
code += callbacks
code += between(serial, 'class EZSP_Serial_t {', '#endif // USE_ZIGBEE_EZSP')
code += r'''
static bool port;
static bool *ZigbeeSerial = &port;
void EZSP_HandleAck(uint8_t) {}
void EZ_ERROR(uint8_t) {}
void EZ_RSTACK(uint8_t) {}
void ZigbeeEZSPSendRaw(uint8_t *, size_t, bool) {}
void ZigbeeProcessInputEZSP(SBuffer &) { assert(false); }
'''
code += between(serial, 'uint32_t Gw03ZbFault(void)', '#endif')
code += between(serial, 'void ZigbeeProcessInputRaw(SBuffer &buf)', '// Same code for')
code += r'''
static void tick() {
  assert(zigbee.next_timeout && zigbee.state_waiting);
  now = zigbee.next_timeout + 1;
  ZigbeeStateMachine_Run();
}
static void boot(unsigned count=0) {
  now = loads = timers = resets = forms = security = 0;
  devices = count;
  zigbee = ZigbeeStatus();
  zigbee.active = zigbee.state_machine = true;
  gw03_zb_stage = 0;
  gw03_zb_protect = gw03_zb_retried = EZ_reset_config = false;
  EZ_UpdateConfig(11,1,2,0,0,20);
  ZigbeeStateMachine_Run();
  tick(); tick();
  assert(zigbee.recv_filter == ZBR_RSTACK);
}
static void confirm(int byte=-1, int value=0, int length=-1) {
  assert(zigbee.active && zigbee.recv_filter && zigbee.state_waiting);
  SBuffer reply(64);
  reply.addBuffer(zigbee.recv_filter, zigbee.recv_filter_len);
  if (zigbee.recv_filter == ZBR_GET_KEY_NWK) {
    reply.setLen(22); reply.set8(5, EMBER_CURRENT_NETWORK_KEY);
  }
  if (byte>=0) { reply.set8(byte, value); }
  if (length>=0) { reply.setLen(length); }
  ZigbeeProcessInput(reply);
  ZigbeeStateMachine_Run();
}
static void advance(const uint8_t *target=nullptr) {
  for (unsigned i=0; i<60 && zigbee.active && zigbee.init_phase; ++i) {
    if (zigbee.recv_filter == target && target) { return; }
    confirm();
  }
  assert(!target && zigbee.active && !zigbee.init_phase && !Gw03ZbFault() && !gw03_zb_stage);
}
static void check(unsigned fault, unsigned attempts, unsigned created=0) {
  assert(loads==1 && timers==1 && resets==attempts && !TasmotaGlobal.restart_flag);
  assert(forms==created && security==created && Gw03ZbFault()==fault);
  assert(zigbee.active==!fault && zigbee.state_machine==!fault);
}
static void linkLoss(uint8_t control) {
  EZSP_Serial.to_packets[1] = new SBuffer(2);
  EZSP_Serial.to_end = 2;
  zigbee.permit_end_time = now+1000;
  SBuffer frame(3); frame.add8(control); frame.add8(2); frame.add8(1);
  ZigbeeProcessInputRaw(frame);
  assert(!zigbee.permit_end_time && !EZSP_Serial.to_packets[1] && !EZSP_Serial.to_end);
  ZigbeeStateMachine_Run();
}
int main() {
  static_assert(EMBER_NOT_JOINED == 0x93);
  boot(3); advance(); check(0,1);
  boot(); advance(ZBR_NETWORK_INIT); confirm(2,EMBER_NOT_JOINED); advance(); check(0,1,1);
  boot(2); advance(ZBR_NETWORK_INIT); confirm(2,EMBER_NOT_JOINED); check(5,1);
  boot(); advance(ZBR_NETWORK_INIT); confirm(2,EMBER_NOT_JOINED);
  advance(ZBR_FORM_NETWORK); tick(); check(7,1,1);
  boot(); tick(); tick(); tick(); advance(); check(0,2);
  boot(); tick(); tick(); tick(); tick(); check(2,2);
  boot(); advance(ZBR_VERSION); confirm(2,9); check(3,1);
  boot(1); advance(ZBR_NETWORK_UP); tick(); tick(); tick(); advance(); check(0,2);
  // Ambiguous first reply or previously restored network followed by NOT_JOINED.
  for (int mode=0; mode<4; ++mode) {
    boot(); advance(ZBR_NETWORK_INIT);
    if (mode==0) tick();
    if (mode==1) confirm(2,EMBER_NETWORK_DOWN);
    if (mode==2) confirm(-1,0,2);
    if (mode==3) { confirm(); advance(ZBR_GET_KEY_NWK); confirm(6,1); }
    tick(); tick(); advance(ZBR_NETWORK_INIT); confirm(2,EMBER_NOT_JOINED); check(5,2);
  }
  boot(2); advance(ZBR_CHECK_NETW_PARM); confirm(15,20);
  tick(); tick(); advance(ZBR_GET_KEY_NWK); confirm(6,1); check(4,2);
  for (uint8_t frame : {0xc1,0xc2}) {
    boot(1); advance(); linkLoss(frame);
    tick(); tick(); advance(); check(0,2);
    linkLoss(frame); check(6,2);
  }
  puts("GW03 EZSP startup, bounded recovery, ASH and network preservation passed.");
}
'''
with TemporaryDirectory(prefix='gw03-radio-') as tmp:
    unit = Path(tmp) / 'radio.cpp'
    unit.write_text(code, encoding='utf-8')
    exe = unit.with_suffix('')
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-I',
                    str(root / 'lib/default/Ext-printf/src'), str(unit), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
