#pragma once
#include "components.h"
#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QRegularExpression>
#include <QLocale>
#include <QClipboard>
#include <QApplication>
#include <QPushButton>
inline void showComponentCatalog(QWidget *parent){
 QDialog d(parent);d.setWindowTitle("ElectroLab component catalog");
 auto *layout=new QVBoxLayout(&d);auto *form=new QFormLayout;
 auto *type=new QComboBox;for(const auto&m:Components::catalog)if(Components::terminals(m)==2)type->addItem(QString::fromLatin1(m.label.data(),int(m.label.size())));
 auto *value=new QLineEdit;auto *a=new QLineEdit("in");auto *b=new QLineEdit("0");auto *id=new QLineEdit("1");auto *unit=new QLabel;auto *preview=new QLineEdit;preview->setReadOnly(true);auto *copy=new QPushButton("Copy SPICE line");auto *help=new QLabel("Ideal passives/sources and illustrative diodes. Diode value is area ratio. Copy the validated instance and required model into a trusted netlist; include each model only once.");help->setWordWrap(true);
 form->addRow("Component",type);form->addRow("Value (SI)",value);form->addRow("Unit",unit);form->addRow("Instance ID",id);form->addRow("Node + / 1",a);form->addRow("Node - / 2",b);form->addRow("SPICE preview",preview);
 layout->addWidget(help);layout->addLayout(form);layout->addWidget(copy);auto *close=new QDialogButtonBox(QDialogButtonBox::Close);layout->addWidget(close);
 auto refresh=[=]{const auto&m=Components::catalog.at(type->currentIndex());bool ok=false,idOk=false;double v=QLocale::c().toDouble(value->text(),&ok);unsigned n=id->text().toUInt(&idOk);
   auto line=ok&&idOk?Components::netlist(m,n,a->text().toStdString(),b->text().toStdString(),v):std::optional<std::string>{};
   preview->setText(line?QString::fromStdString(*line):QString("Invalid parameters or nodes"));copy->setEnabled(line.has_value());};
 auto defaults=[=]{const auto&m=Components::catalog.at(type->currentIndex());unit->setText(QString::fromLatin1(m.unit.data(),int(m.unit.size())));value->setText(QString::number(m.defaultValue,'g',16));refresh();};
 QObject::connect(type,&QComboBox::currentIndexChanged,&d,defaults);for(auto*field:{value,a,b,id})QObject::connect(field,&QLineEdit::textChanged,&d,refresh);
 QObject::connect(copy,&QPushButton::clicked,&d,[=]{if(copy->isEnabled()){auto def=Components::definition(Components::catalog.at(type->currentIndex()));QApplication::clipboard()->setText(preview->text()+(def.empty()?QString():QString("\n")+QString::fromStdString(std::string(def))));}});
 QObject::connect(close,&QDialogButtonBox::rejected,&d,&QDialog::reject);defaults();d.resize(550,300);d.exec();
}
