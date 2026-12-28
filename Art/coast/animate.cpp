#include "../sanctuary/light.h"
void animate(){
 glitter(660,432,461,223);glitter(1090,586,249,121);
 double r=cos(T*2);
 double k=pow(.5+.5*r,15);
 glow(1631,130,16,11,45+138*k,1,.89,.62);glow(1631,130,62,47,44*k,1,.76,.4);
 if(night){
 for(int i=1;i<652;i++)glow(1631-i,130+i*(.07+.15*sin(T*2)),1.1,5+i*.037,15*(1-i/652.)*(.44+.56*r),1,.9,.68);
 meteor(1162,51);
 }
 for(int j=0;j<4;j++){
 double u=(sec-23-j*.4)/12;
 if(u<=0||u>=1)continue;
 double v=.59*u+.41*motion::ease(u),air=motion::wind(sec/40.-.005*j,3,11);
 double phase=sec*(7.6+.24*j)+2*j+air;
 double flap=.18+.82*motion::ease(.5+.5*sin(14*u+j));
 double x=650+719*v+30*air,y=213-72*v+24*sin(7*v)+j*13+23*motion::wind(sec/40,j+3,12)+2*flap*cos(phase);
 for(int i=-12;i<=12;i++){
 double p=abs(i)/12.,v=y-7*p*flap*sin(phase-.85*p)-4*sin(p*M_PI)+i*air*.36;
 glow(x+i,v,1.09,1.22,67*sin(M_PI*u)*(1-p*.55),1,.96,.89);
 }}
}
