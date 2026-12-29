void blend(int x,int y,double a,double r,double g,double b){
 double rgb[]={r,g,b};for(int c=0;c<3;c++)out[y][x][c]=exposure::channel(out[y][x][c]*(1-a)+rgb[c]*a);
}
void sky(double t){
 for(int j=0;j<10;j++){
 double phase=fmod(t/6.283185307+.19+(j>=4?.49:0)+.042*(j<4?j:j-4),1.);
 double X=655+485*(.69*phase+.31*motion::ease(phase))+13*motion::wind(phase,j),Y=(j<4?195:266)+14*sin(phase*6.28+j*.2)+11*cos(j*4.4)+3*sin(5*t+j);
 double fade=s(phase*8)*s((1-phase)*8)*s((1310-1.13*(Y-94)-X)/65);
 double span=(j<4?8.6:5.7)*(1+.2*cos(j*7.7)),flap=sin((26+j%5)*t+2.25*j);
 double wing=.24+flap*(.12+.48*sq(sin(4*t+j)));
 double tilt=.18*sin(t*4+j);
 for(int y=int(Y)-13;y<=Y+13;y++)for(int x=int(X)-13;x<=X+13;x++){
 double u=(x-X)/span,v=abs(u);
 if(v>1.08)continue;
 double center=Y+span*(tilt*u-wing*v-.08*sin(4*t+j-2*v)*v-.11*sin(v*3.14));
 double alpha=s((1.06-v)*6)*s((1.32-.55*v-abs(y-center))/.95);
 alpha=max(alpha,s((1.18-oval(x,y,X+.35,Y,span*.28,span*.126))*2));
 blend(x,y,alpha*fade*(j<4?.76:.5),60,35,41);
 }}
 for(int j=0;j<9;j++){
 double p=fmod(t/6.283185307*2+.381966*j,1.),q=6.2831853*p;
 bool left=j%2==0;
 double X=(left?395+56*(j%5):1580+40*(j%4))+(left?1:-1)*(110*(.39*p+.61*motion::ease(p))+37*sin(q*1.6+j)+12*sin(q*3+j));
 double Y=(left?105:170)+p*(285+80*cos(j*7.9))+9*sin(2*q+j)+18*motion::wind(p,j,4);
 double angle=.72*sin(q*2+j)+.48*cos(q*3.6+j)+.23,co=cos(angle),si=sin(angle);
 double size=5.1+2*cos(j*2.7),flip=.16+.84*abs(cos(q*3+j));
 for(int y=int(Y)-10;y<=Y+10;y++)for(int x=int(X)-10;x<=X+10;x++){
 double u=((x-X)*co+(y-Y)*si)/size,v=(-(x-X)*si+(y-Y)*co)/size-.13*(1-u*u);
 double a=s((.43*(1-u*u)*flip-abs(v))*size+.42)*s(p*9)*s((1-p)*6);
 if(!a)continue;
 double h=(v<0?.94:.61)*(.77+.23*flip);
 blend(x,y,a*.91,231*h,(120+36*sin(j*4.))*h,61*h);
 }}
}
