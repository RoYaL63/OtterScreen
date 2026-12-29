#pragma once
namespace shore {
using P=Point;
// Round-ended, tapered stroke. Subpixel coverage also works for legs and rigging.
void pen(P a,P b,double r,double tip,Ink ink,double alpha=1){
 P d=b-a;
 double length2=max(.00001,d.x*d.x+d.y*d.y),pad=max(r,tip)+1;
 for(int y=int(min(a.y,b.y)-pad);y<max(a.y,b.y)+pad;y++)
 for(int x=int(min(a.x,b.x)-pad);x<max(a.x,b.x)+pad;x++){
  double u=x-a.x,v=y-a.y,t=clamp((u*d.x+v*d.y)/length2,0.,1.);
  double dist=hypot(u-t*d.x,v-t*d.y);
  tint(x,y,alpha*s(.5+(r+(tip-r)*t-dist)*.84),ink);
 }
}
void gull(double x,double y,int sign,int id){
 // Feet stay on the painted ledge. A brief nod, then the chick looks back.
 double time=tau*sec/80.,p=id*1.93;
 bool chick=id==1;
 double z=chick?.62:.87;
 double look=bell((sec-6.9-id*1.1)/1.18)+bell((sec-47.4+id*1.18)/1.2);
 double nod=bell((sec-18.-id*1.27)/.93)+bell((sec-68.8+id*1.05)/1.12);
 double air=motion::wind(sec/80.,57+id,21);
 double rest=(night?.78:.09)+.09*sin(4*time+p);
 double breath=.19*sin((23+id)*time+p)+.08*cos(43*time+p*.63);
 double base=-7.6+rest*1.5+breath+.28*air;
 auto at=[&](double u,double v){return P{x+sign*z*u,y+z*v};};
 Ink white=night?0x9caec2:0xfff3dc,wing=night?0x536985:0x9caeb7;
 Ink dark=night?0x18283c:0x384353,foot=night?0x685654:0xbe7135;
 Ink plumage=chick?(night?0x79889a:0xdfcbab):white;
 ovalMark(at(.1,.6),8*z,1.35,-.08,0x101925,.59,.79);
 for(int j:{-1,1}){
  P toe=at(j*1.86,.19);
  pen(at(j*1.42,-4.2),toe,.56,.47,foot);
  pen(toe,at(j*1.86+1.6,.02),.53,.21,foot);
 }
 double tail=base-2.6+.24*sin(9*time+p);
 pen(at(-4,base),at(-12,tail),2.77*z,.3,white);
 ovalMark(at(0,base),8.56*z,4.52*z,-sign*.12,wing,1);
 ovalMark(at(1,base-.68),7.98*z,3.98*z,-sign*.18,plumage,1);
 pen(at(-2,base-1.6),at(-11,tail-.75),2.25*z,.47,dark);
 ovalMark(at(-2.2,base-1.03),6.49*z,2.95*z,sign*.15,chick?0x857867:wing,.96);
 pen(at(-7.3,base-3.1),at(.68,base-3.45),.33,.79,white,.78);
 double hx=5.75+.48*air+.78*nod-.63*look,hy=base-5.22+1.73*rest+2.25*nod-1.34*look;
 pen(at(4,base+.38),at(hx,hy),3.49*z,2.83*z,plumage);
 ovalMark(at(hx,hy),3.7*z,3.46*z,.04,plumage,1);
 double turn=1-.61*bell((sec-39.2-id*3.47)/1.6);
 pen(at(hx+2.06*turn,hy+.2),at(hx+(chick?5.:6.9)*turn,hy+.9+1.74*nod-look),
      1.16*z,.31,night?0xa58060:0xf9aa43);
 ovalMark(at(hx+1.36*turn,hy-.66),.83*z,.81*z,0,0x132132,.98);
}
void family(){
 gull(1203.5,523.7,1,0);
 gull(1222.1,519.,-1,1);
 gull(1239.8,514.35,-1,2);
}

// The lizard travels along the sunny ridge, from the grass down to the
// bottom of the frame. Use a smooth spline so the tangent never jumps.
P ridge(double distance){
 static const double heights[]={690,675,669,667,677,694,706,729,751,775,799,830,859,880,905,930};
 double u=clamp(distance/45.+1.,0.,12.99);
 int i=int(u);u-=i;
 double v=1-u;
 double y=(heights[i]*v*v*v+heights[i+1]*(4-6*u*u+3*u*u*u)
        +heights[i+2]*(4-6*v*v+3*v*v*v)+heights[i+3]*u*u*u)/6;
 return {1908-distance,y};
}
double crawl(double t){
 auto bend=[](double t){return .5*(t+hypot(t,.42));};
 return 23.8*(t-bend(t-5.31)+bend(t-7.9)-bend(t-14.2)+bend(t-15.67))
           +.92*sin(2.04*t)+.56*sin(1.43*t+.7);
}
void lizard(){
 double t=sec-30.7;
 if(night||t<0||t>25.4)return;
 double d=crawl(t),step=15.8,phase=tau*d/step;
 double pace=s((crawl(t+.18)-crawl(t-.18))/8.1);
 double watch=bell((t-6.54)/1.17)+.76*bell((t-14.96)/.77);
 double breathe=.15*sin(4.4*t);
 auto spine=[&](double u){
  double side=(.26+.78*pace)*sin(phase+u*.247)+.064*max(0.,-u)*sin(phase*.56+.14*u);
  return ridge(d+u)+P{.23*side,side+1.3-watch*2.83*s(u/13.)};
 };
 // The first few centimetres are hidden behind the tuft of grass.
 auto visible=[](P q){return s((1884.-q.x+.29*(q.y-667.))/5.);};
 auto stroke=[&](P a,P b,double w,double r,Ink ink,double k=1.){
  pen(a,b,w,r,ink,k*visible((a+b)*.5));
 };
 P nose=spine(13);
 ovalMark(spine(0)+P{1,2.4},14,3.75,-.3,0x251b21,.59*visible(nose)*visible(spine(0)),.87);
 // Pelvis leads an undulating tapered tail. Carry the pattern with the skin.
 for(int i=-34;i<10;i++){
  double w=i< -7?.16+1.97*s((i+34)/27.):2.13+1.44*bell((i-.7)/4.3)+breathe;
  P p=spine(i),q=spine(i+1);
  stroke(p+P{.72,1.15},q+P{.72,1.15},w+.58,w,0x33231b,.48);
  stroke(p,q,w,w,0x303621);
  stroke(p+P{-.28,-.38},q+P{-.28,-.38},w*.81,w*.81,0x6a752e);
  stroke(p+P{-.32,-.61*w},q+P{-.32,-.61*w},.31*w,.24*w,0xb2b955);
  if(i>=-12){
   P spot=p+P{.4,w*.45};
   ovalMark(spot,.89,.76,.14,0x262b1a,(i%3==0?.93:.12)*visible(spot));
   fleck(spot.x,spot.y+.89,.84*visible(spot),0xfce58b);
  }
 }
 for(int end:{-1,1})for(int sign:{-1,1}){
  double q=d/step+.5*(sign==1)+.5*(end<0);
  q-=floor(q);
  double lift=motion::ease((q-.54)/.46);
  double u=6.1*end;
  P foot=ridge(d+u+step*(.27-q+lift))+P{2.3*sign,7.23*sign+1.2-1.4*pace*sin(M_PI*lift)};
  P joint=(foot+spine(u))*.5+P{end*3.48,sign*2.31};
  stroke(spine(u),joint,1.63,1.34,0x515f27);
  stroke(joint,foot,1.19,.67,0x604731);
  stroke(joint+P{-.38,-.37},foot,.56,.27,0xd1a752);
  stroke(spine(u)+P{-.38,-.7},joint,.7,.41,0xa9a858,.86);
  for(int j=-1;j<2;j++)stroke(foot,foot+P{-2.19+.57*j,.56+1.34*j},.55,.29,0x433425);
 }
 double angle=atan2(nose.y-spine(7).y,nose.x-spine(7).x);
 P head=spine(11.9);
 ovalMark(head,4.95,3.21,angle,0x46512a,visible(head));
 stroke(spine(10)+P{0,-1.47},spine(16),1.68,.68,0x9b9d40);
 stroke(head+P{1,1.35},spine(16)+P{0,.56},.99,.22,0xe5ca84);
 ovalMark(head+P{-.46,-.89},1.13,1.02,0,0x1b2014,visible(head));
 fleck(head.x-.9,head.y-1.34,.9*visible(head),0xffecbc);
}
}
