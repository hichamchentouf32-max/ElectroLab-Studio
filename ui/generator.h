#pragma once
#include "components.h"
namespace Generator {
enum class Shape {Sine,Square,Triangle};
struct Settings {Shape shape=Shape::Sine;double frequency=1000,amplitude=2,offset=0,duty=50;unsigned cycles=5;};
inline std::optional<std::string> waveform(const Settings&s){
 if((s.shape!=Shape::Sine&&s.shape!=Shape::Square&&s.shape!=Shape::Triangle)||!std::isfinite(s.frequency)||s.frequency<.01||s.frequency>1e7||!std::isfinite(s.amplitude)||s.amplitude<=0||s.amplitude>1000||!std::isfinite(s.offset)||std::abs(s.offset)>1000||!std::isfinite(s.duty)||s.duty<1||s.duty>99||s.cycles<1||s.cycles>20)return {};
 auto n=[](double x){return Components::number(x).value();};
 double t=1/s.frequency,lo=s.offset-s.amplitude,hi=s.offset+s.amplitude;
 std::string source;
 if(s.shape==Shape::Sine)source="SIN("+n(s.offset)+" "+n(s.amplitude)+" "+n(s.frequency)+")";
 else if(s.shape==Shape::Square){double edge=t*.001;source="PULSE("+n(lo)+" "+n(hi)+" 0 "+n(edge)+" "+n(edge)+" "+n(t*s.duty/100-edge)+" "+n(t)+")";}
 else{source="PWL(0 "+n(lo);for(unsigned j=0;j<s.cycles;++j)source+=" "+n((j+.5)*t)+" "+n(hi)+" "+n((j+1)*t)+" "+n(lo);source+=")";}
 return source;
}
inline std::optional<std::string> deck(const Settings&s){
 auto source=waveform(s);if(!source)return {};
 auto n=[](double x){return Components::number(x).value();};double t=1/s.frequency;
 return "ElectroLab function generator\nV1 out 0 "+*source+"\nR1 out 0 1000\n.control\nset filetype=ascii\ntran "+n(t/1000)+" "+n(t*s.cycles)+" 0 "+n(t/1000)+"\nwrite result.raw all\nquit\n.endc\n.end\n";
}
}
