#!/usr/bin/env python3
"""Render the GW03 About handler and check links and primary / secondary navigation."""
from html.parser import HTMLParser
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import subprocess
import sys

root = Path(sys.argv[1] if len(sys.argv) > 1 else '.')
web = (root / 'tasmota/tasmota_xdrv_driver/xdrv_01_9_webserver.ino').read_text(encoding='utf-8')


def section(start, end):
    i = web.index(start)
    return web[i:web.index(end, i)]


assert '{ "ab", HTTP_GET, HandleGw03About }' in web
assert '{ "up", HTTP_ANY, HandleUpgradeFirmware }' in web
assert 'class=gw-up href=\'/up\'' in web
assert 'path != F("/ab")' in section('static void Gw03BookmarkHelp(', '\n}')
assert 'gw_path == F("/ab")' in section('void WSContentSendStyle_P(const char* formatP, ...) {', 'if (formatP != nullptr)')
assert '{ "/ab", "关于项目", 4, "关于",' in web
for route, label in (('up', '固件升级'), ('rs', '还原配置')):
    assert '{ "/%s", "%s", 4, "", "" }' % (route, label) in web
assert not re.search(r'"(?:系统)?维护"', section('static const Gw03View gw03_views[]', 'static int Gw03ViewIndex('))

cpp = r'''
#include <cassert>
#include <cstdio>
#include <cstring>
#define PSTR(x) x
#define PROGMEM
struct {const char* version="test-version";} TasmotaGlobal;
bool allowed=false, started=false;
int stage=0;
bool HttpCheckPriviledgedAccess(){assert(stage==0);return allowed;}
bool WSContentStart_P(const char *name) {
  assert(allowed && stage==0 && !strcmp(name,"关于网关"));
  if(started) stage++;
  return started;
}
void WSContentSendStyle(){assert(stage++==1);}
void WSContentSend_P(const char *s,const char *v){assert(stage++==2);printf(s,v);}
void WSContentStop(){assert(stage++==3);}
''' + section('const char HTTP_GW03_ABOUT[]', 'const char HTTP_GW03_SETUP[]') + \
      section('void HandleGw03About(void) {', '\n#endif') + r'''
int main() {
  HandleGw03About();assert(!stage);
  allowed=true;HandleGw03About();assert(!stage);
  started=true;HandleGw03About();assert(stage==4);
}
'''


class AboutPage(HTMLParser):
    def __init__(self):
        super().__init__()
        self.hrefs = []
        self.text = []

    def handle_starttag(self, tag, attrs):
        assert tag not in ('script', 'iframe', 'form', 'img', 'link', 'button', 'object')
        fields = dict(attrs)
        assert 'src' not in fields
        if tag == 'a':
            assert fields['target'] == '_blank'
            assert set(fields['rel'].split()) >= {'noopener', 'noreferrer'}
            self.hrefs.append(fields['href'])

    def handle_data(self, value):
        self.text.append(value)


with TemporaryDirectory() as tmp:
    file = Path(tmp) / 'about.cpp'
    file.write_text(cpp, encoding='utf-8')
    exe = file.with_suffix('')
    subprocess.run(['c++', '-std=c++17', str(file), '-o', str(exe)], check=True)
    page = AboutPage()
    page.feed(subprocess.check_output([str(exe)]).decode('utf-8'))
    page.close()

repo = 'https://github.com/dabashanwangluo/tasmota'
assert page.hrefs == [repo, 'https://github.com/arendst/tasmota', repo + '/blob/main/LICENSE.txt']
for token in ('test-version', '人在旅途', '中国大陆', '欢迎大家一起修改和完善', 'GPL-3.0-only', 'Theo Arends'):
    assert token in ''.join(page.text)
print('PASS About access checks, tabs, version, maintainer, repository links, upstream license and local-only rendering')
