#pragma once
#include "fur.h"

namespace canopy {
// Uniform cubic spline through the fork of the tree. Knots are about 30
// pixels apart. Position, velocity and acceleration are continuous.
P bark(double distance){
 static const P knots[]={{43,426},{65,406},{87,386},{110,365},{132,345},
   {149,321},{170,299},{188,276},{201,249},{219,231},{244,224},{272,217},
   {300,200},{327,179},{355,162},{384,150},{413,143},{441,130},{474,119},{500,111}};
 double u=clamp(distance/30.,0.,16.99999);
 int i=int(u);u-=i;
 double v=1-u;
 return (knots[i]*(v*v*v)+knots[i+1]*(4-6*u*u+3*u*u*u)
         +knots[i+2]*(4-6*v*v+3*v*v*v)+knots[i+3]*(u*u*u))*(1./6);
}
double travel(double t){
 // Integrate a smooth velocity profile. The animal only slows to look
 // around at the fork, not on every paw strike.
 auto ramp=[](double t){return .5*(t+hypot(t,.39));};
 return 23.6*t-23.6*(ramp(t-6.92)-ramp(t-8.72))
              -12.8*(ramp(t-14.64)-ramp(t-16.15))
              +1.31*sin(1.34*t)+.64*sin(2.3*t-.64);
}
struct Animal {
 Layer &paper;
 double t,d,scale,stride,pace,listen,breath;
 Pose frame;
 // Red squirrel in amber sunlight, or cool light from above at night.
 Color walnut=night?0x0d1523u:0x49221bu,shade=night?0x192138u:0x753119u;
 Color coat=night?0x363449u:0xb35522u,russet=night?0x52445au:0xd77932u;
 Color honey=night?0x787086u:0xffb958u,edge=night?0x9abddbu:0xffe6a1u;
 Color bib=night?0x96939bu:0xffe8bfu,iris=night?0x060b14u:0x1e110du;

 Animal(Layer &p,double time):paper(p),t(time),d(travel(t)),
   scale(.86-.091*s(d/400.)),stride(tau*d/21.6),
   pace(clamp((travel(t+.12)-travel(t-.12))/(23.6*.24),0.,1.1)),
   listen(bell((t-7.83)/.9)+.53*bell((t-15.31)/.85)),
   breath(sin(3.43*t+.41*sin(1.73*t))),frame(bark(d),0,scale){
  P dir=bark(d+12)-bark(d-12);
  frame=Pose(bark(d),atan2(dir.y,dir.x),scale);
 }
 // Each paw rests on one patch of bark, then rolls up, reaches, and lands
 // further along the branch. Left and right contacts are offset.
 P foot(bool front,bool far)const{
  double offset=(front?.08:.36)+(far?.5:0.);
  double q=d/21.6+offset;
  double phase=q-floor(q),swing=motion::ease((phase-.54)/.46);
  double contact=d+21.6*(.27-phase+swing)+(front?10:-10)*scale;
  P paw=frame.local(bark(contact));
  paw.y+=(far?-1.35:.45)-3.4*sin(M_PI*swing)*pace;
  return paw;
 }
 void leg(bool front,bool far,double lift,double heave){
  P paw=foot(front,far),root=front?P{7,-9-lift}:P{-10,-8-heave};
  P joint=(root+paw)*.5+P{front?-3.2:3.3,front?.05:-.92};
  double w=front?1.65:2.1;
  Path limb(root+P{-w,0});
  limb.to(root+P{-w,3},joint+P{-w*1.5,-1},joint+P{-w,.5})
      .to(joint+P{-w,2},paw+P{-1.4,-1.1},paw+P{-.82,.13})
      .to(paw+P{1,.77},paw+P{3.6,.68},paw+P{4.15,-.06})
      .to(paw+P{3,-1.54},paw+P{1.84,-1.21},paw+P{1.09,-1.46})
      .to(joint+P{w,-1},joint+P{w,1},root+P{w,0});
  paper.fill(limb,far?shade:russet,walnut,root,paw);
  paper.lock(paw+P{-.7,-1},paw+P{2,-1.53},paw+P{4.8,.4},.69,far?shade:coat,.9);
 }
 void plume(){
  // Follow the pelvis with increasing delay towards the tip. Use long
  // curved locks of fur, lighter at the upper edge where light filters in.
  double lag=sin(stride-1.6)*pace,tip=sin(stride-2.85)*pace;
  double curl=bell((t-8.25)/1.28)+.53*bell((t-15.94)/1.23);
  double breeze=sin(1.8*t)+.7*cos(2.51*t+.52*sin(.83*t));
  P root={-12,-9.6+.47*sin(stride)};
  P a={-23,-4+1.6*lag};
  P b={-30,-6-7*curl+1.2*lag};
  P mid={-38+7*curl,-13.6-10*curl+1.44*lag+.71*breeze};
  P c=mid+(mid-b)*.94;
  P end={-59+46*curl+2.3*breeze,-19-20*curl+1.7*tip+1.3*breeze};
  P e={-51+14*curl,-26-26*curl+2.6*tip+1.5*breeze};
  auto spine=[&](double u){return u<.5?cubic(root,a,b,mid,u*2):cubic(mid,c,e,end,u*2-1);};
  auto point=[&](double u,double side){
   P axis=spine(u+.001)-spine(u-.001);
   double r=1.13+8.8*pow(max(0.,sin(u*M_PI)),.78)*(.52+.92*u);
   return spine(u)+P{axis.y,-axis.x}*(side*r/max(.001,hypot(axis.x,axis.y)));
  };
  Path brush(root);
  for(int j=0;j<=60;j++)brush.p.push_back(point(j/60.,-.99));
  for(int j=60;j>=0;j--)brush.p.push_back(point(j/60.,.99));
  paper.fill(brush,russet,shade,mid+P{2,-9},mid+P{-3,8});
  // Stable hair pattern travels with the tail. No new noise per frame.
  for(int j=0;j<125;j++){
   double u=.01+.83*grain(j,9),v=2*grain(j,5)-1;
   double v1=v*(1.12+.31*grain(j,7));
   double w=min(.999,u+.105+.115*grain(j,18));
   Color tint=v<-.78?honey:(v>.68?walnut:(j%3?coat:russet));
   paper.lock(point(u,v*.77),point(.5*(u+w),v1),point(w,v1),
              .38+1.27*grain(j,13),tint,.42);
  }
  for(int j=0;j<19;j++){
   double u=.09+.78*j/19.;
   paper.lock(point(u,-.77),point(u+.07,-1.15),point(u+.14,-1.08),.5,edge,.57);
  }
 }
 void face(P neck){
  double twitch=bell((t-8.23)/.17)-.71*bell((t-8.5)/.14);
  double tilt=.18-.21*listen+.044*sin(1.7*t)-.05*pace*sin(2*stride-.4);
  paper.space=Pose(frame(neck),atan2(frame.si,frame.co)+tilt,scale);
  // Two swept ears, the nearer one moves first when listening.
  auto ear=[&](double x,double y,double flick,bool near){
   P tip={x-1.6+flick,y-8};
   Path shape({x-2.7,y+1});
   shape.to({x-3.4,y-3},tip+P{1,1.9},tip)
        .to({x+1,y-6.3},{x+3.1,y-2.4},{x+1.6,y+1});
   paper.fill(shape,near?russet:coat,walnut,tip,{x,y});
   paper.lock({x-.7,y-1},{x+1,y-4},tip+P{.5,1.4},1.6,shade,.88);
   paper.lock({x-1.8,y-.9},{x-2,y-2},tip+P{-.6,-1.3},.68,edge,.96);
  };
  ear(1.3,-4.4,.62*twitch,false);
  Path skull({-8.8,.7});
  skull.to({-8,-4.8},{-4.3,-7.3},{.8,-7.1})
       .to({6.4,-7.1},{6.7,-3.3},{10.4,-.92})
       .to({13.1,1.1},{8.5,4.6},{4.3,5.6})
       .to({1.2,6.6},{-9,6.8},{-8.8,.7});
  paper.fill(skull,honey,shade,{0,-8},{-3,6});
  paper.solid(Path({-6,5.4}).to({-2,2.1},{5.4,2.4},{10,0}).to({11,4.8},{1.4,7.9},{-6,5.4}),bib,.86);
  ear(-4.3,-4.6,1.38*twitch+.48*breath,true);
  double eye=1-.96*(bell((t-8.04)/.092)+bell((t-15.53)/.084));
  paper.round({4,-2.14},2.12,1.91*eye,honey,.7);
  paper.round({4,-2.29},1.83,1.8*eye,iris);
  paper.round({4.52,-2.99},.67,.61,0xfffcf4u,eye);
  paper.round({10.3,-.1},1.38,1.05,iris);
  paper.lock({5.2,2.4},{8.9,3.8},{10.8,.22},.58,walnut,.91);
  for(int j=0;j<3;j++)paper.lock({7.3,1.7},{11,1.3+j},{15,1.6+j*2.1},.23,bib,.7);
  paper.space=frame;
 }
 void draw(){
  paper.start(frame.center);
  paper.space=frame;
  double heave=pace*(.53*cos(2*stride)+.29*sin(stride))+.37*breath;
  double lift=4.8*listen+.58*pace*sin(2*stride-.9)+.32*breath;
  double stretch=1.19*pace*sin(stride-.6)-2.7*listen;
  P head={14.4+stretch,-13.1-1.43*lift+.34*sin(2.4*t)};
  // A soft contact shadow and the two limbs behind the rib cage.
  for(int i=1;i<=5;i++)paper.round({0,.5},19.-i,4.3-.59*i,0x141628u,.074);
  leg(false,true,lift,heave);leg(true,true,lift,heave);
  plume();
  Path back({-18.7,-6.9-heave});
  back.to({-20,-17-heave},{-12,-21.5-heave},{-3,-19-.66*heave})
      .to({4,-17.8-lift*.54},head+P{-7,-2.4},head+P{.8,-4})
      .to(head+P{3,5},head+P{1,7},{7,-4.1-lift*.55})
      .to({-3,-.6},{-16,0},{-18.7,-6.9-heave});
  paper.fill(back,russet,walnut,{-3,-19-heave},{-1,-1.2});
  paper.solid(Path({-11,-4.9}).to({.4,-3.2},{8,-7.4-lift},head+P{1,1.4})
        .to(head+P{4.2,6.8},{1,.35},{-11,-4.9}),bib,.92);
  for(int j=0;j<17;j++){
   double x=-16+j*1.53,y=-18.7-heave-.27*lift+.038*sq(x+7);
   paper.lock({x+2,y+2.6},{x,y-.68},{x-3,y+1.77},.72,j%3?russet:honey,.47);
  }
  leg(false,false,lift,heave);
  // Haunch folds into the spine, hiding the upper part of the rear leg.
  double x=-9-1.14*sin(stride-.5)*pace;
  paper.fill(Path({x-9,-6}).to({x-11,-17-heave},{x+1.9,-22-heave},{x+6,-10})
     .to({x+9,-1.6},{x-5,.38},{x-9,-6}),russet,shade,{x,-16},{x,-1});
  paper.lock({-19,-7},{-18,-20-heave},{-6,-19-heave},1.2,honey,.84);
  leg(true,false,lift,heave);
  paper.lock({3,-14-lift},{9.5,-12-lift},{6,-5-lift},2.9,coat,.62);
  face(head);
  paper.composite();
 }
};
}
void squirrel(){
 double time=sec-29.25;
 if(time<0||time>23.75)return;
 static canopy::Layer layer;
 canopy::Animal(layer,time).draw();
}
