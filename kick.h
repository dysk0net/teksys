#pragma once
// Independent TekSys kick voice. One instance per engine. No samples or allocations.
struct KickVoice {
 double phase=0,beater=0,amp=1,low=0,high=0,dc=0,aa=0;
 double rawLast=0;
 unsigned random=0x92448u;
 void reset(){*this=KickVoice{};}
 double sample(double t,double sr,double ratio,double decay,double sweep,double depth,
               double attack,double drive,double velocity,bool hard){
  // Integrated decay keeps CV changes from re-opening a decaying drum.
  double tauBody=.024+.48*decay*decay;
  if(amp<1e-7)return 0;
  double accent=velocity*velocity;
  double snap=exp(-t/.0023),knock=exp(-t/.037);
  double fall=.005+.038*sweep*sweep;
  double drop=(.78+.22*accent)*depth;
  double hz=ratio*(48+drop*((hard?288:225)*exp(-t/fall)+690*snap)+
                   7*exp(-t/.055));
  hz=min(hz,.36*sr);
  // Short, repeatable band-limited beater with a pitched edge.
  double edge=0;
  if(t<.058){
   random=1664525u*random+1013904223u;
   double n=(random>>8)/8388608.-1;
   low+=(n-low)*(1-exp(-tau*6900/sr));
   high+=(low-high)*(1-exp(-tau*1260/sr));
   beater+=(1150+2670*snap)/sr;
   edge=attack*(.33+.67*accent)*((low-high)*1.42+.68*wave(beater))*exp(-t/.0034);
  }
  // The fast impact can peak above the sustained fundamental. The upper
  // harmonics fade earlier than the sub, leaving room for the next beat.
  double push=(hard?1.85:1.04)*knock*(.54+.46*accent);
  double gain=1+drive*(hard?8.8:4.3);
  double bias=(hard?.19:.075)*drive;
  double mix=0;
  for(int k=0;k<2;k++){
   phase+=hz/(2*sr);
   double s=wave(phase),h2=wave(2*phase+.035);
   double raw=s+(hard?.29:.14)*h2*(.24+.76*knock)+.11*knock*wave(3*phase);
   double filtered=raw-(.5*rawLast);rawLast=raw;
   double weight=amp*(.63+.37*amp);
   double pre=(raw+drive*filtered*.32)*(1+push)*weight;
   double color=tanh(pre*gain+bias)-tanh(bias);
   double body=(.68*pre+.64*color)*(1-.29*drive);
   double strike=edge*(hard?1.32:1.04);
   double result=1.62*tanh((body+strike)*(.82+.20*accent));
   aa+=(result-aa)*(1-exp(-tau*.38/2));
   mix+=.5*aa;
  }
  amp*=exp(-1/(tauBody*sr));
  dc+=(mix-dc)*(1-exp(-tau*12/sr));
  return mix-dc;
 }
};
