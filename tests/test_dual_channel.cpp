#include "results.h"
#include <QApplication>
int main(int argc,char**argv){QApplication app(argc,argv);if(argc!=2)return 2;ResultPanel p;QString error;if(!p.load(QString::fromLocal8Bit(argv[1]),error)||!p.checkDualChannel())return 1;p.clear();return p.plottedCount()!=0;}
