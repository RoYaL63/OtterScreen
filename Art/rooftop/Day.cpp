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

#define CITY
void roof(){
 blink(428,370,18,14,-1);blink(497,349,5,5,2);
 vapor(372,564,112,12,.85);
 double mag=.65*sin(4*T)+.35*sin(13*T),cyan=sin(5*T+1);
 for(int y=64;y<434;y++)for(int x=1000;x<1430;x++){
 auto p=src[y][x];
 double a=s((p[0]-p[1]-24.)/90.),b=s((p[1]-p[0]-47.)/100.);
 if(a>0)tone(x,y,mag*34*a,1,.33,.79);
 if(b>0)tone(x,y,cyan*30*b,.1,.84,1);
 }
 for(int y=574;y<H;y++)for(int x=975;x<W;x++){
 double edge=max(590+.113*(x-1100), x>1610?718.:0.);
 double m=s((y-edge)/24.)*s((x-974)/41.)*s((x-1129+.79*(760-y))/27.);
 if(x<1515)m*=s((1532-x)/21.);
 else m*=s((x-1598)/26.);
 if(!m)continue;
 double f=sin(.91*y+.07*x-22*T)+.63*sin(.34*y-.14*x+15*T);
 auto p=out[y][x];double a=s((p[0]-p[1]-24.)/83.),b=s((p[1]-p[0]-19.)/70.);
 tone(x,y,m*a*(mag*24+f*4),1,.25,.71);
 tone(x,y,m*b*(cyan*26+f*4),.19,.8,1);
 }
 double car=fract(T/tau+.157);car=.64*car+.36*motion::ease(car);
 double x0=700+876*car,y0=286-85*car+9*sin(2*T);
 double vis=s(car/.105)*s((1-car)/.18);
 for(int pass=0;pass<2;pass++)for(int y=258;y<288;y++)for(int x=837;x<=923;x++){
 double a=s((y-258)/6.)*s((288-y)/7.)*s((x-837)/22.)*s((923-x)/8.);
 if(!a)continue;
 double X=x0+x-890,Y=y0+y-274;
 int i=X,j=Y;double u=X-i,v=Y-j;
 for(int c=0;c<3;c++){
 double bg=src[258][x][c]*(288-y)/30.+src[288][x][c]*(y-258)/30.;
 double delta=a*(src[y][x][c]-bg);
 if(!pass){out[y][x][c]=round(src[y][x][c]-delta);continue;}
 for(int k=0;k<4;k++){
 auto &p=out[j+k/2][i+k%2][c];
 p=clamp(p+delta*vis*(k%2?u:1-u)*(k/2?v:1-v)+.5,0.,255.);
 } }}
 glow(x0-10,y0+1,13,3,vis*(56+8*sin(41*T)),1,.29,.8);
 glow(x0+21,y0,4,3,vis*74,.1,.67,1);
 for(int j=0;j<800;j++){
 double r=rnd(),x=235+1690*rnd();int speed=12+int(21*r);
 double y=fract(rnd()+speed*T/tau)*850-27;
 double slant=.047+.029*motion::wind(sec/60.-y*.000008,36,19);
 x-=slant*y+2*sin(3*T);
 double alpha=s((x-630)/98.)*s((1880-x)/80.);
 if(x<560)alpha=s((x-262)/60.)*s((555-x)/38.)*s((316-y)/41.)*s((y-165)/38.);
 double bottom=x<805?275:x<985?377:x<1500?572:340;
 alpha*=s((bottom-y)/36)*s((y-max(0.,172-.167*x))/18.);
 if(x>1510)alpha*=s((y-134)/51.);
 if(!alpha)continue;
 int len=6+int(18*r);
 for(int k=0;k<len;k++){
 double X=x+k*slant;int i=X,l=int(y)-k;if(l<0||l>=H)continue;
 double a=alpha*(.135+.30*r)*(1-k/double(len));
 blend(i,l,a*(1-X+i),214,235,255);blend(i+1,l,a*(X-i),164,203,255);
 }}
 for(int j=0;j<112;j++){
 double x=1008+rnd()*880,y=594+210*rnd();
 double time=fract(rnd()+T/tau*(24+j%17));
 double r=(2+19*time*(1.55-.55*time))*(.5+rnd()*.8);
 if(y<610+.118*(x-1130)|| (x>1580&&y<718) || (x<1100&&y>668))continue;
 double v=(1-time)*(1-time)*.68;
 for(int k=0;k<75;k++){
 double a=tau*k/75.,X=x+r*cos(a),Y=y+r*.153*sin(a);
 glow(X,Y,.91,.67,v*26*(1+.47*cos(3*a)),.88,.75,1);}
 glow(x,y,1.,1+4*exp(-15*time),125*exp(-14*time),.74,.81,1);
 }
 for(int j=0;j<6;j++){
 double x[]={1845,479,768,1546,340,1045},y[]={127,248,144,74,106,38};
 double t=fract(T/tau*(6+j)+.167*j);
 glow(x[j],y[j]+400*sq(max(0.,t-.47)),1.24,1.2+3.6*t,144*s(t/.34)*s((1-t)/.11),.62,.81,1);
 }
 lamp(209,143,87,9,.4);lamp(1069,540,59,11,1.3);lamp(1550,571,64,10,2.4);
 glow(742,396,76,108,5+3*sin(3*T),1,.75,.49);
}
#include "bird.h"
void bolt(double x0,double y0,double x1,double y1,double strength,int level){
 if(level==0){
 int n=ceil(hypot(x0-x1,y1-y0));
 for(int i=0;i<n;i++){
 double u=i/double(n),x=x0+(x1-x0)*u,y=y0+(y1-y0)*u;
 glow(x,y,.94,1.,strength*112,.78,.88,1);glow(x,y,5,4,strength*6,.53,.49,1);
 }
 return;}
 double mx=(x0+x1)/2+(rnd()-.5)*hypot(x1-x0,y1-y0)*.46,my=(y0+y1)/2;
 bolt(x0,y0,mx,my,strength,level-1);bolt(mx,my,x1,y1,strength*.91,level-1);
}
void events(){
 double z=sec-26.35;
 double light=s((z+.09)/.09)*exp(-max(0.,z)*4.3);
 if(light>.001){
 glow(1060,111,225,182,light*28,.67,.67,1);
 glow(1280,691,205,64,light*27,.58,.7,1);
 bolt(1090,-1,988,277,light*1.76,7);
 bolt(1056,69,1171,167,light*.55,5);
 bolt(1025,159,962,185,light*.42,4);}
 double color=s(z/.46)*s((12-z)/4.);
 if(color>0){
 glow(1255,264,49,82,28*color,.1,.76,1);
 for(int y=167;y<788;y++)for(int x=1190;x<1448;x++){
 double mask=0;
 if(y<339)mask=s((52-abs(x-1256))/24.)*s((y-173)/11.)*s((339-y)/22.);
 if(y>375&&y<578)mask=s((40-abs(x-1356))/25.);
 if(y>608)mask=s((55-abs(x-1360))/29.)*s((y-608)/25.);
 auto p=out[y][x];double k=.48*mask*color*s((p[0]-p[1]-10.)/65.);
 if(k>0)blend(x,y,k,p[1]*.82,min(255.,p[0]*1.09),min(255.,p[2]*1.3));
 }}
 birdFlight();
}
int main(int argc,char** argv){
 scene=7;FILE* file=fopen(argv[1],"rb");if(!file||fread(src,1,sizeof src,file)!=sizeof src)return 1;
 if(argc>3){fread(out,1,sizeof out,fopen(argv[3],"rb"));for(int y=475;y<580;y++)for(int x=589;x<706;x++){double a=s((1-oval(x,y,646,526,56,48))*3.6);for(int c=0;c<3;c++)src[y][x][c]=round(src[y][x][c]*(1-a)+a*out[y][x][c]);}}
 int n=argc>2?atoi(argv[2]):1;
 for(int index=0;index<1440;index+=n){
 exposure::frame(out,index,[&](double f){
 sec=f/24.;T=tau*fmod(f,480.)/480;memcpy(out,src,sizeof src);gen.seed(1923);


 if(scene==7)roof();
 gen.seed(4365);events();
 });
 }}
