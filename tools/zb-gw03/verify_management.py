#!/usr/bin/env python3
"""离线测试设备状态、管理页渲染、启用检查、限时加入和删除保护。不会连接网关。"""
import sys
from tempfile import TemporaryDirectory
from pathlib import Path
import subprocess
root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[2]
drv=root/'tasmota/tasmota_xdrv_driver'
s=(drv/'xdrv_01_9_webserver.ino').read_text()
z=(drv/'xdrv_23_zigbee_A_impl.ino').read_text()
def section(text,a,e): return text[text.index(a):text.index(e,text.index(a))]
src=r'''
#include <string>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>
#include <strings.h>
using String=std::string;
#define F(x) x
#define PSTR(x) x
#define snprintf_P snprintf
enum {HTTP_GET=0, HTTP_POST=1, HTTP_ADMIN=9, GPIO_ZIGBEE_TX, GPIO_ZIGBEE_RX, START_VALID_TIME=300};
String page, cmd, target;
#define USER_TEMPLATE "mock template"
#define AGPIO(x) ((x)<<5)
enum {SET_TEMPLATE_NAME=1,WEMOS_MODULE=0,GPIO_NONE=0,USER_MODULE=255,GPIO_USER=2047,ETH_ADDRESS=1,ETH_TYPE=0,ETH_CLKMODE=3};
struct TSettings {
 unsigned module=0,user_template_base=0,last_module=0,eth_type=1,eth_address=0,eth_clk_mode=0,zb_channel=15;
 struct Pins { unsigned io[36]={}; } my_gp;
 struct {struct {unsigned data=0;}flag; Pins gp;}user_template;
}settings,*Settings=&settings,backup,*settings_buffer=&backup;
struct {unsigned uptime=50; bool restart_flag=false,ota_state_flag=false;} TasmotaGlobal;
bool allocated=true,parse=true;
bool SettingsBufferAlloc(int){return allocated;}
void SettingsBufferFree(){}
void SetModuleType(){}
bool JsonTemplate(char*){settings.user_template.gp.io[2]=AGPIO(GPIO_ZIGBEE_TX);settings.user_template.gp.io[4]=AGPIO(GPIO_ZIGBEE_RX);return parse;}
const char *SettingsText(int){return "ZB-GW03-V1.4";}
int reboots=0;
void WebRestart(int){++reboots;}
uint32_t fault=0;
uint32_t Gw03ZbFault(){return fault;}
bool allowed=true, manager=false,pins=true;
int calls=0;
struct { int state=HTTP_ADMIN; } Web;
struct { uint32_t utc_time=100000; } Rtc;
bool PinUsed(int){return pins;}
uint32_t now=2000;
uint32_t millis(){return now;}
struct {bool active=false, init_phase=false; uint32_t permit_end_time=0,mapping_end_time=0;bool mapping_in_progress=false;}zigbee;
struct Z_Device{
 unsigned shortaddr; const char* friendlyName; const char *modelId; unsigned last_seen,batt_percent,lqi;
 uint64_t longaddr;
 bool gw03_heard=false;uint32_t gw03_activity=0;
 char saved[32]={};
 void setFriendlyName(const char*name){snprintf(saved,sizeof(saved),"%s",name);friendlyName=*saved?saved:nullptr;}
 bool valid()const{return shortaddr<65535;}
 bool isCoordinator()const{return shortaddr==0;}
 bool validLongaddr()const{return longaddr && longaddr!=UINT64_MAX;}
 bool validBatteryPercent()const{return batt_percent<=100;}
 bool validLastSeen()const{return last_seen!=0;}
 bool validLqi()const{return lqi<255;}
};
struct {
 std::vector<Z_Device> devices;
 const std::vector<Z_Device>& getDevices()const{return devices;}
 int forgotten=0,pending=0;
 bool fault=false;
 bool gw03SaveFailed(){return fault;}
 void gw03MarkPending(){pending++;}
 Z_Device dummy{65535,nullptr,nullptr,0,255,255,0};
 Z_Device &findLongAddr(uint64_t id){for(auto &d:devices)if(d.longaddr==id)return d;return dummy;}
 Z_Device &findShortAddr(unsigned sa){for(auto &d:devices)if(d.shortaddr==sa)return d;return dummy;}
 bool removeByIEEE(uint64_t id,uint16_t sa){
  for(auto i=devices.begin();i!=devices.end();++i)if(i->longaddr==id&&i->shortaddr==sa){devices.erase(i);++forgotten;return true;}
  return false;
 }
 unsigned devicesSize()const{return devices.size();}
 const Z_Device &devicesAt(int i)const{return devices.at(i);}
}zigbee_devices;
#define strlcpy testCopy
void testCopy(char*to,const char*from,size_t n){snprintf(to,n,"%s",from);}
String EscapeHTMLString(const char *s){String out;for(;*s;s++){if(*s=='<')out+="&lt;";else out+=*s;}return out;}
struct Server {
 String path="/zl", action="";
 int m=0,n=0,code=0;
 int method(){return m;}
 int args(){return n;}
 String uri(){return path;}
 bool postedName=false;String rename="",label="",live="",edit="";
 String forget="",enable="",board="",result="",review="",checked="";
 bool hasArg(const char *key){return (postedName&&String(key)=="label")||!arg(key).empty();}
 String arg(const char *key){String k=key;return k=="rename"?rename:k=="label"?label:k=="live"?live:k=="edit"?edit:k=="review"?review:k=="checked"?checked:k=="join"?action:k=="enable"?enable:k=="board"?board:k=="result"?result:k=="forget"?forget:"";}
 void send(int value, const char* mime="", String text=""){code=value;page=text;}
 void sendHeader(const char*k,const char*v){if(String(k)=="Location")target=v;}
} server,*Webserver=&server;
bool HttpCheckPriviledgedAccess(){return allowed;}
bool WifiIsInManagerMode(){return manager;}
bool WSContentStart_P(const char*){return true;}
void WSContentSendStyle(){}
void WSContentStop(){}
enum {CT_APP_JSON=35};
void WSContentBegin(int code,int kind){assert(code==200&&kind==CT_APP_JSON);}
void WSContentEnd(){}
void WSContentSendRaw_P(const char* s){page+=s;}
template<typename... T> void WSContentSend_P(const char* f,T...args){
 char tmp[1500];int n=snprintf(tmp,sizeof(tmp),f,args...);assert(n>0&&n<1500);page+=tmp;
}
void ExecuteWebCommand(char*c){cmd=c;calls++;}
'''
src+=section(s,'#define GW03_FAVICON ', '\n#endif')+'\n'
src+=section((drv/'xdrv_23_zigbee_7_5_map.ino').read_text(),'static const char *Gw03DisplayName(', '\n#endif')
src+=section(s,'static void Gw03BookmarkHelp(void) {','\n#endif')
src+=section(s,'static bool Gw03CanEnable(void) {','\n#endif')
src+=section(z,'static bool Gw03Listed(', '\n#endif')
src+=section(z,'uint32_t Gw03RadioState(void) {','\n#endif')
src+=r'''
bool has(String value){return page.find(value)!=String::npos;}
void view(const char* tag,const char* expected){
 page.clear();HandleGw03Devices();assert(has(expected));assert(calls==0);

}
int main(){
 for(auto path:{"/cn","/co","/mq","/wi","/up","/ab","/zl","/zj"}){
  server.path=path;page.clear();Gw03BookmarkHelp();
  assert(server.code==403&&has(String("href='")+path+"'")&&!has("<form"));
 }
 server.path="/cn";server.n=1;page.clear();Gw03BookmarkHelp();assert(page.empty());
 server.n=0;server.m=1;Gw03BookmarkHelp();assert(page.empty());
 server.m=0;server.path="/u1";Gw03BookmarkHelp();assert(page.empty());
 server.path="/zl";pins=false;view("absent","启用并重启");server.path="/";view("unconfigured","检查设备连接");server.path="/zl";
 settings.my_gp.io[9]=123;view("customGPIO","核对模板");settings.my_gp.io[9]=0;
 settings.user_template.gp.io[2]=5;assert(!Gw03CanEnable());settings.user_template.gp.io[2]=AGPIO(GPIO_USER);
 server.m=HTTP_POST;server.n=2;server.enable="yes";HandleGw03Devices();assert(!reboots);
 server.board="v12";HandleGw03Devices();assert(!reboots); // do not accept an obsolete confirmation form
 server.board="v14";TasmotaGlobal.uptime=8;HandleGw03Devices();assert(!reboots);
 TasmotaGlobal.uptime=20;parse=false;HandleGw03Devices();assert(!reboots&&settings.module==0&&settings.user_template.gp.io[2]==AGPIO(GPIO_USER));parse=true;
 allocated=false;HandleGw03Devices();assert(!reboots);allocated=true;
 TasmotaGlobal.ota_state_flag=true;HandleGw03Devices();assert(!reboots);TasmotaGlobal.ota_state_flag=false;
 HandleGw03Devices();assert(reboots==1&&settings.eth_address==1&&settings.eth_clk_mode==3&&settings.module==USER_MODULE);
 HandleGw03Devices();assert(reboots==1);server.n=0;server.m=HTTP_GET;server.enable="";server.board="";
 assert(!has("没有设备"));
 pins=true;view("inactive","未就绪");for(fault=1;fault<=7;fault++){page.clear();HandleGw03Devices();assert(has("协调器未就绪"));}
 fault=4;view("protected","恢复失败");fault=0;zigbee.active=true;zigbee.init_phase=true;
 view("starting","正在连接");zigbee.init_phase=false;view("empty","还没有设备");
 zigbee_devices.devices={{0x12ab,"客厅温湿度计","TH-01",99990,92,187,0x00124B001A2B3C4DULL},
 {0x1002,"入户门锁","LOCK-02",99800,78,117,0xF612AA77B77A12A1ULL},
 {0x1003,"走廊中继器","Router",99500,255,206,0x680A113376A5606CULL},{0x1004,"门窗传感器","Door",95400,65,106,0x00158D0078285446ULL}};
 TasmotaGlobal.uptime=420;
 auto &first=zigbee_devices.devices[0];first.gw03_heard=true;first.gw03_activity=410;
 auto &sw=zigbee_devices.devices[2];sw.friendlyName=nullptr;sw.modelId="ZB-SW01";sw.gw03_heard=true;sw.gw03_activity=120;
 auto &tts=zigbee_devices.devices[3];tts.friendlyName=nullptr;tts.modelId="ZB-TTS01";tts.last_seen=1000;
 // All models use the same reception window, including restored records.
 for(auto d:zigbee_devices.devices){
  for(unsigned age:{0U,1U,299U,300U,301U,86400U}){
   d.gw03_heard=true;d.gw03_activity=TasmotaGlobal.uptime-age;d.last_seen=Rtc.utc_time;
   assert(Gw03Age(d)==age&&Gw03Presence(Gw03Age(d))==(age<300));
   d.gw03_heard=false;d.last_seen=Rtc.utc_time-age;
   assert(Gw03Age(d)==age&&Gw03Presence(Gw03Age(d))==(age<300));
  }
  for(unsigned invalid:{0U,START_VALID_TIME-1U,Rtc.utc_time+1,UINT32_MAX}){
   d.last_seen=invalid;assert(Gw03Age(d)==UINT32_MAX&&Gw03Presence(Gw03Age(d))==0);
  }
 }
 TasmotaGlobal.uptime=4;first.gw03_activity=UINT32_MAX-3;assert(Gw03Age(first)==8);
 TasmotaGlobal.uptime=420;first.gw03_activity=410;
 Rtc.utc_time=0;assert(Gw03Age(first)==10&&Gw03Age(tts)==UINT32_MAX);Rtc.utc_time=100000;
 view("zl","0x12AB");assert(has("0x00124B001A2B3C4D")&&has("0xF612AA77B77A12A1")&&has("确认删除")&&has("删除中…"));
 assert(has("name=review value='00124B001A2B3C4D12AB'") && has("d.showModal();e.preventDefault()"));
 assert(!has(" disabled") && !has("gwDelay"));
 assert(has("gwSignal")&&has("20 MHz")&&has("gwFresh")&&has("/zl?live=1")&&has("300000")&&has("gwEdit"));
 assert(has("电源开关")&&has("语言播报器")&&has("休眠设备也可能显示离线"));
 assert(!has("待确认")&&!has("久未上报")&&!has("待上报"));
 assert(has("<tr data-age=10>")&&has("0x12AB</td><td><span class='gw-pres p1'>在线</span>"));
 assert(has("<tr data-age=200>")&&has("0x1002</td><td><span class='gw-pres p1'>在线</span>"));
 assert(has("<tr data-age=300>")&&has("0x1003</td><td><span class='gw-pres p0'>离线</span>"));
 assert(has("0x1004</td><td><span class='gw-pres p0'>离线</span>"));
 server.n=1;server.live="1";view("live","[\"00124B001A2B3C4D12AB\",1,10,92,187]");
 assert(page.front()=='['&&page.back()==']'&&!has("gwSignal")&&!has("电源开关"));
 assert(has("[\"F612AA77B77A12A11002\",1,200,78,117]")&&has("[\"680A113376A5606C1003\",0,300,255,206]"));
 assert(has("[\"00158D00782854461004\",0,99000,65,106]"));
 Rtc.utc_time=0;view("live-unsynced","[\"F612AA77B77A12A11002\",0,4294967295,78,117]");
 assert(has("[\"00124B001A2B3C4D12AB\",1,10,92,187]"));Rtc.utc_time=100000;
 sw.gw03_activity=121;view("live-before-cutoff","[\"680A113376A5606C1003\",1,299,255,206]");
 TasmotaGlobal.uptime++;view("live-at-cutoff","[\"680A113376A5606C1003\",0,300,255,206]");
 sw.gw03_activity=TasmotaGlobal.uptime;view("live-heard-again","[\"680A113376A5606C1003\",1,0,255,206]");
 TasmotaGlobal.uptime=420;sw.gw03_activity=120;
 zigbee.init_phase=true;HandleGw03Devices();assert(server.code==409);zigbee.init_phase=false;server.live="";
 server.edit="680A113376A5606C1003";view("edit","修改设备名称");assert(has("0x680A113376A5606C")&&!has("name=forget"));
 server.edit="680A113376A5606C1004";view("editstale","未改名");server.edit="";
 server.rename="680A113376A5606C1003";server.label="客厅开关";server.postedName=true;server.n=2;
 view("readOnlyName","电源开关");assert(!sw.friendlyName);
 server.m=HTTP_POST;allowed=false;HandleGw03Devices();allowed=true;assert(!sw.friendlyName);
 TasmotaGlobal.ota_state_flag=true;HandleGw03Devices();TasmotaGlobal.ota_state_flag=false;assert(server.code==409&&!sw.friendlyName);
 zigbee.init_phase=true;HandleGw03Devices();assert(server.code==409&&!sw.friendlyName);zigbee.init_phase=false;
 server.n=3;HandleGw03Devices();assert(server.code==400&&!sw.friendlyName);server.n=2;
 server.rename="680A113376A5606C1004";HandleGw03Devices();assert(target=="/zl?result=stale"&&!sw.friendlyName);
 server.rename="680A113376A5606C1003";
 for(auto invalid:{"000", "0x0011","/bad", "name,", "x#", "a\"b", "a\\b"," x","x ","\x80","\xed\xa0\x80","\xf0\x9f","\xf5\x80\x80\x80","一二三四五六七八九十长"}){
  server.label=invalid;HandleGw03Devices();assert(target=="/zl?result=badname"&&!sw.friendlyName);}
 assert(Gw03NameValid("一二三四五六七八九十A")&&Gw03NameValid("果园 🌻")&&!Gw03NameValid(String("ab\0cd",5)));
 server.label="入户门锁";HandleGw03Devices();assert(target=="/zl?result=used"&&!sw.friendlyName);
 server.label="客厅开关";HandleGw03Devices();assert(target=="/zl?result=named"&&server.code==303&&String(Gw03DisplayName(sw))==server.label&&zigbee_devices.pending==1);
 HandleGw03Devices();assert(target=="/zl?result=same"&&zigbee_devices.pending==1);
 server.m=0;server.result="named";view("named","客厅开关");assert(has("设备名称已更新"));server.result="";
 server.m=1;server.label="";HandleGw03Devices();assert(target=="/zl?result=cleared"&&String(Gw03DisplayName(sw))=="电源开关"&&zigbee_devices.pending==2);
 server.postedName=false;server.rename="";server.n=0;server.m=0;zigbee_devices.fault=true;view("saveerror","保存失败");zigbee_devices.fault=false;
 for(unsigned k=4;k<30;k++)zigbee_devices.devices.push_back({0x3000+k,nullptr,"Test",0,255,255,k+12});
 view("large","设备较多");assert(!has("设备表记录较多"));
 for(unsigned k=30;k<200;k++)zigbee_devices.devices.push_back({0x3000+k,nullptr,"Test",0,255,255,k+12});
 view("capacity","设备表记录较多");assert(!has("待确认")&&has("<tr data-age=4294967295>"));
 assert(has("0x3004</td><td><span class='gw-pres p0'>离线</span>"));zigbee_devices.devices.resize(4);
 // Busy HTML must stay interactive. Test both deadlines across millis() wrap.
 now=0xfffffff0;zigbee.permit_end_time=now+2550;zigbee.mapping_end_time=now+4100;
 view("pairing","正在允许新设备加入");
 assert(has("dialog[open]") && has("id=gwDelay>3") && has("checked=1") && !has(" disabled") && !has("name=forget"));
 zigbee.mapping_in_progress=true;view("both","正在配对并刷新网络拓扑");assert(has("id=gwDelay>5"));
 zigbee.permit_end_time=0;view("scanning","正在刷新网络拓扑");assert(has("name=review")&&!has(" disabled"));
 server.checked="1";server.n=1;view("rechecked","立即复查");assert(!has("location.replace"));
 server.checked="";server.review="F612AA77B77A12A11002";now=8999;
 view("overdue","正在刷新网络拓扑");assert(!has("name=forget")&&!has("gwDelay"));
 zigbee.mapping_in_progress=false;now=2000;
 view("review","确认删除");assert(has("删除中…")&&has("method=post")&&has("name=forget value='F612AA77B77A12A11002'")&&has("取消"));
 assert(zigbee_devices.forgotten==0);server.review="F612AA77B77A12A11003";
 view("stale","地址已变化");assert(!has("name=forget"));
 server.review="not-a-valid-address";view("invalid","未删除");assert(!has("name=forget"));
 server.review="";server.forget="F612AA77B77A12A11002";view("safeget","已加入设备");assert(!zigbee_devices.forgotten);
 server.forget="";server.n=0;server.result="busy";view("blocked","重新选择设备");server.result="";
 zigbee_devices.devices.push_back({0x2000,"不应出现","x",100000,0,10,0});view("pending","等待地址确认");assert(!has("不应出现"));
 zigbee_devices.devices.pop_back();assert(has("3 分钟")&&has("1 天")&&has("92%")&&has("—"));
 zigbee_devices.devices.push_back({42,"<a>","<m>",111000,255,255,0x123ULL});
 page.clear();HandleGw03Devices();assert(has("&lt;a>")&&has("&lt;m>")&&!has("<m>"));
 server.m=HTTP_POST;server.n=1;server.forget="F612AA77B77A12A11002";allowed=false;HandleGw03Devices();allowed=true;
 zigbee.mapping_in_progress=true;HandleGw03Devices();assert(server.code==303&&target=="/zl?result=busy");zigbee.mapping_in_progress=false;
 pins=false;HandleGw03Devices();assert(server.code==409&&!zigbee_devices.forgotten);pins=true;
 TasmotaGlobal.restart_flag=true;HandleGw03Devices();assert(server.code==409&&!zigbee_devices.forgotten);TasmotaGlobal.restart_flag=false;
 zigbee.permit_end_time=now+60000;HandleGw03Devices();zigbee.permit_end_time=0;
 server.n=2;HandleGw03Devices();server.n=1;
 for(auto p:{"","0x123","F612AA77B77A12A11003","F612AA77B77A12AX1002","00000000000000001002","FFFFFFFFFFFFFFFF1002","F612AA77B77A12A10000"}){
  server.forget=p;HandleGw03Devices();assert(zigbee_devices.forgotten==0);}
 server.forget="F612AA77B77A12A11002";HandleGw03Devices();assert(zigbee_devices.forgotten==1&&target=="/zl?result=removed");
 HandleGw03Devices();assert(zigbee_devices.forgotten==1&&target=="/zl?result=changed");
 server.forget="";server.m=HTTP_GET;server.result="removed";view("removed","已移除本地记录");assert(!has("0xF612AA77B77A12A1"));
 server.result="changed";view("changed","地址已变化");server.result="";
 server.path="/zj";server.action="start";server.n=1;view("zj","允许加入 60 秒");
 zigbee.permit_end_time=now+59700;view("joining","停止加入");assert(Gw03JoinSeconds()==60);
 now=0xfffffff0;zigbee.permit_end_time=now+5000;assert(Gw03JoinSeconds()==5);
 now=6000;assert(!Gw03JoinSeconds());
 server.m=HTTP_POST;allowed=false;HandleGw03Devices();allowed=true;
 manager=true;HandleGw03Devices();manager=false;Web.state=1;HandleGw03Devices();Web.state=HTTP_ADMIN;
 pins=false;HandleGw03Devices();pins=true;zigbee.init_phase=true;HandleGw03Devices();zigbee.init_phase=false;
 server.action="bogus";HandleGw03Devices();assert(server.code==400);
 server.action="start";server.n=2;HandleGw03Devices();server.n=1;assert(!calls);
 HandleGw03Devices();assert(calls==1&&cmd=="ZbPermitJoin 1"&&server.code==303&&target=="/zj");
 zigbee.permit_end_time=now+60000;HandleGw03Devices();assert(calls==1);
 server.action="stop";HandleGw03Devices();assert(calls==2&&cmd=="ZbPermitJoin 0");
 puts("PASS binary presence, 299/300-second cutoff, restored records, unknown clock, passive snapshot, name validation, stale edits, defaults, capacity, LQI, join/scan countdown, bounded refresh, GET review without deletion, busy and stale POST, V1.4 board check, reboot guard, 7 fault states, IEEE and delete tests, bookmark, no radio, unavailable, init, empty, devices, join, clock wrap, gated POST, stop and redirect");
}
'''
with TemporaryDirectory() as tmp:
    b = Path(tmp)
    (b/'device.cpp').write_text(src, encoding='utf-8')
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', 'device.cpp', '-o', 'device'], check=True, cwd=b)
    subprocess.run([str(b/'device')], check=True, cwd=b)
