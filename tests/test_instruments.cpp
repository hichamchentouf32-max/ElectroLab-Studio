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
 std::printf("DC, irregular ramp, sine RMS/frequency and invalid input passed\n");return 0;
}
