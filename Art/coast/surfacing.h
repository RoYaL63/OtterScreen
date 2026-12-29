#pragma once
// Only the flukes surface. A fixed silhouette moves on an arc through a
// separate waterline. The tips are never pulled apart to make the dive.
void wake(double x,double y,double progress,double radius,double intensity){
 if(progress<=0||progress>=1)return;
 double r=radius*(1-sq(1-progress));
 double fade=s(progress/.22)*s((1-progress)/.73);
 for(int j=0;j<288;j++){
  double angle=tau*j/288.,u=r*cos(angle);
  double v=r*.108*sin(angle)+.48*sin(6*angle+progress*4)+.47*cos(11*angle+2*progress);
  double fragment=.52+.36*cos(8*angle+3*progress)+.2*cos(23*angle+2*progress);
  fleck(x+u,y+v,fade*intensity*fragment*(1-.64*pow(cos(angle),6)),night?0x9fe5ee:0xffebc8);
 }
}
void whale(){
 double t=sec-55;
 if(t<=0||t>=14)return;
 Ink edge=night?0x7099b6:0x91b3c1,skin=night?0x091b32:0x183143,foam=night?0x86bdd7:0xfff2d9;
 double lift=motion::ease((t-1.11)/4.92),dive=motion::ease((t-6.35)/4.38);
 double q=lift-dive,level=494-.41*sin(t*2.7);
 double x=947+14*lift+8*dive+5*q,y=level+32-64*q;
 double angle=-.067-.105*lift+.264*dive;
 double co=cos(angle),si=sin(angle);
 auto line=[&](double dx){return level+.77*sin(.178*dx-2.6*t)+.43*sin(.51*dx+2.7*t);};
 auto top=[](double u){
  double v=abs(u)/53.;
  return -5.3*motion::ease(v/.17)-7.4*sin(M_PI*v)-10.8*v+.53*sin(10*v+u*.036);
 };
 auto depth=[](double u){
  double v=abs(u)/53.;
  return 9*(1-v)+12*pow(max(0.,sin(v*M_PI)),.67)+.94*sin(v*25)*sin(v*M_PI);
 };
 auto at=[&](double u,double v){return Point{x+u*co-v*si,y+v*co+u*si};};
 // A low swell precedes the dive, with no second shape under the surface.
 wake(x+6,level+1,(t-.22)/5.8,84,.34);
 for(int j=int(y)-30;j<=level+2;j++)for(int i=int(x)-57;i<x+58;i++){
  double above=line(i-x)-j;
  if(above<-.85)continue;
  double u=(i-x)*co+(j-y)*si,v=(j-y)*co-(i-x)*si;
  double r=clamp(v/36.,0.,1.);
  double trunk=(7.6+7.5*r*r+4*bell(v/6.))-abs(u-9*r*r);
  double stock=s((trunk+.62)/1.31)*s((v+.7)/3.3);
  double h=top(u),span=depth(u);
  double blade=abs(u)>53?0:s((v-h+.8)/1.7)*s((h+span-v+.8)/1.7);
  double a=max(blade,stock)*s((above+.76)/1.8);
  if(a<.001)continue;
  double shine=.051+.14*bell((v-h-3)/3.)+.042*noise(.51*u,.14*v);
  double rim=.39*bell((v-h-.33)/.86);
  double grey=blade*(shine+rim)+(1-blade)*(.046+.21*bell((trunk-2)/2.4));
  tint(i,j,a,skin);
  tint(i,j,a*grey,edge);
  tint(i,j,a*.19*bell(above/3.3),foam);
 }
 // Drops separate from the trailing edge at slightly different times.
 for(int j=0;j<116;j++){
  double dt=t-4.09-3.78*grain(j,14);
  if(dt<=0||dt>1.3)continue;
  double u=(grain(j,42)-.5)*103;
  auto p=at(u,top(u)+depth(u)+76*dt*dt);
  if(p.y<line(p.x-x))fleck(p.x+dt*1.52,p.y,(1-dt/1.3)*.84,foam);
 }
 double wash=envelope(t,1.1,12.2,2.7,3.8);
 for(int j=-58;j<=57;j++){
  double v=j/59.,a=wash*(1-v*v)*(.64+.36*sin(j*.19+t*2.7)),l=line(j);
  l+=.81*sin(j*.31+t*3.1)+.57*cos(j*.64-t);
  glow(x+j,l,.74,1.32,38*a*(.6+.38*sin(.51*j+3*t)));
  fleck(x+j,l+4.6*(grain(j,23)-.5),a*.53,foam);
 }
 double splash=envelope(t,8.05,12.35,1.32,2.48);
 for(int j=0;j<210;j++){
  double b=grain(j,850)-.5,phase=fract(t*.89+grain(j,224));
  double X=x+114*b*(1+phase*.6);
  double Y=level+4*sin(25*b)-58*phase*(1-phase)*splash;
  fleck(X,Y,splash*(1-phase),foam);
 }
 wake(x,level,(t-8.55)/5.43,110,.51);
}
