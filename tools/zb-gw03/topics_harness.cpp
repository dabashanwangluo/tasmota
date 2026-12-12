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
    using std::string::operator+=;
    String& operator+=(bool b){push_back(b?'1':'0');return *this;}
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
struct TSettings {struct {bool grouptopic_mode=false;} flag3;uint16_t cfg_holder=CFG_HOLDER,mqtt_port=0;} settings,*Settings=&settings;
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
#define GW_STRINGIFY(n) #n
#define STR(n) GW_STRINGIFY(n)
constexpr int BUTTON_CONFIGURATION=0;
#ifdef USE_MQTT_TLS
struct {bool mqtt_tls=false;} Mqtt;
#endif
bool connected=false,authorized=true;
bool MqttIsConnected(){return connected;}
using Form=std::map<string,string>;
constexpr int HTTP_POST=1;
struct WebParams {
    int verb=0;
    Form form;
    int method()const{return verb;}
    bool hasArg(const char*k)const{return form.count(k);}
    string arg(const char*k)const{return hasArg(k)?form.at(k):"";}
} req, *Webserver=&req;
struct {unsigned index=1; bool grpflg=false; unsigned data_len=1;char data[2]={'1',0};} XdrvMailbox;
string queued,previousLwt,preview;
unsigned webRestarts=0,executions=0;
bool HttpCheckPriviledgedAccess(){return authorized;}
void ExecuteWebCommand(const char*cmd){queued=cmd;++executions;}
void WebRestart(unsigned type){webRestarts+=type;}
void MqttSaveSettings(void);
void WSContentStart_P(const char*){}
void WSContentSendStyle(){}
void WSContentStop(){}
void WSContentSpaceButton(int){}
void WSContentSendRaw_P(const char*html){preview+=html;}
void WSContentSend_P(const char*fmt,...){
    char buf[8192];
    va_list args;
    va_start(args,fmt);
    int n=vsnprintf(buf,sizeof buf,fmt,args);
    va_end(args);
    assert(n>=0&&size_t(n)<sizeof buf);
    preview.append(buf,n);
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
    string friendly=project=="tasmota"?"Tasmota":"Dabashan";
    string client=project=="tasmota"?"DVES_":"DBS_";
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
    equalText(SettingsText(SET_MQTT_CLIENT),client+"%06X","client template");
    equalText(SettingsText(SET_OTAURL),"","empty OTA URL");
    equalText(SettingsText(SET_FRIENDLYNAME1),friendly,"friendly name");
    equalText(SettingsText(SET_FRIENDLYNAME2),friendly+"2","friendly name 2");
    equalText(SettingsText(SET_FRIENDLYNAME3),friendly+"3","friendly name 3");
    equalText(SettingsText(SET_FRIENDLYNAME4),friendly+"4","friendly name 4");
    equalText(SettingsText(SET_DEVICENAME),friendly,"device name defaults to FriendlyName");
    equalText(TasmotaGlobal.mqtt_topic,topic,"expanded device topic");
    equalText(TasmotaGlobal.hostname,host,"wifi host");
    equalText(eth_hostname,host+"-eth","ethernet host");
    equalText(TasmotaGlobal.mqtt_client,client+id,"MQTT client");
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
    verify(subscriptions==vector<string>{"cmnd/"+topic+"/#","cmnd/"+grp+"/#","cmnd/"+client+id+"_fb/#"},"device,group,fallback subscriptions");
    verify(!isGroup(subscriptions[0].c_str())&&isGroup(subscriptions[1].c_str())&&!isGroup(subscriptions[2].c_str()),"subscription classification");
    verify(GetFallbackTopicFlag(subscriptions[2].data())&&!GetFallbackTopicFlag(subscriptions[0].data()),"fallback classification");
    if(chipID==0x123abc)std::cout<<"Example: "<<host<<", "<<eth_hostname<<", "<<topic<<", "<<group()<<", "<<WiFi.ssid<<'\n';
}
void retainedValues(){
    mockDevice(0x123abc);coldStart();
    saved[SET_MQTT_TOPIC]="tasmota_%06X";saved[SET_MQTT_GRP_TOPIC]="tasmotas";
    saved[SET_DEVICENAME]="Tasmota";saved[SET_FRIENDLYNAME1]="Tasmota";
    // Simulate a backup restored after the device has completed migration.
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
void request(int verb,const Form &fields){
    req={verb,fields};webRestarts=executions=0;queued.clear();preview.clear();
    HandleMqttConfiguration();
}
void visit(int verb=0,const string&value="",bool save=false){
    Form fields;
    if(value.size())fields["gwrename"]=value;
    if(save)fields["save"]="1";
    request(verb,fields);
}
bool shows(const string&text){return preview.find(text)!=string::npos;}
bool idle(){return !executions&&queued.empty()&&!webRestarts;}

void legacy(){
    mockDevice(0x123abc);coldStart();
    saved[SET_MQTT_TOPIC]="tasmota_%06X";saved[SET_MQTT_GRP_TOPIC]="tasmotas";
    saved[SET_DEVICENAME]="Tasmota";saved[SET_FRIENDLYNAME1]="Tasmota";
    // Simulate a backup restored after the device has completed migration.
    load(1);boot();
}
#ifdef ZB_GW03_UI
// Isolate each form's markup. The readonly recommendation must not post either
// a device topic or any saved broker fields as part of the rename action.
string formAt(const string&marker){
    size_t at=preview.find(marker);
    verify(at!=string::npos,"missing form marker "+marker);
    size_t start=preview.rfind("<form ",at),end=preview.find("</form>",at);
    verify(start!=string::npos&&end!=string::npos&&preview.find("<form ",start+1)>end,
           "independent non-nested form "+marker);
    string html=preview.substr(start,end-start);
    verify(html.find("method=post action='/mq'")!=string::npos,"POST to local /mq");
    return html;
}
void checkFields(const string&html,const vector<string>&keys){
    size_t n=0;
    for(size_t i=0;(i=html.find(" name=",i))!=string::npos;i+=6)++n;
    verify(n==keys.size(),"isolated form field count");
    for(const auto&key:keys){
        auto pos=html.find(" name="+key);
        verify(pos!=string::npos&&string(" >").find(html[pos+6+key.size()])!=string::npos,
               "form field "+key);
    }
}
void groupRoutes(){
    mockDevice(0x123abc);coldStart();boot();
    for(const char*other:{"cmnd/dabashan_123ABC/STATUS","cmnd/dabashan2/STATUS",
             "cmnd/dabashans/STATUS","cmnd/predabashan/STATUS","lab/cmnd/dabashan/STATUS",
             "stat/dabashan/STATUS","cmnd/DBS_123ABC_fb/STATUS","/dabashan","cmnd/dabashan"}){
        verify(!isGroup(other),"similar path is not a group: "+string(other));
    }
    verify(isGroup("cmnd/dabashan/STATUS")&&isGroup("cmnd/dabashan/node/STATUS"),"subscribed group subtree");
    TasmotaGlobal.fallback_topic_flag=true;
    verify(isGroup("cmnd/dabashan/STATUS")&&TasmotaGlobal.fallback_topic_flag,"prior nested fallback state restored");
    TasmotaGlobal.fallback_topic_flag=false;
    saved[SET_MQTTPREFIX1]="do";saved[SET_MQTT_FULLTOPIC]="lab/%prefix%/%topic%/%hostname%/";
    boot();
    equalText(group(),"lab/do/dabashan/dabashan-123ABC-6844/STATUS","tokenized group prefix");
    verify(isGroup(group().c_str())&&!isGroup(route(CMND).c_str()),"custom path with a shared hostname stem");
    verify(!isGroup("cmnd/dabashan/STATUS")&&!isGroup("lab/do/dabashan/other/STATUS"),"unsubscribed paths ignored");
    Settings->flag3.grouptopic_mode=true;boot();
    equalText(group(),"cmnd/dabashan/STATUS","fixed group with custom unicast prefix");
    verify(isGroup(group().c_str())&&!isGroup(route(CMND).c_str()),"SetOption75 group classification");
    saved[SET_MQTTPREFIX1]="cmnd";saved[SET_MQTT_FULLTOPIC]="%prefix%/dabashan/%topic%/";boot();
    verify(isGroup(group().c_str())&&!isGroup(route(CMND).c_str()),"longer unicast under fixed group route");
    for(bool fixed:{false,true}){
        Settings->flag3.grouptopic_mode=fixed;saved[SET_MQTT_FULLTOPIC]="%prefix%/dabashan/";boot();
        verify(!isGroup(route(CMND).c_str())&&subscriptions.size()==1,"no group subscription without topic token");
    }
    coldStart();saved[SET_MQTT_TOPIC]="dabashan/node";boot();
    verify(!isGroup(route(CMND).c_str())&&isGroup(group().c_str()),"nested custom device topic");
    saved[SET_MQTT_GRP_TOPIC]="other";saved[SET_MQTT_GRP_TOPIC3]="dabashan";boot();
    verify(isGroup("cmnd/my-other/STATUS"),"other custom groups keep their original semantics");
    verify(!isGroup("cmnd/dabashan_123ABC/STATUS")&&isGroup(group(SET_MQTT_GRP_TOPIC3).c_str()),"default name in additional group slot");
}
void renderedForms(){
    legacy();
    saved[SET_MQTT_HOST]="example.test";
    saved[SET_MQTT_USER]="demo<&\"";
    saved[SET_MQTT_PWD]="synthetic-secret-marker";
    auto before=saved;
    visit();
    verify(idle()&&saved==before,"render leaves configuration and connection unchanged");
    verify(shows("未连接")&&shows("example.test")&&shows("demo&lt;&amp;&quot;"),"offline and escaped broker fields");
    verify(!shows(saved[SET_MQTT_PWD])&&shows("value='****'"),"password mask only");
    verify(shows("id=mt readonly value=\"dabashan_%06X\"")&&shows("<dd>dabashan_123ABC</dd>"),"readonly recommended template and expansion");
    verify(shows("<dd>tasmota_123ABC</dd>")&&shows("<dd>tasmotas</dd>")&&!shows("tasmota_%06X"),"current path shown, old template not prefilled");
    verify(shows("<details>")&&shows("</details>")&&shows("id=gwcustom name=mt required placeholder=\"dabashan_%06X\" value=\"\""),"legacy custom entry starts empty");
    checkFields(formAt("name=gwrename"),{"gwrename"});
    checkFields(formAt("value=topics"),{"gwpart","mt","mf","save"});
    vector<string> brokerKeys={"gwpart","mh","ml","mc","mu","mp","save"};
#ifdef USE_MQTT_TLS
    brokerKeys.push_back("b3");
    verify(shows("id=b3 name=b3 type=checkbox>"),"TLS initially unchecked");
    Mqtt.mqtt_tls=true;
#else
    verify(!shows("id=b3"),"no TLS field without TLS support");
#endif
    checkFields(formAt("value=broker"),brokerKeys);
    coldStart();boot();connected=true;visit();
    verify(idle()&&shows("class='online'>已连接")&&!shows("name=gwrename"),"connected fresh settings, no migration");
    verify(shows("id=mt name=mt required placeholder=\"dabashan_%06X\" value=\"dabashan_%06X\"")&&
           shows("<dd>dabashan_123ABC</dd>")&&shows("<dd>dabashan</dd>"),"fresh editable device topic and expanded defaults");
    verify(shows("name=mc placeholder='DBS_%06X' value=\"DBS_%06X\"")&&!shows("DVES_%06X"),"new default MQTT client input");
    verify(shows("value=\"%prefix%/%topic%/\"")&&shows("%06X 会自动替换"),"literal percent tokens rendered");
#ifdef USE_MQTT_TLS
    verify(shows("id=b3 name=b3 type=checkbox checked>"),"TLS enabled");
    Mqtt.mqtt_tls=false;
#endif
    connected=false;
    saved[SET_MQTT_TOPIC]="office_%06X";saved[SET_MQTT_GRP_TOPIC]="group&all";
    saved[SET_MQTT_FULLTOPIC]="site/%prefix%/%topic%/";boot();visit();
    verify(shows("value=\"office_%06X\"")&&shows("value=\"site/%prefix%/%topic%/\"")&&
           shows("<dd>group&amp;all</dd>")&&!shows("gwrename"),"custom edit retained and escaped");
}
void formRouting(){
    legacy();
    const Form broker={{"gwpart","broker"},{"save","1"},{"mh","example.test"},{"ml","1883"},
                       {"mc","node_%06X"},{"mu","example"},{"mp","****"}};
    const Form topics={{"gwpart","topics"},{"save","1"},{"mt","site_%06X"},{"mf","home/%topic%/%prefix%/"}};
    for(const auto &valid:{broker,topics}){
        request(0,valid);verify(idle(),"GET cannot save");
        for(const auto &kv:valid){
            auto partial=valid;partial.erase(kv.first);
            request(HTTP_POST,partial);verify(idle(),"missing "+kv.first+" rejected");
        }
        auto invalid=valid;invalid["gwpart"]="unknown";
        request(HTTP_POST,invalid);verify(idle(),"unknown form rejected");
        for(auto v:{"1","0",""}){
            auto mixed=valid;mixed["gwrename"]=v;
            request(HTTP_POST,mixed);verify(idle(),"mixed rename and regular save rejected");
        }
        authorized=false;request(HTTP_POST,valid);authorized=true;
        verify(idle()&&preview.empty(),"access denied before processing forms");
    }
    for(auto field:{"mt","mf"}){
        auto blank=topics;blank[field]="";request(HTTP_POST,blank);
        verify(idle(),"empty topic fields rejected");
    }
    request(HTTP_POST,{{"gwrename","1"},{"save","1"}});
    verify(idle(),"ambiguous action rejected");
    for(auto part:{"broker","topics","","unknown"}){
        request(HTTP_POST,{{"gwrename","1"},{"gwpart",part}});
        verify(idle()&&shows("name=gwrename"),"mixed rename and form identifier rejected");
    }
    authorized=false;visit(HTTP_POST,"1");authorized=true;
    verify(idle()&&preview.empty(),"rename requires access");
    auto f=broker;
    f["mt"]="other";f["mf"]="other/%topic%/";
    request(HTTP_POST,f);
    const string brokerBase="Backlog0 ;MqttHost example.test;MqttPort 1883;MqttClient node_%06X;MqttUser example;MqttPassword2 ";
#ifdef USE_MQTT_TLS
    const string off=";SO103 0",on=";SO103 1";
#else
    const string off="",on="";
#endif
    verify(executions==1&&webRestarts==1&&preview.empty(),"broker save once");
    equalText(queued,brokerBase+off,"broker-only command, unchanged password and no topic reset");
    f["mp"]="";f["b3"]="on";
    request(HTTP_POST,f);equalText(queued,brokerBase+"\""+on,"explicit password clear and TLS state");
    f["mp"]="test-input";
    request(HTTP_POST,f);equalText(queued,brokerBase+"test-input"+on,"new dummy password");
    f=topics;f["mh"]="other.test";f["b3"]="on";f["mp"]="";
    request(HTTP_POST,f);
    verify(executions==1&&webRestarts==1&&preview.empty(),"custom topics save once");
    equalText(queued,"Backlog0 ;Topic site_%06X;FullTopic home/%topic%/%prefix%/","topics-only command without broker, group or TLS changes");
}
#endif

void migration(){
    legacy();
#ifndef ZB_GW03_UI
    visit(HTTP_POST,"1");
    verify(idle()&&!shows("gwrename")&&!shows("gwpart"),"stock has no GW03 action");
    verify(shows("form method='get' action='mq'")&&shows("value=\"tasmota_%06X\""),"original combined form");
    request(0,{{"save","1"},{"mh","example.test"},{"ml","1883"},{"mc","node"},{"mu","user"},
               {"mp","****"},{"mt","custom_%06X"},{"mf","%prefix%/%topic%/"}});
    verify(executions==1&&webRestarts==1&&queued.find("MqttHost example.test")!=string::npos&&
           queued.find("Topic custom_%06X;FullTopic %prefix%/%topic%/")!=string::npos,
           "stock combined save remains available");
#else
    verify(Gw03CanRenameTopics(),"eligible previous defaults");
    visit();verify(preview.find("dabashan_123ABC")!=string::npos&&preview.find("<dd>dabashan</dd>")!=string::npos&&queued.empty(),"preview only");
    visit(0,"1");verify(queued.empty()&&!webRestarts,"GET cannot rename");
    visit(HTTP_POST,"0");verify(queued.empty()&&!webRestarts,"negative selection");
    visit(HTTP_POST,"",true);verify(idle(),"reject save without form fields");
    for(const auto&probe:vector<std::pair<unsigned,string>>{
        {SET_MQTT_TOPIC,"site_%06X"},{SET_MQTT_TOPIC,"tasmota_123ABC"},
        {SET_MQTT_GRP_TOPIC,"stock-all"},{SET_MQTT_GRP_TOPIC2,"extra2"},
        {SET_MQTT_GRP_TOPIC3,"extra3"},{SET_MQTT_GRP_TOPIC4,"extra4"},
        {SET_MQTT_FULLTOPIC,"house/%prefix%/%topic%/"},
        {SET_MQTT_CLIENT,"dabashan_%06X"},{SET_MQTT_CLIENT,"dabashan_123ABC"}}){
        legacy();saved[probe.first]=probe.second;boot();
        verify(!Gw03CanRenameTopics(),"custom topic or client collision ineligible");
        visit(HTTP_POST,"1");
        verify(idle()&&!shows("gwrename"),"ineligible action ignored");
        equalText(SettingsText(probe.first),probe.second,"custom value preserved");
    }
    coldStart();boot();
    verify(!isGroup(route(CMND).c_str())&&isGroup(group().c_str()),"shared stem does not classify unicast as multicast");
    for(bool custom:{false,true}){
        legacy();
        if(custom){
            saved[SET_HOSTNAME]="workshop-4";saved[SET_MQTTPREFIX2]="customstate";
            saved[SET_DEVICENAME]="展厅";saved[SET_FRIENDLYNAME1]="工作台";saved[SET_MQTT_CLIENT]="local_%06X";boot();
        }
        auto before=saved;
        visit(HTTP_POST,"1");
        verify(queued=="Backlog0 Topic 1;GroupTopic1 1"&&webRestarts==1&&executions==1,"only standard topic reset requests");
        // Confirm the two SC_DEFAULT handlers independently. No actual command executor is used.
        previousLwt.clear();
        XdrvMailbox={};CmndTopic();XdrvMailbox={};CmndGroupTopic();
        equalText(previousLwt,"tele/tasmota_123ABC/LWT","previous LWT path");
        verify(TasmotaGlobal.restart_flag==2,"scheduled restart");
        equalText(SettingsText(SET_MQTT_TOPIC),"dabashan_%06X","device template after action");
        equalText(SettingsText(SET_MQTT_GRP_TOPIC),"dabashan","group template after action");
        for(auto&kv:before)if(kv.first!=SET_MQTT_TOPIC&&kv.first!=SET_MQTT_GRP_TOPIC)
            equalText(SettingsText(kv.first),kv.second,"other saved names untouched");
        boot();
        equalText(TasmotaGlobal.hostname,custom?"workshop-4":"dabashan-123ABC-6844","migrated host");
        equalText(TasmotaGlobal.mqtt_topic,"dabashan_123ABC","migrated topic");
        equalText(group(),"cmnd/dabashan/STATUS","migrated group");
        verify(!isGroup(route(CMND).c_str())&&isGroup(group().c_str()),"migrated group classification");
        verify(!Gw03CanRenameTopics(),"migration not offered twice");
        visit(HTTP_POST,"1");verify(idle()&&!shows("gwrename"),"replayed migration ignored");
    }
#endif
}


#ifdef FIRMWARE_ZB_GW03
namespace upgrade {
using nvs_handle_t = int;
using esp_err_t = int;
constexpr int NVS_READWRITE=1, ESP_OK=0, ESP_ERR_NVS_NOT_FOUND=1;
struct {
    bool done=false, opened=false, pending=false;
    bool nvsError=false, shortRead=false, allocError=false, commitError=false;
    int saves=0, commits=0;
} state;
int nvs_open(const char*ns,int mode,int*handle){
    assert(!state.opened&&string(ns)=="zb-gw03"&&mode==NVS_READWRITE);
    if(state.nvsError)return -1;
    state.opened=true;*handle=1;return ESP_OK;
}
int nvs_get_u8(int h,const char*key,uint8_t*v){
    assert(h==1&&state.opened&&string(key)=="names_r7");
    if(!state.done)return ESP_ERR_NVS_NOT_FOUND;
    *v=1;return ESP_OK;
}
int nvs_set_u8(int h,const char*key,uint8_t v){
    assert(h==1&&state.opened&&string(key)=="names_r7"&&v==1);
    state.pending=true;return ESP_OK;
}
int nvs_commit(int h){
    assert(h==1&&state.opened&&state.pending);
    if(state.commitError)return -1;
    state.done=true;state.commits++;return ESP_OK;
}
void nvs_close(int h){assert(h==1&&state.opened);state.opened=false;state.pending=false;}
void yield(){}
void delayMicroseconds(int){}
uint8_t* settings_buffer=nullptr;
bool SettingsBufferAlloc(size_t n){
    assert(!settings_buffer);
    if(!state.allocError)settings_buffer=new uint8_t[n];
    return settings_buffer!=nullptr;
}
void SettingsBufferFree(){delete[] settings_buffer;settings_buffer=nullptr;}
void SettingsSave(int);
int SettingsRead(uint8_t*,size_t);
// Use the real packed-string getters here, not the outer routing doubles.
#define SettingsText PoolText
#define SettingsUpdateText PoolUpdate
#define memcpy_P memcpy
#include "pool.inc"
#undef memcpy_P
TSettings flash;
void SettingsSave(int rotation){assert(rotation==0);++state.saves;flash=settings;}
int SettingsRead(uint8_t*dst,size_t n){
    assert(n==sizeof(flash));memcpy(dst,&flash,n);
    if(state.shortRead)dst[0]^=1;
    return 2;
}
void seed(){
    state={};settings={};mockDevice(0x123abc);coldStart();
    saved[SET_MQTT_TOPIC]="tasmota_%06X";saved[SET_MQTT_GRP_TOPIC]="tasmotas";
    saved[SET_MQTT_CLIENT]="DVES_%06X";saved[SET_DEVICENAME]="Tasmota";
    saved[SET_FRIENDLYNAME1]="Tasmota";
    saved[SET_OTAURL]="http://ota.tasmota.com/tasmota32/release/tasmota32-zbbrdgpro.bin";
    for(auto&kv:saved)assert(SettingsUpdateText(kv.first,kv.second.c_str()));
}
void run(){
    Gw03MigrateDefaults();
    verify(!state.opened&&!settings_buffer,"NVS and temporary buffer released");
    for(unsigned i=0;i<SET_MAX;++i)saved[i]=SettingsText(i);
    boot();
}
void tests(){
    seed();run();visit();
    verify(state.done&&state.saves==1&&state.commits==1,"one successful migration");
    verify(shows("<dd>dabashan_123ABC</dd>")&&shows("<dd>dabashan</dd>")&&
           shows("name=mc placeholder='DBS_%06X' value=\"DBS_%06X\"")&&
           !shows("DVES_%06X")&&!shows("tasmota")&&!shows("gwrename"),"migrated MQTT view");
    equalText(TasmotaGlobal.mqtt_client,"DBS_123ABC","migrated MQTT client");
    equalText(TasmotaGlobal.hostname,"dabashan-123ABC-6844","migrated automatic hostname");
    equalText(SettingsText(SET_FRIENDLYNAME1),"Dabashan","migrated nickname");
    equalText(SettingsText(SET_DEVICENAME),"Dabashan","migrated device name");
    equalText(SettingsText(SET_OTAURL),"","old ZB bridge default URL removed");
    verify(subscriptions==vector<string>{"cmnd/dabashan_123ABC/#","cmnd/dabashan/#","cmnd/DBS_123ABC_fb/#"},"new subscriptions on first boot");
    run();verify(state.saves==1&&state.commits==1,"no recurring writes");
    SettingsUpdateText(SET_MQTT_CLIENT,"DVES_%06X");run();
    equalText(SettingsText(SET_MQTT_CLIENT),"DVES_%06X","post-migration user rollback respected");

    for(const auto&pair:vector<std::pair<unsigned,string>>{
        {SET_MQTT_TOPIC,"custom_%06X"},{SET_MQTT_TOPIC,"DBS_123ABC"},
        {SET_MQTT_GRP_TOPIC,"custom-group"},{SET_MQTT_GRP_TOPIC3,"extra-group"},
        {SET_MQTT_FULLTOPIC,"custom/%topic%/%prefix%/"},{SET_MQTT_CLIENT,"dabashan_%06X"}}){
        seed();SettingsUpdateText(pair.first,pair.second.c_str());
        auto oldTopic=string(SettingsText(SET_MQTT_TOPIC)),oldGroup=string(SettingsText(SET_MQTT_GRP_TOPIC));
        run();
        equalText(SettingsText(pair.first),pair.second,"custom field preserved");
        equalText(SettingsText(SET_MQTT_TOPIC),oldTopic,"custom routing not changed");
        equalText(SettingsText(SET_MQTT_GRP_TOPIC),oldGroup,"custom group retained");
        if(pair.second=="DBS_123ABC")equalText(SettingsText(SET_MQTT_CLIENT),"DVES_%06X","client collision prevented");
    }
    seed();
    SettingsUpdateText(SET_DEVICENAME,"门厅");SettingsUpdateText(SET_FRIENDLYNAME1,"dabashan");
    SettingsUpdateText(SET_MQTT_CLIENT,"user_%06X");SettingsUpdateText(SET_HOSTNAME,"fixed-gateway");
    const string customUrl=string(SettingsText(SET_OTAURL))+"?custom=1";
    SettingsUpdateText(SET_OTAURL,customUrl.c_str());run();
    equalText(SettingsText(SET_FRIENDLYNAME1),"Dabashan","previous lowercase default");
    equalText(SettingsText(SET_DEVICENAME),"门厅","custom device name");
    equalText(TasmotaGlobal.mqtt_client,"user_123ABC","custom client");
    equalText(TasmotaGlobal.hostname,"fixed-gateway","fixed host retained");
    equalText(SettingsText(SET_OTAURL),customUrl,"only exact OTA defaults removed");
    seed();SettingsUpdateText(SET_OTAURL,"");SettingsUpdateText(SET_MQTT_USER,"");
    SettingsUpdateText(SET_MQTT_USER,
        string(settings_text_size-GetSettingsTextLen(),'u').c_str());
    verify(GetSettingsTextLen()==settings_text_size,"capacity test fills entire pool");
    auto before=settings;
    run();verify(!state.done&&!state.saves&&!memcmp(&before,&settings,sizeof(before)),"full text pool preserves complete config");
    seed();SettingsUpdateText(SET_MQTT_TOPIC,"dabashan_%06X");
    SettingsUpdateText(SET_MQTT_GRP_TOPIC,"dabashans");run();
    equalText(SettingsText(SET_MQTT_GRP_TOPIC),"dabashans","prior customized group retained");
    verify(isGroup(group().c_str())&&!isGroup(route(CMND).c_str()),"prior plural group remains usable");
    seed();state.nvsError=true;run();verify(!state.done&&!state.saves,"NVS unavailable");
    seed();state.allocError=true;run();verify(!state.done&&!state.saves,"insufficient heap");
    seed();state.shortRead=true;run();verify(!state.done&&state.saves==1,"failed readback not marked");
    seed();state.commitError=true;run();verify(!state.done&&state.saves==1,"failed NVS commit");
    state.commitError=false;run();verify(state.done&&state.saves==1,"retry marker without rewriting settings");
}
#undef SettingsText
#undef SettingsUpdateText
}  // namespace upgrade
#endif

int main(int argc, char**argv){
    assert(argc==3);
    for(unsigned n:{0u,1u,42u,999u,0x1fffu,0x2000u,0x03a2bcu,0x123abcu,0xffffffu})checkFactory(n,argv[1],argv[2]);
    retainedValues();migration();
#ifdef ZB_GW03_UI
    renderedForms();formRouting();upgrade::tests();groupRoutes();
#endif
    std::cout<<"PASS "<<checks<<" assertions\n";
}
