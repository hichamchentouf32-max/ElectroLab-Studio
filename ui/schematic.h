#pragma once
#include "components.h"
#include "generator.h"
#include <map>
#include <set>
#include <vector>
#include <numeric>
#include <utility>
#include <cstdint>
namespace Schematic {
using Id=std::uint32_t;
struct Pin {Id part; unsigned terminal; auto operator<=>(const Pin&) const=default;};
struct Part {Id id; std::size_t model; double value; unsigned reference=0; bool referenceLocked=false; std::string alias;};
inline unsigned referenceNumber(const Part&p){return p.reference?p.reference:p.id;}
inline std::string designator(const Part&p){return std::string(1,Components::catalog.at(p.model).prefix)+std::to_string(referenceNumber(p));}
struct Wire {Pin a,b; auto operator<=>(const Wire&) const=default;};
struct Document {
 std::map<Id,Part> parts;
 std::set<Wire> wires;
 std::set<Pin> grounds;
 bool has(Pin p)const{auto it=parts.find(p.part);return it!=parts.end()&&it->second.model<Components::catalog.size()&&p.terminal<Components::terminals(Components::catalog[it->second.model]);}
 bool available(char prefix,unsigned n,Id except=0)const{if(!n)return false;for(auto&[id,p]:parts)if(id!=except&&Components::catalog.at(p.model).prefix==prefix&&referenceNumber(p)==n)return false;return true;}
 unsigned nextReference(std::size_t model)const{if(model>=Components::catalog.size())return 0;for(unsigned n=1;n<=4097;++n)if(available(Components::catalog[model].prefix,n))return n;return 0;}
 bool add(Part p){return p.id&&parts.size()<4096&&p.model<Components::catalog.size()&&Components::valid(Components::catalog[p.model],p.value)&&available(Components::catalog[p.model].prefix,referenceNumber(p))&&parts.emplace(p.id,p).second;}
 bool rename(Id id,unsigned n){auto it=parts.find(id);if(it==parts.end()||it->second.referenceLocked||referenceNumber(it->second)==n||!available(Components::catalog[it->second.model].prefix,n,id))return false;it->second.reference=n;return true;}
 bool applyReferences(const std::map<Id,unsigned>& plan){
  if(plan.size()!=parts.size())return false;
  std::set<std::pair<char,unsigned>> used;
  for(auto&[id,p]:parts){auto it=plan.find(id);if(it==plan.end()||!it->second||(p.referenceLocked&&it->second!=referenceNumber(p))||p.model>=Components::catalog.size()||!used.emplace(Components::catalog[p.model].prefix,it->second).second)return false;}
  for(auto&[id,p]:parts)p.reference=plan.at(id);
  return true;
 }
 bool connect(Pin a,Pin b){if(!has(a)||!has(b)||a==b||wires.size()>=16384)return false;if(b<a)std::swap(a,b);return wires.insert({a,b}).second;}
 bool ground(Pin p){return has(p)&&grounds.insert(p).second;}
 bool remove(Id id){if(!parts.erase(id))return false;std::erase_if(wires,[&](const Wire&w){return w.a.part==id||w.b.part==id;});std::erase_if(grounds,[&](Pin p){return p.part==id;});return true;}
};
struct Export {std::string deck,error;std::map<Pin,std::string> nodes;explicit operator bool()const{return error.empty();}};
// Resolve a voltage trace against the exact exported topology, not canvas geometry.
inline std::optional<std::string> voltageTrace(const Export& exported,Pin pin){
 if(!exported)return {};
 auto it=exported.nodes.find(pin);
 if(it==exported.nodes.end()||it->second=="0")return {};
 return "v("+it->second+")";
}
struct TransientSource {Id part;Generator::Settings settings;};
struct AcSource {Id part;double start=10,stop=100000,amplitude=1,phase=0;unsigned points=50;};
inline Export compile(const Document& d,std::optional<TransientSource> excitation={},std::optional<AcSource> ac={}){
 auto fail=[](std::string e){return Export{{},std::move(e),{}};};
 if(d.parts.empty()||d.parts.size()>4096||d.wires.size()>16384||d.grounds.empty())return fail("Circuit requires components and ground");
 std::optional<std::string> wave;
 if(ac){auto it=d.parts.find(ac->part);if(excitation||it==d.parts.end()||it->second.model!=3||!std::isfinite(ac->start)||!std::isfinite(ac->stop)||!std::isfinite(ac->amplitude)||!std::isfinite(ac->phase)||ac->start<0.001||ac->stop<=ac->start||ac->stop>1e12||ac->amplitude<=0||ac->amplitude>1000||std::abs(ac->phase)>360||ac->points<1||ac->points>200)return fail("Invalid AC excitation or sweep");}
 if(excitation){auto it=d.parts.find(excitation->part);if(it==d.parts.end()||it->second.model!=3)return fail("Select an existing DC voltage source for transient excitation");wave=Generator::waveform(excitation->settings);if(!wave)return fail("Invalid generator settings");}
 std::map<Pin,std::size_t> indices;std::set<std::string> references;
 for(auto&[id,p]:d.parts){if(!id||p.id!=id||p.model>=Components::catalog.size()||!Components::valid(Components::catalog[p.model],p.value))return fail("Invalid component");if(!references.insert(designator(p)).second)return fail("Duplicate component reference");for(unsigned t=0;t<Components::terminals(Components::catalog[p.model]);++t){auto n=indices.size();indices.emplace(Pin{id,t},n);}}
 std::vector<std::size_t> parent(indices.size()),count(indices.size());std::iota(parent.begin(),parent.end(),0);
 auto root=[&](std::size_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
 auto join=[&](std::size_t a,std::size_t b){a=root(a);b=root(b);if(a!=b)parent[std::max(a,b)]=std::min(a,b);};
 for(auto&w:d.wires){if(!indices.contains(w.a)||!indices.contains(w.b)||w.a==w.b)return fail("Invalid wire");join(indices.at(w.a),indices.at(w.b));}
 for(auto p:d.grounds)if(!indices.contains(p))return fail("Invalid ground");
 auto g=indices.at(*d.grounds.begin());for(auto p:d.grounds)join(g,indices.at(p));g=root(g);
 for(auto&[p,i]:indices)++count[root(i)];
 Export out;out.deck=ac?"ElectroLab schematic AC sweep\n":excitation?"ElectroLab schematic transient\n":"ElectroLab schematic DC operating point\n";
 for(auto&[p,i]:indices){auto k=root(i);if(k!=g&&count[k]<2)return fail("Unconnected terminal");out.nodes.emplace(p,k==g?"0":"n"+std::to_string(k+1));}
 // Graph connectivity checks topology only; ngspice determines numerical solvability.
 std::map<std::string,std::set<std::string>> graph;
 std::set<std::string> models;
 for(auto&[id,p]:d.parts){const auto&m=Components::catalog[p.model];std::vector<std::string> pins;for(unsigned j=0;j<Components::terminals(m);++j)pins.push_back(out.nodes.at({id,j}));auto line=Components::netlist(m,referenceNumber(p),pins,p.value);if(!line)return fail("Shorted component or invalid parameters");if(excitation&&id==excitation->part)out.deck+=designator(p)+" "+pins[0]+" "+pins[1]+" "+*wave+"\n";else if(ac&&id==ac->part)out.deck+=*line+" AC "+Components::number(ac->amplitude).value()+" "+Components::number(ac->phase).value()+"\n";else out.deck+=*line+"\n";auto def=Components::definition(Components::catalog[p.model]);if(!def.empty())models.emplace(def);for(auto&a:pins)for(auto&b:pins){graph[a].insert(b);graph[b].insert(a);}}
 std::set<std::string> visited{"0"};std::vector<std::string> queue{"0"};
 for(std::size_t i=0;i<queue.size();++i){auto neighbors=graph.at(queue[i]);for(auto& n:neighbors)if(visited.insert(n).second)queue.push_back(n);}
 if(visited.size()!=graph.size())return fail("Disconnected circuit island");
 for(auto& def:models)out.deck+=def+"\n";
 out.deck+=".control\nset filetype=ascii\n";
 if(excitation){double period=1/excitation->settings.frequency;auto step=Components::number(period/1000).value();out.deck+="tran "+step+" "+Components::number(period*excitation->settings.cycles).value()+" 0 "+step+"\n";}else if(ac)out.deck+="ac dec "+std::to_string(ac->points)+" "+Components::number(ac->start).value()+" "+Components::number(ac->stop).value()+"\n";else out.deck+="op\n";
 out.deck+="write result.raw all\nquit\n.endc\n.end\n";return out;
}
}
