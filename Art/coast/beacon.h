#pragma once

// Project a horizontal rotating beam onto the sky. The far part of the
// rotation passes behind the lantern, while the near sweep lights the lens.
void beacon(){
 double angle=tau*sec/16.-.91;
 double dx=sin(angle),face=cos(angle),dy=.031+.19*face;
 double projection=hypot(dx,dy),ux=dx/projection,uy=dy/projection;
 double X=1631+14*dx,Y=114+2*face;
 double direct=pow(max(0.,face),36);
 double length=projection*(835+95*face);
 double rear=s((-face-.01)/.45);
 double scatter=(night?67.:28.)*(.44+.56*s((face+1.)/1.35));
 for(int y=0;y<320;y++)for(int x=740;x<W;x++){
  double along=(x-X)*ux+(y-Y)*uy;
  if(along<=0||along>=length)continue;
  double u=along/length,side=(x-X)*uy-(y-Y)*ux;
  double r=6+u*(56+8*face);
  if(abs(side)>2.7*r)continue;
  double mask=1-rear*s((31-abs(x-1631.))/9.)*s((y-77.)/14.);
  double depth=exp(-2.1*u)*(1-s((u-.59)/.41))*s(along/18.);
  double profile=.51*bell(side/(r*.71))+.27*bell(side/(r*1.29))
               +.22*(1-s((abs(side/r)-.54)/.54));
  double haze=.91+.19*noise(x*.026,y*.034);
  double light=scatter*mask*depth*profile*haze;
  tone(x,y,light,1,.86,.55);
 }
 glow(X,Y,7,9,(night?113:67)*(1-rear)+26,1,.87,.57);
 glow(X,Y,23,17,15+78*direct,1,.78,.43);
 glow(X,Y,76,45,(night?46.:19.)*direct,1,.73,.45);
 glow(X,Y,70,2.4,21*direct,1,.87,.62);
}
