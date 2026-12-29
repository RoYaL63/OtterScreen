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
constexpr double tau=2*M_PI;
double T,sec; int scene;
mt19937 gen;
double rnd(){return gen()/4294967296.;}
double fract(double t){return t-floor(t);}
void tone(int x,int y,double k,double r=1,double g=1,double b=1){
 double col[]={r,g,b};for(int c=0;c<3;c++)out[y][x][c]=clamp(out[y][x][c]+k*col[c]+.5,0.,255.);
}
void resampleAt(int x,int y,double u,double v,double mix=1){
 u=clamp(u,0.,W-1.00001);v=clamp(v,0.,H-1.00001);
 int i=u,j=v;u-=i;v-=j;
 for(int c=0;c<3;c++){
 auto row=[&](int a){return src[a][i][c]+u*(src[a][i+1][c]-src[a][i][c]);};
 double p=row(j)*(1-v)+v*row(j+1);
 out[y][x][c]=round(src[y][x][c]+mix*(p-src[y][x][c]));
 }}
void lamp(double x,double y,double rad,double amt,double phase){
 double a=amt*exposure::flame(sec,phase);
 glow(x,y,rad,rad*1.12,a,1,.54,.18);
 glow(x,y,rad*.41,rad*.55,a*1.3,1,.8,.42);
}
void vapor(int x0,int y0,int length,double w,double scale){
 for(int i=1;i<=length;i++){
 double p=double(i)/length;
 double shift=17*p*motion::wind(sec/60.-.04*p,24,31)+w*p*(.63*sin(6*T-6*p)+.31*cos(9*T-p*11)+.34*sin(3*T));
 double xx=x0+scale*(sin(9*p-4*T)*(.16+.84*p)*13-15*p)-shift*.6;
 glow(xx,y0-i,3+6*p,1.18,10*s(p/.1)*s((1-p)/.84)*(.7+.3*sin(5*T-10*p)),1,.9,.8);
 }}

void blink(int cx,int cy,double w,double h,double tilt){
 double times[]={3.8,11.4,17.4};
 double b=0;
 for(double z:times){double q=fmod(sec,20.)-z-.19*scene-.52*motion::wind(sec/60.,int(z));b+=s((q+.15)/.13)*s((.23-q)/.21);}
 if(b<.001)return;
 for(int x=cx-int(w)-2;x<=cx+int(w)+2;x++){
 double u=(x-cx)/w;
 if(abs(u)>=1)continue;
 double f=1-u*u,base=cy+tilt*u,upper=base-h*f,lower=base+.25*h*f;
 double lid=upper+(lower-upper)*b;
 for(int y=cy-30;y<cy+20;y++){
 double m=s(f*6);
 if(y<lid&&y>upper-12) resampleAt(x,y,x,y-(lid-upper)*s((y-upper+12)/(lid-upper+12)),m);
 else if(y>=lid && y<=lower && b<.997)resampleAt(x,y,x,upper+(y-lid)/(1-b),m);
 if(abs(y-lid)<1.9)blend(x,y,b*m*s((1.85-abs(y-lid))/1.3),22,10,9);
 }}}
double fall(double x,double a,double b){return s((x-a)/(b-a));}

#define OTHER
void library(){

 blink(515,312,17,12,-2.5);blink(593,291,6,6,4);
 vapor(291,549,132,13,1);
 double sun=.5+.3*cos(T)+.19*sin(3*T);
 double lumin[2300],shade[2300];
 for(int i=0;i<2300;i++){
 double q=i+8*sin(2*T+i*.017)+12*cos(T+.8);
 lumin[i]=sin(.054*q)+.55*sin(.131*q+3*T)+.35*cos(.24*q-4*T);
 shade[i]=sin(.033*q+T)+.34*sin(.107*q-2*T)+.27*cos(.149*q+T);
 }
 for(int y=0;y<765;y++)for(int x=893;x<1918;x++){
 double k=0;
 if(y<560){
 double m=s((x-960)/190.)*s((1510-x)/65.)*s((560-y)/140.)*s(y/135.);
 double d=(x+1.12*y-1675)*.0046;
 k=m*max(0.,1-d*d)*(24*(sun-.45)+7.1*lumin[int(x+.67*y)]);
 if(x>1480&&y<487){
 auto p=src[y][x];double mask=s((x-1480)/72.)*s((p[1]-86.)/65)*s((1880-x)/45.)*s((487-y)/55.);
 k+=mask*(10*shade[x+y/2]+7*lumin[1200+y]+15*(sun-.5));
 }}
 else{
 double mask=s((x-893)/130.)*s((y-560)/36.)*s((758-y)/76.)*s((1870-x)/150.)*s((src[y][x][0]-95.)/98.);
 k=mask*(21*(sun-.5)+8*lumin[int(x+.47*y)]+6*shade[y]);
 }
 if(abs(k)>.5)tone(x,y,k*.65,.46,.68,1);
 }
 for(int i=0;i<5;i++){
 double q=fract(.41*i+T/tau);
 double x=1574+221*fract(.394*i)+36*sin(8*q+i),y=36+399*(.64*q+.36*motion::ease(q))+14*motion::wind(q,i);
 double angle=.72*sin(q*15+i),xx=cos(angle),yy=sin(angle);
 for(int j=-7;j<=7;j++){
 double a=j/7.,r=2.1*(1-a*a)*(.53+.45*cos(q*19+i));
 glow(x+j*xx,y+j*yy,.71,.55+r,s(q/.14)*s((1-q)/.21)*max(0.,1-a*a)*35,1,.57,.07);
 }}
 for(int j=0;j<320;j++){
 double a=rnd(),b=rnd(),p=rnd()*tau,v=.60+1.25*rnd();
 double y=80+465*b+39*sin(T+p)+6*cos(4*T+p)+18*motion::wind(sec/60.,j,12);
 double x=1502-0.8*y+315*a+33*cos(T+p)+8*sin(3*T+p)+23*motion::wind(sec/60.-b*.039,1,16);
 double d=(x+1.13*y-1687)*.0048;
 double l=pow(.5+.5*cos((2+j%5)*T+2*p),2)*max(0.,1-d*d)*s((555-y)/90)*s((1520-x)/70)*s((y-75)/58);
 if(l>.02){glow(x,y,v,v,155*l,.61,.8,1);glow(x,y,3*v,3*v,22*l,1,.69,.19);}
 }
 for(int j=0;j<29;j++){
 double p=rnd()*tau,x=360+550*rnd()+29*sin(T+p),y=195+433*rnd()+33*sin(2*T+p);
 double l=pow(.5+.5*cos((2+j%4)*T+p),3)*s((oval(x,y,560,426,222,189)-1)*6);
 glow(x,y,1.3,1.3,92*l,1,.82,.39);
 }
 lamp(134,522,108,24,1);lamp(523,204,36,16,2);lamp(1182,423,27,19,3);lamp(1055,348,30,17,4);lamp(965,290,25,18,5);lamp(920,34,41,20,6);lamp(1310,368,27,18,7);
 for(int i=0;i<27;i++){
 double r=i/27.;glow(131+2.3*sin(19*T+r*2)*r+1.6*cos(29*T)*r,534-i*(1+.1*sin(27*T+.44*sin(9*T))),5.4-4.1*r,1.6,56*(1-r),1,.76,.39);}
}
#define CITY

constexpr bool night=true;
#include "squirrel.h"
void butterfly(double X,double Y,double flying,double k,double angle){
 double phase=sec*13.4+1.1*motion::wind(sec/60.,18,34)+.9*sin(2.4*sec)+.44*sin(4.3*sec);
 double rest=.59-.18*(exp(-sq((sec-24.64)/.2))+exp(-sq((sec-45.46)/.22)))+.14*sin(1.33*sec)+.09*cos(.71*sec);
 double aperture=rest*(1-flying)+flying*(.68+.29*cos(phase));
 double co=cos(angle),si=sin(angle);
 // Smaller in the distance. Warm bounced light on the lower wings.
 double scale=.69+.064*s((Y-150)/221.);
 k*=night?.77:.82;
 for(int y=max(0,int(Y)-32);y<min(H,int(Y+33));y++)
 for(int x=max(0,int(X)-32);x<min(W,int(X+33));x++){
 double u=(x-X)*co+(y-Y)*si,v=-(x-X)*si+(y-Y)*co;
 u/=scale;v/=scale;
 double d=abs(u)/(aperture*(1+.11*(u>0?1:-1)*sin(sec*3))),j=v+d*(.54-aperture*.49)+.004*d*d*sin(phase-.42-.034*d)*flying;
 double f=hypot((d-12)/12.4,(j+4+.14*d)/9.3);
 double g=hypot((d-9)/9.2,(j-7+.05*d)/7.9);
 double r=min(f,g);
 if(r<1.09){
 double a=s((1.08-r)*8),m=s((.89-r)*8)*(.82+.18*cos(15*atan2(j,d)+.12*d));
 double dots=s((r-.78)*19)*s((1-r)*23)*pow(.5+.5*cos(d*1.52+j*.85),8);
 double warm=s((v+7)/17.)*(night?.36:1.);
 blend(x,y,k*a,25+68*m+48*warm+98*dots,40+122*m+56*dots,45+137*m-34*warm+39*dots);}
 double body=s((1.24-hypot(u/1.58,v/7.9))*3);
 if(v<-4&&v>-12)body=max(body,s((.88-abs(abs(u)+.54*(v+4)))*1.5));
 blend(x,y,body*k,39,23,14);
 }}
void events(){
 squirrel();
 if(sec<.2||sec>55)return;
 double t=sec-7.15,p=sec-25;
 // The shelf book springs back after the butterfly releases its weight.
 double lean=13*motion::spring(t,6.6,4.7)*(1-motion::spring(p,6.8,5.2));
 lean=max(0.,lean)*s((1.6-p)/.4);
 if(lean>.005)for(int y=123;y<195;y++)for(int x=718;x<774;x++){
 double dx=lean*s((192-y)/64.)*.44+lean*(192-y)/110.;
 double i=x+dx,j=y-.13*lean*(768-x)/20.;
 if(x>731&&x<771&&y>133+.11*(x-758)&&y<190+.34*(x-758))blend(x,y,s(lean/3),39,18,8);
 double a=s((i-732)/5)*s((771-i)/1.3)*s((j-131-.18*(i-758))/2)*s((190+.34*(i-758)-j)/2);
 if(a>0){
 int U=i,V=j;double du=i-U,dv=j-V;
 for(int c=0;c<3;c++){
 auto l=[&](int row){return src[row][U][c]*(1-du)+src[row][U+1][c]*du;};
 out[y][x][c]=round(out[y][x][c]*(1-a)+a*(l(V)*(1-dv)+l(V+1)*dv));}
 }}
 // Start beyond the right edge with a nonzero horizontal velocity.
 double u=clamp((sec-.2)/6.95,0.,1.);
 double A=u+u*u-u*u*u,B=s((sec-24.65)/3.7),C=s((sec-45.5)/8.1);
 double f=sin(M_PI*A),g=sin(M_PI*B),h=sin(M_PI*C);
 double fly=s((f+g+h)*3.9);
 double x=2006-1243*A-lean*(1-B)-54*B+1325*C+f*35*sin(3*sec)+g*93+h*37*sin(sec*2);
 double y=238-109*A+245*B-270*C+f*(62+32*cos(3*sec))+g*16*cos(sec*4)+h*(43+49*sin(2.4*sec));
 double phase=sec*13.4+1.1*motion::wind(sec/60.,18,34)+.9*sin(2.4*sec)+.44*sin(4.3*sec);
 double k=1;
 double lift=exp(-sq((sec-24.65)/.19))+exp(-sq((sec-45.5)/.22));
 x+=fly*27*motion::wind(sec/60.,37,41);
 y+=fly*23*motion::wind(sec/60.-.005,11,48)+2.4*lift;
 double bank=.09+.07*sin(1.55*sec)+fly*(.27*sin(3*sec)+.83*(h-f)-.3*g+.14*cos(4.8*sec));
 butterfly(x+2*fly*sin(phase*.5),y+fly*(1.3*sin(phase-.74)+3.6*sin(sec*5.2)),fly,k,bank);
 for(int i=1;i<=38;i++){
 double q=rnd(),b=rnd()*tau;
 double a=exp(-sq((sec-28.6-q*.82)/1.05))+exp(-sq((sec-46.5-q)/1.1));
 if(a>.003){double height=sec<40?sec-27:sec-45;
 glow(705+cos(b)*q*32*height,372-33*q*height,1.12,1.2,116*q*a,1,.76,.35);}
 }
}

int main(int argc,char** argv){
 scene=4;FILE* file=fopen(argv[1],"rb");if(!file||fread(src,1,sizeof src,file)!=sizeof src)return 1;
 int n=argc>2?atoi(argv[2]):1;
 for(int index=0;index<1440;index+=n){
 exposure::frame(out,index,[&](double f){
 sec=f/24.;T=tau*fmod(f,480.)/480;memcpy(out,src,sizeof src);gen.seed(1923);

 if(scene==4)library();

 gen.seed(4365);events();
 });
 }}
