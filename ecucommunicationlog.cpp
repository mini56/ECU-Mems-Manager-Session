#include "ecucommunicationlog.h"
#include "sessionbufferedwriter.h"
#include <QDateTime>
#include <QDir>
#include <QSaveFile>
#include <QFile>
#include <QTemporaryFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUuid>
#include <algorithm>
#include <string>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
namespace {
QString activePath,startStamp,familyName,ecuIdentifier,closedDirectory;
bool sessionConfirmed=false;
// Only the automatic retry chain of an established 2J session can reuse
// its finalized directory. A manual request always starts a new session.
QString retryDirectory;
bool reusedDirectory=false;
QString safe(QString s){
    s=s.trimmed();
    for(QChar &c:s)if(!c.isLetterOrNumber()&&c!=QLatin1Char('-')&&c!=QLatin1Char('_')&&c!=QLatin1Char('.'))
        c=QLatin1Char('-');
    return s.left(80);
}
void setTrace(const QString &path){
#ifdef Q_OS_WIN
    const std::wstring w=path.toStdWString();
    SetEnvironmentVariableW(L"ECU_MEMS_COMM_TRACE_FILE",path.isEmpty()?nullptr:w.c_str());
#else
    if(path.isEmpty())qunsetenv("ECU_MEMS_COMM_TRACE_FILE");
    else qputenv("ECU_MEMS_COMM_TRACE_FILE",QFile::encodeName(path));
#endif
}
QString unique(const QDir &d,const QString &base,const QString &extension=QStringLiteral(".txt")){
    QString p=d.filePath(base+extension);
    for(int i=1;QFileInfo::exists(p);++i)
        p=d.filePath(base+QStringLiteral("_")+QString::number(i)+extension);
    return p;
}
}
QString EcuCommunicationLog::rootDirectory(){
    QString docs=QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if(docs.isEmpty())docs=QDir::homePath();
    return QDir(docs).filePath(QStringLiteral("ECU MEMS Manager/Session"));
}
QString EcuCommunicationLog::legacyDirectory(){
    return QDir::cleanPath(QDir(rootDirectory()).absoluteFilePath(QStringLiteral("../logs")));
}
QString EcuCommunicationLog::currentDirectory(){
    return activePath.isEmpty()?QString():QFileInfo(activePath).absolutePath();
}
QString EcuCommunicationLog::lastDirectory(){return closedDirectory;}
QString EcuCommunicationLog::resolveDirectory(const QString &path){
    if(path.isEmpty())return QString();
    const QFileInfo original(path);
    const QDir root(rootDirectory());
    if(QDir::cleanPath(original.absolutePath())!=QDir::cleanPath(root.absolutePath()))return QString();
    if(original.isDir()&&!original.isSymLink())return original.absoluteFilePath();
    const QStringList matches=root.entryList(QStringList{original.fileName()+QStringLiteral("_*")},QDir::Dirs|QDir::NoDotAndDotDot|QDir::NoSymLinks);
    return matches.size()==1?root.filePath(matches.first()):QString();
}
QString EcuCommunicationLog::saveWorkshopReport(const QString &originTrace,const QString &report){
    // Use the originating trace, not the current connection: retries may
    // reuse the directory, and closure can rename it while a test is open.
    const QFileInfo trace(originTrace);
    const QString name=trace.fileName();
    if(originTrace.isEmpty()||report.isEmpty()||!name.endsWith(QStringLiteral(".txt.part")))return QString();
    const QString directory=resolveDirectory(trace.absolutePath());
    if(directory.isEmpty())return QString();
    const QString target=QDir(directory).filePath(QStringLiteral("Rapport_atelier_")+name.left(name.size()-9)+QStringLiteral(".txt"));
    if(QFileInfo(target).isSymLink())return QString();
    QSaveFile file(target);
    file.setDirectWriteFallback(false);
    if(!file.open(QIODevice::WriteOnly))return QString();
    const QByteArray bytes=report.toUtf8();
    if(file.write(bytes)!=bytes.size()){file.cancelWriting();return QString();}
    return file.commit()?target:QString();
}
bool EcuCommunicationLog::saveAcquisitionResume(const QString &originDirectory,quint64 token,const QString &message){
    const QString directory=resolveDirectory(originDirectory);
    if(directory.isEmpty()||!token||message.isEmpty())return false;
    const QDir dir(directory);
    const QString target=dir.filePath(QStringLiteral("Reprise_acquisitions_%1.txt").arg(token));
    const QFileInfo existing(target);
    if(existing.exists()||existing.isSymLink())return false;
    // Write in the same directory and publish only a complete record.
    // QFile::rename refuses an existing target; preserve earlier evidence.
    QTemporaryFile file(dir.filePath(QStringLiteral(".reprise-XXXXXX")));
    if(!file.open())return false;
    const QByteArray bytes=(QDateTime::currentDateTime().toString(Qt::ISODateWithMs)+
        QStringLiteral(" | INFO | ")+QString(message).replace(QLatin1Char('\n'),QLatin1Char(' '))+
        QStringLiteral("\r\n")).toUtf8();
    if(file.write(bytes)!=bytes.size()||!file.flush())return false;
    file.close();
    if(!file.rename(target))return false;
    file.setAutoRemove(false);
    return true;
}
QFileInfoList EcuCommunicationLog::sessionFiles(const QStringList &filters,const QString &legacy){
    QFileInfoList files;
    const QDir root(rootDirectory());
    for(const QFileInfo &dir:root.entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot|QDir::NoSymLinks)){
        const auto entries=QDir(dir.absoluteFilePath()).entryInfoList(filters,QDir::Files|QDir::NoSymLinks);
        for(const auto &file:entries)files.append(file);
    }
    if(!legacy.isEmpty()){
        const auto entries=QDir(legacy).entryInfoList(filters,QDir::Files|QDir::NoSymLinks);
        for(const auto &file:entries)files.append(file);
    }
    std::sort(files.begin(),files.end(),[](const QFileInfo &a,const QFileInfo &b){
        if(a.lastModified()!=b.lastModified())return a.lastModified()>b.lastModified();
        return a.absoluteFilePath()<b.absoluteFilePath();
    });
    return files;
}
bool EcuCommunicationLog::beginAttempt(bool automaticRetry){
    if(!finish())return false;
    if(!automaticRetry)retryDirectory.clear();
    QDir root(rootDirectory());
    if(!root.exists()&&!root.mkpath(QStringLiteral(".")))return false;
    startStamp=QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss-zzz"));
    const QFileInfo prior(retryDirectory);
    reusedDirectory=automaticRetry&&!retryDirectory.isEmpty()&&prior.isDir()&&!prior.isSymLink()&&
        QDir::cleanPath(prior.absolutePath())==QDir::cleanPath(root.absolutePath());
    if(!reusedDirectory)retryDirectory.clear();
    const QString folder=reusedDirectory?prior.fileName():
        startStamp+QStringLiteral("_")+QUuid::createUuid().toString(QUuid::Id128);
    if(!reusedDirectory&&!root.mkdir(folder))return false;
    const QDir dir(root.filePath(folder));
    familyName=QStringLiteral("ECU-Non-Identifie");ecuIdentifier.clear();
    sessionConfirmed=false;
    // Keep a provisional name during the handshake. On closure preserve both
    // established and unestablished traces under distinct final names.
    activePath=unique(dir,startStamp+QStringLiteral("_ECU-Non-Identifie_Communications_ECU"),QStringLiteral(".txt.part"));
    QFile f(activePath);
    if(!f.open(QIODevice::WriteOnly|QIODevice::NewOnly|QIODevice::Text)){
        activePath.clear();
        if(!reusedDirectory)root.rmdir(folder);
        reusedDirectory=false;return false;
    }
    f.write("# ECU MEMS Manager - journal automatique des communications TX/RX\r\n");
    f.write("# Octets bruts; les echos de cable et ECU sont conserves.\r\n");
    f.close();
    setTrace(activePath);
    note(QStringLiteral("CONNEXION_DEMANDEE"));
    return true;
}
void EcuCommunicationLog::confirmSession(){
    if(!activePath.isEmpty()){sessionConfirmed=true;note(QStringLiteral("CONNEXION_ETABLIE"));}
}
void EcuCommunicationLog::identify(const QString &family,const QString &id){
    if(activePath.isEmpty())return;
    if(family.startsWith(QStringLiteral("MEMS-")))familyName=safe(family);
    else if(!family.trimmed().isEmpty())ecuIdentifier=safe(family);
    if(!id.trimmed().isEmpty())ecuIdentifier=safe(id);
    // The DLL may still write directly during probing and legacy sessions.
    // Switch only once a native application transport is established.
    if(sessionConfirmed&&(familyName==QStringLiteral("MEMS-2J")||familyName==QStringLiteral("MEMS-3")))
        SessionBufferedWriter::instance().setBufferedTrace(activePath);
    note(QStringLiteral("ECU=%1 ID=%2").arg(familyName,
                     ecuIdentifier.isEmpty()?QStringLiteral("non-identifie"):ecuIdentifier));
}
void EcuCommunicationLog::note(const QString &message){
    if(activePath.isEmpty())return;
    const QString line=QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"))
        +QStringLiteral(" | INFO | ")+QString(message).replace(QLatin1Char('\n'),QLatin1Char(' '))
        +QStringLiteral("\r\n");
    if(!SessionBufferedWriter::instance().trace(activePath,line.toUtf8(),[&]{
        QFile f(activePath);
        if(f.open(QIODevice::Append|QIODevice::WriteOnly|QIODevice::Text))f.write(line.toUtf8());
    }))qCritical()<<"Session INFO buffer could not accept data";
}
bool EcuCommunicationLog::finish(bool allowRetryReuse){
    if(!allowRetryReuse)retryDirectory.clear();
    if(activePath.isEmpty()){setTrace(QString());return true;}
    note(QStringLiteral("SESSION_TERMINEE"));
    setTrace(QString());
    SessionBufferedWriter::instance().setBufferedTrace(QString());
    const QDir dir=QFileInfo(activePath).absoluteDir();
    const bool retainForRetry=allowRetryReuse&&(reusedDirectory||(sessionConfirmed&&familyName==QStringLiteral("MEMS-2J")));
    // A failed save must not attach another attempt to a directory with
    // pending writes or an unresolved provisional trace.
    retryDirectory.clear();
    // Never rename while buffered writes still target the provisional path.
    // An I/O failure leaves that directory and the unwritten queue intact.
    if(!SessionBufferedWriter::instance().drainDirectory(dir.absolutePath())){
        closedDirectory=dir.absolutePath();
        activePath.clear();familyName.clear();ecuIdentifier.clear();sessionConfirmed=false;
        return false;
    }
    const QString base=startStamp+QLatin1Char('_')+safe(familyName)
        +(ecuIdentifier.isEmpty()?QString():QStringLiteral("_")+safe(ecuIdentifier))
        +(sessionConfirmed?QStringLiteral("_Communications_ECU"):
                           QStringLiteral("_Connexion_non_etablie"));
    // Preserve failed/cancelled attempts separately from established sessions.
    // If renaming fails, leave the original .part trace intact.
    const QString natural=dir.filePath(base+QStringLiteral(".txt"));
    const QString target=natural==activePath?activePath:unique(dir,base);
    if(activePath!=target&&!QFile::rename(activePath,target)){
        closedDirectory=dir.absolutePath();
        activePath.clear();familyName.clear();ecuIdentifier.clear();sessionConfirmed=false;
        return false;
    }
    // A retry already lives in a finalized session folder. Keep its path
    // stable for earlier CSVs, captures, reports and communication traces.
    if(reusedDirectory){
        closedDirectory=dir.absolutePath();
        if(retainForRetry)retryDirectory=closedDirectory;
        activePath.clear();familyName.clear();ecuIdentifier.clear();sessionConfirmed=false;
        reusedDirectory=false;
        return true;
    }
    // Rename only after the session writers have closed. A failure preserves
    // the entire provisional directory, never splitting or deleting its data.
    QDir root(rootDirectory());
    const QString folder=QFileInfo(dir.absolutePath()).fileName();
    const QString finalFolder=folder+QLatin1Char('_')+(sessionConfirmed?safe(familyName):QStringLiteral("Connexion_non_etablie"));
    closedDirectory=dir.absolutePath();
    const bool renamed=root.rename(folder,finalFolder);
    if(renamed){
        closedDirectory=root.filePath(finalFolder);
        if(retainForRetry)retryDirectory=closedDirectory;
    }
    activePath.clear();familyName.clear();ecuIdentifier.clear();sessionConfirmed=false;
    return renamed;
}
QString EcuCommunicationLog::currentPath(){return activePath;}
