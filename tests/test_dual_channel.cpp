#include "results.h"
#include <QApplication>
#include <QScrollArea>
#include <QDebug>
int main(int argc,char**argv){
 QApplication app(argc,argv);if(argc!=2)return 2;
 QScrollArea scroll;scroll.setWidgetResizable(true);auto* panel=new ResultPanel;scroll.setWidget(panel);auto& p=*panel;
 QString error;if(!p.load(QString::fromLocal8Bit(argv[1]),error)||!p.checkDualChannel())return 1;
 if(engineeringValue(-.004,"A")!="-4 mA"||engineeringValue(.001,"s")!="1 ms"||engineeringValue(1000,"Hz")!="1 kHz"||constantAxisPadding(.002)>=.001)return 3;
 for(auto size:{QSize(800,650),QSize(640,480)}){
  scroll.resize(size);scroll.show();app.processEvents();p.layout()->invalidate();p.layout()->activate();app.processEvents();
  const auto children=p.findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly);
  for(int i=0;i<children.size();++i){
   auto*a=children[i];if(!a->isVisible())continue;
   if(!p.rect().contains(a->geometry())){qWarning()<<"Control outside panel"<<a->metaObject()->className()<<a->geometry()<<p.size();return 5;}
   for(int j=i+1;j<children.size();++j){auto*b=children[j];if(b->isVisible()&&a->geometry().intersects(b->geometry())){qWarning()<<"Result panel controls overlap"<<a->metaObject()->className()<<a->geometry()<<b->metaObject()->className()<<b->geometry()<<"panel"<<p.size()<<"viewport"<<scroll.viewport()->size();return 4;}}
  }
  QPixmap pix(p.size());p.render(&pix);
 }
 p.clear();return p.plottedCount()!=0;
}
