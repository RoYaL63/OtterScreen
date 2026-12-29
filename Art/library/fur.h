#pragma once
#include "../sanctuary/paint.h"
#include <vector>

// Small vector layer for the squirrel only. Resample after painting all the
// overlapping fur, so that single hairs don't flicker on the pixel grid.
namespace canopy {
using P = Point;
inline P cubic(P a,P b,P c,P d,double u){
 double v=1-u;
 return a*(v*v*v)+b*(3*u*v*v)+c*(3*u*u*v)+d*(u*u*u);
}
struct Path {
 std::vector<P> p;
 Path(P start):p{start}{}
 Path &to(P b,P c,P end){
  P a=p.back();
  for(int j=1;j<=12;j++)p.push_back(cubic(a,b,c,end,j/12.));
  return *this;
 }
};
struct Pose {
 P center;
 double co,si;
 Pose(P c,double angle,double z):center(c),co(z*cos(angle)),si(z*sin(angle)){}
 P operator()(P a)const{return center+P{a.x*co-a.y*si,a.y*co+a.x*si};}
 P local(P b)const{
  P d=b-center;
  return P{d.x*co+d.y*si,d.y*co-d.x*si}*(1/(co*co+si*si));
 }
};
struct Color {
 float r,g,b;
 Color(Ink i):r(i>>16),g(i>>8&255),b(i&255){}
 Color(float r=0,float g=0,float b=0):r(r),g(g),b(b){}
 Color mix(Color c,float k)const{return {r+(c.r-r)*k,g+(c.g-g)*k,b+(c.b-b)*k};}
};
struct Layer {
 // Local tree coordinates relative to the upper left of the window detail.
 static constexpr int S=5,N=144,side=N*S;
 struct Pixel { float r,g,b,a; };
 Pixel data[side][side];
 std::vector<float> rows[side];
 int left,top;
 Pose space{{0,0},0,1};
 void start(P p){
  left=floor(p.x)-N/2;top=floor(p.y)-N/2;
  memset(data,0,sizeof data);
 }
 P project(P a)const{return (space(a)-P{left-.5,top-.5})*S;}
 // Scan convert closed Bézier contours. Colors are premultiplied and
 // interpolated along a local axis, never sampled from the underlying tree.
 void fill(const Path &path,Color lit,Color shade,P a,P b,float alpha=1){
  P u=project(a),v=project(b)-u;
  v=v*(1/max(.0001,v.x*v.x+v.y*v.y));
  int low=side,high=0;
  P last=project(path.p.back());
  for(auto p:path.p){
   P next=project(p),lo=last,hi=next;last=next;
   if(lo.y>hi.y)swap(lo,hi);
   int y0=max(0,int(ceil(lo.y-.5))),y1=min(side,int(ceil(hi.y-.5)));
   if(y1<=y0)continue;
   low=min(low,y0);high=max(high,y1);
   double slope=(hi.x-lo.x)/(hi.y-lo.y);
   for(int y=y0;y<y1;y++)rows[y].push_back(lo.x+(y+.5-lo.y)*slope);
  }
  for(int y=low;y<high;y++){
   auto &xs=rows[y];sort(xs.begin(),xs.end());
   for(size_t j=1;j<xs.size();j+=2){
    int x0=max(0,int(ceil(xs[j-1]-.5))),x1=min(side,int(ceil(xs[j]-.5)));
    for(int x=x0;x<x1;x++){
     auto &d=data[y][x];
     auto c=lit.mix(shade,s((x+.5-u.x)*v.x+(y+.5-u.y)*v.y));
     d={c.r*alpha+d.r*(1-alpha),c.g*alpha+d.g*(1-alpha),
        c.b*alpha+d.b*(1-alpha),alpha+d.a*(1-alpha)};
    }
   }
   xs.clear();
  }
 }
 void solid(const Path &path,Color c,float opacity=1){fill(path,c,c,{0,0},{1,0},opacity);}
 void round(P p,double w,double h,Color c,float alpha=1){
  constexpr double k=.55228475;
  Path path({p.x+w,p.y});
  path.to(p+P{w,k*h},p+P{k*w,h},p+P{0,h})
      .to(p+P{-k*w,h},p+P{-w,k*h},p+P{-w,0})
      .to(p+P{-w,-k*h},p+P{-k*w,-h},p+P{0,-h})
      .to(p+P{k*w,-h},p+P{w,-k*h},p+P{w,0});
  solid(path,c,alpha);
 }
 // A fine, tapered, curved brushstroke.
 void lock(P root,P mid,P tip,double radius,Color color,float alpha){
  P d=tip-root;
  P n=P{-d.y,d.x}*(radius/max(.01,hypot(d.x,d.y)));
  solid(Path(root).to(root*.4+mid*.6+n,mid+n,tip)
          .to(mid-n,root*.4+mid*.6-n,root),color,alpha);
 }
 void composite(){
  for(int j=0;j<N;j++)for(int i=0;i<N;i++){
   double x=left+i,y=top+j;
   // Trace the edges of the actual wooden window frame, including its lean.
   double mask=envelope(x,95+.045*y,208.3+.031*y,1.8,2.1)
              +envelope(x,224.1+.035*y,356+.026*y,2.1,2.8);
   if(mask<=0)continue;
   Pixel sum{};
   for(int iy=0;iy<S;iy++)for(int ix=0;ix<S;ix++){
    const auto &p=data[j*S+iy][i*S+ix];
    sum.r+=p.r;sum.g+=p.g;sum.b+=p.b;sum.a+=p.a;
   }
   if(sum.a<.01)continue;
   int X=1492+int(x),Y=72+int(y);
   if(unsigned(X)>=W||unsigned(Y)>=H)continue;
   double veil=night?.77:.82;
   double light=.955+.044*sin(.086*x+.047*y)+.037*sin(.24*x-.19*y);
   double k=light/sum.a;
   blend(X,Y,veil*mask*sum.a/(S*S),sum.r*k,sum.g*k,sum.b*k);
  }
 }
};
}
