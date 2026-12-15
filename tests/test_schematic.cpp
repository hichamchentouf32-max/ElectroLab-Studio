#include "schematic.h"
#include <fstream>
using namespace Schematic;
int main(int argc,char**argv){
 Document d;
 if(!d.add({1,3,12})||!d.add({2,0,1000})||!d.add({3,0,2000}))return 1;
 if(d.add({1,0,1})||d.add({4,99,1})||d.add({4,0,-1}))return 2;
 if(!d.connect({1,0},{2,0})||!d.connect({2,1},{3,0})||!d.ground({1,1})||!d.ground({3,1}))return 3;
 if(d.connect({2,0},{1,0})||d.connect({2,2},{1,0})||d.connect({99,0},{1,0}))return 4;
 auto out=compile(d);if(!out||out.nodes.at({1,1})!="0"||out.nodes.at({2,1})!=out.nodes.at({3,0})||out.nodes.at({1,0})==out.nodes.at({2,1}))return 5;
 Document reverse;for(auto id:{3,2,1})reverse.add(d.parts.at(id));reverse.ground({3,1});reverse.ground({1,1});reverse.connect({3,0},{2,1});reverse.connect({2,0},{1,0});auto other=compile(reverse);if(!other||other.deck!=out.deck)return 6;
 auto bad=d;bad.grounds.clear();if(compile(bad))return 7;
 bad=d;bad.remove(2);if(compile(bad)||!bad.wires.empty())return 8;
 bad=d;bad.connect({1,0},{1,1});if(compile(bad))return 9;
 bad=d;bad.add({4,0,100});bad.add({5,0,100});bad.connect({4,0},{5,0});bad.connect({4,1},{5,1});if(compile(bad))return 10;
 if(argc>=2){std::ofstream f(argv[1]);f<<out.deck;f.close();if(!f)return 11;}
 Document q;q.add({1,3,5});q.add({2,3,.7});q.add({3,8,1});q.connect({1,0},{3,0});q.connect({2,0},{3,1});q.ground({1,1});q.ground({2,1});q.ground({3,2});auto transistor=compile(q);if(!transistor||transistor.deck.find("Q3 n1 n3 0 EL_NPN area=1")==std::string::npos)return 12;
 q.grounds.erase({3,2});if(compile(q))return 13;
 auto transient=compile(d,TransientSource{1,{Generator::Shape::Sine,1000,2,1,50,5}});if(!transient||transient.deck.find("V1 n1 0 SIN(1 2 1000)")==std::string::npos||transient.deck.find("\ntran ")==std::string::npos||compile(d).deck!=out.deck)return 14;
 if(compile(d,TransientSource{2,{}})||compile(d,TransientSource{99,{}}))return 15;
 if(argc>=3){std::ofstream f(argv[2]);f<<transient.deck;f.close();if(!f)return 16;}
 // RC low-pass with a zero-start sinusoid, R=1k, C=1uF, tau=1ms.
 auto rc=d;rc.parts.at(3).model=1;rc.parts.at(3).value=1e-6;
 auto filter=compile(rc,TransientSource{1,{Generator::Shape::Sine,1000,2,0,50,5}});
 if(!filter||filter.nodes.at({3,0})!="n4")return 17;
 if(argc>=4){std::ofstream f(argv[3]);f<<filter.deck;f.close();if(!f)return 18;}
 auto renamed=d;auto originalNodes=out.nodes;if(!renamed.rename(1,6)||renamed.rename(2,3)||renamed.rename(2,0)||renamed.rename(99,1))return 19;
 auto newDeck=compile(renamed);if(!newDeck||newDeck.nodes!=originalNodes||newDeck.deck.find("V6 n1 0 DC 12")==std::string::npos)return 20;
 auto newTran=compile(renamed,TransientSource{1,{Generator::Shape::Sine,1000,2,1,50,5}});if(!newTran||newTran.deck.find("V6 n1 0 SIN(1 2 1000)")==std::string::npos)return 21;
 auto dup=renamed;dup.parts.at(2).reference=3;if(compile(dup))return 22;
 Document family;if(!family.add({10,5,1,family.nextReference(5)})||!family.add({11,6,1,family.nextReference(6)})||designator(family.parts.at(11))!="D2"||family.nextReference(3)!=1)return 23;
 auto swapped=d;auto snapshot=compile(swapped);if(!swapped.applyReferences({{1,1},{2,3},{3,2}})||compile(swapped).nodes!=snapshot.nodes||designator(swapped.parts.at(2))!="R3")return 24;
 auto before=compile(swapped).deck;if(swapped.applyReferences({{1,1},{2,2},{3,2}})||swapped.applyReferences({{1,1},{2,2}})||swapped.applyReferences({{1,0},{2,2},{3,3}})||compile(swapped).deck!=before)return 25;
 auto locked=d;locked.parts.at(1).referenceLocked=true;locked.parts.at(1).alias="Supply";auto lockedDeck=compile(locked).deck;if(locked.rename(1,8)||locked.applyReferences({{1,8},{2,2},{3,3}})||compile(locked).deck!=lockedDeck||lockedDeck!=out.deck)return 26;
 // Native AC export must preserve topology and leave the DC deck unchanged.
 auto ac=compile(rc,std::nullopt,AcSource{1,10,100000,1,0,50});
 if(!ac||ac.nodes!=filter.nodes||ac.deck.find(" AC 1 0")==std::string::npos||ac.deck.find("ac dec 50 10 100000")==std::string::npos)return 27;
 if(compile(rc,std::nullopt,AcSource{2})||compile(rc,std::nullopt,AcSource{99})||compile(rc,std::nullopt,AcSource{1,100,10})||compile(rc,std::nullopt,AcSource{1,10,100,0}))return 28;
 if(compile(rc,TransientSource{1,{Generator::Shape::Sine,1000,2,0,50,5}},AcSource{1}))return 29;
 if(compile(d).deck!=out.deck)return 30;
 if(argc>=5){std::ofstream f(argv[4]);f<<ac.deck;f.close();if(!f)return 31;}
 // Probe names must come from the exported topology, including AC and transient.
 if(voltageTrace(out,{1,0})!=std::optional<std::string>("v(n1)")||voltageTrace(out,{2,1})!=voltageTrace(out,{3,0}))return 32;
 if(voltageTrace(out,{1,1})||voltageTrace(out,{99,0})||voltageTrace(compile(bad),{1,0}))return 33;
 if(voltageTrace(ac,{3,0})!=std::optional<std::string>("v(n4)")||voltageTrace(ac,{3,0})!=voltageTrace(filter,{3,0}))return 34;
 if(voltageTrace(newDeck,{1,0})!=voltageTrace(out,{1,0}))return 35;
 return 0;
}
