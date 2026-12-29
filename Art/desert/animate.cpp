#include "../sanctuary/light.h"
void prepare(){}
// A hot ascending core, a broader descending sheath and slow grains near the ground.
struct Funnel {
 double cx,cy,height,width,alpha;
 Point centre(double z)const{
  double bend=motion::wind(sec/80.-.036*z,27,25);
  return {cx+z*(38*bend-29+12*sin(sec*.93-5*z)),cy-height*z};
 }
 double radius(double z)const{return width*(.15+.76*pow(z,1.28)+.33*exp(-z*22));}
 void draw(){
  Ink light=night?0xceb398:0xffcb82, shade=night?0x35263b:0x9e4e30;
  ovalMark({cx+20,cy+3},width*1.41,7,-.05,shade,.38*alpha,1);
  // Fine, irregular curtains wrap around the funnel axis. The low foot stays on the dune.
  for(int j=0;j<height;j++){
   double z=j/height,w=radius(z);
   Point p=centre(z);
   double k=alpha*s((1-z)/.41)*s(z/.046);
   for(int x=p.x-1.42*w;x<p.x+1.42*w;x++){
    double u=(x-p.x)/w,theta=asin(clamp(u,-1.,1.));
    double swirl=theta+14*z-4.1*sec+.54*sin(6*z+.94*sec);
    double clump=eddy(1.7*cos(swirl)+.9*u,9*z-1.6*sec);
    double density=(.27+.73*clump)*s((1.28-abs(u))/.6);
    tint(x,p.y,k*density*(night?.36:.57),u<-.26?light:shade);
    tint(x,p.y,k*density*(.28+clump*.43),light);
   }
  }
  for(int i=0;i<2200;i++){
   double seed=rnd(),h=fract(rnd()+sec*(.27+.21*seed)),z=h*h;
   double phase=tau*rnd()+(sec*2.15+1.6*h)*(1.12+seed*.25);
   Point p=centre(z);
   double r=radius(z)*(.52+.76*rnd()),f=cos(phase);
   double x=p.x+r*sin(phase),y=p.y+f*r*.16;
   double k=alpha*(.69+.31*sin(phase-14*z+1.9*sec))*s(h/.13)*s((1-h)/.3)*(.36+.46*seed)*(.74+.26*f);
   Ink c=i%4==0?shade:light;
   if(i%11==0)brush({x,y},{x-3*f,y+1.7*h},.68,c,k*.83);
   else fleck(x,y,k,c);
  }
  for(int i=0;i<320;i++){
   double h=fract(rnd()+sec*(.66+.23*rnd())),a=tau*rnd()+h*2.7;
   double r=(1-h)*width*1.9;
   fleck(cx+r*cos(a),cy+.09*r*sin(a)-sin(h*M_PI)*7*rnd(),alpha*sin(h*M_PI)*.8,light);
  }
 }
};
void dustDevil(double t){
 if(t<=0||t>=14)return;
 double a=envelope(t,0,14,2.4,3.8),u=t/14;
 double x=480+360*(.63*u+.37*motion::ease(u))+13*sin(6*u);
 double y=419+44*u+4*sin(8*u);
 Funnel f{x,y,(74+53*a+10*sin(t*1.7))*sqrt(a),34+4*cos(t*1.1),a};
 f.draw();
}
// Tripod gait. Each foot stays planted during the stance half of its cycle.
void beetle(){
 double t=sec-53;
 if(t<=0||t>=16)return;
 double a=envelope(t,0,16,1.1,1.6);
 // Integrate a nonnegative stride speed so a pause never reverses the gait.
 auto ramp=[](double t){double v=clamp(t/.6,0.,1.);return .6*v*v*v*(1-.5*v)+max(0.,t-.6);};
 double u=(t-ramp(t-4.9)+ramp(t-6.9))/14.;
 double v=.68*u+.32*motion::ease(u);
 double x=1601-395*v,y=757-44*v+14*sin(v*6.6);
 double phase=v*tau*22,heading=.1-.23*cos(6.6*v)+.075*sin(phase)+.28*bell((t-6.2)/.44);
 double speed=1-envelope(t,4.9,7.5,.6,.6);
 double light=night?.66:1.;
 auto at=[&](double X,double Y){return Point{x,y}+Point{X,Y}.turn(heading);};
 ovalMark(at(5,5),23,9,heading,0x1d0e25,.71*a,1);
 for(int side:{-1,1})for(int i=-1;i<=1;i++){
  double q=phase+(side==1?M_PI:0)+M_PI*i;
  double stride=5.1*sin(q)*speed,raise=max(0.,cos(q))*speed;
  auto hip=at(6*i,side*3),joint=at(11*i-stride*.46,side*(9+1.6*raise));
  auto foot=at(15*i-stride,side*(12-3*raise));
  brush(hip,joint,1.3,0x171421,a);brush(joint,foot,.9,0x181020,a);
  brush(joint,foot,.43,0xc57836,a*.7);
  brush(foot,at(15*i-stride-2,side*(13-3*raise)),.64,0x281a1c,a);
 }
 for(int j:{-1,1}){
  auto tip=at(-19-1.4*cos(t*5+j),j*(7+2*sin(4*t+j)));
  brush(at(-13,j*2.3),tip,.7,0x15141d,a);
  ovalMark(tip,1.6,.9,-.3*j,0xb47c32,a);
 }
 double bob=.66*speed*sin(phase*2);
 ovalMark(at(-10,0),5.6,5.3,heading,0x151522,a);
 ovalMark(at(1,bob),14,9,heading,0x101822,a);
 ovalMark(at(4,bob),11.2,8.5,heading,0x976937,a);
 for(int side:{-1,1}){
  ovalMark(at(4,side*4+bob),10.4,3.94,heading,side<0?0x106166:0x124247,a);
  for(int i=1;i<4;i++)brush(at(-3,side*i*1.9+bob),at(10,side*(i*1.5+.5)+bob),.44,0x091634,.73*a);
 }
 ovalMark(at(-5,bob),4.8,7.2,heading,0x0d3036,a);
 ovalMark(at(-6,bob-3),3.4,2.7,heading,0x27aba0,a*light,.9);
 ovalMark(at(3+cos(phase),bob-4),6.2,2.5,heading,0x52d5bf,a*light,.85);
 brush(at(-2,-6+bob),at(6,-6.7+bob),.66,0xffdb82,a*light);
}
void animate(){
 glitter(360,580,481,146);vapour(1436,409,88,-39,.14);
 if(night){stars(469,6,309,146);swarm(285,443,506,185);meteor(808,16);}
 glow(700,320,117,65,10+5*cos(T),1,night?.88:.63,night?1:.27);
 dustDevil(sec-21);
 beetle();
}
