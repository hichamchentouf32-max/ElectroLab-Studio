#pragma once
#include "schematic.h"
#include <QPointF>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSaveFile>
#include <QFile>
#include <cmath>
namespace SchematicFile {
struct Data { Schematic::Document doc; std::map<Schematic::Id,QPointF> positions; std::map<Schematic::Id,unsigned> rotations; };
inline QJsonArray pin(Schematic::Pin p){return {double(p.part),int(p.terminal)};}
inline bool integer(QJsonValue v,double min,double max){return v.isDouble()&&std::isfinite(v.toDouble())&&v.toDouble()>=min&&v.toDouble()<=max&&std::floor(v.toDouble())==v.toDouble();}
inline bool decodePin(QJsonValue v,Schematic::Pin& p){if(!v.isArray())return false;auto a=v.toArray();if(a.size()!=2||!integer(a[0],1,4294967295.0)||!integer(a[1],0,2))return false;p={Schematic::Id(a[0].toDouble()),unsigned(a[1].toInt())};return true;}
inline bool position(QPointF p){return std::isfinite(p.x())&&std::isfinite(p.y())&&p.x()>=60&&p.x()<=1140&&p.y()>=60&&p.y()<=740&&std::fmod(p.x(),20)==0&&std::fmod(p.y(),20)==0;}
inline unsigned rotation(const Data& d,Schematic::Id id){auto it=d.rotations.find(id);return it==d.rotations.end()?0:it->second;}
inline bool overlap(QPointF a,unsigned ar,QPointF b,unsigned br){
 return std::abs(a.x()-b.x())<(ar%2?40:60)+(br%2?40:60)&&std::abs(a.y()-b.y())<(ar%2?60:40)+(br%2?60:40);
}
inline QByteArray encode(const Data& d){
 QJsonArray parts,wires,grounds;
 for(auto&[id,p]:d.doc.parts){auto xy=d.positions.at(id);parts.append(QJsonObject{{"id",double(id)},{"model",QString::fromStdString(std::string(Components::catalog.at(p.model).key))},{"value",p.value},{"x",xy.x()},{"y",xy.y()},{"rotation",int(rotation(d,id))},{"reference",double(Schematic::referenceNumber(p))},{"referenceLocked",p.referenceLocked},{"alias",QString::fromStdString(p.alias)}});}
 for(auto&w:d.doc.wires)wires.append(QJsonArray{pin(w.a),pin(w.b)});
 for(auto p:d.doc.grounds)grounds.append(pin(p));
 return QJsonDocument(QJsonObject{{"schema",4},{"parts",parts},{"wires",wires},{"grounds",grounds}}).toJson(QJsonDocument::Compact);
}
inline bool decode(const QByteArray& bytes,Data& dest,QString& error){
 auto fail=[&](const char*s){error=QString::fromLatin1(s);return false;};
 if(bytes.size()>4*1024*1024)return fail("Schematic file exceeds limit.");
 QJsonParseError parse;auto json=QJsonDocument::fromJson(bytes,&parse);if(parse.error!=QJsonParseError::NoError||!json.isObject())return fail("Invalid schematic JSON.");
 auto o=json.object();if(!integer(o.value("schema"),1,4)||!o.value("parts").isArray()||!o.value("wires").isArray()||!o.value("grounds").isArray())return fail("Unsupported schematic schema.");
 auto parts=o.value("parts").toArray(),wires=o.value("wires").toArray(),grounds=o.value("grounds").toArray();
 if(parts.size()>4096||wires.size()>16384||grounds.size()>8192)return fail("Schematic limits exceeded.");
 Data d;const int schema=o.value("schema").toInt();
 for(auto v:parts){if(!v.isObject())return fail("Invalid component.");auto p=v.toObject();if(!integer(p.value("id"),1,4294967294.0)||!p.value("model").isString()||!p.value("value").isDouble()||!p.value("x").isDouble()||!p.value("y").isDouble())return fail("Invalid component fields.");
 auto key=p.value("model").toString().toStdString();auto it=std::find_if(Components::catalog.begin(),Components::catalog.end(),[&](auto&m){return m.key==key;});if(it==Components::catalog.end())return fail("Unknown component model.");
 auto id=Schematic::Id(p.value("id").toDouble());QPointF xy(p.value("x").toDouble(),p.value("y").toDouble());if(schema>=3&&!integer(p.value("reference"),1,4294967295.0))return fail("Invalid component reference.");
 unsigned ref=schema>=3?unsigned(p.value("reference").toDouble()):unsigned(id);if(!position(xy)||!d.doc.add({id,std::size_t(it-Components::catalog.begin()),p.value("value").toDouble(),ref}))return fail("Invalid component or position.");
 if(schema==4){auto a=p.value("alias");auto locked=p.value("referenceLocked");if(!a.isString()||!locked.isBool()||a.toString().size()>80)return fail("Invalid reference metadata.");for(auto ch:a.toString())if(!ch.isPrint())return fail("Invalid alias characters.");auto& part=d.doc.parts.at(id);part.alias=a.toString().toStdString();part.referenceLocked=locked.toBool();}
 if(schema>=2&&!integer(p.value("rotation"),0,3))return fail("Invalid rotation.");
 if(schema==1&&p.contains("rotation"))return fail("Unexpected legacy rotation.");
 unsigned rot=schema>=2?unsigned(p.value("rotation").toInt()):0;for(auto&[other,q]:d.positions)if(overlap(xy,rot,q,rotation(d,other)))return fail("Overlapping components.");if(rot)d.rotations.emplace(id,rot);
 d.positions.emplace(id,xy);}
 for(auto v:wires){if(!v.isArray())return fail("Invalid wire.");auto a=v.toArray();Schematic::Pin p{},q{};if(a.size()!=2||!decodePin(a[0],p)||!decodePin(a[1],q)||!d.doc.connect(p,q))return fail("Invalid or duplicate wire.");}
 for(auto v:grounds){Schematic::Pin p{};if(!decodePin(v,p)||!d.doc.ground(p))return fail("Invalid or duplicate ground.");}
 dest=std::move(d);error.clear();return true;
}
inline bool load(const QString& path,Data& dest,QString& error){QFile f(path);if(!f.open(QIODevice::ReadOnly)||f.size()>4*1024*1024){error="Cannot read schematic or file too large.";return false;}return decode(f.read(4*1024*1024+1),dest,error);}
inline bool save(const QString& path,const Data& d,QString& error){auto bytes=encode(d);Data checked;if(!decode(bytes,checked,error))return false;QSaveFile f(path);f.setDirectWriteFallback(false);if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit()){error="Cannot save schematic atomically.";return false;}return true;}
}
