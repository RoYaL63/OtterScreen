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
void blend(int x,int y,double a,double r,double g,double b){
 double rgb[]={r,g,b};for(int c=0;c<3;c++)out[y][x][c]=exposure::channel(out[y][x][c]*(1-a)+rgb[c]*a);
}
void glow(double X,double Y,double w,double h,double a,double r=0.76,double g=.89,double b=1){
double col[]={r,g,b};
for(int y=max(0,int(Y-3*h));y<min(H,int(Y+3*h+1));y++)
for(int x=max(0,int(X-3*w));x<min(W,int(X+3*w+1));x++){
double k=a*exp(-sq((x-X)/w)-sq((y-Y)/h));
for(int c=0;c<3;c++)out[y][x][c]=exposure::channel(out[y][x][c]+k*col[c]);}}
#include "passage.inc"
int main(){
fread(src,1,sizeof src,fopen("river.rgb","rb"));
for(int index=0;index<960;index++){
exposure::frame(out,index,[&](double f){
memcpy(out,src,sizeof src);
double t=f*2*M_PI/480;
for(int y=3;y<130;y++)for(int x=816;x<1398;x++){
if(src[y][x][0]<65||src[y][x][0]<=src[y-2][x][0]+42||y>118)continue;
double pulse=pow(.5+.5*cos((3+x%6)*t+x*.52+y),5);
glow(x,y,1.8,1.8,54*pulse);
}
double p=(f-287)/24.;
if(p>=0&&p<1)for(int i=0;i<86;i++){
 double q=p-i*.0029;
 glow(1184-310*q,34+98*q,1.2,.95,68*sq(1-i/86.)*s(q*6)*s((1-p)*3));}
for(int y=420;y<804;y++)for(int x=776;x<1402;x++){
 double l=src[y][x][0],v=src[y][x][2];
 if(y<598&&x<931){
 double m=s((x-776)/28.)*s((931-x)/45.)*s((y-422)/27.)*s((598-y)/36.);
 }else if(y>598&&y<748&&x>=885&&(x<947||x>1305||y>684)&&v>l+26&&l>61){
 double phase=atan2((y-649)*4.3,x-1120);
 blend(x,y,.23*s((l-61)/66)*sq(.5+.5*sin(phase*10+.56*sin(t*2)+.04*x)),230,252,255);
 }}
for(int n=0;n<27;n++){
 double z=(n+.5)/27.,y=425+210*z*z,x=817+(7+64*z)*sin(2.4*n)+12*sin(12*z)+5*sin(2*t+n)+3*motion::wind(f/960.,n);
 double a=(.5+.5*cos((2+n%4)*t+n*7.9))*(1-z);
 for(int j=-22;j<=22;j++)glow(x+j,y+.66*sin(.12*j+3*t+n),1,.7+z,9*a*exp(-sq(j/(6+9*z))),.57,.82,1);
}
for(int j=0;j<2;j++)for(int h=1;h<89;h++){
double p=h/89.,q=7*t-8*p+j*3.1;
double x=1144+j*7-46*p+14*p*motion::wind(f/960.-p*.053,27,19)+sin(q)*(2+7*p)+3*sin(4*t-13*p);
glow(x,549-h,1.35+4*p,1.25,28*(1-p)*s(h/10.)*(.65+.35*sin(q+1)));}
mt19937 g(752);
for(int j=0;j<42;j++){
 double X=j%2?175+g()%484:1370+g()%416,Y=300+g()%253,A=g()%628*.01;
 if(j<9){X=450+g()%280;Y=498+g()%222;}
 if(j>36){X=944+g()%155;Y=420+g()%122;}
 X+=27*motion::wind(f/960.,j,11)+21*sin(t+A)+8*sin(3*t+2*A);Y+=14*motion::wind(f/960.-.015,j+2,9)+18*sin(2*t+A)+7*cos(3*t-A);
 double l=pow(.5+.5*sin(A+(3+j%4)*t+.8*cos(t*2+j)),2.3),r=1.1+.36*(j%4);
 glow(X,Y,r*6,r*6,17*l,1,.75,.1);glow(X,Y,r*2.7,r*2.7,51*l,1,.81,.13);
 glow(X,Y,r,r,282*l,1,.95,.42);
 if(j>36)glow(X,Y+2*(571-Y),2,7,30*l,1,.78,.26);
}
event(f/24.);
});
}}
