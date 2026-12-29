void event(double sec){
 double a=exp(-sq((sec-2.3)/.65))+.64*exp(-sq((sec-26.8)/.98));
 glow(1029,61,17,17,30*a);glow(1029,61,5,5,95*a);
 glow(1029,61,.9,12,168*a);glow(1029,61,9,.86,140*a);glow(1029,61,1.9,1.9,230*a);

 for(int j=0;j<2;j++){
 bool white=j==1;
 double t=sec-(white?5.7:6.48),dir=white?1:-1;
 if(t<-2||t>3.5)continue;
 double cx=(white?833:873)+dir*(58*t+10*sin(1.62*t+.2*j)),cy=white?524:491;
 for(int k=0;k<3;k++){
 double age=t+1.02-.62*k;
 if(age<0||age>2.42)continue;
 double C=(white?833:873)+dir*(-33+41*k),R=6+age*38-4*age*age;
 for(int y=cy-16;y<=cy+16;y++)for(int x=C-78;x<C+78;x++){
 double dx=x-C,dy=(y-cy)*5,r=hypot(dx,dy),delta=(r-R)/sqrt(1+24*sq(dy/(r+.01)));
 if(abs(delta)>2.6)continue;
 double opacity=s(age/.44)*s((2.42-age)/1.92)*(.22+.78*sq(sin(3*atan2(dy,dx)+k+.4*age)));
 blend(x,y,.44*opacity*exp(-sq(delta/.79)),140,210,233);
 }}
 double strength=s((1.52-abs(t))/.84);
 if(!strength)continue;
 for(int xx=cx-58;xx<cx+59;xx++){
 double x=white?xx:2*cx-xx;
 double u=32-(x-cx)/.79;
 if(u<0||u>102)continue;
 double q=t*5.45-u*.079+.28*sin(3*t-.035*u),tail=s((u-21)/69);
 double water=cy+1.9*tail*sin(q)+.02*(x-cx);
 double z=t-.009*(u-32);
 double center=water-6.1+23*z*z+.00195*sq(u-32)+tail*tail*3.4*sin(q);
 for(int y=cy+37;y>=cy-27;y--){
 double deep=y-water,sub=s((deep+.9)/1.8);
 double d=(y-center+sub*(.22*deep+.68*sin(.24*u+5*t)))/.705,h=abs(d);
 double alpha=strength*(1-.73*sub)*exp(-max(0.,deep)/11);
 auto paint=[&](double opacity,double r,double g,double b){
 blend(xx,y,opacity*alpha,r*(1-.68*sub),g*(1-.44*sub)+sub*24,b*(1-.33*sub)+sub*42);
 // A broken waterline highlight, never a mirrored copy of either fish.
 if(deep<0 && deep>-2.6)
  blend(xx,round(water+1),.065*opacity*strength*(1+.44*cos(.4*xx+3*t)),128,190,224);
 if(abs(deep)<.65)blend(xx,y,opacity*.62*strength,160,222,247);
 };
 double width=11.8*sqrt(max(0.,1-sq((min(u,12.)-12)/12)))*(1-.83*s((u-16)/55));
 double fin=0;
 for(int k:{-1,1}){
 double p=(u-17)/25;
 if(p>0&&p<1){
 double line=9+6*sin(p*1.72)+2.5*sin(q+.7*k)*p;
 fin=max(fin,s((3.75*sin(p*M_PI)-abs(d*k-line)+.95)/1.9));}
 p=(u-62)/37;
 if(p>0&&p<1){
 double line=1+9*s(p*1.25)+1.4*sin(q)*p;
 fin=max(fin,s((4.25*pow(sin(p*M_PI),.77)-abs(d*k-line)+.96)/1.92));}
 p=(u-42)/17;
 if(p>0&&p<1)fin=max(fin,s((1.95*sin(p*M_PI)-abs(d*k-(6+5*p))+.9)/1.8));
 }
 if(fin>0)paint(fin*.87,white?142:37+28*(1-fin),white?201:84+44*(1-fin),white?221:131+52*(1-fin));
 double body=s((width-h+1)/2)*s((72-u)/7)*s((u+1)/2);
 if(body<=0)continue;
 double edge=s((h-width+2.25)/2.3),high=exp(-sq((d+width*.53)/2.5));
 double light=.90-.11*d/(width+.1)+.09*high;
 double spot=s((5.65-hypot(u-16,d+2.2))/1.55);
 double eye=s((2-hypot(u-6,h-6.1))/1.45);
 double ridge=s((u-25)/10)*s((61-u)/13)*exp(-sq((d+.9*sin(u*.18))/1.1));
 double intensity=white?1-spot:spot;
 intensity=intensity*(1-eye)+(white?0:1)*eye;
 double rim=(white?15:126)*edge+high*14+ridge*(white?-42:49);
 paint(.95*body,6+min(246.,intensity*226*light+rim*.59),15+min(239.,intensity*233*light+rim*.83),35+min(220.,intensity*224*light+rim));
 }
}
}}
