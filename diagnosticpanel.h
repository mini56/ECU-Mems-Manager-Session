#ifndef DIAGNOSTICPANEL_H
#define DIAGNOSTICPANEL_H

#include <QWidget>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include "rosco.h"
#include "mems16na_session_evidence.h"
#include "mems217_passive.h"
#include "mems218_tests.h"
#include "mems222_sensor_observation.h"
#include <QElapsedTimer>

class QLabel;
class QPushButton;
class QTableWidget;
class QPlainTextEdit;
class CoolantTrend;

class DiagnosticPanel : public QWidget
{
    Q_OBJECT
public:
    explicit DiagnosticPanel(QWidget *parent = nullptr);
    void updateData(const mems_data *data, const Mems16Na::SessionEvidence *na = nullptr);
    void endNaSession();
    void invalidateCoolantTest(bool connectionLost=true);
    void update2JData(const QVariantMap &values, const QStringList &faults,
                      const QString &family = QStringLiteral("MEMS 2J"));
    void setEcuId(const QByteArray &id);
    // The IA consumes the same report, not a competing set of diagnostic rules.
    QString naDiagnosticReport() const { return m_coolantFresh.isValid()&&m_coolantFresh.elapsed()<=3000&&m_naEvidence.identifiedProfile()?buildNaReport():QString(); }
    QString structuredDiagnosticReport() const { return m_showing2J&&diagnosticFresh()?buildReport():QString(); }

private slots:
    void captureReference();
    void clearReference();
    void exportReport();

private:
    struct Snapshot {
        bool valid = false;
        mems_data data{};
        QString timestamp;
    };

    QLabel *m_status;
    QLabel *m_score;
    QTableWidget *m_checks;
    QPlainTextEdit *m_report;
    QPushButton *m_capture;
    QPushButton *m_clear;
    QPushButton *m_export;
    Snapshot m_reference;
    Snapshot m_naReference;
    Mems16Na::SessionEvidence m_naEvidence;
    Mems217::Observation m_passive;
    Mems222::Observation m_sensorObservation;
    void addSensorObservations();
    QString sensorObservationsReport() const;
    Mems218::CoolantTest m_coolantTest;
    QElapsedTimer m_coolantFresh,m_coolantElapsed;
    bool m_coolantConnected=false;
    QPushButton *m_coolantStart=nullptr,*m_coolantStop=nullptr;
    QLabel *m_coolantValues=nullptr,*m_coolantStatus=nullptr;
    CoolantTrend *m_coolantTrend=nullptr;
    void refreshCoolantTest();
    void resetCoolantTest();
    QString coolantTestSummary() const;
    void addPassiveChecks();
    void rebuildNa(const mems_data &d);
    void restoreNaChecksStyle();
    QString m_naOriginalChecksStyle;
    bool m_naStyleActive = false;
    QString buildNaReport() const;
    mems_data m_last{};
    bool m_haveData = false;
    bool m_showing2J = false;
    QString m_structuredEcuName = QStringLiteral("MEMS 2J");
    QVariantMap m_mems2jValues;
    QStringList m_mems2jFaults;
    QVariantMap m_2jReference;
    QString m_2jReferenceTime;
    QByteArray m_ecuId;

    void rebuild(const mems_data &d);
    void rebuildStructured();
    void appendStructuredReference(qint64 nowMs);
    bool diagnosticFresh() const;
    void refreshReferenceButtons();
    void addCheck(const QString &name, const QString &value,
                  const QString &state, const QString &advice);
    QString buildReport() const;
    static QString hexByte(quint8 v);
};

#endif
