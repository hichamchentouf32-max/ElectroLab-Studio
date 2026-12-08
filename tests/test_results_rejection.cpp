#include "results.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDebug>
static QJsonObject vector(const char*name,const char*unit,QJsonArray samples){
 return QJsonObject{{"name",name},{"unit",unit},{"samples",samples}};
}
int main(int argc,char**argv){
 QApplication app(argc,argv);QTemporaryDir tmp;if(!tmp.isValid())return 1;
 ResultPanel panel;QString error;const auto path=tmp.filePath("data.json");
 auto load=[&](QJsonObject o){QFile f(path);if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate))return false;auto b=QJsonDocument(o).toJson();if(f.write(b)!=b.size())return false;f.close();error.clear();return panel.load(path,error);};
 QJsonObject good{{"schema_version",1},{"analysis","transient"},{"representation","real"},{"point_count",2},{"vectors",QJsonArray{vector("time","s",{0,1}),vector("v(out)","V",{0,2})}}};
 if(!load(good)||panel.plottedCount()!=2)return 2;
 auto rejects=[&](QJsonObject o,const char*name){if(load(o)||error.isEmpty()||panel.plottedCount()!=2){qCritical()<<"Failed rejection or preservation:"<<name<<error;return false;}return true;};
 auto bad=good;bad["schema_version"]=2;if(!rejects(bad,"schema"))return 3;
 bad=good;bad["point_count"]=3;if(!rejects(bad,"dimensions"))return 4;
 bad=good;bad["analysis"]="dc_op";if(!rejects(bad,"DC count"))return 5;
 bad=good;bad["analysis"]="ac";if(!rejects(bad,"AC representation"))return 6;
 bad=good;bad["vectors"]=QJsonArray{vector("time","V",{0,1}),vector("out","V",{0,2})};if(!rejects(bad,"time units"))return 7;
 bad=good;bad["vectors"]=QJsonArray{vector("time","s",{1,0}),vector("out","V",{0,2})};if(!rejects(bad,"reversed time"))return 8;
 bad=good;bad["vectors"]=QJsonArray{vector("time","s",{0,0}),vector("out","V",{0,2})};if(!rejects(bad,"duplicate time"))return 9;
 bad=good;bad["vectors"]=QJsonArray{vector("time","s",{0,1}),vector("TIME","V",{0,2})};if(!rejects(bad,"duplicate vector"))return 10;
 bad=good;bad["vectors"]=QJsonArray{vector("time","s",{0,1}),vector("out","V",{0,"bad"})};if(!rejects(bad,"numeric type"))return 11;
 bad=good;bad["analysis"]="ac";bad["representation"]="complex_pair";bad["vectors"]=QJsonArray{vector("frequency","Hz",{QJsonArray{0,0},QJsonArray{10,0}}),vector("out","V",{QJsonArray{1,0},QJsonArray{0,1}})};if(!rejects(bad,"zero frequency"))return 12;
 bad=good;bad["schema_version"]=1.5;if(!rejects(bad,"fractional schema"))return 13;
 bad=good;bad["point_count"]=2.5;if(!rejects(bad,"fractional count"))return 14;
 panel.clear();if(panel.plottedCount()!=0)return 15;
 if(!load(good)||panel.plottedCount()!=2)return 16;
 qInfo()<<"Result rejection and recovery checks passed";return 0;
}
