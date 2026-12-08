#include "project.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cstdio>
#include <QDebug>
#include <filesystem>
#include <system_error>
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);QTemporaryDir tmp;if(!tmp.isValid())return 1;
 const QDir dir(tmp.path());const auto manifest=dir.filePath("test.elproj");QFile circuit(dir.filePath("circuit.cir"));if(!circuit.open(QIODevice::WriteOnly)||circuit.write("Test circuit\n.end\n")<0)return 2;circuit.close();
 QString error;Project::Data original{"RC experiment","circuit.cir","structured"},loaded;
 if(!Project::save(manifest,original,error)||!Project::load(manifest,loaded,error)||loaded.name!=original.name||loaded.circuit!=original.circuit||loaded.mode!=original.mode){qCritical()<< "roundtrip" <<error;return 3;}
 for(const auto &path:QStringList{"../circuit.cir","/circuit.cir","missing.cir","a/../circuit.cir","C:/circuit.cir","..\\circuit.cir"}){
   auto bad=original;bad.circuit=path;if(Project::save(manifest,bad,error)){qCritical()<<"accepted invalid path"<<path;return 4;}
 }
 if(!Project::load(manifest,loaded,error)||loaded.circuit!=original.circuit)return 5;
 auto bad=original;bad.mode="unknown";if(Project::save(manifest,bad,error))return 6;
 QFile invalid(dir.filePath("invalid.elproj"));if(!invalid.open(QIODevice::WriteOnly))return 7;invalid.write("{bad");invalid.close();
 if(Project::load(invalid.fileName(),loaded,error)||loaded.name!=original.name)return 8;
 QTemporaryDir outside;if(!outside.isValid())return 9;QFile other(QDir(outside.path()).filePath("outside.cir"));if(!other.open(QIODevice::WriteOnly))return 10;other.write("outside");other.close();
 // QFile::link creates a Windows shortcut, not a POSIX symlink.
 std::error_code ec;
 std::filesystem::create_symlink(std::filesystem::path(other.fileName().toStdWString()),std::filesystem::path(dir.filePath("escape.cir").toStdWString()),ec);
 if(!ec){bad=original;bad.circuit="escape.cir";if(Project::save(manifest,bad,error)){qCritical()<<"accepted external symlink";return 11;}}
 else qInfo()<<"Native symlink unavailable:"<<QString::fromStdString(ec.message());
#ifdef Q_OS_WIN
 const auto shortcut=dir.filePath("escape.cir.lnk");
 if(QFile::link(other.fileName(),shortcut)){bad=original;bad.circuit="escape.cir.lnk";if(Project::save(manifest,bad,error))return 12;}
#endif
 return 0;
}
