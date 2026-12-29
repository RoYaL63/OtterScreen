B fish[160][480][4];
void event(double sec){
 // Seconds 0–20 are a clean loop for the solar crossfade. The day-only
 // koi and its wake must stay entirely inside the second half.
 double t=sec-26;
 if(t<-2||t>5)return;
 double X=938+54*t+9*sin(1.7*t);
 for(int k=0;k<4;k++){
 double age=t+1.02-.47*k;
 if(age<0||age>3.1)continue;
 double R=6+age*34-3*age*age,C=912+k*18;
 for(int y=500;y<560;y++)for(int x=780;x<1090;x++){
 double u=x-C,v=(y-529+.021*u)*4.7,r=hypot(u,v);
 double d=(r-R)/sqrt(1+20*sq(v/(r+.01)));
 if(abs(d)>3)continue;
 double opacity=s(age/.36)*s((3.1-age)/2.6)*(.32+.68*sq(sin(3*atan2(v,u)+k+.4*age)));
 blend(x,y,.49*opacity*exp(-sq(d/.82)),255,227,195);
 }}
 if(abs(t)>1.95)return;
 double alpha=s((1.95-abs(t))/.84);
 for(int x=int(X)-56;x<X+57;x++){
 double u=x-X, phase=t+.0065*u, tail=s((15-u)/68.);
 double level=529-.021*(x-938)+2.7*tail*sin(8*t-u*.048);
 double h=23*phase*phase-6+.00065*u*u;
 double center=level+h+tail*tail*4.6*sin(t*8+.6*sin(3*t)-u*.06);
 for(int y=569;y>=496;y--){
 double depth=y-level,sub=s((depth+.7)/2.);
 double l=u+sub*1.1*sin(.74*depth+t*6);
 double row=y-center+sub*(.25*depth+.7*sin(.3*u+4*t));
 int i=round((l+41)*5.8),j=round(80+row*5.8);
 if(i<0||i>=480||j<0||j>=160)continue;
 auto col=fish[j][i];double opacity=alpha*col[3]/255.;
 if(!opacity)continue;
 double lit=.99-.45*sub;
 blend(x,y,opacity*(1-.41*sub)*exp(-max(0.,depth)/16),col[0]*lit,col[1]*(lit-.04)+sub*60,col[2]*(lit-.09)+sub*52);
 if(depth<0){
 int yy=round(level-depth);
 blend(x+int(2*sin(.78*depth+t*4)),yy,.24*opacity*exp(depth/17),col[0]*.78,col[1]*.83,col[2]);
 }
 if(abs(depth)<.6)blend(x,y,.57*opacity,255,241,222);
 }}
 for(int j=0;j<12;j++){
 double p=(t+.72-.097*j)*2.1;
 if(p<0||p>1)continue;
 double x=916+j*4.4+(j%2?1:-1)*p*(6+j%4*3);
 glow(x,529-(8+j%5*3)*4*p*(1-p),.8,1.17,142*sin(p*M_PI));}
}
