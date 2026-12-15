#pragma once
#include <QDir>
#include <QFileInfo>
#include <QTemporaryFile>
#include <QByteArray>
#include <QString>
namespace DiagnosticReportFile {
// Publish a complete UTF-8 report in its session directory. Never replace
// existing evidence, including when a manually chosen name is reused.
inline bool save(const QString &directory,const QString &name,const QString &report,QString *saved,QString *error)
{
    if(saved)saved->clear();
    if(error)error->clear();
    const QDir dir(directory);
    if(directory.isEmpty()||!dir.exists()||QFileInfo(directory).isSymLink()||
       name.isEmpty()||name==QStringLiteral(".")||name==QStringLiteral("..")||
       name.contains(QLatin1Char('/'))||name.contains(QLatin1Char('\\'))||name.contains(QLatin1Char(':'))||
       QFileInfo(name).fileName()!=name||report.isEmpty())return false;
    QString base=name;
    if(base.endsWith(QStringLiteral(".txt"),Qt::CaseInsensitive))base.chop(4);
    if(base.isEmpty())return false;
    QString target=dir.filePath(base+QStringLiteral(".txt"));
    for(int i=1;QFileInfo::exists(target)||QFileInfo(target).isSymLink();++i)
        target=dir.filePath(base+QLatin1Char('_')+QString::number(i)+QStringLiteral(".txt"));
    QTemporaryFile file(dir.filePath(QStringLiteral(".diagnostic-XXXXXX")));
    if(!file.open()){if(error)*error=file.errorString();return false;}
    QString normalized=report;
    normalized.replace(QStringLiteral("\r\n"),QStringLiteral("\n"));
    normalized.replace(QLatin1Char('\r'),QLatin1Char('\n'));
    normalized.replace(QStringLiteral("\n"),QStringLiteral("\r\n"));
    const QByteArray bytes=normalized.toUtf8();
    if(file.write(bytes)!=bytes.size()||!file.flush()){
        if(error)*error=file.errorString();return false;
    }
    file.close();
    if(!file.rename(target)){if(error)*error=file.errorString();return false;}
    file.setAutoRemove(false);
    if(saved)*saved=target;
    return true;
}
}
