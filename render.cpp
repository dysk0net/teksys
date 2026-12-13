#include "engine.h"
#include <cassert>
#include <chrono>
int main(){
 // Two identical two-bar passes, first dry rack, then the Example patch.
 {
 FILE* f=fopen("TekSys-Patch-AB.wav","wb");assert(f);
 const int frames=360000;
 auto put=[&](unsigned n,int bytes=4){fwrite(&n,bytes,1,f);};
 fwrite("RIFF",1,4,f);put(36+frames*4);fwrite("WAVEfmt ",1,8,f);
 put(16);put(1,2);put(2,2);put(48000);put(192000);put(4,2);put(16,2);
 fwrite("data",1,4,f);put(frames*4);
 for(int pass=0;pass<2;pass++){
 Engine test;
 if(pass){
 test.p[CABLE+AUDIO]=connection(AUDIO,SOUND);
 test.p[CABLE+AUDIO+2]=connection(AUDIO+2,SOUND+N);
 test.p[CABLE+TONE+16]=connection(TONE+16,MODOUT);
 test.p[CABLE+5]=connection(5,1);
 }
 test.setup(48000);test.tempo=128;
 for(int i=0;i<frames/2;i++){
 float l,r;test.frame(l,r,true);
 for(float x:{l,r}){assert(isfinite(x));put(int(x*32767*min(1.,(frames/2-i)/800.)),2);}
 }
 }
 fclose(f);
 }
 // Compare identical instruments, then isolate each signal class.
 for(int test=0;test<8;test++){
 Engine dry,wet;
 int dst[]={5,N+5,PITCH,DECAY,TONE+16,AUDIO,AUDIO+2,AUDIO+5};
 int src[]={1,17,MODOUT,MODOUT+4,MODOUT,SOUND,SOUND,SOUND};
 int d=dst[test],s=src[test];
 wet.p[CABLE+d]=connection(d,s);
 if(test==1){dry.p[cell(0,5,0)]=wet.p[cell(0,5,0)]=.5f;}
 dry.setup(48000);wet.setup(48000);double delta=0;
 for(int j=0;j<42000;j++){
 float a,b,c,diff;dry.frame(a,b,true);wet.frame(c,diff,true);
 delta+=abs(a-c)+abs(b-diff);
 }
 printf("Patch test %d difference %.4f\n",test,delta);assert(delta>.01&&isfinite(delta));
 }
 for(int d=0;d<INPUTS;d++)for(int i=0;i<sourceCount(d);i++){
 int s=firstSource(d)+i;assert(decodeWire(d,connection(d,s))==s);
 }
 // At zero cable gain, insert must silence the kick. Unplugging restores it.
 Engine ins;ins.p[CABLE+AUDIO]=connection(AUDIO,SOUND);ins.p[AMOUNT+AUDIO]=.5;
 ins.p[INSERT]=1;ins.setup(48000);ins.hit(0,1);
 for(int j=0;j<500;j++){float a,b;ins.frame(a,b,false);assert(a==0&&b==0);}
 ins.p[CABLE+AUDIO]=0;ins.configure();float a,b;ins.frame(a,b,false);assert(abs(a)>.001);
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
