#ifndef LOGGER_H
#define LOGGER_H

#include <QString>
#include <QFile>
#include "sessionbufferedwriter.h"
#include <QTextStream>
#include "memsinterface.h"


class Logger
{
public:
    Logger(MEMSInterface *memsiface);
    bool openLog(QString fileName,bool defaultName=false);
    bool closeLog();
    bool recordingRequested() const{return m_recording;} // GUI thread, including across reconnection
    void logData();
    bool logData(const mems_data *data,const Mems16Na::SessionEvidence &na);
    bool logData(const mems_data *data,const Mems16Na::SessionEvidence &na,MemsEcuFamily family,qint64 receivedAt);
    bool endNaSession();
    bool logStructuredData(const QVariantMap &values,const QString &family);
    bool logMode4Receipt(const QVariantMap &values);
    QString getLogPath();
    void setTemperatureUnits(TemperatureUnits type) { m_tempUnits = type; }
	bool EcuIdTransmitted(QString id);
	QString ecuid;
private:
    uint8_t convertTemp(uint8_t degrees);
    MEMSInterface *m_mems;
    QString m_logExtension;
    QString m_logDir;
    SessionBufferedFile m_logFile;
    QStringList m_segmentPaths;
    QTextStream m_logFileStream;
    QString m_lastAttemptedLog;
    QString m_requestedName;
    bool m_defaultName=false;
    QString m_last2JJournalRecord;
    QString m_naFirmware;
    QString m_naIdentity;
    QString m_structuredFamily;
    bool m_ordinarySchema=false;
    bool openStructuredSegment(const QString &family);
    bool openMode4EvidenceSegment();
    bool m_recording = false;
    bool m_forceUnique = false;
    bool openSegment(const Mems16Na::SessionEvidence &na,MemsEcuFamily family);
    bool openNaSegment(const Mems16Na::SessionEvidence &na,MemsEcuFamily family);
    QString uniqueLogPath(const QString &stem) const;
    bool syncSessionDirectory();
    bool drainSegments();
    void writeLegacyRow(const mems_data *data,const QString &timestamp,const Mems16Na::SessionEvidence &evidence);
    TemperatureUnits m_tempUnits;
};

#endif // LOGGER_H

