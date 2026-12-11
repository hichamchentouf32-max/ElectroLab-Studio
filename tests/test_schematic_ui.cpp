#include "schematic_editor.h"
#include <QApplication>
int main(int argc,char**argv){
 QApplication app(argc,argv);SchematicUi::Scene s;if(s.dirty())return 20;
 s.model=3;s.value=12;if(!s.place({160,160}))return 1;
 s.model=0;s.value=1000;if(!s.place({340,160})||s.place({340,160}))return 2;
 s.value=2000;if(!s.place({520,160}))return 3;
 if(s.nearest({120,160})!=std::optional<Schematic::Pin>(Schematic::Pin{1,0}))return 4;
 if(!s.doc.connect({1,0},{2,0})||!s.doc.connect({2,1},{3,0})||!s.doc.ground({1,1})||!s.doc.ground({3,1}))return 5;
 s.redraw();if(!Schematic::compile(s.doc)||s.items().isEmpty())return 6;
 QStringList labels;for(auto*item:s.items())if(auto*t=dynamic_cast<QGraphicsSimpleTextItem*>(item))labels<<t->text();if(!labels.contains("V1  12 V")||!labels.contains(QString::fromUtf8("R1  1 k\u03a9"))||!labels.contains(QString::fromUtf8("R2  2 k\u03a9")))return 50;
 if(!s.dirty())return 21;s.markSaved();if(s.dirty())return 22;
 auto original=Schematic::compile(s.doc).deck;
 if(!s.rotate(2)||s.pin({2,0})!=QPointF(340,120)||s.pin({2,1})!=QPointF(340,200)||Schematic::compile(s.doc).deck!=original||!s.dirty())return 30;
 s.redraw();if(!s.undo()||s.dirty()||s.pin({2,0})!=QPointF(300,160))return 31;
 if(!s.redo()||s.pin({2,0})!=QPointF(340,120)||!s.undo())return 32;
 if(!s.changeValue(2,2200)||s.changeValue(2,-1)||Schematic::compile(s.doc).deck==original)return 7;
 if(!s.dirty()||!s.undo()||s.dirty()||Schematic::compile(s.doc).deck!=original||!s.redo()||!s.dirty()||s.doc.parts.at(2).value!=2200)return 8;
 if(!s.disconnect({2,1},{3,0})||Schematic::compile(s.doc)||!s.undo()||!Schematic::compile(s.doc))return 9;
 if(!s.unground({3,1})||Schematic::compile(s.doc)||!s.undo()||!Schematic::compile(s.doc))return 10;
 if(!s.changeValue(2,3300)||s.redo())return 11;
 for(int i=0;i<40;++i)if(!s.changeValue(2,4000+i))return 12;
 if(s.past.size()!=32)return 13;
 SchematicUi::Scene q;q.model=8;q.value=1;if(!q.place({160,160}))return 40;
 if(q.pin({1,2})!=QPointF(180,200)||q.nearest({180,200})!=std::optional<Schematic::Pin>(Schematic::Pin{1,2}))return 41;
 if(!q.rotate(1)||q.pin({1,2})!=QPointF(120,180))return 42;q.redraw();
 if(!s.rename(1,6)||Schematic::designator(s.doc.parts.at(1))!="V6"||!s.undo()||Schematic::designator(s.doc.parts.at(1))!="V1"||!s.redo()||Schematic::designator(s.doc.parts.at(1))!="V6")return 51;
 auto pins=s.doc.wires;auto grounds=s.doc.grounds;auto plan=s.referencePlan(true);if(plan.at(1)!=1||plan.at(2)!=1||plan.at(3)!=2||!s.applyReferencePlan(plan)||s.doc.wires!=pins||s.doc.grounds!=grounds||Schematic::designator(s.doc.parts.at(1))!="V1")return 52;
 if(!s.undo()||Schematic::designator(s.doc.parts.at(1))!="V6"||!s.redo()||Schematic::designator(s.doc.parts.at(1))!="V1")return 53;
 SchematicUi::Scene order;order.model=0;order.value=1000;if(!order.place({340,160})||!order.place({160,320}))return 54;
 if(order.referencePlan(true).at(1)!=1||order.referencePlan(false).at(1)!=2)return 55;
 if(!s.referenceProperties(2,true,"Filter resistor")||s.rename(2,9)||!s.doc.parts.at(2).referenceLocked)return 56;
 if(!s.undo()||s.doc.parts.at(2).referenceLocked||!s.redo()||s.doc.parts.at(2).alias!="Filter resistor")return 57;
 if(!s.referenceProperties(2,false,"Filter resistor")||!s.rename(2,9)||!s.referenceProperties(2,true,"Filter resistor")||s.referencePlan(true).at(2)!=9||s.referencePlan(true).at(3)!=1)return 58;
 auto oldPos=s.positions.at(2);auto oldDeck=Schematic::compile(s.doc).deck;auto count=s.past.size();
 if(s.movePart(2,{520,160})||s.movePart(2,{0,0})||s.movePart(2,oldPos)||s.past.size()!=count)return 59;
 if(!s.movePart(2,{340,320})||s.positions.at(2)!=QPointF(340,320)||Schematic::compile(s.doc).deck!=oldDeck||s.doc.wires!=pins)return 60;
 if(!s.undo()||s.positions.at(2)!=oldPos||!s.redo()||s.positions.at(2)!=QPointF(340,320))return 61;
 SchematicUi::CanvasView view(&s);view.resize(640,480);view.show();app.processEvents();auto state=s.state();auto history=s.past.size();
 if(!view.zoomAt(2,view.viewport()->rect().center())||std::abs(view.zoomLevel()-2)>1e-9)return 62;
 view.zoomCenter(100);if(std::abs(view.zoomLevel()-4)>1e-9||view.zoomAt(2,{100,100}))return 63;
 view.zoomCenter(.0001);if(std::abs(view.zoomLevel()-.25)>1e-9||view.zoomAt(0,{100,100}))return 64;
 view.resetZoom();if(std::abs(view.zoomLevel()-1)>1e-9)return 65;
 view.fitCanvas();if(view.zoomLevel()<.25||view.zoomLevel()>1||s.state()!=state||s.past.size()!=history)return 66;
 return 0;
}
