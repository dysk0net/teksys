#pragma once
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <cstdint>
#include <cstring>
namespace vst {
using I=int32_t;using U=uint32_t;using D=double;using W=wchar_t;using ID=const void*;using Flag=unsigned char;using A=uint64_t;
constexpr GUID id(U a,U b,U c,U d){return {a,WORD(b>>16),WORD(b),{BYTE(c>>24),BYTE(c>>16),BYTE(c>>8),BYTE(c),BYTE(d>>24),BYTE(d>>16),BYTE(d>>8),BYTE(d)}};}
constexpr auto unk=id(0,0,0xc0000000,0x46),base=id(0x22888DDB,0x156E45AE,0x8358B348,0x08190625),
 component=id(0xE831FF31,0xF2D54301,0x928EBBEE,0x25697802),processor=id(0x42043F99,0xB7DA453C,0xA569E79D,0x9AAEC33D),
 editor=id(0xDCD7BBE3,0x7742448D,0xA874AACC,0x979C759E),view=id(0x5BC32507,0xD06049EA,0xA6151B52,0x2B755B29),
 fac=id(0x7A4D811C,0x52114A1F,0xAED9D2EE,0x0B43BF9F),fac2=id(0x0007B650,0xF24B4C0B,0xA464EDB9,0xF00B2ABB),
 context=id(0x2A654303,0xEF764E3D,0x95B5FE83,0x730EF6D0),cid=id(0xCB99AE30,0xCA54409D,0xB5951E99,0x55AD204F);
inline bool eq(ID x,const GUID&y){return x&&!memcmp(x,&y,16);}
struct Unknown{virtual I query(ID,void**)=0;virtual U retain()=0;virtual U drop()=0;};
struct Stream:Unknown{virtual I read(void*,I,I*)=0;virtual I write(void*,I,I*)=0;};
struct Base:Unknown{virtual I init(Unknown*)=0;virtual I end()=0;};
struct Bus{I type,dir,n;W name[128];I kind;U flags;};
struct Component:Base{
 virtual I controller(void*)=0;virtual I io(I)=0;virtual I buses(I,I)=0;virtual I info(I,I,I,Bus&)=0;
 virtual I route(void*,void*)=0;virtual I activate(I,I,I,Flag)=0;virtual I active(Flag)=0;
 virtual I restore(Stream*)=0;virtual I save(Stream*)=0;
};
struct Setup{I mode,format,block;D rate;};
struct Buffer{I n;A silent;union{float**f;double**d;};};
struct Event{I bus,offset;D ppq;unsigned short flags,type;alignas(8) short channel;short pitch;float tune,velocity;I length,note;char pad[128];};
struct Events:Unknown{virtual I count()=0;virtual I get(I,Event&)=0;};
struct Queue:Unknown{virtual U key()=0;virtual I count()=0;virtual I point(I,I&,D&)=0;};
struct Changes:Unknown{virtual I count()=0;virtual Queue* get(I)=0;};
struct Time{U flags;D rate;int64_t samples,system,continuous;D beat,bar,start,finish,tempo;};
struct Data{I mode,format,n,ni,no;Buffer *in,*out;Changes *params,*output;Events *midi,*send;Time*time;};
struct Processor:Unknown{
 virtual I arrange(A*,I,A*,I)=0;virtual I layout(I,I,A&)=0;virtual I supports(I)=0;virtual U latency()=0;
 virtual I setup(Setup&)=0;virtual I start(Flag)=0;virtual I process(Data&)=0;virtual U tail()=0;
};
struct Context:Unknown{virtual U request()=0;};
struct Handler:Unknown{virtual I begin(U)=0;virtual I change(U,D)=0;virtual I finish(U)=0;virtual I restart(I)=0;};
struct Param{U key;W title[128],abbr[128],unit[128];I steps;D def;I group,flags;};
struct View:Unknown{
 virtual I platform(const char*)=0;virtual I attach(void*,const char*)=0;virtual I remove()=0;virtual I wheel(float)=0;
 virtual I down(W,short,short)=0;virtual I up(W,short,short)=0;virtual I dimensions(RECT*)=0;virtual I resize(RECT*)=0;
 virtual I focus(Flag)=0;virtual I frame(Unknown*)=0;virtual I sizable()=0;virtual I constraint(RECT*)=0;
};
struct Editor:Base{
 virtual I sync(Stream*)=0;virtual I readUI(Stream*)=0;virtual I writeUI(Stream*)=0;virtual I sizeParams()=0;
 virtual I describe(I,Param&)=0;virtual I format(U,D,W*)=0;virtual I parse(U,W*,D&)=0;
 virtual D plain(U,D)=0;virtual D norm(U,D)=0;virtual D get(U)=0;virtual I set(U,D)=0;
 virtual I handler(Handler*)=0;virtual View* create(const char*)=0;
};
struct Company{char name[64],url[256],email[128];I flags;};
struct Class{GUID uid;I cardinality;char category[32],name[64];};
struct Class2{Class item;U flags;char sub[128],vendor[64],version[64],sdk[64];};
struct Factory:Unknown{virtual I company(Company*)=0;virtual I count()=0;virtual I describe(I,Class*)=0;virtual I make(ID,ID,void**)=0;virtual I describe2(I,Class2*)=0;};
static_assert(sizeof(W)==2&&sizeof(Bus)==276&&sizeof(Param)==792&&offsetof(Data,time)==72&&offsetof(Event,velocity)==32&&offsetof(Time,tempo)==72);
}
