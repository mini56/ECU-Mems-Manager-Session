#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include "ecucommunicationlog.h"
#include "ecucommunicationtraceio.h"
#include "ecureconnectpolicy.h"
#include <cstdio>

static int fail(int stage,const QString &detail)
{
    const QByteArray utf8=detail.toUtf8();
    std::fprintf(stderr,"ECU_COMMUNICATION_LOG_SELFTEST_STAGE_%02d_FAILED: %s\n",stage,utf8.constData());
    std::fflush(stderr);
    return stage;
}

int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    QStandardPaths::setTestModeEnabled(true);
    const QDir directory(EcuCommunicationLog::rootDirectory());
    auto files=[](const QString &filter){
        QStringList names;
        for(const auto &file:EcuCommunicationLog::sessionFiles(QStringList{filter}))
            names.append(file.absoluteFilePath());
        names.sort();return names;
    };
    if(!EcuCommunicationLog::beginAttempt())return fail(1,QStringLiteral("First beginAttempt failed"));
    const QString firstTemp=EcuCommunicationLog::currentPath();
    const QString firstDirectory=EcuCommunicationLog::currentDirectory();
    if(QFileInfo(firstDirectory).absolutePath()!=directory.absolutePath())return fail(34,firstDirectory);
    for(const QString &name:{QStringLiteral("Mesures.txt"),QStringLiteral("Capture.png")}){
        QFile extra(QDir(firstDirectory).filePath(name));
        if(!extra.open(QIODevice::WriteOnly|QIODevice::NewOnly)||extra.write("proof")!=5)return fail(35,name);
    }
    if(!QFileInfo::exists(firstTemp))return fail(2,firstTemp);
    const uint8_t tx[]={0x81,0xA5};
    const uint8_t rx[]={0x81,0x00};
    ecu_trace_bytes("TX",tx,sizeof(tx));
    ecu_trace_bytes("RX",rx,sizeof(rx));
    EcuCommunicationLog::identify(QStringLiteral("MEMS-1.6"),QStringLiteral("AANMP002"));
    EcuCommunicationLog::confirmSession();
    EcuCommunicationLog::finish();
    if(QFileInfo::exists(firstTemp))return fail(3,firstTemp);
    const QString finalDirectory=EcuCommunicationLog::lastDirectory();
    if(EcuCommunicationLog::resolveDirectory(firstDirectory)!=finalDirectory||!finalDirectory.endsWith(QStringLiteral("_MEMS-1.6")))return fail(36,finalDirectory);
    if(!EcuCommunicationLog::currentDirectory().isEmpty())return fail(37,QStringLiteral("Session remained active"));
    const QDir firstFinal(finalDirectory);
    for(const QString &name:{QStringLiteral("Mesures.txt"),QStringLiteral("Capture.png")}){
        QFile extra(firstFinal.filePath(name));
        if(!extra.open(QIODevice::ReadOnly)||extra.readAll()!=QByteArray("proof"))return fail(38,name);
    }
    const QStringList firstFiles=firstFinal.entryList(QStringList{QStringLiteral("*MEMS-1.6_AANMP002_Communications_ECU.txt")},QDir::Files);
    if(firstFiles.size()!=1)return fail(4,finalDirectory);
    const QString firstPath=firstFinal.filePath(firstFiles.first());
    QFile a(firstPath);
    if(!a.open(QIODevice::ReadOnly|QIODevice::Text))return fail(5,a.errorString());
    const QByteArray firstText=a.readAll();
    a.close();
    if(!firstText.contains("TX | 81 A5") || !firstText.contains("RX | 81 00"))return fail(6,QString::fromUtf8(firstText));
    if(!EcuCommunicationLog::beginAttempt())return fail(7,QStringLiteral("Second beginAttempt failed"));
    const QString secondTemp=EcuCommunicationLog::currentPath();
    if(firstPath==secondTemp||EcuCommunicationLog::currentDirectory()==finalDirectory)return fail(8,firstPath);
    const QStringList failedBefore=files(QStringLiteral("*_Connexion_non_etablie*.txt"));
    EcuCommunicationLog::note(QStringLiteral("CONNEXION_ORIGINE=barre_superieure ONGLET=injection_tab"));
    ecu_trace_bytes("TX",tx,sizeof(tx));
    ecu_trace_bytes("RX",rx,sizeof(rx));
    EcuCommunicationLog::note(QStringLiteral("ECHEC_CONNEXION COM3"));
    EcuCommunicationLog::finish();
    const QStringList failedAfter=files(QStringLiteral("*_Connexion_non_etablie*.txt"));
    if(failedAfter.size()!=failedBefore.size()+1)return fail(29,QStringLiteral("Unestablished trace not preserved"));
    QString failedName;
    for(const QString &name:failedAfter)if(!failedBefore.contains(name))failedName=name;
    QFile failedFile(failedName);
    if(failedName.isEmpty()||!failedFile.open(QIODevice::ReadOnly|QIODevice::Text))
        return fail(30,QStringLiteral("Unestablished trace unreadable"));
    const QByteArray failedText=failedFile.readAll();
    failedFile.close();
    if(!failedText.contains("ONGLET=injection_tab")||!failedText.contains("TX | 81 A5")||
       !failedText.contains("RX | 81 00")||!failedText.contains("ECHEC_CONNEXION COM3")||
       failedText.contains("CONNEXION_ETABLIE"))
        return fail(31,QString::fromUtf8(failedText));
    QFile b(firstPath);
    if(!b.open(QIODevice::ReadOnly|QIODevice::Text))return fail(9,b.errorString());
    if(b.readAll()!=firstText)return fail(10,firstPath);
    if(QFileInfo::exists(secondTemp))return fail(11,QStringLiteral("Failed attempt left a provisional file"));
    const QStringList before=files(QStringLiteral("*Communications_ECU.txt"));
    for(int i=0;i<44;++i){
        if(!EcuCommunicationLog::beginAttempt())return fail(12,QStringLiteral("Retry trace failed"));
        const QString pending=EcuCommunicationLog::currentPath();
        if(i%2==0)ecu_trace_bytes("TX",tx,sizeof(tx));
        EcuCommunicationLog::note(QStringLiteral("ECHEC_CONNEXION COM3"));
        EcuCommunicationLog::finish();
        if(QFileInfo::exists(pending))return fail(13,pending);
    }
    if(files(QStringLiteral("*_Connexion_non_etablie*.txt")).size()!=failedAfter.size()+44)
        return fail(32,QStringLiteral("Unestablished retry traces missing"));
    QFile unchangedFailed(failedName);
    if(!unchangedFailed.open(QIODevice::ReadOnly|QIODevice::Text)||unchangedFailed.readAll()!=failedText)
        return fail(33,QStringLiteral("Previous unestablished trace changed"));
    // Qt 5.15.2's QList equality instantiates a removed MSVC stdext iterator.
    // Compare the same ordered file names individually, not only the count.
    const QStringList after=files(QStringLiteral("*Communications_ECU.txt"));
    if(after.size()!=before.size())
        return fail(14,QStringLiteral("Failed attempts created permanent journals"));
    for(int i=0;i<before.size();++i)
        if(after.at(i)!=before.at(i))
            return fail(14,QStringLiteral("Failed attempts changed permanent journal names"));
    using Outcome=EcuReconnectPolicy::Outcome;
    EcuReconnectPolicy policy;
    if(!policy.startManual() || policy.failed()!=Outcome::ManualFailure || policy.startRetry())
        return fail(15,QStringLiteral("Initial failure must not arm a retry"));
    if(!policy.startManual() || !policy.established() || !policy.cancel() ||
       policy.closed()!=Outcome::None || policy.startRetry())
        return fail(16,QStringLiteral("Manual disconnect must not arm a retry"));
    if(!policy.startManual() || !policy.established() || !policy.lost() || policy.startRetry() ||
       policy.closed()!=Outcome::Retry)
        return fail(17,QStringLiteral("Must await worker closure"));
    for(int i=1;i<=3;++i){
        if(!policy.startRetry() || policy.attempts()!=i ||
           policy.failed()!=(i==3?Outcome::Alert:Outcome::Retry))
            return fail(18,QStringLiteral("Exactly three retries then one alert"));
    }
    if(!policy.idle() || policy.startRetry() || policy.failed()!=Outcome::None)
        return fail(19,QStringLiteral("Retry exhaustion must remain stopped"));
    if(!policy.startManual() || !policy.established() || !policy.lost() ||
       policy.closed()!=Outcome::Retry || policy.cancel() || policy.startRetry())
        return fail(20,QStringLiteral("Cancel during waiting must stop retries"));
    if(!policy.startManual() || !policy.established() || !policy.lost() ||
       policy.closed()!=Outcome::Retry || !policy.startRetry() || !policy.cancel() ||
       policy.established() || policy.failed()!=Outcome::None || !policy.idle())
        return fail(21,QStringLiteral("Cancel during handshake must remain stopped"));
    if(!policy.startManual() || !policy.established() || !policy.lost() ||
       policy.closed()!=Outcome::Retry || !policy.startRetry() || !policy.established())
        return fail(22,QStringLiteral("Automatic reconnect must still work"));
    policy.receivedData();
    if(policy.attempts()!=0 || !policy.lost() || policy.closed()!=Outcome::Retry ||
       !policy.startRetry() || policy.attempts()!=1)
        return fail(23,QStringLiteral("New genuine loss must have fresh retry budget"));
    if(!policy.established() || !policy.lost() || policy.closed()!=Outcome::Retry ||
       !policy.startRetry() || policy.attempts()!=2 ||
       !policy.established() || !policy.lost() || policy.closed()!=Outcome::Retry ||
       !policy.startRetry() || policy.attempts()!=3 ||
       !policy.established() || !policy.lost() || policy.closed()!=Outcome::Alert)
        return fail(24,QStringLiteral("Handshake alone must not reset retry budget"));
    if(!policy.startManual() || !policy.cancel() || policy.established() ||
       policy.closed()!=Outcome::None || !policy.idle())
        return fail(25,QStringLiteral("Queued initial connection must remain cancelled"));
    if(!EcuCommunicationLog::beginAttempt())return fail(26,QStringLiteral("New successful session trace failed"));
    EcuCommunicationLog::identify(QStringLiteral("MEMS-1.6"),QStringLiteral("AANMP002"));
    ecu_trace_bytes("TX",tx,sizeof(tx));
    EcuCommunicationLog::confirmSession();
    EcuCommunicationLog::finish();
    if(files(QStringLiteral("*Communications_ECU.txt")).size()!=before.size()+1)
        return fail(27,QStringLiteral("New successful session must create exactly one file"));
    QFile unchanged(firstPath);
    if(!unchanged.open(QIODevice::ReadOnly|QIODevice::Text) || unchanged.readAll()!=firstText)
        return fail(28,QStringLiteral("Previous successful session changed"));
    std::puts("ECU_RECONNECT_POLICY_THREE_RETRIES_CANCEL_NO_FILE_FLOOD_PASS");
    std::puts("ECU_UNESTABLISHED_TRACE_PRESERVED_SEPARATELY_NO_OVERWRITE_PASS");
    std::puts("ECU_COMMUNICATION_LOG_CREATE_APPEND_IDENTIFY_NO_OVERWRITE_PASS");
    return 0;
}
