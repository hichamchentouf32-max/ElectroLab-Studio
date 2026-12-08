#include "schematic_file.h"
#include <QTemporaryDir>
int main(){
 using namespace SchematicFile;
 Data d;d.doc.add({1,3,12});d.doc.add({2,0,1000});d.doc.add({3,0,2000});
 d.positions={{1,{160,160}},{2,{340,160}},{3,{520,160}}};
 d.doc.connect({1,0},{2,0});d.doc.connect({2,1},{3,0});d.doc.ground({1,1});d.doc.ground({3,1});
 QTemporaryDir tmp;if(!tmp.isValid())return 1;QString error;auto path=tmp.filePath("divider.elsch");if(!save(path,d,error))return 2;
 Data restored;if(!load(path,restored,error)||encode(restored)!=encode(d)||!Schematic::compile(restored.doc)||Schematic::compile(restored.doc).deck!=Schematic::compile(d.doc).deck)return 3;
 auto before=encode(restored);for(auto bytes:{QByteArray("bad"),QByteArray("{\"schema\":2,\"parts\":[],\"wires\":[],\"grounds\":[]}"),QByteArray("{\"schema\":1,\"parts\":[],\"wires\":[[[1,0],[2,0]]],\"grounds\":[]}")})if(decode(bytes,restored,error)||encode(restored)!=before)return 4;
 Data draft;draft.doc.add({1,0,1000});draft.positions={{1,{160,160}}};if(!save(tmp.filePath("draft.elsch"),draft,error)||!load(tmp.filePath("draft.elsch"),restored,error)||Schematic::compile(restored.doc))return 5;
 return 0;
}
