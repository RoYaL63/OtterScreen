#pragma once
#include "../sanctuary/paint.h"
// Positions are in the outside tree's coordinates, before the window frame.
// Every bound has a different reach, compression and recovery time.
void squirrel(){
 double t=sec-31.4;
 if(t<0||t>=14.4)return;
 struct Bound { double time,duration,x,y; };
 const Bound climbs[]={{.18,.82,335,401},{1.08,.53,356,375},{1.69,.67,380,353},
   {4.68,.64,398,328},{5.45,.57,405,304},{6.13,.77,431,286},{7.08,.71,466,266},
   {9.9,.68,492,251},{10.7,.58,522,240},{11.36,.71,552,224},{12.21,.86,618,189}};
 Point base={286,455};
 double reach=0,fold=0,bounce=0,lag=0;
 for(auto h:climbs){
  double q=(t-h.time)/h.duration;
  base=base+(Point{h.x,h.y}-base)*s(q);
  reach+=bell((q-.39)/.26);
  fold+=bell((q+.045)/.17)+.54*bell((q-.99)/.19);
  bounce+=sin(M_PI*s(q));
  lag+=sin(M_PI*s(q-.24))-.55*sin(M_PI*s(q-.84));
 }
 double look=bell((t-3.1)/.54)+bell((t-8.55)/.43);
 double angle=-.78-.41*envelope(t,4.52,6.43,.95,.6)+.36*s((t-6.1)/1.4)-.16*look;
 double z=.86-.11*s(t/13.);
 double cx=1280+base.x,cy=base.y+1.9*fold-6*bounce+.43*cos(4*t);
 auto at=[&](double x,double y){return Point{cx,cy}+Point{x*z,y*z}.turn(angle);};
 // Store the view through the glass for the occlusion and light veil below.
 constexpr int left=1510,top=131,width=422,height=368;
 static B glass[height][width][3];
 for(int i=0;i<height;i++)memcpy(glass[i],out[top+i]+left,sizeof glass[i]);
 Ink dark=night?0x101729:0x502e20,red=night?0x493646:0xa54d21;
 Ink rim=night?0x8097b3:0xffbd66,fur=night?0x73535b:0xc7692a;
 Ink cream=night?0x978889:0xf4ca94;
 // A loose S-shaped plume. The tip follows the hips with a small delay.
 for(int pass=0;pass<2;pass++)for(int j=55;j>=0;j--){
  double v=j/55.,d=1-v;
  Point a={-11,1},b={-43-13*lag,5+7*lag};
  Point c={-46-9*lag,-40+9*lag+3*sin(t*3)},e={-16-13*lag+3*cos(t*4),-30+11*lag+4*sin(3*t-.8)};
  Point p=a*(d*d*d)+b*(3*d*d*v)+c*(3*d*v*v)+e*(v*v*v);
  double r=1.3+8.6*pow(sin(v*M_PI),.64)+1.4*d;
  ovalMark(at(p.x,p.y+(pass?1.2:0)),r*z,r*z*(pass?.84:1),angle,
           pass?(j>41?fur:red):rim,.87);
  if(pass&&j%2==0)brush(at(p.x,p.y-2),at(p.x-4,p.y-r-.9*sin(j)),.68,fur,.58);
 }
 double length=1+.22*reach-.09*fold;
 ovalMark(at(-4,3),17*z,7*z,angle,cream,1);
 ovalMark(at(-1,0),17*z*length,9*z,angle,dark,1);
 ovalMark(at(0,-1),16*z*length,8*z,angle,red,1);
 ovalMark(at(-9,0),9.2*z,9.3*z,angle,fur,1);
 ovalMark(at(6,4),9*z,4.8*z,angle-.12,cream,.86);
 for(int j:{-1,1}){
  auto wrist=at(10+9*reach+j*2,8+fold-4*reach);
  auto ankle=at(-6-13*bounce+j*2,9-3*bounce+fold);
  brush(at(7,0),wrist,2.1,red,1);brush(wrist,wrist+Point{4,-2},1.04,dark,1);
  brush(at(-7,1),ankle,2.5,red,1);brush(ankle,ankle+Point{5,-2},1.31,dark,1);
 }
 double X=13*length,Y=-3-4*look+.9*sin(t*3.1);
 for(int i:{-1,1}){
  ovalMark(at(X-3+i*2.7,Y-6),2.5*z,5.3*z,angle-.34+i*.19,red,1);
  brush(at(X-2+i*2.7,Y-8),at(X-4+i*3,Y-13),.79,fur,.92);
 }
 ovalMark(at(X,Y),8.8*z,7.1*z,angle,fur,1);
 ovalMark(at(X+4,Y+2.6),6.2*z,3.8*z,angle,cream,.87);
 ovalMark(at(X+9,Y+1),1.6,1.3,angle,0x151218,1);
 ovalMark(at(X+3,Y-1.6),1.72,1.84,angle,0x171217,1);
 ovalMark(at(X+3.4,Y-2.2),.62,.65,0,0xffefd6,.97);
 // Clip to the two panes. The centre mullion hides the animal on its way up.
 for(int j=0;j<height;j++)for(int i=0;i<width;i++){
  int x=left+i,y=top+j;
  auto p=out[y][x],q=glass[j][i];
  if(!memcmp(p,q,3))continue;
  double u=x-1280;
  double pane1=envelope(u,312+.032*y,418+.035*y,2.3,2.8);
  double pane2=envelope(u,436+.037*y,568+.031*y,2.6,3.);
  double a=(pane1+pane2)*envelope(t,.02,14.18,.3,1.24)*(night?.71:.75);
  blend(x,y,1-a,q[0],q[1],q[2]);
 }
}
