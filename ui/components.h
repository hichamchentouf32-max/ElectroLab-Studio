#pragma once
#include <array>
#include <string>
#include <string_view>
#include <charconv>
#include <cmath>
#include <algorithm>
#include <limits>
#include <optional>
#include <vector>
namespace Components {
struct Model {std::string_view key,label,unit;char prefix;double defaultValue,min,max;bool signedValue;};
inline constexpr std::array<Model,12> catalog{{
 {"resistor","Resistor","Ohm",'R',1000,1e-9,1e15,false},
 {"capacitor","Capacitor","F",'C',1e-6,1e-18,1e3,false},
 {"inductor","Inductor","H",'L',1e-3,1e-15,1e6,false},
 {"voltage_dc","Independent DC voltage source","V",'V',5,-1e9,1e9,true},
 {"current_dc","Independent DC current source","A",'I',.001,-1e9,1e9,true},
 {"diode_generic","Generic silicon diode","area ratio",'D',1,.01,100,false},
 {"led_generic","Generic LED (electrical only)","area ratio",'D',1,.01,100,false},
 {"zener_generic","Generic 5.1 V Zener","area ratio",'D',1,.01,100,false},
 {"npn_generic","Generic NPN","area ratio",'Q',1,.01,100,false},
 {"pnp_generic","Generic PNP","area ratio",'Q',1,.01,100,false},
 {"nmos_generic","Generic NMOS (body tied to source)","W/L ratio",'M',10,.01,1000,false},
 {"pmos_generic","Generic PMOS (body tied to source)","W/L ratio",'M',10,.01,1000,false}
}};
inline unsigned terminals(const Model&m){return m.prefix=='Q'||m.prefix=='M'?3:2;}
inline std::string_view transistorName(const Model&m){
 if(m.key=="npn_generic")return "EL_NPN";if(m.key=="pnp_generic")return "EL_PNP";if(m.key=="nmos_generic")return "EL_NMOS";if(m.key=="pmos_generic")return "EL_PMOS";return {};
}
inline std::string_view diodeName(const Model&m){if(m.key=="diode_generic")return "EL_DIODE";if(m.key=="led_generic")return "EL_LED";if(m.key=="zener_generic")return "EL_ZENER";return {};}
inline std::string_view definition(const Model&m){
 if(m.key=="npn_generic")return ".model EL_NPN NPN(IS=1e-15 BF=100 BR=1)";
 if(m.key=="pnp_generic")return ".model EL_PNP PNP(IS=1e-15 BF=100 BR=1)";
 if(m.key=="nmos_generic")return ".model EL_NMOS NMOS(LEVEL=1 VTO=1 KP=100u LAMBDA=0)";
 if(m.key=="pmos_generic")return ".model EL_PMOS PMOS(LEVEL=1 VTO=-1 KP=100u LAMBDA=0)";
 if(m.key=="diode_generic")return ".model EL_DIODE D(IS=1e-12 N=1 RS=0)";
 if(m.key=="led_generic")return ".model EL_LED D(IS=1e-20 N=2 RS=0)";
 if(m.key=="zener_generic")return ".model EL_ZENER D(IS=1e-12 N=1 RS=0 BV=5.1 IBV=0.005)";
 return {};
}
inline bool valid(const Model& m,double v){return std::isfinite(v)&&v>=m.min&&v<=m.max&&(m.signedValue||v>0);}
inline std::optional<std::string> number(double v){
 if(!std::isfinite(v))return {};char buf[64];
 auto result=std::to_chars(buf,buf+sizeof(buf),v,std::chars_format::general);
 if(result.ec!=std::errc{})return {};return std::string(buf,result.ptr);
}
inline bool node(std::string_view n){
 if(n.empty()||n.size()>32)return false;
 return std::all_of(n.begin(),n.end(),[](char c){return(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_';});
}
inline std::optional<std::string> netlist(const Model& m,unsigned id,std::string_view a,std::string_view b,double v){
 if(terminals(m)!=2||id==0||!valid(m,v)||!node(a)||!node(b))return {};
 auto lower=[](std::string_view s){std::string out(s);for(auto&c:out)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return out;};
 if(lower(a)==lower(b))return {};
 auto value=number(v);if(!value)return {};
 if(m.prefix=='D'){auto name=diodeName(m);if(name.empty())return {};return "D"+std::to_string(id)+" "+std::string(a)+" "+std::string(b)+" "+std::string(name)+" area="+*value;}
 return std::string(1,m.prefix)+std::to_string(id)+" "+std::string(a)+" "+std::string(b)+" "+(m.signedValue?"DC ":"")+*value;
}
inline std::optional<std::string> netlist(const Model&m,unsigned id,const std::vector<std::string>& pins,double v){
 if(pins.size()!=terminals(m))return {};
 if(pins.size()==2)return netlist(m,id,pins[0],pins[1],v);
 if(!id||!valid(m,v)||!std::all_of(pins.begin(),pins.end(),[](auto& p){return node(p);}))return {};
 auto name=transistorName(m);auto value=number(v);if(name.empty()||!value)return {};
 std::string line=std::string(1,m.prefix)+std::to_string(id)+" "+pins[0]+" "+pins[1]+" "+pins[2];
 if(m.prefix=='Q')return line+" "+std::string(name)+" area="+*value;
 // MOSFET order D G S B; body tied to source in this three-pin model.
 return line+" "+pins[2]+" "+std::string(name)+" L=1u W="+*value+"u";
}
}
