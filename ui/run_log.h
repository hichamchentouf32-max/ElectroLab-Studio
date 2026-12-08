#pragma once
#include <QPlainTextEdit>
#include <QProcess>
#include <QTextDocument>
#include <QTextCursor>
#include <QByteArray>
#include <QString>
#include <algorithm>
namespace RunLog {
inline constexpr qsizetype maxChars=262144;
inline void append(QPlainTextEdit *log,const QString& text){
 if(text.isEmpty())return;
 auto bounded=text.right(maxChars);
 auto cursor=log->textCursor();cursor.movePosition(QTextCursor::End);cursor.insertText(bounded);
 auto excess=log->document()->characterCount()-1-maxChars;
 if(excess>0){QTextCursor trim(log->document());trim.setPosition(0);trim.setPosition(excess,QTextCursor::KeepAnchor);trim.removeSelectedText();}
 log->moveCursor(QTextCursor::End);
}
inline void drain(QPlainTextEdit *log,QProcess *p){
 auto bytes=p->readAllStandardOutput();append(log,QString::fromLocal8Bit(bytes.right(maxChars*4)));
}
}
