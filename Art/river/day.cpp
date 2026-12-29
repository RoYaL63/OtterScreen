#include "../sanctuary/motion.h"
#include "../sanctuary/exposure.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <random>
using namespace std;
constexpr int W=1942,H=809;
using B=unsigned char;
B src[H][W][3],out[H][W][3],face[320][320][3];
double sq(double x){return x*x;}
double s(double x){x=clamp(x,0.,1.);return x*x*(3-2*x);}
double oval(double x,double y,double a,double b,double w,double h){return sqrt(sq((x-a)/w)+sq((y-b)/h));}
double bank[][2]={{0,900},{500,800},{610,695},{590,660},{577,647},{707,594},{667,562},{530,534},{454,502},{625,494},{592,453},{757,438},{801,410},{950,421},{1090,457},{1152,445},{1300,461},{1465,485},{1420,538},{1536,563},{1760,584},{1942,585}};
double water[H][W],body[H][W],radius[H][W];
void glow(double X,double Y,double w,double h,double a){
for(int y=max(0,int(Y-3*h));y<min(H,int(Y+3*h+1));y++)
for(int x=max(0,int(X-3*w));x<min(W,int(X+3*w+1));x++){
double k=a*exp(-sq((x-X)/w)-sq((y-Y)/h));
for(int c=0;c<3;c++)out[y][x][c]=exposure::channel(out[y][x][c]+k*(1-.23*c));}}
#include "sky.inc"
#include "day.inc"
int main(){
fread(fish,1,sizeof fish,fopen("koi.rgba","rb"));
fread(src,1,sizeof src,fopen("still.rgb","rb"));
int birds[][4]={{686,697,184,190},{720,732,202,210},{743,766,188,197},{774,795,210,218},{1023,1033,255,260},{1012,1025,262,271},{993,999,271,278},{998,1005,280,286},{961,972,293,300},{972,984,290,297}};
for(auto &box:birds)for(int y=box[2];y<=box[3];y++)for(int x=box[0];x<=box[1];x++){
 double a=(x-box[0]+1.)/(box[1]-box[0]+2);
 for(int c=0;c<3;c++)src[y][x][c]=round(src[y][box[0]-1][c]*(1-a)+src[y][box[1]+1][c]*a);
}
for(int index=0;index<960;index++){
exposure::frame(out,index,[&](double f){
memcpy(out,src,sizeof src);
f=fmod(f,480.);
double t=f*6.283185307/240,drift=0,bob=0,rot=0,breath=0;
sky(t*.5);
for(int y=592;y<752;y++)for(int x=838;x<1402;x++){
 double a=x-1120,b=y-649+.046*a,r=hypot(a,b*4.3);
 if(r<184 || r>450 || (y<676 && x>955 && x<1296) || (y<646 && x>932 && x<1308))continue;
 double foam=s((src[y][x][0]-src[y][x][2]-10.)/57)*s((src[y][x][1]-100.)/36);
 if(!foam)continue;
 double theta=atan2(b*4.3,a);
 double slide=.074*sin(t+.011*r)+.034*sin(1.5*t-.016*r);
 double f1=pow(.5+.5*cos(8*(theta+slide)+.054*r),3);
 double f2=pow(.5+.5*cos(5*(theta+slide)-.032*r),2);
 double shine=foam*(.21+.18*f1+.09*f2);
 blend(x,y,shine,255,249,238);
}
for(int j=0;j<2;j++)for(int h=1;h<89;h++){
double p=h/89.,q=4*t-8*p+j*3.1;
double x=1144+drift+80*rot+j*7-46*p+14*p*motion::wind(f/480.-p*.053,27,19)+sin(q)*(2+7*p)+3*sin(2*t-13*p);
glow(x,549+bob+rot*42-breath*1.65-h,1.35+4*p,1.25,33*(1-p)*s(h/10.)*(.65+.35*sin(q+1)));}
mt19937 g(72);
for(int j=0;j<75;j++){
double p=g()%1000*.001,X=792+(int(g()%201)-100)*(.32+p),Y=420+156*p,A=g()%628*.01;
double l=pow(.5+.5*sin(A+(3+j%5)*t),7);
glow(X+5*sin(t+A),Y+1.4*sin(3*t+A),2+10*l,.68+p*.55,50*l*(1-.68*p));}
for(int j=0;j<6;j++){
double X=j%2?175+g()%430:1360+g()%435,Y=235+g()%219,A=g()%628*.01;
X+=20*motion::wind(f/480.,j,13)+22*sin(t+A);Y+=14*motion::wind(f/480.-.015,j+2,9)+15*sin(2*t+A)+6*cos(3*t-A);
double l=pow(.5+.5*sin(A+(2+j%3)*t),3);
glow(X,Y,5,5,22*l);glow(X,Y,1.45,1.4,104*l);}
event((f+(index>=480?480:0))/24.);});
}}
