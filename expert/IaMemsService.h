#ifndef IAMEMSSERVICE_H
#define IAMEMSSERVICE_H

#include <QObject>
#include <QList>
#include <QString>
#include <QVariantMap>

#include "ExpertEngine.h"
#include "ExpertKnowledgeReader.h"
#include "ExpertTypes.h"
#include "../mems16na_session_evidence.h"
#include "../rosco.h"

class LocalAiClient;

class IaMemsService final : public QObject
{
    Q_OBJECT

public:
    static IaMemsService *instance();

    void activate();
    void setConnected(bool connected);
    void setContext(const ExpertContext &context);
    void addObservation(const ExpertObservation &observation);
    void addInjectionObservation(double finalMs,double baseMs,double transientMs,quint8 counter);
    void setInjectionReadMode(bool active){m_injectionActive=active;}
    void setNaDiagnostic(const Mems16Na::SessionEvidence &na,const mems_data &data,const QString &report);
    void clearNaDiagnostic(bool retainHistory=false);
    void setOrdinaryDiagnosticReport(const QString &report);
    void setOrdinaryDtcEvidence(const Mems16Na::SessionEvidence &evidence,const mems_data *complete,const QString &family);
    void clearPartialDiagnostic(bool retainHistory=false,const Mems16Na::SessionEvidence *next=nullptr);
    void setStructuredDiagnostic(const QString &family,const QVariantMap &values,const QString &report,
                                 const Mems16Na::SessionEvidence *ordinary=nullptr);
    void ask(const QString &question);
    void askWithLibrary(const QString &question);
    void clearConversation();

    QString statusText() const;
    QString lastError() const;
    bool knowledgeReady() const { return m_knowledgeReady; }
    bool localAiReady() const;

signals:
    void statusChanged();
    void responseReady(const QString &text);
    void systemMessage(const QString &text);

private:
    explicit IaMemsService(QObject *parent = nullptr);

    void openPackagedKnowledge();
    ExpertContext questionContext(const QString &question) const;
    void updateContextFromQuestion(const QString &question);
    QString groundingFor(const QString &question);
    QString naAnswer(const QString &question) const;
    bool ordinaryEvidenceMatches(const QString &question) const;
    QString ordinaryDtcAnswer(const QString &question,int group) const;
    QString ordinaryCorrectionAnswer(const QString &question) const;
    QString structuredAnswer(const QString &question) const;
    QString injectionAnswer(const QString &question) const;
    QString softwareAnswer(const QString &question) const;
    QString currentValuesAnswer() const;
    QString historyAnswer(bool includePartial=true) const;
    QStringList retainedPartialHistory() const;
    QStringList retainedNaHistory() const;
    void checkPartialHistoryIdentity(const Mems16Na::SessionEvidence *evidence);
    QString ordinaryHistoryRoute(const QString &question) const;
    QString namedReceivedAnswer(const QString &question) const;
    QString analysisAnswer();
    QString knowledgeAnswer(const QString &question) const;
    QString helpAnswer() const;
    QString verificationLabel(const QString &level) const;

private:
    LocalAiClient *m_localAi = nullptr;
    ExpertEngine m_engine;
    ExpertKnowledgeReader m_reader;
    ExpertContext m_context;
    QList<ExpertObservation> m_history;
    ExpertAnalysisResult m_lastAnalysis;
    Mems16Na::SessionEvidence m_naEvidence;
    mems_data m_naData{};
    QString m_naReport;
    QString m_ordinaryReport;
    qint64 m_ordinaryReportAt=0;
    Mems16Na::SessionEvidence m_ordinaryDtcEvidence;
    mems_data m_ordinaryDtcData{};
    QString m_ordinaryDtcFamily;
    qint64 m_ordinaryDtcAt=0;
    bool m_ordinaryDtcComplete=false;
    QList<ExpertObservation> m_naHistory;
    const Mems16Na::Profile *m_naHistoryProfile=nullptr;
    std::array<std::uint8_t,4> m_naHistoryIdentity{};
    QString m_partialHistoryFamily;
    Mems16Na::SessionEvidence m_partialHistoryEvidence;
    QList<ExpertObservation> m_injectionHistory;
    bool m_injectionActive=false;
    QString m_structuredFamily;
    QVariantMap m_structuredValues;
    QVariantMap m_structuredLastNumericReceipt,m_structuredLastNumericValue,m_structuredLastNumericSequence;
    QString m_structuredReport;
    QList<ExpertObservation> m_structuredHistory;
    qint64 m_structuredTimestamp=0;

    QString m_databasePath;
    QString m_knowledgeError;
    QString m_pendingGrounding;
    bool m_activated = false;
    bool m_knowledgeAttempted = false;
    bool m_knowledgeReady = false;
    bool m_connected = false;

    static const int kMaximumSamples = 600;
};

#endif // IAMEMSSERVICE_H
