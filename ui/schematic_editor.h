#pragma once
#include "schematic.h"
#include "schematic_file.h"
#include <QDialog>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSimpleTextItem>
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
#include <functional>
#include <optional>
#include <cmath>

namespace SchematicUi {
class Scene final : public QGraphicsScene {
public:
 enum class Mode{Place,Wire,Ground,Delete,Move};
 Schematic::Document doc;
 std::map<Schematic::Id,QPointF> positions;
 Mode mode=Mode::Place;
 std::size_t model=0;
 double value=1000;
 Schematic::Id next=1;
 std::optional<Schematic::Pin> pending;
 std::optional<Schematic::Id> moving;
 std::function<void(QString)> notify;
 Scene(){setSceneRect(0,0,1200,800);setBackgroundBrush(QColor("#f5f7fa"));}
 QPointF pin(Schematic::Pin p)const{return positions.at(p.part)+QPointF(p.terminal?40:-40,0);}
 void message(const QString&s){if(notify)notify(s);}
 void redraw(){
  clear();
  const QPen line(QColor("#187b48"),2);const QPen symbol(QColor("#20364a"),2);
  for(int x=0;x<=1200;x+=20)for(int y=0;y<=800;y+=20)addEllipse(x-0.6,y-0.6,1.2,1.2,QPen(Qt::NoPen),QBrush(QColor("#bcc5ce")));
  for(const auto&w:doc.wires){auto a=pin(w.a),b=pin(w.b);addLine(QLineF(a,QPointF(b.x(),a.y())),line);addLine(QLineF(QPointF(b.x(),a.y()),b),line);}
  for(auto p:doc.grounds){auto a=pin(p);addLine(QLineF(a,a+QPointF(0,15)),line);for(int i=0;i<3;++i)addLine(QLineF(a+QPointF(-10+i*3,15+i*4),a+QPointF(10-i*3,15+i*4)),line);}
  for(auto&[id,p]:doc.parts){
   auto c=positions.at(id);auto x=c.x(),y=c.y();
   addLine(x-40,y,x-20,y,symbol);addLine(x+20,y,x+40,y,symbol);
   if(p.model==0)addRect(x-20,y-9,40,18,symbol,QBrush(Qt::white));
   else if(p.model==1){addLine(x-6,y-14,x-6,y+14,symbol);addLine(x+6,y-14,x+6,y+14,symbol);addLine(x-20,y,x-6,y,symbol);addLine(x+6,y,x+20,y,symbol);}
   else if(p.model==2){QPainterPath path;path.moveTo(x-20,y);for(int i=0;i<4;++i)path.quadTo(x-15+i*10,y-16,x-10+i*10,y);addPath(path,symbol);}
   else {addEllipse(x-20,y-20,40,40,symbol,QBrush(Qt::white));auto*t=addSimpleText(p.model==3?"+ / -":"→");t->setPos(x-13,y-10);}
   const auto&m=Components::catalog[p.model];auto n=Components::number(p.value);
   auto*t=addSimpleText(QString(QChar::fromLatin1(m.prefix))+QString::number(id)+"  "+QString::fromStdString(n.value_or("?")));t->setBrush(QBrush(QColor("#20364a")));t->setPos(x-30,y-38);
   for(unsigned j=0;j<2;++j){auto a=pin({id,j});addEllipse(a.x()-4,a.y()-4,8,8,symbol,QBrush(pending&&*pending==Schematic::Pin{id,j}?QColor("#ffb020"):Qt::white));}
  }
 }
 std::optional<Schematic::Pin> nearest(QPointF p)const{
  for(auto&[id,part]:doc.parts)for(unsigned j=0;j<2;++j)if(QLineF(p,pin({id,j})).length()<=12)return Schematic::Pin{id,j};return {};
 }
 bool place(QPointF p){p=QPointF(std::round(p.x()/20)*20,std::round(p.y()/20)*20);if(p.x()<60||p.x()>1140||p.y()<60||p.y()>740)return false;for(auto&[id,q]:positions)if(std::abs(q.x()-p.x())<120&&std::abs(q.y()-p.y())<80)return false;if(next==std::numeric_limits<Schematic::Id>::max()||!doc.add({next,model,value}))return false;positions.emplace(next++,p);return true;}
 void mousePressEvent(QGraphicsSceneMouseEvent* e)override{
  if(e->button()!=Qt::LeftButton){pending.reset();moving.reset();redraw();return;}
  auto pos=e->scenePos();
  if(mode==Mode::Place){message(place(pos)?"Component placed.":"Invalid value, overlapping component or canvas boundary.");}
  else if(mode==Mode::Move){
   if(!moving){for(auto&[id,q]:positions)if(QLineF(pos,q).length()<35){moving=id;message("Select new component position.");break;}}
   else {auto q=QPointF(std::round(pos.x()/20)*20,std::round(pos.y()/20)*20);bool ok=SchematicFile::position(q);for(auto&[id,other]:positions)if(id!=*moving&&std::abs(other.x()-q.x())<120&&std::abs(other.y()-q.y())<80)ok=false;
    if(ok){positions.at(*moving)=q;moving.reset();message("Component moved; electrical connections retained.");}else message("Invalid or overlapping position.");}
  }
  else if(mode==Mode::Delete){for(auto it=positions.begin();it!=positions.end();++it)if(QLineF(pos,it->second).length()<45){doc.remove(it->first);positions.erase(it);pending.reset();message("Component and attached wires removed.");break;}}
  else if(auto p=nearest(pos)){if(mode==Mode::Ground){message(doc.ground(*p)?"Ground connected.":"Ground already connected.");}else if(!pending){pending=p;message("Select destination terminal.");}else{message(doc.connect(*pending,*p)?"Wire connected.":"Invalid or duplicate wire.");pending.reset();}}
  else message("Select a terminal.");
  redraw();
 }
};
inline void showEditor(QWidget* parent,const std::function<void(QString)>& run){
 QDialog d(parent);d.setWindowTitle("ElectroLab native schematic — experimental DC");
 auto* layout=new QVBoxLayout(&d);auto* bar=new QHBoxLayout;layout->addLayout(bar);
 auto* scene=new Scene;scene->setParent(&d);auto* view=new QGraphicsView(scene);view->setRenderHint(QPainter::Antialiasing);layout->addWidget(view);
 auto* status=new QLabel("Select component and click canvas. All wires connect explicit pins.");status->setWordWrap(true);layout->addWidget(status);scene->notify=[=](QString s){status->setText(s);};
 auto* type=new QComboBox;for(const auto&m:Components::catalog)type->addItem(QString::fromStdString(std::string(m.label)));bar->addWidget(type);
 auto* value=new QLineEdit("1000");value->setMaximumWidth(120);bar->addWidget(value);
 QObject::connect(type,&QComboBox::currentIndexChanged,&d,[=](int i){scene->model=std::size_t(i);value->setText(QString::number(Components::catalog.at(i).defaultValue,'g',16));});
 QObject::connect(value,&QLineEdit::textChanged,&d,[=](const QString&s){bool ok=false;double v=QLocale::c().toDouble(s,&ok);scene->value=ok?v:std::numeric_limits<double>::quiet_NaN();});
 auto* modes=new QComboBox;modes->addItems({"Place","Wire","Ground","Delete","Move"});bar->addWidget(modes);QObject::connect(modes,&QComboBox::currentIndexChanged,&d,[=](int i){scene->mode=static_cast<Scene::Mode>(i);scene->pending.reset();scene->moving.reset();scene->redraw();});
 auto* files=new QHBoxLayout;layout->insertLayout(1,files);
 auto* save=new QPushButton("Save editable schematic");auto* open=new QPushButton("Open editable schematic");files->addWidget(save);files->addWidget(open);
 QObject::connect(save,&QPushButton::clicked,&d,[&]{auto path=QFileDialog::getSaveFileName(&d,"Save schematic",{},"ElectroLab schematic (*.elsch)");if(path.isEmpty())return;if(!path.endsWith(".elsch",Qt::CaseInsensitive))path+=".elsch";if(QFileInfo::exists(path)&&QMessageBox::question(&d,"Replace schematic","Replace existing schematic?")!=QMessageBox::Yes)return;QString error;if(SchematicFile::save(path,{scene->doc,scene->positions},error))status->setText("Editable schematic saved.");else status->setText(error);});
 QObject::connect(open,&QPushButton::clicked,&d,[&]{auto path=QFileDialog::getOpenFileName(&d,"Open schematic",{},"ElectroLab schematic (*.elsch)");if(path.isEmpty())return;SchematicFile::Data data;QString error;if(!SchematicFile::load(path,data,error)){status->setText(error);return;}if(!scene->doc.parts.empty()&&QMessageBox::question(&d,"Replace current drawing","Replace current drawing? Unsaved edits will be lost.")!=QMessageBox::Yes)return;scene->doc=std::move(data.doc);scene->positions=std::move(data.positions);scene->next=scene->doc.parts.empty()?1:scene->doc.parts.rbegin()->first+1;scene->pending.reset();scene->moving.reset();scene->redraw();status->setText("Editable schematic loaded.");});
 auto* exportButton=new QPushButton("Export SPICE / run");bar->addWidget(exportButton);
 QString exported;
 QObject::connect(exportButton,&QPushButton::clicked,&d,[&]{auto result=Schematic::compile(scene->doc);if(!result){status->setText(QString::fromStdString(result.error));return;}
  auto path=QFileDialog::getSaveFileName(&d,"Save generated DC circuit",{},"SPICE (*.cir)");if(path.isEmpty())return;if(!path.endsWith(".cir",Qt::CaseInsensitive))path+=".cir";
  if(QFileInfo::exists(path)){status->setText("Choose a new filename; existing circuits are not overwritten.");return;}
  QSaveFile f(path);auto bytes=QByteArray::fromStdString(result.deck);if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit()){status->setText("Cannot save circuit.");return;}exported=path;d.accept();
 });
 auto* note=new QLabel("Two-terminal ideal components, DC only. Crossing wires do not create junctions. Save .elsch for editable drawings; export .cir for simulation.");note->setWordWrap(true);layout->addWidget(note);
 scene->redraw();d.resize(1000,650);if(d.exec()==QDialog::Accepted&&!exported.isEmpty())run(exported);
}
}
