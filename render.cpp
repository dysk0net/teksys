#include "engine.h"
#include <cassert>
#include <chrono>
int main(){
 Engine e;e.setup(48000);e.tempo=134;
 FILE*f=fopen("TekSys-demo.wav","wb");int frames=round(48000*60*32/e.tempo)+96000;
 auto put=[&](unsigned v,int n=4){fwrite(&v,n,1,f);};
 fwrite("RIFF",1,4,f);put(frames*4+36);fwrite("WAVEfmt ",1,8,f);put(16);put(1,2);put(2,2);put(48000);put(192000);put(4,2);put(16,2);fwrite("data",1,4,f);put(frames*4);
 double peak=0,rms=0;int count=0;
 auto t=chrono::steady_clock::now();
 for(int i=0;i<frames;i++){
 int bar=int(i*134./(48000*240));e.p[Bank]=min(3,bar/2)/3.f;
 e.p[196]=.24+.24*(1-cos(i*.000015))*.5;
 float l,r;auto last=e.prev;e.frame(l,r,bar<8);if(last!=e.prev&&e.playing>=0)count++;
 for(float x:{l,r}){assert(isfinite(x));peak=max(peak,double(abs(x)));rms+=x*x;put(int(32767*x*min(1.,(frames-i)/22000.)),2);}
 }
 fclose(f);assert(count==128);printf("peak %.4f rms %.4f steps %d render %.2f s\n",peak,sqrt(rms/frames/2),count,chrono::duration<double>(chrono::steady_clock::now()-t).count());
 for(int i=0;i<N;i++){e.setup(44100);e.hit(i,1,36,.32);float pk=0;for(int j=0;j<20000;j++){float l,r;e.frame(l,r,false);pk=max(pk,abs(l));}printf("%s %.3f\n",names[i],pk);assert(pk>.01);}
 for(int m=0;m<8;m++){e.setup(48000);e.p[FxA]=m/7.f;e.p[FxB]=m/7.f;for(int j=0;j<96000;j++){float l,r;e.frame(l,r,true);assert(isfinite(l)&&isfinite(r));}}
}
