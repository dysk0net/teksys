#include "abi.h"
#include "engine.h"
#include <string>
#include <xmmintrin.h>
using namespace vst;
static HINSTANCE instance;
static const Patch defaults;
static string label(int i,float x){
 char b[64];int m=steps(i),k=pick(x,m);
 if(i==KickMode)return array<string,3>{"Classic","Punch","Hard"}[k];
 if(i==Mode)return array<string,3>{"HOST","RUN","MIDI"}[k];
 if(i==Bank)return string(1,'A'+k);
 if(i==FxA||i==FxB)return programs[k];
 if(i==Wave)return array<string,3>{"Saw","Square","Triangle"}[k];
 if(i==Filter)return k?"BP":"LP";
 if(i==DriveA+2||i==DriveB+2)return array<string,3>{"Soft","Hard","Fold"}[k];
 if(i==LfoA+4||i==LfoB+4)return targets[k];
 if(i==LfoA+5||i==LfoB+5)return k?"Sync":"Free";
 if(i<B&&i%12==9)return array<string,3>{"Clean","Drive A","Drive B"}[k];
 if(i>=INSERT)return k?"Insert":"Parallel";
 if(i>=AMOUNT){sprintf(b,"%+.0f%%",200*x-100);return b;}
 if(i>=CABLE)return k?"Source "+to_string(decodeWire(i-CABLE,x)+1):"Normal";
 if(i>=GRID&&m==50){
 if(!k)return "-";
 const char*n[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 int pitch=24+(k-1)%25;sprintf(b,"%s%d%s",n[pitch%12],pitch/12-1,k>25?"+":"");return b;}
 if(i>=GRID)return array<string,3>{"Off","Hit","Accent"}[k];
 if(i==Tempo)sprintf(b,"%d BPM",int(60+160*x+.5));
 else if(i==Kit)sprintf(b,"Set %d",k+1);
 else if(m==1)return k?"On":"Off";
 else if(i<B&&i%12==2)sprintf(b,"%+.1f st",24*x-12);
 else sprintf(b,"%.0f%%",100*x);
 return b;
}
string title(int i){
 if(i>=INSERT)return "Audio insert "+to_string(i-INSERT+1);
 if(i>=AMOUNT)return "Cable depth "+to_string(i-AMOUNT+1);
 if(i>=CABLE)return "Patch input "+to_string(i-CABLE+1);
 if(i==4)return "Kick sweep time";
 if(i==5)return "Kick sweep depth";
 if(i<B)return string(names[i/12])+" "+labels[i%12];
 if(i<GRID)return i-B<int(size(globals))?globals[i-B]:"Reserved";
 return string(1,char('A'+(i-GRID)/(N*16)))+" "+names[(i-GRID)/16%N]+" "+to_string(i%16+1);
}
struct Unit final:Component,Processor,Editor,Context {
 atomic<U> refs{1};Handler*h=nullptr;Engine e;atomic<float> values[COUNT];atomic<int> pad{-1},step{-1},bpm{132};
 atomic<float> peak{0};Clip samples[16];atomic<int> version{0};int seen=0;
 Unit(){for(int i=0;i<COUNT;i++)values[i]=defaults.p[i];e.setup(48000);}
 ~Unit(){handler(nullptr);}
 I query(ID id,void**o)override{
 if(!o)return E_POINTER;
 *o=nullptr;
 if(eq(id,unk)||eq(id,component)||eq(id,base))*o=(Component*)this;
 else if(eq(id,processor))*o=(Processor*)this;
 else if(eq(id,editor))*o=(Editor*)this;
 else if(eq(id,context))*o=(Context*)this;
 if(!*o)return E_NOINTERFACE;retain();return 0;}
 U retain()override{return ++refs;}U drop()override{auto k=--refs;if(!k)delete this;return k;}
 I init(Unknown*)override{return 0;}I end()override{return handler(nullptr);}
 I controller(void*)override{return 1;}I io(I)override{return 0;}
 I buses(I t,I d)override{return (t==0&&d==1)||(t==1&&d==0);}
 I info(I t,I d,I j,Bus&b)override{if(j||!buses(t,d))return E_INVALIDARG;b={t,d,t?16:2,{},0,1};wcscpy(b.name,t?L"Triggers":L"Stereo");return 0;}
 I route(void*,void*)override{return E_NOTIMPL;}
 I activate(I t,I d,I j,Flag)override{return j||!buses(t,d)?E_INVALIDARG:0;}
 I active(Flag on)override{if(on)e.setup(e.sr);return 0;}
 I restore(Stream*s)override{
 if(!s)return 1;
 auto rd=[&](void*x,int n){I a=0;return !s->read(x,n,&a)&&a==n;};
 U magic=0;Patch q;Clip fresh[16];
 if(!rd(&magic,4)||(magic!=0x544b5301&&magic!=0x544b5302&&magic!=0x544b5303)||!rd(q.p,magic==0x544b5301?CABLE*sizeof(float):sizeof(q.p)))return 1;
 if(magic!=0x544b5303){q.p[KickMode]=0;q.p[KickAttack]=.73f;}
 for(float x:q.p)if(!isfinite(x)||x<0||x>1)return 1;
 for(auto&c:fresh){int rate=0,n=0;if(!rd(&rate,4)||!rd(&n,4)||n<0||n>4000000)return 1;
 if(n){if(rate<8000||rate>192000)return 1;c=make_shared<Sample>();c->rate=rate;c->data.resize(n);if(!rd(c->data.data(),n*4))return 1;
 for(float x:c->data)if(!isfinite(x)||abs(x)>1)return 1;}}
 for(int i=0;i<COUNT;i++)values[i]=q.p[i];
 for(int i=0;i<16;i++)atomic_store(&samples[i],fresh[i]);version++;return 0;}
 I save(Stream*s)override{
 if(!s)return 1;auto wr=[&](void*x,int n){I a=0;return !s->write(x,n,&a)&&a==n;};
 U magic=0x544b5303;Patch q;for(int i=0;i<COUNT;i++)q.p[i]=values[i];
 if(!wr(&magic,4)||!wr(q.p,sizeof(q.p)))return 1;
 for(auto&c:samples){auto a=atomic_load(&c);int rate=a?a->rate:0,n=a?int(a->data.size()):0;
 if(!wr(&rate,4)||!wr(&n,4)||(n&&!wr(a->data.data(),n*4)))return 1;}return 0;}
 I arrange(A*,I ni,A*out,I no)override{return ni==0&&no==1&&out&&*out==3?0:1;}
 I layout(I dir,I n,A&v)override{if(dir!=1||n)return 1;v=3;return 0;}
 I supports(I f)override{return f!=0&&f!=1;}U latency()override{return 0;}
 I setup(Setup&s)override{if(!(s.rate>=8000&&s.rate<=384000)||supports(s.format))return 1;e.setup(s.rate);return 0;}
 I start(Flag on)override{if(!on){step=-1;e.prev=-999;e.beat=0;peak=0;}return 0;}
 U request()override{return 4|64|1024;}
 I process(Data&d)override{
 if(d.params)for(int k=0;k<d.params->count();k++){auto q=d.params->get(k);I off;D x;if(q&&q->count()>0&&!q->point(q->count()-1,off,x))set(q->key(),x);}
 if(!d.no||!d.out||d.n<=0||d.out->n<2||!d.out->f)return 0;
 auto csr=_mm_getcsr();_mm_setcsr(csr|0x8040);
 int ver=version.load();if(seen!=ver){for(int i=0;i<16;i++)e.clips[i]=atomic_load(&samples[i]);seen=ver;}
 for(int i=0;i<COUNT;i++)e.p[i]=values[i].load(memory_order_relaxed);
 e.configure();
 int mode=pick(e.p[Mode],2);auto tm=d.time;bool run=mode==1||(!mode&&tm&&(tm->flags&2));
 e.tempo=round(60+160*e.p[Tempo]);
 if(!mode&&tm){
 if((tm->flags&1024)&&tm->tempo>0&&tm->tempo<2000)e.tempo=tm->tempo;
 if(run)e.beat=(tm->flags&512)&&isfinite(tm->beat)?tm->beat:tm->samples*e.tempo/(60*e.sr);}
 bpm=int(e.tempo+.5);
 int j=pad.exchange(-1);if(j>=0&&j<N)e.hit(j,1,29,.25);
 int k=0,n=d.midi?d.midi->count():0;Event ev{};bool more=n>0&&!d.midi->get(0,ev);
 float pk=0;
 for(int i=0;i<d.n;i++){
 while(more&&ev.offset<=i){
 int a=ev.pitch;
 if(ev.type==0&&ev.velocity>0&&a>=0&&a<=127){
 if(a>=36&&a<52)e.hit(a-36,clip(ev.velocity));
 else e.hit(16,clip(ev.velocity),a>=52?a-24:a,5);}
 else if(ev.type==1&&e.v[16].note==(a>=52?a-24:a)&&(a<36||a>=52))e.v[16].gate=e.v[16].age;
 more=++k<n&&!d.midi->get(k,ev);}
 float l,r;e.frame(l,r,run);pk=max(pk,max(abs(l),abs(r)));
 if(d.format){d.out->d[0][i]=l;d.out->d[1][i]=r;}else{d.out->f[0][i]=l;d.out->f[1][i]=r;}
 }
 d.out->silent=pk==0?3:0;step=e.playing;peak=max(pk,peak.load()*.94f);_mm_setcsr(csr);return 0;}
 U tail()override{return U(e.sr*10);}
 I sync(Stream*)override{return 0;}I readUI(Stream*)override{return 1;}I writeUI(Stream*)override{return 1;}
 I sizeParams()override{return COUNT;}
 I describe(I i,Param&a)override{
 if(i<0||i>=COUNT)return 1;a={};a.key=i;auto s=title(i);mbstowcs(a.title,s.c_str(),127);wcscpy(a.abbr,a.title);
 a.steps=steps(i);a.def=defaults.p[i];a.flags=i>=GRID||i>KickAttack?16:1;return 0;}
 I format(U i,D x,W*b)override{if(i>=COUNT||!b||!isfinite(x))return 1;mbstowcs(b,label(i,clip(x)).c_str(),127);return 0;}
 I parse(U i,W*b,D&x)override{if(i>=COUNT||!b)return 1;W*end;auto z=wcstod(b,&end);if(end==b||!isfinite(z))return 1;x=norm(i,z);return 0;}
 D plain(U i,D x)override{return i==Tempo?60+x*160:i<B&&i%12==2?24*x-12:x*(steps(i)?steps(i):100);}
 D norm(U i,D x)override{return clip(i==Tempo?(x-60)/160:i<B&&i%12==2?(x+12)/24:x/(steps(i)?steps(i):100));}
 D get(U i)override{return i<COUNT?values[i].load():0;}
 I set(U i,D x)override{if(i>=COUNT||!isfinite(x))return 1;int m=steps(i);values[i]=m?round(clip(x)*m)/m:clip(x);return 0;}
 void edit(int i,float x){set(i,x);if(h){h->begin(i);h->change(i,get(i));h->finish(i);}}
 I handler(Handler*a)override{if(a)a->retain();if(h)h->drop();h=a;return 0;}
 View* create(const char*)override;
};
#include "panel.h"
struct Catalog final:Factory {
 atomic<U>refs{1};
 I query(ID a,void**o)override{if(!o)return E_POINTER;*o=nullptr;if(eq(a,unk)||eq(a,fac)||eq(a,fac2)){*o=this;retain();return 0;}return E_NOINTERFACE;}
 U retain()override{return ++refs;}U drop()override{return --refs;}
 I company(Company*c)override{if(!c)return 1;*c={"byte","https://github.com/dysk0net/teksys","",0};return 0;}
 I count()override{return 1;}
 I describe(I i,Class*c)override{if(i||!c)return 1;*c={cid,0x7fffffff,"Audio Module Class","TekSys"};return 0;}
 I describe2(I i,Class2*c)override{if(!c||describe(i,&c->item))return 1;c->flags=0;strcpy(c->sub,"Instrument|Drum|Synth");strcpy(c->vendor,"byte");strcpy(c->version,"0.4.0");strcpy(c->sdk,"VST 3.7");return 0;}
 I make(ID c,ID a,void**o)override{if(!o)return E_POINTER;*o=nullptr;if(!eq(c,cid))return E_NOINTERFACE;auto u=new Unit;auto r=u->query(a,o);u->drop();return r;}
};
static Catalog catalog;
extern "C" __declspec(dllexport) Factory* GetPluginFactory(){catalog.retain();return &catalog;}
extern "C" __declspec(dllexport) bool InitDll(){return true;}
extern "C" __declspec(dllexport) bool ExitDll(){return true;}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH)instance=h;return TRUE;}
