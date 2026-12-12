#!/usr/bin/env python3
"""直接从 ZB-GW03 源文件提取配网热点 ID 与 SSID 逻辑，并在临时目录运行离线宿主机测试。"""
from pathlib import Path
import argparse
import hashlib
import os
import re
import subprocess
import tempfile

here = Path(__file__).resolve().parent
cli = argparse.ArgumentParser()
cli.add_argument('source', type=Path, help='含 tasmota 子目录的源码路径')
source = cli.parse_args().source.resolve() / 'tasmota'
web = (source / 'tasmota_xdrv_driver/xdrv_01_9_webserver.ino').read_text(encoding='utf-8')
esp = (source / 'tasmota_support/support_esp32.ino').read_text(encoding='utf-8')
settings = (source / 'tasmota_support/settings.ino').read_text(encoding='utf-8')

def extract(code, regex):
    hits = list(re.finditer(regex, code, re.M | re.S))
    if len(hits) != 1:
        raise RuntimeError(f'Expected exactly one match for {regex!r}, found {len(hits)}')
    return hits[0].group(0)

def fn(code, name):
    return extract(code, rf'^(?:static )?uint32_t {name}\([^)]*\)\s*\{{.*?^}}')

body = extract(web, r'^void WifiManagerBegin\(bool reset_only\).*?^}')
ssid = extract(body, r'^  char setup_ssid\[.*?^  WiFi\.softAP\(setup_ssid, WIFI_AP_PASSPHRASE, channel, 0, 1\);')
if not re.search(r'#ifdef FIRMWARE_ZB_GW03\s+[^#]*?setup_ssid[^#]*?#else\s+WiFi\.softAP\(TasmotaGlobal\.hostname, WIFI_AP_PASSPHRASE, channel, 0, 1\);', body):
    raise RuntimeError('Expected a dedicated board branch with the original SoftAP alternative.')
if not re.search(r'#ifdef FIRMWARE_ZB_GW03\s+[^#]*static uint32_t Gw03SetupId\(void\)', web):
    raise RuntimeError('Gw03SetupId is missing its board guard.')
code = '\n\n'.join([fn(esp, 'ESP_getChipId'), fn(esp, 'HwRandom'),
                    fn(settings, 'GetCfgCrc32'), fn(web, 'Gw03SetupId'),
                    'static void StartAp(int channel) {\n' + ssid +
                    '\n  static_assert(sizeof(setup_ssid) == 24, "must include exactly one extra byte for NUL");\n}'])
print('Source sections SHA256', hashlib.sha256(code.encode()).hexdigest(), flush=True)
with tempfile.TemporaryDirectory(prefix="gw03-ap-") as d:
    tmp = Path(d)
    (tmp / 'source.inc').write_text(code + '\n', encoding='utf-8')
    env = dict(os.environ, TMPDIR=d, CLANG_MODULE_CACHE_PATH=str(tmp / 'modules'))
    executable = tmp / 'ap_test'
    subprocess.run([env.get('CXX', 'c++'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
                    '-pedantic', '-I', d, str(here / 'setup_harness.cpp'), '-o', str(executable)],
                   check=True, cwd=tmp, env=env)
    subprocess.run([str(executable)], check=True, cwd=tmp, env=env)
