#include "engine.h"
#include <cassert>
#include <numeric>
constexpr int rate=48000, frames=rate*2;
double rms(const vector<float>&v,int a,int b){
 return sqrt(inner_product(v.begin()+a,v.begin()+b,v.begin()+a,0.)/(b-a));
}
int main(){
 auto f=fopen("TekSys-Kick-Comparison.wav","wb");assert(f);
 auto put=[&](unsigned x,int n=4){fwrite(&x,n,1,f);};
 fwrite("RIFF",1,4,f);put(36+6*frames*4);fwrite("WAVEfmt ",1,8,f);
 put(16);put(1,2);put(2,2);put(rate);put(rate*4);put(4,2);put(16,2);fwrite("data",1,4,f);put(6*frames*4);
 double punch[3]={};
 for(int mix=0;mix<=1;mix++)for(int m=0;m<3;m++){
 Engine e;e.setup(rate);e.tempo=120;e.p[KickMode]=.5f*m;
 vector<float>audio;
 for(int i=0;i<frames;i++){
 if(!mix&&i%(rate/2)==0)e.hit(0,1);
 float l,r;e.frame(l,r,mix);assert(isfinite(l)&&isfinite(r));
 float fade=min(1.,(frames-i)/960.);
 audio.push_back(l*fade);audio.push_back(r*fade);
 }
 double level=rms(audio,0,audio.size()),scale=(mix?.22:.18)/level;
 double peak=0;
 for(auto&x:audio){x*=scale;peak=max(peak,abs(double(x)));assert(abs(x)<1);put(int(x*32767),2);}
 double front=rms(audio,0,3840),body=rms(audio,3840,13440),tail=rms(audio,19200,38400);
 printf("mix=%d model=%d peak %.3f RMS %.3f first40 %.3f body %.3f tail %.3f\n",mix,m,peak,rms(audio,0,audio.size()),front,body,tail);
 if(!mix)punch[m]=front/tail;
 }
 fclose(f);assert(punch[2]>punch[0]);
 for(int sr:{44100,48000,96000,192000})for(int m:{1,2}){
 Engine e;e.setup(sr);e.p[KickMode]=m*.5;
 for(int i=0;i<sr;i++){
 if(i%(sr/8)==0){e.p[2]=i<sr/2?0:1;e.p[3]=i<sr/3?0:1;e.p[6]=1;e.hit(0,1);}
 float l,r;e.frame(l,r,false);assert(isfinite(l)&&abs(l)<1&&isfinite(r)&&abs(r)<1);
 }
 }
}
