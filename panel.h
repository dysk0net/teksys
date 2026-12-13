#pragma once
#include <windowsx.h>
#include <functional>
Clip readWave(const wchar_t*path){
 auto f=_wfopen(path,L"rb");if(!f)return {};
 unique_ptr<FILE,decltype(&fclose)> file(f,fclose);
 char tag[12];if(fread(tag,1,12,f)!=12||memcmp(tag,"RIFF",4)||memcmp(tag+8,"WAVE",4))return {};
 int fmt=0,n=0,bits=0,rate=0;
 for(int k=0;k<256&&fread(tag,1,8,f)==8;k++){
 unsigned len;memcpy(&len,tag+4,4);if(len>64000000)return {};
 long next=ftell(f)+len+(len&1);
 if(!memcmp(tag,"fmt ",4)&&len>=16){unsigned short a[8];if(fread(a,2,8,f)!=8)return {};
 fmt=a[0];n=a[1];bits=a[7];memcpy(&rate,a+2,4);}
 if(!memcmp(tag,"data",4)){
 if((n!=1&&n!=2)||rate<8000||rate>192000||!((fmt==1&&(bits==16||bits==24||bits==32))||(fmt==3&&bits==32)))return {};
 unsigned count=len/(n*(bits/8));if(count<2||count>4000000)return {};
 auto c=make_shared<Sample>();c->rate=rate;c->data.resize(count);
 for(auto&x:c->data)for(int ch=0;ch<n;ch++){int a=0;if(fread((char*)&a+4-bits/8,bits/8,1,f)!=1)return {};
 float y=a/2147483648.f;if(fmt==3)memcpy(&y,&a,4);if(!isfinite(y))return {};x+=clamp(y,-1.f,1.f)/n;}return c;}
 if(fseek(f,next,SEEK_SET))break;
 }return {};
}
constexpr int WIDTH=1200,HEIGHT=872;
using Col=COLORREF;
constexpr Col ink=RGB(13,17,21),slate=RGB(33,40,47),key=RGB(52,62,72),textcol=RGB(232,236,234),muted=RGB(173,187,197),orange=RGB(255,143,83),ice=RGB(91,224,203),gold=RGB(247,202,105);
struct Panel final:View{
 int vw=WIDTH,vh=HEIGHT;atomic<U>refs{1};Unit*u;HWND win=nullptr;HDC dc=nullptr;HFONT fonts[4];
 float undo[4][N][16]={};bool cleared[4][N]={};int selected=0,drag=-1,origin=0;float startVal=0;string hint;
 struct Area{RECT r;int param,action;};vector<Area>areas;
 Panel(Unit*t):u(t){u->retain();
 RECT desk{};if(SystemParametersInfoW(SPI_GETWORKAREA,0,&desk,0)){
 float scale=clamp(min((desk.right-desk.left-32)/float(WIDTH),(desk.bottom-desk.top-86)/float(HEIGHT)),.5f,1.f);
 vw=lround(WIDTH*scale);vh=lround(HEIGHT*scale);}int sz[]={12,14,18,26};for(int i=0;i<4;i++)fonts[i]=CreateFontA(-sz[i],0,0,0,i?650:500,0,0,0,0,0,0,ANTIALIASED_QUALITY,0,"Segoe UI");}
 ~Panel(){remove();for(auto h:fonts)DeleteObject(h);u->drop();}
 I query(ID a,void**o)override{if(!o)return E_POINTER;*o=nullptr;if(eq(a,unk)||eq(a,view)){*o=this;retain();return 0;}return E_NOINTERFACE;}
 U retain()override{return ++refs;}U drop()override{U n=--refs;if(!n)delete this;return n;}
 I platform(const char*s)override{return !s||strcmp(s,"HWND")?1:0;}
 I attach(void*parent,const char*s)override{
 if(platform(s)||!parent||win)return 1;
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=L"TekSys_Rack_0_4";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.style=CS_DBLCLKS;
 RegisterClassW(&wc);
 win=CreateWindowExW(0,wc.lpszClassName,L"TekSys",WS_VISIBLE|WS_CHILD,0,0,vw,vh,(HWND)parent,nullptr,instance,this);
 if(win)SetTimer(win,1,48,nullptr);return !win;}
 I remove()override{if(win){DestroyWindow(win);win=nullptr;}return 0;}
 I wheel(float)override{return 1;}I down(W,short,short)override{return 1;}I up(W,short,short)override{return 1;}
 I dimensions(RECT*r)override{if(!r)return 1;*r={0,0,vw,vh};return 0;}
 I resize(RECT*r)override{if(!r)return 1;vw=r->right-r->left;vh=r->bottom-r->top;if(win)MoveWindow(win,0,0,vw,vh,TRUE);return 0;}
 I focus(Flag)override{return 0;}I frame(Unknown*)override{return 0;}I sizable()override{return 0;}I constraint(RECT*r)override{if(!r)return 1;int w=clamp<int>(r->right-r->left,600,2400);r->right=r->left+w;r->bottom=r->top+MulDiv(w,HEIGHT,WIDTH);return 0;}
 void box(int x,int y,int w,int h,Col c){RECT r{x,y,x+w,y+h};SetDCBrushColor(dc,c);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));}
 void txt(int x,int y,int w,int h,string s,Col c=textcol,int f=0){
 RECT r{x,y,x+w,y+h};SelectObject(dc,fonts[f]);SetTextColor(dc,c);DrawTextA(dc,s.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}
 void hitbox(int x,int y,int w,int h,int p,int act=0){areas.push_back({{x,y,x+w,y+h},p,act});}
 void btn(int x,int y,int w,int h,string s,int p,Col c=key,int act=0){
 box(x,y,w,h,c);txt(x,y,w,h,s,c==key||c==ink?textcol:ink,0);hitbox(x,y,w,h,p,act);}
 void disk(int x,int y,int r,Col c){if(r==1){box(x-1,y-1,3,3,c);return;}SetDCBrushColor(dc,c);Ellipse(dc,x-r,y-r,x+r+1,y+r+1);}
 void knob(int x,int y,int p,string name="",Col c=ice,int r=15){
 auto a=u->get(p);double angle=2.35+4.72*a;
 disk(x,y+2,r+2,ink);
 for(int i=0;i<=30;i++){double t=2.35+i*4.72/30;disk(x+round((r+2)*cos(t)),y+round((r+2)*sin(t)),1,i<=30*a?c:key);}
 disk(x,y,r-1,RGB(69,79,89));disk(x,y+1,r-3,RGB(25,30,37));
 for(int j=4;j<r-1;j++)disk(x+round(j*cos(angle)),y+round(j*sin(angle)),1,textcol);
 txt(x-34,y+r+3,68,15,name.empty()?title(p):name,muted);
 hitbox(x-r-6,y-r-6,2*r+12,2*r+24,p);
 }
 void module(int x,int y,int w,string s,Col c=ice){
 box(x,y,w-3,245,slate);box(x,y,w-3,3,c);txt(x,y+5,w-3,22,s,c,1);}
 void choose(int x,int y,int w,int i,string s){
 btn(x,y,w,23,s,-1,u->get(12*i+10)?gold:selected==i?orange:key,100+i);}
 void load(int i){
 wchar_t file[1024]={};OPENFILENAMEW o{};o.lStructSize=sizeof(o);o.hwndOwner=win;o.lpstrFilter=L"WAV audio\0*.wav\0\0";
 o.lpstrFile=file;o.nMaxFile=1024;o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetOpenFileNameW(&o)){
 auto c=readWave(file);if(!c){MessageBoxW(win,L"Use mono or stereo WAV, 16/24/32-bit PCM or 32-bit float, up to 4 million frames.",L"Cannot load sample",MB_OK);return;}
 atomic_store(&u->samples[i],c);u->version++;selected=i;u->pad=selected;u->edit(i*12+11,0);}
 }
 #include "patchbay.h"
 void paint(){
 areas.clear();SetBkMode(dc,TRANSPARENT);SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
 box(0,0,WIDTH,HEIGHT,ink);
 for(int i=0;i<4;i++)box(16+8*i,15+abs(i-1)*4,5,27-abs(i-1)*8,i<2?orange:ice);
 txt(53,6,112,42,"TEKSYS",textcol,3);
 int b=pick(u->get(Bank),3),mode=pick(u->get(Mode),2);
 for(int i=0;i<3;i++)btn(267+i*60,13,56,29,label(Mode,i*.5),Mode,i==mode?ice:key,10+i);
 txt(458,11,102,32,to_string(mode?int(60+160*u->get(Tempo)+.5):u->bpm.load())+" BPM",textcol,2);hitbox(458,11,102,32,Tempo);
 txt(579,11,74,32,"PATTERN",muted);
 for(int i=0;i<4;i++)btn(658+39*i,13,34,29,string(1,'A'+i),Bank,i==b?orange:key,20+i);
 txt(833,11,244,32,hint.empty()?"Drag knobs  /  Double-click to reset":hint,ice,1);
 for(int i=0;i<16;i++)box(1085+6*i,20,4,15,u->peak*16>i?(i>13?orange:ice):key);

 int y=55;
 module(9,y,148,"SAMPLE PAIR",orange);
 for(int j=0;j<2;j++){
 int x=16+68*j,t=120+12*j;choose(x,y+31,60,10+j,j?"B":"A");
 btn(x,y+60,60,23,atomic_load(&u->samples[10+j])?"Replace":"Load WAV",-1,key,210+j);
 knob(x+30,y+110,t+2,"Tune");knob(x+30,y+160,t+11,"Start");knob(x+30,y+210,t+3,"Decay");}
 module(157,y,194,"BASSLINE",orange);
 int bass[]={194,Sub,Detune,196,Res,Env,Attack,195,198};
 const char*bl[]={"Tune","Sub","Detune","Cutoff","Res","Env","Attack","Decay","Drive"};
 for(int i=0;i<9;i++)knob(190+62*(i%3),y+51+54*(i/3),bass[i],bl[i],orange);
 choose(164,y+207,61,16,"Bass");btn(230,y+207,66,23,label(Wave,u->get(Wave)),Wave);btn(301,y+207,39,23,label(Filter,u->get(Filter)),Filter);
 bool kickWav=bool(atomic_load(&u->samples[0]));
 bool modern=!kickWav&&u->get(KickMode)>.24;
 auto duo=[&](int x,int w,string s,int i){
 module(x,y,w,s,orange);
 if(i||kickWav)choose(x+9,y+31,w-21,i,kickWav&&!i?"Hit WAV":"Hit");
 else{choose(x+6,y+31,40,0,"Hit");btn(x+50,y+31,61,23,label(KickMode,u->get(KickMode)),KickMode,key);}
 for(int j=0;j<6;j++)knob(x+w/4-1+j%2*w/2,y+84+j/2*63,!i&&modern&&j==5?KickAttack:i*12+(j==5?0:j+2),array<string,6>{!i&&modern?"Pitch":"Tune","Decay",!i&&modern?"Sweep":"Tone",i?"Snap":modern?"Depth":"Bend","Drive",!i&&modern?"Attack":"Level"}[j],orange);};
 duo(351,119,"KICK II",0);duo(470,119,"SNARE",1);
 module(589,y,159,"TOMS",orange);
 for(int i=0;i<3;i++){int x=595+51*i;choose(x,y+31,45,5+i,array<string,3>{"Low","Mid","High"}[i]);
 for(int j=0;j<3;j++)knob(x+22,y+84+63*j,(5+i)*12+(j==2?0:j+2),array<string,3>{"Tune","Decay","Level"}[j],orange);}
 module(748,y,71,"CLAP",orange);choose(754,y+31,56,2,"Hit");
 knob(782,y+84,26,"Tune",orange);knob(782,y+147,27,"Decay",orange);knob(782,y+210,29,"Spread",orange);
 for(int i=0;i<2;i++){
 int x=819+i*112;module(x,y,112,i?"CYMBALS":"HATS",orange);
 for(int j=0;j<2;j++){int t=(i?8:3)+j;choose(x+5+52*j,y+31,47,t,i?(j?"Ride":"Crash"):(j?"Open":"CH"));
 knob(x+28+52*j,y+84,12*t+2,"Tune",orange);knob(x+28+52*j,y+146,12*t+3,"Decay",orange);}
 int p=i?Kit:Loop;btn(x+8,y+197,93,30,(i?"":"Loop  ")+label(p,u->get(p)),p);}
 module(1043,y,151,"MODULATOR");
 for(int j=0;j<2;j++){int x=1049+j*71,t=j?LfoB:LfoA;
 btn(x,y+30,65,22,label(t+5,u->get(t+5)),t+5);
 for(int i=0;i<4;i++)knob(x+32,y+73+39*i,t+i,array<string,4>{"Rate","Shape","Phase","Depth"}[i],ice,11);
 btn(x,y+218,65,21,label(t+4,u->get(t+4)),t+4);}
 y=490;
 module(9,y,74,"OUT");knob(44,y+63,Master,"Master",gold,21);knob(44,y+133,Swing,"Swing",gold);knob(44,y+198,Gate,"Gate",gold);
 module(83,y,121,"STEREO");
 for(int i=0;i<4;i++)knob(113+i%2*58,y+64+i/2*71,Drums+i,array<string,4>{"Drums","Lite","FX A","FX B"}[i],ice,18);
 txt(83,y+181,117,20,"SOFT LIMIT",muted);box(95,y+208,94,8,ink);box(95,y+208,94*u->peak,8,ice);
 const char*shorts[]={"Kick","Snare","Clap","CH","OH","Low","Mid","High","Crash","Ride","A","B","Rim","Clave","Zap","Shaker","Bass"};
 for(int j=0;j<2;j++){
 int x=j?532:204;module(x,y,158,j?"MIXER LITE":"DRUM MIX");
 for(int i=0;i<(j?6:7);i++){int t=i+(j?7:0);knob(x+27+51*(i%3),y+54+i/3*52,t*12,shorts[t]);}
 knob(x+103,y+193,j?Lite:Compress,"Comp",gold,17);if(!j)knob(x+39,y+204,Release,"Release",gold,12);}
 module(362,y,170,"DUAL FX");
 for(int i=0;i<2;i++){
 int x=366+i*82,t=i?FxB:FxA,m=pick(u->get(t),7);btn(x,y+31,79,25,programs[m],t);
 knob(x+37,y+85,t+1,array<string,8>{"Time","Time","Time","Size","Size","Tone","Crush","Shift L"}[m]);
 knob(x+37,y+145,t+2,array<string,8>{"Feedback","Feedback","HP","Tone","Tone","Feedback","Time","Shift R"}[m]);
 knob(x+37,y+205,t+3,"Wet",gold);}
 module(690,y,128,"DUAL DRIVE");
 for(int i=0;i<2;i++){int x=696+i*61,t=i?DriveB:DriveA;txt(x,y+32,54,24,i?"B":"A",gold,1);
 knob(x+27,y+82,t,"Gain",gold);knob(x+27,y+149,t+1,"Drive",gold);btn(x,y+198,54,27,label(t+2,u->get(t+2)),t+2);}
 module(818,y,376,"SEQUENCER",gold);
 for(int i=0;i<16;i++){
 int x=828+i%4*43,z=y+34+i/4*39;choose(x,z,39,i,shorts[i]);
 int p=cell(b,selected,i),n=pick(u->get(p),steps(p));int px=1009+i%4*44;
 string s=selected==16&&n?label(p,u->get(p)):to_string(i+1);
 btn(px,z,40,33,s,p,n?(n>steps(p)/2?orange:ice):key,300+i);
 if(u->step==i)box(px,z+33,40,3,gold);}
 choose(828,y+186,82,16,"Bass CV");btn(915,y+186,81,23,cleared[b][selected]?"Restore":"Clear lane",-1,key,400);
 txt(1009,y+190,173,22,"Right-click for accent",muted);
 txt(823,y+214,362,25,selected==16?"Drag a lit pad vertically to set its pitch":"Click to audition   /   Right-click to mute",textcol);
 box(9,741,1182,94,slate);box(9,741,4,94,orange);
 txt(16,751,125,28,names[selected],orange,2);btn(27,789,101,28,"Audition",-1,key,100+selected);
 int t=selected*12;
 for(int i=0;i<9;i++){
 string s=labels[i];if(selected==0&&i==5)s=modern?"Depth":"Bend";if(selected==0&&modern&&i==4)s="Sweep";if(selected==0&&modern&&i==2)s="Pitch";if(selected==1&&i==5)s="Snap";if(selected==2&&i==5)s="Spread";if(selected==16&&i==4)s="Cutoff";if(selected==16&&i==5)s="Env time";
 if(selected<16&&atomic_load(&u->samples[selected])&&i==5)s="Attack";
 knob(184+i*91,780,t+i,s,i>=7?gold:ice,21);}
 txt(974,752,97,20,"ROUTE",muted);btn(974,779,97,33,label(t+9,u->get(t+9)),t+9);
 btn(1083,779,91,33,u->get(t+10)?"Muted":"Mute",t+10,u->get(t+10)?orange:key);
 if(selected<16){
 bool wav=bool(atomic_load(&u->samples[selected]));
 btn(12,841,136,25,wav?"Replace WAV":"Load voice WAV",-1,key,200+selected);
 if(wav){txt(155,842,130,24,"Start   "+label(t+11,u->get(t+11)),ice);hitbox(155,842,130,24,t+11);}
 }
 patchPaint();

 }
 void click(Area a,int y,bool right,bool twice){
 if(patchAction(a.action))return;
 int p=a.param,j=a.action;
 if(j>=100&&j<117){selected=j-100;if(right)u->edit(selected*12+10,!u->get(selected*12+10));else u->pad=selected;return;}
 if(j==400){
 int b=pick(u->get(Bank),3);bool empty=true;
 for(int i=0;i<16;i++)if(u->get(cell(b,selected,i)))empty=false;
 for(int i=0;i<16;i++){int index=cell(b,selected,i);if(!empty)undo[b][selected][i]=u->get(index);
 u->edit(index,empty?undo[b][selected][i]:0);}cleared[b][selected]=!empty;return;}
 if(j>=200&&j<216){
 if(right){atomic_store(&u->samples[j-200],Clip{});u->version++;}
 else load(j-200);return;}
 if(p<0)return;
 int m=steps(p);float v=u->get(p);
 if(j>=10&&j<=12)u->edit(Mode,(j-10)*.5);
 else if(j>=20&&j<=23)u->edit(Bank,(j-20)/3.f);
 else if(j>=300){cleared[pick(u->get(Bank),3)][selected]=false;
 if(selected==16){
 int n=pick(v,50);
 if(right){u->edit(p,(n>25?n-25:n?n+25:31)/50.f);return;}
 drag=p;origin=y;startVal=v;SetCapture(win);return;
 }else u->edit(p,right?(v==1?.5:1):(v?0:.5));}
 else if(twice&&!m)u->edit(p,defaults.p[p]);
 else if(m)u->edit(p,((pick(v,m)+(right?m:1))%(m+1))/float(m));
 else{drag=p;origin=y;startVal=v;SetCapture(win);}
 hint=title(p)+"   "+label(p,u->get(p));
 }
 bool moved=false;
 static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM a,LPARAM b){
 auto z=(Panel*)GetWindowLongPtrW(w,GWLP_USERDATA);
 if(msg==WM_NCCREATE){z=(Panel*)((CREATESTRUCTW*)b)->lpCreateParams;SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)z);z->win=w;}
 if(!z)return DefWindowProcW(w,msg,a,b);
 int x=GET_X_LPARAM(b),y=GET_Y_LPARAM(b);
 if(msg>=WM_MOUSEFIRST&&msg<=WM_MOUSELAST){
 RECT rc{};GetClientRect(w,&rc);if(rc.right&&rc.bottom){x=MulDiv(x,WIDTH,rc.right);y=MulDiv(y,HEIGHT,rc.bottom);}
 }
 if(z->drag<0&&z->patchMouse(msg,x,y))return 0;
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_TIMER:{
 static thread_local unsigned int redraw=0;
 if(z->u->step>=0||z->u->peak>.0001f||++redraw%5==0)InvalidateRect(w,nullptr,FALSE);return 0;}
 case WM_PRINTCLIENT:case WM_PAINT:{PAINTSTRUCT ps{};auto h=msg==WM_PAINT?BeginPaint(w,&ps):(HDC)a;auto d=CreateCompatibleDC(h);auto bmp=CreateCompatibleBitmap(h,WIDTH,HEIGHT);auto old=SelectObject(d,bmp);
 z->dc=d;z->paint();if(z->vw==WIDTH&&z->vh==HEIGHT)BitBlt(h,0,0,WIDTH,HEIGHT,d,0,0,SRCCOPY);
 else{SetStretchBltMode(h,HALFTONE);SetBrushOrgEx(h,0,0,nullptr);StretchBlt(h,0,0,z->vw,z->vh,d,0,0,WIDTH,HEIGHT,SRCCOPY);}SelectObject(d,old);DeleteObject(bmp);DeleteDC(d);if(msg==WM_PAINT)EndPaint(w,&ps);return 0;}
 case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:{
 z->moved=false;
 for(auto i=z->areas.rbegin();i!=z->areas.rend();i++)if(PtInRect(&i->r,{x,y})){z->click(*i,y,msg==WM_RBUTTONDOWN,msg==WM_LBUTTONDBLCLK);break;}
 InvalidateRect(w,nullptr,FALSE);return 0;}
 case WM_MOUSEMOVE:if(z->drag>=0){
 int p=z->drag,dy=z->origin-y;
 float val=z->startVal+dy/(a&MK_SHIFT?900.f:155.f);
 if(p>=GRID&&p<CABLE){if(abs(dy)<4&&!z->moved)return 0;z->moved=true;int n=pick(z->startVal,50);val=(clamp((n?(n-1)%25+1:6)+dy/6,1,25)+(n>25?25:0))/50.f;}
 z->u->edit(p,val);z->hint=title(p)+"   "+label(p,z->u->get(p));InvalidateRect(w,nullptr,FALSE);}return 0;
 case WM_LBUTTONUP:if(z->drag>=0){if(z->drag>=GRID&&z->drag<CABLE&&!z->moved)z->u->edit(z->drag,z->startVal?0:.12);z->drag=-1;ReleaseCapture();}return 0;
 case WM_CAPTURECHANGED:z->pressed=-1;z->drag=-1;return 0;
 case WM_NCDESTROY:z->win=nullptr;SetWindowLongPtrW(w,GWLP_USERDATA,0);break;}
 return DefWindowProcW(w,msg,a,b);
 }
};
View* Unit::create(const char*s){return s&&!strcmp(s,"editor")?new Panel(this):nullptr;}
