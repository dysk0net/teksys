// Included inside Panel. Inputs are indexed first, followed by outputs.
 static constexpr int JACKS=INPUTS+OUTPUTS;
 struct Port {int x=0,y=0;string name;};
 Port jacks[JACKS];
 bool trace=false;
 int lastHover=-1;int armed=-1,focusJack=-1,mx=0,my=0,pressed=-1;
 string status;
 Col colorOf(int j){
 if(j>=INPUTS){int src=j-INPUTS;return src<17?gold:src<MODOUT?RGB(226,155,240):src<SOUND?ice:orange;}
 return j<N?gold:j<PITCH?RGB(226,155,240):j<AUDIO?ice:orange;
 }
 int source(int d){return decodeWire(d,u->get(CABLE+d));}
 bool accepts(int d,int s){return d>=0&&d<INPUTS&&s>=firstSource(d)&&s<firstSource(d)+sourceCount(d);}
 bool mates(int j,int k){return accepts(min(j,k),max(j,k)-INPUTS);}
 int under(int x,int y){
 for(int j=0;j<JACKS;j++)if(abs(x-jacks[j].x)<=10&&abs(y-jacks[j].y)<=10)return j;
 return -1;
 }
 void releaseSource(int s){
 if(s<SOUND)return;
 for(int d=AUDIO;d<INPUTS;d++)if(source(d)==s)return;
 if(u->get(INSERT+s-SOUND))u->edit(INSERT+s-SOUND,0);
 }
 void plug(int d,int s){
 if(!accepts(d,s))return;
 int old=source(d);u->edit(CABLE+d,connection(d,s));releaseSource(old);focusJack=d;status.clear();armed=-1;
 }
 void unplug(int d){
 if(d>=0&&d<INPUTS){int old=source(d);u->edit(CABLE+d,0);releaseSource(old);u->edit(AMOUNT+d,defaults.p[AMOUNT+d]);}
 armed=focusJack=-1;status.clear();
 }
 void selectJack(int j){
 if(armed==j){armed=-1;status.clear();return;}
 if(armed>=0&&mates(armed,j)){plug(min(armed,j),max(armed,j)-INPUTS);return;}
 if(armed>=0&&((armed<INPUTS)!=(j<INPUTS))){status="Incompatible signal types";return;}
 status.clear();focusJack=j<INPUTS?j:-1;armed=j;
 }
 void cable(int x,int y,int a,int b,Col c,int width){
 int sag=min(486-max(y,b),min(80,22+abs(x-a)/8));
 if(y>400&&b>400)sag=31;
 int bow=abs(x-a)<240&&abs(y-b)>160?(x>600?-72:72):0;
 POINT pts[]={{x,y},{x+bow,y+sag},{a+bow,b+sag},{a,b}};
 for(int pass=0;pass<2;pass++){
 auto pen=CreatePen(PS_SOLID,width+(pass?0:3),pass?c:ink);
 auto old=SelectObject(dc,pen);PolyBezier(dc,pts,4);SelectObject(dc,old);DeleteObject(pen);}
 }
 void patchPaint(){
 bool modern=u->get(KickMode)>.24&&!atomic_load(&u->samples[0]);
 int total=0;bool used[OUTPUTS]={};
 for(int d=0;d<INPUTS;d++){int s=source(d);if(s>=0){total++;used[s]=true;}}
 // Each six-jack block has the same three rows: events, CV, tone / output.
 auto bank=[&](int i,int x,int y){
 const char* labels[]={"Trigger","Accent","Pitch","Decay","Tone","Audio out"};
 for(int k=0;k<6;k++){
 int j=k==5?INPUTS+SOUND+i:k*N+i;
 jacks[j]={x+(k%2?11:-11),y+(k/2)*23,string(names[i])+" "+(i==16&&k==4?"Cutoff":i==0&&k==4&&modern?"Drive":labels[k])};
 }};
 int edges[]={9,157,351,470,589,748,819,931,1043,1194};
 for(int i=0;i<9;i++)box(edges[i],300,edges[i+1]-edges[i]-3,88,RGB(26,33,40));
 int voiceX[]={409,528,782,846,898,617,668,719,958,1010,46,114,0,0,0,0,252};
 for(int i=0;i<N;i++)if(voiceX[i])bank(i,voiceX[i],322);
 // Print the socket key in the two wider faceplates.
 for(int r=0;r<3;r++){
 txt(162,311+r*23,64,22,array<string,3>{"Trigger","Pitch","Cutoff"}[r],colorOf(r*2*N));
 txt(279,311+r*23,64,22,array<string,3>{"Accent","Decay","Audio out"}[r],colorOf(r==2?INPUTS+SOUND:N+2*r*N));
 }
 for(int x:{409,528})for(int r=0;r<3;r++){
 txt(x-57,311+r*23,33,22,array<string,3>{"Trig","Pitch",x==409&&modern?"Drive":"Tone"}[r],muted);
 txt(x+24,311+r*23,31,22,array<string,3>{"Acc","Dec","Out"}[r],muted);}
 const char*mod[]={"LFO 1","Phase 1","LFO 2","Phase 2","Kick env","Bass env","Note CV","Gate"};
 for(int i=0;i<8;i++){
 int x=1059+(i%4)*36,y=316+42*(i/4);
 jacks[INPUTS+MODOUT+i]={x,y,mod[i]};
 txt(x-18,y+9,36,17,array<string,8>{"L1","Ph 1","L2","Ph 2","Kick","Bass","Note","Gate"}[i],muted);
 }
 // Headers of the lower modules meet the voice sockets along the rack seam.
 int lower[]={9,204,362,532,690,818,1194};
 for(int i=0;i<6;i++){box(lower[i],396,lower[i+1]-lower[i]-3,94,RGB(26,33,40));}
 for(int i=0;i<4;i++){
 int x=33+47*i;bank(12+i,x,429);
 txt(x-23,399,46,17,names[12+i],muted);}
 for(int k=0;k<2;k++){
 int x=k?609:281;
 jacks[AUDIO+4+k]={x,431,k?"Lite mix input":"Drum mix input"};
 txt(x-67,404,134,16,"AUDIO IN",orange);
 
 int fx=403+k*82,drv=722+k*61;
 string side=k?" B":" A";
 jacks[AUDIO+k]={drv-13,430,"Drive"+side+" in"};
 jacks[PROCESS+k]={drv+13,430,"Drive"+side+" CV"};
 jacks[INPUTS+SOUND+N+k]={drv-13,465,"Drive"+side+" out"};
 txt(drv-25,403,24,16,"In",orange);txt(drv+1,403,24,16,"CV",ice);txt(drv,456,27,18,"Out",orange);
 jacks[AUDIO+2+k]={fx-17,431,"FX"+side+" in"};
 jacks[PROCESS+2+k]={fx+17,431,"FX"+side+" param 1 CV"};
 txt(fx-34,403,34,16,"In",orange);txt(fx,403,34,16,"CV",ice);
 
 }
 const char* abbr[]={"K","S","Cl","CH","OH","Lo","Mi","Hi","Cr","Ri","A","B","Rm","Cv","Z","Sh","Bs"};
 for(int i=0;i<N;i++){
 int x=833+21*i;
 txt(x-10,400,21,18,abbr[i],textcol);
 jacks[INPUTS+i]={x,431,string(names[i])+" trigger"};
 if(i<12)jacks[INPUTS+N+i]={x,462,string(names[i])+" accent"};
 }
 txt(1080,451,106,22,"Accent  1 - 12",colorOf(N));
 int hover=under(mx,my);
 for(int pass=0;pass<2;pass++)for(int d=0;d<INPUTS;d++){
 int s=source(d);if(s<0)continue;
 bool bright=(hover>=0?hover==d||hover==INPUTS+s:focusJack==d);
 if(bright!=bool(pass)||(trace&&!bright))continue;
 auto &f=jacks[s+INPUTS],&t=jacks[d];
 cable(f.x,f.y,t.x,t.y,colorOf(s+INPUTS),bright?4:2);
 }
 if(armed>=0&&pressed>=0)cable(jacks[armed].x,jacks[armed].y,mx,my,colorOf(armed),3);
 for(int j=0;j<JACKS;j++){
 auto &a=jacks[j];int x=a.x,y=a.y;
 bool on=j<INPUTS?source(j)>=0:used[j-INPUTS];
 Col c=colorOf(j);bool dim=armed>=0&&j!=armed&&!mates(armed,j);
 if(armed==j||hover==j||focusJack==j)disk(x,y,10,textcol);
 disk(x,y,9,ink);disk(x,y,8,dim?key:c);disk(x,y,6,ink);
 if(j>=INPUTS)disk(x,y,3,dim?key:c);
 if(j>=INPUTS+SOUND&&on&&u->get(INSERT+j-INPUTS-SOUND)>.5)box(x-6,y+10,12,2,orange);
 if(on){disk(x,y,7,c);disk(x,y,5,ink);disk(x,y,3,textcol);}
 }
 // The footer edits a cable without replacing any voice controls.
 btn(170,13,82,29,trace?"Show all":"Trace  "+to_string(total),-1,trace?ice:key,503);
 btn(286,841,108,25,total?"Clear cords":"Example",-1,key,501);
 string msg="Drag between sockets    /    Right-click an input to unplug";
 int d=focusJack;
 if(hover>=0&&hover<INPUTS&&source(hover)>=0)d=hover;
 if(d>=0&&source(d)>=0)msg=jacks[INPUTS+source(d)].name+"   >   "+jacks[d].name;
 if(armed>=0&&(focusJack<0||source(focusJack)<0))msg=jacks[armed].name+"    /    Choose a highlighted jack";
 if(hover>=0&&(hover>=INPUTS||source(hover)<0))msg=(hover>=INPUTS?"OUT    ":"IN    ")+jacks[hover].name;
 if(!status.empty())msg=status;
 txt(399,839,423,28,msg,ice,1);
 if(focusJack>=0&&source(focusJack)>=0){
 if(focusJack>=PITCH){int p=AMOUNT+focusJack;btn(828,841,119,25,"Depth  "+label(p,u->get(p)),p);}
 btn(1102,841,80,25,"Unplug",-1,key,502);
 if(focusJack>=AUDIO){int p=INSERT+source(focusJack)-SOUND;
 btn(955,841,139,25,u->get(p)?"Insert":"Parallel",-1,orange,504);}
 }else txt(822,839,366,28,"Rows   1  Trig / Acc     2  Pitch / Decay     3  Tone / Out",muted);
 }
 bool patchMouse(UINT msg,int x,int y){
 mx=x;my=y;int j=under(x,y);
 if(msg==WM_MOUSEMOVE){if(pressed>=0||j!=lastHover)InvalidateRect(win,nullptr,FALSE);lastHover=j;return true;}
 if(msg==WM_LBUTTONUP&&pressed>=0){
 if(j>=0&&j!=pressed&&armed>=0)selectJack(j);
 pressed=-1;ReleaseCapture();InvalidateRect(win,nullptr,FALSE);return true;}
 if(msg!=WM_LBUTTONDOWN&&msg!=WM_LBUTTONDBLCLK&&msg!=WM_RBUTTONDOWN)return false;
 if(j<0){
 if(y<838&&x!=0){armed=-1;status.clear();if(y>=300&&y<490)focusJack=-1;InvalidateRect(win,nullptr,FALSE);}
 return false;}
 if(msg==WM_RBUTTONDOWN)unplug(j);
 else{selectJack(j);pressed=j;SetCapture(win);}
 InvalidateRect(win,nullptr,FALSE);return true;
 }
 bool patchAction(int a){
 
 if(a==503){trace=!trace;return true;}
 if(a==504){if(focusJack>=AUDIO&&source(focusJack)>=SOUND){
 int param=INSERT+source(focusJack)-SOUND;u->edit(param,!u->get(param));armed=-1;}return true;}
 if(a==501){
 int count=0;for(int d=0;d<INPUTS;d++)count+=source(d)>=0;
 if(count){
 if(MessageBoxW(win,L"Remove all patch cords and restore normal routing?",L"TekSys",MB_YESNO|MB_DEFBUTTON2)==IDYES)
 for(int d=0;d<INPUTS;d++)if(source(d)>=0)unplug(d);
 return true;}
 trace=false;
 plug(AUDIO, SOUND);plug(AUDIO+2,SOUND+N);plug(TONE+16,MODOUT);plug(5,1);return true;
 }
 if(a==502){unplug(focusJack);return true;}
 return false;
 }
