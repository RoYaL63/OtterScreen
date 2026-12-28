#include "../sanctuary/light.h"
void animate(){
 stars(846,145,354,282);meteor(1188,154);
 glow(1702,129,120,87,9+4*sin(T),1,.68,.44);
 glow(584,181,137,118,(night?7:16)*(1+.45*cos(T)),1,.65,.36);
 for(int i=0;i<4;i++)glow(1134+14*i,601,3,2,43*(1+sin(4*T+i)),.35,.93,1);
 double u=(sec-25)/9;
 if(u>0&&u<1){
 double x=1434-634*u,y=116+241*u,a=sin(M_PI*u);
 glow(x,y,2,2,197*a);glow(x,y,8,2,56*a);glow(x,y,16,6,21*a);
 }}
