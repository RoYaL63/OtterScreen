#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace exposure {
// Saturate before converting to an unsigned byte, including negative light.
inline unsigned char channel(double x){
 return static_cast<unsigned char>(std::clamp(x+.5,0.,255.));
}
// Vary the emitted light continuously without subtracting from dark wood or foliage.
inline double flame(double time,double phase){
 double a=time*(2*M_PI/20);
 double air=motion::wind(time/60.,int(phase*41),37);
 double flutter=.32*air+.23*sin(13*a+phase+.64*sin(7*a))
                 +.086*cos(31*a+phase)+.045*sin(49*a+.8*phase)+.18*sin(5*a+phase);
 return .48+.43*tanh(1.37*flutter);
}
// Two sub-frame samples within a half-frame shutter. Only moving pixels change.
// Use positive offsets so wraps of periodic particle paths remain well defined.
template<class Image,class Draw>
void frame(Image &out,int index,Draw draw){
 static unsigned char first[sizeof(Image)];
 auto final=reinterpret_cast<unsigned char*>(&out);
 draw(index+.11);
 std::memcpy(first,final,sizeof(Image));
 draw(index+.39);
 for(size_t i=0;i<sizeof(Image);i++)
  final[i]=(unsigned(first[i])+final[i]+1)>>1;
 if(std::fwrite(final,1,sizeof(Image),stdout)!=sizeof(Image))std::exit(1);
}
}
