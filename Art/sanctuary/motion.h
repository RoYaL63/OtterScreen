#pragma once
#include <cmath>
#include <cstdint>
namespace motion {
inline double ease(double t) {
 t=std::fmin(1.,std::fmax(0.,t));
 return t*t*t*(10+t*(6*t-15));
}
// Periodic gradient noise. Delayed samples give trailing edges their own inertia.
inline double wind(double turns,int seed,int cells=7) {
 double u=(turns-std::floor(turns))*cells;
 int i=int(u);
 auto gradient=[&](int k){
  uint32_t v=uint32_t(seed)*2654435761u+uint32_t(k%cells)*2246822519u;
  v^=v>>16;v*=0x7feb352du;v^=v>>15;
  return (v&1?1.:-1.)*(.6+(v>>1)/2147483648.);
 };
 double f=u-i,a=ease(f);
 return (1-a)*gradient(i)*f+a*gradient(i+1)*(f-1);
}
inline double spring(double t,double freq,double decay) {
 if(t<=0)return 0;
 double w=t*freq;
 return 1-std::exp(-decay*t)*(std::cos(w)+decay/freq*std::sin(w));
}
}
