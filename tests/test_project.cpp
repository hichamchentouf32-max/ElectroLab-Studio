#include "project.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cstdio>
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);QTemporaryDir tmp;if(!tmp.isValid())return 1;
 const QDir dir(tmp.path());const auto manifest=dir.filePath("test.elproj");QFile circuit(dir.filePath("circuit.cir"));if(!circuit.open(QIODevice::WriteOnly)||circuit.write("Test circuit\n.end\n")<0)return 2;circuit.close();
 QString error;Project::Data original{"RC experiment","circuit.cir","structured"},loaded;
 if(!Project::save(manifest,original,error)||!Project::load(manifest,loaded,error)||loaded.name!=original.name||loaded.circuit!=original.circuit||loaded.mode!=original.mode)return 3;
 for(const auto &path:QStringList{"../circuit.cir","/circuit.cir","missing.cir","a/../circuit.cir","C:/circuit.cir","..\\circuit.cir"}){
   auto bad=original;bad.circuit=path;if(Project::save(manifest,bad,error))return 4;
 }
 if(!Project::load(manifest,loaded,error)||loaded.circuit!=original.circuit)return 5;
 auto bad=original;bad.mode="unknown";if(Project::save(manifest,bad,error))return 6;
 QFile invalid(dir.filePath("invalid.elproj"));if(!invalid.open(QIODevice::WriteOnly))return 7;invalid.write("{bad");invalid.close();
 if(Project::load(invalid.fileName(),loaded,error)||loaded.name!=original.name)return 8;
 QTemporaryDir outside;if(!outside.isValid())return 9;QFile other(QDir(outside.path()).filePath("outside.cir"));if(!other.open(QIODevice::WriteOnly))return 10;other.write("outside");other.close();
 if(QFile::link(other.fileName(),dir.filePath("escape.cir"))){bad=original;bad.circuit="escape.cir";if(Project::save(manifest,bad,error))return 11;}
 return 0;
}
