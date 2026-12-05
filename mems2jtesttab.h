#ifndef MEMS2JTESTTAB_H
#define MEMS2JTESTTAB_H
#include "memsinterface.h"
#include "i18n.h"
#include "ecucommunicationlog.h"
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDateTime>
#include <QDesktopServices>
#include <QFileInfo>
#include <QUrl>
#include <QTimer>
#include <QVariant>
#include <QFontDatabase>

// Guided connection test and explicit read-only experiments, motor stopped.
// The existing main-window lifecycle owns
// the worker and the communication journal. No second serial owner.
class Mems2JTestTab final : public QWidget {
public:
    static QString title(){return QString(I18n::text(19000)).replace(QStringLiteral("1.9"),QStringLiteral("2J"));}
    explicit Mems2JTestTab(MEMSInterface *mems,QWidget *parent=nullptr):QWidget(parent),m_mems(mems){
        setObjectName(QStringLiteral("mems2j_test_tab"));
        auto *root=new QVBoxLayout(this);root->setContentsMargins(12,10,12,10);root->setSpacing(8);
        m_title=new QLabel(this);auto f=m_title->font();f.setBold(true);f.setPointSizeF(f.pointSizeF()+2);m_title->setFont(f);root->addWidget(m_title);
        m_instruction=new QLabel(this);m_instruction->setWordWrap(true);root->addWidget(m_instruction);
        m_status=new QLabel(this);m_status->setWordWrap(true);root->addWidget(m_status);
        auto *buttons=new QHBoxLayout;
        m_start=new QPushButton(this);m_start->setObjectName(QStringLiteral("mems2jTestStart"));
        m_stop=new QPushButton(this);m_stop->setObjectName(QStringLiteral("mems2jTestStop"));
        m_open=new QPushButton(this);
        buttons->addWidget(m_start);buttons->addWidget(m_stop);buttons->addWidget(m_open);buttons->addStretch();root->addLayout(buttons);
        auto *observationButtons=new QHBoxLayout;
        m_observe=new QPushButton(this);m_observe->setObjectName(QStringLiteral("mems2jObserveIac"));
        m_cancelObserve=new QPushButton(this);m_cancelObserve->setObjectName(QStringLiteral("mems2jCancelObservation"));
        observationButtons->addWidget(m_observe);observationButtons->addWidget(m_cancelObserve);observationButtons->addStretch();root->addLayout(observationButtons);
        m_observe->setEnabled(false);m_cancelObserve->setEnabled(false);
        m_eventsTitle=new QLabel(this);root->addWidget(m_eventsTitle);
        m_events=new QPlainTextEdit(this);m_events->setReadOnly(true);m_events->setMaximumBlockCount(5000);
        m_events->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));root->addWidget(m_events,1);
        retranslate();m_status->setText(I18n::text(19017));m_stop->setEnabled(false);m_open->setEnabled(false);
        connect(m_start,&QPushButton::clicked,this,[this]{
            auto *button=window()->findChild<QPushButton*>(QStringLiteral("m_connectButton"));
            if(m_active||!m_mems||!button||!button->isEnabled()||m_mems->isConnected()){
                m_status->setText(I18n::text(19057));return;
            }
            m_active=true;m_reads=0;m_events->clear();m_status->setText(I18n::text(19059));m_start->setEnabled(false);m_stop->setEnabled(true);
            button->setProperty("connectionRequestOrigin",QStringLiteral("test2j_demarrer"));
            button->click();button->setProperty("connectionRequestOrigin",QVariant());
            const auto path=EcuCommunicationLog::currentPath();
            if(!path.isEmpty()){m_folder=QFileInfo(path).absolutePath();m_open->setEnabled(true);append(I18n::text(19028).arg(path));}
        });
        connect(m_stop,&QPushButton::clicked,this,[this]{
            if(!m_active)return;
            if(auto *button=window()->findChild<QPushButton*>(QStringLiteral("m_disconnectButton"))){
                if(button->isEnabled())button->click();
            }
            finish(19047);
        });
        connect(m_open,&QPushButton::clicked,this,[this]{if(!m_folder.isEmpty())QDesktopServices::openUrl(QUrl::fromLocalFile(m_folder));});
        if(!m_mems){m_start->setEnabled(false);return;}
        // No automatic observation or command: the button is the only entry.
        connect(m_observe,&QPushButton::clicked,this,[this]{
            if(m_observationToken||!m_mems->isConnected())return;
            m_observationToken=m_mems->request2JIacObservation();
            append(m_observationToken?translated("Lecture IAC demandée — moteur arrêté obligatoire.","IAC read requested — engine must be stopped.","IAC-Lesung angefordert — Motor muss stehen.","Lettura IAC richiesta — motore spento obbligatorio.","Lectura IAC solicitada — motor parado obligatorio.","Leitura IAC pedida — motor parado obrigatório.","IAC-uitlezing aangevraagd — motor moet stilstaan."):I18n::text(19057));
            refreshObservation();
        });
        connect(m_cancelObserve,&QPushButton::clicked,this,[this]{if(m_observationToken)m_mems->cancel2JDiscreteTest(m_observationToken);});
        connect(m_mems,&MEMSInterface::discrete2JTestFinished,this,[this](quint64 token,int id,const QVariantMap &report){
            if(id!=0||!m_observationToken||token!=m_observationToken)return;
            m_observationToken=0;
            append(translated("Résultat lecture seule — 0/1 = états logiques, pas de confirmation mécanique.","Read-only result — 0/1 = logical states, not mechanical confirmation.","Nur-Lese-Ergebnis — 0/1 = logische Zustände, keine mechanische Bestätigung.","Risultato in sola lettura — 0/1 = stati logici, non conferma meccanica.","Resultado de solo lectura — 0/1 = estados lógicos, sin confirmación mecánica.","Resultado só de leitura — 0/1 = estados lógicos, sem confirmação mecânica.","Alleen-lezenresultaat — 0/1 = logische toestanden, geen mechanische bevestiging."));
            for(auto it=report.cbegin();it!=report.cend();++it)append(it.key()+QStringLiteral(" = ")+it.value().toString());
            if(report.isEmpty()||!report.value(QStringLiteral("engine_stopped")).toBool())
                append(translated("Lecture non effectuée : régime nul non confirmé.","Read not performed: zero RPM not confirmed.","Lesung nicht ausgeführt: Drehzahl null nicht bestätigt.","Lettura non eseguita: regime zero non confermato.","Lectura no realizada: régimen cero no confirmado.","Leitura não realizada: rotação zero não confirmada.","Uitlezing niet uitgevoerd: nul toerental niet bevestigd."));
            refreshObservation();
        });
        auto *observationRefresh=new QTimer(this);observationRefresh->setInterval(250);
        connect(observationRefresh,&QTimer::timeout,this,[this]{
            if(m_observationToken&&!isVisible())m_mems->cancel2JDiscreteTest(m_observationToken);
            refreshObservation();
        });observationRefresh->start();
        connect(m_mems,&MEMSInterface::mems2jWakeupDiagnostic,this,[this](const QString &port,const QString &detail){
            if(m_active)append(port+QStringLiteral(" — ")+detail);
        });
        connect(m_mems,&MEMSInterface::serialInterfaceDetected,this,[this](const QString &port,const QString &adapter,const QString &protocol){
            if(m_active)append(I18n::text(19029).arg(port,adapter,protocol));
        });
        connect(m_mems,&MEMSInterface::connected,this,[this]{
            if(m_active&&m_mems->ecuFamily()==MemsEcuFamily::Mems2J){m_status->setText(I18n::text(19019));append(I18n::text(19019));}
        });
        connect(m_mems,&MEMSInterface::structuredDiagnosticReceipt,this,[this](const QVariantMap &values,const QString &family,const QStringList &faults){
            if(!m_active||family!=QStringLiteral("MEMS2J"))return;
            ++m_reads;
            const auto field=[&](const char *key){return values.contains(QString::fromLatin1(key))?values.value(QString::fromLatin1(key)).toString():QStringLiteral("--");};
            append(I18n::text(19025).arg(QString::number(m_reads),field("rpm"),field("battery_v"),field("map_kpa")));
            if(values.contains(QStringLiteral("faults_raw")))append(QStringLiteral("DTC: ")+field("faults_raw")+QStringLiteral(" ")+faults.join(QStringLiteral("; ")));
        });
        connect(m_mems,&MEMSInterface::failedToConnect,this,[this](const QString &port){if(m_active){append(I18n::text(19049).arg(port));finish(19051);}});
        connect(m_mems,&MEMSInterface::readError,this,[this]{if(m_active){append(I18n::text(19053));finish(19053);}});
        connect(m_mems,&MEMSInterface::disconnected,this,[this]{if(m_active)finish(19018);});
    }
    void retranslate(){
        m_title->setText(title());m_instruction->setText(I18n::text(19004));
        m_start->setText(I18n::text(19020));m_stop->setText(I18n::text(19021));m_open->setText(I18n::text(19023));m_eventsTitle->setText(I18n::text(19024));
        m_observe->setText(translated("Lire IAC et calibrations (moteur arrêté)","Read IAC and calibrations (engine stopped)","IAC und Kalibrierung lesen (Motor aus)","Leggi IAC e calibrazioni (motore spento)","Leer IAC y calibraciones (motor parado)","Ler IAC e calibrações (motor parado)","IAC en kalibraties lezen (motor uit)"));
        m_cancelObserve->setText(translated("Annuler la lecture","Cancel read","Lesung abbrechen","Annulla lettura","Cancelar lectura","Cancelar leitura","Uitlezing annuleren"));
    }
private:
    static QString translated(const char *fr,const char *en,const char *de,const char *it,const char *es,const char *pt,const char *nl){
        const auto lang=I18n::language();
        return QString::fromUtf8(lang==QStringLiteral("fr")?fr:lang==QStringLiteral("de")?de:lang==QStringLiteral("it")?it:lang==QStringLiteral("es")?es:lang==QStringLiteral("pt")?pt:lang==QStringLiteral("nl")?nl:en);
    }
    void refreshObservation(){
        m_observe->setEnabled(m_mems&&m_mems->isConnected()&&m_mems->ecuFamily()==MemsEcuFamily::Mems2J&&m_mems->diagnosticMode()==MemsDiagnosticMode::Normal&&!m_observationToken);
        m_cancelObserve->setEnabled(m_observationToken!=0);
    }
    void append(const QString &line){m_events->appendPlainText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz "))+line);}
    void finish(int key){m_active=false;m_status->setText(I18n::text(key));m_start->setEnabled(true);m_stop->setEnabled(false);}
    MEMSInterface *m_mems=nullptr;
    QLabel *m_title=nullptr,*m_instruction=nullptr,*m_status=nullptr,*m_eventsTitle=nullptr;
    QPushButton *m_start=nullptr,*m_stop=nullptr,*m_open=nullptr,*m_observe=nullptr,*m_cancelObserve=nullptr;
    quint64 m_observationToken=0;
    QPlainTextEdit *m_events=nullptr;
    QString m_folder;
    bool m_active=false;
    unsigned m_reads=0;
};
#endif
