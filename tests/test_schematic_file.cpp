#include "schematic_file.h"
#include <QTemporaryDir>
int main(){
 using namespace SchematicFile;
 Data d;d.doc.add({1,3,12});d.doc.add({2,0,1000});d.doc.add({3,0,2000});
 d.positions={{1,{160,160}},{2,{340,160}},{3,{520,160}}};
 d.doc.connect({1,0},{2,0});d.doc.connect({2,1},{3,0});d.doc.ground({1,1});d.doc.ground({3,1});
 QTemporaryDir tmp;if(!tmp.isValid())return 1;QString error;auto path=tmp.filePath("divider.elsch");if(!save(path,d,error))return 2;
 Data restored;if(!load(path,restored,error)||encode(restored)!=encode(d)||!Schematic::compile(restored.doc)||Schematic::compile(restored.doc).deck!=Schematic::compile(d.doc).deck)return 3;
 d.rotations[2]=1;if(!save(path,d,error)||!load(path,restored,error)||rotation(restored,2)!=1||Schematic::compile(restored.doc).deck!=Schematic::compile(d.doc).deck)return 6;
 auto legacy=QByteArray("{\"schema\":1,\"parts\":[{\"id\":1,\"model\":\"resistor\",\"value\":1000,\"x\":160,\"y\":160}],\"wires\":[],\"grounds\":[]}");Data old;if(!decode(legacy,old,error)||rotation(old,1)!=0)return 7;
 auto before=encode(restored);for(auto bytes:{QByteArray("bad"),QByteArray("{\"schema\":5,\"parts\":[],\"wires\":[],\"grounds\":[]}"),QByteArray("{\"schema\":1,\"parts\":[],\"wires\":[[[1,0],[2,0]]],\"grounds\":[]}")})if(decode(bytes,restored,error)||encode(restored)!=before)return 4;
 Data draft;draft.doc.add({1,0,1000});draft.positions={{1,{160,160}}};if(!save(tmp.filePath("draft.elsch"),draft,error)||!load(tmp.filePath("draft.elsch"),restored,error)||Schematic::compile(restored.doc))return 5;
 Data q;q.doc.add({1,8,1});q.positions={{1,{160,160}}};q.rotations[1]=1;q.doc.ground({1,2});if(!save(tmp.filePath("bjt.elsch"),q,error)||!load(tmp.filePath("bjt.elsch"),restored,error)||!restored.doc.grounds.contains({1,2})||rotation(restored,1)!=1)return 8;
 if(!d.doc.rename(1,6)||!save(path,d,error)||!load(path,restored,error)||Schematic::designator(restored.doc.parts.at(1))!="V6")return 9;
 auto legacy2=QByteArray("{\"schema\":2,\"parts\":[{\"id\":6,\"model\":\"voltage_dc\",\"value\":12,\"x\":160,\"y\":160,\"rotation\":0}],\"wires\":[],\"grounds\":[]}");if(!decode(legacy2,old,error)||Schematic::designator(old.doc.parts.at(6))!="V6")return 10;
 d.doc.parts.at(1).referenceLocked=true;d.doc.parts.at(1).alias="Supply";if(!save(path,d,error)||!load(path,restored,error)||!restored.doc.parts.at(1).referenceLocked||restored.doc.parts.at(1).alias!="Supply")return 11;
 auto malformed=encode(d);malformed.replace("\"alias\":\"Supply\"","\"alias\":123");auto preserved=encode(restored);if(decode(malformed,restored,error)||encode(restored)!=preserved)return 12;
 return 0;
}
