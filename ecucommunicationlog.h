#ifndef ECU_COMMUNICATION_LOG_H
#define ECU_COMMUNICATION_LOG_H
#include <QString>
#include <QStringList>
#include <QFileInfo>
/* GUI-thread lifecycle: provisional handshake trace, durable established and unestablished traces. */
class EcuCommunicationLog
{
public:
    static bool beginAttempt(bool automaticRetry=false);
    static void confirmSession();
    static void identify(const QString &family,const QString &ecuId=QString());
    static void note(const QString &message);
    static bool finish(bool allowRetryReuse=true);
    static QString currentPath();
    static QString saveWorkshopReport(const QString &originTrace,const QString &report);
    static QString rootDirectory();
    static QString legacyDirectory();
    static QString currentDirectory();
    static QString lastDirectory();
    static QString resolveDirectory(const QString &path);
    static bool saveAcquisitionResume(const QString &originDirectory,quint64 token,const QString &message);
    static QFileInfoList sessionFiles(const QStringList &filters,const QString &legacy=QString());
};
#endif
