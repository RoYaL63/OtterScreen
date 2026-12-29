#pragma once
// Local, subpixel marks drawn in scene space. No displacement map on the plate.
struct Point {
 double x,y;
 Point operator+(Point b)const{return {x+b.x,y+b.y};}
 Point operator-(Point b)const{return {x-b.x,y-b.y};}
 Point operator*(double k)const{return {x*k,y*k};}
 Point turn(double a)const{return {x*cos(a)-y*sin(a),x*sin(a)+y*cos(a)};}
};
using Ink=unsigned;
double envelope(double t,double a,double b,double attack,double decay){
 return s((t-a)/attack)*s((b-t)/decay);
}
double bell(double x){return exp(-x*x);}
void tint(int x,int y,double a,Ink c){
 if(a>.001 && unsigned(x)<W && unsigned(y)<H)
  blend(x,y,min(1.,a),c>>16,(c>>8)&255,c&255);
}
void fleck(double x,double y,double k,Ink c){
 int i=floor(x),j=floor(y);
 double a=x-i,b=y-j;
 tint(i,j,k*(1-a)*(1-b),c);tint(i+1,j,k*a*(1-b),c);
 tint(i,j+1,k*(1-a)*b,c);tint(i+1,j+1,k*a*b,c);
}
void ovalMark(Point p,double w,double h,double ang,Ink c,double a,double softness=0){
 if(a<.003||w<.02||h<.02)return;
 double co=cos(ang),si=sin(ang);
 int dx=ceil(w*abs(co)+h*abs(si))+1,dy=ceil(h*abs(co)+w*abs(si))+1;
 double edge=1/max(softness,1.25/min(w,h));
 for(int y=int(p.y)-dy;y<=p.y+dy;y++)for(int x=int(p.x)-dx;x<=p.x+dx;x++){
  double u=x-p.x,v=y-p.y;
  double r=sq((u*co+v*si)/w)+sq((v*co-u*si)/h);
  if(r<3)tint(x,y,a*s((1-sqrt(r))*edge+(softness>0?0:.5)),c);
 }
}
void brush(Point a,Point b,double w,Ink c,double opacity){
 Point d=b-a;
 ovalMark((a+b)*.5,hypot(d.x,d.y)*.55+w*.44,w,atan2(d.y,d.x),c,opacity);
}
// Interpolated noise in a moving fluid coordinate system.
double grain(int x,int y){
 uint32_t v=uint32_t(x)*0x6C8E9CF5u ^ uint32_t(y)*0xB5297A4Du;
 v=(v^(v>>16))*0x7feb352du;v=(v^(v>>15))*0x846ca68bu;
 return (v^(v>>16))/4294967296.;
}
double noise(double x,double y){
 int i=floor(x),j=floor(y);
 double a=s(x-i),b=s(y-j);
 return ((1-a)*grain(i,j)+a*grain(i+1,j))*(1-b)+((1-a)*grain(i,j+1)+a*grain(i+1,j+1))*b;
}
double eddy(double x,double y){
 return .56*noise(x,y)+.28*noise(2.07*x+41,2.1*y)+.16*noise(x*5,y*4.6);
}
// Steam follows the thermal updraft, spreading and splitting with altitude.
void vapour(double x,double y,double height,double drift,double density){
 for(int i=0;i<height;i++){
  double z=i/height,t=sec/40.-.071*z,air=motion::wind(t,71,16);
  double xx=x+drift*z+(3+z*13)*(sin(10*z-3*T+.42*cos(2*T))*.65+air);
  double k=density*s(i/6.)*pow(1-z,1.2)*(.89+.11*cos(16*z-6*T));
  for(int j=0;j<3;j++){
   double X=xx+(.7+z)*(j-1)*(5+4*sin(11*z-4*T+1.9*j));
   double w=1.6+6*z+1.05*sin(6*z-3*T+j);
   for(int l=int(X-2*w);l<=X+2*w;l++)
    tint(l,y-i,k*bell((l-X)/w)*(j==1?1:.54),night?0xc2dcf1:0xffeed9);
  }
 }
}
void ripple(double x,double y,double t,double size,double strength){
 if(t<=0||t>=1)return;
 double rad=size*(1-sq(1-t)),a=strength*s(t/.15)*s((1-t)/.8);
 for(int j=0;j<420;j++){
  double p=j*tau/420.,r=rad*(1+.025*sin(5*p+3*t)+.014*cos(9*p-t));
  fleck(x+r*cos(p),y+.156*r*sin(p),a*(.52+.48*cos(3*p+4*t)),night?0x9fe5ee:0xffebc8);
 }
}
