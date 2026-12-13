#include "abi.h"
#include "engine.h"
#include <cassert>
using namespace vst;
struct Memory:Stream{
 vector<char>b;int pos=0;I query(ID,void**)override{return E_NOINTERFACE;}U retain()override{return 1;}U drop()override{return 1;}
 I read(void*p,int n,int*a)override{if(pos+n>int(b.size()))return 1;memcpy(p,b.data()+pos,n);pos+=n;*a=n;return 0;}
 I write(void*p,int n,int*a)override{b.insert(b.end(),(char*)p,(char*)p+n);*a=n;return 0;}
};
struct Notes:Events{
 I query(ID,void**)override{return E_NOINTERFACE;}U retain()override{return 1;}U drop()override{return 1;}
 I count()override{return 1;}I get(I,Event&e)override{e={};e.offset=71;e.pitch=36;e.velocity=.88f;return 0;}
};
int main(){
 auto lib=LoadLibraryW(L".\\TekSys.vst3");assert(lib);
 assert(((bool(*)())GetProcAddress(lib,"InitDll"))());
 auto f=((Factory*(*)())GetProcAddress(lib,"GetPluginFactory"))();assert(f&&f->count()==1);
 Class2 c{};assert(!f->describe2(0,&c));printf("%s %s %s\n",c.item.name,c.sub,c.version);
 Component*u=nullptr;assert(!f->make(&c.item.uid,&component,(void**)&u));assert(!u->init(nullptr));
 Processor*p=nullptr;Editor*g=nullptr;assert(!u->query(&processor,(void**)&p));assert(!u->query(&editor,(void**)&g));
 Bus b{};assert(!u->info(0,1,0,b)&&b.n==2);assert(!u->info(1,0,0,b)&&b.n==16);
 assert(g->get(KickMode)==1);
 Memory state;assert(!u->save(&state));g->set(0,0);assert(!u->restore(&state)&&g->get(0)>.8);
 Param par{};for(int i=0;i<g->sizeParams();i++)assert(!g->describe(i,par)&&par.key==unsigned(i));
 Setup s{0,0,512,48000};assert(!p->setup(s));u->active(1);p->start(1);
 float l[512]={},r[512]={};float*channels[]={l,r};Buffer out{2,0,{channels}};Data d{};d.no=1;d.out=&out;d.n=512;
 Notes notes;d.midi=&notes;assert(!p->process(d));for(int i=0;i<71;i++)assert(!l[i]);assert(abs(l[130])>.0001);
 d.midi=nullptr;Time tm{};tm.tempo=128;tm.flags=2|512|1024;d.time=&tm;
 double pow=0;for(int j=0;j<375;j++){tm.beat=j*512.*128/(48000*60);assert(!p->process(d));for(float x:l){assert(isfinite(x)&&abs(x)<=1);pow+=x*x;}}
 printf("Host tempo test RMS %.3f\n",sqrt(pow/192000));assert(pow>500);
 p->start(0);u->active(0);
 auto view=g->create("editor");assert(view);RECT rect;view->dimensions(&rect);rect={0,0,1200,872};view->resize(&rect);
 auto h=CreateWindowW(L"STATIC",L"Test",WS_POPUP,0,0,rect.right,rect.bottom,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
 assert(h&&!view->attach(h,"HWND"));auto child=GetWindow(h,GW_CHILD);assert(child);
 auto dc=CreateCompatibleDC(nullptr);BITMAPINFO bi{};auto&a=bi.bmiHeader;a.biSize=40;a.biWidth=rect.right;a.biHeight=rect.bottom;a.biPlanes=1;a.biBitCount=32;void*bits=nullptr;
 auto bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);auto old=SelectObject(dc,bitmap);
 SendMessage(child,WM_PRINTCLIENT,(WPARAM)dc,0);GdiFlush();
 auto file=fopen("panel.bmp","wb");BITMAPFILEHEADER bh{0x4d42,DWORD(54+rect.right*rect.bottom*4),0,0,54};
 fwrite(&bh,1,14,file);fwrite(&a,1,40,file);fwrite(bits,1,bh.bfSize-54,file);fclose(file);
 auto click=[&](int x,int y){SendMessage(child,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));SendMessage(child,WM_LBUTTONUP,0,MAKELPARAM(x,y));};
 assert(g->get(GRID)==1);click(1024,536);assert(g->get(GRID)==0);click(337,25);assert(g->get(Mode)==.5);
 auto draw=[&](){SendMessage(child,WM_PRINTCLIENT,(WPARAM)dc,0);GdiFlush();};
 auto wire=[&](int d){return decodeWire(d,g->get(CABLE+d));};
 draw();
 // Drag kick audio to Drive A. Attempt to connect a trigger to FX A.
 SendMessage(child,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(420,368));
 SendMessage(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(709,430));
 SendMessage(child,WM_LBUTTONUP,0,MAKELPARAM(709,430));
 assert(wire(AUDIO)==SOUND);
 click(833,431);click(386,431);assert(wire(AUDIO+2)==-1);
 click(18,320);SendMessage(child,WM_RBUTTONDOWN,0,MAKELPARAM(709,430));assert(wire(AUDIO)==-1);
 click(345,851);draw();
 assert(wire(AUDIO)==SOUND&&wire(AUDIO+2)==SOUND+N&&wire(TONE+16)==MODOUT&&wire(5)==1);
 file=fopen("patch.bmp","wb");fwrite(&bh,1,14,file);fwrite(&a,1,40,file);fwrite(bits,1,bh.bfSize-54,file);fclose(file);
 assert(g->get(INSERT)==0);click(709,430);draw();click(1000,851);assert(g->get(INSERT)==1);
 // Manipulate drive gain and sequence with four cords still in place.
 double gain=g->get(DriveA);
 SendMessage(child,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(723,572));
 SendMessage(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(723,550));
 SendMessage(child,WM_LBUTTONUP,0,MAKELPARAM(723,550));
 assert(g->get(DriveA)>gain);click(1024,536);assert(g->get(GRID)==.5&&wire(AUDIO)==SOUND);
 // Returning a normal hit to accent is a separate gesture.
 SendMessage(child,WM_RBUTTONDOWN,0,MAKELPARAM(1024,536));assert(g->get(GRID)==1);
 Memory cords;assert(!u->save(&cords));
 SendMessage(child,WM_RBUTTONDOWN,0,MAKELPARAM(709,430));assert(wire(AUDIO)==-1);
 assert(g->get(INSERT)==0);assert(!u->restore(&cords));assert(wire(AUDIO)==SOUND&&g->get(INSERT)==1);
 // Simulate a v0.1 project by removing the new parameter block.
 state.pos=0;state.b[0]=1;state.b.erase(state.b.begin()+4+4*CABLE,state.b.begin()+4+4*COUNT);
 assert(!u->restore(&state)&&g->get(KickMode)==0);for(int i=0;i<INPUTS;i++)assert(wire(i)==-1);
 assert(g->get(GRID)==1);
 draw();
 click(428,96);assert(g->get(KickMode)==.5);draw();
 click(428,96);assert(g->get(KickMode)==1);draw();
 auto oldAttack=g->get(KickAttack);
 SendMessage(child,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(439,265));
 SendMessage(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(439,248));
 SendMessage(child,WM_LBUTTONUP,0,MAKELPARAM(439,248));assert(g->get(KickAttack)>oldAttack);
 RECT small={0,0,900,654};assert(!view->constraint(&small)&&small.bottom==654);
 assert(!view->resize(&small));draw();click(315,276);click(532,323);assert(wire(AUDIO)==SOUND);
 click(768,402);assert(g->get(GRID)==0);
 puts("Single-screen controls and 75 percent scale passed");
 puts("Patch drag, type rejection, removal, example, recall and legacy state passed");
 SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
 view->remove();view->drop();DestroyWindow(h);
 g->drop();p->drop();u->end();u->drop();f->drop();((bool(*)())GetProcAddress(lib,"ExitDll"))();FreeLibrary(lib);
 puts("Factory, audio, MIDI, state, editor and step edits passed");
}
