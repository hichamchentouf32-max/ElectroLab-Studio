#pragma once
#include "generator.h"
#include <QDialog>
#include <QFormLayout>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QFileInfo>
#include <QSaveFile>
#include <functional>
inline void showGenerator(QWidget*parent,const std::function<void(QString)>&run){
 QDialog d(parent);d.setWindowTitle("ElectroLab function generator");auto*l=new QFormLayout(&d);
 auto*shape=new QComboBox;shape->addItems({"Sine","Square","Triangle"});l->addRow("Waveform",shape);
 auto field=[&](const char*name,double lo,double hi,double value,int decimals){auto*w=new QDoubleSpinBox;w->setDecimals(decimals);w->setRange(lo,hi);w->setValue(value);l->addRow(name,w);return w;};
 auto*f=field("Frequency (Hz)",.01,1e7,1000,2);auto*a=field("Peak amplitude (V)",.000001,1000,2,6);auto*o=field("Offset (V)",-1000,1000,0,6);auto*duty=field("Square duty (%)",1,99,50,2);duty->setEnabled(false);
 auto*c=new QSpinBox;c->setRange(1,20);c->setValue(5);l->addRow("Cycles",c);
 QObject::connect(shape,&QComboBox::currentIndexChanged,&d,[=](int i){duty->setEnabled(i==1);});
 auto*note=new QLabel("Ideal voltage source with 1 kOhm load. Square rise/fall: 0.1% of period. Save a new SPICE file and simulate.");note->setWordWrap(true);l->addRow(note);
 auto*go=new QPushButton("Save circuit and run");l->addRow(go);QString path;
 QObject::connect(go,&QPushButton::clicked,&d,[&]{auto deck=Generator::deck({static_cast<Generator::Shape>(shape->currentIndex()),f->value(),a->value(),o->value(),duty->value(),unsigned(c->value())});if(!deck){note->setText("Invalid settings.");return;}
 auto p=QFileDialog::getSaveFileName(&d,"New generator circuit",{},"SPICE (*.cir)");if(p.isEmpty())return;if(!p.endsWith(".cir",Qt::CaseInsensitive))p+=".cir";if(QFileInfo::exists(p)){note->setText("Choose a new filename; existing files are not overwritten.");return;}QSaveFile file(p);auto bytes=QByteArray::fromStdString(*deck);if(!file.open(QIODevice::WriteOnly)||file.write(bytes)!=bytes.size()||!file.commit()){note->setText("Cannot save circuit.");return;}path=p;d.accept();});
 if(d.exec()==QDialog::Accepted&&!path.isEmpty())run(path);
}
