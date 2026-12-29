#pragma once
namespace coastSky {
// Fine mist in two slanting cloud banks. Only their density travels. The
// painted horizon, whiskers, headland and underlying sky are never displaced.
constexpr int left=412,top=128,width=919,height=290,drift=108;
struct Mist {
 float field[height][width+drift*2+2];
 struct Cell {float mask,sun,ray;};
 Cell weather[height][width];
 Mist(){
  for(int j=0;j<height;j++)for(int i=0;i<width+drift*2+2;i++){
   double x=left+i,y=top+j;
   double v=y+.171*x+9*sin(x*.016)+2.2*sin(x*.033);
   field[j][i]=eddy(x*.0109,v*.042)+.082*noise(x*.072,v*.176);
  }
  for(int j=0;j<height;j++)for(int i=0;i<width;i++){
   double x=left+i,y=top+j;
   double sky=envelope(x,left,width+left,158,228)*envelope(y,top,top+height,101,39);
   double limit=min(417.,377.-.14*(x-1140));
   sky*=s((limit-y)/43.)*s((x-412.-.7*max(0.,y-238.))/88.);
   double bank=bell((y+.175*(x-730)-303)/54.)+.77*bell((y+.11*(x-742)-389)/28.);
   double sun=bell((x-688)/189.)*bell((y-374)/83.)*envelope(x,548,1021,62,81);
   double axis=x+.72*(y-311.);
   double rays=(.55*bell((axis-700)/19.)+.34*bell((axis-755)/42.)+.21*bell((axis-625)/16.))
              *envelope(y,278,416,46,16);
   weather[j][i]={float(sky*bank),float(sun),float(rays)};
  }
 }
};
void clouds(){
 static const Mist air;
 double time=sec/80.,phase=tau*time;
 double light=.5+.38*cos(phase*2-3.04+.61*sin(phase))+.12*cos(phase-.54);
 double offset=drift*(1-time),fade=s(time);
 int n=floor(offset);
 double fraction=offset-n;
 for(int j=0;j<height;j++)for(int i=0;i<width;i++){
  const auto &cell=air.weather[j][i];
  if(cell.mask+cell.sun+cell.ray<.001)continue;
  const auto row=air.field[j]+i+n;
  auto density=[&](int k){return row[k]+fraction*(row[k+1]-row[k]);};
  double thin=density(0)*(1-fade)+density(drift)*fade;
  double veil=s((thin-.267-.22*light)/.41)*cell.mask;
  double golden=(night?0.:1.)*light*(cell.sun*(1.12-.68*veil)+.84*cell.ray);
  int x=left+i,y=top+j;
  auto p=out[y][x];
  double glow=bell((thin-.438-.21*light)/.109)*cell.sun;
  double alpha=veil*(night?.165:.24);
  double warm=night?11:73+64*glow;
  // Blend both effects in float before the single conversion back to bytes.
  p[0]=exposure::channel(p[0]+alpha*(warm-p[0])+golden*31);
  p[1]=exposure::channel(p[1]+alpha*((night?26:90+28*glow)-p[1])+golden*21);
  p[2]=exposure::channel(p[2]+alpha*((night?45:119)-p[2])+golden*8);
 }
 if(night)return;
 // Existing crests catch the light as the sun breaks through.
 for(int y=433;y<561;y++)for(int x=562;x<842;x++){
  double u=y-430.,r=(x-688-.22*u)/(53+.49*u);
  auto p=src[y][x];
  double shine=s((p[0]-p[2]+12.)/67.)*s((p[1]-87.)/92.);
  tone(x,y,light*26*shine*bell(r)*s((561-y)/108.),1,.72,.26);
 }
}
}
