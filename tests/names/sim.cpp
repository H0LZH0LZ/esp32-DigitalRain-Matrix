// Mehrere Boards in einem simulierten WLAN, Zeit deterministisch (ein Board läuft jeweils, kooperativ)
#include <ucontext.h>
#include <dlfcn.h>
#include <map>
#include <set>
#include <vector>
#include "stub/Arduino.h"
#include "stub/mdns.h"
struct B{int id;void*lib;ucontext_t c;char*stack;uint32_t wake=0,ip=0;bool on=false,init=false;std::map<std::string,std::string>nvs;std::string host,n,base;bool svc=false;std::map<std::string,uint32_t>alias;
 void(*fn)(void*)=nullptr;String(*json)();String(*hostf)();bool(*set)(const String&);void(*begin)(const char*);};
static std::vector<B*>bs;static B*cur;static uint32_t now_=1000;static ucontext_t mainc;static unsigned rnd=7;static int loss=0;
static bool up(B*b){return b->on&&b->ip&&b->init;}static bool lost(){return loss&&int(esp_random()%100)<loss;}
extern "C"{uint32_t sim_ms(){return now_;}void sim_delay(uint32_t d){cur->wake=now_+d;swapcontext(&cur->c,&mainc);}uint32_t esp_random(){rnd=rnd*1103515245+12345;return rnd>>8;}
void sim_task(void(*f)(void*)){cur->fn=f;}const char*nvs_get(const char*k){auto i=cur->nvs.find(k);return i==cur->nvs.end()?nullptr:i->second.c_str();}void nvs_put(const char*k,const char*v){cur->nvs[k]=v;}void nvs_del(const char*k){cur->nvs.erase(k);}
uint32_t sim_ip(){return cur->ip;}int esp_read_mac(uint8_t*m,int){memset(m,0,6);m[5]=cur->id;return 0;}
int mdns_init(){cur->init=true;return 0;}void mdns_free(){cur->init=false;cur->svc=false;cur->alias.clear();cur->host="";}int mdns_hostname_set(const char*h){cur->host=h;return 0;}int mdns_instance_name_set(const char*){return 0;}
int mdns_delegate_hostname_add(const char*h,const mdns_ip_addr_t*a){cur->alias[h]=a->addr.u_addr.ip4.addr;return 0;}int mdns_delegate_hostname_remove(const char*h){cur->alias.erase(h);return 0;}
int mdns_service_add(const char*,const char*s,const char*,uint16_t,mdns_txt_item_t*t,size_t){if(cur->host.empty())return 1;if(!strcmp(s,"_esp-board")){cur->svc=true;cur->n=t[0].value;cur->base=t[1].value;}return 0;}int mdns_service_remove(const char*,const char*){cur->svc=false;return 0;}
int mdns_query_a(const char*h,uint32_t ms,esp_ip4_addr_t*o){uint32_t end=now_+ms;while(now_<end){sim_delay(100);for(B*b:bs)if(b!=cur&&up(b)&&!lost()){if(!strcasecmp(b->host.c_str(),h)){o->addr=b->ip;return 0;}for(auto&a:b->alias)if(!strcasecmp(a.first.c_str(),h)){o->addr=a.second;return 0;}}}return 1;}
int mdns_query_ptr(const char*,const char*,uint32_t ms,size_t,mdns_result_t**r){sim_delay(ms);*r=nullptr;for(B*b:bs)if(b!=cur&&up(b)&&b->svc&&!lost()){auto*x=new mdns_result_t{*r,strdup(b->host.c_str()),new mdns_txt_item_t[2]{{"n",strdup(b->n.c_str())},{"base",strdup(b->base.c_str())}},2,new mdns_ip_addr_t{}};x->addr->addr.u_addr.ip4.addr=b->ip;*r=x;}return 0;}
void mdns_query_results_free(mdns_result_t*){}}
static void tramp(){cur->fn(nullptr);}
static B*mk(int id){B*b=new B;b->id=id;char f[64];snprintf(f,64,"./n%d.so",id);b->lib=dlopen(f,RTLD_NOW|RTLD_LOCAL);if(!b->lib){puts(dlerror());exit(1);}
#define SY(x,n) *(void**)&b->x=dlsym(b->lib,n);if(!b->x){puts(n);exit(1);}
SY(json,"_ZN5names4jsonEv")SY(hostf,"_ZN5names4hostEv")SY(set,"_ZN5names3setERK6String")SY(begin,"_ZN5names5beginEPKc")bs.push_back(b);return b;}
static void power(B*b,int ip){cur=b;b->on=true;b->ip=0;b->begin("formelregen");getcontext(&b->c);b->stack=(char*)malloc(262144);b->c.uc_stack.ss_sp=b->stack;b->c.uc_stack.ss_size=262144;b->c.uc_link=&mainc;makecontext(&b->c,tramp,0);b->wake=now_;b->ip=ip?htonl(0xC0A8B200u+ip):0;}
static void off(B*b){b->on=false;b->init=false;b->svc=false;b->alias.clear();}   // Neustart: braucht eine neue Bibliothek
static void run(uint32_t s){uint32_t e=now_+s*1000;while(now_<e){B*n=nullptr;for(B*b:bs)if(b->on&&(!n||b->wake<n->wake))n=b;if(!n||n->wake>e){now_=e;break;}now_=std::max(now_,n->wake);cur=n;swapcontext(&mainc,&n->c);}}
static std::string H(B*b){cur=b;return b->hostf().s;}static std::string AL(const char*n="formelregen"){std::string o;for(B*b:bs)if(up(b)&&b->alias.count(n))o+=std::to_string(b->id);return o;}
static int bad=0,cnt=0;static void ck(bool k,const char*w){cnt++;if(!k){bad++;printf("FEHLER: %s\n",w);for(B*b:bs)if(b->on){cur=b;printf("   Board %d: %s\n",b->id,b->json().c_str());}printf("   .local bei %s\n",AL().c_str());}}
int main(){
 B*a=mk(1);power(a,20);run(30);ck(H(a)=="formelregen-1"&&AL()=="1","einzelnes Board ist Nummer 1 und hat den kurzen Namen");
 B*b=mk(2);power(b,10);run(60);ck(H(b)=="formelregen-2"&&AL()=="1","zweites Board ist Nummer 2");
 B*c=mk(3);power(c,30);run(70);ck(H(c)=="formelregen-3"&&AL()=="1","drittes Board ist Nummer 3");
 cur=b;std::string j=b->json().s;ck(j=="\"base\":\"formelregen\",\"host\":\"formelregen-2\",\"boards\":[[\"formelregen-1\",\"192.168.178.20\"],[\"formelregen-3\",\"192.168.178.30\"]]","Liste der anderen Boards");
 off(a);run(200);ck(AL()=="2"&&H(b)=="formelregen-2"&&H(c)=="formelregen-3","Nummer 1 aus: 2 übernimmt den kurzen Namen, Nummern bleiben");
 B*a2=mk(4);a2->nvs=a->nvs;power(a2,21);run(100);ck(H(a2)=="formelregen-1"&&AL()=="4","Nummer 1 kommt mit neuer Adresse zurück");
 loss=60;run(600);loss=0;run(60);ck(H(a2)=="formelregen-1"&&H(b)=="formelregen-2"&&H(c)=="formelregen-3"&&AL()=="4","schlechter Empfang ändert keine Nummern");
 b->ip=0;run(50);b->ip=htonl(0xC0A8B210);run(80);ck(H(b)=="formelregen-2"&&AL()=="4","WLAN kurz weg, neue Adresse");
 cur=c;ck(!c->set("böse")&&!c->set("-x")&&!c->set("a\"b")&&c->set(" Kueche "),"Namen werden geprüft");run(60);ck(H(c)=="kueche-1"&&AL("kueche")=="3"&&AL()=="4","eigener Name zählt für sich ab 1");
 for(B*x:bs)off(x);bs.clear();
 B*d[4];for(int i=0;i<4;i++){d[i]=mk(5+i);}for(int i=0;i<4;i++)power(d[i],40+i);run(200);std::set<std::string>s;for(B*x:d)s.insert(H(x));ck(s==std::set<std::string>{"formelregen-1","formelregen-2","formelregen-3","formelregen-4"}&&AL().size()==1,"vier gleichzeitig eingeschaltet: 1 bis 4, ein kurzer Name");
 for(B*x:bs)off(x);bs.clear();
 B*e=mk(9),*f=mk(10);e->nvs["n"]="1";f->nvs["n"]="1";power(e,50);power(f,51);run(200);ck(H(e)=="formelregen-1"&&H(f)=="formelregen-2"&&AL()=="9","gleiche Nummer gespeichert: das mit der größeren Adresse weicht aus");
 printf("%d Prüfungen, %d Fehler\n",cnt,bad);return bad?1:0;}
