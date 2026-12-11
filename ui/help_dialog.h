#pragma once
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QLineEdit>
#include <QTextBrowser>
#include <QDialogButtonBox>
#include <QLabel>
#include <QSignalBlocker>
#include <QKeySequence>
#include <array>

namespace HelpUi {
struct Topic {const char* title;const char* body;};
inline constexpr std::array<Topic,8> topics{{
 {"Getting started","<p>Open the native schematic editor. Select a component, set its value in SI units, and place it on the canvas. Use Wire to connect explicit pins and Ground to establish a reference. Save an editable .elsch file before closing. Run a DC operating-point simulation to inspect node voltages and source currents.</p>"},
 {"Schematic editor","<p>Use Select / drag to move a component. R rotates the selected component; Escape cancels a pending action. Mouse wheel zooms; middle mouse pans. Undo and Redo restore editing snapshots. Wire crossings do not create junctions. Reference locks protect designators from renumbering, not component deletion. Aliases are descriptive, not SPICE names.</p><p>Use .elsch for editable drawings and .cir for exported SPICE decks. New schema files may not open in older builds.</p>"},
 {"Components and parameters","<p>The native catalog contains resistors, capacitors, inductors, DC voltage and current sources, diodes, LEDs, Zener diodes, NPN, PNP, NMOS and PMOS. Semiconductor models are generic teaching models, not manufacturer-validated parts. Values use SI base units: ohms, farads, henries, volts and amperes where applicable.</p><p>Select a component to edit its value. Configure slider limits containing the current value; releasing the slider applies a change. Keyboard slider changes require Apply value. Digital components, manufacturer import and physical semiconductor simulation are future work.</p>"},
 {"Simulation and live refresh","<p>Choose Run simulation for DC or transient analysis. Transient settings replace one source for the generated deck, not the saved schematic. The generator supports sine, square and triangle signals. Auto-refresh is off by default; after a manual run, enabling it queues a new run after a committed selected-component value change. It does not automatically rerun every topology edit or undo.</p><p>Use Stop to cancel. Only one simulation is accepted at a time. Use only trusted input decks; there is no security sandbox.</p>"},
 {"Virtual instruments","<p>Inspect structured results with CH1 and optional CH2 for supported transient signals. Independent axes allow different units. Use zoom, pan and the sample cursor, or click a plotted sample. DC mean, RMS, AC RMS and frequency estimates are available for applicable signals. Edge-based phase is an estimate, not a Fourier analysis.</p><p>Enable the combined view to see the schematic and results together. Structured reruns retain the last successful results; these may differ from the current schematic. Check run status before interpreting a measurement.</p>"},
 {"Troubleshooting","<p>If a circuit fails, check ground, connections, component values, and engine installation. Inspect the process log. Invalid structured results are rejected. Stop a long run before starting another. Qucs-S external execution requires the installed executable; some Qucs results are console-only.</p><p>Use separately installed Qt, Python, ngspice and Qucs-S as required by the experimental build. The software is not intended for safety-critical design decisions.</p>"},
 {"Keyboard shortcuts","<p>F1: open local help. In the schematic editor, R rotates a selected component, Escape cancels a pending action, and the platform-standard Undo/Redo shortcuts operate on editing history. Use mouse wheel for zoom and middle mouse for pan.</p>"},
 {"About and licenses","<p>ElectroLab Studio V0.4 development. Original application source: GPL-3.0-only. Qt, ngspice, Qucs-S, Python and Rust retain their own licenses. Third-party binary redistribution has not been cleared. No formal release is implied by this development build.</p>"}
}};
class HelpDialog : public QDialog {
 QListWidget* list;QLineEdit* search;QTextBrowser* browser;
public:
 explicit HelpDialog(QWidget* parent=nullptr,int initial=0):QDialog(parent){
  setWindowTitle("ElectroLab Studio — Help");resize(780,530);
  auto* layout=new QVBoxLayout(this);search=new QLineEdit;search->setObjectName("helpSearch");search->setPlaceholderText("Search local help...");layout->addWidget(search);
  auto* row=new QHBoxLayout;list=new QListWidget;list->setObjectName("helpTopics");list->setMinimumWidth(175);browser=new QTextBrowser;browser->setObjectName("helpBody");browser->setOpenExternalLinks(false);row->addWidget(list);row->addWidget(browser,1);layout->addLayout(row,1);
  auto* buttons=new QDialogButtonBox(QDialogButtonBox::Close);layout->addWidget(buttons);connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
  for(const auto& t:topics)list->addItem(QString::fromUtf8(t.title));
  connect(list,&QListWidget::currentRowChanged,this,[this](int i){if(i<0||i>=int(topics.size())){browser->setPlainText("No matching topic.");return;}const auto& t=topics.at(i);browser->setHtml("<h2>"+QString::fromUtf8(t.title)+"</h2>"+QString::fromUtf8(t.body));});
  connect(search,&QLineEdit::textChanged,this,[this](const QString& q){int first=-1;for(int i=0;i<list->count();++i){const auto& t=topics.at(i);bool match=QString::fromUtf8(t.title).contains(q,Qt::CaseInsensitive)||QString::fromUtf8(t.body).contains(q,Qt::CaseInsensitive);list->item(i)->setHidden(!match);if(match&&first<0)first=i;}list->setCurrentRow(first);});
  list->setCurrentRow(initial>=0&&initial<int(topics.size())?initial:0);
 }
};
inline void show(QWidget* parent,int topic=0){HelpDialog dialog(parent,topic);dialog.exec();}
}
