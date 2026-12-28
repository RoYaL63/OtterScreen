#include "../sanctuary/light.h"
void animate(){
 glitter(360,580,481,146);steam(1434,406);
 if(night){stars(469,6,309,146);swarm(285,443,506,185);meteor(808,16);}
 glow(700,320,117,65,10+5*cos(T),1,night?.88:.63,night?1:.27);
 double u=(sec-23)/9;
 if(u>0&&u<1)for(int i=0;i<85;i++){
 double lag=rnd(),v=motion::ease((u-.17*lag)/.83);
 double air=motion::wind(u*.48-.05*lag,36);
 double x=360+640*v+143*lag+29*air,y=420+41*rnd()+15*sin(8*v+i)-sin(M_PI*v)*(18+35*lag+16*air);
 glow(x,y,4,1,23*sin(M_PI*u),1,.72,.37);
 }}
