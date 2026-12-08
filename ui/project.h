#pragma once
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QRegularExpression>

namespace Project {
struct Data { QString name, circuit, mode; };
inline bool validate(const QString &manifest,const Data &data,QString &error){
 if(data.name.trimmed().isEmpty()||data.name.size()>128||(data.mode!="normal"&&data.mode!="structured")){error="Invalid project name or mode";return false;}
 const auto rel=data.circuit;
 if(rel.isEmpty()||rel.size()>1024||rel.contains('\\')||rel.contains(':')||rel.contains(QChar(0))||QDir::isAbsolutePath(rel)||QDir::cleanPath(rel)!=rel||rel.split('/').contains("..")||rel.split('/').contains(".")){error="Circuit path must be a clean relative path";return false;}
 const auto base=QFileInfo(manifest).absoluteDir();const auto root=QFileInfo(base.absolutePath()).canonicalFilePath();
 const QFileInfo circuit(base.filePath(rel));const auto target=circuit.canonicalFilePath();
 const auto prefix=QDir::fromNativeSeparators(root)+"/";
#ifdef Q_OS_WIN
 const auto sensitivity=Qt::CaseInsensitive;
#else
 const auto sensitivity=Qt::CaseSensitive;
#endif
 if(root.isEmpty()||target.isEmpty()||!circuit.isFile()||circuit.isSymLink()||!QDir::fromNativeSeparators(target).startsWith(prefix,sensitivity)){error="Circuit missing or outside project directory";return false;}
 const auto ext=circuit.suffix().toLower();
 if(QFileInfo(target).suffix().toLower()!=ext){error="Circuit target type mismatch";return false;}
 if(data.mode=="structured"?ext!="cir":!QStringList{"cir","sp","net","ckt","sch"}.contains(ext)){error="Unsupported circuit type";return false;}
 return true;
}
inline bool load(const QString &manifest,Data &data,QString &error){
 QFile f(manifest);if(!f.open(QIODevice::ReadOnly)){error=f.errorString();return false;}
 const auto bytes=f.read(65537);if(bytes.size()>65536||f.error()!=QFileDevice::NoError){error="Project file too large or unreadable";return false;}
 QJsonParseError pe;auto doc=QJsonDocument::fromJson(bytes,&pe);auto o=doc.object();
 if(pe.error!=QJsonParseError::NoError||!doc.isObject()||o.value("schema_version").toDouble()!=1.0||!o.value("name").isString()||!o.value("circuit").isString()||!o.value("mode").isString()){error="Invalid project schema";return false;}
 Data candidate{o.value("name").toString(),o.value("circuit").toString(),o.value("mode").toString()};
 if(!validate(manifest,candidate,error))return false;data=candidate;return true;
}
inline bool save(const QString &manifest,const Data &data,QString &error){
 if(!validate(manifest,data,error))return false;
 QSaveFile f(manifest);f.setDirectWriteFallback(false);
 if(!f.open(QIODevice::WriteOnly)){error=f.errorString();return false;}
 auto bytes=QJsonDocument(QJsonObject{{"schema_version",1},{"name",data.name},{"circuit",data.circuit},{"mode",data.mode}}).toJson();
 if(f.write(bytes)!=bytes.size()){error=f.errorString();f.cancelWriting();return false;}
 if(!f.commit()){error=f.errorString();return false;}return true;
}
}
