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
#include "offshore.h"
#include "weather.h"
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
void animate(){
 coastSky::clouds();
 glitter(660,432,461,223);glitter(1090,586,249,121);
 beacon();
 if(night)meteor(1162,51);
 shore::boat();
 shore::family();
 breakers();
 shore::lizard();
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
