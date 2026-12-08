#pragma once
#include <array>
#include <string>
#include <string_view>
#include <charconv>
#include <cmath>
#include <algorithm>
#include <limits>
#include <optional>
namespace Components {
struct Model {std::string_view key,label,unit;char prefix;double defaultValue,min,max;bool signedValue;};
inline constexpr std::array<Model,5> catalog{{
 {"resistor","Resistor","Ohm",'R',1000,1e-9,1e15,false},
 {"capacitor","Capacitor","F",'C',1e-6,1e-18,1e3,false},
 {"inductor","Inductor","H",'L',1e-3,1e-15,1e6,false},
 {"voltage_dc","Independent DC voltage source","V",'V',5,-1e9,1e9,true},
 {"current_dc","Independent DC current source","A",'I',.001,-1e9,1e9,true}
}};
inline bool valid(const Model& m,double v){return std::isfinite(v)&&v>=m.min&&v<=m.max&&(m.signedValue||v>0);}
inline std::optional<std::string> number(double v){
 if(!std::isfinite(v))return {};char buf[64];
 auto result=std::to_chars(buf,buf+sizeof(buf),v,std::chars_format::scientific,std::numeric_limits<double>::max_digits10-1);
 if(result.ec!=std::errc{})return {};return std::string(buf,result.ptr);
}
inline bool node(std::string_view n){
 if(n.empty()||n.size()>32)return false;
 return std::all_of(n.begin(),n.end(),[](char c){return(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_';});
}
inline std::optional<std::string> netlist(const Model& m,unsigned id,std::string_view a,std::string_view b,double v){
 if(id==0||!valid(m,v)||!node(a)||!node(b))return {};
 auto lower=[](std::string_view s){std::string out(s);for(auto&c:out)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return out;};
 if(lower(a)==lower(b))return {};
 auto value=number(v);if(!value)return {};
 return std::string(1,m.prefix)+std::to_string(id)+" "+std::string(a)+" "+std::string(b)+" "+(m.signedValue?"DC ":"")+*value;
}
}
