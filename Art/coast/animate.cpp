#include "../sanctuary/light.h"
// Narrow bands along the painted gulls. Reconstruct the sky once between
// the two edges. Only the distant crossing remains, once per loop.
void prepare(){
 static float sky[245][332][3];
 int lo[332]{},hi[332]{};
 double guides[][6]={{225,149,244,126,262,118},{262,118,276,115,290,96},
                     {290,96,301,91,321,85},{145,185,171,197,198,202},
                     {99,234,119,226,141,215}};
 for(int x=97;x<324;x++){
  double top=260,bottom=0;
  for(auto &g:guides){
   if(x<g[0]-2||x>g[4]+2)continue;
   int i=x<g[2]?0:2;
   double y=g[i+1]+(x-g[i])*(g[i+3]-g[i+1])/(g[i+2]-g[i]);
   double r=(g[0]>200?11:7);
   top=min(top,y-r);bottom=max(bottom,y+r);
  }
  if(bottom<top)continue;
  if(x>=265&&x<=293){top=min(top,80.);bottom=max(bottom,132.);}
  if(x>=246&&x<=265){top=min(top,103.);bottom=max(bottom,131.);}
  int u=x+1116,l=floor(top),h=ceil(bottom);
  lo[x]=l;hi[x]=h;
  for(int y=l;y<=h;y++){
   double a=(y-l)/double(h-l);
   for(int c=0;c<3;c++)
    out[y][u][c]=round(out[l][u][c]*(1-a)+out[h][u][c]*a);
  }
 }
 for(int y=65;y<245;y++)for(int x=90;x<332;x++)for(int c=0;c<3;c++)
  sky[y][x][c]=out[y][x+1116][c];
 for(int step=0;step<166;step++)
  for(int x=97;x<324;x++)for(int y=lo[x]+1;y<hi[x];y++)for(int c=0;c<3;c++)
   sky[y][x][c]=.25f*(sky[y-1][x][c]+sky[y+1][x][c]+sky[y][x+1][c]+sky[y][x-1][c]);
 for(int x=97;x<324;x++)for(int y=lo[x]+1;y<hi[x];y++)for(int c=0;c<3;c++)
  out[y][x+1116][c]=round(sky[y][x][c]);
}
#include "beacon.h"
#include "surfacing.h"
void breakers(){
 // Spray lands back on the rock. The underlying cliff remains still.
 for(int i=0;i<3;i++){
  double u=fract(sec/80.*(10+i*3)+.36*i);
  if(u>.6)continue;
  double x[]={1381,1718,1051},y[]={534,623,563};
  for(int j=0;j<154;j++){
   double k=grain(j,i),t=u*3.3-.5*grain(i+17,j);
   if(t<0||t>1.26)continue;
   double strength=(i==2?.4:1)*(.5+.5*grain(j,81));
   double X=x[i]+38*(grain(j,5)-.5)+t*(55*k-11);
   double Y=y[i]+7*sin(17*k)-t*(1.22-t)*134*strength;
   double a=envelope(t,0,1.26,.15,.55);
   glow(X,Y,1.18,1.72,54*a*strength);
  }
 }
}
void whale(){
 double t=sec-52;
 if(t<=0||t>=16)return;
 Ink edge=night?0x6892ad:0x9ebec5,skin=night?0x091b32:0x183143,foam=night?0x75b4cc:0xfff1d8;
 double x=881+129*(1-sq(1-t/16.)),y=492+2*sin(1.7*t);
 surfacing(x,y,t,skin,edge,foam);
 // The tail stock rises first. The two lobes flex and follow it under.
 double q=envelope(t,6.6,13.3,3.3,3.2);
 double centre=x-46+13*q,root=y+9-43*q+6*(1-s((t-7.25)/1.9));
 if(q>0){
  // The peduncle curves away from the viewer and is veiled at the waterline.
  for(int j=root-2;j<y+1;j++){
   double v=clamp((j-root+2)/(y+2-root),0.,1.);
   double w=7.6+7.5*sq(v)+4*bell(v*5.);
   for(int i=-w;i<=w;i++){
    double xx=centre+i+v*v*14;
    tint(xx,j,s(q*2)*s((y+1-j)/7.),skin);
    tint(xx,j,q*.33*bell((i+w-2)/2.1),edge);
   }
  }
  for(int side:{-1,1})for(int j=0;j<=53;j++){
   double v=j/53.,u=1-v;
   double tip=sin(t*1.65-2*v+side*.4);
   double open=s((t-7.79)/1.3);
   double top=root+(1-open)*(16*v*v+7*v)+open*(-(9+7*side)*v-7*sin(v*M_PI)-5*motion::ease(v/.16)+5*v*tip);
   double thickness=9*u+12*pow(sin(v*M_PI),.64)+1.2*sin(v*25)*sin(v*M_PI);
   double xx=centre+side*j;
   for(int i=0;i<thickness;i++){
    double yy=top+i;
    if(yy>y)continue;
    double grey=.045+.13*bell((i-3)/3.)+.038*grain(j,side+20);
    tint(xx,yy,s(q*3),skin);
    tint(xx,yy,(i==0?.45:grey)*s(q*3),edge);
   }
   if(j%3==0&&t>9.15){
    double h=fract(.86*t+grain(j,14)),yy=top+thickness+60*h*h;
    if(yy<y)fleck(xx,yy,.84*q*sq(1-h),foam);
   }
  }
  for(int j=-35;j<=36;j++){
   double v=j/36.,a=q*(1-v*v);
   glow(centre+12+j,y+sin(j*.32+t),.72,1.3,49*a*(.62+.38*sin(.5*j+t*3)));
   fleck(centre+13+j,y+1+3*(grain(j,23)-.5)+sin(.29*j+t),a*.56,foam);
  }
 }
 double splash=envelope(t,10.8,15.7,.95,3.2);
 for(int j=0;j<240;j++){
  double b=grain(j,850)-.5,p=grain(j,224);
  double phase=fract(t*.89+p);
  double X=centre+123*b*(1+phase*.6);
  double Y=y+5*sin(25*b)-60*phase*(1-phase)*splash;
  fleck(X,Y,splash*(1-phase),foam);
 }
 ripple(centre,495,(t-11)/4.99,124,.66);
}
void animate(){
 glitter(660,432,461,223);glitter(1090,586,249,121);
 beacon();
 if(night)meteor(1162,51);
 breakers();
 whale();
 for(int j=0;j<4;j++){
  double u=(sec-23-j*.4)/12;
  if(u<=0||u>=1)continue;
  double v=.59*u+.41*motion::ease(u),air=motion::wind(sec/40.-.005*j,3,11);
  double phase=sec*(7.6+.24*j)+2*j+air;
  double flap=.18+.82*motion::ease(.5+.5*sin(14*u+j));
  double x=650+719*v+30*air,y=213-72*v+24*sin(7*v)+j*13+23*motion::wind(sec/40,j+3,12)+2*flap*cos(phase);
  for(int i=-12;i<=12;i++){
   double p=abs(i)/12.,v=y-7*p*flap*sin(phase-.85*p)-4*sin(p*M_PI)+i*air*.36;
   glow(x+i,v,1.09,1.22,67*sin(M_PI*u)*(1-p*.55),1,.96,.89);
  }
 }
}
