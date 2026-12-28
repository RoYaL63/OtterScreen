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

#define OTHER

#define CITY
void roof(){
 breathe(430,474,80,74,1.1);blink(428,370,18,14,-1);blink(497,349,5,5,2);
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
struct Bird{
 double x,y,scale,slope,alpha;
 void shape(double X,double Y,double w,double h,double ang,int color,double opacity=1){
 double co=cos(ang+slope),si=sin(ang+slope);
 double xx=x+scale*(X*cos(slope)-Y*sin(slope)),yy=y+scale*(Y*cos(slope)+X*sin(slope));
 w*=scale;h*=scale;
 double rx=abs(co)*w+abs(si)*h+2,ry=abs(si)*w+abs(co)*h+2;
 for(int l=max(0,int(yy-ry));l<min(H,int(yy+ry+1));l++)for(int i=max(0,int(xx-rx));i<min(W,int(xx+rx+1));i++){
 double u=((i-xx)*co+(l-yy)*si)/w,v=((l-yy)*co-(i-xx)*si)/h,r=u*u+v*v;
 if(r>2.7)continue;
 double a=s(.5+(1-sqrt(r))*min(h,w)*.86)*alpha*opacity;
 double m=clamp(.94-.15*v-.09*u,0.,1.15);
 blend(i,l,a,min(255.,(color>>16)*m),min(255.,((color>>8)&255)*m),min(255.,(color&255)*m));
 }}
 void stroke(double a,double b,double c,double d,double r,int color){shape((a+c)/2,(b+d)/2,hypot(c-a,d-b)*.5+r*.4,r,atan2(d-b,c-a),color);}
 // Wrists follow the shoulder. The primaries trail the wrist on the return stroke.
 void wing(double phase,bool far,double open){
  if(open<.015)return;
  double span=open*(far?.8:1.),side=far?-1:1;
  double elbow=sin(phase),wrist=sin(phase-.69);
  double ex=side*(7+11*open)-6,ey=-5+span*(15*elbow-5);
  double tx=ex+side*span*(11+7*cos(phase)),ty=ey+span*(22*wrist-6);
  int ink=far?0x25314b:0x425878;
  for(int j=8;j>=0;--j){
   double t=j/8.,xx=tx+span*(t*18-3),yy=ty+(ey-ty)*t*t*.78;
   stroke(ex-3+t*9,ey+2*t,xx,yy,span*2.7+.35,far?0x172842:0x253754);
  }
  stroke(-4,-5,ex,ey,7*open,ink);
  stroke(ex,ey,tx,ty,4*open,ink);
  stroke(-5,-8,ex,ey-3*open,1.15*open,0xacc5da);
 }
 void draw(double flight,double beat,double gaze){
 double still=1-flight;
 wing(beat-.36,true,flight);
 double tail=11*still+2*sin(3*sec)+1.55*gaze+flight*4*sin(beat-1.08);
 for(double t:{7.31,16.49,32.72,46.6})
  if(sec>t)tail+=9*sin(13*(sec-t))*exp(-5*(sec-t));
 stroke(9,4,43,tail+3,4,0x151b32);stroke(10,2,43,tail,3,0x344c6c);stroke(13,0,42,tail-2,1,0x7094b0);
 for(int i:{-6,5}){
 double x0=i+5*flight;
 stroke(i,8,x0,22-14*flight,1.12,0x341e20);
 stroke(x0,22-14*flight,x0-6,23-14*flight,.96,0xab7955);
 stroke(x0,22-14*flight,x0+4,23-14*flight,.8,0x281925);}
 shape(0,0,21,15+3*still+.55*sin(5*sec),.19,0x344963);
 shape(-3,6,17,11,.12,0xb7afab);
 shape(-11,1,11,12,-.3,0xd97542);
 shape(-13,0,8,7,-.3,0xfdac61);
 double hx=-13+gaze*.65+1.4*motion::wind(sec/60.,2,47),hy=-11-5*still+1.3*sin(3*sec)+gaze;
 shape(hx,hy,12,11,0,0x394659);
 shape(hx-4,hy+3,9,8,.35,0xec8742);
 shape(hx-9,hy,6,2.1,0,0x553535);
 stroke(hx-10,hy+2,hx-19,hy+2-gaze*.67,1.8,0x1b1821);
 stroke(hx-10,hy+.2,hx-18,hy+1-gaze*.67,.62,0xfbbb71);
 double eye=1-.86*exp(-sq((sec-15.5)/.08))-.83*exp(-sq((sec-34.7)/.08));
 shape(hx-5.3,hy-.5,2.65,2.85*eye,0,0x0a0c1b);
 shape(hx-6,hy-1.42,.97,1*eye,0,0xffffff);
 shape(hx-3,hy-8,6,1.14,-.27,0xd1e4f1,.83);
 shape(7,-2,16,8,.34,0x1a283e);
 for(int j=0;j<4;j++)stroke(-4+j,-8+3*j,21+j,2+j*1.35,1.95,j==0?0x7594ae:0x415572);
 stroke(-3,-8,9,-5,1.37,0xadc4cf);
 wing(beat,false,flight);
 }};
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
 if(sec<3||sec>51)return;
 double u=clamp((sec-3)/4.3,0.,1.),v=clamp((sec-46.6)/4.1,0.,1.);
 double q=1-u,phase=sec*17.4+.88*sin(3*sec)+1.25*motion::wind(sec/60.,37,32);
 double flight=1-s((sec-6.92)/.55)+s((sec-46.26)/.46);
 auto pulse=[](double t,double w){return exp(-sq((sec-t)/w));};
 double step=s((sec-16.1)/.4)-s((sec-32.3)/.42);
 double hop=pulse(16.3,.113)+pulse(32.51,.119);
 double brace=pulse(16.05,.087)+pulse(32.27,.09)+pulse(46.43,.14);
 double settle=pulse(16.52,.083)+pulse(32.74,.085)+pulse(7.37,.13);
 double x=1095+754*q*q-394*v*v-26*step+22*sin(q*9)*sin(q*M_PI);
 double y=413-281*q*q-468*v*v-54*sin(v*M_PI)+18*sin(q*13)*sin(q*M_PI)
   -12*hop+2.6*settle+3.2*brace+flight*2.8*sin(phase-.6);
 double gaze=-2*pulse(11,.7)+3*pulse(19,.85)-3*pulse(26.63,.43)+2.4*pulse(38,.54)+.63*sin(sec*1.6);
 double pitch=.015-.35*q+.58*v+.16*flight*cos(phase-.45)+.041*gaze+.15*brace-.12*settle+.19*pulse(46.61,.3);
 Bird bird{x,y,.932-.62*q-.48*v,pitch,s(u/.23)*s((1-v)/.11)};
 bird.draw(flight,phase,gaze);
}
int main(int argc,char** argv){
 scene=7;FILE* file=fopen(argv[1],"rb");if(!file||fread(src,1,sizeof src,file)!=sizeof src)return 1;
 if(argc>3){fread(out,1,sizeof out,fopen(argv[3],"rb"));for(int y=475;y<580;y++)for(int x=589;x<706;x++){double a=s((1-oval(x,y,646,526,56,48))*3.6);for(int c=0;c<3;c++)src[y][x][c]=round(src[y][x][c]*(1-a)+a*out[y][x][c]);}}
 int n=argc>2?atoi(argv[2]):1;
 for(int f=0;f<1440;f+=n){
 sec=f/24.;T=tau*(f%480)/480;memcpy(out,src,sizeof src);gen.seed(1923);


 if(scene==7)roof();
 gen.seed(4365);events();
 fwrite(out,1,sizeof out,stdout);
 }}
