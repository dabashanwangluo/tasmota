"""Offline topic tests. Run python3 verify_topics.py /path/to/Tasmota [--sanitize]."""
import argparse
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('root', type=Path)
parser.add_argument('--sanitize', action='store_true', help='Enable ASan and UBSan')
args = parser.parse_args()
root = args.root.resolve() / 'tasmota'
here = Path(__file__).resolve().parent


def source(name):
    return (root / name).read_text(encoding='utf-8')


def between(text, start, stop):
    i = text.index(start)
    return text[i:text.index(stop, i)] + '\n'


def function(text, declaration):
    return between(text, declaration, '\n}') + '}\n'


def select(text, pattern):
    result = re.search(r'^[ \t]*' + pattern + r'.*$', text, re.M)
    if result is None:
        raise ValueError('Missing source line matching ' + pattern)
    return result.group() + '\n'


def definitions(text, names):
    return ''.join(select(text, r'#define[ \t]+' + key + r'[ \t]+') for key in names.split())


def lines(text, *starts):
    return ''.join(select(text, re.escape(start)) for start in starts)


base = source('my_user_config.h')
config = source('include/tasmota_configurations_ESP32.h')
types = source('include/tasmota.h')
globals_h = source('include/tasmota_globals.h')
main = source('tasmota.ino')
settings = source('tasmota_support/settings.ino')
generic = source('tasmota_support/support_tasmota.ino')
command = source('tasmota_support/support_command.ino')
support = source('tasmota_support/support.ino')
mqtt = source('tasmota_xdrv_driver/xdrv_02_9_mqtt.ino')
eth = source('tasmota_xdrv_driver/xdrv_82_esp32_ethernet.ino')
web = source('tasmota_xdrv_driver/xdrv_01_9_webserver.ino')
i18n = source('include/i18n.h')

# Match the firmware's order of definitions. No private overrides or device data.
assert main.index('#include "my_user_config.h"') < main.index('#include "include/tasmota_globals.h"')
assert globals_h.index('#include "include/tasmota_configurations.h"') < globals_h.index('const char WIFI_HOSTNAME[]')
assert '#include "tasmota_configurations_ESP32.h"' in source('include/tasmota_configurations.h')
defs = definitions(base, 'CFG_HOLDER PROJECT FRIENDLY_NAME WIFI_DEFAULT_HOSTNAME MQTT_FULLTOPIC '
                         'SUB_PREFIX PUB_PREFIX PUB_PREFIX2 MQTT_TOPIC MQTT_GRPTOPIC '
                         'MQTT_GROUPTOPIC_FORMAT MQTT_CLIENT_ID OTA_URL')
defs += between(config, '#ifdef FIRMWARE_ZB_GW03', '#endif  // FIRMWARE_ZB_GW03') + '#endif\n'
defs += lines(globals_h, 'const char WIFI_HOSTNAME[]')
defs += definitions(base, 'MQTT_PORT MQTT_HOST MQTT_USER')
defs += definitions(i18n, 'D_ASTERISK_PWD D_CMND_MQTTHOST D_CMND_MQTTPORT D_CMND_MQTTCLIENT '
                          'D_CMND_MQTTUSER D_CMND_MQTTPASSWORD D_CMND_FULLTOPIC D_CMND_SO')
defs += definitions(source('language/zh_CN.h'), 'D_HOST D_PORT D_CLIENT D_USER D_PASSWORD D_TOPIC '
                    'D_FULL_TOPIC D_MQTT_TLS_ENABLE D_SAVE D_MQTT_PARAMETERS')
defs += definitions(i18n, 'D_CMND D_STAT D_TELE D_CMND_BACKLOG D_CMND_TOPIC D_CMND_GROUPTOPIC')
defs += definitions(source('language/zh_CN.h'), 'D_LWT') + lines(i18n, 'const char S_LWT[')
defs += lines(types, 'const uint8_t MAX_MQTT_PREFIXES', 'const uint8_t MAX_GROUP_TOPICS',
              'const uint16_t TOPSZ', 'const uint16_t CMDSZ', 'const char MQTT_TOKEN_PREFIX[',
              'const char MQTT_TOKEN_TOPIC[', 'enum TopicOptions ', 'enum Shortcuts ')
defs += between(types, 'enum SettingsTextIndex {', 'enum SpiInterfaces')
defs += 'struct Runtime {\n' + lines(main, 'char hostname[', 'char mqtt_client[', 'char mqtt_topic[')
defs += '  unsigned restart_flag = 0; bool fallback_topic_flag = false;\n} TasmotaGlobal;\n'
defs += lines(eth, 'char eth_hostname[') + lines(generic, 'const char kPrefixes[]')
defs += lines(source('include/tasmota_version.h'), 'const uint32_t TASMOTA_VERSION')

# Keep hardware, storage and broker calls mocked. Extract actual formatting and routing logic.
core = function(source('tasmota_support/support_esp32.ino'), 'uint32_t ESP_getChipId(void) {')
core += function(source('tasmota_support/support_network.ino'), 'String NetworkUniqueId(void) {')
core += function(support, 'char* GetTextIndexed(char* destination,')
core += function(generic, 'char* Format(char* output,')
core += between(generic, 'String ResolveToken(const char* input) {', 'char* GetStateText(')
core += function(settings, 'void SettingsLoad(void) {')
defaults = between(settings, 'void SettingsDefaultSet2(void) {', 'void SettingsDefaultSet3(')
core += 'void factoryNames(){\nauto &flag3=Settings->flag3;\n' + lines(defaults, 'flag3.grouptopic_mode |=')
core += between(defaults, '  SettingsUpdateText(SET_FRIENDLYNAME1,', '  SettingsUpdateText(SET_OTAURL,')
core += lines(defaults, 'Settings->mqtt_port = MQTT_PORT;')
for key in 'OTAURL HOSTNAME MQTT_HOST MQTT_USER MQTT_TOPIC MQTT_CLIENT MQTT_GRP_TOPIC MQTT_FULLTOPIC MQTTPREFIX1 MQTTPREFIX2 MQTTPREFIX3'.split():
    core += lines(defaults, 'SettingsUpdateText(SET_' + key + ',')
core += '}\nvoid startNames(){\n'
core += between(main, '  Format(TasmotaGlobal.mqtt_topic,', '  RtcInit();')
core += between(mqtt, '  if (!strlen(TasmotaGlobal.mqtt_client)) {', '  Mqtt.allowed = Settings->flag.mqtt_enabled')
core += lines(eth, 'strlcpy(eth_hostname,', 'strlcat(eth_hostname,') + '}\n'
ap = between(web, 'void WifiManagerBegin(bool reset_only)', '  delay(500);')
core += 'void accessPointName(){\n' + ap[ap.index('#ifdef FIRMWARE_ZB_GW03'):] + '}\n'
core += 'void listSubscriptions(){ char stopic[TOPSZ];\n'
core += between(mqtt, '    GetTopic_P(stopic, CMND, TasmotaGlobal.mqtt_topic, PSTR("#"));',
                '    XdrvCall(FUNC_MQTT_SUBSCRIBE);') + '}\n'
core += '#ifdef FIRMWARE_ZB_GW03\n' + function(command, 'static bool Gw03GroupMatch(') + '#endif\n'
core += 'bool isGroup(const char* topicBuf){\n'
core += between(command, '  bool grpflg = false;', '  TasmotaGlobal.fallback_topic_flag = GetFallbackTopicFlag(topicBuf);')
core += '  return grpflg;\n}\n' + function(command, 'bool GetFallbackTopicFlag(char* topicBuf) {')

actions = function(support, 'void SetShortcutDefault(void)') + function(support, 'uint8_t Shortcut(void)')
for declaration in ['void MakeValidMqtt(', 'void CmndTopic(void) {', 'void CmndGroupTopic(void) {']:
    actions += function(mqtt, declaration)
# Render the actual broker, migration and topics forms, then route requests through
# the actual handlers, including their missing-field checks and command builder.
actions += function(support, 'char* UpperCase_P(') + function(support, 'char* StrCaseStr_P(')
actions += lines(support, 'const char kUnescapeCode[', 'const char kEscapeCode[')
# Arduino allows assigning the result of strchr on a const array to char*.
actions += function(support, 'String HtmlEscape(').replace('char *p = strchr', 'const char *p = strchr')
actions += function(support, 'String SettingsTextEscaped(')
actions += function(web, 'String AddWebCommand(')
actions += between(web, 'const char HTTP_FIELDSET_LEGEND[', 'const char HTTP_FORM_BUTTON[')
actions += between(web, 'const char HTTP_FORM_END[', 'const char HTTP_DIV_F1_BLOCK[')
actions += '#ifdef FIRMWARE_ZB_GW03\n' + function(settings, 'static bool Gw03CanRenameTopics(void) {') + '#endif\n'
actions += between(mqtt, '#define WEB_HANDLE_MQTT ', '#endif  // USE_WEBSERVER')

# Exercise one-shot migration against the firmware's variable-length text pool.
# Storage and marker I/O are provided by the harness. Also verify the integration
# point, including upgrades between board revisions with the same upstream version.
assert main.index('  SettingsLoad();') < main.index('  SettingsDelta();') < main.index('  Format(TasmotaGlobal.mqtt_topic,') < main.index('  WifiConnect();')
delta = function(settings, 'void SettingsDelta(void) {')
assert re.search(r'\n  }\n#ifdef FIRMWARE_ZB_GW03\n[^#]*Gw03MigrateDefaults\(\);\n#endif\n}', delta)
pool = lines(source('include/tasmota_types.h'), 'const uint32_t settings_text_size')
pool += 'struct TSettings { char text_pool[settings_text_size]; } settings, *Settings = &settings;\n'
pool += between(settings, 'uint32_t GetSettingsTextLen(void) {', 'char* SettingsText(uint32_t index) {')
pool += function(settings, 'char* SettingsText(uint32_t index) {')
pool += between(settings, 'static bool Gw03CanRenameTopics(void) {', '#endif  // FIRMWARE_ZB_GW03')
pool = pool.replace('  uint32_t index_save = index;', '  [[maybe_unused]] uint32_t index_save = index;')

with TemporaryDirectory(prefix='gw03-topics-') as tmp:
    path = Path(tmp)
    for name, text in [('defaults', defs), ('functions', core), ('actions', actions), ('pool', pool)]:
        (path / (name + '.inc')).write_text(text, encoding='utf-8')
    src = path / 'topics_harness.cpp'
    src.write_text((here / src.name).read_text(encoding='utf-8'), encoding='utf-8')
    flags = ['-std=gnu++17', '-O0', '-Wall', '-Wextra', '-Werror',
             '-Wno-vla', '-Wno-unused-const-variable', '-Wno-format-security']
    if args.sanitize:
        flags += ['-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-fno-omit-frame-pointer']
    exe = path / 'topics'
    for gw03, tls in ((False, True), (True, False), (True, True)):
        print('Testing', 'ZB-GW03' if gw03 else 'stock ESP32', 'with TLS' if tls else 'without TLS', flush=True)
        options = ['-DFIRMWARE_ZB_GW03'] if gw03 else []
        if tls:
            options.append('-DUSE_MQTT_TLS')
        label = ['dabashan', 'dabashan'] if gw03 else ['tasmota', 'tasmotas']
        subprocess.run([os.environ.get('CXX', 'c++'), *flags, *options, str(src), '-o', str(exe)], check=True)
        subprocess.run([str(exe), *label], check=True)
