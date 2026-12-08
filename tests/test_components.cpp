#include "components.h"
#include <cstdio>
int main(){
 using namespace Components;
 for(const auto&m:catalog){
   if(!valid(m,m.defaultValue)||!netlist(m,1,"in","0",m.defaultValue))return 1;
   if(valid(m,std::numeric_limits<double>::infinity())||valid(m,std::numeric_limits<double>::quiet_NaN()))return 2;
   if(netlist(m,1,"a\n.end","0",m.defaultValue)||netlist(m,1,"OUT","out",m.defaultValue)||netlist(m,0,"a","0",m.defaultValue))return 3;
   if(valid(m,m.max*2)||(!m.signedValue&&(valid(m,0)||valid(m,-1))))return 4;
 }
 auto r=netlist(catalog[0],1,"in","out",1000);
 auto v=netlist(catalog[3],2,"in","0",-5);
 if(!r||r->rfind("R1 in out ",0)!=0||!v||v->rfind("V2 in 0 DC -",0)!=0)return 5;
 if(!valid(catalog[4],0)||!valid(catalog[4],-.001))return 6;
 std::puts("Catalog parameter bounds, finite values, node grammar and SPICE serialization passed");return 0;
}
