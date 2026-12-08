#include "generator.h"
#include <fstream>
#include <filesystem>
#include <utility>
int main(int argc,char**argv){
 using namespace Generator;
 Settings s;auto sin=deck(s);if(!sin||sin->find("SIN(0 2 1000)")==std::string::npos)return 1;
 s.shape=Shape::Square;auto square=deck(s);if(!square||square->find("PULSE(-2 2 0 ")==std::string::npos)return 2;
 s.shape=Shape::Triangle;s.cycles=2;auto tri=deck(s);if(!tri||tri->find("PWL(0 -2 0.0005 2 0.001 -2 0.0015 2 0.002 -2)")==std::string::npos)return 3;
 s.frequency=0;if(deck(s))return 4;s.frequency=1000;s.amplitude=std::numeric_limits<double>::infinity();if(deck(s))return 5;s.amplitude=2;s.cycles=21;if(deck(s))return 6;
 if(argc==2){std::filesystem::path dir(argv[1]);Settings custom{Shape::Square,250,1.5,2,30,3};auto shifted=deck(custom);if(!shifted)return 8;std::ofstream customFile(dir/"square_custom.cir");customFile<<*shifted;customFile.close();if(!customFile)return 9;for(auto item: {std::pair{"sine",sin},std::pair{"square",square},std::pair{"triangle",tri}}){std::ofstream f(dir/(std::string(item.first)+".cir"));f<<*item.second;f.close();if(!f)return 7;}}
 return 0;
}
