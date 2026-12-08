#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <optional>
#include <limits>
namespace Instruments {
struct Sample {double t,y;};
struct Metrics {double min,max,mean,rms;std::optional<double> frequency;};
inline std::optional<Metrics> measure(const std::vector<Sample>& p){
 if(p.empty())return {};
 double lo=p[0].y,hi=lo,scale=0;
 for(size_t i=0;i<p.size();++i){
   if(!std::isfinite(p[i].t)||!std::isfinite(p[i].y)||(i&&p[i].t<=p[i-1].t))return {};
   lo=std::min(lo,p[i].y);hi=std::max(hi,p[i].y);scale=std::max(scale,std::abs(p[i].y));
 }
 if(p.size()==1)return Metrics{lo,hi,lo,std::abs(lo),{}};
 const double duration=p.back().t-p.front().t;
 if(!std::isfinite(duration)||duration<=0)return {};
 if(scale==0)return Metrics{0,0,0,0,{}};
 double integral=0,squares=0;
 for(size_t i=1;i<p.size();++i){
   double a=p[i-1].y/scale,b=p[i].y/scale,w=(p[i].t-p[i-1].t)/duration;
   integral+=w*(a+b)/2;squares+=w*(a*a+a*b+b*b)/3;
 }
 Metrics result{lo,hi,scale*std::clamp(integral,-1.0,1.0),scale*std::sqrt(std::clamp(squares,0.0,1.0)),{}};
 double mid=lo/2+hi/2;std::vector<double> crossings;
 if(hi>lo)for(size_t i=1;i<p.size();++i){
   double a=p[i-1].y/scale,b=p[i].y/scale,m=mid/scale;
   if(a<m&&b>=m&&b>a)crossings.push_back(p[i-1].t+(m-a)/(b-a)*(p[i].t-p[i-1].t));
 }
 if(crossings.size()>=3){double period=(crossings.back()-crossings.front())/(crossings.size()-1);bool stable=period>0&&std::isfinite(period);
   for(size_t i=1;i<crossings.size();++i)if(std::abs((crossings[i]-crossings[i-1])/period-1)>.05)stable=false;
   if(stable&&std::isfinite(1/period))result.frequency=1/period;
 }
 return result;
}
}
