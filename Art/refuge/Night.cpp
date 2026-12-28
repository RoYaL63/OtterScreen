#include "../sanctuary/motion.h"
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
void resampleAt(int x,int y,double u,double v,double mix=1){
 u=clamp(u,0.,W-1.00001);v=clamp(v,0.,H-1.00001);
 int i=u,j=v;u-=i;v-=j;
 for(int c=0;c<3;c++){
 auto row=[&](int a){return src[a][i][c]+u*(src[a][i+1][c]-src[a][i][c]);};
 double p=row(j)*(1-v)+v*row(j+1);
 out[y][x][c]=round(src[y][x][c]+mix*(p-src[y][x][c]));
 }}
void lamp(double x,double y,double rad,double amt,double phase){
 double a=amt*(.43+.17*motion::wind(sec/60.,int(phase*41),59)+.28*sin(23*T+phase+.7*sin(41*T))+.16*cos(58*T+phase)+.1*sin(79*T+.8*phase)+.24*sin(5*T+phase));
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
void breathe(int x0,int y0,int w,int h,double phase){
}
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
void north(){
 double gust=motion::wind(sec/60.,14,13);
 for(int y=0;y<385;y++){
 for(int x=583;x<W;x++){
 double top= min(196+.51*(x-740),min(227+.33*abs(x-1654),260+.243*(x-800)));
 top=min(top,319-.39*(x-1350)+.5*max(0,x-1630));
 double m=s((top-y)/54)*s((x-589)/100.);
 if(m==0)continue;
 auto p=out[y][x];double light=max(0.,double(p[1])-p[0]-19);
 double k=m*light*(.17*sin(.016*x+3*T)+.105*cos(.046*x+5*T+.85*gust)+.052*sin(.107*x+.018*y+7*T));
 tone(x,y,k*.7*s((double(p[1])-p[0]-36)/50),.22,1,.72);
 }}
 for(int y=460;y<743;y++)for(int x=867;x<W;x++){
 double edge=min(545+.34*max(0,x-952),min(665+.26*abs(x-1407),654+.29*abs(x-1824)));
 double m=s((edge-y)/24)*s((y-460)/28.)*s((x-866)/22.);
 if(m==0)continue;
 double dx=sin(.028*x+.54*y-11*T)+.67*sin(.064*x+.28*y-7*T);
 double v=sin(.35*y-.03*x+8*T+dx*.7);
 auto p=out[y][x];double light=max(0.,double(p[1])-p[0]-20);
 tone(x,y,m*(light*(.14*sin(.016*x+3*T+.011*(y-500))+.048*dx)+2.6*v),.34,1,.84);
 }
 for(int i=0;i<36;i++){double a=fract(i/36.-T/tau* -5),x=467+32*a*motion::wind(sec/60.-.045*a,14,13)+66*s(a/.66)+12*sin(a*7-4*T)-16*a;
 glow(x,108-122*a,8+14*a,5+9*a,3.8*(1-a)*s(a/.14),.9,.9,1);}
 breathe(463,473,158,132,.3);blink(445,349,18,16,-2);blink(507,326,7,6,2);
 lamp(190,617,94,15,0);lamp(241,417,52,22,1.3);lamp(296,330,170,6,.5);
 for(int i=0;i<62;i++){
 double x=rnd()*(W+150)-75,y=rnd(),b=rnd()*tau;int speed=1+int(4*rnd());
 double p=fract(y+speed*T/tau);
 x+=33*motion::wind(sec/60.-.022*p,14,13)+22*motion::wind(sec/60.,i,21)+25*sin(T*2+b)+12*cos(5*T+b*3)+63*p;
 double Y=p*(H+16)-8+12*gust*sin(M_PI*p);
 double bright=40+85*rnd();if(x<0||x>=W||Y<0||Y>=H)continue;
 double mask=1-s((1-oval(x,Y,433,409,186,148))*4);
 double z=.48+speed*.22;
 glow(x,Y,z,z*1.24,mask*bright*(.74+.22*sin(b+T*4)),.89,.96,1);}
}
#define OTHER

#define CITY

void events(){
 double a=s((sec-1)/5)*s((16-sec)/6);
 if(a>0){
 for(int y=0;y<330;y++)for(int x=610;x<1840;x++){
 auto p=out[y][x];
 double edge=s((290-.39*max(x-1380,0)-y)/40.)*s((202+.24*max(0,x-820)-y)/39.);
 double v=sin(.009*x+.85*sec+.011*y);
 double z=s((x-610)/180.)*s((1840-x)/190.)*s((p[1]-p[0]-36.)/68.);
 double crest=129+61*sin(x*.0061+sec*.38)-y;
 double k=a*z*edge*(.4+.6*sq(.5+.5*v))*(.56+.44*exp(-sq(crest/100)));
 double l=p[1];
 tone(x,y,l*k,1.56,-.44,.29);
 }
 for(int y=460;y<711;y++)for(int x=904;x<1740;x++){
 auto p=out[y][x];double k=a*s((p[1]-p[0]-20.)/60)*s((y-460)/40.)*(.54+.35*sin(.009*x+.85*sec-.012*y));
 tone(x,y,k*p[1],1.28,-.38,.36);
 }}
 double snowfall=s((sec-17)/6)*s((34-sec)/5);
 if(snowfall>0)for(int j=0;j<175;j++){
 double u=rnd(),b=rnd()*tau,x=rnd()*1050,y=fract(rnd()+sec*(.091+.18*u))*838-15;
 x+=28*motion::wind(sec/60.-y*.00003,14,13)+12*motion::wind(sec/60.,j,28)+24*sin(b+.7*sec)-.09*y;
 glow(x,y,.76+u,.95+u,snowfall*(52+65*u)*s((oval(x,y,460,403,168,113)-.8)*4),.84,.93,1);}
 if(sec>15&&sec<32){
 for(int j=0;j<396;j++){
 double b=rnd(),h=rnd(),v=rnd(),w=rnd(),x=91+77*b;
 double y=262-1.02*x-23*h+5*sin(.16*x)+4*cos(41*b);
 double t=sec-26.1-.19*b-.24*v;
 double build=s((sec-16-6*w)/4);
 double slide=3*s((t+.26)/.26)+sq(max(0.,t))*(158+92*v);
 x-=min(28.,slide)*.4+max(0.,slide-28)*(.06+.34*h);y+=slide*(1+.35*b)+8*max(0.,t)*v;
 double r=(1.25+3.7*w)*build*(1-.64*s((t-.36)/.83));
 if(r<.1||x<-10||y>410)continue;
 for(int l=max(0,int(y-r-2));l<=y+r+2;l++)for(int i=max(0,int(x-r-2));i<=x+r+2;i++){
 double m=build*s((r+.7-hypot(i-x,l-y))/1.2)*s((398-y)/77.);
 double luma=.98-.22*h+.08*(y-l)/r-.055*w;
 blend(i,l,m*(.54+.35*s(t*3)),216*luma,179*luma,182*luma);}
 }
 for(int j=0;j<165;j++){
 double t=sec-26.48-.65*rnd(),x=68+93*rnd(),y=266-1.04*x;
 double vx=120*rnd()-63,vy=rnd()*140-75,k=rnd();
 if(t>0&&t<1.6)glow(x+t*vx/(1+.24*t)+9*t*t*sin(k*6),y+vy*t+185*t*t,1+1.6*k,1.4+2*k,41*s((1.6-t)/1.1)*s(t/.13),.96,.89,1);}
 }
 if(sec>45&&sec<49){
 double t=sec-45.5;
 for(int j=0;j<146;j++){
 double u=t-.0028*j;
 if(u<0||u>1.55)continue;
 double x=1483-320*u-24*u*u,y=21+147*u-11*u*u;
 double k=s(u/.19)*s((1.55-u)/.48)*sq(1-j/146.);
 glow(x,y,1.58,1.08,101*k,1,.84,.83);glow(x,y,4.2,3.8,7*k,1,.48,.61);
 }}
}

int main(int argc,char** argv){
 scene=2;FILE* file=fopen(argv[1],"rb");if(!file||fread(src,1,sizeof src,file)!=sizeof src)return 1;
 int n=argc>2?atoi(argv[2]):1;
 for(int f=0;f<1440;f+=n){
 sec=f/24.;T=tau*(f%480)/480;memcpy(out,src,sizeof src);gen.seed(1923);
 if(scene==2)north();


 gen.seed(4365);events();
 fwrite(out,1,sizeof out,stdout);
 }}
