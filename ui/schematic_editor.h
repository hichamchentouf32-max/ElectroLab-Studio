#include <QCryptographicHash>
#pragma once
#include "schematic.h"
#include "help_dialog.h"
#include "schematic_file.h"
#include <QDialog>
#include <QCoreApplication>
#include <QApplication>
#include <QPalette>
#include <QPointer>
#include <QEventLoop>
#include <QCloseEvent>
#include <QStackedWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsItemGroup>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QFileDialog>
#include <QSaveFile>
#include <QMessageBox>
#include <QFileInfo>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QBrush>
#include <QKeyEvent>
#include <QShortcut>
#include <QInputDialog>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QCheckBox>
#include <QSlider>
#include <QSignalBlocker>
#include <QListWidget>
#include <QDrag>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QSplitter>
#include <QGroupBox>
#include <QScrollArea>
#include <QTabWidget>
#include <QTimer>
#include <QTemporaryDir>
#include <QMenu>
#include <QDir>
#include <QTableWidget>
#include <QHeaderView>
#include <tuple>
#include <deque>
#include <functional>
#include <optional>
#include <cmath>
#include <algorithm>
#include <utility>

namespace SchematicUi {
class EditorDialog final : public QDialog {
public:
 using QDialog::QDialog;
 std::function<bool()> allowDiscard;
 void reject() override {if(!allowDiscard||allowDiscard())QDialog::reject();}
};
class Scene final : public QGraphicsScene {
public:
 enum class Mode{Place,Wire,Ground,Delete,Move,EditValue,Disconnect,Rotate,Rename,ReferenceProperties,Select};
 Schematic::Document doc;
 std::map<Schematic::Id,QPointF> positions;
 std::map<Schematic::Id,unsigned> rotations;
 Mode mode=Mode::Place;
 std::size_t model=0;
 double value=1000;
 Schematic::Id next=1;
 std::optional<Schematic::Pin> pending;
 std::optional<Schematic::Id> moving,selected,dragging;
 std::optional<std::pair<Schematic::Pin,Schematic::Pin>> selectedWire;
 QPointF dragStart,dragOrigin;
 QGraphicsRectItem* dragOutline=nullptr;
 mutable std::map<std::pair<Schematic::Pin,Schematic::Pin>,std::vector<QPointF>> routeCache;
 struct Snapshot {SchematicFile::Data data; Schematic::Id next;};
 std::deque<Snapshot> past,future;
 QByteArray savedState;
 QByteArray state()const{return SchematicFile::encode({doc,positions,rotations});}
 bool dirty()const{return state()!=savedState;}
 void markSaved(){savedState=state();}
 Snapshot snapshot()const{return {{doc,positions,rotations},next};}
 static void push(std::deque<Snapshot>& h,Snapshot s){if(h.size()>=32)h.pop_front();h.push_back(std::move(s));}
 void remember(Snapshot s){push(past,std::move(s));future.clear();}
 void restore(Snapshot s){doc=std::move(s.data.doc);positions=std::move(s.data.positions);rotations=std::move(s.data.rotations);next=s.next;pending.reset();moving.reset();selected.reset();selectedWire.reset();dragging.reset();}
 bool undo(){if(past.empty())return false;push(future,snapshot());auto s=std::move(past.back());past.pop_back();restore(std::move(s));return true;}
 bool redo(){if(future.empty())return false;push(past,snapshot());auto s=std::move(future.back());future.pop_back();restore(std::move(s));return true;}
 bool changeValue(Schematic::Id id,double v){auto it=doc.parts.find(id);if(it==doc.parts.end()||!Components::valid(Components::catalog[it->second.model],v)||it->second.value==v)return false;auto old=snapshot();it->second.value=v;remember(std::move(old));if(valueChanged)valueChanged();return true;}
 std::map<Schematic::Id,unsigned> referencePlan(bool horizontal)const{
  std::vector<Schematic::Id> ids;for(auto&[id,p]:doc.parts)ids.push_back(id);
  auto key=[&](Schematic::Id id){const auto p=positions.at(id);return horizontal?std::tuple{p.y(),p.x(),id}:std::tuple{p.x(),p.y(),id};};
  std::sort(ids.begin(),ids.end(),[&](auto a,auto b){return key(a)<key(b);});
  std::map<char,unsigned> counters;std::map<char,std::set<unsigned>> used;std::map<Schematic::Id,unsigned> plan;
  for(auto id:ids){const auto& p=doc.parts.at(id);if(p.referenceLocked){plan[id]=Schematic::referenceNumber(p);used[Components::catalog.at(p.model).prefix].insert(plan[id]);}}
  for(auto id:ids){if(plan.contains(id))continue;auto prefix=Components::catalog.at(doc.parts.at(id).model).prefix;auto& n=counters[prefix];do{++n;}while(used[prefix].contains(n));plan[id]=n;used[prefix].insert(n);}
  return plan;
 }
 bool applyReferencePlan(const std::map<Schematic::Id,unsigned>& plan){
  bool changed=false;for(auto&[id,p]:doc.parts){auto it=plan.find(id);if(it!=plan.end()&&it->second!=Schematic::referenceNumber(p))changed=true;}
  if(!changed)return false;auto old=snapshot();if(!doc.applyReferences(plan))return false;remember(std::move(old));return true;
 }
 bool referenceProperties(Schematic::Id id,bool locked,const QString& alias){
  auto it=doc.parts.find(id);if(it==doc.parts.end()||alias.size()>80)return false;
  for(auto ch:alias)if(!ch.isPrint())return false;
  auto value=alias.toStdString();if(it->second.referenceLocked==locked&&it->second.alias==value)return false;
  auto old=snapshot();it->second.referenceLocked=locked;it->second.alias=value;remember(std::move(old));return true;
 }
 bool rename(Schematic::Id id,unsigned n){auto old=snapshot();if(!doc.rename(id,n))return false;remember(std::move(old));return true;}
 bool disconnect(Schematic::Pin a,Schematic::Pin b){if(b<a)std::swap(a,b);auto it=doc.wires.find({a,b});if(it==doc.wires.end())return false;auto old=snapshot();doc.wires.erase(it);remember(std::move(old));return true;}
 bool unground(Schematic::Pin p){if(!doc.grounds.contains(p))return false;auto old=snapshot();doc.grounds.erase(p);remember(std::move(old));return true;}
 std::function<void(QString)> notify;
 std::function<void()> valueChanged;
 std::function<void(Schematic::Pin,int)> probe;
 Scene(){setSceneRect(0,0,1200,800);setBackgroundBrush(QColor("#f5f7fa"));markSaved();}
 unsigned angle(Schematic::Id id)const{auto it=rotations.find(id);return it==rotations.end()?0:it->second;}
 QPointF pin(Schematic::Pin p)const{bool three=Components::terminals(Components::catalog[doc.parts.at(p.part).model])==3;QPointF q=three?(p.terminal==0?QPointF(20,-40):p.terminal==1?QPointF(-40,0):QPointF(20,40)):QPointF(p.terminal?40:-40,0);switch(angle(p.part)){case 1:q=QPointF(-q.y(),q.x());break;case 2:q=-q;break;case 3:q=QPointF(q.y(),-q.x());break;}return positions.at(p.part)+q;}
 bool rotate(Schematic::Id id){if(!positions.contains(id))return false;auto a=(angle(id)+1)%4;for(auto&[other,q]:positions)if(other!=id&&SchematicFile::overlap(positions.at(id),a,q,angle(other)))return false;auto old=snapshot();if(a)rotations[id]=a;else rotations.erase(id);remember(std::move(old));return true;}
 void message(const QString&s){if(notify)notify(s);}
 // Deterministic orthogonal routing: choose the candidate with fewest symbol intersections.
 std::vector<QPointF> wireRoute(Schematic::Pin from,Schematic::Pin to)const{
  auto a=pin(from),b=pin(to);
  auto escape=[&](Schematic::Pin p,QPointF q){auto delta=q-positions.at(p.part);if(std::abs(delta.x())>=std::abs(delta.y()))return q+QPointF(delta.x()>0?20:-20,0);return q+QPointF(0,delta.y()>0?20:-20);};
  auto u=escape(from,a),v=escape(to,b);
  std::vector<QPointF> best;double bestScore=std::numeric_limits<double>::infinity();
  auto consider=[&](std::vector<QPointF> route){double score=0;for(std::size_t i=1;i<route.size();++i){auto p=route[i-1],q=route[i];score+=QLineF(p,q).length();QRectF segment(p,q);segment=segment.normalized().adjusted(-1,-1,1,1);for(const auto& [id,c]:positions){if((i==1&&id==from.part)||(i+1==route.size()&&id==to.part))continue;QRectF body(c.x()-24,c.y()-24,48,48);if(segment.intersects(body))score+=100000;}}if(score<bestScore){bestScore=score;best=std::move(route);}};
  consider({a,u,QPointF(v.x(),u.y()),v,b});consider({a,u,QPointF(u.x(),v.y()),v,b});
  for(double x=20;x<1200;x+=40)consider({a,u,QPointF(x,u.y()),QPointF(x,v.y()),v,b});
  for(double y=20;y<800;y+=40)consider({a,u,QPointF(u.x(),y),QPointF(v.x(),y),v,b});
  return best;
 }
 void redraw(){
  const bool dark=QApplication::palette().color(QPalette::Window).lightness()<128;
  const QColor ink(dark?"#dce8f2":"#20364a"),paper(dark?"#151f2b":"#f5f7fa"),grid(dark?"#3b4c60":"#bcc5ce");
  setBackgroundBrush(paper);
  dragOutline=nullptr;
  routeCache.clear();
  clear();
  const QPen line(QColor(dark?"#39c8ad":"#187b48"),2);const QPen symbol(ink,2);
  for(int x=0;x<=1200;x+=20)for(int y=0;y<=800;y+=20)addEllipse(x-0.6,y-0.6,1.2,1.2,QPen(Qt::NoPen),QBrush(grid));
  for(const auto&w:doc.wires){auto pen=selectedWire&&selectedWire->first==w.a&&selectedWire->second==w.b?QPen(QColor("#2563eb"),3,Qt::DashLine):line;auto route=wireRoute(w.a,w.b);routeCache[{w.a,w.b}]=route;for(std::size_t i=1;i<route.size();++i)addLine(QLineF(route[i-1],route[i]),pen);}
  for(auto p:doc.grounds){auto a=pin(p);addLine(QLineF(a,a+QPointF(0,15)),line);for(int i=0;i<3;++i)addLine(QLineF(a+QPointF(-10+i*3,15+i*4),a+QPointF(10-i*3,15+i*4)),line);}
  for(auto&[id,p]:doc.parts){
   auto c=positions.at(id);if(selected&&*selected==id){auto w=angle(id)%2?40:60;auto h=angle(id)%2?60:40;addRect(c.x()-w,c.y()-h,w*2,h*2,QPen(QColor("#2563eb"),1,Qt::DashLine),QBrush(QColor(37,99,235,22)));}double x=0,y=0;auto* group=new QGraphicsItemGroup;addItem(group);auto seg=[&](double x1,double y1,double x2,double y2,const QPen& p){auto* i=new QGraphicsLineItem(x1,y1,x2,y2,group);i->setPen(p);};
   if(p.model<8){seg(x-40,y,x-20,y,symbol);seg(x+20,y,x+40,y,symbol);}
   if(p.model==0){auto*i=new QGraphicsRectItem(x-20,y-9,40,18,group);i->setPen(symbol);i->setBrush(Qt::white);}
   else if(p.model==1){seg(x-6,y-14,x-6,y+14,symbol);seg(x+6,y-14,x+6,y+14,symbol);seg(x-20,y,x-6,y,symbol);seg(x+6,y,x+20,y,symbol);}
   else if(p.model==2){QPainterPath path;path.moveTo(x-20,y);for(int i=0;i<4;++i)path.quadTo(x-15+i*10,y-16,x-10+i*10,y);auto*i=new QGraphicsPathItem(path,group);i->setPen(symbol);}
   else if(p.model>=8){
    seg(-40,0,-10,0,symbol);seg(-10,-18,-10,18,symbol);
    if(p.model<10){seg(-10,-10,20,-26,symbol);seg(-10,10,20,26,symbol);seg(20,-26,20,-40,symbol);seg(20,26,20,40,symbol);
      if(p.model==8){seg(20,26,10,24,symbol);seg(20,26,15,16,symbol);}else{seg(-10,10,0,12,symbol);seg(-10,10,-5,20,symbol);}}
    else{seg(-3,-18,-3,18,symbol);seg(-3,-16,20,-16,symbol);seg(-3,16,20,16,symbol);seg(20,-16,20,-40,symbol);seg(20,16,20,40,symbol);if(p.model==11){auto*i=new QGraphicsEllipseItem(-17,-4,8,8,group);i->setPen(symbol);i->setBrush(Qt::white);}}
    auto label=[&](const char*t,double x,double y){auto*i=new QGraphicsSimpleTextItem(QString::fromLatin1(t),group);i->setBrush(QBrush(ink));i->setPos(x,y);};label(p.model<10?"C":"D",25,-38);label(p.model<10?"B":"G",-35,-19);label(p.model<10?"E":"S",25,23);
   }
   else if(p.model>=5){seg(-20,0,-12,0,symbol);seg(-12,-13,-12,13,symbol);seg(-12,-13,10,0,symbol);seg(-12,13,10,0,symbol);seg(10,-14,10,14,symbol);seg(10,0,20,0,symbol);
    if(p.model==7){seg(10,-14,16,-14,symbol);seg(10,14,4,14,symbol);}
    if(p.model==6){for(int j=0;j<2;++j){double a=-8+j*12;seg(a,-17,a+9,-26,symbol);seg(a+9,-26,a+3,-26,symbol);seg(a+9,-26,a+9,-20,symbol);}}}
   else {auto*i=new QGraphicsEllipseItem(x-20,y-20,40,40,group);i->setPen(symbol);i->setBrush(Qt::white);if(p.model==3){seg(-13,0,-3,0,symbol);seg(-8,-5,-8,5,symbol);seg(3,0,13,0,symbol);}else{seg(-12,0,12,0,symbol);seg(12,0,5,-5,symbol);seg(12,0,5,5,symbol);}}
   group->setRotation(angle(id)*90);group->setPos(c);x=c.x();y=c.y();
   const auto&m=Components::catalog[p.model];auto n=Components::number(p.value);
   QString display=QString::fromStdString(n.value_or("?"));if(p.model<5){const QString unit=p.model==0?QString::fromUtf8("\u03a9"):QString::fromStdString(std::string(m.unit));double scaled=p.value;QString prefix;const double a=std::abs(scaled);if(a>=1e9){scaled/=1e9;prefix="G";}else if(a>=1e6){scaled/=1e6;prefix="M";}else if(a>=1e3){scaled/=1e3;prefix="k";}else if(a>0&&a<1){if(a>=1e-3){scaled*=1e3;prefix="m";}else if(a>=1e-6){scaled*=1e6;prefix=QString::fromUtf8("\u00b5");}else if(a>=1e-9){scaled*=1e9;prefix="n";}else if(a>=1e-12){scaled*=1e12;prefix="p";}}display=QString::number(scaled,'g',8)+" "+prefix+unit;}else display=(p.model<10?"area=":"W/L=")+display;
   auto*t=addSimpleText(QString::fromStdString(Schematic::designator(p))+(p.referenceLocked?" [L]":"")+"  "+display);t->setToolTip(QString::fromStdString(p.alias));group->setToolTip(QString::fromStdString(p.alias));t->setBrush(QBrush(ink));if(angle(id)%2)t->setPos(x+28,y-t->boundingRect().height()/2);else t->setPos(x-t->boundingRect().width()/2,y-38);
   for(unsigned j=0;j<Components::terminals(m);++j){auto a=pin({id,j});addEllipse(a.x()-4,a.y()-4,8,8,symbol,QBrush(pending&&*pending==Schematic::Pin{id,j}?QColor("#ffb020"):paper));}
  }
 }
 std::optional<Schematic::Pin> nearest(QPointF p)const{
  for(auto&[id,part]:doc.parts)for(unsigned j=0;j<Components::terminals(Components::catalog[part.model]);++j)if(QLineF(p,pin({id,j})).length()<=12)return Schematic::Pin{id,j};return {};
 }
 static QPointF snap(QPointF p){return {std::round(p.x()/20)*20,std::round(p.y()/20)*20};}
 bool canMove(Schematic::Id id,QPointF q)const{if(!positions.contains(id)||!SchematicFile::position(q))return false;for(auto&[other,p]:positions)if(other!=id&&SchematicFile::overlap(q,angle(id),p,angle(other)))return false;return true;}
 bool movePart(Schematic::Id id,QPointF q){q=snap(q);if(!canMove(id,q)||positions.at(id)==q)return false;auto old=snapshot();positions.at(id)=q;remember(std::move(old));return true;}
 std::optional<Schematic::Id> partAt(QPointF p)const{for(auto&[id,q]:positions)if(QLineF(p,q).length()<35)return id;return {};}
 static double segmentDistance(QPointF p,QPointF a,QPointF b){auto d=b-a;double n=QPointF::dotProduct(d,d);double t=n>0?std::clamp(QPointF::dotProduct(p-a,d)/n,0.0,1.0):0.0;return QLineF(p,a+t*d).length();}
 std::optional<std::pair<Schematic::Pin,Schematic::Pin>> wireAt(QPointF p)const{double best=7;std::optional<std::pair<Schematic::Pin,Schematic::Pin>> hit;bool ambiguous=false;for(const auto&w:doc.wires){auto cached=routeCache.find({w.a,w.b});if(cached==routeCache.end())continue;const auto& route=cached->second;double d=std::numeric_limits<double>::infinity();for(std::size_t i=1;i<route.size();++i)d=std::min(d,segmentDistance(p,route[i-1],route[i]));if(d<best-0.01){best=d;hit=std::make_pair(w.a,w.b);ambiguous=false;}else if(hit&&std::abs(d-best)<0.01)ambiguous=true;}return ambiguous?std::nullopt:hit;}
 void cancelDrag(){dragging.reset();if(dragOutline){removeItem(dragOutline);delete dragOutline;dragOutline=nullptr;}}
 void mouseMoveEvent(QGraphicsSceneMouseEvent* e)override{
  if(mode!=Mode::Select||!dragging){QGraphicsScene::mouseMoveEvent(e);return;}
  auto target=snap(dragOrigin+e->scenePos()-dragStart);auto w=angle(*dragging)%2?40:60;auto h=angle(*dragging)%2?60:40;
  if(!dragOutline){dragOutline=addRect(0,0,0,0);dragOutline->setZValue(100);}
  dragOutline->setRect(target.x()-w,target.y()-h,w*2,h*2);dragOutline->setPen(QPen(canMove(*dragging,target)?QColor("#2563eb"):QColor("#dc2626"),2,Qt::DashLine));e->accept();
 }
 void mouseReleaseEvent(QGraphicsSceneMouseEvent* e)override{
  if(mode==Mode::Select&&dragging&&e->button()==Qt::LeftButton){auto id=*dragging;auto target=snap(dragOrigin+e->scenePos()-dragStart);cancelDrag();if(target!=positions.at(id))message(movePart(id,target)?"Component moved; connections retained.":"Invalid or overlapping position.");redraw();e->accept();return;}
  QGraphicsScene::mouseReleaseEvent(e);
 }
 void editPartValue(Schematic::Id id){if(!doc.parts.contains(id))return;cancelDrag();selected=id;auto& part=doc.parts.at(id);bool accepted=false;auto input=QInputDialog::getText(nullptr,QString::fromStdString(Schematic::designator(part)),"Component value (SI units)",QLineEdit::Normal,QString::fromStdString(Components::number(part.value).value()),&accepted);if(accepted){bool ok=false;double value=QLocale::c().toDouble(input,&ok);message(ok&&changeValue(id,value)?"Value updated; undo available.":"Invalid or unchanged value.");}redraw();}
 void keyPressEvent(QKeyEvent* e)override{
  if(e->key()==Qt::Key_Escape){cancelDrag();selected.reset();selectedWire.reset();pending.reset();moving.reset();redraw();e->accept();return;}
  if(mode==Mode::Select&&selected&&e->key()==Qt::Key_R&&!dragging){message(rotate(*selected)?"Rotated 90 degrees; connections retained.":"Rotation overlaps another component.");redraw();e->accept();return;}
  QGraphicsScene::keyPressEvent(e);
 }
 bool place(QPointF p){p=QPointF(std::round(p.x()/20)*20,std::round(p.y()/20)*20);if(p.x()<60||p.x()>1140||p.y()<60||p.y()>740)return false;for(auto&[id,q]:positions)if(SchematicFile::overlap(p,0,q,angle(id)))return false;auto old=snapshot();if(next==std::numeric_limits<Schematic::Id>::max()||!doc.add({next,model,value,doc.nextReference(model)}))return false;positions.emplace(next++,p);remember(std::move(old));return true;}
 void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* e)override{
  if(mode==Mode::Select&&e->button()==Qt::LeftButton){auto id=partAt(e->scenePos());if(id){editPartValue(*id);e->accept();return;}}
  QGraphicsScene::mouseDoubleClickEvent(e);
 }
 void mousePressEvent(QGraphicsSceneMouseEvent* e)override{
  auto pos=e->scenePos();
  if(e->button()==Qt::RightButton){cancelDrag();selected.reset();pending.reset();moving.reset();auto hit=wireAt(pos);bool again=hit&&selectedWire&&*hit==*selectedWire;selectedWire=hit;redraw();if(again){QMenu menu;auto* remove=menu.addAction("Delete wire");QAction* ch1=nullptr;QAction* ch2=nullptr;if(probe){ch1=menu.addAction("Measure voltage — CH1");ch2=menu.addAction("Measure voltage — CH2");}auto* action=menu.exec(e->screenPos());if(action&&hit&&probe&&(action==ch1||action==ch2)){probe(hit->first,action==ch1?1:2);}else if(action==remove&&hit){disconnect(hit->first,hit->second);selectedWire.reset();redraw();message("Wire removed.");}}else if(hit)message("Wire selected. Right-click again to delete; Escape to deselect.");else if(auto part=partAt(pos)){selected=part;redraw();QMenu menu;auto* turn=menu.addAction("Rotate 90°");auto* edit=menu.addAction("Edit value…");auto* inspect=menu.addAction("Inspect properties");auto* chosen=menu.exec(e->screenPos());if(chosen==turn){message(rotate(*part)?"Rotated 90 degrees; connections retained.":"Rotation overlaps another component.");redraw();}else if(chosen==edit){editPartValue(*part);}else if(chosen==inspect){message("Component selected; edit its value in Properties.");}}e->accept();return;}
  if(e->button()!=Qt::LeftButton)return;
  if(selectedWire){selectedWire.reset();redraw();e->accept();return;}
  if(mode==Mode::Select){cancelDrag();selected=partAt(pos);if(selected){dragging=selected;dragStart=pos;dragOrigin=positions.at(*selected);message(QString::fromStdString(Schematic::designator(doc.parts.at(*selected)))+" selected. Drag to move; R to rotate.");}redraw();e->accept();return;}
  if(mode==Mode::Place){message(place(pos)?"Component placed.":"Invalid value, overlapping component or canvas boundary.");}
  else if(mode==Mode::Move){
   if(!moving){for(auto&[id,q]:positions)if(QLineF(pos,q).length()<35){moving=id;message("Select new component position.");break;}}
   else {auto q=QPointF(std::round(pos.x()/20)*20,std::round(pos.y()/20)*20);bool ok=SchematicFile::position(q);for(auto&[id,other]:positions)if(id!=*moving&&SchematicFile::overlap(q,angle(*moving),other,angle(id)))ok=false;
    if(ok){auto old=snapshot();positions.at(*moving)=q;remember(std::move(old));moving.reset();message("Component moved; electrical connections retained.");}else message("Invalid or overlapping position.");}
  }
  else if(mode==Mode::Delete){for(auto it=positions.begin();it!=positions.end();++it)if(QLineF(pos,it->second).length()<45){auto old=snapshot();doc.remove(it->first);rotations.erase(it->first);positions.erase(it);remember(std::move(old));pending.reset();message("Component and attached wires removed.");break;}}
  else if(mode==Mode::Rotate){for(auto&[id,q]:positions)if(QLineF(pos,q).length()<35){message(rotate(id)?"Rotated 90 degrees; connections retained.":"Rotation overlaps another component.");break;}}
  else if(mode==Mode::ReferenceProperties){for(auto&[id,q]:positions)if(QLineF(pos,q).length()<35){
   const auto& part=doc.parts.at(id);QDialog properties;properties.setWindowTitle(QString::fromStdString(Schematic::designator(part))+" properties");auto* form=new QFormLayout(&properties);
   auto* alias=new QLineEdit(QString::fromStdString(part.alias));alias->setMaxLength(80);form->addRow("Functional name",alias);
   auto* lock=new QCheckBox("Protect reference from rename and annotation");lock->setChecked(part.referenceLocked);form->addRow(lock);
   auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);form->addRow(buttons);QObject::connect(buttons,&QDialogButtonBox::accepted,&properties,&QDialog::accept);QObject::connect(buttons,&QDialogButtonBox::rejected,&properties,&QDialog::reject);
   if(properties.exec()==QDialog::Accepted)message(referenceProperties(id,lock->isChecked(),alias->text())?"Reference properties updated.":"Invalid or unchanged properties.");break;}}
  else if(mode==Mode::Rename){for(auto&[id,q]:positions)if(QLineF(pos,q).length()<35){auto& part=doc.parts.at(id);bool accepted=false;auto input=QInputDialog::getText(nullptr,"Component reference","Reference number (positive integer)",QLineEdit::Normal,QString::number(Schematic::referenceNumber(part)),&accepted);if(accepted){bool ok=false;auto n=input.toUInt(&ok);message(ok&&rename(id,n)?"Reference updated; connections retained.":"Invalid, duplicate or unchanged reference.");}break;}}
  else if(mode==Mode::EditValue){for(auto&[id,q]:positions)if(QLineF(pos,q).length()<35){auto& part=doc.parts.at(id);bool accepted=false;auto text=QInputDialog::getText(nullptr,"Component value","Value (SI)",QLineEdit::Normal,QString::fromStdString(Components::number(part.value).value()),&accepted);if(accepted){bool ok=false;double v=QLocale::c().toDouble(text,&ok);message(ok&&changeValue(id,v)?"Value updated.":"Invalid or unchanged value.");}break;}}
  else if(auto p=nearest(pos)){
   if(mode==Mode::Ground){auto old=snapshot();if(doc.ground(*p)){remember(std::move(old));message("Ground connected.");}else message("Ground already connected.");}
   else if(mode==Mode::Disconnect&&doc.grounds.contains(*p)&&!pending){unground(*p);message("Ground removed. Select two pins to remove a wire.");}
   else if(!pending){pending=p;message("Select destination terminal.");}
   else{if(mode==Mode::Disconnect)message(disconnect(*pending,*p)?"Wire removed.":"No such wire.");else{auto old=snapshot();if(doc.connect(*pending,*p)){remember(std::move(old));message("Wire connected.");}else message("Invalid or duplicate wire.");}pending.reset();}
  }
  else message("Select a terminal.");
  redraw();
 }
};
class ComponentList final : public QListWidget {
protected:
 void startDrag(Qt::DropActions) override {
  auto* item=currentItem();if(!item)return;
  auto* mime=new QMimeData;mime->setData("application/x-electrolab-component",QByteArray::number(item->data(Qt::UserRole).toInt()));
  QDrag drag(this);drag.setMimeData(mime);drag.exec(Qt::CopyAction);
 }
};
class CanvasView final : public QGraphicsView {
 bool panning=false;QPoint panPoint;
 QPointer<QWidget> quickTools;
 QPointer<Scene> liveScene;
 void positionQuickTools(){
  auto* s=liveScene.data();
  if(!quickTools||!s)return;
  if(!s->selected||s->dragging||panning||s->mode!=Scene::Mode::Select||!s->positions.contains(*s->selected)){quickTools->hide();return;}
  auto anchor=mapFromScene(s->positions.at(*s->selected));
  if(!viewport()->rect().contains(anchor)){quickTools->hide();return;}
  quickTools->adjustSize();
  if(quickTools->width()>viewport()->width()||quickTools->height()>viewport()->height()){quickTools->hide();return;}
  quickTools->move(std::clamp(anchor.x()-quickTools->width()/2,0,viewport()->width()-quickTools->width()),std::clamp(anchor.y()-int(45*zoomLevel())-quickTools->height(),0,viewport()->height()-quickTools->height()));
  quickTools->show();quickTools->raise();
 }
public:
 explicit CanvasView(Scene* scene):QGraphicsView(scene),liveScene(scene){setRenderHint(QPainter::Antialiasing);setTransformationAnchor(QGraphicsView::NoAnchor);setResizeAnchor(QGraphicsView::AnchorViewCenter);setFocusPolicy(Qt::StrongFocus);setAcceptDrops(true);viewport()->setAcceptDrops(true);
  quickTools=new QWidget(viewport());quickTools->setObjectName("componentQuickTools");quickTools->setAutoFillBackground(true);
  auto* tools=new QHBoxLayout(quickTools);tools->setContentsMargins(3,3,3,3);tools->setSpacing(3);
  auto* edit=new QPushButton("Value",quickTools);auto* rotateButton=new QPushButton("Rotate 90°",quickTools);
  edit->setFocusPolicy(Qt::NoFocus);rotateButton->setFocusPolicy(Qt::NoFocus);tools->addWidget(edit);tools->addWidget(rotateButton);
  connect(edit,&QPushButton::clicked,this,[this,scene]{if(scene->selected)scene->editPartValue(*scene->selected);positionQuickTools();});
  connect(rotateButton,&QPushButton::clicked,this,[this,scene]{if(scene->selected){scene->message(scene->rotate(*scene->selected)?"Rotated 90 degrees; connections retained.":"Rotation overlaps another component.");scene->redraw();}positionQuickTools();});
  connect(scene,&QGraphicsScene::changed,this,[this]{positionQuickTools();});
  connect(horizontalScrollBar(),&QScrollBar::valueChanged,this,[this]{positionQuickTools();});
  connect(verticalScrollBar(),&QScrollBar::valueChanged,this,[this]{positionQuickTools();});
  quickTools->hide();
 }
 ~CanvasView() override{
  if(liveScene)QObject::disconnect(liveScene.data(),nullptr,this,nullptr);
  QObject::disconnect(horizontalScrollBar(),nullptr,this,nullptr);
  QObject::disconnect(verticalScrollBar(),nullptr,this,nullptr);
  quickTools=nullptr;
 }
 double zoomLevel()const{return transform().m11();}
 bool zoomAt(double factor,QPoint position){
  if(!std::isfinite(factor)||factor<=0)return false;
  double current=zoomLevel(),target=std::clamp(current*factor,0.25,4.0);
  if(std::abs(target-current)<1e-9)return false;
  auto before=mapToScene(position);scale(target/current,target/current);
  auto delta=mapFromScene(before)-position;
  horizontalScrollBar()->setValue(horizontalScrollBar()->value()+delta.x());verticalScrollBar()->setValue(verticalScrollBar()->value()+delta.y());positionQuickTools();return true;
 }
 void zoomCenter(double factor){zoomAt(factor,viewport()->rect().center());}
 void resetZoom(){auto center=mapToScene(viewport()->rect().center());resetTransform();centerOn(center);}
 void fitCanvas(){if(viewport()->width()<10||viewport()->height()<10)return;auto area=sceneRect();double target=std::clamp(std::min((viewport()->width()-8)/area.width(),(viewport()->height()-8)/area.height()),0.25,4.0);resetTransform();scale(target,target);centerOn(area.center());}
protected:
 void resizeEvent(QResizeEvent* e)override{QGraphicsView::resizeEvent(e);positionQuickTools();}
 void dragEnterEvent(QDragEnterEvent* e)override{if(dynamic_cast<ComponentList*>(e->source())&&e->mimeData()->hasFormat("application/x-electrolab-component"))e->acceptProposedAction();else e->ignore();}
 void dragMoveEvent(QDragMoveEvent* e)override{if(dynamic_cast<ComponentList*>(e->source())&&e->mimeData()->hasFormat("application/x-electrolab-component"))e->acceptProposedAction();else e->ignore();}
 void dropEvent(QDropEvent* e)override{
  if(!dynamic_cast<ComponentList*>(e->source())){e->ignore();return;}
  bool ok=false;auto model=e->mimeData()->data("application/x-electrolab-component").toUInt(&ok);auto* s=static_cast<Scene*>(scene());
  if(!ok||model>=Components::catalog.size()||model!=s->model){e->ignore();return;}
  if(s->place(mapToScene(e->position().toPoint()))){s->selected.reset();s->selectedWire.reset();s->redraw();s->message("Component placed from library; undo available.");e->acceptProposedAction();}else{s->message("Invalid value, overlapping component or canvas boundary.");e->ignore();}
 }
 void wheelEvent(QWheelEvent* e)override{if(e->angleDelta().y()!=0){zoomAt(std::pow(1.15,e->angleDelta().y()/120.0),e->position().toPoint());e->accept();}else QGraphicsView::wheelEvent(e);}
 void mousePressEvent(QMouseEvent* e)override{
  if(e->button()==Qt::MiddleButton){auto* s=static_cast<Scene*>(scene());if(s->dragging){e->accept();return;}panning=true;panPoint=e->position().toPoint();viewport()->setCursor(Qt::ClosedHandCursor);e->accept();return;}if(panning){e->accept();return;}QGraphicsView::mousePressEvent(e);
 }
 void mouseMoveEvent(QMouseEvent* e)override{
  if(panning){auto next=e->position().toPoint();auto delta=next-panPoint;panPoint=next;horizontalScrollBar()->setValue(horizontalScrollBar()->value()-delta.x());verticalScrollBar()->setValue(verticalScrollBar()->value()-delta.y());e->accept();return;}QGraphicsView::mouseMoveEvent(e);
 }
 void mouseReleaseEvent(QMouseEvent* e)override{if(panning){if(e->button()==Qt::MiddleButton){panning=false;viewport()->unsetCursor();}e->accept();return;}QGraphicsView::mouseReleaseEvent(e);}
 void focusOutEvent(QFocusEvent* e)override{panning=false;viewport()->unsetCursor();if(liveScene)liveScene->cancelDrag();QGraphicsView::focusOutEvent(e);}
};
inline std::optional<Schematic::TransientSource> transientSettings(QWidget*parent,const Schematic::Document&doc){
 QDialog d(parent);d.setWindowTitle("Transient excitation");auto*l=new QFormLayout(&d);
 auto*source=new QComboBox;for(auto&[id,p]:doc.parts)if(p.model==3)source->addItem(QString::fromStdString(Schematic::designator(p)),QVariant::fromValue(qulonglong(id)));
 if(source->count()==0){QMessageBox::information(parent,"Transient excitation","Place and connect a DC voltage source first.");return {};}
 l->addRow("Replace source for this run",source);
 auto*shape=new QComboBox;shape->addItems({"Sine","Square","Triangle"});l->addRow("Waveform",shape);
 auto field=[&](const char*name,double lo,double hi,double value,int decimals){auto*w=new QDoubleSpinBox;w->setDecimals(decimals);w->setRange(lo,hi);w->setValue(value);l->addRow(name,w);return w;};
 auto*f=field("Frequency (Hz)",.01,1e7,1000,2);auto*a=field("Peak amplitude (V)",.000001,1000,2,6);auto*o=field("Offset (V)",-1000,1000,0,6);auto*duty=field("Square duty (%)",1,99,50,2);duty->setEnabled(false);
 auto*c=new QSpinBox;c->setRange(1,20);c->setValue(5);l->addRow("Cycles",c);
 QObject::connect(shape,&QComboBox::currentIndexChanged,&d,[=](int i){duty->setEnabled(i==1);});
 auto*note=new QLabel("Only this exported run replaces the selected source. Editable schematic and saved DC value are unchanged. Other sources remain DC.");note->setWordWrap(true);l->addRow(note);
 auto*ok=new QPushButton("Configure transient run");l->addRow(ok);QObject::connect(ok,&QPushButton::clicked,&d,&QDialog::accept);
 if(d.exec()!=QDialog::Accepted)return {};
 return Schematic::TransientSource{Schematic::Id(source->currentData().toULongLong()),{static_cast<Generator::Shape>(shape->currentIndex()),f->value(),a->value(),o->value(),duty->value(),unsigned(c->value())}};
}
inline std::optional<Schematic::AcSource> acSettings(QWidget* parent,const Schematic::Document& doc){
 QDialog d(parent);d.setWindowTitle("AC frequency sweep");auto* l=new QFormLayout(&d);auto* source=new QComboBox;
 for(const auto& [id,p]:doc.parts)if(p.model==3)source->addItem(QString::fromStdString(Schematic::designator(p)),QVariant::fromValue(qulonglong(id)));
 if(!source->count()){QMessageBox::information(parent,"AC sweep","Place a DC voltage source first.");return {};}
 l->addRow("Excitation source",source);
 auto field=[&](const char* name,double lo,double hi,double initial){auto* w=new QDoubleSpinBox;w->setDecimals(3);w->setRange(lo,hi);w->setValue(initial);l->addRow(name,w);return w;};
 auto* start=field("Start (Hz)",.001,1e12,10);auto* stop=field("Stop (Hz)",.001,1e12,100000);auto* amplitude=field("AC amplitude (V)",.001,1000,1);auto* phase=field("Phase (degrees)",-360,360,0);
 auto* points=new QSpinBox;points->setRange(1,200);points->setValue(50);l->addRow("Points per decade",points);
 auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);l->addRow(buttons);
 QObject::connect(buttons,&QDialogButtonBox::accepted,&d,[&]{if(stop->value()>start->value())d.accept();else QMessageBox::warning(&d,"AC sweep","Stop frequency must exceed start frequency.");});QObject::connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
 if(d.exec()!=QDialog::Accepted)return {};
 return Schematic::AcSource{Schematic::Id(source->currentData().toULongLong()),start->value(),stop->value(),amplitude->value(),phase->value(),unsigned(points->value())};
}
struct ParameterRange {
 double low=0,high=1;
 static constexpr int steps=1000;
 bool valid(const Components::Model& model)const{return low<high&&Components::valid(model,low)&&Components::valid(model,high)&&std::isfinite(high-low);}
 double at(int step)const{return std::lerp(low,high,double(std::clamp(step,0,steps))/steps);}
 int index(double value)const{if(!std::isfinite(value)||low>=high)return 0;return int(std::round(std::clamp((value-low)/(high-low),0.,1.)*steps));}
 static ParameterRange around(const Components::Model& m,double value){
  double radius=std::max(std::abs(value)*.5,m.signedValue?1.:m.min);
  return {std::max(m.min,value-radius),std::min(m.max,value+radius)};
 }
};
struct LiveRefresh {
 bool enabled=false,pending=false;
 void enable(bool on){enabled=on;if(!on)pending=false;}
 void changed(){if(enabled)pending=true;}
 bool take(bool busy){if(!enabled||!pending||busy)return false;pending=false;return true;}
 void cancel(){pending=false;}
};
struct WorkspaceInstruments {
 QWidget* results=nullptr; QBoxLayout* host=nullptr; QLabel* runStatus=nullptr; QPushButton* stop=nullptr;
 std::function<bool()> busy;
 std::function<bool(const QString&,const QString&,int)> selectProbe;
 bool running()const{return busy?busy():stop&&stop->isEnabled();}
 bool valid()const{return results&&host&&runStatus&&stop&&host->indexOf(results)>=0;}
};
inline void showEditor(QWidget* parent,const std::function<void(QString)>& run,WorkspaceInstruments instruments={},QStackedWidget* workspaceHost=nullptr){
 const bool integrated=instruments.valid();const int originalIndex=integrated?instruments.host->indexOf(instruments.results):-1;
 QTemporaryDir scratch;
 LiveRefresh live;
 std::optional<Schematic::TransientSource> lastExcitation;
 std::optional<Schematic::AcSource> lastAc;
 std::function<void()> scheduleRefresh;
 bool hasRunConfiguration=false;
 EditorDialog d(parent);d.setWindowTitle("ElectroLab Studio — Schematic workspace");
 d.setWindowFlag(Qt::WindowMinMaxButtonsHint,true);
 auto* layout=new QVBoxLayout(&d);auto* bar=new QHBoxLayout;layout->addLayout(bar);
 auto* scene=new Scene;scene->setParent(&d);
 scene->valueChanged=[&]{if(scheduleRefresh)scheduleRefresh();};
 auto* helpButton=new QPushButton("Help");bar->addWidget(helpButton);auto* helpShortcut=new QShortcut(QKeySequence::HelpContents,&d);auto openHelp=[&]{HelpUi::show(&d,scene->selected?2:1);};QObject::connect(helpButton,&QPushButton::clicked,&d,openHelp);QObject::connect(helpShortcut,&QShortcut::activated,&d,openHelp);
 auto* tabs=new QTabWidget;tabs->setObjectName("workspaceTabs");layout->addWidget(tabs,1);
 auto* designPage=new QWidget;auto* designLayout=new QVBoxLayout(designPage);designLayout->setContentsMargins(0,0,0,0);tabs->addTab(designPage,"Schematic");
 auto* split=new QSplitter(Qt::Horizontal);split->setChildrenCollapsible(false);designLayout->addWidget(split,1);
 QScrollArea* resultScroll=nullptr;QWidget* instrumentPage=nullptr;QLabel* localRunStatus=nullptr;
 auto* combined=new QCheckBox("Show schematic and instruments together");combined->setObjectName("combinedWorkspace");combined->setVisible(integrated);bar->addWidget(combined);
 auto* combinedSplit=new QSplitter(Qt::Vertical);combinedSplit->setObjectName("combinedSplit");combinedSplit->setChildrenCollapsible(false);combinedSplit->hide();layout->addWidget(combinedSplit,1);
 if(integrated){
  instrumentPage=new QWidget;auto* instrumentLayout=new QVBoxLayout(instrumentPage);
  localRunStatus=new QLabel;localRunStatus->setWordWrap(true);instrumentLayout->addWidget(localRunStatus);
  auto* hint=new QLabel("Measurements are from the last successful run. A pending, failed or cancelled run does not replace them.");hint->setWordWrap(true);instrumentLayout->addWidget(hint);
  auto* localStop=new QPushButton("Stop simulation");instrumentLayout->addWidget(localStop);
  resultScroll=new QScrollArea;resultScroll->setWidgetResizable(true);instruments.host->removeWidget(instruments.results);resultScroll->setWidget(instruments.results);instruments.results->show();instrumentLayout->addWidget(resultScroll,1);tabs->addTab(instrumentPage,"Instruments / results");
  QObject::connect(combined,&QCheckBox::toggled,&d,[=](bool together){
   if(together){if(auto* details=instruments.results->findChild<QPushButton*>("scopeMeasurementsToggle"))details->setChecked(false);tabs->removeTab(tabs->indexOf(instrumentPage));tabs->removeTab(tabs->indexOf(designPage));combinedSplit->addWidget(designPage);combinedSplit->addWidget(instrumentPage);tabs->hide();combinedSplit->show();designPage->show();instrumentPage->show();combinedSplit->setStretchFactor(0,1);combinedSplit->setStretchFactor(1,2);combinedSplit->setSizes({300,450});}
   else {combinedSplit->hide();tabs->addTab(designPage,"Schematic");tabs->addTab(instrumentPage,"Instruments / results");tabs->setCurrentWidget(designPage);tabs->show();}
  });
  auto sync=[=]{localRunStatus->setText(instruments.runStatus->text());localStop->setEnabled(instruments.stop->isEnabled());};
  QObject::connect(localStop,&QPushButton::clicked,&d,[=,&live]{live.cancel();instruments.stop->click();sync();});
  auto* statusTimer=new QTimer(&d);QObject::connect(statusTimer,&QTimer::timeout,&d,sync);statusTimer->start(100);sync();
 }
 auto* panel=new QWidget;auto* side=new QVBoxLayout(panel);side->setContentsMargins(4,4,4,4);
 auto* heading=new QLabel("Component library");auto font=heading->font();font.setBold(true);heading->setFont(font);side->addWidget(heading);
 auto* search=new QLineEdit;search->setPlaceholderText("Search components...");side->addWidget(search);
 auto* type=new ComponentList;type->setDragEnabled(true);type->setDragDropMode(QAbstractItemView::DragOnly);type->setObjectName("componentLibrary");type->setWordWrap(true);
 for(std::size_t i=0;i<Components::catalog.size();++i){const auto& m=Components::catalog[i];auto* item=new QListWidgetItem(QString::fromStdString(std::string(m.label)),type);item->setData(Qt::UserRole,int(i));}
 side->addWidget(type,1);
 auto* properties=new QGroupBox("Placement properties");auto* form=new QFormLayout(properties);auto* value=new QLineEdit("1000");auto* unit=new QLabel("Ohm");form->addRow("Value",value);form->addRow("Unit",unit);side->addWidget(properties);
 auto* modes=new QComboBox;modes->addItems({"Place","Wire","Ground","Delete","Move","Edit value","Disconnect","Rotate","Rename reference","Reference properties","Select / drag"});side->addWidget(new QLabel("Editing tool"));side->addWidget(modes);
 auto* inspector=new QWidget;auto* inspectorLayout=new QVBoxLayout(inspector);inspectorLayout->setContentsMargins(4,4,4,4);
 auto* selectedProperties=new QGroupBox("Selected component");auto* selectedForm=new QFormLayout(selectedProperties);
 auto* selectedName=new QLabel("None");auto* selectedValue=new QLineEdit;auto* selectedUnit=new QLabel;auto* applyValue=new QPushButton("Apply value");
 selectedForm->addRow("Reference",selectedName);selectedForm->addRow("Value",selectedValue);selectedForm->addRow("Unit",selectedUnit);selectedForm->addRow(applyValue);
 auto* rangeLow=new QLineEdit;auto* rangeHigh=new QLineEdit;auto* rangeApply=new QPushButton("Set slider range");
 auto* slider=new QSlider(Qt::Horizontal);slider->setRange(0,ParameterRange::steps);slider->setTracking(true);
 selectedForm->addRow("Minimum",rangeLow);selectedForm->addRow("Maximum",rangeHigh);selectedForm->addRow(rangeApply);selectedForm->addRow("Adjust value",slider);
 auto* parameterHint=new QLabel("Move slider to preview; release to apply. Keyboard changes require Apply value.");parameterHint->setWordWrap(true);selectedForm->addRow(parameterHint);inspectorLayout->addWidget(selectedProperties);
 std::optional<Schematic::Id> displayedSelection;double displayedValue=0;ParameterRange range;
 auto updateSlider=[&](double v){QSignalBlocker block(slider);slider->setValue(range.index(v));};
 auto refreshSelected=[&]{
  auto id=scene->selected;if(id&&!scene->doc.parts.contains(*id))id.reset();selectedProperties->setEnabled(id.has_value());
  if(!id){selectedName->setText("None");selectedValue->clear();selectedUnit->clear();rangeLow->clear();rangeHigh->clear();displayedSelection.reset();return;}
  const auto& p=scene->doc.parts.at(*id);const auto& model=Components::catalog.at(p.model);
  selectedName->setText(QString::fromStdString(Schematic::designator(p)));selectedUnit->setText(QString::fromStdString(std::string(model.unit)));
  if(displayedSelection!=id||p.value<range.low||p.value>range.high){
   range=ParameterRange::around(model,p.value);rangeLow->setText(QString::number(range.low,'g',16));rangeHigh->setText(QString::number(range.high,'g',16));slider->setEnabled(range.valid(model));
  }
  if(displayedSelection!=id||displayedValue!=p.value){selectedValue->setText(QString::number(p.value,'g',16));updateSlider(p.value);slider->setEnabled(range.valid(model)&&p.value>=range.low&&p.value<=range.high);displayedSelection=id;displayedValue=p.value;}
 };
 auto* selectionTimer=new QTimer(&d);QObject::connect(selectionTimer,&QTimer::timeout,&d,refreshSelected);selectionTimer->start(100);refreshSelected();
 auto applySelected=[&]{if(!scene->selected||scene->selected!=displayedSelection)return;bool ok=false;double v=QLocale::c().toDouble(selectedValue->text(),&ok);if(ok&&scene->changeValue(*scene->selected,v)){scene->redraw();scene->message("Value updated.");refreshSelected();}else scene->message("Invalid or unchanged value.");};
 QObject::connect(applyValue,&QPushButton::clicked,&d,applySelected);QObject::connect(selectedValue,&QLineEdit::returnPressed,&d,applySelected);
 QObject::connect(rangeApply,&QPushButton::clicked,&d,[&]{if(!scene->selected||scene->selected!=displayedSelection)return;bool lo=false,hi=false;ParameterRange proposed{QLocale::c().toDouble(rangeLow->text(),&lo),QLocale::c().toDouble(rangeHigh->text(),&hi)};const auto& part=scene->doc.parts.at(*scene->selected);if(!lo||!hi||!proposed.valid(Components::catalog.at(part.model))||part.value<proposed.low||part.value>proposed.high){scene->message("Invalid range: use valid limits containing the current value.");return;}range=proposed;slider->setEnabled(true);updateSlider(part.value);scene->message("Slider range updated.");});
 QObject::connect(slider,&QSlider::valueChanged,&d,[&](int i){if(scene->selected&&scene->selected==displayedSelection)selectedValue->setText(QString::number(range.at(i),'g',16));});
 QObject::connect(slider,&QSlider::sliderReleased,&d,applySelected);
 auto* libraryScroll=new QScrollArea;libraryScroll->setWidgetResizable(true);libraryScroll->setWidget(panel);libraryScroll->setMinimumWidth(195);split->addWidget(libraryScroll);
 auto* view=new CanvasView(scene);view->setObjectName("schematicCanvas");view->setRenderHint(QPainter::Antialiasing);split->addWidget(view);auto* inspectorScroll=new QScrollArea;inspectorScroll->setObjectName("componentInspector");inspectorScroll->setWidgetResizable(true);inspectorScroll->setWidget(inspector);inspectorScroll->setMinimumWidth(210);split->addWidget(inspectorScroll);inspectorLayout->addStretch();split->setStretchFactor(0,0);split->setStretchFactor(1,1);split->setStretchFactor(2,0);split->setSizes({220,660,240});
 auto* navigation=new QHBoxLayout;designLayout->addLayout(navigation);
 auto* zoomOut=new QPushButton("Zoom -");auto* zoomIn=new QPushButton("Zoom +");auto* fit=new QPushButton("Fit canvas");auto* actual=new QPushButton("100%");
 navigation->addWidget(zoomOut);navigation->addWidget(zoomIn);navigation->addWidget(fit);navigation->addWidget(actual);navigation->addStretch(1);
 auto* help=new QLabel("Wheel: zoom | Middle mouse: pan");navigation->addWidget(help);
 QObject::connect(zoomOut,&QPushButton::clicked,&d,[=]{view->zoomCenter(1/1.15);});QObject::connect(zoomIn,&QPushButton::clicked,&d,[=]{view->zoomCenter(1.15);});QObject::connect(fit,&QPushButton::clicked,&d,[=]{view->fitCanvas();});QObject::connect(actual,&QPushButton::clicked,&d,[=]{view->resetZoom();});
 auto* status=new QLabel("Select component and click canvas. All wires connect explicit pins.");status->setWordWrap(true);layout->addWidget(status);scene->notify=[=](QString s){status->setText(s);};
 if(integrated&&instruments.selectProbe)scene->probe=[&](Schematic::Pin pin,int channel){if(!hasRunConfiguration||instruments.running()){scene->message("Run the current schematic before measuring.");return;}auto result=Schematic::compile(scene->doc,lastExcitation,lastAc);auto trace=Schematic::voltageTrace(result,pin);if(!trace){scene->message("No exported voltage trace for this node.");return;}auto identity=QString::fromLatin1(QCryptographicHash::hash(QByteArray::fromStdString(result.deck),QCryptographicHash::Sha256).toHex());scene->message(instruments.selectProbe(identity,QString::fromStdString(*trace),channel)?"Voltage channel selected.":"Result is stale or channel unavailable; rerun or choose CH1.");};
 d.allowDiscard=[&]{if(integrated&&instruments.running()){status->setText("Wait for the active simulation to finish or stop it before closing or replacing the schematic.");return false;}return !scene->dirty()||QMessageBox::question(&d,"Unsaved schematic","Discard unsaved schematic changes?",QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Discard;};
 QObject::connect(search,&QLineEdit::textChanged,&d,[=](const QString& query){for(int i=0;i<type->count();++i){auto* item=type->item(i);auto model=std::size_t(item->data(Qt::UserRole).toInt());auto key=QString::fromStdString(std::string(Components::catalog.at(model).key));item->setHidden(!item->text().contains(query,Qt::CaseInsensitive)&&!key.contains(query,Qt::CaseInsensitive));}});
 QObject::connect(type,&QListWidget::currentItemChanged,&d,[=](QListWidgetItem* item){if(!item)return;scene->model=std::size_t(item->data(Qt::UserRole).toInt());const auto& m=Components::catalog.at(scene->model);value->setText(QString::number(m.defaultValue,'g',16));unit->setText(QString::fromStdString(std::string(m.unit)));modes->setCurrentIndex(0);});
 QObject::connect(value,&QLineEdit::textChanged,&d,[=](const QString&s){bool ok=false;double v=QLocale::c().toDouble(s,&ok);scene->value=ok?v:std::numeric_limits<double>::quiet_NaN();});
 QObject::connect(modes,&QComboBox::currentIndexChanged,&d,[=](int i){scene->cancelDrag();scene->selected.reset();scene->selectedWire.reset();scene->mode=static_cast<Scene::Mode>(i);scene->pending.reset();scene->moving.reset();scene->redraw();});type->setCurrentRow(0);
 auto* files=new QHBoxLayout;layout->insertLayout(1,files);
 auto* undo=new QPushButton("Undo");auto* redo=new QPushButton("Redo");files->addWidget(undo);files->addWidget(redo);
 auto undoAction=[=]{if(scene->undo()){scene->redraw();status->setText("Undo applied.");}else status->setText("Nothing to undo.");};auto redoAction=[=]{if(scene->redo()){scene->redraw();status->setText("Redo applied.");}else status->setText("Nothing to redo.");};
 QObject::connect(undo,&QPushButton::clicked,&d,undoAction);QObject::connect(redo,&QPushButton::clicked,&d,redoAction);
 auto* us=new QShortcut(QKeySequence::Undo,&d);auto* rs=new QShortcut(QKeySequence::Redo,&d);QObject::connect(us,&QShortcut::activated,&d,undoAction);QObject::connect(rs,&QShortcut::activated,&d,redoAction);
 auto* annotate=new QPushButton("Renumber references");files->addWidget(annotate);
 QObject::connect(annotate,&QPushButton::clicked,&d,[&]{
  if(scene->doc.parts.empty()){status->setText("No components to renumber.");return;}
  QDialog preview(&d);preview.setWindowTitle("Reference annotation");auto* body=new QVBoxLayout(&preview);
  auto* order=new QComboBox;order->addItems({"Rows: top to bottom, left to right","Columns: left to right, top to bottom"});body->addWidget(order);
  auto* note=new QLabel("Review reference changes. Electrical connections and values stay unchanged. Previously exported circuits and results are not renamed.");note->setWordWrap(true);body->addWidget(note);
  auto* table=new QTableWidget(int(scene->doc.parts.size()),2);table->setHorizontalHeaderLabels({"Current","Proposed"});table->setEditTriggers(QAbstractItemView::NoEditTriggers);table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);body->addWidget(table);
  std::map<Schematic::Id,unsigned> plan;
  auto refresh=[&]{plan=scene->referencePlan(order->currentIndex()==0);int row=0;for(auto&[id,p]:scene->doc.parts){auto updated=p;updated.reference=plan.at(id);table->setItem(row,0,new QTableWidgetItem(QString::fromStdString(Schematic::designator(p))+(p.referenceLocked?" [locked]":"")));table->setItem(row++,1,new QTableWidgetItem(QString::fromStdString(Schematic::designator(updated))));}};
  QObject::connect(order,&QComboBox::currentIndexChanged,&preview,[&]{refresh();});refresh();
  auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);body->addWidget(buttons);QObject::connect(buttons,&QDialogButtonBox::accepted,&preview,&QDialog::accept);QObject::connect(buttons,&QDialogButtonBox::rejected,&preview,&QDialog::reject);
  preview.resize(520,420);if(preview.exec()!=QDialog::Accepted)return;
  if(scene->applyReferencePlan(plan)){scene->redraw();status->setText("References renumbered; undo available.");}else status->setText("No reference changes.");
 });
 auto* save=new QPushButton("Save editable schematic");auto* open=new QPushButton("Open editable schematic");files->addWidget(save);files->addWidget(open);
 QObject::connect(save,&QPushButton::clicked,&d,[&]{auto path=QFileDialog::getSaveFileName(&d,"Save schematic",{},"ElectroLab schematic (*.elsch)");if(path.isEmpty())return;if(!path.endsWith(".elsch",Qt::CaseInsensitive))path+=".elsch";if(QFileInfo::exists(path)&&QMessageBox::question(&d,"Replace schematic","Replace existing schematic?")!=QMessageBox::Yes)return;QString error;if(SchematicFile::save(path,{scene->doc,scene->positions,scene->rotations},error)){scene->markSaved();status->setText("Editable schematic saved.");}else status->setText(error);});
 QObject::connect(open,&QPushButton::clicked,&d,[&]{auto path=QFileDialog::getOpenFileName(&d,"Open schematic",{},"ElectroLab schematic (*.elsch)");if(path.isEmpty())return;SchematicFile::Data data;QString error;if(!SchematicFile::load(path,data,error)){status->setText(error);return;}if(!d.allowDiscard())return;live.cancel();hasRunConfiguration=false;scene->cancelDrag();scene->selected.reset();scene->selectedWire.reset();scene->past.clear();scene->future.clear();scene->doc=std::move(data.doc);scene->positions=std::move(data.positions);scene->rotations=std::move(data.rotations);scene->next=scene->doc.parts.empty()?1:scene->doc.parts.rbegin()->first+1;scene->pending.reset();scene->moving.reset();scene->markSaved();scene->redraw();status->setText("Editable schematic loaded.");});
 auto* exportButton=new QPushButton("Export DC / run");bar->addWidget(exportButton);auto* transientButton=new QPushButton("Transient / generator");bar->addWidget(transientButton);
 QString exported;
 auto exportRun=[&](std::optional<Schematic::TransientSource> excitation,bool direct=false,bool automatic=false,std::optional<Schematic::AcSource> ac={}){
  if(integrated&&instruments.running()){status->setText("A simulation is already running.");return;}
  if(!automatic)live.cancel();
  auto result=Schematic::compile(scene->doc,excitation,ac);if(!result){status->setText(QString::fromStdString(result.error));return;}
  if(!integrated&&scene->dirty()&&QMessageBox::question(&d,"Unsaved drawing","Exporting and running closes the editor. Continue without saving the editable schematic?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
  QString path;
  if(direct&&integrated){if(!scratch.isValid()){status->setText("Cannot create temporary run directory.");return;}path=QDir(scratch.path()).filePath("input.cir");}
  else {path=QFileDialog::getSaveFileName(&d,"Save generated circuit",{},"SPICE (*.cir)");if(path.isEmpty())return;if(!path.endsWith(".cir",Qt::CaseInsensitive))path+=".cir";}
  if(!direct&&QFileInfo::exists(path)){status->setText("Choose a new filename; existing circuits are not overwritten.");return;}
  QSaveFile f(path);auto bytes=QByteArray::fromStdString(result.deck);if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit()){status->setText("Cannot save circuit.");return;}if(integrated){lastExcitation=excitation;lastAc=ac;hasRunConfiguration=true;run(path);if(!automatic&&!combined->isChecked())tabs->setCurrentWidget(instrumentPage);else status->setText("Simulation submitted; see Instruments / results.");}else{exported=path;d.accept();}
 };
 QObject::connect(exportButton,&QPushButton::clicked,&d,[&]{exportRun({});});
 QObject::connect(transientButton,&QPushButton::clicked,&d,[&]{auto settings=transientSettings(&d,scene->doc);if(settings)exportRun(settings);});
 if(integrated){
  auto* autoRun=new QCheckBox("Auto-refresh after Apply");autoRun->setToolTip("Re-run the last analysis after committed edits. First run manually to choose DC or transient.");inspectorLayout->addWidget(autoRun);
  auto* liveTimer=new QTimer(&d);liveTimer->setSingleShot(true);
  QObject::connect(autoRun,&QCheckBox::toggled,&d,[&](bool enabled){live.enable(enabled);if(!enabled)liveTimer->stop();});
  scheduleRefresh=[&]{if(!live.enabled||!hasRunConfiguration)return;live.changed();liveTimer->start(400);status->setText("Parameter changed; automatic refresh queued.");};
  QObject::connect(liveTimer,&QTimer::timeout,&d,[&]{if(!live.pending)return;if(instruments.running()){liveTimer->start(250);return;}if(live.take(false))exportRun(lastExcitation,true,true,lastAc);});
  auto* quick=new QPushButton("Run simulation");auto* menu=new QMenu(quick);
  auto* dc=menu->addAction("DC operating point");auto* tran=menu->addAction("Transient / function generator");auto* ac=menu->addAction("AC frequency sweep");quick->setMenu(menu);bar->addWidget(quick);
  QObject::connect(ac,&QAction::triggered,&d,[&]{if(instruments.running())return;auto settings=acSettings(&d,scene->doc);if(settings)exportRun({},true,false,settings);});
  QObject::connect(dc,&QAction::triggered,&d,[&]{live.cancel();exportRun({},true);});
  QObject::connect(tran,&QAction::triggered,&d,[&]{if(instruments.running()){status->setText("A simulation is already running.");return;}auto settings=transientSettings(&d,scene->doc);if(settings){live.cancel();exportRun(settings,true);}});
 }
 auto* note=new QLabel("Two- and three-terminal components, DC or one transient source per run. Generic semiconductor models are illustrative. Crossing wires do not create junctions. Save .elsch for editable drawings; export .cir for simulation.");note->setWordWrap(true);layout->addWidget(note);
 QObject::connect(qApp,&QApplication::paletteChanged,&d,[scene](const QPalette&){scene->redraw();});
 scene->redraw();d.resize(1100,720);
 int outcome=QDialog::Rejected;
 if(workspaceHost){
  auto* previous=workspaceHost->currentWidget();
  d.setWindowFlags(Qt::Widget);
  auto* closeWorkspace=new QPushButton("Close schematic");bar->addWidget(closeWorkspace);
  QObject::connect(closeWorkspace,&QPushButton::clicked,&d,&EditorDialog::reject);
  class HostCloseGuard final : public QObject {
   public: explicit HostCloseGuard(EditorDialog& editor):editor_(editor){}
   protected: bool eventFilter(QObject*,QEvent* event) override {
    if(event->type()==QEvent::Close){static_cast<QCloseEvent*>(event)->ignore();editor_.reject();return true;}
    return false;
   }
   private: EditorDialog& editor_;
  } guard(d);
  parent->installEventFilter(&guard);
  QEventLoop loop;
  QObject::connect(&d,&QDialog::finished,&loop,&QEventLoop::quit);
  QObject::connect(QCoreApplication::instance(),&QCoreApplication::aboutToQuit,&loop,&QEventLoop::quit);
  workspaceHost->addWidget(&d);workspaceHost->setCurrentWidget(&d);d.show();
  loop.exec();
  parent->removeEventFilter(&guard);
  live.cancel();
  outcome=d.result();
  workspaceHost->removeWidget(&d);workspaceHost->setCurrentWidget(previous);
  d.setParent(parent);
 }else outcome=d.exec();
 if(integrated){auto* returned=resultScroll->takeWidget();instruments.host->insertWidget(originalIndex,returned);returned->show();}
 else if(outcome==QDialog::Accepted&&!exported.isEmpty())run(exported);
}
}
