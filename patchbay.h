// Included inside Panel. Inputs are indexed first, followed by outputs.
 static constexpr int JACKS=INPUTS+OUTPUTS;
 struct Port {int x=0,y=0;string name;};
 Port jacks[JACKS];
 bool patchPage=false,trace=false;
 int armed=-1,focusJack=-1,mx=0,my=0,pressed=-1;
 string status;
 Col colorOf(int j){
 if(j>=INPUTS){int src=j-INPUTS;return src<17?gold:src<MODOUT?RGB(226,155,240):src<SOUND?ice:orange;}
 return j<N?gold:j<PITCH?RGB(226,155,240):j<AUDIO?ice:orange;
 }
 int source(int d){return decodeWire(d,u->get(CABLE+d));}
 bool accepts(int d,int s){return d>=0&&d<INPUTS&&s>=firstSource(d)&&s<firstSource(d)+sourceCount(d);}
 bool mates(int j,int k){return accepts(min(j,k),max(j,k)-INPUTS);}
 int under(int x,int y){
 for(int j=0;j<JACKS;j++)if(abs(x-jacks[j].x)<=15&&abs(y-jacks[j].y)<=15)return j;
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
 int sag=min(95,25+abs(x-a)/9);
 int bow=abs(x-a)<240&&abs(y-b)>160?(x>600?-72:72):0;
 POINT pts[]={{x,y},{x+bow,y+sag},{a+bow,b+sag},{a,b}};
 for(int pass=0;pass<2;pass++){
 auto pen=CreatePen(PS_SOLID,width+(pass?0:3),pass?c:ink);
 auto old=SelectObject(dc,pen);PolyBezier(dc,pts,4);SelectObject(dc,old);DeleteObject(pen);}
 }
 void patchPaint(){
 const char*shorts[]={"Kick","Snare","Clap","CH","OH","Low","Mid","High","Crash","Ride","A","B","Rim","Clave","Zap","Shaker","Bass"};
 int order[]={10,11,16,0,1,5,6,7,2,3,4,8,9,12,13,14,15};
 int total=0;bool used[OUTPUTS]={};
 for(int d=0;d<INPUTS;d++){int s=source(d);if(s>=0){total++;used[s]=true;}}
 box(10,55,1180,268,slate);
 txt(13,60,112,25,"VOICE IN",muted,1);
 const char*rows[]={"Trigger","Accent","Pitch CV","Decay CV","Tone CV","Audio out"};
 for(int r=0;r<6;r++)txt(13,90+38*r,111,30,rows[r],colorOf(r==5?INPUTS+SOUND:r*N),1);
 for(int col=0;col<N;col++){
 int x=157+61*col,i=order[col];
 if(col%2==0)box(x-29,57,58,263,RGB(39,47,55));
 txt(x-30,59,61,25,shorts[i],textcol,1);
 for(int r=0;r<6;r++){
 string s=i==16&&r==4?"Cutoff CV":rows[r];
 jacks[r==5?INPUTS+SOUND+i:r*N+i]={x,105+38*r,string(names[i])+" "+s};
 }}
 box(10,332,570,127,slate);box(588,332,602,127,slate);
 txt(14,336,562,26,"MODULATION OUT",ice,1);
 txt(590,336,596,26,"PROCESSING   /   AUDIO INPUTS",orange,1);
 const char*mod[]={"LFO 1","Phase 1","LFO 2","Phase 2","Kick env","Bass env","Note CV","Gate"};
 for(int i=0;i<8;i++){
 int x=49+70*i;jacks[INPUTS+MODOUT+i]={x,395,mod[i]};txt(x-35,415,70,25,mod[i],textcol,1);}
 const char*procNames[]={"Drive A","Drive B","FX A","FX B","Drum mix","Lite mix"};
 for(int i=0;i<6;i++){
 int x=653+96*i;txt(x-48,362,96,20,procNames[i],textcol,1);
 jacks[AUDIO+i]={x,398,string(procNames[i])+" in"};
 if(i<4){jacks[PROCESS+i]={x-18,435,string(procNames[i])+(i<2?" drive CV":" param 1 CV")};
 txt(x-47,425,15,19,"CV",ice);}
 if(i<2){jacks[INPUTS+SOUND+N+i]={x+17,435,string(procNames[i])+" out"};}
 }
 box(10,469,1180,120,slate);
 txt(13,474,112,28,"SEQ OUT",muted,1);
 txt(13,508,111,25,"Trigger",gold,1);txt(13,548,111,25,"Accent",colorOf(N),1);
 for(int i=0;i<N;i++){
 int x=157+61*i;txt(x-30,474,60,25,shorts[i],textcol,1);
 jacks[INPUTS+i]={x,520,string(shorts[i])+" trigger"};
 if(i<12)jacks[INPUTS+N+i]={x,560,string(shorts[i])+" accent"};
 }
 txt(880,547,304,26,"12 accent outs   /   16 triggers + bass gate",muted);
 int hover=under(mx,my);
 for(int pass=0;pass<2;pass++)for(int d=0;d<INPUTS;d++){
 int s=source(d);if(s<0)continue;
 bool bright=hover==d||hover==INPUTS+s||focusJack==d;
 if(bright!=bool(pass)||(trace&&!bright))continue;
 auto &f=jacks[s+INPUTS],&t=jacks[d];Col c=colorOf(s+INPUTS);
 cable(f.x,f.y,t.x,t.y,c,bright?5:3);
 }
 if(armed>=0&&pressed>=0)cable(jacks[armed].x,jacks[armed].y,mx,my,colorOf(armed),3);
 for(int j=0;j<JACKS;j++){
 auto &a=jacks[j];int x=a.x,y=a.y;
 bool on=j<INPUTS?source(j)>=0:used[j-INPUTS];
 Col c=colorOf(j);
 if(armed==j||hover==j||focusJack==j)disk(x,y,15,textcol);
 disk(x,y,13,ink);disk(x,y,11,(armed>=0&&j!=armed&&!mates(armed,j))?key:c);
 disk(x,y,9,ink);
 if(j>=INPUTS)disk(x,y,5,c);
 if(j>=INPUTS+SOUND&&on&&u->get(INSERT+j-INPUTS-SOUND)>.5)box(x-10,y+15,20,3,orange);
 if(on){disk(x,y,9,c);disk(x,y,6,ink);disk(x,y,4,textcol);}
 }
 box(10,597,1180,81,slate);
 btn(24,603,106,27,trace?"Show all":"Trace  /  "+to_string(total),-1,trace?ice:key,503);
 btn(24,636,106,28,total?"Clear cords":"Example",-1,key,501);
 int d=focusJack;
 if(hover>=0&&hover<INPUTS&&source(hover)>=0)d=hover;
 string msg="Click two jacks or drag a cord";
 if(hover>=0)msg=(hover>=INPUTS?"OUT    ":"IN    ")+jacks[hover].name;
 if(d>=0&&source(d)>=0)msg=jacks[INPUTS+source(d)].name+"   >   "+jacks[d].name;
 if(armed>=0&&(focusJack<0||source(focusJack)<0))msg=jacks[armed].name+"    /    Choose a highlighted jack";
 if(!status.empty())msg=status;
 txt(143,603,549,28,msg,ice,2);
 txt(142,637,549,27,"Filled centres are outputs. Right-click an input to unplug. Click empty space to cancel.",muted);
 if(focusJack>=0&&source(focusJack)>=0){
 if(focusJack>=PITCH)knob(764,627,AMOUNT+focusJack,label(AMOUNT+focusJack,u->get(AMOUNT+focusJack)),ice,16);
 btn(817,619,89,34,"Unplug",-1,key,502);}
 if(focusJack>=AUDIO&&source(focusJack)>=SOUND){
 int param=INSERT+source(focusJack)-SOUND;
 btn(927,607,241,28,u->get(param)?"Insert   /   Cords only":"Parallel   /   Keep dry path",-1,orange,504);
 txt(911,638,270,25,"Click to change this source's dry path",muted);
 }else{
 txt(916,602,263,30,"Trigger and accent replace defaults",gold);
 txt(916,633,263,30,"CV overrides    /    Audio adds a path",muted);
 }
 }
 bool patchMouse(UINT msg,int x,int y){
 mx=x;my=y;int j=under(x,y);
 if(msg==WM_MOUSEMOVE){InvalidateRect(win,nullptr,FALSE);return true;}
 if(msg==WM_LBUTTONUP&&pressed>=0){
 if(j>=0&&j!=pressed&&armed>=0)selectJack(j);
 pressed=-1;ReleaseCapture();InvalidateRect(win,nullptr,FALSE);return true;}
 if(msg!=WM_LBUTTONDOWN&&msg!=WM_LBUTTONDBLCLK&&msg!=WM_RBUTTONDOWN)return false;
 if(j<0){
 if(y>=55&&y<597){armed=focusJack=-1;status.clear();InvalidateRect(win,nullptr,FALSE);return true;}
 return false;}
 if(msg==WM_RBUTTONDOWN)unplug(j);
 else{selectJack(j);pressed=j;SetCapture(win);}
 InvalidateRect(win,nullptr,FALSE);return true;
 }
 bool patchAction(int a){
 if(a==500){patchPage=!patchPage;armed=focusJack=-1;status.clear();return true;}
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
