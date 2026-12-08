#include "components.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>
using namespace Components;
std::string part(int model,unsigned id,const char*a,const char*b,double v){
 auto line=netlist(catalog.at(model),id,a,b,v);if(!line)throw std::runtime_error("catalog rejected fixture");return *line+"\n";
}
void writeDeck(const std::filesystem::path &p,const std::string &body,const std::string &commands){
 std::ofstream f(p);f<<"ElectroLab generated component test\n"<<body<<".control\nset filetype=ascii\n"<<commands<<"\nquit\n.endc\n.end\n";f.close();if(!f)throw std::runtime_error("cannot write fixture");
}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 try{
 auto dir=std::filesystem::path(argv[1]);std::filesystem::create_directories(dir);
 writeDeck(dir/"current.cir",part(4,1,"0","out",.002)+part(0,1,"out","0",1000),"op\nwrite result.raw all");
 writeDeck(dir/"rc.cir",part(3,1,"in","0",5)+part(0,1,"in","out",1000)+part(1,1,"out","0",1e-6)+".ic v(out)=0\n","tran 1u 2m 0 1u uic\nwrite result.raw v(out)");
 writeDeck(dir/"rl.cir",part(3,1,"in","0",5)+part(0,1,"in","out",100)+part(2,1,"out","0",.1),"tran 1u 2m 0 1u uic\nwrite result.raw i(l1)");
 for(int i=5;i<=7;++i){bool reverse=i==7;auto body=part(3,1,"in","0",reverse?10:5)+part(0,1,"in","out",1000)+part(i,1,reverse?"0":"out",reverse?"out":"0",1)+std::string(definition(catalog.at(i)))+"\n.temp 27\n";writeDeck(dir/(std::string(catalog.at(i).key)+".cir"),body,"op\nwrite result.raw all");}
 for(int i=8;i<12;++i){
   const bool p=(i==9||i==11),mos=i>=10;double polarity=p?-1:1;
   auto device=netlist(catalog.at(i),1,std::vector<std::string>{"collector","control","0"},mos?10:1);
   if(!device)throw std::runtime_error("transistor export failed");
   auto body=part(3,1,"collector","0",5*polarity)+part(3,2,"control","0",(mos?3:.7)*polarity)+*device+"\n"+std::string(definition(catalog.at(i)))+"\n.temp 27\n";
   writeDeck(dir/(std::string(catalog.at(i).key)+".cir"),body,"op\nwrite result.raw all");
 }
 }catch(...){return 1;}return 0;
}
