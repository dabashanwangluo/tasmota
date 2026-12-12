// Offline tests for GW03 and unmodified ESP32 defaults. See verify_topics.py.
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#define ESP32
#define PROGMEM
#define F(x) x
#define FPSTR(x) x
#define PSTR(x) x
#define strlen_P strlen
#define strcpy_P strcpy
#define strstr_P strstr
#define pgm_read_byte(x) (*(x))
#define WIFI_AP_PASSPHRASE ""
using __FlashStringHelper=char;
using std::string;
using std::vector;
size_t copyText(char*,const char*,size_t);
// Host shim: format to a separate temporary so ESP-style in-place snprintf_P
// results do not depend on the host libc's overlapping-buffer convention.
#ifdef FIRMWARE_ZB_GW03
#define snprintf_P snprintf
#else
int snprintf_P(char* out,size_t n,const char* fmt,...){
    char b[3072];va_list a;va_start(a,fmt);int len=vsnprintf(b,sizeof b,fmt,a);va_end(a);
    assert(len>=0&&size_t(len)<sizeof b);copyText(out,b,n);return len;
}
#endif
struct String:std::string {
    using std::string::string;
    String(const string&x):std::string(x){}
    String substring(size_t i)const{return substr(i);}
    int indexOf(const char*t)const{size_t i=find(t);return i==npos?-1:int(i);}
    bool endsWith(const char*t)const{return length()>=strlen(t)&&compare(length()-strlen(t),strlen(t),t)==0;}
    void replace(const string&k,const string&v){
        size_t pos=0;
        while((pos=find(k,pos))!=npos){std::string::replace(pos,k.size(),v);pos+=v.size();}
    }
};
size_t copyText(char*dst,const char*src,size_t cap){
    const size_t n=strlen(src);
    if(cap){const size_t k=std::min(n,cap-1);memmove(dst,src,k);dst[k]=0;}
    return n;
}
size_t appendText(char*dst,const char*src,size_t cap){
    const size_t n=strlen(dst);return n>=cap?cap+strlen(src):n+copyText(dst+n,src,cap-n);
}
#define strlcpy copyText
#define strlcat appendText
constexpr uint32_t Gw03SetupId(){return 0xab12cdu;}  // synthetic public suffix
#include "defaults.inc"
std::map<unsigned,string> saved;
char* SettingsText(unsigned k){return saved[k].data();}
void SettingsUpdateText(unsigned k,const char* v){saved[k]=v;}
struct TSettings {struct {bool grouptopic_mode=false;} flag3;uint16_t cfg_holder=CFG_HOLDER;} settings,*Settings=&settings;
uint32_t settings_location=0,settings_crc32=0;
unsigned readMode=0,defaultsCount=0;
uint32_t SettingsRead(TSettings*,size_t){return readMode;}
uint32_t GetSettingsCrc32(){return 1;}
void RtcSettingsLoad(int){}
#define AddLog(...) ((void)0)
void factoryNames();
void SettingsDefault(){++defaultsCount;saved.clear();settings={};factoryNames();}

struct {uint64_t mock_mac=0;uint64_t getEfuseMac(){return mock_mac;}} ESP;
namespace WiFiHelper {String mac;String macAddress(){return mac;}}
struct {String ssid;void softAP(const char*name,const char*,int,int,int){ssid=name;}} WiFi;
int channel=1;
vector<string> subscriptions;
void MqttSubscribe(const char* topic){subscriptions.emplace_back(topic);}
#include "functions.inc"
// Capture the web action and old LWT path in memory. No broker, HTTP or real restart.
#define Response_P(...) ((void)0)
#define ResponseCmndAll(...) ((void)0)
#define ResponseCmndChar(...) ((void)0)
#define D_CONFIGURE_MQTT ""
constexpr int HTTP_POST=1;
struct WebParams {
    int verb=0;
    std::map<string,string> form;
    int method()const{return verb;}
    bool hasArg(const char*k)const{return form.count(k);}
    string arg(const char*k)const{return form.at(k);}
} req, *Webserver=&req;
struct {unsigned index=1; bool grpflg=false; unsigned data_len=1;char data[2]={'1',0};} XdrvMailbox;
string queued,previousLwt,preview;
unsigned webRestarts=0,normalSave=0;
bool HttpCheckPriviledgedAccess(){return true;}
void ExecuteWebCommand(const char*cmd){queued=cmd;}
void WebRestart(unsigned type){webRestarts+=type;}
void MqttSaveSettings(){++normalSave;}
void WSContentStart_P(const char*){}
void WSContentSendStyle(){}
void WSContentSend_P(const char*fmt,const char*topic){
    char buf[2048];snprintf_P(buf,sizeof buf,fmt,topic);preview=buf;
}
void MqttPublishPrefixTopic_P(uint32_t prefix,const char*sub,bool retained){
    assert(retained);
    char buf[TOPSZ];previousLwt=GetTopic_P(buf,prefix,TasmotaGlobal.mqtt_topic,sub);
}

#include "actions.inc"

int checks=0;
void verify(bool value, const string& reason){
    ++checks;
    if(!value){std::cerr<<"FAIL: "<<reason<<"\n";std::exit(1);}
}
void equalText(const string&actual, const string&expected, const string&label){
    if(actual!=expected)std::cerr<<label<<" actual="<<actual<<" expected="<<expected<<"\n";
    verify(actual==expected,label);
}
string bytes(uint32_t n){
    std::ostringstream s;s<<std::uppercase<<std::setfill('0')<<std::hex<<std::setw(6)<<n;return s.str();
}
string suffix(uint32_t n){
    std::ostringstream s;s<<std::setfill('0')<<std::dec<<std::setw(4)<<(n%8192u);return s.str();
}
void mockDevice(uint32_t chipid){
    // All addresses are synthetic locally administered test data.
    string mac="02:00:00:";
    string b=bytes(chipid);
    WiFiHelper::mac=mac+b.substr(0,2)+":"+b.substr(2,2)+":"+b.substr(4,2);
    ESP.mock_mac=2u;
    for(int j=0;j<3;++j)ESP.mock_mac|=uint64_t((chipid>>(8*j))&255u)<<(40-8*j);
}
string route(int prefix,const string&sub="STATUS"){
    char path[TOPSZ]={};
    return GetTopic_P(path,prefix,TasmotaGlobal.mqtt_topic,sub.c_str());
}
string group(unsigned index=SET_MQTT_GRP_TOPIC){
    char path[TOPSZ]={};
    return GetGroupTopic_P(path,"STATUS",index);
}
void load(unsigned source){
    readMode=source;settings_location=0;defaultsCount=0;SettingsLoad();
}
void coldStart(){load(0);verify(defaultsCount==1,"no settings triggers defaults");}
void boot(){
    TasmotaGlobal={};subscriptions.clear();
    startNames();accessPointName();listSubscriptions();
}
void checkFactory(uint32_t chipID,const string&project,const string&grp){
    string friendly=project=="tasmota"?"Tasmota":"dabashan";
    mockDevice(chipID);coldStart();boot();
    string id=bytes(chipID),topic=project+"_"+id,host=project+"-"+id+"-"+suffix(chipID);
    char shortID[16]={};
    equalText(Format(shortID, "%04d", sizeof shortID),suffix(chipID),"decimal chip suffix");
    verify(ESP_getChipId()==chipID,"chip ID byte order");
    equalText(NetworkUniqueId(),"020000"+id,"WiFi unique ID");
    equalText(PROJECT,project,"PROJECT");
    equalText(SettingsText(SET_MQTT_TOPIC),project+"_%06X","topic template");
    equalText(SettingsText(SET_MQTT_GRP_TOPIC),grp,"primary group");
    equalText(SettingsText(SET_HOSTNAME),"%s-%04d","hostname template");
    equalText(SettingsText(SET_MQTT_FULLTOPIC),"%prefix%/%topic%/","full topic template");
    equalText(SettingsText(SET_MQTT_CLIENT),"DVES_%06X","client template");
    equalText(SettingsText(SET_FRIENDLYNAME1),friendly,"friendly name");
    equalText(SettingsText(SET_FRIENDLYNAME2),friendly+"2","friendly name 2");
    equalText(SettingsText(SET_FRIENDLYNAME3),friendly+"3","friendly name 3");
    equalText(SettingsText(SET_FRIENDLYNAME4),friendly+"4","friendly name 4");
    equalText(SettingsText(SET_DEVICENAME),friendly,"device name defaults to FriendlyName");
    equalText(TasmotaGlobal.mqtt_topic,topic,"expanded device topic");
    equalText(TasmotaGlobal.hostname,host,"wifi host");
    equalText(eth_hostname,host+"-eth","ethernet host");
    equalText(TasmotaGlobal.mqtt_client,"DVES_"+id,"MQTT client");
#ifdef FIRMWARE_ZB_GW03
    equalText(WiFi.ssid,"DBS-IOT-"+id+"-00AB12CD","independent setup AP");
#else
    equalText(WiFi.ssid,host,"stock target AP");
#endif
    equalText(route(CMND),"cmnd/"+topic+"/STATUS","cmnd");
    equalText(route(STAT,"RESULT"),"stat/"+topic+"/RESULT","stat");
    equalText(route(TELE,"SENSOR"),"tele/"+topic+"/SENSOR","tele");
    equalText(group(),"cmnd/"+grp+"/STATUS","group cmd");
    verify(!isGroup(route(CMND).c_str())&&isGroup(group().c_str()),"group substring classifier");
    verify(subscriptions==vector<string>{"cmnd/"+topic+"/#","cmnd/"+grp+"/#","cmnd/DVES_"+id+"_fb/#"},"device,group,fallback subscriptions");
    verify(!isGroup(subscriptions[0].c_str())&&isGroup(subscriptions[1].c_str())&&!isGroup(subscriptions[2].c_str()),"subscription classification");
    verify(GetFallbackTopicFlag(subscriptions[2].data())&&!GetFallbackTopicFlag(subscriptions[0].data()),"fallback classification");
    if(chipID==0x123abc)std::cout<<"Example: "<<host<<", "<<eth_hostname<<", "<<topic<<", "<<group()<<", "<<WiFi.ssid<<'\n';
}
void retainedValues(){
    mockDevice(0x123abc);coldStart();
    saved[SET_MQTT_TOPIC]="tasmota_%06X";saved[SET_MQTT_GRP_TOPIC]="tasmotas";
    saved[SET_DEVICENAME]="Tasmota";saved[SET_FRIENDLYNAME1]="Tasmota";
    load(1);verify(defaultsCount==0,"simulated existing stock settings accepted");boot();
    equalText(TasmotaGlobal.mqtt_topic,"tasmota_123ABC","saved stock template not migrated");
    equalText(TasmotaGlobal.hostname,"tasmota-123ABC-6844","saved stock automatic hostname");
    equalText(group(),"cmnd/tasmotas/STATUS","saved stock group");
    equalText(SettingsText(SET_DEVICENAME),"Tasmota","retained stock name");
    saved[SET_HOSTNAME]="office-gw-09";saved[SET_MQTT_TOPIC]="zone_%06X";saved[SET_MQTT_GRP_TOPIC]="zone-all";
    saved[SET_MQTT_GRP_TOPIC2]="building-all";saved[SET_MQTT_GRP_TOPIC4]="lab-all";
    saved[SET_MQTT_CLIENT]="office_%06X";saved[SET_DEVICENAME]="展厅网关";saved[SET_FRIENDLYNAME1]="大厅";
    saved[SET_MQTT_FULLTOPIC]="lab/%prefix%/%topic%/%hostname%";
    saved[SET_MQTTPREFIX1]="cmd";saved[SET_MQTTPREFIX2]="state";saved[SET_MQTTPREFIX3]="reports";
    auto before=saved;load(2);verify(defaultsCount==0,"simulated custom settings accepted");boot();
    for(auto&kv:before)equalText(SettingsText(kv.first),kv.second,"existing values preserved");
    equalText(TasmotaGlobal.hostname,"office-gw-09","custom hostname");
    equalText(eth_hostname,"office-gw-09-eth","custom ETH hostname");
    equalText(TasmotaGlobal.mqtt_topic,"zone_123ABC","custom hex topic");
    equalText(route(CMND),"lab/cmd/zone_123ABC/office-gw-09/STATUS","custom command prefix");
    equalText(route(STAT,"RESULT"),"lab/state/zone_123ABC/office-gw-09/RESULT","custom result prefix");
    equalText(route(TELE,"SENSOR"),"lab/reports/zone_123ABC/office-gw-09/SENSOR","custom telemetry prefix");
    equalText(group(),"lab/cmd/zone-all/office-gw-09/STATUS","custom group template");
    verify(!isGroup(route(CMND).c_str())&&isGroup(group().c_str())&&isGroup(group(SET_MQTT_GRP_TOPIC2).c_str())&&isGroup(group(SET_MQTT_GRP_TOPIC4).c_str()),"three user groups scoped");
    verify(subscriptions.size()==5&&subscriptions[2]=="lab/cmd/building-all/office-gw-09/#"&&subscriptions[3]=="lab/cmd/lab-all/office-gw-09/#"&&subscriptions[4]=="cmnd/office_123ABC_fb/#","additional groups and fallback");
    Settings->flag3.grouptopic_mode=true;
    equalText(group(),"cmnd/zone-all/STATUS","fixed group mode");
    saved[SET_MQTT_FULLTOPIC]="lab/%prefix%/";
    boot();verify(subscriptions==vector<string>{"lab/cmd/#"},"no topic token suppresses group and fallback subscription");
    saved[SET_MQTT_FULLTOPIC]="custom/%topic%/";
    saved[SET_MQTT_TOPIC]="saved-device";boot();
    equalText(route(CMND),"custom/saved-device/cmd/STATUS","command prefix added when omitted");
    equalText(route(STAT),"custom/saved-device/STATUS","stat template without prefix");
    saved[SET_HOSTNAME]="%s-%04d";saved[SET_MQTT_TOPIC]="local_%06X";boot();
    equalText(TasmotaGlobal.hostname,"local-123ABC-6844","custom device topic automatic host");
    saved[SET_HOSTNAME]="existing-gw";saved[SET_MQTT_TOPIC]="%hostname%";boot();
    equalText(TasmotaGlobal.mqtt_topic,"existing-gw","hostname token");
    saved[SET_MQTT_FULLTOPIC]="%id%/%topic%/%prefix%";boot();
    equalText(route(STAT),"020000123ABC/existing-gw/state/STATUS","FullTopic id token");
}
void visit(int verb=0,const string&value="",bool save=false){
    req={};req.verb=verb;webRestarts=normalSave=0;queued.clear();preview.clear();
    if(value.size())req.form["gwrename"]=value;
    if(save)req.form["save"]="1";
    HandleMqttConfiguration();
}
void legacy(){
    mockDevice(0x123abc);coldStart();
    saved[SET_MQTT_TOPIC]="tasmota_%06X";saved[SET_MQTT_GRP_TOPIC]="tasmotas";
    saved[SET_DEVICENAME]="Tasmota";saved[SET_FRIENDLYNAME1]="Tasmota";
    load(1);boot();
}
void migration(){
    legacy();
#ifndef ZB_GW03_UI
    visit(HTTP_POST,"1");
    verify(queued.empty()&&webRestarts==0&&preview.empty(),"stock has no GW03 action");
#else
    verify(Gw03CanRenameTopics(),"eligible previous defaults");
    visit();verify(preview.find("dabashan_123ABC")!=string::npos&&preview.find("dabashans")!=string::npos&&queued.empty(),"preview only");
    visit(0,"1");verify(queued.empty()&&!webRestarts,"GET cannot rename");
    visit(HTTP_POST,"0");verify(queued.empty()&&!webRestarts,"negative selection");
    visit(HTTP_POST,"",true);verify(normalSave==1&&webRestarts==1&&queued.empty(),"ordinary save independent");
    for(const auto&probe:vector<std::pair<unsigned,string>>{
        {SET_MQTT_TOPIC,"site_%06X"},{SET_MQTT_TOPIC,"tasmota_123ABC"},
        {SET_MQTT_GRP_TOPIC,"stock-all"},{SET_MQTT_GRP_TOPIC2,"extra2"},
        {SET_MQTT_GRP_TOPIC3,"extra3"},{SET_MQTT_GRP_TOPIC4,"extra4"},
        {SET_MQTT_FULLTOPIC,"house/%prefix%/%topic%/"},
        {SET_MQTT_CLIENT,"dabashan_%06X"},{SET_MQTT_CLIENT,"dabashan_123ABC"}}){
        legacy();saved[probe.first]=probe.second;boot();
        verify(!Gw03CanRenameTopics(),"custom topic or client collision ineligible");
        visit(HTTP_POST,"1");
        verify(queued.empty()&&preview.empty()&&webRestarts==0,"ineligible action ignored");
        equalText(SettingsText(probe.first),probe.second,"custom value preserved");
    }
    // Negative control: the singular word alone collides with the device topic.
    coldStart();boot();saved[SET_MQTT_GRP_TOPIC]="dabashan";
    verify(isGroup(route(CMND).c_str()),"substring control detects unsafe singular group");
    for(bool custom:{false,true}){
        legacy();
        if(custom){
            saved[SET_HOSTNAME]="workshop-4";saved[SET_MQTTPREFIX2]="customstate";
            saved[SET_DEVICENAME]="展厅";saved[SET_FRIENDLYNAME1]="工作台";saved[SET_MQTT_CLIENT]="local_%06X";boot();
        }
        auto before=saved;
        visit(HTTP_POST,"1");
        verify(queued=="Backlog0 Topic 1;GroupTopic1 1"&&webRestarts==1&&!normalSave,"only standard topic reset requests");
        // Confirm the two SC_DEFAULT handlers independently. No actual command executor is used.
        previousLwt.clear();
        XdrvMailbox={};CmndTopic();XdrvMailbox={};CmndGroupTopic();
        equalText(previousLwt,"tele/tasmota_123ABC/LWT","previous LWT path");
        verify(TasmotaGlobal.restart_flag==2,"scheduled restart");
        equalText(SettingsText(SET_MQTT_TOPIC),"dabashan_%06X","device template after action");
        equalText(SettingsText(SET_MQTT_GRP_TOPIC),"dabashans","group template after action");
        for(auto&kv:before)if(kv.first!=SET_MQTT_TOPIC&&kv.first!=SET_MQTT_GRP_TOPIC)
            equalText(SettingsText(kv.first),kv.second,"other saved names untouched");
        boot();
        equalText(TasmotaGlobal.hostname,custom?"workshop-4":"dabashan-123ABC-6844","migrated host");
        equalText(TasmotaGlobal.mqtt_topic,"dabashan_123ABC","migrated topic");
        equalText(group(),"cmnd/dabashans/STATUS","migrated group");
        verify(!isGroup(route(CMND).c_str())&&isGroup(group().c_str()),"migrated group classification");
        verify(!Gw03CanRenameTopics(),"migration not offered twice");
        visit(HTTP_POST,"1");verify(queued.empty()&&!webRestarts&&preview.empty(),"replayed migration ignored");
    }
#endif
}


int main(int argc, char**argv){
    assert(argc==3);
    for(unsigned n:{0u,1u,42u,999u,0x1fffu,0x2000u,0x03a2bcu,0x123abcu,0xffffffu})checkFactory(n,argv[1],argv[2]);
    retainedValues();migration();
    std::cout<<"PASS "<<checks<<" assertions\n";
}
