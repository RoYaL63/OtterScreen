#pragma once
#include "shore.h"
namespace shore {
// The sloop crosses the horizon once in 80 s. The otter and the headland
// are in front of it. Sample those two contours in the original panorama.
double clearWater(double x,double y){
 double fur=469+max(0.,419-y)*.57+max(0.,y-448)*.28;
 double cliff=1267-.47*(y-418)-7*s((y-418)/6.);
 return s((x-fur)/2.3)*s((cliff-x)/2.);
}
void boat(){
 double turn=tau*sec/80.;
 double x=433+862*sec/80.+7*sin(2*turn)+2.4*sin(5*turn);
 if(x<443||x>1294)return;
 double wave=sin(21*turn+.4*sin(9*turn));
 double y=444.1+.68*wave+1.32*sin(turn);
 double roll=.092+.041*sin(13*turn)+.023*sin(22*turn+1.4);
 double wind=motion::wind(sec/80.,38,14);
 double z=.92+.05*sin(turn-.52);
 double opacity=(night?.66:.78)*(.92-.19*bell((x-690)/114.));
 // Draw in boat coordinates then mask the small hull and both sails together.
 int left=int(x)-43,top=407;
 static B water[58][66][3];
 for(int j=0;j<58;j++)memcpy(water[j],out[top+j]+left,sizeof water[j]);
 auto deck=[&](double u,double v){return P{x,y}+P{u*z,v*z}.turn(roll);};
 Ink hull=night?0x0b1c2f:0x493534,rim=night?0x8fa9bd:0xffdfa4;
 for(int i=1;i<=38;i++){
  double k=1-i/39.,h=.75*sin(i*.88-37*turn);
  fleck(x-i,y+1+h,.66*k,rim);
  fleck(x-i,y+3+1.2*h,.39*k,rim);
 }
 // Short, broken highlights in the wake. Keep the sea itself untouched.
 for(int i=0;i<27;i++){
  double v=grain(i,517),h=29*turn+3*i;
  double xx=x+9*sin(i*8.6)+1.2*sin(h)-3*v;
  fleck(xx,y+2+8*v+.36*sin(h),.47*(1-v),i%2?hull:rim);
 }
 pen(deck(-12,-3),deck(12,-2.8),1.75,1.25,hull);
 pen(deck(-9,-1.7),deck(9,-1.25),1.26,.86,hull);
 pen(deck(-12,-4.58),deck(14,-4.6),.61,.58,rim);
 pen(deck(-1,-3),deck(-1,-30),.68,.37,hull);
 // Rounded leeches change camber in gusts. Both sails heel with the mast.
 for(int j=0;j<24;j++){
  double f=j/24.;
  double bend=sin(M_PI*f)*(.86+.49*wind);
  P a=deck(-2,-5.7-j),b=deck(-2-10.4*(1-f)-bend,-5.7-j+1.1*(1-f));
  pen(a,b,.72,.74,night?0x748ea9:0xe9a762);
  pen(b,b+P{.38,-.21},.61,.54,rim);
  if(j<20){
   P c=deck(1,-5.7-j),e=deck(1+11*(1-j/20.)+bend,-5.7-j-.49);
   pen(c,e,.74,.72,night?0x9caec2:0xffedc1);
  }
 }
 pen(deck(-.7,-28),deck(13,-4.6),.4,.33,hull,.59);
 pen(deck(-1,-29),deck(-5,-28+.5*wave),.63,.19,0xc65837);
 if(night){
  glow(x-6,y-5.8,2.1,1.4,61,1,.59,.22);
  ovalMark(deck(-6,-5.4),.96,.97,0,0xffce70,.96);
 }
 for(int j=0;j<58;j++)for(int i=0;i<66;i++){
  auto p=water[j][i];double k=opacity*clearWater(left+i,top+j);
  if(memcmp(p,out[top+j][left+i],3))blend(left+i,top+j,1-k,p[0],p[1],p[2]);
 }
}
}
