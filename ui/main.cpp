#include <QApplication>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QProcess>
#include <QFileDialog>
#include <QLabel>
#include <QTimer>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <QRegularExpression>
#include <cstdio>
#include <QTemporaryDir>
#include <QFile>
#include <QTextCursor>
#include <QStandardPaths>
#include <QUuid>
#include "results.h"
int main(int argc,char** argv){
 QApplication app(argc,argv); QMainWindow win; win.setWindowTitle("ElectroLab Pro | Engine Console 0.1.2");
 auto *panel=new QWidget; auto *layout=new QVBoxLayout(panel); auto *status=new QLabel("Select a trusted SPICE netlist or Qucs-S schematic.");
 auto *log=new QPlainTextEdit; log->setReadOnly(true); log->setMaximumBlockCount(5000); auto *run=new QPushButton("Run SPICE / Qucs-S circuit"); auto *stop=new QPushButton("Stop"); stop->setEnabled(false);
 layout->addWidget(status); layout->addWidget(run); layout->addWidget(stop);
 auto *openResults=new QPushButton("Open structured results (JSON)"); auto *results=new ResultPanel;
 layout->addWidget(openResults);layout->addWidget(results);layout->addWidget(log);win.setCentralWidget(panel);
 QObject::connect(openResults,&QPushButton::clicked,[=,&win]{auto f=QFileDialog::getOpenFileName(&win,"Open results",{},"JSON (*.json)");if(f.isEmpty())return;QString error;if(!results->load(f,error))status->setText(error);});
 const auto initialArgs=app.arguments();const int ri=initialArgs.indexOf("--results-test");
 if(ri>=0){if(ri+1>=initialArgs.size())return 2;QString error;if(!results->load(initialArgs.at(ri+1),error)){std::fprintf(stderr,"%s\n",qPrintable(error));return 1;}return results->plottedCount()==2?0:1;}
 QTemporaryDir workspace;
 if(!workspace.isValid())return 4;
 auto *exporter=new QProcess(&win); exporter->setProcessChannelMode(QProcess::MergedChannels);
 auto *exportTimer=new QTimer(&win);exportTimer->setSingleShot(true);
 bool exportCancelled=false;
 bool nativeRun=false;
 QString deck;
 const QString workspacePath=workspace.path();
 auto *p=new QProcess(&win); p->setProcessChannelMode(QProcess::MergedChannels); auto *timer=new QTimer(&win); timer->setSingleShot(true);
 QObject::connect(p,&QProcess::readyReadStandardOutput,[=]{log->moveCursor(QTextCursor::End);log->insertPlainText(QString::fromLocal8Bit(p->readAllStandardOutput()));});
 const auto args=app.arguments(); const int testIndex=args.indexOf("--simulate-test"); const int schematicTestIndex=args.indexOf("--schematic-export-test"); const bool exportTest=schematicTestIndex>=0; const bool testMode=testIndex>=0;
 auto reset=[=]{timer->stop();exportTimer->stop();run->setEnabled(true);stop->setEnabled(false);};
 QObject::connect(p,&QProcess::finished,[=,&app,&nativeRun,&deck](int code,QProcess::ExitStatus s){
   log->moveCursor(QTextCursor::End);log->insertPlainText(QString::fromLocal8Bit(p->readAllStandardOutput()));
   if(nativeRun && s==QProcess::NormalExit && code==0){
     QDir resultDir(QFileInfo(deck).absolutePath());
     const auto files=resultDir.entryInfoList({"spice4qucs.*.print"},QDir::Files|QDir::NoSymLinks,QDir::Name);
     int shown=0;
     for(const auto &file:files){
       if(shown++>=10){log->appendPlainText("Additional result files omitted.");break;}
       QFile input(file.absoluteFilePath());
       if(input.open(QIODevice::ReadOnly)){
         log->appendPlainText(QString("\n--- %1 ---").arg(file.fileName()));
         log->appendPlainText(QString::fromLocal8Bit(input.read(262144)));
         if(!input.atEnd())log->appendPlainText("[Result display truncated]");
       }
     }
     if(files.isEmpty())log->appendPlainText("No Qucs-S print results found; inspect engine output.");
   }
   reset();if(testMode){ const auto result=log->toPlainText(); const auto m=QRegularExpression(R"(v\(out\)\s*=\s*([+\-0-9.eE]+))").match(result); bool ok=false; const double v=m.captured(1).toDouble(&ok); std::fprintf(stdout,"%s\n",qPrintable(result)); app.exit(s==QProcess::NormalExit && code==0 && ok && qAbs(v-8.0)<1e-6?0:1); } status->setText(s==QProcess::NormalExit && code==0?"Process completed; inspect results.":"Simulation failed or stopped.");});
 QObject::connect(p,&QProcess::errorOccurred,[=,&app](QProcess::ProcessError e){status->setText(p->errorString());if(e==QProcess::FailedToStart){reset();if(testMode)app.exit(2);}});
 auto cancel=[=,&exportCancelled]{ if(exporter->state()!=QProcess::NotRunning){exportCancelled=true;exporter->kill();stop->setEnabled(false);status->setText("Export cancellation requested...");return;} if(p->state()!=QProcess::NotRunning){p->write("cancel\n");stop->setEnabled(false);status->setText("Cancellation requested...");} };
 QObject::connect(exportTimer,&QTimer::timeout,cancel); QObject::connect(timer,&QTimer::timeout,cancel); QObject::connect(stop,&QPushButton::clicked,cancel);
 QObject::connect(&app,&QCoreApplication::aboutToQuit,[=,&exportCancelled]{if(exporter->state()!=QProcess::NotRunning){exportCancelled=true;exporter->kill();exporter->waitForFinished(2000);}if(p->state()!=QProcess::NotRunning){p->write("cancel\n");p->waitForBytesWritten(1000);if(!p->waitForFinished(5000)){p->kill();p->waitForFinished(1000);}}});
 auto simulate=[=](const QString &f){if(f.isEmpty())return;run->setEnabled(false);stop->setEnabled(true);status->setText("Running...");
#ifdef Q_OS_WIN
 const QString exe="electrolab-core.exe";
 const QString defaultEngine="ngspice_con.exe";
#else
 const QString exe="electrolab-core";
 const QString defaultEngine="ngspice";
#endif
 auto core=qEnvironmentVariable("ELECTROLAB_CORE",QDir(QCoreApplication::applicationDirPath()).filePath(exe)); auto engine=qEnvironmentVariable("ELECTROLAB_NGSPICE",defaultEngine); p->setWorkingDirectory(QFileInfo(f).absolutePath()); p->start(core,{engine,QFileInfo(f).absoluteFilePath()});timer->start(31000);};
 QObject::connect(exporter,&QProcess::readyReadStandardOutput,[=]{log->moveCursor(QTextCursor::End);log->insertPlainText(QString::fromLocal8Bit(exporter->readAllStandardOutput()));});
 QObject::connect(exporter,&QProcess::errorOccurred,[=,&app](QProcess::ProcessError e){if(e==QProcess::FailedToStart){reset();status->setText(exporter->errorString());if(exportTest||testMode)app.exit(2);}});
 QObject::connect(exporter,&QProcess::finished,[=,&app,&exportCancelled,&deck](int code,QProcess::ExitStatus result){
   exportTimer->stop();
   if(exportCancelled||result!=QProcess::NormalExit||code!=0||QFileInfo(deck).size()<=0){reset();status->setText("Schematic export failed or cancelled.");if(exportTest||testMode)app.exit(1);return;}
   if(exportTest){const auto dest=args.value(schematicTestIndex+2);reset();app.exit(!dest.isEmpty()&&QFile::copy(deck,dest)?0:1);return;}
   simulate(deck);
 });
 auto start=[=,&exportCancelled,&app,&nativeRun,&deck](const QString &f){
   if(f.isEmpty()||p->state()!=QProcess::NotRunning||exporter->state()!=QProcess::NotRunning)return;
   log->clear();
   nativeRun=QFileInfo(f).suffix().compare("sch",Qt::CaseInsensitive)==0;
   if(!nativeRun){if(exportTest){app.exit(2);return;}simulate(f);return;}
   exportCancelled=false;
   const QString runPath=QDir(workspacePath).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces));
   if(!QDir().mkpath(runPath)){status->setText("Cannot create run directory.");if(exportTest||testMode)app.exit(2);return;}
   deck=QDir(runPath).filePath("export.cir");
   run->setEnabled(false);stop->setEnabled(true);status->setText("Exporting trusted Qucs-S schematic...");
   const QString editor=qEnvironmentVariable("ELECTROLAB_QUCS",QStandardPaths::findExecutable("qucs-s"));
   exporter->setWorkingDirectory(QFileInfo(f).absolutePath());
   exporter->start(editor,{"-n","--ngspice","-i",QFileInfo(f).absoluteFilePath(),"-o",deck});exportTimer->start(60000);
 };
 QObject::connect(run,&QPushButton::clicked,[=,&win]{start(QFileDialog::getOpenFileName(&win,"Select trusted circuit",{},"Circuits (*.cir *.sp *.net *.ckt *.sch)"));});
 if(exportTest){if(schematicTestIndex+2>=args.size())return 2;QTimer::singleShot(0,&app,[=]{start(args.at(schematicTestIndex+1));});QTimer::singleShot(70000,&app,[&app]{app.exit(3);});}
 if(testMode){if(testIndex+1>=args.size())return 2;QTimer::singleShot(0,&app,[=]{start(args.at(testIndex+1));});QTimer::singleShot(100000,&app,[&app]{app.exit(3);});}
 win.resize(850,540);win.show(); if(app.arguments().contains("--smoke")) QTimer::singleShot(100,&app,&QApplication::quit); return app.exec();
}
