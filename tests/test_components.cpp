#include "components.h"
#include <cstdio>
int main(){
 using namespace Components;
 for(const auto&m:catalog){
   if(terminals(m)==3){if(!netlist(m,1,std::vector<std::string>{"c","b","e"},m.defaultValue)||netlist(m,1,"a","b",m.defaultValue)||netlist(m,1,std::vector<std::string>{"a","b","bad\n.end"},m.defaultValue))return 11;continue;}
   if(!valid(m,m.defaultValue)||!netlist(m,1,"in","0",m.defaultValue))return 1;
   if(valid(m,std::numeric_limits<double>::infinity())||valid(m,std::numeric_limits<double>::quiet_NaN()))return 2;
   if(netlist(m,1,"a\n.end","0",m.defaultValue)||netlist(m,1,"OUT","out",m.defaultValue)||netlist(m,0,"a","0",m.defaultValue))return 3;
   if(valid(m,m.max*2)||(!m.signedValue&&(valid(m,0)||valid(m,-1))))return 4;
 }
 auto r=netlist(catalog[0],1,"in","out",1000);
 auto v=netlist(catalog[3],2,"in","0",-5);
 if(!r||r->rfind("R1 in out ",0)!=0||!v||v->rfind("V2 in 0 DC -",0)!=0)return 5;
 if(!valid(catalog[4],0)||!valid(catalog[4],-.001))return 6;
 for(double x:{1e-6,2200.0,-0.004,1.2345678901234567,1e-18,1e15}){auto s=number(x);if(!s)return 7;double y=0;auto parsed=std::from_chars(s->data(),s->data()+s->size(),y);if(parsed.ec!=std::errc{}||parsed.ptr!=s->data()+s->size()||x!=y)return 8;}
 if(number(1e-6)!=std::optional<std::string>("1e-06"))return 9;
 for(unsigned i=5;i<8;++i){auto d=netlist(catalog[i],9,"anode","cathode",1);if(!d||d->rfind("D9 anode cathode EL_",0)!=0||definition(catalog[i]).empty()||d->find(" area=1")==std::string::npos)return 10;}
 std::puts("Catalog parameter bounds, finite values, node grammar and SPICE serialization passed");return 0;
}
