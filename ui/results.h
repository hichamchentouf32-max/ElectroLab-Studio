#pragma once
#include <QWidget>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPointer>
#include <QTimer>
#include <QMouseEvent>
#include <functional>
#include "instruments.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QPainter>
#include <QPixmap>
#include <QSet>
#include <QStringList>
#include <QVector>
#include <QPainterPath>
#include <QComboBox>
#include <QCheckBox>
#include <QSlider>
#include <QPushButton>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <numbers>
#include <cstdio>
#include <QLabel>
#include <QVBoxLayout>
#include <cmath>
#include <limits>
#include <algorithm>

inline QString engineeringValue(double x,const QString& unit,int digits=8){
 if(unit!="V"&&unit!="A"&&unit!="s"&&unit!="Hz")return QString::number(x,'g',digits)+" "+unit;
 const double a=std::abs(x);double scale=1;QString prefix;
 if(a>=1e9){scale=1e9;prefix="G";}else if(a>=1e6){scale=1e6;prefix="M";}else if(a>=1e3){scale=1e3;prefix="k";}else if(a>0&&a<1){if(a>=1e-3){scale=1e-3;prefix="m";}else if(a>=1e-6){scale=1e-6;prefix=QString::fromUtf8("\u00b5");}else if(a>=1e-9){scale=1e-9;prefix="n";}else if(a>=1e-12){scale=1e-12;prefix="p";}}
 const auto rounded=QString::number(std::abs(x/scale),'g',digits).toDouble();
 if(rounded>=1000&&scale<1e9&&scale>=1e-12){scale*=1000; if(scale==1e9)prefix="G";else if(scale>=1e6*.999999&&scale<=1e6*1.000001)prefix="M";else if(scale>=999.999&&scale<=1000.001)prefix="k";else if(scale>=.999999&&scale<=1.000001)prefix="";else if(scale>=.000999999&&scale<=.001000001)prefix="m";else if(scale>=.000000999999&&scale<=.000001000001)prefix=QString::fromUtf8("\u00b5");else if(scale>=.000000000999999&&scale<=.000000001000001)prefix="n";}
 return QString::number(x/scale,'g',digits)+" "+prefix+unit;
}
inline double constantAxisPadding(double x){return x==0?1e-9:std::max(std::abs(x)*.05,std::numeric_limits<double>::min());}
class ResultPlot : public QWidget {
public:
 QVector<QPointF> points, second;
 QString secondLabel;
 QString xLabel, yLabel;
 std::function<void(int)> cursorPicked;
 bool independent=false;
 bool logX=false; double zoom=1.0, pan=0.5; int cursor=-1;
 double axisX(double x)const{return logX?std::log10(x):x;}
 void view(double z,double offset){zoom=z;pan=offset;update();}
 explicit ResultPlot(QWidget *parent=nullptr):QWidget(parent){setMinimumHeight(140);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);setMinimumWidth(320);}
 QRectF graphArea()const{const bool separate=independent&&!second.isEmpty();return QRectF(86,separate?38:20,width()-(separate?180:115),height()-(separate?83:65));}
 int sampleAt(double pixel)const{
  auto area=graphArea();if(points.isEmpty()||area.width()<10||pixel<area.left()||pixel>area.right())return -1;
  double lo=axisX(points.first().x()),hi=lo;for(auto p:points){lo=std::min(lo,axisX(p.x()));hi=std::max(hi,axisX(p.x()));}
  if(lo==hi)return 0;const double span=hi-lo,visible=span/zoom,target=lo+(span-visible)*pan+(pixel-area.left())/area.width()*visible;
  int best=0;double error=std::abs(axisX(points[0].x())-target);for(int i=1;i<points.size();++i){double d=std::abs(axisX(points[i].x())-target);if(d<error){best=i;error=d;}}return best;
 }
 void mousePressEvent(QMouseEvent* event)override{if(event->button()==Qt::LeftButton&&graphArea().contains(event->position())){int i=sampleAt(event->position().x());if(i>=0&&cursorPicked)cursorPicked(i);event->accept();return;}QWidget::mousePressEvent(event);}
 void paintEvent(QPaintEvent *) override {
   QPainter p(this); p.fillRect(rect(),palette().base()); p.setPen(palette().text().color());
   if(points.isEmpty()){p.drawText(rect(),Qt::AlignCenter,"No structured results loaded");return;}
   const bool separate=independent&&!second.isEmpty();
   QRectF area=graphArea();
   if(area.width()<10||area.height()<10)return;
   double xmin=axisX(points.first().x()),xmax=xmin,ymin=points.first().y(),ymax=ymin;
   for(const auto &v:points){xmin=std::min(xmin,axisX(v.x()));xmax=std::max(xmax,axisX(v.x()));ymin=std::min(ymin,v.y());ymax=std::max(ymax,v.y());}
   double bmin=0,bmax=0;
   if(!second.isEmpty()){bmin=bmax=second.first().y();for(const auto&v:second){bmin=std::min(bmin,v.y());bmax=std::max(bmax,v.y());}
     if(!separate){ymin=std::min(ymin,bmin);ymax=std::max(ymax,bmax);}}
   if(separate&&bmin==bmax){double d=constantAxisPadding(bmin);bmin-=d;bmax+=d;}
   if(separate&&(!std::isfinite(bmax-bmin)||bmax<=bmin))return;
   if(xmin==xmax){double d=std::max(1.0,std::abs(xmin)*.01);xmin-=d;xmax+=d;}
   if(ymin==ymax){double d=constantAxisPadding(ymin);ymin-=d;ymax+=d;}
   if(!std::isfinite(xmax-xmin)||!std::isfinite(ymax-ymin)||xmax<=xmin||ymax<=ymin)return;
   if(!separate){bmin=ymin;bmax=ymax;}
   const double span=xmax-xmin, visible=span/zoom;
   xmin+=(span-visible)*pan;xmax=xmin+visible;
   if(xmax<=xmin)return;
   p.drawRect(area);
   auto tick=[](double v,const QString& label,double span){if(std::abs(v)<=std::abs(span)*1e-14)v=0;for(const auto& u:QStringList{"V","A","s","Hz"})if(label.endsWith(" ["+u+"]"))return engineeringValue(v,u,4);return QString::number(v,'g',4);};
   for(int i=0;i<=4;++i){
     double f=i/4.0; auto x=area.left()+f*area.width(),y=area.bottom()-f*area.height();
     p.setPen(palette().mid().color());p.drawLine(QPointF(x,area.top()),QPointF(x,area.bottom()));p.drawLine(QPointF(area.left(),y),QPointF(area.right(),y));
     p.setPen(palette().text().color());p.drawText(QRectF(x-42,area.bottom()+2,84,18),Qt::AlignCenter,tick(logX?std::pow(10.0,xmin+f*(xmax-xmin)):xmin+f*(xmax-xmin),xLabel,logX?0.0:xmax-xmin));
     p.drawText(QRectF(0,y-9,80,18),Qt::AlignRight|Qt::AlignVCenter,tick(ymin+f*(ymax-ymin),yLabel,ymax-ymin));
     if(separate){p.setPen(QColor("#e59a24"));p.drawText(QRectF(area.right()+5,y-9,88,18),Qt::AlignLeft|Qt::AlignVCenter,tick(bmin+f*(bmax-bmin),secondLabel,bmax-bmin));}
   }
   p.setPen(palette().text().color());p.drawText(QRectF(area.left(),area.bottom()+24,area.width(),20),Qt::AlignCenter,xLabel);
   p.drawText(QRectF(area.left(),0,area.width(),18),Qt::AlignCenter,separate?"CH1: "+yLabel:yLabel);
   if(separate){p.setPen(QColor("#e59a24"));p.drawText(QRectF(area.left(),18,area.width(),18),Qt::AlignCenter,"CH2: "+secondLabel);}
   p.save();p.setClipRect(area);QPainterPath path;bool first=true;
   for(const auto &v:points){QPointF q(area.left()+(axisX(v.x())-xmin)/(xmax-xmin)*area.width(),area.bottom()-(v.y()-ymin)/(ymax-ymin)*area.height());if(first){path.moveTo(q);first=false;}else path.lineTo(q);}
   p.setPen(QPen(palette().highlight().color(),2));p.setRenderHint(QPainter::Antialiasing);p.drawPath(path);
   if(points.size()==1)p.drawEllipse(path.currentPosition(),3,3);
   if(!second.isEmpty()){QPainterPath other;bool start=true;for(const auto&v:second){QPointF q(area.left()+(axisX(v.x())-xmin)/(xmax-xmin)*area.width(),area.bottom()-(v.y()-bmin)/(bmax-bmin)*area.height());if(start){other.moveTo(q);start=false;}else other.lineTo(q);}p.setPen(QPen(QColor("#e59a24"),2,Qt::DashLine));p.drawPath(other);}

   if(cursor>=0&&cursor<points.size()){
     const auto v=points[cursor];const auto x=area.left()+(axisX(v.x())-xmin)/(xmax-xmin)*area.width();
     const auto y=area.bottom()-(v.y()-ymin)/(ymax-ymin)*area.height();
     p.setPen(QPen(palette().text().color(),1,Qt::DashLine));p.drawLine(QPointF(x,area.top()),QPointF(x,area.bottom()));p.drawEllipse(QPointF(x,y),4,4);
     if(cursor<second.size()){p.setPen(QPen(QColor("#e59a24"),2));p.drawEllipse(QPointF(x,area.bottom()-(second[cursor].y()-bmin)/(bmax-bmin)*area.height()),4,4);}
   }p.restore();
 }
};

class ResultPanel : public QWidget {
 QJsonArray vectors; QString analysis, representation; int count=0; quint64 revision=0; QString sourceIdentity;
 QComboBox *selector,*mode,*channelB; QCheckBox *separateScale; QLabel *info,*measurement,*meter,*timing; ResultPlot *plot; QSlider *zoomControl,*panControl,*cursorControl;
 static bool sample(const QJsonValue &v,bool complex,double &out,bool magnitude=true){
   if(!complex){if(!v.isDouble())return false;out=v.toDouble();}
   else {auto a=v.toArray();if(a.size()!=2||!a[0].isDouble()||!a[1].isDouble())return false;out=magnitude?std::hypot(a[0].toDouble(),a[1].toDouble()):a[0].toDouble();}
   return std::isfinite(out);
 }
 void updateCursor(){const int i=cursorControl->value();plot->cursor=i;if(i>=0&&i<plot->points.size()){auto p=plot->points[i];measurement->setText(QString("Sample %1: %2 = %3; %4 = %5").arg(i).arg(plot->xLabel).arg(p.x(),0,'g',9).arg(plot->yLabel).arg(p.y(),0,'g',9));if(i<plot->second.size())measurement->setText(measurement->text()+QString(" | CH2 %1 = %2").arg(plot->secondLabel).arg(plot->second[i].y(),0,'g',9));}else measurement->setText("No measurement");plot->update();}
 std::optional<Instruments::Metrics> selectedMetrics()const{
   const int i=selector->currentIndex();if(i<0||i>=vectors.size()||representation!="real"||(analysis!="dc_op"&&analysis!="transient"))return {};
   auto v=vectors[i].toObject();auto unit=v.value("unit").toString();if(unit!="V"&&unit!="A")return {};
   std::vector<Instruments::Sample> samples;auto ys=v.value("samples").toArray();auto xs=vectors[0].toObject().value("samples").toArray();
   if(analysis=="transient"&&vectors[0].toObject().value("unit").toString()!="s")return {};if(analysis=="dc_op"&&count!=1)return {};
   samples.reserve(count);for(int j=0;j<count;++j)samples.push_back({analysis=="transient"?xs[j].toDouble():0,ys[j].toDouble()});
   return Instruments::measure(samples);
 }
 void refreshMeter(){
   meter->setText("Meter: not applicable");auto m=selectedMetrics();if(!m)return;auto unit=vectors[selector->currentIndex()].toObject().value("unit").toString();
   auto fmt=[&](double x){return engineeringValue(x,unit);};QString text=QString("DC mean %1 | True RMS (AC+DC) %2 | AC RMS %3 | Min %4 | Max %5").arg(fmt(m->mean)).arg(fmt(m->rms)).arg(fmt(m->acRms)).arg(fmt(m->min)).arg(fmt(m->max));
   if(std::isfinite(m->max-m->min))text+=" | P-P "+fmt(m->max-m->min);if(m->frequency)text+=" | Frequency estimate "+engineeringValue(*m->frequency,"Hz")+" | Period "+engineeringValue(1/ *m->frequency,"s");meter->setText(text);
 }
 void refreshSecond(){
   plot->second.clear();plot->secondLabel.clear();const int i=selector->currentIndex(),b=channelB->currentData().toInt();
   if(analysis=="transient"&&representation=="real"&&i>0&&b>0&&i!=b&&i<vectors.size()&&b<vectors.size()&&plot->points.size()==count){
     auto v=vectors[b].toObject();auto unit=v.value("unit").toString();
     if((unit=="V"||unit=="A")&&(plot->independent||unit==vectors[i].toObject().value("unit").toString())){
       auto ys=v.value("samples").toArray();for(int j=0;j<count;++j)plot->second.append(QPointF(plot->points[j].x(),ys[j].toDouble()));
       plot->secondLabel=v.value("name").toString()+" ["+unit+"]";
     }
   }
   timing->setText("Relative timing: not applicable");
   if(!plot->second.isEmpty()){
     std::vector<Instruments::Sample>a,b;a.reserve(count);b.reserve(count);for(int j=0;j<count;++j){a.push_back({plot->points[j].x(),plot->points[j].y()});b.push_back({plot->second[j].x(),plot->second[j].y()});}
     auto t=Instruments::relativeTiming(a,b);if(t)timing->setText(QString("CH2 relative to CH1: edge delay %1 s | equivalent phase %2 deg (modulo period)").arg(t->delay,0,'g',7).arg(t->phase,0,'g',7));
   }
   updateCursor();
 }
 void rebuildSecond(){
   const int old=channelB->currentData().toInt();QSignalBlocker block(channelB);channelB->clear();channelB->addItem("CH2: Off",-1);
   int i=selector->currentIndex();
   if(analysis=="transient"&&representation=="real"&&i>0&&i<vectors.size()){
     auto unit=vectors[i].toObject().value("unit").toString();
     if(unit=="V"||unit=="A")for(int j=1;j<vectors.size();++j)if(j!=i&&(vectors[j].toObject().value("unit").toString()==unit||(plot->independent&&QStringList{"V","A"}.contains(vectors[j].toObject().value("unit").toString()))))channelB->addItem("CH2: "+vectors[j].toObject().value("name").toString()+" (orange dashed)",j);
   }
   separateScale->setEnabled(analysis=="transient"&&representation=="real"&&i>0&&i<vectors.size()&&QStringList{"V","A"}.contains(vectors[i].toObject().value("unit").toString()));channelB->setEnabled(channelB->count()>1);int found=channelB->findData(old);channelB->setCurrentIndex(found>=0?found:0);
 }
 void refresh(){
   refreshMeter();plot->points.clear();plot->second.clear();plot->secondLabel.clear();rebuildSecond();timing->setText("Relative timing: not applicable");int i=selector->currentIndex();if(i<0||i>=vectors.size()){plot->update();return;}
   const auto v=vectors[i].toObject();auto ys=v.value("samples").toArray();bool cx=representation=="complex_pair";
   bool axis=analysis=="ac"||analysis=="transient"||analysis=="dc_sweep";
   auto xs=vectors[0].toObject().value("samples").toArray();
   plot->logX=analysis=="ac"; const int display=mode->currentIndex();
   for(int j=0;j<count;++j){double x=j,y=0;if(axis&&!sample(xs[j],cx,x,false))return;if(!sample(ys[j],cx,y))return;
     if(cx&&display==1){if(y<=0){plot->points.clear();break;}y=20*std::log10(y);}
     if(cx&&display==2){auto pair=ys[j].toArray();if(pair[0].toDouble()==0&&pair[1].toDouble()==0){plot->points.clear();break;}y=std::atan2(pair[1].toDouble(),pair[0].toDouble())*180/std::numbers::pi;}
     if(!std::isfinite(y)||(plot->logX&&x<=0)){plot->points.clear();break;}plot->points.append(QPointF(x,y));}
   plot->xLabel=axis?vectors[0].toObject().value("name").toString()+" ["+vectors[0].toObject().value("unit").toString()+"]":"Sample index";
   plot->yLabel=v.value("name").toString()+" ["+v.value("unit").toString()+"]"+(cx?" magnitude":"");
   if(cx&&display==1)plot->yLabel=v.value("name").toString()+" [dB re 1 "+v.value("unit").toString()+"]";
   if(cx&&display==2)plot->yLabel=v.value("name").toString()+" phase [deg]";
   cursorControl->setRange(0,std::max(0,int(plot->points.size())-1));refreshSecond();
 }
public:
 quint64 resultRevision()const{return revision;}
 QString resultSourceIdentity()const{return sourceIdentity;}
 void invalidateSourceIdentity(){sourceIdentity.clear();}
 bool selectVerifiedVoltageTrace(const QString& identity,const QString& name,int channel){return !identity.isEmpty()&&identity==sourceIdentity&&selectVoltageTrace(name,channel);}
 // Select by exact trace identity, never by display order.
 bool selectVoltageTrace(const QString& name,int channel=1){
  if(channel!=1&&channel!=2)return false;
  for(int i=1;i<vectors.size();++i){
   auto v=vectors[i].toObject();
   if(v.value("name").toString()!=name||v.value("unit").toString()!="V")continue;
   if(channel==1){selector->setCurrentIndex(i);return selector->currentIndex()==i;}
   int index=channelB->findData(i);if(index<0||!channelB->isEnabled())return false;
   channelB->setCurrentIndex(index);return channelB->currentIndex()==index;
  }
  return false;
 }
 explicit ResultPanel(QWidget *parent=nullptr):QWidget(parent){
   auto *l=new QVBoxLayout(this);info=new QLabel("Load a validated result JSON file.");selector=new QComboBox;plot=new ResultPlot;channelB=new QComboBox;channelB->addItem("CH2: Off",-1);channelB->setEnabled(false);separateScale=new QCheckBox("Separate axes");separateScale->setToolTip("Independent vertical axes: CH1 left / CH2 right");separateScale->setEnabled(false);
   mode=new QComboBox;mode->addItems({"Linear magnitude / value","Magnitude (dB)","Phase (degrees)"});mode->setEnabled(false);
   zoomControl=new QSlider(Qt::Horizontal);zoomControl->setRange(1,20);zoomControl->setValue(1);
   panControl=new QSlider(Qt::Horizontal);panControl->setRange(0,100);panControl->setValue(50);
   cursorControl=new QSlider(Qt::Horizontal);cursorControl->setRange(0,0);measurement=new QLabel("No measurement");measurement->setWordWrap(true);meter=new QLabel("Meter: not applicable");meter->setWordWrap(true);timing=new QLabel("Relative timing: not applicable");timing->setWordWrap(true);
   auto *controls=new QHBoxLayout;controls->addWidget(new QLabel("Zoom"));controls->addWidget(zoomControl);controls->addWidget(new QLabel("Pan"));controls->addWidget(panControl);auto *reset=new QPushButton("Fit signals");reset->setObjectName("scopeFitSignals");controls->addWidget(reset);auto* expand=new QPushButton("Expand scope");expand->setObjectName("scopeExpand");controls->addWidget(expand);
   auto *cursorRow=new QHBoxLayout;cursorRow->addWidget(new QLabel("Sample cursor"));cursorRow->addWidget(cursorControl);
   l->addWidget(info);auto* channels=new QHBoxLayout;channels->addWidget(new QLabel("CH1 (solid)"));channels->addWidget(selector,1);channels->addWidget(channelB,1);channels->addWidget(separateScale);channels->addWidget(mode);l->addLayout(channels);l->addLayout(controls);l->addWidget(plot,1);l->addLayout(cursorRow);auto* details=new QPushButton("Measurements ▾");details->setObjectName("scopeMeasurementsToggle");details->setCheckable(true);details->setChecked(true);l->addWidget(details);auto* readings=new QWidget;readings->setObjectName("scopeMeasurements");auto* readingLayout=new QVBoxLayout(readings);readingLayout->setContentsMargins(0,0,0,0);readingLayout->setSpacing(2);readingLayout->addWidget(measurement);readingLayout->addWidget(meter);readingLayout->addWidget(timing);l->addWidget(readings);connect(details,&QPushButton::toggled,this,[=](bool expanded){readings->setVisible(expanded);details->setText(expanded?"Measurements ▾":"Measurements ▸");});l->setSpacing(6);l->setSizeConstraint(QLayout::SetMinimumSize);for(auto* label:{measurement,meter,timing}){auto policy=label->sizePolicy();policy.setVerticalPolicy(QSizePolicy::Minimum);policy.setHeightForWidth(true);label->setSizePolicy(policy);}
   connect(separateScale,&QCheckBox::toggled,this,[this](bool enabled){plot->independent=enabled;refresh();});connect(channelB,&QComboBox::currentIndexChanged,this,[this]{refreshSecond();});connect(selector,&QComboBox::currentIndexChanged,this,[this]{refresh();});connect(mode,&QComboBox::currentIndexChanged,this,[this]{refresh();});
   auto view=[this]{plot->view(zoomControl->value(),panControl->value()/100.0);};
   connect(zoomControl,&QSlider::valueChanged,this,view);connect(panControl,&QSlider::valueChanged,this,view);
   connect(reset,&QPushButton::clicked,this,[this]{zoomControl->setValue(1);panControl->setValue(50);});
   connect(expand,&QPushButton::clicked,this,[this]{QDialog dialog(this);dialog.setObjectName("expandedScopeDialog");dialog.setWindowTitle("ElectroLab | Oscilloscope");auto* content=new QVBoxLayout(&dialog);auto* enlarged=new ResultPlot;enlarged->setObjectName("expandedScopePlot");enlarged->points=plot->points;enlarged->second=plot->second;enlarged->secondLabel=plot->secondLabel;enlarged->xLabel=plot->xLabel;enlarged->yLabel=plot->yLabel;enlarged->independent=plot->independent;enlarged->logX=plot->logX;enlarged->zoom=plot->zoom;enlarged->pan=plot->pan;enlarged->cursor=plot->cursor;content->addWidget(enlarged,1);auto* readout=new QLabel(measurement->text());readout->setWordWrap(true);content->addWidget(readout);enlarged->cursorPicked=[this,enlarged,readout](int i){cursorControl->setValue(i);enlarged->cursor=plot->cursor;enlarged->update();readout->setText(measurement->text());};auto* close=new QDialogButtonBox(QDialogButtonBox::Close);content->addWidget(close);connect(close,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);dialog.showMaximized();dialog.exec();});
   connect(cursorControl,&QSlider::valueChanged,this,[this]{updateCursor();});plot->cursorPicked=[this](int i){cursorControl->setValue(i);};
 }
 bool load(const QString &file,QString &error,const QString& source={}){
   QFile f(file);if(!f.open(QIODevice::ReadOnly)||f.size()>64*1024*1024){error="Cannot read result or file too large";return false;}
   auto bytes=f.read(64*1024*1024+1);if(bytes.size()>64*1024*1024){error="File exceeds limit";return false;}
   QJsonParseError pe;auto doc=QJsonDocument::fromJson(bytes,&pe);auto o=doc.object();
   auto a=o.value("vectors").toArray();auto an=o.value("analysis").toString();auto rep=o.value("representation").toString();int n=o.value("point_count").toInt(-1);
   if(pe.error!=QJsonParseError::NoError||o.value("schema_version").toDouble()!=1.0||o.value("point_count").toDouble()!=double(n)||n<1||a.isEmpty()||a.size()>256||qint64(n)*a.size()>1000000||
      (rep!="real"&&rep!="complex_pair")||(!QStringList{"dc_op","dc_sweep","ac","transient"}.contains(an))){error="Invalid result schema";return false;}
   QSet<QString> names;for(const auto &item:a){auto v=item.toObject();auto name=v.value("name").toString();auto samples=v.value("samples").toArray();if(name.isEmpty()||names.contains(name.toLower())||samples.size()!=n){error="Invalid vector";return false;}names.insert(name.toLower());for(const auto &value:samples){double z;if(!sample(value,rep=="complex_pair",z)){error="Invalid sample";return false;}}}
   if((an=="ac")!=(rep=="complex_pair")||(an=="dc_op"&&n!=1)){error="Analysis/representation mismatch";return false;}
   if(an=="ac"||an=="transient"||an=="dc_sweep"){
     auto axis=a[0].toObject();auto xs=axis.value("samples").toArray();
     if((an=="ac"&&axis.value("unit").toString()!="Hz")||(an=="transient"&&axis.value("unit").toString()!="s")){error="Invalid scale unit";return false;}
     double previous=0;
     for(int j=0;j<n;++j){double x;if(!sample(xs[j],rep=="complex_pair",x,false)||(an=="ac"&&x<=0)||((an=="ac"||an=="transient")&&j>0&&x<=previous)){error="Invalid scale ordering or value";return false;}previous=x;}
   }
   {QSignalBlocker b(channelB);channelB->setCurrentIndex(0);}{QSignalBlocker b(separateScale);separateScale->setChecked(false);plot->independent=false;}vectors=a;analysis=an;representation=rep;count=n;selector->blockSignals(true);selector->clear();{QSignalBlocker block(mode);mode->setCurrentIndex(0);mode->setEnabled(rep=="complex_pair");}zoomControl->setValue(1);panControl->setValue(50);cursorControl->setValue(0);
   for(const auto &item:a)selector->addItem(item.toObject().value("name").toString());
   selector->setCurrentIndex(a.size()>1?1:0);selector->blockSignals(false);info->setText(QString("%1 — %2 points").arg(an).arg(n));refresh();sourceIdentity=source;++revision;return true;
 }
 void clear(){sourceIdentity.clear();++revision;vectors=QJsonArray();{QSignalBlocker b(separateScale);separateScale->setChecked(false);plot->independent=false;}separateScale->setEnabled(false);count=0;selector->clear();plot->points.clear();plot->second.clear();plot->secondLabel.clear();plot->update();info->setText("No current result");measurement->setText("No measurement");meter->setText("Meter: not applicable");timing->setText("Relative timing: not applicable");mode->setEnabled(false);cursorControl->setRange(0,0);}
 bool checkAcControls(){if(analysis!="ac"||plot->points.size()!=2)return false;mode->setCurrentIndex(1);if(plot->points.size()!=2||std::abs(plot->points[0].y()+3.01029995664)>1e-9)return false;mode->setCurrentIndex(2);if(plot->points.size()!=2||std::abs(plot->points[0].y()+45)>1e-9)return false;zoomControl->setValue(3);panControl->setValue(75);cursorControl->setValue(1);return plot->logX&&plot->zoom==3&&plot->pan==.75&&plot->cursor==1&&std::abs(plot->points[1].y()+63.4349488229)<1e-8;}
 bool checkMeterReference(bool dc){
   const QStringList expectedNames=dc?QStringList{"v(out)","i(v1)"}:QStringList{"v(in)","i(v1)"};
   for(int k=0;k<2;++k){
     int i=selector->findText(expectedNames[k],Qt::MatchFixedString);
     if(i<0){ // ngspice versions may use v1#branch for source current
       if(k!=1)return false;i=selector->findText("v1#branch",Qt::MatchFixedString);
     }
     if(i<0)return false;selector->setCurrentIndex(i);auto m=selectedMetrics();if(!m)return false;
     auto unit=vectors[i].toObject().value("unit").toString();if(unit!=(k==0?"V":"A"))return false;
     if(dc){const double expected=k==0?8.0:-.004;if(m->acRms!=0||std::abs(m->mean-expected)>1e-9||std::abs(m->rms-std::abs(expected))>1e-9||m->frequency)return false;}
     else {double amplitude=k==0?2.0:.002;if(std::abs(m->acRms-amplitude/std::sqrt(2.0))>amplitude*.001||std::abs(m->mean)>amplitude*.001||std::abs(m->rms-amplitude/std::sqrt(2.0))>amplitude*.001||std::abs((m->max-m->min)-2*amplitude)>amplitude*.002||!m->frequency||std::abs(*m->frequency-1000)>1)return false;}
     std::fprintf(stdout,"Meter %s mean=%.12g rms=%.12g peak-to-peak=%.12g frequency=%.12g\n",qPrintable(expectedNames[k]),m->mean,m->rms,m->max-m->min,m->frequency.value_or(0));
   }return true;
 }
 bool checkDualChannel(){
   if(!resultSourceIdentity().isEmpty()||selectVerifiedVoltageTrace("unrelated","v(in)",1)||selectVerifiedVoltageTrace("","v(in)",1))return false;
   sourceIdentity="test-deck";if(!selectVerifiedVoltageTrace("test-deck","v(in)",1)||selectVerifiedVoltageTrace("other-deck","v(in)",1))return false;
   invalidateSourceIdentity();if(selectVerifiedVoltageTrace("test-deck","v(in)",1))return false;
   const auto initial=selector->currentIndex();
   if(selectVoltageTrace("missing-node",1)||selectVoltageTrace("v(in)",3)||selector->currentIndex()!=initial)return false;
   if(!selectVoltageTrace("v(in)",1)||selector->currentIndex()!=selector->findText("v(in)",Qt::MatchFixedString))return false;
   selector->setCurrentIndex(initial);
   if(analysis!="transient"||channelB->count()!=2||plot->points.size()!=3)return false;
   if(engineeringValue(.00099999999999,"s")!="1 ms")return false;
   plot->resize(640,300);auto a=plot->graphArea();if(plot->sampleAt(a.left())!=0||plot->sampleAt(a.right())!=2||plot->sampleAt(a.left()-1)!=-1)return false;
   channelB->setCurrentIndex(1);if(plot->second.size()!=3||plot->second[1]!=QPointF(.001,2))return false;
   cursorControl->setValue(1);if(!measurement->text().contains("CH2"))return false;
   zoomControl->setValue(2);if(plot->zoom!=2)return false;
   selector->setCurrentIndex(3);if(!plot->second.isEmpty()||channelB->isEnabled())return false;
   separateScale->setChecked(true);if(!plot->independent||channelB->count()!=3)return false;
   channelB->setCurrentIndex(channelB->findData(1));if(plot->second.size()!=3||plot->second[1]!=QPointF(.001,4)||plot->secondLabel!="v(in) [V]")return false;
   resize(800,750);layout()->invalidate();layout()->activate();QPixmap rendered(plot->size());plot->render(&rendered);
   separateScale->setChecked(false);if(plot->independent||!plot->second.isEmpty()||channelB->isEnabled())return false;
   auto* details=findChild<QPushButton*>("scopeMeasurementsToggle");auto* readings=findChild<QWidget*>("scopeMeasurements");auto* fit=findChild<QPushButton*>("scopeFitSignals");
   if(!details||!readings||!fit)return false;
   details->setChecked(false);if(!readings->isHidden())return false;
   details->setChecked(true);if(readings->isHidden())return false;
   fit->click();if(plot->zoom!=1||plot->pan!=.5)return false;
   auto* expand=findChild<QPushButton*>("scopeExpand");if(!expand)return false;
   bool expandedOk=false;QTimer::singleShot(0,this,[&]{auto* dialog=findChild<QDialog*>("expandedScopeDialog");if(!dialog)return;auto* copy=dynamic_cast<ResultPlot*>(dialog->findChild<QWidget*>("expandedScopePlot"));expandedOk=copy&&copy->points==plot->points&&copy->second==plot->second&&copy->cursor==plot->cursor&&copy->zoom==plot->zoom;if(expandedOk&&copy->cursorPicked){copy->cursorPicked(0);expandedOk=plot->cursor==0&&copy->cursor==0;}dialog->reject();});expand->click();if(!expandedOk||findChild<QDialog*>("expandedScopeDialog"))return false;
   return true;
 }
 int plottedCount()const{return plot->points.size();}
};
