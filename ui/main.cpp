#include <QApplication>
#include <QCryptographicHash>
#include <QPalette>
#include <QSettings>
#include <QActionGroup>
#include <QStyleFactory>
#include <QMainWindow>
#include <QStackedWidget>
#include <QToolBar>
#include <QDockWidget>
#include <QStatusBar>
#include <QStyle>
#include <QFont>
#include <QEvent>
#include <QAbstractButton>
#include <utility>
#include <vector>
#include <QScrollArea>
#include <QScreen>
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
#include "help_dialog.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include "run_log.h"
#include "project.h"
#include "component_dialog.h"
#include "schematic_editor.h"
#include "generator_dialog.h"
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
int main(int argc,char** argv){
 QApplication app(argc,argv); QMainWindow win; win.setWindowTitle("ElectroLab Studio | V0.4.2 development");
 auto* helpMenu=win.menuBar()->addMenu("&Help");auto* helpAction=helpMenu->addAction("User guide");helpAction->setShortcut(QKeySequence::HelpContents);QObject::connect(helpAction,&QAction::triggered,&win,[&win]{HelpUi::show(&win);});auto* aboutAction=helpMenu->addAction("About ElectroLab");QObject::connect(aboutAction,&QAction::triggered,&win,[&win]{HelpUi::show(&win,7);});
 auto *panel=new QWidget; auto *layout=new QVBoxLayout(panel); auto *status=new QLabel("Select a trusted SPICE netlist or Qucs-S schematic.");
 auto *log=new QPlainTextEdit; log->setReadOnly(true); log->setMaximumBlockCount(5000); auto *run=new QPushButton("Run SPICE / Qucs-S circuit"); auto *stop=new QPushButton("Stop"); stop->setEnabled(false);
 layout->addWidget(status); layout->addWidget(run); layout->addWidget(stop);
 auto *catalogButton=new QPushButton("Component catalog");layout->addWidget(catalogButton);QObject::connect(catalogButton,&QPushButton::clicked,&win,[&win]{showComponentCatalog(&win);});
 auto *openResults=new QPushButton("Open structured results (JSON)"); auto *results=new ResultPanel;
 layout->addWidget(openResults);layout->addWidget(results);layout->addWidget(log);auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setWidget(panel);auto* workspaceHost=new QStackedWidget;workspaceHost->addWidget(scroll);win.setCentralWidget(workspaceHost);log->setMinimumHeight(90);log->setMaximumHeight(150);
 QObject::connect(openResults,&QPushButton::clicked,[=,&win]{auto f=QFileDialog::getOpenFileName(&win,"Open results",{},"JSON (*.json)");if(f.isEmpty())return;QString error;if(!results->load(f,error)){status->setText(error);QMessageBox::warning(&win,"Invalid results",error);}else status->setText("Structured results loaded.");});
 const auto initialArgs=app.arguments();const int ri=initialArgs.indexOf("--results-test");const int aci=initialArgs.indexOf("--ac-controls-test");
 if(aci>=0){if(aci+1>=initialArgs.size())return 2;QString error;return results->load(initialArgs.at(aci+1),error)&&results->checkAcControls()?0:1;}
 if(ri>=0){if(ri+1>=initialArgs.size())return 2;QString error;if(!results->load(initialArgs.at(ri+1),error)){std::fprintf(stderr,"%s\n",qPrintable(error));return 1;}return results->plottedCount()==2?0:1;}
 QTemporaryDir workspace;
 if(!workspace.isValid())return 4;
 auto *converter=new QProcess(&win); auto *convertTimer=new QTimer(&win);convertTimer->setSingleShot(true);
 auto *structured=new QPushButton("Run structured reference circuit");layout->insertWidget(2,structured);
 auto *projectLabel=new QLabel("No project open");auto *newProject=new QPushButton("Create project");auto *openProject=new QPushButton("Open project");auto *runProject=new QPushButton("Run project");runProject->setEnabled(false);
 auto *projectRow=new QHBoxLayout;projectRow->addWidget(newProject);projectRow->addWidget(openProject);projectRow->addWidget(runProject);layout->insertWidget(0,projectLabel);layout->insertLayout(1,projectRow);
 QString projectPath;Project::Data project;
 bool structuredRun=false, cancelled=false;QString rawPath, structuredSource;
 auto *exporter=new QProcess(&win); exporter->setProcessChannelMode(QProcess::MergedChannels);
 auto *exportTimer=new QTimer(&win);exportTimer->setSingleShot(true);
 bool exportCancelled=false;
 bool nativeRun=false;
 QString deck;
 const QString workspacePath=workspace.path();
 auto *p=new QProcess(&win); p->setProcessChannelMode(QProcess::MergedChannels); auto *timer=new QTimer(&win); timer->setSingleShot(true);
 QObject::connect(p,&QProcess::readyReadStandardOutput,[=]{RunLog::drain(log,p);});
 const auto args=app.arguments(); const int testIndex=args.indexOf("--simulate-test"); const int schematicTestIndex=args.indexOf("--schematic-export-test"); const bool exportTest=schematicTestIndex>=0; const bool testMode=testIndex>=0; const int structuredIndex=args.indexOf("--structured-test");const bool structuredTest=structuredIndex>=0;const int meterIndex=args.indexOf("--meter-test");const bool meterTest=meterIndex>=0;
 auto reset=[=,&projectPath]{newProject->setEnabled(true);openProject->setEnabled(true);runProject->setEnabled(!projectPath.isEmpty());timer->stop();exportTimer->stop();convertTimer->stop();run->setEnabled(true);structured->setEnabled(true);openResults->setEnabled(true);stop->setEnabled(false);};
 QObject::connect(converter,&QProcess::finished,[=,&app,&cancelled,&rawPath,&structuredSource](int code,QProcess::ExitStatus state){convertTimer->stop();QString error;bool ok=false;if(!cancelled&&code==0&&state==QProcess::NormalExit){auto output=converter->readAllStandardOutput();QFile json(rawPath+".json");if(output.size()<=64*1024*1024&&json.open(QIODevice::WriteOnly)&&json.write(output)==output.size()&&json.flush()){json.close();ok=results->load(json.fileName(),error,structuredSource);}}if(!ok)RunLog::append(log,"\nStructured result rejected: "+error+" "+QString::fromLocal8Bit(converter->readAllStandardError().right(16384)));reset();status->setText(ok?"Structured results loaded.":"Structured conversion failed or cancelled.");if(meterTest){const auto kind=args.value(meterIndex+2);app.exit(ok&&(kind=="dc"||kind=="sine")&&results->checkMeterReference(kind=="dc")?0:1);return;}if(structuredTest){bool countOk=false;int expected=args.value(structuredIndex+2).toInt(&countOk);app.exit(ok&&countOk&&results->plottedCount()==expected?0:1);}});
 QObject::connect(converter,&QProcess::errorOccurred,[=,&app](QProcess::ProcessError e){if(e==QProcess::FailedToStart){reset();status->setText("Cannot start Python result converter: "+converter->errorString());if(structuredTest||meterTest)app.exit(2);}});
 QObject::connect(convertTimer,&QTimer::timeout,[=,&cancelled]{cancelled=true;converter->kill();});
 QObject::connect(converter,&QProcess::readyReadStandardOutput,[=,&cancelled]{if(converter->bytesAvailable()>64*1024*1024){cancelled=true;converter->kill();}});
 QObject::connect(converter,&QProcess::readyReadStandardError,[=]{RunLog::append(log,QString::fromLocal8Bit(converter->readAllStandardError().right(16384)));});
 QObject::connect(p,&QProcess::finished,[=,&app,&nativeRun,&deck,&structuredRun,&rawPath,&cancelled](int code,QProcess::ExitStatus s){
   RunLog::drain(log,p);
   if(nativeRun && !cancelled && s==QProcess::NormalExit && code==0){
     QDir resultDir(QFileInfo(deck).absolutePath());
     const auto files=resultDir.entryInfoList({"spice4qucs.*.print"},QDir::Files|QDir::NoSymLinks,QDir::Name);
     int shown=0;
     for(const auto &file:files){
       if(shown++>=10){log->appendPlainText("Additional result files omitted.");break;}
       QFile input(file.absoluteFilePath());
       if(input.open(QIODevice::ReadOnly)){
         log->appendPlainText(QString("\n--- %1 ---").arg(file.fileName()));
         RunLog::append(log,QString::fromLocal8Bit(input.read(262144)));
         if(!input.atEnd())log->appendPlainText("[Result display truncated]");
       }
     }
     if(files.isEmpty())log->appendPlainText("No Qucs-S print results found; inspect engine output.");
   }
   if(structuredRun){
     timer->stop();
     if(cancelled||s!=QProcess::NormalExit||code!=0||!QFileInfo(rawPath).isFile()||QFileInfo(rawPath).isSymLink()){reset();status->setText("Structured simulation failed or produced no rawfile.");if(structuredTest||meterTest)app.exit(1);return;}
     const auto python=qEnvironmentVariable("ELECTROLAB_PYTHON",
#ifdef Q_OS_WIN
       "python.exe"
#else
       "python3"
#endif
     );
     const auto script=QDir(QCoreApplication::applicationDirPath()).filePath("spice_results.py");
     status->setText("Validating structured results...");converter->start(python,{script,rawPath});convertTimer->start(15000);return;
   }
   reset();if(testMode){ const auto result=log->toPlainText(); const auto m=QRegularExpression(R"(v\(out\)\s*=\s*([+\-0-9.eE]+))").match(result); bool ok=false; const double v=m.captured(1).toDouble(&ok); std::fprintf(stdout,"%s\n",qPrintable(result)); app.exit(s==QProcess::NormalExit && code==0 && ok && qAbs(v-8.0)<1e-6?0:1); } status->setText(!cancelled&&s==QProcess::NormalExit && code==0?"Process completed; inspect results.":"Simulation failed or stopped.");});
 QObject::connect(p,&QProcess::errorOccurred,[=,&app](QProcess::ProcessError e){status->setText(p->errorString());if(e==QProcess::FailedToStart){reset();if(testMode||structuredTest||meterTest)app.exit(2);}});
 auto cancel=[=,&exportCancelled,&cancelled]{cancelled=true;if(converter->state()!=QProcess::NotRunning){converter->kill();stop->setEnabled(false);return;} if(exporter->state()!=QProcess::NotRunning){exportCancelled=true;exporter->kill();stop->setEnabled(false);status->setText("Export cancellation requested...");return;} if(p->state()!=QProcess::NotRunning){p->write("cancel\n");stop->setEnabled(false);status->setText("Cancellation requested...");} };
 QObject::connect(exportTimer,&QTimer::timeout,cancel); QObject::connect(timer,&QTimer::timeout,cancel); QObject::connect(stop,&QPushButton::clicked,cancel);
 QObject::connect(&app,&QCoreApplication::aboutToQuit,[=,&exportCancelled]{if(converter->state()!=QProcess::NotRunning){converter->kill();converter->waitForFinished(2000);}if(exporter->state()!=QProcess::NotRunning){exportCancelled=true;exporter->kill();exporter->waitForFinished(2000);}if(p->state()!=QProcess::NotRunning){p->write("cancel\n");p->waitForBytesWritten(1000);if(!p->waitForFinished(5000)){p->kill();p->waitForFinished(1000);}}});
 auto simulate=[=](const QString &f){if(f.isEmpty())return;newProject->setEnabled(false);openProject->setEnabled(false);runProject->setEnabled(false);run->setEnabled(false);structured->setEnabled(false);openResults->setEnabled(false);stop->setEnabled(true);status->setText("Running...");
#ifdef Q_OS_WIN
 const QString exe="electrolab-core.exe";
 const QString defaultEngine="ngspice_con.exe";
#else
 const QString exe="electrolab-core";
 const QString defaultEngine="ngspice";
#endif
 auto core=qEnvironmentVariable("ELECTROLAB_CORE",QDir(QCoreApplication::applicationDirPath()).filePath(exe)); auto engine=qEnvironmentVariable("ELECTROLAB_NGSPICE",defaultEngine); p->setWorkingDirectory(QFileInfo(f).absolutePath()); p->start(core,{engine,QFileInfo(f).absoluteFilePath()});timer->start(31000);};
 QObject::connect(exporter,&QProcess::readyReadStandardOutput,[=]{RunLog::drain(log,exporter);});
 QObject::connect(exporter,&QProcess::errorOccurred,[=,&app](QProcess::ProcessError e){if(e==QProcess::FailedToStart){reset();status->setText(exporter->errorString());if(exportTest||testMode)app.exit(2);}});
 QObject::connect(exporter,&QProcess::finished,[=,&app,&exportCancelled,&deck](int code,QProcess::ExitStatus result){
   exportTimer->stop();
   if(exportCancelled||result!=QProcess::NormalExit||code!=0||QFileInfo(deck).size()<=0){reset();status->setText("Schematic export failed or cancelled.");if(exportTest||testMode)app.exit(1);return;}
   if(exportTest){const auto dest=args.value(schematicTestIndex+2);reset();app.exit(!dest.isEmpty()&&QFile::copy(deck,dest)?0:1);return;}
   simulate(deck);
 });
 auto start=[=,&exportCancelled,&app,&nativeRun,&deck,&structuredRun,&cancelled](const QString &f){
   if(f.isEmpty()||p->state()!=QProcess::NotRunning||converter->state()!=QProcess::NotRunning||exporter->state()!=QProcess::NotRunning)return;
   log->clear();results->clear();structuredRun=false;cancelled=false;
   nativeRun=QFileInfo(f).suffix().compare("sch",Qt::CaseInsensitive)==0;
   if(!nativeRun){if(exportTest){app.exit(2);return;}simulate(f);return;}
   exportCancelled=false;
   const QString runPath=QDir(workspacePath).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces));
   if(!QDir().mkpath(runPath)){status->setText("Cannot create run directory.");if(exportTest||testMode)app.exit(2);return;}
   deck=QDir(runPath).filePath("export.cir");
   newProject->setEnabled(false);openProject->setEnabled(false);runProject->setEnabled(false);run->setEnabled(false);structured->setEnabled(false);openResults->setEnabled(false);stop->setEnabled(true);status->setText("Exporting trusted Qucs-S schematic...");
   const QString editor=qEnvironmentVariable("ELECTROLAB_QUCS",QStandardPaths::findExecutable("qucs-s"));
   exporter->setWorkingDirectory(QFileInfo(f).absolutePath());
   exporter->start(editor,{"-n","--ngspice","-i",QFileInfo(f).absoluteFilePath(),"-o",deck});exportTimer->start(60000);
 };
 QObject::connect(run,&QPushButton::clicked,[=,&win]{start(QFileDialog::getOpenFileName(&win,"Select trusted circuit",{},"Circuits (*.cir *.sp *.net *.ckt *.sch)"));});
 auto startStructured=[=,&app,&structuredRun,&nativeRun,&rawPath,&cancelled,&structuredSource](const QString &f){
   if(f.isEmpty()||p->state()!=QProcess::NotRunning||converter->state()!=QProcess::NotRunning||exporter->state()!=QProcess::NotRunning)return;
   results->invalidateSourceIdentity();structuredSource.clear();
   log->clear();cancelled=false;structuredRun=true;nativeRun=false;
   const auto folder=QDir(workspacePath).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces));
   if(!QDir().mkpath(folder)||!QFile::copy(f,QDir(folder).filePath("input.cir"))){status->setText("Cannot stage reference circuit; previous result retained.");if(structuredTest||meterTest)app.exit(2);return;}
   QFile staged(QDir(folder).filePath("input.cir"));QCryptographicHash hash(QCryptographicHash::Sha256);
   structuredSource.clear();if(staged.open(QIODevice::ReadOnly)&&hash.addData(&staged))structuredSource=QString::fromLatin1(hash.result().toHex());staged.close();
   rawPath=QDir(folder).filePath("result.raw");simulate(QDir(folder).filePath("input.cir"));
 };
 QObject::connect(structured,&QPushButton::clicked,[=,&win]{const auto f=QFileDialog::getOpenFileName(&win,"Trusted self-contained deck writing result.raw",{},"SPICE (*.cir)");startStructured(f);});
 auto *generatorButton=new QPushButton("Function generator");layout->insertWidget(layout->indexOf(openResults),generatorButton);
 QObject::connect(generatorButton,&QPushButton::clicked,[=,&win]{if(p->state()!=QProcess::NotRunning||converter->state()!=QProcess::NotRunning||exporter->state()!=QProcess::NotRunning){status->setText("Wait for the active simulation to finish.");return;}showGenerator(&win,startStructured);});
 auto *nativeEditor=new QPushButton("Native schematic editor (DC / transient experimental)");layout->insertWidget(4,nativeEditor);
 QObject::connect(nativeEditor,&QPushButton::clicked,[=,&win]{if(p->state()!=QProcess::NotRunning||converter->state()!=QProcess::NotRunning||exporter->state()!=QProcess::NotRunning){status->setText("Wait for the active simulation to finish.");return;}if(workspaceHost->currentWidget()!=scroll)return;nativeEditor->setEnabled(false);SchematicUi::showEditor(&win,startStructured,{results,layout,status,stop,[=]{return p->state()!=QProcess::NotRunning||converter->state()!=QProcess::NotRunning||exporter->state()!=QProcess::NotRunning||stop->isEnabled();},[=](const QString& identity,const QString& trace,int channel){return results->selectVerifiedVoltageTrace(identity,trace,channel);}},workspaceHost);nativeEditor->setEnabled(true);});
 auto acceptProject=[=,&projectPath,&project](const QString &path,const Project::Data &data){projectPath=path;project=data;projectLabel->setText("Project: "+data.name+" | "+data.circuit);runProject->setEnabled(true);};
 QObject::connect(openProject,&QPushButton::clicked,[=,&win]{auto path=QFileDialog::getOpenFileName(&win,"Open ElectroLab project",{},"ElectroLab (*.elproj)");if(path.isEmpty())return;Project::Data data;QString error;if(Project::load(path,data,error))acceptProject(path,data);else status->setText(error);});
 QObject::connect(newProject,&QPushButton::clicked,[=,&win]{auto path=QFileDialog::getSaveFileName(&win,"Create ElectroLab project",{},"ElectroLab (*.elproj)");if(path.isEmpty())return;if(!path.endsWith(".elproj",Qt::CaseInsensitive))path+=".elproj";if(QFileInfo::exists(path)){status->setText("Choose a new project filename; existing project not overwritten.");return;}
   auto circuit=QFileDialog::getOpenFileName(&win,"Select circuit within project directory",QFileInfo(path).absolutePath(),"Circuits (*.cir *.sp *.net *.ckt *.sch)");if(circuit.isEmpty())return;bool ok=false;auto name=QInputDialog::getText(&win,"Project name","Name",QLineEdit::Normal,QFileInfo(path).completeBaseName(),&ok);if(!ok)return;
   auto mode=QInputDialog::getItem(&win,"Simulation mode","Mode",{"normal","structured"},0,false,&ok);if(!ok)return;
   Project::Data data{name,QFileInfo(path).absoluteDir().relativeFilePath(circuit),mode};QString error;if(Project::save(path,data,error))acceptProject(path,data);else status->setText(error);
 });
 QObject::connect(runProject,&QPushButton::clicked,[=,&projectPath,&project]{QString error;if(!Project::validate(projectPath,project,error)){status->setText(error);return;}auto path=QFileInfo(projectPath).absoluteDir().filePath(project.circuit);if(project.mode=="structured")startStructured(path);else start(path);});
 if(meterTest){if(meterIndex+2>=args.size())return 2;QTimer::singleShot(0,&app,[=]{startStructured(args.at(meterIndex+1));});QTimer::singleShot(55000,&app,[&app]{app.exit(3);});}
 if(structuredTest){if(structuredIndex+2>=args.size())return 2;QTimer::singleShot(0,&app,[=]{startStructured(args.at(structuredIndex+1));});QTimer::singleShot(55000,&app,[&app]{app.exit(3);});}
 if(exportTest){if(schematicTestIndex+2>=args.size())return 2;QTimer::singleShot(0,&app,[=]{start(args.at(schematicTestIndex+1));});QTimer::singleShot(70000,&app,[&app]{app.exit(3);});}
 if(testMode){if(testIndex+1>=args.size())return 2;QTimer::singleShot(0,&app,[=]{start(args.at(testIndex+1));});QTimer::singleShot(100000,&app,[&app]{app.exit(3);});}
 // Keep existing button handlers and enabled-state logic as the single source of truth.
 auto* fileMenu=new QMenu("&File",win.menuBar());win.menuBar()->insertMenu(helpMenu->menuAction(),fileMenu);
 auto* viewMenu=new QMenu("&View",win.menuBar());win.menuBar()->insertMenu(helpMenu->menuAction(),viewMenu);
 QSettings appearance("ElectroLab","Studio");
 const QPalette nativePalette=app.palette();
 auto* themeMenu=viewMenu->addMenu("Appearance");
 auto* themeGroup=new QActionGroup(&win);themeGroup->setExclusive(true);
 auto applyTheme=[&](const QString& theme){
  QPalette p=nativePalette;
  if(theme=="dark"||theme=="light"){
   const bool dark=theme=="dark";
   p.setColor(QPalette::Window,QColor(dark?"#202b39":"#edf2f6"));
   p.setColor(QPalette::WindowText,QColor(dark?"#e1eaf2":"#243647"));
   p.setColor(QPalette::Base,QColor(dark?"#151f2b":"#ffffff"));
   p.setColor(QPalette::AlternateBase,QColor(dark?"#263545":"#e3ebf1"));
   p.setColor(QPalette::Text,QColor(dark?"#e1eaf2":"#243647"));
   p.setColor(QPalette::Button,QColor(dark?"#304154":"#dce7ee"));
   p.setColor(QPalette::ButtonText,QColor(dark?"#e1eaf2":"#243647"));
   p.setColor(QPalette::Highlight,QColor("#127c79"));p.setColor(QPalette::HighlightedText,Qt::white);
   p.setColor(QPalette::ToolTipBase,p.color(QPalette::Base));p.setColor(QPalette::ToolTipText,p.color(QPalette::Text));
   for(auto role:{QPalette::WindowText,QPalette::Text,QPalette::ButtonText})p.setColor(QPalette::Disabled,role,QColor(dark?"#8292a3":"#778797"));
  }
  app.setPalette(p);appearance.setValue("theme",theme);
 };
 QString currentTheme=appearance.value("theme","system").toString();
 if(currentTheme!="dark"&&currentTheme!="light")currentTheme="system";
 for(const auto& entry:std::vector<std::pair<QString,QString>>{{"System","system"},{"ElectroLab Light","light"},{"ElectroLab Dark","dark"}}){
  auto* action=themeMenu->addAction(entry.first);action->setCheckable(true);themeGroup->addAction(action);action->setChecked(currentTheme==entry.second);
  QObject::connect(action,&QAction::triggered,&win,[&,theme=entry.second]{applyTheme(theme);});
 }
 applyTheme(currentTheme);

 auto* simulationMenu=new QMenu("&Simulation",win.menuBar());win.menuBar()->insertMenu(helpMenu->menuAction(),simulationMenu);
 auto* instrumentsMenu=new QMenu("&Instruments",win.menuBar());win.menuBar()->insertMenu(helpMenu->menuAction(),instrumentsMenu);
 auto* toolbar=win.addToolBar("Workspace");toolbar->setObjectName("workspaceToolbar");toolbar->setMovable(false);toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
 auto bindAction=[&](QMenu* menu,QPushButton* button,const QString& title,QStyle::StandardPixmap icon,bool inToolbar){
   auto* action=menu->addAction(win.style()->standardIcon(icon),title);
   QObject::connect(action,&QAction::triggered,button,&QPushButton::click);
   if(inToolbar)toolbar->addAction(action);
   return std::pair<QAction*,QPushButton*>{action,button};
 };
 const std::vector<std::pair<QAction*,QPushButton*>> actions={
   bindAction(fileMenu,newProject,"New project",QStyle::SP_FileIcon,true),
   bindAction(fileMenu,openProject,"Open project",QStyle::SP_DialogOpenButton,true),
   bindAction(fileMenu,openResults,"Open results",QStyle::SP_DirOpenIcon,false),
   bindAction(viewMenu,nativeEditor,"Schematic editor",QStyle::SP_FileDialogDetailedView,true),
   bindAction(viewMenu,catalogButton,"Component catalog",QStyle::SP_FileDialogListView,false),
   bindAction(simulationMenu,runProject,"Run project",QStyle::SP_MediaPlay,true),
   bindAction(simulationMenu,run,"Run SPICE / Qucs-S",QStyle::SP_MediaPlay,false),
   bindAction(simulationMenu,structured,"Run reference circuit",QStyle::SP_MediaPlay,false),
   bindAction(simulationMenu,stop,"Stop",QStyle::SP_MediaStop,true),
   bindAction(instrumentsMenu,generatorButton,"Function generator",QStyle::SP_ComputerIcon,true)
 };
 class ActionStateFilter final : public QObject {
 public:
  ActionStateFilter(QAction* a,QPushButton* b):QObject(b),action(a),button(b){button->installEventFilter(this);action->setEnabled(button->isEnabled());}
 protected:
  bool eventFilter(QObject* watched,QEvent* event) override {
   if(watched==button&&event->type()==QEvent::EnabledChange)action->setEnabled(button->isEnabled());
   return QObject::eventFilter(watched,event);
  }
 private: QAction* action; QPushButton* button;
 };
 for(const auto& entry:actions)new ActionStateFilter(entry.first,entry.second);
 // Results remain in their original layout: the schematic dialog temporarily borrows them.
 auto* consoleDock=new QDockWidget("Simulation console",&win);consoleDock->setObjectName("simulationConsole");
 layout->removeWidget(log);log->setMaximumHeight(QWIDGETSIZE_MAX);consoleDock->setWidget(log);win.addDockWidget(Qt::BottomDockWidgetArea,consoleDock);viewMenu->addAction(consoleDock->toggleViewAction());
 auto* navigationDock=new QDockWidget("Workspace navigation",&win);navigationDock->setObjectName("workspaceNavigation");
 auto* navigation=new QWidget;auto* navigationLayout=new QVBoxLayout(navigation);
 layout->removeWidget(projectLabel);navigationLayout->addWidget(projectLabel);projectLabel->setWordWrap(true);
 layout->removeItem(projectRow);delete projectRow;
 for(auto* button:{newProject,openProject,nativeEditor,catalogButton,generatorButton,runProject,run,structured,stop,openResults}){
   layout->removeWidget(button);navigationLayout->addWidget(button);
 }
 navigationLayout->addStretch();navigationDock->setWidget(navigation);win.addDockWidget(Qt::LeftDockWidgetArea,navigationDock);viewMenu->addAction(navigationDock->toggleViewAction());
 auto* resultsHeading=new QLabel("Simulation results");QFont headingFont=resultsHeading->font();headingFont.setBold(true);headingFont.setPointSize(headingFont.pointSize()+3);resultsHeading->setFont(headingFont);layout->insertWidget(0,resultsHeading);
 status->setWordWrap(true);win.statusBar()->showMessage("ElectroLab | DC / transient experimental");
 if(args.contains("--workspace-test")){
  if(win.centralWidget()!=workspaceHost||workspaceHost->currentWidget()!=scroll||win.dockWidgetArea(consoleDock)!=Qt::BottomDockWidgetArea||win.dockWidgetArea(navigationDock)!=Qt::LeftDockWidgetArea||toolbar->actions().size()<5||actions[4].first->isEnabled()!=catalogButton->isEnabled())return 1;
  stop->setEnabled(true);if(!actions[8].first->isEnabled())return 2;stop->setEnabled(false);if(actions[8].first->isEnabled())return 3;
  bool embedded=false;
  QTimer::singleShot(0,&win,[&]{
   auto* editor=workspaceHost->currentWidget();
   embedded=editor!=scroll&&editor->findChild<QWidget*>("schematicCanvas")&&editor->findChild<QWidget*>("componentInspector")&&editor->findChild<QWidget*>("componentLibrary")&&!nativeEditor->isEnabled();
   if(auto* dialog=qobject_cast<QDialog*>(editor))dialog->reject();
  });
  nativeEditor->click();
  if(!embedded||workspaceHost->currentWidget()!=scroll||layout->indexOf(results)<0||!nativeEditor->isEnabled())return 4;
  return 0;
 }
 win.resize(1200,800);win.show(); if(app.arguments().contains("--smoke")) QTimer::singleShot(100,&app,&QApplication::quit); return app.exec();
}
