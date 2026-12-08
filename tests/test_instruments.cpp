#include "instruments.h"
#include <numbers>
#include <cstdio>
int main(){
 using namespace Instruments;
 auto dc=measure({{0,8}});if(!dc||dc->mean!=8||dc->rms!=8||dc->frequency)return 1;
 auto ramp=measure({{0,0},{.01,.01},{1,1}});if(!ramp||std::abs(ramp->mean-.5)>1e-12||std::abs(ramp->rms-std::sqrt(1.0/3))>1e-12||ramp->frequency)return 2;
 std::vector<Sample> sine;for(int i=0;i<=4000;++i){double t=i*1e-6;sine.push_back({t,2*std::sin(2*std::numbers::pi*1000*t)});}
 auto ac=measure(sine);if(!ac||std::abs(ac->rms-std::sqrt(2.0))>1e-5||std::abs(ac->mean)>1e-10||!ac->frequency||std::abs(*ac->frequency-1000)>1e-5)return 3;
 if(measure({})||measure({{0,1},{0,2}})||measure({{0,std::numeric_limits<double>::infinity()}}))return 4;
 auto zero=measure({{0,0},{1,0}});if(!zero||zero->rms!=0||zero->frequency)return 5;
 std::vector<Sample> delayed;for(auto p:sine)delayed.push_back({p.t,3+0.5*std::sin(2*std::numbers::pi*1000*(p.t-.000125))});
 auto timing=relativeTiming(sine,delayed);if(!timing||std::abs(timing->delay-.000125)>1e-8||std::abs(timing->phase+45)>.01)return 6;
 if(relativeTiming(sine,{{0,0},{1,1}})||relativeTiming(sine,std::vector<Sample>(sine.size(),{0,0})))return 7;
 auto different=delayed;for(auto& p:different)p.y=std::sin(2*std::numbers::pi*1200*p.t);if(relativeTiming(sine,different))return 8;
 auto reverse=relativeTiming(delayed,sine);if(!reverse||std::abs(reverse->phase-45)>.01)return 9;
 if(dc->acRms!=0||zero->acRms!=0||std::abs(ramp->acRms-std::sqrt(1.0/12))>1e-12)return 10;
 std::vector<Sample> offset;for(auto p:sine)offset.push_back({p.t,10+p.y});
 auto m=measure(offset);if(!m||std::abs(m->mean-10)>1e-10||std::abs(m->acRms-std::sqrt(2.0))>1e-5||std::abs(m->rms-std::sqrt(102.0))>1e-5)return 11;
 auto small=measure({{0,1e9-1},{1,1e9+1}});if(!small||std::abs(small->acRms-std::sqrt(1.0/3))>1e-6)return 12;
 std::printf("DC, irregular ramp, sine RMS/frequency and invalid input passed\n");return 0;
}
