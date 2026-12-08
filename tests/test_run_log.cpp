#include "run_log.h"
#include <QApplication>
#include <QPlainTextEdit>
#include <QDebug>
int main(int argc,char**argv){
 QApplication app(argc,argv);QPlainTextEdit log;
 log.setMaximumBlockCount(5000);
 RunLog::append(&log,QString(900000,'x'));
 if(log.toPlainText().size()>RunLog::maxChars)return 1;
 for(int i=0;i<30;++i)RunLog::append(&log,QString(10000,'y'));
 RunLog::append(&log,"\nFINAL MARKER");
 if(log.toPlainText().size()>RunLog::maxChars||!log.toPlainText().endsWith("FINAL MARKER"))return 2;
 log.clear();RunLog::append(&log,"new simulation");if(log.toPlainText()!="new simulation")return 3;
 qInfo()<<"Bounded log and recovery passed";return 0;
}
