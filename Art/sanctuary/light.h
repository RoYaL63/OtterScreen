#include "motion.h"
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
 double rgb[]={r,g,b};for(int c=0;c<3;c++)out[y][x][c]=round(out[y][x][c]*(1-a)+rgb[c]*a);
}
void glow(double X,double Y,double w,double h,double a,double r=0.76,double g=.89,double b=1){
double col[]={r,g,b};
for(int y=max(0,int(Y-3*h));y<min(H,int(Y+3*h+1));y++)
for(int x=max(0,int(X-3*w));x<min(W,int(X+3*w+1));x++){
double k=a*exp(-sq((x-X)/w)-sq((y-Y)/h));
for(int c=0;c<3;c++)out[y][x][c]=min(255.,out[y][x][c]+k*col[c]+.5);}}
constexpr double tau=2*M_PI;
double T,sec; int scene;
mt19937 gen;
double rnd(){return gen()/4294967296.;}
double fract(double t){return t-floor(t);}
void tone(int x,int y,double k,double r=1,double g=1,double b=1){
 double col[]={r,g,b};for(int c=0;c<3;c++)out[y][x][c]=clamp(out[y][x][c]+k*col[c]+.5,0.,255.);
}
bool night;
void still(){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
 auto p=src[y][x];double r=p[0],g=p[1],b=p[2],l=.32*r+.48*g+.2*b;
 double warm=0;
 if(scene==1)warm=max(s(1-oval(x,y,1744,512,304,282)),s(1-oval(x,y,338,242,300,215)));
 if(scene==5)warm=s(1-oval(x,y,1630,133,132,91));
 if(scene==3)warm=s(1-oval(x,y,1702,126,320,250));
 if(scene==6)warm=s(1-oval(x,y,1474,414,335,283))*.44;
 if(night){
 double preserve=warm*.97;
 blend(x,y,1-preserve,.18*r+.12*l,.29*g+.19*l+3,.39*b+.34*l+12);
 }else{
 double sky=s((542.-y)/270.);
 tone(x,y,scene==3?26*sky+8:12*sky,.61,.85,1);
 }
 }
}
void glitter(int x0,int y0,int w,int h){
 for(int i=0;i<110;i++){
 double x=x0+w*rnd(),y=y0+h*rnd(),p=rnd()*tau;
 double gust=motion::wind(sec/40.+y*.001,7);
 double a=pow(.5+.5*cos((2+i%5)*T+p+gust),6);
 glow(x+4*sin(T+p)+6*gust,y+.6*gust,2+a*9,.74,a*(night?27:36),.85,.94,1);
 }}
void meteor(double x,double y){
 double f=sec-11;
 if(f<0||f>1.8)return;
 for(int i=0;i<110;i++){
 double u=f-.003*i;
 glow(x-222*u-14*u*u,y+68*u+11*u*u,1.56,1.15,65*s(u*4)*s((1.8-f)*2)*sq(1-i/110.),.74,.94,1);
 }}
void stars(int x0,int y0,int w,int h){
 for(int i=0;i<106;i++){
 double x=x0+w*rnd(),y=y0+h*rnd(),p=tau*rnd();
 double k=pow(.5+.5*sin(p+T*(1+i%4)+motion::wind(sec/40,i,11)),4);
 glow(x,y,1.1,1.1,25+72*k);
 if(i%13==0)glow(x,y,3,3,k*17);
 }}
void swarm(int x,int y,int w,int h){
 for(int j=0;j<24;j++){
 double a=tau*rnd(),b=x+rnd()*w+21*sin(T+a),c=y+rnd()*h+14*cos(2*T+a);
 b+=37*motion::wind(sec/40,j,9)+13*motion::wind(sec/40,90);
 c+=26*motion::wind(sec/40-.012,j+61,13);
 double k=pow(.5+.5*cos(a+T*(2+j%3)+motion::wind(sec/40,j+41)),4);
 glow(b,c,1.6,1.6,171*k,1,1,.46);glow(b,c,7,7,31*k,1,.84,.29);
 }}
void steam(int x,int y){
 for(int j=1;j<85;j++){
 double p=j/85.;
 double curl=motion::wind(sec/40-.064*p,11,23);
 glow(x-20*p+9*p*sin(10*p-4*T)+17*p*curl,y-j,2+6*p,1.1,(11+4*curl)*s(p/.2)*s((1-p)/.7),1,.95,.89);
 }}
void animate();
int main(int argc,char** argv){
 scene=atoi(argv[2]);night=string(argv[3])=="Night";
 auto fp=fopen(argv[1],"rb");if(!fp||fread(src,1,sizeof src,fp)!=sizeof src)return 1;
 memcpy(out,src,sizeof src);still();memcpy(src,out,sizeof src);
 for(int i=0;i<960;i++){
 sec=i/24.;T=tau*i/480;gen.seed(2027);memcpy(out,src,sizeof src);animate();fwrite(out,1,sizeof out,stdout);
 }}
