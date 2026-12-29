#include "light.h"

void prepare(){
 // At the shoreline use the open water on the right, away from the little headland.
 // Only replace the painted plume, stopping above the rim of the cup.
 for(int y=383;y<500;y++){
  double m=s((y-383)/19.);
  int lo=1184,hi=1228;
  for(int x=lo;x<=hi;x++){
   double a=m*s((x-lo)/5.)*s((hi-x)/6.);
   double k=(x-lo)/double(hi-lo);
   double right=s((y-423)/9.)*s((456-y)/13.);
   for(int c=0;c<3;c++){
    double l=out[y][lo][c],r=out[y][hi][c];
    double water=l+(r-l)*(k+right*(1-k));
    out[y][x][c]=round(out[y][x][c]*(1-a)+a*water);
   }
  }
 }
}
void volcano(){
 double t=sec-16;
 if(t<=0||t>17)return;
 for(int y=22;y<124;y++){
  double z=(124-y)/102.,time=t-8*z;
  double a=envelope(time,0,9,2,4.4)*s(z/.041)*s((1-z)/.51);
  if(a<.003)continue;
  double x0=1228+z*(31+92*z)+19*z*sin(7*z-.94*t);
  double w=4+38*z;
  for(int x=x0-2*w;x<x0+2*w;x++){
   double u=(x-x0)/w;
   double d=eddy(x*.052-.33*t,y*.086+.88*t)+.25*exp(-z*6);
   double f=a*s((d+.51-.43*abs(u))*.93)*bell(u*.85);
   tint(x,y,.49*f,night?0x99a6bb:0x626183);
   tint(x,y,f*s((d-.4)*4)*.69,night?0xe0d7e5:0xffe6d3);
  }
 }
}
void mist(double t,double amount,bool front){
 if(amount<=0)return;
 double z=front?1:0;
 Ink c=night?(front?0xb7e5eb:0x88afce):(front?0xffefda:0xe9ebed);
 for(int x=433;x<1158;x++){
  double u=x*.012-t*.29+.4*z;
  double mask=amount*envelope(x,433,1158,163,123);
  double y0=468+z*28+10*sin(u+1.6)+7*sin(u*1.35);
  double width=front?22:47;
  for(int y=y0-width*1.65;y<y0+width*1.65;y++){
   double v=(y-y0)/width;
   double cloud=eddy(u*1.36+v*.49,y*.084-.33*t+sin(.83*u));
   double w=mask*bell(1.48*v)*sq(cloud+.23);
   tint(x,y,w*(front?.74:.92),c);
  }
 }
}
// A wake moves along the spine. Build the silhouette in a separate layer so
// the fog dissolves the entire creature together, including crest and whiskers.
static B lake[410][850][3];
void leviathan(){
 double t=sec-44;
 if(t<=0||t>=24)return;
 double veil=envelope(t,0,24,6,6),reveal=envelope(t,4,20,5,4);
 mist(t,veil,false);
 if(reveal>0){
  constexpr int X=310,Y=272;
  for(int i=0;i<410;i++)memcpy(lake[i],out[Y+i]+X,sizeof lake[i]);
  Ink body=night?0x16435c:0x385b6b,crest=night?0x8cdfeb:0xbadad7;
  double u=motion::ease((t-3)/18.),rise=envelope(t,4,20,6.6,5);
  double x0=845+183*u,y0=505-120*rise+6*sin(1.2*t);
  double tilt=-.21+.17*cos(.77*t);
  auto head=[&](double x,double y){return Point{x0,y0}+Point{x,y}.turn(tilt);};
  // Two distant humps, each following the one ahead with a delay.
  for(int j=0;j<2;j++){
   double xc=x0-205-j*149+23*sin(.86*t-.81*j);
   double lift=rise*(54-10*j+13*sin(1.21*t-2*j));
   for(int i=-82;i<=82;i++){
    double q=i/82.,h=501-lift*(1-q*q)*(1+.17*sin(4*q+t));
    double r=(16-4*j)*(1-.55*abs(q));
    ovalMark({xc+i,h},2,r,0,body,1);
    fleck(xc+i,h-r,.84,crest);
    if(i%12==0)brush({xc+i,h-r+3},{xc+i-5,h-r-5*(1-q*q)},1.24,crest,.70);
   }
  }
  for(int i=166;i>=0;i--){
   double p=i/166.,x=x0-103*p-13*sin(5*p)+5*p*sin(t-4*p);
   double y=y0+147*p-9*sin(4*p),w=13+10*p+4*sin(4*p);
   ovalMark({x,y},w,3,-.08,body,1);
   if(i%8==0){
    brush({x-w+2,y},{x-w-17*(1-p),y-8+4*sin(t*1.7-p*12)},2.35,crest,.83);
    brush({x+1,y+3},{x+w-3,y-3},.77,crest,.65);
   }
   fleck(x-w,y,.94,crest);
   fleck(x+w-1,y,.82,crest);
  }
  // Branching horns and a pair of silk-like barbels.
  for(int side:{-1,1}){
   auto p=head(side*6,-7);
   for(int j=1;j<=27;j++){
    double q=j/27.;
    auto next=head(side*6-32*q,-7-35*q+5*sin(q*5));
    brush(p,next,2.9-2.36*q,crest,.98);
    if(j==14||j==20)brush(next,next+Point{double(side*6-3),-13},1.42,crest,1);
    p=next;
   }
   for(int j=0;j<118;j++){
    double q=j/118.;
    auto p=head(36-102*q,side*3+23*sin(q*6)+q*(24*side+8*sin(10*q-t*1.7)));
    fleck(p.x,p.y,.9*(1-q*q),crest);
   }
  }
  ovalMark(head(3,0),24,15,tilt,body,1);
  ovalMark(head(25,4),19,8,tilt+.05,body,1);
  ovalMark(head(39,1),6,5,tilt,body,1);
  brush(head(16,-9),head(35,0),3.7,body,1);
  brush(head(-15,-9),head(-34,-20),4,body,1);
  brush(head(13,6),head(40,5),.85,crest,.92);
  brush(head(4,-11),head(20,-8),1.75,crest,1);
  ovalMark(head(13,-6),3,1.52,tilt+.32,0xffe799,1);
  auto eye=head(13,-6);
  glow(eye.x,eye.y,6,5,72,1,.87,.43);
  // Cool light diffuses into the wet air just beyond the silhouette.
  for(int i=0;i<18;i++){
   double p=i/17.;
   glow(x0-103*p-13*sin(5*p),y0+147*p,35,16,6.8,.47,.86,1);
  }
  for(int i=0;i<410;i++)for(int j=0;j<850;j++){
   int x=X+j,y=Y+i;
   auto p=out[y][x],q=lake[i][j];
   if(p[0]==q[0]&&p[1]==q[1]&&p[2]==q[2])continue;
   if(y>=501){memcpy(p,q,3);continue;}
   double dissolve=eddy(x*.026-.43*t,y*.04-.25*t);
   double a=s((501-y)/54.)*reveal*s((dissolve-.39+.46*reveal)*1.58)*s(j/36.);
   double k=(night?.78:.62)*(.68+.49*dissolve);
   blend(x,y,1-a*k,q[0],q[1],q[2]);
  }
  for(int j=0;j<3;j++){
   double age=(t-5-3.1*j)/5.;
   ripple(817+57*j,502+j*7,age,86,.32);
  }
 }
 mist(t,veil,true);
}
void animate(){
 glitter(527,471,524,202);
 volcano();
 leviathan();
 vapour(1211,504,117,-9,.36);
 glow(1743,513,81,73,18+4*sin(6*T+.36*sin(3*T))+2*cos(14*T),1,.59,.22);
 if(night){swarm(213,400,768,210);meteor(1110,39);}
 for(int i=0;i<23;i++){
  double u=fract(rnd()+T/tau),v=.61*u+.39*motion::ease(u);
  double air=motion::wind(sec/40.-u*.04,31),roll=motion::wind(sec/40.,i,14);
  double x=1840-1101*v-441*rnd()+52*sin(13*u+i)+67*air+29*roll;
  double y=31+587*v+31*cos(9*u+i)+21*roll;
  double a=s(u*6)*s((1-u)*7)*(.85+.15*cos(i+roll*2)),angle=i+17*u+roll+.6*air;
  ovalMark({x,y},5,1.3+1.38*sq(cos(i+24*u)),angle,night?0xe4acdc:0xf78eac,a*.88);
  ovalMark({x-1,y-.6},3,1,angle,0xffedde,a*.86);
 }
 ripple(909,565,(sec-26)/3,75,.38);
}
