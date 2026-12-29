#pragma once
struct Bird{
 double x,y,scale,slope,alpha,turn;
 void shape(double X,double Y,double w,double h,double ang,int color,double opacity=1){
 double co=cos(ang+slope),si=sin(ang+slope);
 double xx=x+scale*(X*cos(slope)-Y*sin(slope)),yy=y+scale*(Y*cos(slope)+X*sin(slope));
 w*=scale;h*=scale;
 double rx=abs(co)*w+abs(si)*h+2,ry=abs(si)*w+abs(co)*h+2;
 for(int l=max(0,int(yy-ry));l<min(H,int(yy+ry+1));l++)for(int i=max(0,int(xx-rx));i<min(W,int(xx+rx+1));i++){
 double u=((i-xx)*co+(l-yy)*si)/w,v=((l-yy)*co-(i-xx)*si)/h,r=u*u+v*v;
 if(r>2.7)continue;
 double a=s(.5+(1-sqrt(r))*min(h,w)*.86)*alpha*opacity;
 double m=clamp(.94-.15*v-.09*u,0.,1.15);
 blend(i,l,a,min(255.,(color>>16)*m),min(255.,((color>>8)&255)*m),min(255.,(color&255)*m));
 }}
 void stroke(double a,double b,double c,double d,double r,int color){shape((a+c)/2,(b+d)/2,hypot(c-a,d-b)*.5+r*.4,r,atan2(d-b,c-a),color);}
 // Wrists follow the shoulder. The primaries trail the wrist on the return stroke.
 void wing(double phase,bool far,double open){
  if(open<.015)return;
  // As the bird banks away, the two wings fan out across the frame.
  if(turn>.001){
   double side=far?-1:1;
   double power=.84+.16*cos(4*sec)+.08*side*sin(3*sec);
   double elbow=sin(phase),tip=sin(phase-.85);
   double root=-5*(1-turn);
   double x1=root+side*(15+6*turn)*open;
   double y1=-6+open*(14*power*elbow-3);
   double x2=x1+side*open*(17+6*turn+5*cos(phase));
   double y2=y1+open*(20*power*tip-4);
   int high=far?0x51637f:0x72829c;
   for(int j=0;j<9;j++){
    double u=j/8.,length=1-.29*u*u;
    double tipX=x1+(x2-x1)*length+side*4*sin(u*M_PI);
    double tipY=y1+(y2-y1)*length+u*open*12;
    stroke(x1-side*5*open,y1+4*open*u,tipX,tipY,open*(2.5-u*.72),j<2?high:0x1c2a43);
   }
   stroke(root,-4,x1,y1,7*open,far?0x25314b:0x425878);
   stroke(x1,y1,x2,y2,3.8*open,high);
   stroke(root,-8,x1,y1-4*open,1.1*open,0xacc5da);
   return;
  }
  double span=open*(far?.8:1.),side=far?-1:1;
  double elbow=sin(phase),wrist=sin(phase-.69);
  double ex=side*(7+11*open)-6,ey=-5+span*(15*elbow-5);
  double tx=ex+side*span*(11+7*cos(phase)),ty=ey+span*(22*wrist-6);
  int ink=far?0x25314b:0x425878;
  for(int j=8;j>=0;--j){
   double t=j/8.,xx=tx+span*(t*18-3),yy=ty+(ey-ty)*t*t*.78;
   stroke(ex-3+t*9,ey+2*t,xx,yy,span*2.7+.35,far?0x172842:0x253754);
  }
  stroke(-4,-5,ex,ey,7*open,ink);
  stroke(ex,ey,tx,ty,4*open,ink);
  stroke(-5,-8,ex,ey-3*open,1.15*open,0xacc5da);
 }
 void draw(double flight,double beat,double gaze){
 double still=1-flight;
 wing(beat-.36,true,flight);
 double tail=11*still+2*sin(3*sec)+1.55*gaze+flight*4*sin(beat-1.08);
 for(double t:{7.31,16.49,32.72,46.6})
  if(sec>t)tail+=9*sin(13*(sec-t))*exp(-5*(sec-t));
 double tx=43*(1-turn)-turn*4,ty=tail+24*turn;
 stroke(9*(1-turn),4,tx+4*turn,ty+3,4,0x151b32);
 stroke(10*(1-turn),2,tx-3*turn,ty,3,0x344c6c);
 stroke(13*(1-turn),0,tx-1,ty-2,1,0x7094b0);
 for(int i:{-6,5}){
 double x0=i+5*flight;
 stroke(i,8,x0,22-14*flight,1.12,0x341e20);
 stroke(x0,22-14*flight,x0-6,23-14*flight,.96,0xab7955);
 stroke(x0,22-14*flight,x0+4,23-14*flight,.8,0x281925);}
 shape(0,0,21-7*turn,15+3*still+.55*sin(5*sec),.19,0x344963);
 double opacity=alpha;
 alpha*=1-turn;
 shape(-3,6,17,11,.12,0xb7afab);
 shape(-11,1,11,12,-.3,0xd97542);
 shape(-13,0,8,7,-.3,0xfdac61);
 double hx=-13+gaze*.65+1.4*motion::wind(sec/60.,2,47),hy=-11-5*still+1.3*sin(3*sec)+gaze;
 alpha=opacity;
 hx+=15*turn;
 shape(hx,hy,12-2*turn,11,0,0x394659);
 alpha*=1-turn;
 shape(hx-4,hy+3,9,8,.35,0xec8742);
 shape(hx-9,hy,6,2.1,0,0x553535);
 stroke(hx-10,hy+2,hx-19,hy+2-gaze*.67,1.8,0x1b1821);
 stroke(hx-10,hy+.2,hx-18,hy+1-gaze*.67,.62,0xfbbb71);
 double eye=1-.86*exp(-sq((sec-15.5)/.08))-.83*exp(-sq((sec-34.7)/.08));
 shape(hx-5.3,hy-.5,2.65,2.85*eye,0,0x0a0c1b);
 shape(hx-6,hy-1.42,.97,1*eye,0,0xffffff);
 shape(hx-3,hy-8,6,1.14,-.27,0xd1e4f1,.83);
 shape(7,-2,16,8,.34,0x1a283e);
 for(int j=0;j<4;j++)stroke(-4+j,-8+3*j,21+j,2+j*1.35,1.95,j==0?0x7594ae:0x415572);
 stroke(-3,-8,9,-5,1.37,0xadc4cf);
 alpha=opacity;
 shape(0,0,11,12,0,0x25374e,turn);
 shape(hx,hy-7,7,.96,-.08,0xaec3d0,turn*.82);
 wing(beat,false,flight);
 }};
void birdFlight(){
 if(sec<3||sec>52)return;
 double u=clamp((sec-3)/4.3,0.,1.),v=clamp((sec-46.52)/5.28,0.,1.);
 double q=1-u,phase=sec*16.1+.88*sin(3*sec)+1.25*motion::wind(sec/60.,37,32);
 double flight=1-s((sec-6.92)/.55)+s((sec-46.26)/.46);
 auto pulse=[](double t,double w){return exp(-sq((sec-t)/w));};
 double step=s((sec-16.1)/.4)-s((sec-32.3)/.42);
 double hop=pulse(16.3,.113)+pulse(32.51,.119);
 double brace=pulse(16.05,.087)+pulse(32.27,.09)+pulse(46.43,.14);
 double settle=pulse(16.52,.083)+pulse(32.74,.085)+pulse(7.37,.13);
 // Both paths live inside the opening above the rail, well below the eaves.
 double turn=s((sec-46.26)/.84);
 double away=1-exp(-3.3*v*v);
 double x=1095+395*q*q-26*step+22*sin(q*9)*sin(q*M_PI)
           -43*(1-exp(-29*v))*exp(-7*v)+365*away;
 double y=413-159*q*q-84*(1-exp(-14*v))-96*away-13*sin(3*M_PI*v)*sin(M_PI*v)+18*sin(q*13)*sin(q*M_PI)
   -12*hop+2.6*settle+3.2*brace+flight*2.8*sin(phase-.6);
 double gaze=-2*pulse(11,.7)+3*pulse(19,.85)-3*pulse(26.63,.43)+2.4*pulse(38,.54)+.63*sin(sec*1.6);
 double pitch=.015-.35*q-.26*sin(2*M_PI*v)+.16*flight*cos(phase-.45)+.041*gaze+.15*brace-.12*settle+.19*pulse(46.61,.3);
 double scale=(.932-.74*q)/(1+5*v+15*v*v);
 Bird bird{x,y,scale,pitch,s(u/.23)*s((1-v)/.34),turn};
 bird.draw(flight,phase,gaze);
}
