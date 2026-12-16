#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStandardPaths>
#include "ecucommunicationlog.h"
#include "ecucommunicationtraceapp.h"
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
    const auto reportPath=EcuCommunicationLog::saveWorkshopReport(firstTemp,QStringLiteral("first workshop report"));
    if(reportPath.isEmpty()||QFileInfo(reportPath).absolutePath()!=firstDirectory)return fail(100,QStringLiteral("Workshop report not saved in origin directory"));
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
    const QString finalReport=firstFinal.filePath(QFileInfo(reportPath).fileName());
    QFile workshopReport(finalReport);
    if(!workshopReport.open(QIODevice::ReadOnly)||workshopReport.readAll()!=QByteArray("first workshop report"))return fail(101,finalReport);
    workshopReport.close();
    if(EcuCommunicationLog::saveWorkshopReport(firstTemp,QStringLiteral("interrupted workshop report"))!=finalReport||
       EcuCommunicationLog::saveWorkshopReport(QString(),QStringLiteral("invalid")).size()!=0)return fail(102,finalReport);
    if(!workshopReport.open(QIODevice::ReadOnly)||workshopReport.readAll()!=QByteArray("interrupted workshop report"))return fail(103,finalReport);
    workshopReport.close();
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
    // Recovery outcome belongs to the original (now renamed) directory,
    // even with no active communication journal.
    const QString resumeMessage=QStringLiteral("ROSCO_ACQUISITION_RESUME TOKEN=42 RESULT=CANCELLED");
    if(!EcuCommunicationLog::saveAcquisitionResume(firstDirectory,42,resumeMessage))
        return fail(94,QStringLiteral("Recovery companion after directory rename"));
    const QString resumePath=firstFinal.filePath(QStringLiteral("Reprise_acquisitions_42.txt"));
    QFile resumeFile(resumePath);
    if(!resumeFile.open(QIODevice::ReadOnly))return fail(95,resumePath);
    const QByteArray resumeContents=resumeFile.readAll();
    resumeFile.close();
    if(!resumeContents.contains(resumeMessage.toUtf8())||
       EcuCommunicationLog::saveAcquisitionResume(firstDirectory,42,QStringLiteral("replacement")))
        return fail(96,QStringLiteral("Recovery companion must preserve original outcome"));
    if(!resumeFile.open(QIODevice::ReadOnly)||resumeFile.readAll()!=resumeContents)
        return fail(97,QStringLiteral("Existing recovery evidence was modified"));
    resumeFile.close();
    if(EcuCommunicationLog::saveAcquisitionResume(firstDirectory,0,resumeMessage)||
       EcuCommunicationLog::saveAcquisitionResume(QString(),43,resumeMessage)||
       EcuCommunicationLog::saveAcquisitionResume(firstDirectory,43,QString()))
        return fail(98,QStringLiteral("Invalid companion context accepted"));
    if(!a.open(QIODevice::ReadOnly|QIODevice::Text)||a.readAll()!=firstText)
        return fail(99,QStringLiteral("Original TX/RX evidence changed"));
    a.close();
    if(!EcuCommunicationLog::beginAttempt())return fail(7,QStringLiteral("Second beginAttempt failed"));
    const QString secondTemp=EcuCommunicationLog::currentPath();
    const auto secondReport=EcuCommunicationLog::saveWorkshopReport(secondTemp,QStringLiteral("separate attempt"));
    if(secondReport.isEmpty()||QFileInfo(secondReport).absolutePath()==finalDirectory)return fail(104,secondReport);
    if(!workshopReport.open(QIODevice::ReadOnly)||workshopReport.readAll()!=QByteArray("interrupted workshop report"))return fail(105,finalReport);
    workshopReport.close();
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
    // A worker-initiated orderly closure may occur without a read error.
    // Reuse the existing lifecycle; no second transport or retry owner.
    EcuReconnectPolicy closedSession;
    if(!closedSession.startManual() || !closedSession.established() ||
       closedSession.startRetry() || closedSession.closed()!=Outcome::Retry ||
       !closedSession.waiting() || !closedSession.startRetry() ||
       closedSession.attempts()!=1 || !closedSession.established() ||
       closedSession.attempts()!=1)
        return fail(83,QStringLiteral("Worker closure must wait for acknowledgement; handshake is not fresh data"));
    closedSession.receivedData();
    if(closedSession.attempts()!=0 || !closedSession.connected())
        return fail(84,QStringLiteral("Fresh read must complete the existing retry lifecycle"));
    if(closedSession.closed()!=Outcome::Retry || closedSession.cancel() ||
       closedSession.startRetry() || !closedSession.idle())
        return fail(85,QStringLiteral("Operator cancellation must stop retry after worker closure"));
    // Passive recovery witness is independent of the existing retry owner.
    using ResumeResult=EcuAcquisitionResume::Result;
    EcuAcquisitionResume resume;
    if(resume.active()||resume.receipt(true,true,true)!=ResumeResult::None)
        return fail(86,QStringLiteral("No recovery without an originating cycle"));
    resume.begin();
    resume.established();
    if(resume.receipt(true,true,true)!=ResumeResult::None)
        return fail(87,QStringLiteral("Closing session cannot confirm recovery"));
    resume.retryAfterClose();
    if(resume.receipt(true,true,true)!=ResumeResult::None)
        return fail(88,QStringLiteral("Waiting for handshake is not recovery"));
    resume.established();
    if(resume.receipt(false,true,true)!=ResumeResult::None)
        return fail(89,QStringLiteral("Invalid or non-normal receipt is not recovery"));
    if(resume.receipt(true,false,true)!=ResumeResult::IncompleteContext||
       resume.receipt(true,true,false)!=ResumeResult::ContextMismatch)
        return fail(90,QStringLiteral("Different or unknown context cannot confirm recovery"));
    if(resume.receipt(true,true,true)!=ResumeResult::Confirmed)
        return fail(91,QStringLiteral("New ordinary receipt after handshake confirms recovery"));
    resume.retryAfterClose();
    if(resume.receipt(true,true,true)!=ResumeResult::None)
        return fail(92,QStringLiteral("A failed retry must await a new handshake"));
    resume.reset();
    resume.established();
    if(resume.active()||resume.receipt(true,true,true)!=ResumeResult::None)
        return fail(93,QStringLiteral("Cancellation must not leak into later manual connection"));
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
    // A native 2J session uses the RAM queue without changing the trace text.
    if(!EcuCommunicationLog::beginAttempt())return fail(39,QStringLiteral("Buffered session begin"));
    EcuCommunicationLog::confirmSession();
    EcuCommunicationLog::identify(QStringLiteral("MEMS-2J"));
    ecu_trace_bytes("TX",tx,sizeof(tx));
    ecu_trace_bytes("RX",rx,sizeof(rx));
    EcuCommunicationLog::note(QStringLiteral("BUFFERED_PROOF"));
    if(!EcuCommunicationLog::finish())return fail(40,QStringLiteral("Buffered final save"));
    const QDir buffered(EcuCommunicationLog::lastDirectory());
    const auto bufferedFiles=buffered.entryList(QStringList{QStringLiteral("*Communications_ECU.txt")},QDir::Files);
    QFile bufferedFile(buffered.filePath(bufferedFiles.value(0)));
    if(bufferedFiles.size()!=1||!bufferedFile.open(QIODevice::ReadOnly))return fail(41,QStringLiteral("Buffered trace file"));
    const auto bufferedText=bufferedFile.readAll();
    const int txAt=bufferedText.indexOf("TX | 81 A5"),rxAt=bufferedText.indexOf("RX | 81 00");
    if(txAt<0||rxAt<=txAt||bufferedText.indexOf("BUFFERED_PROOF")<=rxAt||
       bufferedText.indexOf("SESSION_TERMINEE")<=bufferedText.indexOf("BUFFERED_PROOF"))
        return fail(42,QStringLiteral("Buffered trace order"));
    bufferedFile.close();
    // Automatic 2J retries are distinct trace files within the same session.
    // A failed handshake is retained; the original successful trace and
    // accompanying measurements must not be overwritten or moved again.
    const QString group=buffered.absolutePath();
    const QString originalTrace=buffered.filePath(bufferedFiles.first());
    const QString originalCsv=buffered.filePath(QStringLiteral("Mesures.txt"));
    QFile originalMeasurement(originalCsv);
    if(!originalMeasurement.open(QIODevice::WriteOnly|QIODevice::NewOnly)||
       originalMeasurement.write("2J original")!=11)return fail(70,originalCsv);
    originalMeasurement.close();
    for(int i=0;i<2;++i){
        if(!EcuCommunicationLog::beginAttempt(true)||EcuCommunicationLog::currentDirectory()!=group)
            return fail(71,QStringLiteral("2J retry escaped session folder"));
        ecu_trace_bytes("TX",tx,sizeof(tx));
        if(i==0)EcuCommunicationLog::note(QStringLiteral("ECHEC_CONNEXION"));
        else{
            EcuCommunicationLog::confirmSession();
            EcuCommunicationLog::identify(QStringLiteral("MEMS-2J"));
            ecu_trace_bytes("RX",rx,sizeof(rx));
        }
        if(!EcuCommunicationLog::finish()||EcuCommunicationLog::lastDirectory()!=group)
            return fail(72,QStringLiteral("2J retry moved session folder"));
    }
    if(buffered.entryList(QStringList{QStringLiteral("*Communications_ECU*.txt")},QDir::Files).size()!=2||
       buffered.entryList(QStringList{QStringLiteral("*Connexion_non_etablie*.txt")},QDir::Files).size()!=1)
        return fail(73,QStringLiteral("2J retry trace missing"));
    QFile originalCheck(originalTrace);
    if(!originalCheck.open(QIODevice::ReadOnly)||originalCheck.readAll()!=bufferedText||
       !originalMeasurement.open(QIODevice::ReadOnly)||originalMeasurement.readAll()!=QByteArray("2J original"))
        return fail(74,QStringLiteral("Prior 2J session evidence changed"));
    originalCheck.close();originalMeasurement.close();
    if(!EcuCommunicationLog::beginAttempt()||EcuCommunicationLog::currentDirectory()==group||
       !EcuCommunicationLog::finish())return fail(75,QStringLiteral("Manual connection reused previous session"));
    // If the CSV closure failed, even a successful trace finalization
    // must not authorize reusing that directory on the next retry.
    if(!EcuCommunicationLog::beginAttempt())return fail(76,QStringLiteral("CSV failure fixture"));
    EcuCommunicationLog::confirmSession();
    EcuCommunicationLog::identify(QStringLiteral("MEMS-2J"));
    if(!EcuCommunicationLog::finish(false))return fail(77,QStringLiteral("CSV failure trace finalization"));
    const QString failedGroup=EcuCommunicationLog::lastDirectory();
    if(!EcuCommunicationLog::beginAttempt(true)||EcuCommunicationLog::currentDirectory()==failedGroup||
       !EcuCommunicationLog::finish())return fail(78,QStringLiteral("CSV failure reused prior directory"));
    // The automatic directory grouping must not change the nominal 1.6
    // lifecycle, even after an established legacy connection was closed.
    if(!EcuCommunicationLog::beginAttempt())return fail(80,QStringLiteral("Legacy fixture"));
    EcuCommunicationLog::confirmSession();
    EcuCommunicationLog::identify(QStringLiteral("MEMS-1.6"));
    if(!EcuCommunicationLog::finish())return fail(81,QStringLiteral("Legacy fixture closure"));
    const QString legacyGroup=EcuCommunicationLog::lastDirectory();
    if(!EcuCommunicationLog::beginAttempt(true)||EcuCommunicationLog::currentDirectory()==legacyGroup||
       !EcuCommunicationLog::finish())return fail(82,QStringLiteral("Legacy retry directory changed"));
    // A deliberately tiny local budget forces a drain, not a dropped row.
    const QString bufferPath=buffered.filePath(QStringLiteral("buffer_test.bin"));
    QFile reservation(bufferPath);
    if(!reservation.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(43,bufferPath);
    reservation.close();
    {
        SessionBufferedWriter writer(8);
        if(!writer.enqueue(bufferPath,QByteArray("123456"))||
           !writer.enqueue(bufferPath,QByteArray("7890"))||
           !writer.drainFiles(QStringList{bufferPath})||writer.pendingBytes()!=0)
            return fail(44,QStringLiteral("Budget backpressure/drain"));
    }
    QFile persisted(bufferPath);
    if(!persisted.open(QIODevice::ReadOnly)||persisted.readAll()!=QByteArray("1234567890"))
        return fail(45,QStringLiteral("No lost or duplicated bytes"));
    persisted.close();
    const QString missing=buffered.filePath(QStringLiteral("buffer_retry.bin"));
    {
        SessionBufferedWriter writer(128);
        if(!writer.enqueue(missing,QByteArray("retry"))||
           writer.drainFiles(QStringList{missing})||writer.pendingBytes()!=5)
            return fail(46,QStringLiteral("Failed write must retain data"));
        QFile retry(missing);
        if(!retry.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(47,missing);
        retry.close();
        if(!writer.drainFiles(QStringList{missing})||writer.pendingBytes()!=0)
            return fail(48,QStringLiteral("Retained write retry"));
        if(!retry.open(QIODevice::ReadOnly)||retry.readAll()!=QByteArray("retry"))
            return fail(49,QStringLiteral("Retry bytes"));
    }
    // P03: a failed file must not release the final barrier while another
    // file still has accepted data. Retry preserves the original order.
    {
        const QString bad=buffered.filePath(QStringLiteral("a_missing.bin"));
        const QString good=buffered.filePath(QStringLiteral("z_present.bin"));
        QFile goodFile(good);
        if(!goodFile.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(53,good);
        goodFile.close();
        SessionBufferedWriter writer(64);
        if(!writer.enqueue(bad,QByteArray("first"))||
           !writer.enqueue(good,QByteArray("complete"))||
           writer.drainFiles(QStringList{bad,good})||
           writer.pendingBytes()!=5||writer.healthy(bad)||!writer.accepting(bad))
            return fail(54,QStringLiteral("Failed path must not short-circuit healthy file drain"));
        if(!goodFile.open(QIODevice::ReadOnly)||goodFile.readAll()!=QByteArray("complete"))
            return fail(55,QStringLiteral("Healthy bytes not fully saved"));
        goodFile.close();
        if(!writer.enqueue(bad,QByteArray("second")))
            return fail(56,QStringLiteral("Temporary disk failure must not discard new bytes that fit"));
        QFile restored(bad);
        if(!restored.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(57,bad);
        restored.close();
        if(!writer.drainFiles(QStringList{bad,good})||writer.pendingBytes()!=0||
           !restored.open(QIODevice::ReadOnly)||restored.readAll()!=QByteArray("firstsecond"))
            return fail(58,QStringLiteral("Retry suffix ordering"));
    }
    {
        const QString full=buffered.filePath(QStringLiteral("buffer_rejected.bin"));
        QFile file(full);
        if(!file.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(59,full);
        file.close();
        SessionBufferedWriter writer(8);
        if(!writer.enqueue(full,QByteArray("keep"))||
           writer.enqueue(full,QByteArray("123456789"))||writer.accepting(full)||
           writer.drainFiles(QStringList{full})||writer.pendingBytes()!=0||
           !file.open(QIODevice::ReadOnly)||file.readAll()!=QByteArray("keep"))
            return fail(60,QStringLiteral("Rejected data reported without losing accepted bytes"));
    }
    if(SessionBufferedWriter::capacityBytes()!=134217728LL)
        return fail(61,QStringLiteral("128 MiB shared payload budget"));
    // CSV stream format remains byte-for-byte identical to its RAM input.
    const QString csvPath=buffered.filePath(QStringLiteral("buffer_csv_test.txt"));
    SessionBufferedFile csv;csv.setFileName(csvPath);
    if(!csv.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(50,csvPath);
    QTextStream csvStream(&csv);
    csvStream<<"#time,rpm\n00:00:00,0\n00:00:01,900\n";csvStream.flush();
    csv.close();
    if(!SessionBufferedWriter::instance().drainFiles(QStringList{csvPath}))return fail(51,csvPath);
    QFile csvRead(csvPath);
    if(!csvRead.open(QIODevice::ReadOnly)||csvRead.readAll()!=QByteArray("#time,rpm\n00:00:00,0\n00:00:01,900\n"))
        return fail(52,QStringLiteral("Buffered CSV exact content"));
    std::puts("ECU_SESSION_BUFFER_ORDER_CAPACITY_RETRY_CSV_PASS");
    std::puts("ECU_RECONNECT_POLICY_THREE_RETRIES_CANCEL_NO_FILE_FLOOD_PASS");
    std::puts("ECU_UNESTABLISHED_TRACE_PRESERVED_SEPARATELY_NO_OVERWRITE_PASS");
    std::puts("ECU_COMMUNICATION_LOG_CREATE_APPEND_IDENTIFY_NO_OVERWRITE_PASS");
    return 0;
}
