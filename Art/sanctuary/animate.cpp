#include "light.h"
void animate(){
 glitter(527,471,524,202);
 steam(1205,503);
 glow(1743,513,81,73,18+5*sin(7*T)+3*cos(19*T),1,.59,.22);
 if(night){swarm(213,400,768,210);meteor(1110,39);}
 // Petals slow as they touch the lake.
 for(int i=0;i<23;i++){
 double u=fract(rnd()+T/tau),v=.52*u+.48*motion::ease(u);
 double air=motion::wind(sec/40.-u*.04,31),roll=motion::wind(sec/40.,i,14);
 double x=1840-1101*v-441*rnd()+52*sin(13*u+i)+67*air+29*roll;
 double y=31+587*v+31*cos(9*u+i)+21*roll;
 double a=s(u*6)*s((1-u)*7);
 for(int j=-5;j<=5;j++)glow(x+j,y+j*sin(i+17*u+roll+.6*air),1.25,1.1+1.6*sq(cos(i+24*u)),a*(1-sq(j/6.))*48,1,.53,.74);
 }
 double t=(sec-26)/3;
 if(t>0&&t<1)for(int j=0;j<160;j++)glow(909+75*(1-sq(1-t))*cos(j*tau/160),565+13*(1-sq(1-t))*sin(j*tau/160),1.3,.8,24*sin(M_PI*t),.93,.89,.73);
}
