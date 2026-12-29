#pragma once

// Side profile of a humpback. The crown and the blowholes emerge first,
// then the back rolls forward and the low, recurved dorsal fin follows.
double backHeight(double u,double t){
 double head=s((u-5)/48.);
 double roll=s((t-3.63)/2.58);
 double radius=sqrt(max(0.,1-sq((u+10)/99.)));
 double surface=33*radius-4+6*bell((u-23)/24.)+head*(10-7*s((u-72)/17.));
 double curved=32*sqrt(max(0.,1-sq((u+27)/83.)))-3;
 curved-=12*s((u+12)/45.)+7*s((-u-76)/32.);
 surface+=(curved-surface)*roll;
 surface-=65*(1-s((t-.05)/3.03))*(1-.0038*u);
 surface-=17*s((t-3.72)/2.05)*s((u+3)/71.);
 surface-=50*s((t-6.28)/3.22);
 // The dorsal fin breaks the surface behind the highest part of the roll.
 double z=u+43-8*roll;
 double fin=(z<0?bell(z/2.63):bell(z/10.7))*9.1;
 surface+=(fin-1.6*bell((z+4.4)/3.2))*envelope(t,3.35,7.83,1.48,1.49);
 return surface;
}
void spout(double x,double y,double t,Ink spray){
 // A short impulse followed by a drifting plume. Mist retains its launch
 // position on the water even as the whale swims ahead.
 if(t<2.22||t>6.36)return;
 // Accumulate optical density before compositing. Individual puffs
 // scatter ambient light without clipping to white over the bright horizon.
 constexpr int left=875,top=349,width=225,height=151;
 float mist[height][width]{};
 for(int j=0;j<570;j++){
  double start=2.22+1.27*grain(j,703),age=t-start;
  double life=1.48+1.34*grain(j,131);
  if(age<0||age>=life)continue;
  double q=age/life,jet=1-exp(-2.44*age);
  double strength=.48+.52*bell((start-2.63)/.52);
  double lateral=grain(j,561)-.5;
  double h=(41+32*grain(j,77))*strength;
  double wind=21*age*age/(1+age);
  double X=x+23-11*age+wind+lateral*(3.3+55*jet*jet)+2*sin(j+age*3)*jet-left;
  double Y=y-backHeight(23,start)-h*jet+19*q*q+3.1*jet*cos(4*age+j)-top;
  double w=1.29+3.6*jet+5*q,weight=s(age/.08)*pow(1-q,2.12);
  for(int l=max(0,int(Y-2.6*w));l<=min(height-1,int(Y+2.6*w));l++){
   double amount=weight*bell((Y-l)/(1.31*w));
   for(int i=max(0,int(X-2*w));i<=min(width-1,int(X+2*w));i++)
    mist[l][i]+=amount*bell((X-i)/w);
  }
 }
 for(int j=0;j<height;j++)for(int i=0;i<width;i++){
  double k=1-exp(-.056*mist[j][i]);
  double light=.55+.19*noise((i+4*t)*.11,(j+10*t)*.12);
  tint(left+i,top+j,k*light,night?0x95bdd1:0xfff9ea);
 }
 for(int j=0;j<240;j++){
  double dt=t-2.37-grain(j,371)*1.12;
  if(dt<=0||dt>1.91)continue;
  double height=dt*(1.9-dt)*(28+43*grain(j,852));
  double X=x+23+dt*(38*grain(j,62)-14);
  double Y=y-backHeight(23,t-dt)-height+24*dt*dt;
  if(Y<y-backHeight(X-x,t))fleck(X,Y,.48*envelope(dt,0,1.91,.09,.67),spray);
 }
}
void surfacing(double x,double y,double t,Ink skin,Ink edge,Ink foam){
 if(t<=0||t>=10.3)return;
 double a=envelope(t,.18,10.3,1.43,2.16);
 double headUp=envelope(t,1.56,5.97,1.39,1.57);
 double height=backHeight(24,t);
 for(int i=int(x)-118;i<=x+96;i++){
  double u=i-x,h=backHeight(u,t);
  double surface=y+.89*sin(.18*u-2.46*t)+.47*sin(.45*u+t);

  double width=s((u+103)/25.)*s((95-u)/10.);
  double lift=.34+.66*s((h+9)/12.);
  // Broken reflection and the line of displaced water, before the blow.
  for(int j=0;j<9;j++){
   double ripple=sin(.138*u+j*.9-t*3.1);
   tint(i,surface+j,width*lift*a*.34*bell(j/5.)*(.65+.35*ripple),skin);
  }
  if(h>0&&u<89){
   for(int j=int(y-h-2);j<surface+1;j++){
    double depth=j-y+h,above=surface-j;
    double cover=s((depth+.6)/1.4)*s((above+.62)/1.36);
    if(!cover)continue;
    double shine=.086+.21*bell((depth-3)/4.)+.13*bell((depth-.74)/1.03)
     +.078*noise(.089*u,depth*.34)+.079*bell((u+32)/21.);
    double fore=s((u-33)/19.);
    double mouth=y-height+19.5-.16*(u-38)-.0018*sq(u-42);
    double chin=fore*s((j-mouth)/3.);
    double grooves=.05+.078*cos(.79*(u-.51*(j-mouth))+.003*sq(u));
    tint(i,j,cover,skin);
    tint(i,j,cover*(shine+chin*(.29+grooves)),edge);
    tint(i,j,fore*cover*.92*bell((j-mouth)/1.44),0x071624);
    tint(i,j,cover*fore*.38*bell((j-mouth+1.9)/.89),foam);
    // Sun glint on the leading slope and a cooler wash at the waterline.
    tint(i,j,cover*.285*bell((depth-.5)/.85),foam);
    tint(i,j,cover*.22*bell(above/3.5),edge);
   }
  }
  double breaker=a*lift*width*(.43+.28*cos(.33*u+t*4)+.24*sin(.77*u-3*t));
  for(int j=0;j<3;j++){
   double pos=surface+j-1+1.3*sin(.12*u+4*j-2*t)+1.2*sin(1.7*i+j+t);
   fleck(i,pos,breaker*(.84-.24*j)*(.42+.64*grain(i,j)),foam);
  }
 }
 if(headUp>0){
  double eyeY=y-height+18.7;
  double visible=s((y-eyeY-1)/5.)*headUp;
  ovalMark({x+36,eyeY},3.5,1.99,-.19,edge,.76*visible);
  ovalMark({x+36,eyeY},2.63,1.69,-.19,0x040e1a,visible);
  fleck(x+36.7,eyeY-.41,.93*visible,foam);
  // Knobbles along the rostrum, and two shallow creases at the blowholes.
  for(int j=0;j<13;j++){
   double u=34+3.91*j,l=y-backHeight(u,t);
   ovalMark({x+u,l+1.74+1.03*sin(j*4.)},1.53,1.18,0,skin,.79*headUp);
   fleck(x+u-.26,l+.42+.61*sin(j*4),headUp*.71,foam);
  }
  ovalMark({x+23,y-height+.9},4,1.22,0,skin,.84*headUp);
 }
 spout(x,y,t,foam);
 for(int j=0;j<132;j++){
  double k=grain(j,34),q=fract(.7*t+grain(j,101)),u=86-38*k+19*q;
  double h=backHeight(u-8,t);
  if(h<0)continue;
  double burst=(.26+.74*grain(j,827))*16*q*(1-q);
  fleck(x+u,y-burst+2*cos(3*u),s(h/7.)*headUp*(1-q)*.86,foam);
 }
 ripple(x+29,y,(t-.38)/5.7,116,.36);
}
