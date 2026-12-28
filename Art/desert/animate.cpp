#include "../sanctuary/light.h"
void animate(){
 glitter(360,580,481,146);steam(1434,406);
 if(night){stars(469,6,309,146);swarm(285,443,506,185);meteor(808,16);}
 glow(700,320,117,65,10+5*cos(T),1,night?.88:.63,night?1:.27);
 double u=(sec-23)/9;
 if(u>0&&u<1)for(int i=0;i<85;i++){
 double x=360+640*u+143*rnd(),y=420+41*rnd()+15*sin(8*u+i);
 glow(x,y,4,1,23*sin(M_PI*u),1,.72,.37);
 }}
