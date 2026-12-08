#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <optional>
#include <limits>
#include <numbers>
namespace Instruments {
struct Sample {double t,y;};
struct Metrics {double min,max,mean,rms;std::optional<double> frequency;double acRms=0;};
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
 // Integrate the centered waveform directly to avoid cancellation in RMS²-mean².
 double variance=0;
 for(size_t j=1;j<p.size();++j){
   double a=p[j-1].y/scale-integral,b=p[j].y/scale-integral,w=(p[j].t-p[j-1].t)/duration;
   variance+=w*(a*a+a*b+b*b)/3;
 }
 result.acRms=scale*std::sqrt(std::clamp(variance,0.0,1.0));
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
struct RelativeTiming {double delay,phase,frequency;};
inline std::optional<RelativeTiming> relativeTiming(const std::vector<Sample>& a,const std::vector<Sample>& b){
 if(a.size()!=b.size()||a.size()<4)return {};
 auto ma=measure(a),mb=measure(b);if(!ma||!mb||!ma->frequency||!mb->frequency)return {};
 double period=1/ *ma->frequency;if(!std::isfinite(period)||period<=0||std::abs(*mb->frequency/ *ma->frequency-1)>.005)return {};
 for(size_t i=0;i<a.size();++i){if(a[i].t!=b[i].t||(i&&a[i].t-a[i-1].t>period/20))return {};}
 auto crossings=[](const std::vector<Sample>& v,const Metrics&m){
   std::vector<double> c;double scale=std::max(std::abs(m.min),std::abs(m.max));if(scale==0)return c;double mid=(m.min/2+m.max/2)/scale;
   for(size_t i=1;i<v.size();++i){double x=v[i-1].y/scale,y=v[i].y/scale;if(x<mid&&y>=mid&&y>x)c.push_back(v[i-1].t+(mid-x)/(y-x)*(v[i].t-v[i-1].t));}return c;
 };
 auto ca=crossings(a,*ma),cb=crossings(b,*mb);if(ca.size()<3||cb.size()<3)return {};
 std::vector<double> delays;for(double x:ca){if(x<cb.front()||x>cb.back())continue;auto it=std::lower_bound(cb.begin(),cb.end(),x);double y=*it;if(it!=cb.begin()&&std::abs(*(it-1)-x)<std::abs(y-x))y=*(it-1);delays.push_back(std::remainder(y-x,period));}
 if(delays.size()<2)return {};
 double reference=delays.front(),sum=0;for(double d:delays){double difference=std::remainder(d-reference,period);if(std::abs(difference)>period*.02)return {};sum+=difference;}
 double delay=std::remainder(reference+sum/delays.size(),period);
 return RelativeTiming{delay, -360*(delay/period),*ma->frequency};
}
}
