#pragma once
#include <QWidget>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QPainter>
#include <QSet>
#include <QStringList>
#include <QVector>
#include <QPainterPath>
#include <QComboBox>
#include <QLabel>
#include <QVBoxLayout>
#include <cmath>
#include <limits>
#include <algorithm>

class ResultPlot : public QWidget {
public:
 QVector<QPointF> points;
 QString xLabel, yLabel;
 explicit ResultPlot(QWidget *parent=nullptr):QWidget(parent){setMinimumHeight(180);}
 void paintEvent(QPaintEvent *) override {
   QPainter p(this); p.fillRect(rect(),palette().base()); p.setPen(palette().text().color());
   if(points.isEmpty()){p.drawText(rect(),Qt::AlignCenter,"No structured results loaded");return;}
   QRectF area(70,20,width()-95,height()-65);
   if(area.width()<10||area.height()<10)return;
   double xmin=points.first().x(),xmax=xmin,ymin=points.first().y(),ymax=ymin;
   for(const auto &v:points){xmin=std::min(xmin,v.x());xmax=std::max(xmax,v.x());ymin=std::min(ymin,v.y());ymax=std::max(ymax,v.y());}
   if(xmin==xmax){xmin-=1;xmax+=1;} if(ymin==ymax){ymin-=1;ymax+=1;}
   if(!std::isfinite(xmax-xmin)||!std::isfinite(ymax-ymin))return;
   p.drawRect(area);
   for(int i=0;i<=4;++i){
     double f=i/4.0; auto x=area.left()+f*area.width(),y=area.bottom()-f*area.height();
     p.setPen(palette().mid().color());p.drawLine(QPointF(x,area.top()),QPointF(x,area.bottom()));p.drawLine(QPointF(area.left(),y),QPointF(area.right(),y));
     p.setPen(palette().text().color());p.drawText(QRectF(x-32,area.bottom()+2,64,18),Qt::AlignCenter,QString::number(xmin+f*(xmax-xmin),'g',4));
     p.drawText(QRectF(0,y-9,65,18),Qt::AlignRight|Qt::AlignVCenter,QString::number(ymin+f*(ymax-ymin),'g',4));
   }
   p.drawText(QRectF(area.left(),area.bottom()+24,area.width(),20),Qt::AlignCenter,xLabel);
   p.drawText(QRectF(area.left(),0,area.width(),18),Qt::AlignCenter,yLabel);
   QPainterPath path;bool first=true;
   for(const auto &v:points){QPointF q(area.left()+(v.x()-xmin)/(xmax-xmin)*area.width(),area.bottom()-(v.y()-ymin)/(ymax-ymin)*area.height());if(first){path.moveTo(q);first=false;}else path.lineTo(q);}
   p.setPen(QPen(palette().highlight().color(),2));p.setRenderHint(QPainter::Antialiasing);p.drawPath(path);
   if(points.size()==1)p.drawEllipse(path.currentPosition(),3,3);
 }
};

class ResultPanel : public QWidget {
 QJsonArray vectors; QString analysis, representation; int count=0;
 QComboBox *selector; QLabel *info; ResultPlot *plot;
 static bool sample(const QJsonValue &v,bool complex,double &out,bool magnitude=true){
   if(!complex){if(!v.isDouble())return false;out=v.toDouble();}
   else {auto a=v.toArray();if(a.size()!=2||!a[0].isDouble()||!a[1].isDouble())return false;out=magnitude?std::hypot(a[0].toDouble(),a[1].toDouble()):a[0].toDouble();}
   return std::isfinite(out);
 }
 void refresh(){
   plot->points.clear();int i=selector->currentIndex();if(i<0||i>=vectors.size()){plot->update();return;}
   const auto v=vectors[i].toObject();auto ys=v.value("samples").toArray();bool cx=representation=="complex_pair";
   bool axis=analysis=="ac"||analysis=="transient"||analysis=="dc_sweep";
   auto xs=vectors[0].toObject().value("samples").toArray();
   for(int j=0;j<count;++j){double x=j,y=0;if(axis&&!sample(xs[j],cx,x,false))return;if(!sample(ys[j],cx,y))return;plot->points.append(QPointF(x,y));}
   plot->xLabel=axis?vectors[0].toObject().value("name").toString()+" ["+vectors[0].toObject().value("unit").toString()+"]":"Sample index";
   plot->yLabel=v.value("name").toString()+" ["+v.value("unit").toString()+"]"+(cx?" magnitude":"");
   plot->update();
 }
public:
 explicit ResultPanel(QWidget *parent=nullptr):QWidget(parent){
   auto *l=new QVBoxLayout(this);info=new QLabel("Load a validated result JSON file.");selector=new QComboBox;plot=new ResultPlot;
   l->addWidget(info);l->addWidget(selector);l->addWidget(plot);connect(selector,&QComboBox::currentIndexChanged,this,[this]{refresh();});
 }
 bool load(const QString &file,QString &error){
   QFile f(file);if(!f.open(QIODevice::ReadOnly)||f.size()>64*1024*1024){error="Cannot read result or file too large";return false;}
   auto bytes=f.read(64*1024*1024+1);if(bytes.size()>64*1024*1024){error="File exceeds limit";return false;}
   QJsonParseError pe;auto doc=QJsonDocument::fromJson(bytes,&pe);auto o=doc.object();
   auto a=o.value("vectors").toArray();auto an=o.value("analysis").toString();auto rep=o.value("representation").toString();int n=o.value("point_count").toInt(-1);
   if(pe.error!=QJsonParseError::NoError||o.value("schema_version").toInt()!=1||n<1||a.isEmpty()||a.size()>256||qint64(n)*a.size()>1000000||
      (rep!="real"&&rep!="complex_pair")||(!QStringList{"dc_op","dc_sweep","ac","transient"}.contains(an))){error="Invalid result schema";return false;}
   QSet<QString> names;for(const auto &item:a){auto v=item.toObject();auto name=v.value("name").toString();auto samples=v.value("samples").toArray();if(name.isEmpty()||names.contains(name.toLower())||samples.size()!=n){error="Invalid vector";return false;}names.insert(name.toLower());for(const auto &value:samples){double z;if(!sample(value,rep=="complex_pair",z)){error="Invalid sample";return false;}}}
   vectors=a;analysis=an;representation=rep;count=n;selector->blockSignals(true);selector->clear();
   for(const auto &item:a)selector->addItem(item.toObject().value("name").toString());
   selector->setCurrentIndex(a.size()>1?1:0);selector->blockSignals(false);info->setText(QString("%1 — %2 points").arg(an).arg(n));refresh();return true;
 }
 void clear(){vectors=QJsonArray();count=0;selector->clear();plot->points.clear();plot->update();info->setText("No current result");}
 int plottedCount()const{return plot->points.size();}
};
