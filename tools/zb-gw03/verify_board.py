"""Exercise the actual GW03 migration with simulated settings and NVS, no real credentials."""
from pathlib import Path
import json
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(sys.argv[1] if len(sys.argv)>1 else '.')
settings = (root/'tasmota/tasmota_support/settings.ino').read_text()
config = (root/'tasmota/include/tasmota_configurations_ESP32.h').read_text()
template = next(row.split('USER_TEMPLATE ',1)[1] for row in config.splitlines()
                if 'USER_TEMPLATE ' in row and 'ZB-GW03-V1.4' in row)
profile = json.loads(json.loads(template))
assert len(profile['GPIO'])==36 and profile['BASE']==1 and profile['FLAG']==0
impl=settings[settings.index('static bool Gw03LegacyProfile('):settings.index('// Shared by the automatic migration')]
assert settings.count('Gw03BoardDefaults();') == 1
src=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
using namespace std;
enum { ESP_OK, ESP_ERR_NVS_NOT_FOUND, NVS_READWRITE, LOG_LEVEL_INFO, USER_MODULE,
       WEMOS_MODULE, ETH_TYPE, ETH_ADDRESS, ETH_CLKMODE, GPIO_USER };
enum { SET_WEBPWD, SET_TEMPLATE_NAME, GPIO_NONE=0 };
#define AGPIO(x) ((x)<<5)
#define PSTR(x) x
#define D_LOG_CONFIG ""
using esp_err_t=int;
using nvs_handle_t=int;
struct Pins { uint16_t io[36]={}; };
struct TSettings {
  int module=USER_MODULE,user_template_base=WEMOS_MODULE;
  int eth_type=ETH_TYPE,eth_address=ETH_ADDRESS,eth_clk_mode=ETH_CLKMODE;
  struct { struct {int data=0;}flag; Pins gp={{PINS_HERE}}; }user_template;
  Pins my_gp;
  char text[2][40]={"","ZB-GW03-V1.2"};
} current, saved, buffer, *Settings=&current, *settings_buffer=&buffer;
map<string,unsigned> marks;
int fault=0,saves=0,logs=0;
bool busy=false;
int nvs_open(const char*,int,int *h){*h=1;return fault==1?-1:ESP_OK;}
int nvs_get_u8(int,const char*k,uint8_t*v){
  if(fault==2)return -1;
  if(!marks.count(k))return ESP_ERR_NVS_NOT_FOUND;
  *v=marks.at(k);return ESP_OK;
}
int nvs_set_u8(int,const char*k,uint8_t v){if(fault==6)return -1;marks[k]=v;return ESP_OK;}
int nvs_commit(int){return ESP_OK;}
void nvs_close(int){}
bool SettingsBufferAlloc(size_t){assert(!busy);return busy=fault!=3;}
void SettingsBufferFree(){assert(busy);busy=false;}
const char*SettingsText(int f){return current.text[f];}
bool SettingsUpdateText(int f,const char*v){
  if(fault==4)return false;
  strcpy(current.text[f],v);
  return true;
}
void SettingsSave(int){saved=current;saves++;}
bool SettingsRead(TSettings *t,size_t){*t=saved;return fault!=5;}
void AddLog(int,const char*){logs++;}
''' + impl + r'''
int main(){
  const bool priv=bool(WEB_PASSWORD[0]);
  const TSettings orig=current;
  assert(Gw03LegacyProfile());
  for(auto &pin:current.user_template.gp.io){pin++;assert(!Gw03LegacyProfile());pin--;}
  for(auto &pin:current.my_gp.io){pin=1;assert(!Gw03LegacyProfile());pin=AGPIO(GPIO_USER);assert(Gw03LegacyProfile());pin=0;}
  for(auto p:{&current.module,&current.user_template_base,&current.eth_type,&current.eth_address,
              &current.eth_clk_mode,&current.user_template.flag.data}){
    (*p)++;assert(!Gw03LegacyProfile());(*p)--;
  }
  Gw03BoardDefaults();
  assert(!busy&&!logs&&saves==1+priv);
  assert(!strcmp(current.text[1],"ZB-GW03-V1.4")&&!strcmp(current.text[0],WEB_PASSWORD));
  assert(marks.count("board_r11")&&marks.count("web_r11")==priv);
  auto expected=orig;
  strcpy(expected.text[1],"ZB-GW03-V1.4");strcpy(expected.text[0],WEB_PASSWORD);
  assert(!memcmp(&current,&expected,sizeof(current)));
  current=orig;Gw03BoardDefaults();
  assert(!memcmp(&current,&orig,sizeof(current))&&saves==1+priv);
  marks.clear();saves=0;
  SettingsUpdateText(0,"test-user-set");
  SettingsUpdateText(1,"custom");
  auto custom=current;Gw03BoardDefaults();
  assert(!saves&&!memcmp(&current,&custom,sizeof(current)));
  SettingsUpdateText(0,"");Gw03BoardDefaults();
  assert(!current.text[0][0]&&!saves);
  marks.clear();current=orig;SettingsUpdateText(0,"test-user-set");
  Gw03BoardDefaults();
  assert(saves==1&&!strcmp(current.text[0],"test-user-set")&&!strcmp(current.text[1],"ZB-GW03-V1.4"));
  for(int f=1;f<=6;f++){
    marks.clear();logs=0;current=orig;fault=f;
    Gw03BoardDefaults();assert(!busy&&logs==1&&marks.empty());
    fault=0;current=orig;Gw03BoardDefaults();
    assert(!memcmp(&current,&expected,sizeof(current)));
  }
}
'''
src=src.replace('PINS_HERE',','.join(map(str,profile['GPIO'])))
with TemporaryDirectory() as td:
    cpp=Path(td)/'board.cpp'
    for value in ('', 'test-only'):
        cpp.write_text('#define WEB_PASSWORD "'+value+'"\n'+src)
        exe=Path(td)/'board'
        subprocess.run(['c++','-std=c++17',str(cpp),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
print('PASS V1.4 exact profile, custom GPIO and LAN, both defaults, existing password, intentional clear, failed writes and retries')
