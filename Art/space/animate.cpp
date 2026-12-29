#include "../sanctuary/light.h"
// Separate the pencil's colour from the star field once, before rendering.
constexpr int L=1096,U=398,SW=92,SH=58;
float pencil[SH][SW][3];
void prepare(){
 for(int i=4;i<SW-4;i++){
  int x=L+i,mid=round(443-.405*(x-1104));
  for(int j=1;j<SH-1;j++){
   int y=U+j;
   double d=y-mid,mask=s((11-abs(d))/2)*s((x-1099)/3.)*s((1184-x)/3.);
   if(mask==0)continue;
   for(int c=0;c<3;c++){
    auto &v=out[y][x][c];
    double sky=out[mid-14][x][c]*(.5-d/28)+out[mid+14][x][c]*(.5+d/28);
    pencil[j][i][c]=mask*(v-sky);
    v=round(v-pencil[j][i][c]);
   }
  }
 }
}
void floatPencil(){
 double t=sec-53.6,k=t>0?sin(1.47*t)*exp(-.48*t)*s(t/.32):0;
 double a=.25*sin(.5*T)+.11*sin(2*T+.52)+.22*k;
 double cx=1141+17*sin(.5*T)+6*cos(T)+9*k,cy=426+23*cos(.5*T)+5*sin(2*T)-6*k;
 double co=cos(a),si=sin(a);
 for(int y=int(cy)-52;y<cy+52;y++)for(int x=int(cx)-52;x<cx+52;x++){
  double u=1141-L+(x-cx)*co+(y-cy)*si,v=426-U-(x-cx)*si+(y-cy)*co;
  int i=floor(u),j=floor(v);u-=i;v-=j;
  if(i<0||j<0||i>=SW-1||j>=SH-1)continue;
  for(int c=0;c<3;c++){
   auto row=[&](int r){return (1-u)*pencil[r][i][c]+u*pencil[r][i+1][c];};
   out[y][x][c]=clamp(out[y][x][c]+(1-v)*row(j)+v*row(j+1)+.5,0.,255.);
  }
 }
}
Point path(double t){
 return {1008+113*t+11*t*t,219-119*t+7*t*t};
}
Point ring(double dx){
 return {1008+dx,219-.448*dx-.00114*dx*dx};
}
void collision(){
 double t=sec-53;
 if(t<-2.4||t>8)return;
 // A hot fragment, its thin wake, then two swarms shearing along the ring.
 if(t<.48){
  for(int i=75;i>=0;i--){
   double p=i/75.,q=t-p*.48;
   if(q>0)continue;
   auto c=path(q);
   double k=s((q+2.35)/.8)*sq(1-p);
   glow(c.x,c.y,1.52+1.6*p,1.7+p,51*k,1,.65,.38);
   if(i%3==0)glow(c.x,c.y,6,6,8*k,1,.31,.16);
  }
  if(t<0){
   auto p=path(t);double a=s((t+2.35)/.8);
   glow(p.x,p.y,11,11,73*a,1,.47,.23);
   ovalMark(p,4.7,3.8,1.8*t,0xffd099,a);
   glow(p.x+1,p.y-1,3,3,142*a,1,1,.94);
  }
 }
 if(t<0)return;
 double flash=s(t/.25)*exp(-2.1*t);
 glow(1008,219,72,54,149*flash,1,.57,.4);
 glow(1008,219,16,16,342*flash,1,.94,.87);
 glow(1008,219,100,2.4,116*flash,1,.79,.64);
 glow(1110,611,106,14,34*flash,1,.61,.41);
 for(int sign:{-1,1}){
  double d=sign*155*(1-exp(-t*.94));
  for(int j=-38;j<=38;j++){
   auto p=ring(d+j);
   glow(p.x,p.y,2,4,18*s(t/.24)*bell(t/1.76)*bell(j/22.),1,.8,.67);
  }
 }
 for(int j=0;j<175;j++){
  double age=t-.48*sq(rnd()),speed=(rnd()-.55)*131,tilt=(rnd()-.5)*122;
  double life=1.6+5.25*rnd(),r=.5+1.4*sq(rnd());
  if(age<0||age>=life)continue;
  double dx=speed*age/(1+.24*age);
  auto p=ring(dx);
  p.y+=tilt*sin(.9*age)*exp(-.32*age);
  double shine=envelope(age,0,life,.17,life*.7)*(.52+.48*sq(sin(age*3+j)));
  glow(p.x,p.y,r,r*.79,165*shine,1,.75+.2*sin(j),.73+.26*cos(j));
  if(j%7==0)glow(p.x,p.y,3*r,2*r,26*shine);
 }
}
void animate(){
 stars(846,145,354,282);meteor(1188,154);
 glow(1702,129,120,87,9+4*sin(T),1,.68,.44);
 glow(584,181,137,118,(night?7:16)*(1+.45*cos(T)),1,.65,.36);
 for(int i=0;i<4;i++)glow(1134+14*i,601,3,2,43*(1+sin(4*T+i+.7*motion::wind(sec/40.,i))),.35,.93,1);
 double u=(sec-25)/9;
 if(u>0&&u<1){
  double v=.67*u+.33*motion::ease(u);
  double x=1434-634*v,y=116+241*v-72*sin(M_PI*v);
  double a=sin(M_PI*u)*(.81+.19*cos(11*u+sin(7*u)));
  glow(x,y,2,2,197*a);glow(x,y,8,2,56*a);glow(x,y,16,6,21*a);
 }
 collision();
 floatPencil();
}
