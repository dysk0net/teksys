#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
using namespace std;
constexpr int N=17, B=204, GRID=256, CABLE=GRID+4*N*16;
// Each inlet stores one source and an independent bipolar attenuator.
// Signal paths are feed-forward. Drive returns can feed the mixer or FX.
constexpr int PITCH=34,DECAY=51,TONE=68,PROCESS=85,AUDIO=89,INPUTS=95,
              AMOUNT=CABLE+INPUTS,INSERT=AMOUNT+INPUTS,COUNT=INSERT+19;
constexpr int MODOUT=29,SOUND=37,OUTPUTS=56;
int firstSource(int d){return d<PITCH?0:d<AUDIO?MODOUT:SOUND;}
int sourceCount(int d){return d<PITCH?MODOUT:d<AUDIO?8:d<AUDIO+2?17:19;}
float connection(int d,int src){return float(src-firstSource(d)+1)/sourceCount(d);}
int decodeWire(int d,float value){
 int n=int(value*sourceCount(d)+.5f);
 return n>0&&n<=sourceCount(d)?firstSource(d)+n-1:-1;
}
enum { Master=B,Swing,Tempo,Mode,Bank,Compress,Lite,Drums,Light,ReturnA,ReturnB,Release,
       DriveA,DriveB=DriveA+3,FxA=DriveB+3,FxB=FxA+4,LfoA=FxB+4,LfoB=LfoA+6,Sub=LfoB+6,Detune,Res,Env,Wave,Loop,Kit,Gate,Filter,Attack,KickMode,KickAttack };
static_assert(KickMode==252 && KickAttack<GRID);
const char* names[N]={"Kick","Snare","Clap","Closed hat","Open hat","Low tom","Mid tom","High tom","Crash","Ride","Sample A","Sample B","Rim","Clave","Zap","Shaker","Bassline"};
const char* labels[]={"Level","Pan","Tune","Decay","Tone","Shape","Drive","Send A","Send B","Route","Mute","Start"};
const char* globals[]={"Master","Swing","Tempo","Clock","Pattern","Comp 7","Comp 6","Drum mix","Lite mix","FX A out","FX B out","Release",
"Gain A","Drive A","Mode A","Gain B","Drive B","Mode B","FX A","Param A1","Param A2","Wet A","FX B","Param B1","Param B2","Wet B",
"Rate 1","Shape 1","Phase 1","Depth 1","Target 1","Sync 1","Rate 2","Shape 2","Phase 2","Depth 2","Target 2","Sync 2",
"Sub","Detune","Resonance","VCF env","Wave","Hat loop","Metal set","Gate","Filter","Attack","Kick model","Kick attack"};
const char* programs[]={"Mono delay","Stereo echo","HP delay","Big reverb","Sat reverb","Stalker","Ripper","Dual pitch"};
const char* targets[]={"Cutoff","Bass pitch","Hat tone","Kick pitch","Drive A","Drive B","FX A time","FX B time","Pan A","Pan B","Snare tune","Tom tune"};
int pick(float x,int m){return int(x*m+.5f);}
int steps(int i){
 if(i>=INSERT)return 1;
 if(i>=AMOUNT)return 0;
 if(i>=CABLE)return sourceCount(i-CABLE);
 if(i>=GRID)return (i-GRID)/16%N==16?50:2;
 if(i<B)return i%12==9?2:i%12==10?1:0;
 switch(i){case KickMode:case Mode:case DriveA+2:case DriveB+2:case Wave:return 2;
 case Bank:return 3;case FxA:case FxB:return 7;case LfoA+4:case LfoB+4:return 11;
 case Loop:case Filter:case LfoA+5:case LfoB+5:return 1;case Kit:return 9;default:return 0;}
}
int cell(int b,int i,int s){return GRID+(b*N+i)*16+s;}
struct Patch {
 float p[COUNT]={};
 Patch(){
 fill(p+AMOUNT,p+INSERT,.85f);
 float levels[]={.86,.58,.42,.36,.36,.57,.51,.48,.34,.32,.42,.41,.42,.37,.44,.33,.61};
 for(int i=0;i<N;i++){
 float q[]={levels[i],.5f,.5f,.48f,.52f,.48f,.12f,0,0,0,0,0};
 copy(q,q+12,p+i*12);auto v=p+i*12;
 if(i>1&&i<16)v[1]+=(i%2?1:-1)*.12;
 if(i>0&&i<16)v[8]=i==2?.37:.12;
 if(i==10||i==12||i==14||i==16)v[7]=.26;
 }
 p[KickMode]=1;p[KickAttack]=.73;p[6]=.32;p[16*12+4]=.32;p[16*12+6]=.29;
 float g[]={.72,.08,.46,0,0,.36,.26,.84,.78,.55,.58,.45,
 .36,.5,0,.31,.48,.5,1.f/7,.35,.49,1,3.f/7,.62,.64,1,
 .38,.1,.25,.24,0,1,.5,.32,.5,.15,2.f/11,1,.34,.22,.43,.55,0,0,0,.62,0,.015};
 copy(g,g+size(g),p+B);
 const unsigned patterns[4][16]={
 {0x1111,0x1010,0x1010,0xaaaa,0x4444,0x8000,0x0400,0,1,0,0x0080,0,0x0208,0,0,0x2222},
 {0x5111,0x1010,0x1000,0xbabb,0x4044,0x8200,0x2080,0x0800,0,0x4444,0,0x2020,0x0048,0x0400,0x8000,0xaaaa},
 {0x0949,0x1010,0x0010,0xaaaa,0x4404,0x2000,0,0x0040,0,0,0x4001,0x0200,0x2080,0x0800,0,0x5555},
 {0x1111,0xd010,0x1010,0xffff,0x4444,0xa000,0x0800,0x0080,0,0x4444,0x0020,0,0x0200,0x4800,0x1000,0x8888}};
 int notes[4][16]={{0,0,6,6,0,13,6,0,0,6,18,0,0,9,6,0},{6,0,6,0,0,6,0,18,0,6,0,9,0,6,13,0},{0,6,0,0,13,0,6,0,0,0,9,0,6,0,0,13},{6,0,18,0,0,6,9,0,6,0,13,0,0,18,6,9}};
 for(int b=0;b<4;b++)for(int s=0;s<16;s++){
 for(int i=0;i<16;i++)if(patterns[b][i]>>s&1)p[cell(b,i,s)]=(s%4==0||i==4)?1:.5;
 if(int n=notes[b][s])p[cell(b,16,s)]=(n+(s%4==2?25:0))/50.f;
 }
 }
};
struct Sample{int rate=44100;vector<float> data;};
using Clip=shared_ptr<Sample>;
constexpr double tau=6.283185307179586;
float sat(float x){return x/(1+abs(x));}
float clip(float x){return clamp(x,0.f,1.f);}
float wave(double x){return sin(tau*x);}
struct Effect {
 vector<float>d[2];int pos=0;float lp[2]={},hold=0;double phase[2]={};int div=0;
 void setup(int sr){for(auto &x:d)x.assign(sr*2,0);pos=0;lp[0]=lp[1]=hold=0;div=0;}
 float tap(int c,double n){double j=pos-n;if(j<0)j+=d[c].size();int a=int(j);return d[c][a]+(j-a)*(d[c][a+1==int(d[c].size())?0:a+1]-d[c][a]);}
 void run(float x,float *out,const float*q,double sr,float cv){
 int m=pick(q[0],7);float a=clip(q[1]+cv),b=q[2],mix=q[3],w[2]={};
 for(int c=0;c<2;c++){
 float y=0;
 if(m<3){
 float z=tap(c,sr*(.028+.74*a)*(m==1&&c?.75:1));
 lp[c]+=(z-lp[c])*(.005f+.25f*b*b);
 y=m==2?z-lp[c]:z;d[c][pos]=x+y*(m==2?.56:.88*b);
 }else if(m<6){
 double t=sr*(.48+(m==5?.7:a))*(c?1.087:1);
 float z=(tap(c,.0297*t)+tap(c,.0371*t)-tap(c,.0411*t)+tap(c,.0531*t))*.27;
 lp[c]+=(z-lp[c])*(.04+.75*(m==5?a:b));
 y=m==5?z-lp[c]*.78:lp[c];
 float v=x*.65+y*(m==5?.25+.58*b:.70+.16*a);
 d[c][pos]=m==4?sat(v*2)*.5:clamp(v,-1.f,1.f);
 }else if(m==6){
 if(!c&&--div<=0){hold=round(sat(x*5)*(128-124*a))/(128-124*a);div=1+int(30*a);}
 y=hold*.6+tap(c,sr*(.01+.33*b))*.55;d[c][pos]=y;
 }else{
 d[c][pos]=x;double &f=phase[c];f+=(1-exp2(2*(c?b:a)-1))/(sr*.06);f-=floor(f);
 double g=f+.5;g-=floor(g);float k=.5-.5*cos(tau*f);
 y=tap(c,1+f*sr*.06)*k+tap(c,1+g*sr*.06)*(1-k);
 }
 w[c]=x+(y-x)*mix;out[c]+=w[c];
 }if(++pos==int(d[0].size()))pos=0;
 }
};
#include "kick.h"
struct Voice{
 double age=10,phase=0,second=0,cursor=0;
 float vel=0,last=0,fade=0,lo=0,bp=0,hp=0,note=0,gate=0;
};
struct Engine {
 KickVoice bd;
 Patch patch;float* p=patch.p;Voice v[N];Clip clips[16];Effect fx[2];
 double sr=48000,beat=0,tempo=132,lphase[2]={};long long prev=-999;
 float comp[2]={},cv[12]={},rnd[2]={},dc[2]={};unsigned seed=12345;unsigned tick=0;int playing=-1;
 float noise(){seed=1664525*seed+1013904223;return (seed>>8)*(1.f/8388608)-1;}
 void setup(double rate){sr=rate;for(auto &f:fx)f.setup(int(sr));for(auto &z:v)z=Voice{};beat=0;prev=-999;playing=-1;configure();tick=0;fill(signal,signal+OUTPUTS,0.f);}
 void hit(int i,float velocity,int note=29,float gate=0){
 if(i==0)bd.reset();
 if(i==3)v[4].age=10;
 auto &z=v[i];float old=z.last;z=Voice{};z.fade=old;z.age=0;z.vel=velocity;z.note=note;z.gate=gate;
 if(i<16&&clips[i])z.cursor=p[i*12+11]*clips[i]->data.size();
 }
 float signal[OUTPUTS]={},offset[AUDIO]={};
 int wire[INPUTS];float amount[INPUTS];bool inserted[19]={};
 void configure(){
 fill(inserted,inserted+19,false);
 for(int d=0;d<INPUTS;d++){
 wire[d]=decodeWire(d,p[CABLE+d]);amount[d]=2*p[AMOUNT+d]-1;
 if(d>=AUDIO&&wire[d]>=SOUND)inserted[wire[d]-SOUND]=p[INSERT+wire[d]-SOUND]>.5;
 }
 }
 float readJack(int d)const{return wire[d]<0?0:signal[wire[d]]*amount[d];}
 void sequence(int b,int s){
 int notes[N];
 for(int i=0;i<N;i++){
 int n=notes[i]=pick(p[cell(b,i,s)],i==16?50:2);
 signal[i]=n?1:0;
 if(i<12)signal[N+i]=n==2?1:0;
 }
 if(notes[16])signal[MODOUT+6]=((notes[16]-1)%25-12)/12.f;
 signal[MODOUT+7]=notes[16]?1:0;
 for(int i=0;i<N;i++){
 int n=notes[i];
 bool trigger=wire[i]<0?n!=0:signal[wire[i]]>0;
 bool accent=wire[N+i]<0?(i==16?n>25:n==2):signal[wire[N+i]]>0;
 if(trigger)hit(i,accent?1:.71,n?24+(n-1)%25:29,(.15+1.75*p[Gate])*15/tempo);
 }
 }
 void mod(){
 fill(cv,cv+12,0);
 for(int i=0;i<2;i++){
 auto q=p+(i?LfoB:LfoA);
 double f=q[5]>.5?tempo/60*exp2(round(q[0]*8)-5):.03*exp2(q[0]*9);
 auto &a=lphase[i];a+=32*f/sr;if(a>=1){a-=1;rnd[i]=noise();}
 auto l=[&](double x){float s=q[1]*3,t=wave(x),r=2*(x-floor(x))-1;return s<1?t+(r-t)*s:s<2?r+((r>0?1:-1)-r)*(s-1):(r>0?1:-1)*(3-s)+rnd[i]*(s-2);};
 signal[MODOUT+2*i]=l(a);signal[MODOUT+2*i+1]=l(a+q[2]);
 cv[pick(q[4],11)]+=l(a)*q[3]*.5;cv[8+i]+=l(a+q[2])*q[3]*.4;
 }
 signal[MODOUT+4]=v[0].vel*exp(-v[0].age/.13);
 signal[MODOUT+5]=v[16].vel*exp(-v[16].age/.17);
 for(int d=PITCH;d<AUDIO;d++)offset[d]=.5f*readJack(d);
 for(int i=0;i<4;i++)if(wire[PROCESS+i]>=0)cv[4+i]=offset[PROCESS+i];
 }
 float voice(int i){
 auto &z=v[i];auto q=p+12*i;double t=z.age;
 if(t>=8||z.vel==0||(t>2.5&&i!=8&&i!=9&&i!=16&&!clips[i]&&q[3]+offset[DECAY+i]<.65)){z.last=abs(z.last)<1e-10?0:z.last*.99f;return z.last;}
 z.age+=1/sr;
 float tune=q[2]-.5+(wire[PITCH+i]>=0?offset[PITCH+i]:(i==0?cv[3]:i==1?cv[10]:i>=5&&i<=7?cv[11]:0));
 double r=exp2(2*tune),dec=.15+3.4*pow(clip(q[3]+offset[DECAY+i]),2),tone=clip(q[4]+(wire[TONE+i]>=0?offset[TONE+i]:(i==3||i==4)?cv[2]:0)),shape=q[5],x=0;
 float n=noise();z.hp+=(n-z.hp)*min(.95,(.86-.71*tone)*48000/sr);float high=n-z.hp;
 auto osc=[&](double hz){z.phase+=hz*r/sr;return wave(z.phase);};
 if(i<16&&clips[i]){
 auto &s=*clips[i];size_t j=size_t(z.cursor);
 if(i==4&&p[Loop]>.5){
 double start=q[11]*s.data.size()+.025*s.rate,span=min((.02+.09*shape)*s.rate,s.data.size()-start-2);
 if(span>2&&z.cursor>=start+span){z.cursor=start+fmod(z.cursor-start,span);j=size_t(z.cursor);}
 }
 if(j+1<s.data.size()){
 float val=s.data[j]+(s.data[j+1]-s.data[j])*(z.cursor-j);
 z.lo+=(val-z.lo)*min(1.,(0.025+tone*tone*3)*48000/sr);
 x=z.lo*exp(-t/((i==3?.04:i==4?.23:.78)*dec))*min(1.,t/(.0001+shape*shape*.01));
 }
 z.cursor+=r*s.rate/sr;
 }else if(i==0&&pick(p[KickMode],2)>0){
 double y=bd.sample(t,sr,r,clip(q[3]+offset[DECAY]),q[4],shape,p[KickAttack],
                    clip(q[6]+offset[TONE]),z.vel,pick(p[KickMode],2)==2);
 double cross=min(1.,t/.00042);
 z.last=y*z.vel*cross+z.fade*(1-cross);
 return z.last;
 }else if(i==0){
 x=osc(48+(50+260*shape)*exp(-t/(.009+.034*tone)) + 1050*exp(-t*1400))*exp(-t/(.165*dec));
 x+=high*tone*1.6*exp(-t*530);
 }else if(i==1){
 x=(osc(180+95*exp(-t*230))+.49*wave(z.phase*1.85))*exp(-t/(.057*dec))*(1-.62*shape);
 x+=(high*1.6+n*.28)*(.34+shape)*exp(-t/(.11*dec));
 }else if(i==2||i==15){
 float k=min(.85,2*sin(3.14159*(i==2?800+1350*tone:2800+3800*tone)*r/sr));
 z.lo+=k*z.bp;z.bp+=k*(n-z.lo-.62*z.bp);
 x=z.bp*(i==2?((t<.035?exp(-fmod(t,.008+.005*shape)*275):0)+.54*exp(-t/(.105*dec))):exp(-t/(.038*dec)));
 }else if(i==3||i==4||i==8||i==9){
 double u=i==4&&p[Loop]>.5&&t>.045?.045+fmod(t-.045,.018+.09*shape):t;
 double a=u*r*(i<5?405:255)*(1+.037*pick(p[Kit],9));
 float metal=wave(a*8.13+1.2*wave(a*5.17))+wave(a*13.71+wave(a*7.31))+wave(a*17.23);
 double len=i==3?.025:i==4?.19:i==8?.64:.41;
 x=(high*2.6+metal*(.06+.19*shape)+.13*n)*exp(-t/(len*dec));
 if(i==9)x+=.58*wave(a*2.43)*exp(-t/(.23*dec));
 }else if(i>=5&&i<=7){
 x=(osc((88+39*(i-5))*(1+shape*.55*exp(-t*52)))+.23*wave(1.56*z.phase)*exp(-t*15)+high*tone*exp(-t*130))*exp(-t/(.14*dec));
 }else if(i==16){
 double hz=min(.38*sr,440*exp2((z.note-69)/12.+(wire[PITCH+i]>=0?0:cv[1]))*r);z.phase+=hz/sr;z.second+=hz*(1+.018*p[Detune])/sr;
 auto vo=[&](double a){
 a-=floor(a);int m=pick(p[Wave],2);double inc=hz/sr;
 auto blep=[&](double t){if(t<inc){t/=inc;return t+t-t*t-1;}
 if(t>1-inc){t=(t-1)/inc;return t*t+2*t+1;}return 0.;};
 if(m==0)return 2*a-1-blep(a);
 if(m==1)return (a<.5?1.:-1.)+blep(a)-blep(a<.5?a+.5:a-.5);
 return 4*abs(a-.5)-1;};
 double raw=vo(z.phase)+p[Detune]*vo(z.second)+(wave(z.phase*.5)>0?1:-1)*p[Sub];
 double freq=65*exp2(6.9*clip(tone+(wire[TONE+i]>=0?0:cv[0]))+4.5*p[Env]*exp(-t/(.02+.22*shape))*z.vel);
 double g=tan(3.14159*min(.39,freq/sr)),k=2-1.92*p[Res];
 double b=(z.bp+g*(raw-z.lo))/(1+g*(g+k)),l=z.lo+g*b;
 z.bp=2*b-z.bp;z.lo=2*l-z.lo;
 x=(p[Filter]>.5?b:l)*min(1.,t/(.001+.18*p[Attack]))*exp(-t/(.29*dec))*exp(-max(0.,t-z.gate)*51);
 }else{
 double f=i==10?310:i==11?126:i==12?490:i==13?1220:180;
 x=(osc(f*(1+shape*(i==14?12:1)*exp(-t*42)))+(.12+.7*tone)*wave(z.phase*1.61)+high*exp(-t*190))*exp(-t/((i==12||i==13?.026:.125)*dec));
 }
 float amp=1+6*q[6];x=tanh(x*amp)*z.vel;
 z.fade*=.97;z.last=x*min(1.,t*3500)+z.fade;
 return z.last;
 }
 void frame(float &left,float &right,bool run){

 if(run){
 double a=beat*4+1e-9;long long u=(long long)floor(a);if((u&1)&&a-u<p[Swing]*.45)--u;
 if(u!=prev){prev=u;playing=int(u&15);int b=pick(p[Bank],3);
 sequence(b,playing);
 }beat+=tempo/(60*sr);
 }else{playing=-1;prev=-999;beat=0;signal[MODOUT+7]=0;}
 if(v[16].age>=v[16].gate)signal[MODOUT+7]=0;
 if(!(tick++&31))mod();
 float buses[4][2]={},send[2]={};
 for(int i=0;i<N;i++){
 auto q=p+12*i;float x=voice(i)*q[0];signal[SOUND+i]=q[10]>.5?0:x;if(q[10]>.5||inserted[i])continue;
 int route=pick(q[9],2);
 if(route){int j=route==1?DriveA:DriveB;float h=x*(1+12*p[j]),amt=clip(p[j+1]+cv[route+3]);
 int m=pick(p[j+2],2);float wet=m==0?tanh(h):m==1?clamp(h,-1.f,1.f):wave(h*.22);
 x+=(wet-x)*amt;}
 float pan=clip(q[1]+(i==10?cv[8]:i==11?cv[9]:0));
 int group=i<7?0:i<13?1:i<16?2:3;
 buses[group][0]+=x*sqrt(1-pan);buses[group][1]+=x*sqrt(pan);
 send[0]+=x*q[7];send[1]+=x*q[8];
 }
 // Audio cords tap the signal before the normal path. Insert mode suppresses that path.
 for(int k=0;k<2;k++){
 int j=k?DriveB:DriveA;
 float x=readJack(AUDIO+k),h=x*(1+12*p[j]);
 int m=pick(p[j+2],2);
 float wet=m==0?tanh(h):m==1?clamp(h,-1.f,1.f):wave(h*.22);
 float y=signal[SOUND+N+k]=x+(wet-x)*clip(p[j+1]+cv[4+k]);
 if(!inserted[N+k]){buses[2][0]+=.7071f*y;buses[2][1]+=.7071f*y;}
 }
 for(int k=0;k<2;k++){
 send[k]+=readJack(AUDIO+2+k);
 float x=.7071f*readJack(AUDIO+4+k);
 buses[k][0]+=x;buses[k][1]+=x;
 }
 float out[2]={};
 for(int g=0;g<4;g++){
 float gain=1;
 if(g<2){float m=max(abs(buses[g][0]),abs(buses[g][1]));comp[g]+=(m-comp[g])*(m>comp[g]?min(1.,420/sr):1/(sr*(.035+.45*p[Release])));
 gain=p[Drums+g]/(1+max(0.f,comp[g]-.36f)*p[Compress+g]*3);}
 for(int c=0;c<2;c++)out[c]+=gain*buses[g][c];}
 for(int i=0;i<2;i++){float wet[2]={};fx[i].run(send[i],wet,p+(i?FxB:FxA),sr,cv[6+i]);for(int c=0;c<2;c++)out[c]+=wet[c]*p[ReturnA+i];}
 for(int c=0;c<2;c++){dc[c]+=(out[c]-dc[c])*30/sr;out[c]=.97*tanh((out[c]-dc[c])*p[Master]*1.35);}
 left=out[0];right=out[1];
 }
};
