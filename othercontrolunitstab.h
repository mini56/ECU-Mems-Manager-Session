#ifndef OTHERCONTROLUNITSTAB_H
#define OTHERCONTROLUNITSTAB_H

// Independent RC5 SRS and Lucas 5AS diagnostics and PLIP learning.
// No automatic programming: explicit warning confirmation is mandatory.
#include <QApplication>
#include <QDialog>
#include <QCloseEvent>
#include <QComboBox>
#include <QSpinBox>
#include <QFormLayout>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QScreen>
#include <QTextBrowser>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaObject>
#include <QMessageBox>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPointer>
#include "memsinterface.h"
#include "ecucommunicationlog.h"
#include <QPushButton>
#include <QResizeEvent>
#include <QSaveFile>
#include <QSerialPortInfo>
#include <QSizePolicy>
#include <QString>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QThread>
#include <QTimer>
#include <QVariantList>
#include <QVBoxLayout>
#include <QWidget>
#include "i18n.h"
#include "rc5protocol.h"
#include "lucas5asreader.h"
#include "lucas5asplipmonitor.h"
#include "serialadapterdetector.h"
#include "uishell.h"

class OtherControlUnitsTab final : public QWidget
{
public:
    explicit OtherControlUnitsTab(QWidget *parent=nullptr,MEMSInterface *engine=nullptr)
        : QWidget(parent),m_engine(engine)
    {
        setObjectName(QStringLiteral("other_ecus_tab"));
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        setMinimumSize(0,0);
        QHBoxLayout *columns=new QHBoxLayout(this);
        columns->setContentsMargins(14,14,14,14);
        columns->setSpacing(12);

        static const char *const panels[3]={
            "otherEcusAirbagRc5","otherEcusImmobiliser","otherEcusKeys"
        };
        static const char *const titles[3]={
            "otherEcusAirbagTitle","otherEcusImmobiliserTitle",
            "otherEcusKeysTitle"
        };
        static const char *const helpIds[3]={
            "rc5CableInfoButton","immobiliserCableInfoButton",
            "keysCableInfoButton"
        };

        for(int i=0;i<3;++i){
            QFrame *panel=new QFrame(this);
            panel->setObjectName(QString::fromLatin1(panels[i]));
            panel->setAttribute(Qt::WA_StyledBackground,true);
            panel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
            panel->setMinimumSize(0,0);
            QVBoxLayout *layout=new QVBoxLayout(panel);
            layout->setContentsMargins(10,13,10,11);
            layout->setSpacing(9);
            QLabel *title=new QLabel(panel);
            title->setObjectName(QString::fromLatin1(titles[i]));
            title->setAlignment(Qt::AlignCenter);
            title->setWordWrap(true);
            QFont font=title->font();
            font.setPointSizeF(10.0);
            font.setBold(true);
            title->setFont(font);
            layout->addWidget(title);

            QFrame *line=new QFrame(panel);
            line->setObjectName(QStringLiteral("otherEcusTitleDivider"));
            line->setFrameShape(QFrame::HLine);
            line->setFixedHeight(1);
            layout->addWidget(line);

            m_panels[i]=panel;
            m_headings[i]=title;
            m_dividers[i]=line;
            if(i==0)
                createRc5Panel(layout,panel);
            else if(i==1)
                create5AsPanel(layout,panel);
            else
                createPlipPanel(layout,panel);
            // Offline cable help remains in each column; no key-learning
            // command is part of the read-only PLIP monitor.
            QPushButton *cableHelp=new QPushButton(panel);
            cableHelp->setObjectName(QString::fromLatin1(helpIds[i]));
            cableHelp->setMinimumHeight(32);
            cableHelp->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
            layout->addWidget(cableHelp);
            m_cableHelpButtons[i]=cableHelp;
            QObject::connect(cableHelp,&QPushButton::clicked,this,
                             [this,i](){showCableHelp(i);});
            columns->addWidget(panel,1);
        }

        m_worker=new Rc5Worker;
        m_worker->moveToThread(&m_rc5Thread);
        QObject::connect(&m_rc5Thread,&QThread::finished,
                         m_worker,&QObject::deleteLater);
        QObject::connect(m_worker,&Rc5Worker::probingPort,this,
                         [this](const QString &port){
            if(!m_rc5Connecting || m_cancelRequested)return;
            m_port=port;
            setStatus(16810);
            updatePortLabels();
        });
        QObject::connect(m_worker,&Rc5Worker::connectionChanged,this,
                         [this](bool connected,const QString &port){
            if(!m_cancelRequested)applyRc5Connection(connected,port);
        });
        QObject::connect(m_worker,&Rc5Worker::disconnectFinished,this,
                         [this](){applyRc5Connection(false,QString());});
        QObject::connect(m_worker,&Rc5Worker::identificationRead,this,
                         [this](bool ok,const QVariantMap &identity,const QString &raw){
            if(!m_connected || m_cancelRequested)return;
            m_busy=false;
            setStatus(ok?16811:297763004,ok?m_port:QString());
            updateButtons();
            if(ok)showRc5Identification(identity,raw);
        });
        QObject::connect(m_worker,&Rc5Worker::faultsRead,this,
                         [this](bool ok,const QVariantList &faults,
                                const QString &raw){
            if(!m_connected || m_cancelRequested)return;
            m_busy=false;
            m_faults=faults;
            m_raw=raw;
            showFaults();
            if(ok){
                setStatus(faults.isEmpty()?16814:16815,
                          faults.isEmpty()?QString():QString::number(faults.size()));
            } else {
                setStatus(16816);
            }
            updatePortLabels();
            updateButtons();
        });
        QObject::connect(m_worker,&Rc5Worker::faultsCleared,this,
                         [this](bool ok){
            if(!m_connected || m_cancelRequested)return;
            if(ok){
                setStatus(16818);
                // Worker immediately re-reads faults before becoming idle.
            }else{
                m_busy=false;
                setStatus(16819);
                updateButtons();
            }
        });
        QObject::connect(m_worker,&Rc5Worker::diagnosticTrace,this,
                         [this](const QString &line){
            if(m_rc5Trace.size()>=256)m_rc5Trace.removeFirst();
            const QString timestamp=QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
            m_rc5Trace.append(QStringLiteral("%1 %2").arg(timestamp,line));
            m_saveRc5Log->setEnabled(true);
        });
        QObject::connect(m_connect,&QPushButton::clicked,this,
                         [this](){connectRc5();});
        QObject::connect(m_disconnect,&QPushButton::clicked,this,
                         [this](){disconnectRc5();});
        QObject::connect(m_identify,&QPushButton::clicked,this,
                         [this](){readRc5Identification();});
        QObject::connect(m_read,&QPushButton::clicked,this,
                         [this](){readRc5();});
        QObject::connect(m_clear,&QPushButton::clicked,this,
                         [this](){clearRc5();});
        QObject::connect(m_saveRc5Log,&QPushButton::clicked,this,
                         [this](){saveRc5Log();});
        m_rc5Thread.start();

        // 5AS runs independently: no shared serial handle or RC5 commands.
        m_5asWorker=new Lucas5AsWorker;
        m_5asWorker->moveToThread(&m_5asThread);
        QObject::connect(&m_5asThread,&QThread::finished,
                         m_5asWorker,&QObject::deleteLater);
        QObject::connect(m_5asWorker,&Lucas5AsWorker::probingPort,this,
                         [this](const QString &port){
            if(!m_5asBusy)return;
            m_5asPort=port;
            set5AsStatus(16900);
            update5AsPort();
        });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::candidateRejected,this,
                         [this](const QString &port,const QString &stage,int serialError,const QString &trace){
            // Preserve each rejected port in the existing log; the serial API
            // error is evidence, not proof that another ECU owns the port.
            const auto tr=immobiliserText;
            QString reason;
            if(stage==QStringLiteral("cancelled"))
                reason=tr("Connexion annulée","Connection cancelled","Verbindung abgebrochen","Connessione annullata","Conexión cancelada","Ligação cancelada","Verbinding geannuleerd","接続をキャンセルしました");
            else if(stage==QStringLiteral("serial_parameters"))
                reason=tr("Paramétrage série refusé","Serial settings rejected","Serielle Einstellungen abgelehnt","Parametri seriali rifiutati","Parámetros serie rechazados","Parâmetros série rejeitados","Seriële instellingen geweigerd","シリアル設定が拒否されました");
            else if(stage==QStringLiteral("port_open"))
                reason=tr("Ouverture du port impossible","Unable to open port","Port kann nicht geöffnet werden","Impossibile aprire la porta","No se puede abrir el puerto","Não foi possível abrir a porta","Poort kan niet worden geopend","ポートを開けません");
            else if(stage==QStringLiteral("serial_initialisation"))
                reason=tr("Initialisation série non confirmée","Serial initialisation not confirmed","Serielle Initialisierung nicht bestätigt","Inizializzazione seriale non confermata","Inicialización serie no confirmada","Inicialização série não confirmada","Seriële initialisatie niet bevestigd","シリアル初期化を確認できません");
            else if(stage==QStringLiteral("wake_not_confirmed"))
                reason=tr("Réveil du calculateur non confirmé","ECU wake-up not confirmed","Aufwecken des Steuergeräts nicht bestätigt","Risveglio ECU non confermato","Activación de la ECU no confirmada","Ativação da ECU não confirmada","ECU-ontwaken niet bevestigd","ECUのウェイクアップを確認できません");
            else if(stage==QStringLiteral("status_not_confirmed"))
                reason=tr("Réponse de diagnostic non confirmée","Diagnostic response not confirmed","Diagnoseantwort nicht bestätigt","Risposta diagnostica non confermata","Respuesta de diagnóstico no confirmada","Resposta de diagnóstico não confirmada","Diagnoserespons niet bevestigd","診断応答を確認できません");
            else
                reason=tr("Échec non précisé","Unspecified failure","Nicht spezifizierter Fehler","Errore non specificato","Fallo no especificado","Falha não especificada","Onbekende fout","原因不明のエラー");
            if(!trace.isEmpty())m_5asTrace->appendPlainText(trace.trimmed());
            m_5asTrace->appendPlainText(QStringLiteral("%1 : %2 [QSerialPort=%3]").arg(port,reason).arg(serialError));
            update5AsButtons();
        });
        const auto fiveConnectionChanged=[this](bool connected,const QString &port,bool explicitClosure){
            // Ignore every ordinary notification until the explicit close
            // has finished, including a failed/cancelled candidate probe.
            if(!Lucas5AsProtocol::acceptConnectionEvent(m_5asCancelRequested,explicitClosure))return;
            const bool wasConnected=m_5asConnected;
            m_5asBusy=false;
            m_5asConnecting=false;
            m_5asConnected=connected;
            if(connected){
                m_5asCancelRequested=false;
                m_5asPort=port;
                set5AsStatus(16901,port);
                if(m_plipPendingConnect){
                    m_plipPendingConnect=false;
                    m_plipMonitoring=true;
                    setPlipStatus(16948);
                }
            }else{
                const bool pending=m_plipPendingConnect;
                m_plipPendingConnect=false;
                m_plipMonitoring=false;
                setPlipStatus(pending?16957:16946);
                if(m_plipLearning || m_plipLearningPending)
                    setPlipLearningStatus(16971);
                else
                    setPlipLearningStatus(16962);
                m_plipLearning=false;
                m_plipLearningPending=false;
                m_5asPort.clear();
                m_5asFields.clear();
                show5AsFields();
                m_5asLiveActive=false;
                if(m_5asLiveTimer)m_5asLiveTimer->stop();
                set5AsStatus(m_5asActiveLockOutput>=0?297762183:
                    (wasConnected?16809:(m_5asCancelRequested?16905:16902)));
                m_5asActiveLockOutput=-1;
                m_5asCancelRequested=false;
            }
            update5AsPort();
            sync5AsPolling();
            update5AsButtons();
        };
        QObject::connect(m_5asWorker,&Lucas5AsWorker::connectionChanged,this,
                         [fiveConnectionChanged](bool connected,const QString &port){
            fiveConnectionChanged(connected,port,false);
        });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::disconnectFinished,this,
                         [fiveConnectionChanged](){
            fiveConnectionChanged(false,QString(),true);
        });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::statusRead,this,
                         [this](bool ok,const QVariantMap &fields,
                                const QString &trace){
            if(!m_5asConnected)return;
            if(m_5asCancelRequested){
                if(!trace.isEmpty())m_5asTrace->appendPlainText(trace.trimmed());
                return;
            }
            m_5asBusy=false;
            // RX evidence belongs to the existing trace even when the status
            // decoder refuses the frame. Do not publish failed status fields.
            if(!trace.isEmpty())m_5asTrace->appendPlainText(trace.trimmed());
            if(ok){
                m_5asFields=fields;
                show5AsFields();
                set5AsStatus(16907);
                recordPlipSnapshot(fields);
            }else{
                // Failed read: do not leave a previous snapshot as current.
                m_5asFields.clear();
                show5AsFields();
                m_5asLiveActive=false;
                if(m_plipMonitoring){
                    m_plipMonitoring=false;
                    setPlipStatus(16958);
                }
                sync5AsPolling();
                set5AsStatus(16904);
            }
            update5AsButtons();
        });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::outputTested,this,
                         [this](bool ok,int output,const QString &trace){
            Q_UNUSED(output)
            if(!trace.isEmpty())m_5asTrace->appendPlainText(trace.trimmed());
            if(!m_5asConnected||m_5asCancelRequested)return;
            m_5asBusy=false;
            set5AsStatus(ok?16927:16928);
            update5AsButtons();
        });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::lockOutputChanged,this,
                         [this](bool starting,bool sent,int active,const QString &trace){
            m_5asActiveLockOutput=active;
            if(!m_5asCancelRequested)m_5asBusy=false;
            if(!trace.isEmpty())m_5asTrace->appendPlainText(trace.trimmed());
            set5AsStatus(sent?(starting?297762181:297762182):
                        (active>=0?297762183:297762184));
            sync5AsPolling();
            update5AsButtons();
        });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::fobLearningChanged,this,
                         [this](bool active,bool sent,const QString &trace){
            if(!m_5asConnected)return;
            const bool starting=m_plipLearningPending &&
                                m_plipLearningActionStart;
            const bool finishing=m_plipLearningPending &&
                                 !m_plipLearningActionStart;
            if(!trace.isEmpty())
                m_5asTrace->appendPlainText(trace.trimmed());
            if(m_5asCancelRequested)return;
            m_plipLearningPending=false;
            if(sent){
                m_plipLearning=active;
                setPlipLearningStatus(active?16967:16968);
            }else{
                // START may have been received despite a serial timeout.
                // Keep the STOP button available for an uncertain cycle.
                m_plipLearning=active;
                setPlipLearningStatus(starting?16969:16970);
            }
            m_5asBusy=false;
            // A successful STOP transmission is not proof of pairing.
            // Refresh the existing status table using normal diagnostics.
            if(finishing&&sent&&!active){
                read5As();
                return;
            }
            update5AsButtons();
        });
        QObject::connect(m_5asConnect,&QPushButton::clicked,
                         this,[this](){connect5As();});
        QObject::connect(m_5asDisconnect,&QPushButton::clicked,
                         this,[this](){disconnect5As();});
        QObject::connect(m_5asRead,&QPushButton::clicked,
                         this,[this](){read5As();});
        QObject::connect(m_5asLive,&QPushButton::clicked,
                         this,[this](){toggle5AsLive();});
        QObject::connect(m_5asHorn,&QPushButton::clicked,
                         this,[this](){test5AsOutput(8);});
        QObject::connect(m_5asLed,&QPushButton::clicked,
                         this,[this](){test5AsOutput(9);});
        QObject::connect(m_5asHazards,&QPushButton::clicked,
                         this,[this](){test5AsOutput(13);});
        QObject::connect(m_5asSaveLog,&QPushButton::clicked,
                         this,[this](){save5AsLog();});
        QObject::connect(m_plipControl,&QPushButton::clicked,this,
                         [this](){togglePlipMonitoring();});
        QObject::connect(m_plipReset,&QPushButton::clicked,this,
                         [this](){resetPlipObservations();});
        QObject::connect(m_plipLearnStart,&QPushButton::clicked,this,
                         [this](){startPlipLearning();});
        QObject::connect(m_plipLearnStop,&QPushButton::clicked,this,
                         [this](){finishPlipLearning();});
        m_5asLiveTimer=new QTimer(this);
        m_5asLiveTimer->setObjectName(QStringLiteral("lucas5asLiveTimer"));
        m_5asLiveTimer->setInterval(1000);
        QObject::connect(m_5asLiveTimer,&QTimer::timeout,this,
                         [this](){
            if(!m_5asConfigurationOpen && (m_5asLiveActive || m_plipMonitoring) &&
               m_5asConnected && !m_5asBusy && !m_plipLearning)read5As();
        });
        m_5asThread.start();

        // Engine ECU status uses the main connection, not the Lucas 5AS port.
        QObject::connect(m_engineImmobiliserTest,&QPushButton::clicked,this,[this](){testEngineImmobiliser();});
        QObject::connect(m_engineImmobiliserAssociate,&QPushButton::clicked,this,[this](){associateEngineImmobiliser();});
        QObject::connect(m_engineImmobiliserEnable,&QPushButton::clicked,this,[this](){reservedEngineImmobiliserCommand(true);});
        QObject::connect(m_engineImmobiliserDisable,&QPushButton::clicked,this,[this](){reservedEngineImmobiliserCommand(false);});
        QObject::connect(m_engineRemoteArmedTest,&QPushButton::clicked,this,[this](){testEngineImmobiliser(1);});
        QObject::connect(m_engineRemoteDisarmedTest,&QPushButton::clicked,this,[this](){testEngineImmobiliser(0);});
        if(m_engine){
            QObject::connect(m_engine.data(),&MEMSInterface::discrete2JTestFinished,this,
                [this](quint64 token,int id,const QVariantMap &report){
                    if((id!=0xfe&&id!=0xfc)||!m_engineImmobiliserToken||token!=m_engineImmobiliserToken)return;
                    m_engineImmobiliserToken=0;
                    refreshEngineImmobiliserButton();
                    showEngineImmobiliserResult(report);
                });
            QObject::connect(m_engine.data(),&MEMSInterface::legacySignalReadFinished,this,
                [this](quint64 token,const QVariantMap &report){
                    if(!m_legacySignalToken||token!=m_legacySignalToken)return;
                    m_legacySignalToken=0;
                    refreshEngineImmobiliserButton();
                    showEngineImmobiliserResult(report);
                });
        }
        auto *engineRefresh=new QTimer(this);
        engineRefresh->setInterval(250);
        QObject::connect(engineRefresh,&QTimer::timeout,this,[this](){refreshEngineImmobiliserButton();});
        engineRefresh->start();
        refreshEngineImmobiliserButton();

        retranslate();
        refreshTheme();
        updateButtons();
        update5AsButtons();
    }

    ~OtherControlUnitsTab() override
    {
        if(m_engine&&m_engineImmobiliserToken)m_engine->cancel2JDiscreteTest(m_engineImmobiliserToken);
        if(m_engine&&m_legacySignalToken)m_engine->cancelLegacySignalRead(m_legacySignalToken);
        if(m_worker)m_worker->requestCancel();
        m_rc5Thread.quit();
        m_rc5Thread.wait();
        if(m_5asWorker)m_5asWorker->requestCancel();
        m_5asThread.quit();
        m_5asThread.wait();
    }

    void retranslate()
    {
        for(int i=0;i<3;++i){
            m_headings[i]->setText(I18n::text(16801+i));
            m_cableHelpButtons[i]->setText(I18n::text(16890));
        }
        m_connect->setText(I18n::text(16805));
        m_disconnect->setText(I18n::text(16806));
        m_read->setText(I18n::text(16807));
        m_clear->setText(I18n::text(16808));
        m_saveRc5Log->setText(I18n::text(16935));
        m_identify->setText(I18n::text(297763001));
        m_identify->setToolTip(I18n::text(297763021));
        m_5asConnect->setText(I18n::text(16805));
        m_5asDisconnect->setText(I18n::text(16806));
        m_5asRead->setText(I18n::text(16906));
        m_engineImmobiliserTest->setText(immobiliserText(
            "Tester l’antidémarrage (ECU moteur)","Test immobiliser (engine ECU)",
            "Wegfahrsperre testen (Motorsteuergerät)","Test immobilizzatore (ECU motore)",
            "Probar inmovilizador (ECU motor)","Testar imobilizador (ECU motor)",
            "Startonderbreker testen (motor-ECU)","イモビライザーテスト（エンジンECU）"));
        m_engineImmobiliserAssociate->setText(I18n::text(297761001));
        m_engineImmobiliserAssociate->setToolTip(I18n::text(297761002));
        m_engineImmobiliserEnable->setText(immobiliserText(
            "Activer l’antidémarrage","Enable immobiliser",
            "Wegfahrsperre aktivieren","Attivare immobilizzatore",
            "Activar inmovilizador","Ativar imobilizador","Startonderbreker activeren","イモビライザー有効化"));
        m_engineImmobiliserDisable->setText(immobiliserText(
            "Désactiver l’antidémarrage","Disable immobiliser",
            "Wegfahrsperre deaktivieren","Disattivare immobilizzatore",
            "Desactivar inmovilizador","Desativar imobilizador","Startonderbreker deactiveren","イモビライザー無効化"));
        m_engineImmobiliserEnable->setToolTip(immobiliserText(
            "Commande d’activation non validée. Aucun envoi au calculateur.",
            "Activation command not validated. Nothing is sent to the ECU.",
            "Aktivierungsbefehl nicht validiert. Keine Übertragung an das Steuergerät.",
            "Comando di attivazione non validato. Nessun invio alla ECU.",
            "Comando de activación no validado. No se envía nada a la ECU.",
            "Comando de ativação não validado. Nada é enviado à ECU.",
            "Activeringsopdracht niet gevalideerd. Er wordt niets naar de ECU verzonden.","有効化コマンドは未検証です。ECUには送信しません。"));
        m_engineImmobiliserDisable->setToolTip(immobiliserText(
            "Emplacement réservé. Aucune commande raccordée.",
            "Reserved control. No command connected.",
            "Reservierte Schaltfläche. Kein Befehl verbunden.",
            "Controllo riservato. Nessun comando collegato.",
            "Control reservado. Ningún comando conectado.",
            "Controlo reservado. Nenhum comando ligado.",
            "Gereserveerde bediening. Geen opdracht gekoppeld.","予約項目。コマンドは接続されていません。"));
        m_engineRemoteArmedTest->setText(immobiliserText(
            "Tester après armement","Test after arming","Nach Scharfschaltung prüfen","Test dopo inserimento",
            "Probar tras armado","Testar após armar","Test na inschakelen","作動後の確認"));
        m_engineRemoteDisarmedTest->setText(immobiliserText(
            "Tester après désarmement","Test after disarming","Nach Entschärfung prüfen","Test dopo disinserimento",
            "Probar tras desarmado","Testar após desarmar","Test na uitschakelen","解除後の確認"));
        const QString remoteHelp=immobiliserText(
            "Pour un véhicule équipé du 5AS : utilisez la télécommande associée, puis effectuez la lecture du calculateur. Le test ne modifie pas sa configuration de sécurité. Un niveau de signal ou une perte de communication ne confirme pas à lui seul l’état de l’antidémarrage.",
            "For a 5AS-equipped vehicle: use the paired remote, then read the ECU. The test does not change security configuration. A signal level or communication loss alone does not confirm immobiliser state.",
            "Bei Fahrzeugen mit 5AS: zugeordnete Fernbedienung verwenden und danach Steuergerät auslesen. Der Test ändert keine Sicherheitskonfiguration. Ein Signalpegel oder Kommunikationsverlust allein bestätigt den Zustand nicht.",
            "Per veicoli con 5AS: usare il telecomando associato, poi leggere la ECU. Il test non modifica la configurazione di sicurezza. Il livello del segnale o la perdita di comunicazione non confermano da soli lo stato.",
            "Para vehículos con 5AS: use el mando asociado y lea la ECU. La prueba no cambia la configuración de seguridad. Un nivel de señal o la pérdida de comunicación por sí solos no confirman el estado.",
            "Para veículos com 5AS: usar o comando associado e ler a ECU. O teste não altera a configuração de segurança. O nível do sinal ou a perda de comunicação por si só não confirma o estado.",
            "Voor voertuigen met 5AS: gebruik de gekoppelde afstandsbediening en lees de ECU uit. De test wijzigt geen beveiligingsconfiguratie. Alleen een signaalniveau of communicatieverlies bevestigt de toestand niet.",
            "5AS搭載車では登録済みリモコンを操作してからECUを読み出します。セキュリティ設定は変更しません。信号レベルや通信切断だけでは状態を確認できません。");
        m_engineRemoteArmedTest->setToolTip(remoteHelp);
        m_engineRemoteDisarmedTest->setToolTip(remoteHelp);
        m_5asLive->setText(I18n::text(m_5asLiveActive?16941:16940));
        m_5asHorn->setText(I18n::text(16924));
        m_5asLed->setText(I18n::text(16925));
        m_5asHazards->setText(I18n::text(16926));
        m_5asLockTests->setText(I18n::text(297762174));
        m_5asLockTests->setToolTip(I18n::text(297762179));
        m_5asLockStop->setText(I18n::text(297762180));
        m_5asLockStop->setToolTip(I18n::text(297762185));
        m_5asSaveLog->setText(I18n::text(16935));
        m_5asConfiguration->setText(I18n::text(297762100));
        m_5asConfiguration->setToolTip(I18n::text(297762101));
        m_plipIntro->setText(I18n::text(16942));
        m_plipWarning->setText(I18n::text(16954));
        m_plipReset->setText(I18n::text(16945));
        m_plipLearnStart->setText(I18n::text(16960));
        m_plipLearnStop->setText(I18n::text(16961));
        setPlipLearningStatus(m_plipLearningStatusKey);
        setPlipStatus(m_plipStatusKey);
        showPlipTable();
        updatePlipButtons();
        m_5asTable->setHorizontalHeaderLabels({
            I18n::text(16920),I18n::text(16921)
        });
        m_5asCableNote->setText(I18n::text(16923));
        update5AsStatus();
        update5AsPort();
        show5AsFields();
        m_table->setHorizontalHeaderLabels({
            I18n::text(16820),I18n::text(16821),I18n::text(16822)
        });
        m_cableNote->setText(I18n::text(16827));
        updateStatus();
        updatePortLabels();
        showFaults();
    }

    void refreshTheme()
    {
        const bool dark=qApp && qApp->property("ecuDarkTheme").toBool();
        const QString surface=dark?QStringLiteral("#10161c"):QStringLiteral("#ffffff");
        const QString border=dark?QStringLiteral("#2d3943"):QStringLiteral("#d5dee7");
        const QString muted=dark?QStringLiteral("#aebcc5"):QStringLiteral("#637587");
        const QString foreground=dark?QStringLiteral("#e7edf0"):QStringLiteral("#202936");
        const QString highlight=dark?QStringLiteral("#ff9828"):QStringLiteral("#b75500");

        for(int i=0;i<3;++i){
            m_panels[i]->setStyleSheet(
                QStringLiteral("QFrame#%1{background:%2;border:1px solid %3;border-radius:6px;}")
                    .arg(m_panels[i]->objectName(),surface,border));
            m_headings[i]->setStyleSheet(
                QStringLiteral("color:%1;background:transparent;border:0;").arg(highlight));
            m_dividers[i]->setStyleSheet(
                QStringLiteral("background:%1;border:0;").arg(border));
        }
        for(QLabel *label:{m_status,m_portLabel,m_rawLabel,m_cableNote,
                           m_5asStatus,m_5asPortLabel,m_5asCableNote,
                           m_plipIntro,m_plipStatus,m_plipLastEvent,m_plipWarning,
                           m_plipLearningStatus})
            label->setStyleSheet(
                QStringLiteral("color:%1;background:transparent;border:0;")
                    .arg(label==m_status || label==m_5asStatus?foreground:muted));
        const QString buttonStyle=QStringLiteral(
            "QPushButton{background:%1;color:%2;border:1px solid %2;"
            "border-radius:4px;padding:4px 3px;}"
            "QPushButton:hover:enabled{background:%3;}"
            "QPushButton:disabled{color:%4;border:1px solid %4;background:%1;}"
        ).arg(dark?QStringLiteral("#090e13"):QStringLiteral("#ffffff"),
              highlight,
              dark?QStringLiteral("#19130a"):QStringLiteral("#fff0dd"),
              dark?QStringLiteral("#5d6870"):QStringLiteral("#aab4be"));
        for(QPushButton *button:{m_connect,m_disconnect,m_read,m_clear,m_saveRc5Log,m_identify,
                                  m_5asConnect,m_5asDisconnect,m_5asRead,m_5asLive,
                                   m_5asHorn,m_5asLed,m_5asHazards,m_5asLockTests,m_5asLockStop,m_5asSaveLog,m_5asConfiguration,m_engineImmobiliserTest,
                                    m_engineImmobiliserEnable,m_engineImmobiliserDisable,m_engineImmobiliserAssociate,
                                    m_engineRemoteArmedTest,m_engineRemoteDisarmedTest,
                                   m_plipControl,m_plipReset,
                                   m_plipLearnStart,m_plipLearnStop})
            button->setStyleSheet(buttonStyle);
        for(QPushButton *button:m_cableHelpButtons)
            button->setStyleSheet(buttonStyle);
        const QString tableStyle=QStringLiteral(
            "QTableWidget{background:%1;color:%2;"
            "gridline-color:%3;border:1px solid %3;}"
            "QHeaderView::section{background:%1;color:%4;"
            "border:0;border-bottom:1px solid %3;padding:3px;}")
                .arg(surface,foreground,border,highlight);
        m_table->setStyleSheet(tableStyle);
        m_5asTable->setStyleSheet(tableStyle);
        m_plipTable->setStyleSheet(tableStyle);
        m_5asTrace->setStyleSheet(QStringLiteral(
            "QPlainTextEdit{background:%1;color:%2;"
            "border:1px solid %3;border-radius:4px;}")
            .arg(surface,foreground,border));
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        // The RC5 table has a much larger size hint than the two reserved
        // workspaces. The original equal stretch alone did not create equal
        // widths; assign exactly one third to each independent column.
        QHBoxLayout *columns=qobject_cast<QHBoxLayout*>(layout());
        if(!columns)return;
        int left=0,top=0,right=0,bottom=0;
        columns->getContentsMargins(&left,&top,&right,&bottom);
        const int usable=qMax(0,width()-left-right-2*columns->spacing());
        const int third=usable/3;
        for(int i=0;i<3;++i){
            if(!m_panels[i])continue;
            const int target=third+(i==2?usable-3*third:0);
            if(m_panels[i]->minimumWidth()!=target ||
               m_panels[i]->maximumWidth()!=target)
                m_panels[i]->setFixedWidth(target);
        }
    }

private:
    void showCableHelp(int index)
    {
        if(index<0 || index>=3)return;
        QDialog dialog(this);
        dialog.setObjectName(QStringLiteral("otherEcusCableHelpDialog"));
        dialog.setWindowTitle(I18n::text(16891+2*index));
        QVBoxLayout *dialogLayout=new QVBoxLayout(&dialog);
        dialogLayout->setContentsMargins(14,14,14,12);
        dialogLayout->setSpacing(10);

        // Local translation catalog: the help works without an internet
        // connection, a detected COM port, or a connected ECU.
        QTextBrowser *contents=new QTextBrowser(&dialog);
        contents->setObjectName(QStringLiteral("otherEcusCableHelpContents"));
        contents->setOpenExternalLinks(false);
        contents->setHtml(I18n::text(16892+2*index));
        const bool dark=qApp && qApp->property("ecuDarkTheme").toBool();
        contents->setStyleSheet(QStringLiteral(
            "QTextBrowser{background:%1;color:%2;"
            "border:1px solid %3;border-radius:4px;padding:9px;}")
            .arg(dark?QStringLiteral("#10161c"):QStringLiteral("#ffffff"),
                 dark?QStringLiteral("#e7edf0"):QStringLiteral("#202936"),
                 dark?QStringLiteral("#2d3943"):QStringLiteral("#d5dee7")));
        dialogLayout->addWidget(contents,1);

        QPushButton *closeButton=new QPushButton(I18n::text(16897),&dialog);
        closeButton->setObjectName(QStringLiteral("otherEcusCableHelpClose"));
        closeButton->setMinimumHeight(32);
        QObject::connect(closeButton,&QPushButton::clicked,
                         &dialog,&QDialog::accept);
        dialogLayout->addWidget(closeButton,0,Qt::AlignRight);

        const QRect screen=qApp && qApp->primaryScreen()
            ? qApp->primaryScreen()->availableGeometry()
            : QRect(0,0,1024,768);
        dialog.resize(qMax(320,qMin(760,screen.width()-60)),
                      qMax(300,qMin(570,screen.height()-70)));
        dialog.exec();
    }


    void createPlipPanel(QVBoxLayout *root,QWidget *parent)
    {
        m_plipIntro=new QLabel(parent);
        m_plipIntro->setObjectName(QStringLiteral("lucas5asPlipIntro"));
        m_plipIntro->setWordWrap(true);

        // First control row must not depend on whether a translated PLIP
        // description wraps at the available column width.
        QHBoxLayout *commands=new QHBoxLayout;
        // Additional 4px visual offset requested after installed SESSION 197 review.
        commands->setContentsMargins(0,59,0,0);
        commands->setSpacing(5);
        m_plipControl=new QPushButton(parent);
        m_plipControl->setObjectName(QStringLiteral("lucas5asPlipControlButton"));
        m_plipReset=new QPushButton(parent);
        m_plipReset->setObjectName(QStringLiteral("lucas5asPlipResetButton"));
        for(QPushButton *button:{m_plipControl,m_plipReset}){
            button->setMinimumHeight(32);
            button->setMinimumWidth(0);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
            commands->addWidget(button,1);
        }
        root->addLayout(commands);

        // Description remains fully visible and translated, but no longer
        // pushes the first pair of buttons down on narrower windows.
        root->addWidget(m_plipIntro);
        m_plipStatus=new QLabel(parent);
        m_plipStatus->setObjectName(QStringLiteral("lucas5asPlipStatus"));
        m_plipStatus->setWordWrap(true);
        root->addWidget(m_plipStatus);

        m_plipTable=new QTableWidget(4,3,parent);
        m_plipTable->setObjectName(QStringLiteral("lucas5asPlipTable"));
        m_plipTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_plipTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_plipTable->setSelectionMode(QAbstractItemView::SingleSelection);
        m_plipTable->verticalHeader()->setVisible(false);
        // Size the outer columns from translated headings and row contents.
        // Only the raw-byte column consumes remaining width, avoiding clipped
        // "Emplacement" in French and corresponding labels in other languages.
        m_plipTable->horizontalHeader()->setSectionResizeMode(0,QHeaderView::ResizeToContents);
        m_plipTable->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
        m_plipTable->horizontalHeader()->setSectionResizeMode(2,QHeaderView::ResizeToContents);
        m_plipTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        m_plipTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_plipTable->setMinimumHeight(165);
        m_plipTable->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        root->addWidget(m_plipTable,1);

        m_plipLastEvent=new QLabel(parent);
        m_plipLastEvent->setObjectName(QStringLiteral("lucas5asPlipLastEvent"));
        m_plipLastEvent->setWordWrap(true);
        root->addWidget(m_plipLastEvent);
        m_plipWarning=new QLabel(parent);
        m_plipWarning->setObjectName(QStringLiteral("lucas5asPlipWarning"));
        m_plipWarning->setWordWrap(true);
        root->addWidget(m_plipWarning);

        QHBoxLayout *learningControls=new QHBoxLayout;
        learningControls->setSpacing(5);
        m_plipLearnStart=new QPushButton(parent);
        m_plipLearnStart->setObjectName(QStringLiteral("lucas5asPlipLearnStartButton"));
        m_plipLearnStop=new QPushButton(parent);
        m_plipLearnStop->setObjectName(QStringLiteral("lucas5asPlipLearnStopButton"));
        for(QPushButton *button:{m_plipLearnStart,m_plipLearnStop}){
            button->setMinimumHeight(32);
            button->setMinimumWidth(0);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
            learningControls->addWidget(button,1);
        }
        root->addLayout(learningControls);
        // Keep the learning controls level with the 5AS journal button.
        root->addSpacing(17);

        m_plipLearningStatus=new QLabel(parent);
        m_plipLearningStatus->setObjectName(QStringLiteral("lucas5asPlipLearningStatus"));
        m_plipLearningStatus->setWordWrap(true);
        root->addWidget(m_plipLearningStatus);
    }

    void setPlipLearningStatus(int key)
    {
        m_plipLearningStatusKey=key;
        m_plipLearningStatus->setText(I18n::text(key));
    }

    void setPlipStatus(int key)
    {
        m_plipStatusKey=key;
        m_plipStatus->setText(I18n::text(key));
    }

    void showPlipTable()
    {
        m_plipTable->setHorizontalHeaderLabels({
            I18n::text(16950),I18n::text(16951),I18n::text(16952)
        });
        for(int i=0;i<4;++i){
            const auto slot=m_plipTracker.slot(i);
            const QStringList values={
                I18n::text(16959).arg(i+1),
                slot.available?slot.raw:I18n::text(16956),
                QString::number(slot.changes)
            };
            for(int col=0;col<3;++col){
                QTableWidgetItem *item=new QTableWidgetItem(values.at(col));
                item->setToolTip(values.at(col));
                m_plipTable->setItem(i,col,item);
            }
        }
        m_plipLastEvent->setText(m_plipLastSlots.isEmpty()
            ?I18n::text(16949)
            :I18n::text(16953).arg(m_plipLastSlots,m_plipLastTime));
    }

    void updatePlipButtons()
    {
        m_plipControl->setText(I18n::text(m_plipMonitoring?16944:16943));
        m_plipControl->setEnabled(!m_plipLearning &&
                                  (m_plipMonitoring ||
                                   (!m_plipPendingConnect && !m_5asBusy)));
        m_plipReset->setEnabled(!m_plipPendingConnect);
        m_plipLearnStart->setEnabled(m_5asConnected && !m_5asBusy && m_5asActiveLockOutput<0 &&
                                     !m_plipLearning && !m_plipLearningPending);
        m_plipLearnStop->setEnabled(m_5asConnected && !m_5asBusy &&
                                    m_plipLearning && !m_plipLearningPending);
    }

    void sync5AsPolling()
    {
        if(!m_5asLiveTimer)return;
        if(!m_5asConfigurationOpen && m_5asActiveLockOutput<0 && m_5asConnected && !m_plipLearning &&
           (m_5asLiveActive || m_plipMonitoring))
            m_5asLiveTimer->start();
        else
            m_5asLiveTimer->stop();
    }

    void resetPlipObservations()
    {
        m_plipTracker.reset();
        m_plipLastSlots.clear();
        m_plipLastTime.clear();
        showPlipTable();
    }

    void recordPlipSnapshot(const QVariantMap &fields)
    {
        if(!m_plipMonitoring)return;
        const QVector<int> changed=m_plipTracker.observe(fields);
        if(!changed.isEmpty()){
            QStringList indices;
            for(int slot:changed)indices.append(QString::number(slot));
            m_plipLastSlots=indices.join(QStringLiteral(", "));
            m_plipLastTime=QDateTime::currentDateTime().toString(
                QStringLiteral("HH:mm:ss"));
        }
        showPlipTable();
    }

    void togglePlipMonitoring()
    {
        if(m_plipMonitoring){
            m_plipMonitoring=false;
            setPlipStatus(16955);
            sync5AsPolling();
            updatePlipButtons();
            return;
        }
        if(m_plipPendingConnect || m_5asBusy || m_plipLearning)return;
        resetPlipObservations();
        if(!m_5asConnected){
            m_plipPendingConnect=true;
            setPlipStatus(16947);
            updatePlipButtons();
            connect5As(); // Exactly the same 5AS worker and serial port.
            return;
        }
        m_plipMonitoring=true;
        setPlipStatus(16948);
        sync5AsPolling();
        updatePlipButtons();
        read5As();
    }

    void startPlipLearning()
    {
        if(!m_5asConnected || m_5asBusy || m_plipLearning ||
           m_plipLearningPending || m_5asActiveLockOutput>=0)return;
        // Explain that previous remotes may be lost and make Cancel default.
        QMessageBox confirmation(QMessageBox::Warning,I18n::text(16964),
                                 I18n::text(16963),
                                 QMessageBox::Ok|QMessageBox::Cancel,this);
        confirmation.setDefaultButton(QMessageBox::Cancel);
        confirmation.button(QMessageBox::Ok)->setText(I18n::text(16965));
        confirmation.button(QMessageBox::Cancel)->setText(I18n::text(16966));
        if(confirmation.exec()!=QMessageBox::Ok)return;
        m_5asLiveActive=false;
        m_plipMonitoring=false;
        sync5AsPolling();
        // Pre-learning snapshots must not be presented as current afterward.
        m_5asFields.clear();
        show5AsFields();
        resetPlipObservations();
        m_plipLearningPending=true;
        m_plipLearningActionStart=true;
        m_5asBusy=true;
        update5AsButtons();
        QMetaObject::invokeMethod(m_5asWorker,"startFobLearning",
                                  Qt::QueuedConnection);
    }

    void finishPlipLearning()
    {
        if(!m_5asConnected || m_5asBusy || !m_plipLearning ||
           m_plipLearningPending)return;
        m_plipLearningPending=true;
        m_plipLearningActionStart=false;
        m_5asBusy=true;
        update5AsButtons();
        QMetaObject::invokeMethod(m_5asWorker,"finishFobLearning",
                                  Qt::QueuedConnection);
    }

    void createRc5Panel(QVBoxLayout *root,QWidget *parent)
    {
        m_rc5Progress=createUiConnectionProgress(parent,"rc5ConnectionProgress");
        root->addWidget(m_rc5Progress);
        m_status=new QLabel(parent);
        m_status->setObjectName(QStringLiteral("rc5ConnectionStatus"));
        m_status->setWordWrap(true);
        root->addWidget(m_status);

        m_portLabel=new QLabel(parent);
        m_portLabel->setObjectName(QStringLiteral("rc5PortStatus"));
        m_portLabel->setWordWrap(true);
        root->addWidget(m_portLabel);

        QGridLayout *commands=new QGridLayout;
        commands->setHorizontalSpacing(5);
        commands->setVerticalSpacing(6);
        m_connect=new QPushButton(parent);
        m_connect->setObjectName(QStringLiteral("rc5ConnectButton"));
        m_disconnect=new QPushButton(parent);
        m_disconnect->setObjectName(QStringLiteral("rc5DisconnectButton"));
        m_read=new QPushButton(parent);
        m_read->setObjectName(QStringLiteral("rc5ReadFaultsButton"));
        m_clear=new QPushButton(parent);
        m_clear->setObjectName(QStringLiteral("rc5ClearFaultsButton"));
        m_saveRc5Log=new QPushButton(parent);
        m_saveRc5Log->setObjectName(QStringLiteral("rc5SaveLogButton"));
        m_identify=new QPushButton(parent);
        m_identify->setObjectName(QStringLiteral("rc5IdentificationButton"));
        for(QPushButton *button:{m_connect,m_disconnect,m_read,m_clear,m_saveRc5Log,m_identify}){
            button->setMinimumWidth(0);
            button->setMinimumHeight(32);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        }
        commands->addWidget(m_connect,0,0);
        commands->addWidget(m_disconnect,0,1);
        commands->addWidget(m_read,1,0);
        commands->addWidget(m_clear,1,1);
        commands->addWidget(m_saveRc5Log,2,0,1,2);
        commands->addWidget(m_identify,3,0,1,2);
        commands->setColumnStretch(0,1);
        commands->setColumnStretch(1,1);
        root->addLayout(commands);

        m_table=new QTableWidget(0,3,parent);
        m_table->setObjectName(QStringLiteral("rc5FaultsTable"));
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setSelectionMode(QAbstractItemView::SingleSelection);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->setAlternatingRowColors(false);
        m_table->verticalHeader()->setVisible(false);
        m_table->horizontalHeader()->setStretchLastSection(true);
        m_table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
        m_table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Fixed);
        m_table->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
        m_table->setColumnWidth(0,64);
        m_table->setColumnWidth(1,81);
        m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_table->setMinimumHeight(165);
        m_table->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        root->addWidget(m_table,1);

        m_rawLabel=new QLabel(parent);
        m_rawLabel->setObjectName(QStringLiteral("rc5RawReply"));
        m_rawLabel->setWordWrap(true);
        root->addWidget(m_rawLabel);
        m_cableNote=new QLabel(parent);
        m_cableNote->setObjectName(QStringLiteral("rc5CableNote"));
        m_cableNote->setWordWrap(true);
        root->addWidget(m_cableNote);
    }

    void create5AsPanel(QVBoxLayout *root,QWidget *parent)
    {
        m_5asProgress=createUiConnectionProgress(parent,"lucas5asConnectionProgress");
        root->addWidget(m_5asProgress);
        m_5asStatus=new QLabel(parent);
        m_5asStatus->setObjectName(QStringLiteral("lucas5asConnectionStatus"));
        m_5asStatus->setWordWrap(true);
        root->addWidget(m_5asStatus);

        m_5asPortLabel=new QLabel(parent);
        m_5asPortLabel->setObjectName(QStringLiteral("lucas5asPortStatus"));
        m_5asPortLabel->setWordWrap(true);
        root->addWidget(m_5asPortLabel);

        QGridLayout *commands=new QGridLayout;
        commands->setHorizontalSpacing(5);
        commands->setVerticalSpacing(6);
        m_5asConnect=new QPushButton(parent);
        m_5asConnect->setObjectName(QStringLiteral("lucas5asConnectButton"));
        m_5asDisconnect=new QPushButton(parent);
        m_5asDisconnect->setObjectName(QStringLiteral("lucas5asDisconnectButton"));
        m_5asRead=new QPushButton(parent);
        m_5asRead->setObjectName(QStringLiteral("lucas5asReadStatusButton"));
        m_5asLive=new QPushButton(parent);
        m_5asLive->setObjectName(QStringLiteral("lucas5asLiveStatusButton"));
        for(QPushButton *button:{m_5asConnect,m_5asDisconnect,m_5asRead,m_5asLive}){
            button->setMinimumHeight(32);
            button->setMinimumWidth(0);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        }
        commands->addWidget(m_5asConnect,0,0);
        commands->addWidget(m_5asDisconnect,0,1);
        commands->addWidget(m_5asRead,1,0);
        commands->addWidget(m_5asLive,1,1);
        commands->setColumnStretch(0,1);
        commands->setColumnStretch(1,1);
        root->addLayout(commands);
        m_engineImmobiliserTest=new QPushButton(parent);
        m_engineImmobiliserTest->setObjectName(QStringLiteral("mems2jImmobiliserStatusButton"));
        m_engineImmobiliserTest->setMinimumHeight(32);
        m_engineImmobiliserTest->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        m_engineImmobiliserTest->setEnabled(false);
        root->addWidget(m_engineImmobiliserTest);

        // Preserve the original separate activation/deactivation controls.
        auto *securityControls=new QHBoxLayout;
        securityControls->setSpacing(5);
        m_engineImmobiliserEnable=new QPushButton(parent);
        m_engineImmobiliserEnable->setObjectName(QStringLiteral("mems2jImmobiliserEnableButton"));
        m_engineImmobiliserDisable=new QPushButton(parent);
        m_engineImmobiliserDisable->setObjectName(QStringLiteral("mems2jImmobiliserDisableButton"));
        for(QPushButton *button:{m_engineImmobiliserEnable,m_engineImmobiliserDisable}){
            button->setMinimumWidth(0);
            button->setMinimumHeight(32);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
            button->setEnabled(false);
            securityControls->addWidget(button,1);
        }
        root->addLayout(securityControls);
        auto *remoteChecks=new QHBoxLayout;
        remoteChecks->setSpacing(5);
        m_engineRemoteArmedTest=new QPushButton(parent);
        m_engineRemoteArmedTest->setObjectName(QStringLiteral("memsRemoteArmedTestButton"));
        m_engineRemoteDisarmedTest=new QPushButton(parent);
        m_engineRemoteDisarmedTest->setObjectName(QStringLiteral("memsRemoteDisarmedTestButton"));
        for(QPushButton *button:{m_engineRemoteArmedTest,m_engineRemoteDisarmedTest}){
            button->setMinimumWidth(0);
            button->setMinimumHeight(32);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
            button->setEnabled(false);
            remoteChecks->addWidget(button,1);
        }
        root->addLayout(remoteChecks);
        m_engineImmobiliserAssociate=new QPushButton(parent);
        m_engineImmobiliserAssociate->setObjectName(QStringLiteral("mems2jImmobiliserAssociateButton"));
        m_engineImmobiliserAssociate->setMinimumHeight(32);
        m_engineImmobiliserAssociate->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        m_engineImmobiliserAssociate->setEnabled(false);
        root->addWidget(m_engineImmobiliserAssociate);

        QHBoxLayout *outputTests=new QHBoxLayout;
        outputTests->setSpacing(5);
        m_5asHorn=new QPushButton(parent);
        m_5asHorn->setObjectName(QStringLiteral("lucas5asTestHornButton"));
        m_5asLed=new QPushButton(parent);
        m_5asLed->setObjectName(QStringLiteral("lucas5asTestLedButton"));
        m_5asHazards=new QPushButton(parent);
        m_5asHazards->setObjectName(QStringLiteral("lucas5asTestHazardsButton"));
        for(QPushButton *button:{m_5asHorn,m_5asLed,m_5asHazards}){
            button->setMinimumWidth(0);
            button->setMinimumHeight(32);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
            outputTests->addWidget(button,1);
        }
        root->addLayout(outputTests);
        m_5asLockTests=new QPushButton(parent);
        m_5asLockTests->setObjectName(QStringLiteral("lucas5asBenchLockOutputsButton"));
        m_5asLockTests->setMinimumHeight(30);
        m_5asLockTests->setMinimumWidth(0);
        m_5asLockTests->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        m_5asLockStop=new QPushButton(parent);
        m_5asLockStop->setObjectName(QStringLiteral("lucas5asBenchLockStopButton"));
        m_5asLockStop->setMinimumHeight(30);
        m_5asLockStop->setMinimumWidth(0);
        m_5asLockStop->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        auto *lockRow=new QHBoxLayout;
        lockRow->setSpacing(5);
        lockRow->addWidget(m_5asLockTests,1);
        lockRow->addWidget(m_5asLockStop,1);
        root->addLayout(lockRow);
        QObject::connect(m_5asLockStop,&QPushButton::clicked,this,[this](){stop5AsLockOutput();});
        QObject::connect(m_5asLockTests,&QPushButton::clicked,this,[this](){
            if(!m_5asConnected || m_5asBusy || m_plipLearning || m_plipLearningPending)return;
            QMenu choices(this);
            auto *lock=choices.addAction(I18n::text(297762175));
            auto *unlock=choices.addAction(I18n::text(297762176));
            auto *superlock=choices.addAction(I18n::text(297762177));
            const auto *selected=choices.exec(m_5asLockTests->mapToGlobal(QPoint(0,m_5asLockTests->height())));
            if(selected==lock)start5AsLockOutput(int(Lucas5AsProtocol::KnownOutput::DoorLock));
            else if(selected==unlock)start5AsLockOutput(int(Lucas5AsProtocol::KnownOutput::DoorUnlock));
            else if(selected==superlock)start5AsLockOutput(int(Lucas5AsProtocol::KnownOutput::Superlock));
        });

        m_5asTable=new QTableWidget(0,2,parent);
        m_5asTable->setObjectName(QStringLiteral("lucas5asStatusTable"));
        m_5asTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_5asTable->setSelectionMode(QAbstractItemView::SingleSelection);
        m_5asTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_5asTable->verticalHeader()->setVisible(false);
        m_5asTable->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Interactive);
        m_5asTable->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
        m_5asTable->setColumnWidth(0,135);
        m_5asTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        m_5asTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_5asTable->setMinimumHeight(165);
        m_5asTable->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        root->addWidget(m_5asTable,1);

        m_5asTrace=new QPlainTextEdit(parent);
        m_5asTrace->setObjectName(QStringLiteral("lucas5asDiagnosticLog"));
        m_5asTrace->setReadOnly(true);
        m_5asTrace->setMinimumHeight(72);
        m_5asTrace->setMaximumHeight(103);
        m_5asTrace->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        root->addWidget(m_5asTrace);
        m_5asSaveLog=new QPushButton(parent);
        m_5asSaveLog->setObjectName(QStringLiteral("lucas5asSaveLogButton"));
        m_5asSaveLog->setMinimumHeight(30);
        root->addWidget(m_5asSaveLog);
        m_5asConfiguration=new QPushButton(parent);
        m_5asConfiguration->setObjectName(QStringLiteral("lucas5asConfigurationButton"));
        m_5asConfiguration->setMinimumHeight(30);
        m_5asConfiguration->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        root->addWidget(m_5asConfiguration);
        QObject::connect(m_5asConfiguration,&QPushButton::clicked,this,[this](){open5AsConfiguration();});

        m_5asCableNote=new QLabel(parent);
        m_5asCableNote->setObjectName(QStringLiteral("lucas5asCableNote"));
        m_5asCableNote->setWordWrap(true);
        root->addWidget(m_5asCableNote);
    }
    static QString immobiliserText(const char *fr,const char *en,const char *de,const char *it,
                                  const char *es,const char *pt,const char *nl,const char *ja)
    {
        const auto lang=I18n::language();
        return QString::fromUtf8(lang==QStringLiteral("fr")?fr:lang==QStringLiteral("de")?de:
            lang==QStringLiteral("it")?it:lang==QStringLiteral("es")?es:
            lang==QStringLiteral("pt")?pt:lang==QStringLiteral("nl")?nl:lang==QStringLiteral("ja")?ja:en);
    }
    bool engineImmobiliserConnected() const
    {
        return m_engine&&m_engine->isConnected()&&m_engine->ecuFamily()==MemsEcuFamily::Mems2J&&
            m_engine->diagnosticMode()==MemsDiagnosticMode::Normal;
    }
    void refreshEngineImmobiliserButton()
    {
        const bool idle=!m_engineImmobiliserToken&&!m_legacySignalToken;
        const bool available=engineImmobiliserConnected()&&idle;
        m_engineImmobiliserTest->setEnabled(available||
            (idle&&m_engine&&m_engine->legacySignalReadAvailable()));
        // No second PC connection or known firmware is required: the 5AS
        // communicates with the engine ECU on its existing physical line.
        m_engineImmobiliserAssociate->setEnabled(available&&!m_plipLearning&&!m_5asBusy);
        // These are observations after normal remote operation, not
        // configuration commands. The legacy read is also available
        // without firmware recognition, for vehicles actually fitted with 5AS.
        const bool remoteCheck=available||(idle&&m_engine&&m_engine->legacySignalReadAvailable());
        m_engineRemoteArmedTest->setEnabled(remoteCheck);
        m_engineRemoteDisarmedTest->setEnabled(remoteCheck);
        m_engineImmobiliserEnable->setEnabled(available);
        m_engineImmobiliserDisable->setEnabled(available);
    }
    void reservedEngineImmobiliserCommand(bool enable)
    {
        if(!engineImmobiliserConnected())return;
        const auto tr=immobiliserText;
        const QString title=enable
            ?tr("Activer l’antidémarrage","Enable immobiliser","Wegfahrsperre aktivieren",
                "Attivare immobilizzatore","Activar inmovilizador","Ativar imobilizador",
                "Startonderbreker activeren","イモビライザー有効化")
            :tr("Désactiver l’antidémarrage","Disable immobiliser","Wegfahrsperre deaktivieren",
                "Disattivare immobilizzatore","Desactivar inmovilizador","Desativar imobilizador",
                "Startonderbreker desactiver","イモビライザー無効化");
        QMessageBox::warning(this,title,tr(
            "Commande non validée : aucun protocole d’activation/désactivation confirmé pour ce calculateur. Rien n’est envoyé à l’ECU. Utilisez le test d’état pour observer la sécurité actuelle.",
            "Command not validated: no confirmed enable/disable protocol exists for this ECU. Nothing is sent to the ECU. Use the status test to observe the current security state.",
            "Befehl nicht validiert: kein bestätigtes Aktivierungs-/Deaktivierungsprotokoll für dieses Steuergerät. Es wird nichts an die ECU gesendet. Verwenden Sie den Statustest, um den Sicherheitszustand zu beobachten.",
            "Comando non validato: nessun protocollo di attivazione/disattivazione confermato per questa ECU. Nulla viene inviato alla ECU. Usare il test di stato per osservare la sicurezza attuale.",
            "Comando no validado: no hay protocolo confirmado de activación/desactivación para esta ECU. No se envía nada a la ECU. Use la prueba de estado para observar la seguridad actual.",
            "Comando não validado: nenhum protocolo de ativação/desativação confirmado para esta ECU. Nada é enviado à ECU. Use o teste de estado para observar a segurança atual.",
            "Opdracht niet gevalideerd: geen bevestigd activeer-/deactiveerprotocol voor deze ECU. Er wordt niets naar de ECU verzonden. Gebruik de statustest om de huidige beveiligingsstatus te bekijken.",
            "コマンドは未検証です。このECUには有効化/無効化の確認済みプロトコルがありません。ECUには何も送信しません。現在のセキュリティ状態はステータステストで確認してください。"));
    }
    void associateEngineImmobiliser()
    {
        if(!engineImmobiliserConnected()||m_engineImmobiliserToken||m_legacySignalToken||m_plipLearning||m_5asBusy)return;
        if(QMessageBox::question(this,QStringLiteral("MEMS 2J"),I18n::text(297761003),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        if(engineImmobiliserConnected()&&!m_engineImmobiliserToken&&!m_legacySignalToken&&!m_plipLearning&&!m_5asBusy)
            m_engineImmobiliserToken=m_engine->request2JImmobiliserAssociation(EcuCommunicationLog::currentPath());
        refreshEngineImmobiliserButton();
        if(!m_engineImmobiliserToken)
            showEngineImmobiliserResult(QVariantMap{{QStringLiteral("association"),true}});
    }
    void testEngineImmobiliser(int remoteOperation=-1)
    {
        if(!m_engine||m_engineImmobiliserToken||m_legacySignalToken)return;
        QString prefix;
        if(remoteOperation>=0){
            const auto operation=remoteOperation==1?immobiliserText(
                "Armement","Arming","Scharfschaltung","Inserimento","Armado","Armar","Inschakelen","作動"):
                immobiliserText("Désarmement","Disarming","Entschärfung","Disinserimento","Desarmado","Desarmar","Uitschakelen","解除");
            prefix=operation+QStringLiteral(" — ")+immobiliserText(
                "Sur un véhicule équipé du 5AS, effectuez l’opération normale avec votre télécommande associée, moteur arrêté. Confirmez uniquement après cette action. Si la connexion disparaît, le résultat reste indéterminé. Aucun changement de configuration n’est envoyé.",
                "On a 5AS-equipped vehicle, perform the normal operation with your paired remote, engine stopped. Confirm only afterwards. If the connection is lost, the result remains undetermined. No configuration change is sent.",
                "Bei einem Fahrzeug mit 5AS den normalen Vorgang mit der zugeordneten Fernbedienung bei abgestelltem Motor ausführen. Erst danach bestätigen. Bei Verbindungsverlust bleibt das Ergebnis unbestimmt. Keine Konfigurationsänderung wird gesendet.",
                "Su un veicolo con 5AS eseguire l’operazione normale con il telecomando associato, a motore spento. Confermare solo dopo. Se la connessione cade, il risultato resta indeterminato. Nessuna modifica di configurazione viene inviata.",
                "En un vehículo con 5AS, realice la operación normal con el mando asociado y el motor parado. Confirme después. Si se pierde la conexión, el resultado queda indeterminado. No se envían cambios de configuración.",
                "Num veículo com 5AS, efetuar a operação normal com o comando associado e o motor parado. Confirmar depois. Se a ligação se perder, o resultado fica indeterminado. Não é enviada alteração de configuração.",
                "Voer bij een voertuig met 5AS de normale handeling uit met de gekoppelde afstandsbediening en uitgeschakelde motor. Bevestig pas daarna. Bij verbindingsverlies blijft het resultaat onbepaald. Er wordt geen configuratiewijziging verzonden.",
                "5AS搭載車でエンジンを停止し、登録済みリモコンで通常の操作を行ってから確認してください。接続が失われた場合は判定不能です。設定変更は送信しません。")+QStringLiteral("\n\n");
        }
        if(m_engine->legacySignalReadAvailable()){
            const auto family=m_engine->ecuFamily();
            const QString title=family==MemsEcuFamily::Mems19?QStringLiteral("MEMS 1.9"):QStringLiteral("MEMS 1.3 / 1.6");
            const QString path=EcuCommunicationLog::currentPath();
            const auto instruction=immobiliserText(
                "Moteur arrêté. Maintenez l’alimentation et la communication du calculateur. Cette lecture utilise le mode diagnostic existant. Une reconnexion moteur sera tentée après la lecture.",
                "Engine stopped. Maintain ECU power and communication. This read uses the existing diagnostic mode. An engine ECU reconnection will be attempted after the read.",
                "Motor aus. Stromversorgung und Kommunikation des Steuergeräts aufrechterhalten. Diese Abfrage nutzt den bestehenden Diagnosemodus. Danach wird eine erneute Verbindung zum Motorsteuergerät versucht.",
                "Motore spento. Mantenere alimentazione e comunicazione della ECU. La lettura usa la modalità diagnostica esistente. Dopo la lettura verrà tentata la riconnessione alla ECU motore.",
                "Motor parado. Mantenga la alimentación y la comunicación de la ECU. La lectura utiliza el modo de diagnóstico existente. Después se intentará reconectar la ECU del motor.",
                "Motor parado. Mantenha a alimentação e a comunicação da ECU. A leitura utiliza o modo de diagnóstico existente. Depois será tentada a reconexão à ECU do motor.",
                "Motor uit. Behoud de voeding en communicatie van de ECU. Deze uitlezing gebruikt de bestaande diagnosemodus. Daarna wordt geprobeerd de motor-ECU opnieuw te verbinden.",
                "エンジン停止。ECUの電源と通信を維持してください。既存の診断モードで読み出しを行います。読み出し後にエンジンECUへの再接続を試みます。");
            if(QMessageBox::question(this,title,prefix+instruction,
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(m_engine&&m_engine->ecuFamily()==family&&EcuCommunicationLog::currentPath()==path&&
                !m_engineImmobiliserToken&&!m_legacySignalToken)
                m_legacySignalToken=m_engine->requestLegacySignalRead();
            refreshEngineImmobiliserButton();
            if(!m_legacySignalToken)showEngineImmobiliserResult(QVariantMap{
                {QStringLiteral("legacy_read"),true},{QStringLiteral("legacy_family"),title},
                {QStringLiteral("signal_test_state"),QStringLiteral("not_performed")}});
            return;
        }
        if(!engineImmobiliserConnected())return;
        const QString path=EcuCommunicationLog::currentPath();
        const auto instruction=immobiliserText(
            "Moteur arrêté. Coupez le contact en conservant l’alimentation permanente du calculateur. Confirmez pour lire son état et tester le signal 5AS. Si la communication est perdue, aucun état ne sera déduit.",
            "Engine stopped. Switch the ignition off while keeping permanent ECU power. Confirm to read its status and test the 5AS signal. If communication is lost, no status will be inferred.",
            "Motor aus. Zündung ausschalten, Dauerstrom des Steuergeräts beibehalten. Zum Lesen und Prüfen des 5AS-Signals bestätigen. Bei Kommunikationsverlust wird kein Zustand abgeleitet.",
            "Motore spento. Spegnere il quadro mantenendo l’alimentazione permanente della ECU. Confermare la lettura e il test del segnale 5AS. Se si perde la comunicazione, non verrà dedotto alcuno stato.",
            "Motor parado. Quite el contacto manteniendo la alimentación permanente de la ECU. Confirme la lectura y la prueba de la señal 5AS. Si se pierde la comunicación, no se deducirá ningún estado.",
            "Motor parado. Desligue a ignição mantendo a alimentação permanente da ECU. Confirme a leitura e o teste do sinal 5AS. Se a comunicação se perder, nenhum estado será deduzido.",
            "Motor uit. Zet het contact uit met behoud van permanente ECU-voeding. Bevestig de uitlezing en de 5AS-signaaltest. Bij verbindingsverlies wordt geen status afgeleid.","エンジン停止。ECUの常時電源を維持したままイグニッションをOFFにしてください。確認すると状態を読み出し、5AS信号をテストします。通信が失われた場合は状態を推定しません。");
        if(QMessageBox::question(this,QStringLiteral("MEMS 2J"),prefix+instruction,
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        if(engineImmobiliserConnected()&&!m_engineImmobiliserToken&&!m_legacySignalToken&&
            EcuCommunicationLog::currentPath()==path)
            m_engineImmobiliserToken=m_engine->request2JImmobiliserStatus(path);
        refreshEngineImmobiliserButton();
        if(!m_engineImmobiliserToken)showEngineImmobiliserResult(QVariantMap{});
    }
    void showEngineImmobiliserResult(const QVariantMap &report)
    {
        const auto tr=immobiliserText;
        const bool legacy=report.value(QStringLiteral("legacy_read")).toBool();
        const QString title=legacy?report.value(QStringLiteral("legacy_family"),QStringLiteral("MEMS 1.3 / 1.6 / 1.9")).toString():QStringLiteral("MEMS 2J");
        const bool interrupted=report.value(QStringLiteral("interrupted")).toBool();
        QString text=tr("État de sécurité du calculateur : ","ECU security status: ",
            "Sicherheitszustand des Steuergeräts: ","Stato di sicurezza ECU: ",
            "Estado de seguridad de la ECU: ","Estado de segurança da ECU: ","ECU-beveiligingsstatus: ","ECUのセキュリティ状態：");
        const int state=interrupted?-1:report.value(QStringLiteral("security_status"),-1).toInt();
        switch(state){
        case 1:text+=tr("Non sécurisé","Insecure","Nicht gesichert","Non protetto","No protegido","Não protegido","Onbeveiligd","保護されていない");break;
        case 2:text+=tr("Sécurisé","Secure","Gesichert","Protetto","Protegido","Protegido","Beveiligd","保護されている");break;
        case 0:text+=tr("Indéterminé","Undetermined","Unbestimmt","Indeterminato","Indeterminado","Indeterminado","Onbepaald","不明");break;
        default:text+=tr("Non disponible / non reconnu","Unavailable / unrecognised","Nicht verfügbar / unbekannt",
            "Non disponibile / sconosciuto","No disponible / desconocido","Indisponível / desconhecido","Niet beschikbaar / onbekend","利用不可／認識不能");break;
        }
        if(!interrupted&&report.contains(QStringLiteral("security_status_raw")))
            text+=QStringLiteral(" (0x%1)").arg(report.value(QStringLiteral("security_status_raw")).toInt(),2,16,QLatin1Char('0'));
        text+=QStringLiteral("\n")+tr("Contact lu : ","Ignition read: ","Zündung gelesen: ","Quadro letto: ","Contacto leído: ","Ignição lida: ","Contact uitgelezen: ","読み出したイグニッション状態：");
        const QString unknown=tr("Non disponible","Unavailable","Nicht verfügbar","Non disponibile","No disponible","Indisponível","Niet beschikbaar","利用不可");
        if(interrupted||!report.contains(QStringLiteral("ignition_on")))text+=unknown;
        else text+=report.value(QStringLiteral("ignition_on")).toBool()?
            tr("Mis","On","Ein","Acceso","Conectado","Ligada","Aan","ON"):
            tr("Coupé","Off","Aus","Spento","Quitado","Desligada","Uit","OFF");
        text+=QStringLiteral("\n")+tr("Niveau instantané de la ligne 5AS : ","Instantaneous 5AS line level: ","Momentanpegel der 5AS-Leitung: ",
            "Livello istantaneo linea 5AS: ","Nivel instantáneo de línea 5AS: ","Nível instantâneo da linha 5AS: ","Direct niveau 5AS-lijn: ","5ASラインの瞬時レベル：");
        if(interrupted||!report.contains(QStringLiteral("security_input_high")))text+=unknown;
        else text+=report.value(QStringLiteral("security_input_high")).toBool()?
            tr("Haut","High","High","Alto","Alto","Alto","Hoog","高"):
            tr("Bas","Low","Low","Basso","Bajo","Baixo","Laag","低");
        if(!legacy&&(interrupted||!report.contains(QStringLiteral("security_status_raw"))))
            text+=QStringLiteral("\n\n")+tr("Lecture non confirmée. Vérifiez la connexion au calculateur.",
                "Read not confirmed. Check the ECU connection.","Lesung nicht bestätigt. Steuergeräteverbindung prüfen.",
                "Lettura non confermata. Verificare la connessione ECU.","Lectura no confirmada. Compruebe la conexión de la ECU.",
                "Leitura não confirmada. Verifique a ligação à ECU.","Uitlezing niet bevestigd. Controleer de ECU-verbinding.","読み出しを確認できませんでした。ECUとの接続を確認してください。");
        text+=QStringLiteral("\n\n")+tr("Signal 5AS (test temporisé) : ","5AS signal (timed test): ",
            "5AS-Signal (Zeitprüfung): ","Segnale 5AS (test temporizzato): ","Señal 5AS (prueba temporizada): ",
            "Sinal 5AS (teste temporizado): ","5AS-signaal (getimede test): ","5AS信号（時間制限付きテスト）：");
        const QString testState=interrupted?QStringLiteral("interrupted"):report.value(QStringLiteral("signal_test_state")).toString();
        if(testState==QStringLiteral("completed")){
            switch(report.value(QStringLiteral("signal_test_result"),-1).toInt()){
            case 0:text+=tr("Signal incohérent reçu","Invalid signal received","Ungültiges Signal empfangen",
                "Segnale non valido ricevuto","Señal no válida recibida","Sinal inválido recebido","Ongeldig signaal ontvangen","不正な信号を受信");break;
            case 1:text+=tr("Niveau haut permanent","Line continuously high","Leitung dauerhaft High",
                "Linea sempre alta","Línea permanentemente alta","Linha permanentemente alta","Lijn continu hoog","常時ハイレベル");break;
            case 2:text+=tr("Niveau bas permanent","Line continuously low","Leitung dauerhaft Low",
                "Linea sempre bassa","Línea permanentemente baja","Linha permanentemente baixa","Lijn continu laag","常時ローレベル");break;
            case 3:text+=tr("Code correct reçu","Correct code received","Korrekter Code empfangen",
                "Codice corretto ricevuto","Código correcto recibido","Código correto recebido","Correcte code ontvangen","正しいコードを受信");break;
            case 4:text+=tr("Code incorrect reçu","Incorrect code received","Falscher Code empfangen",
                "Codice errato ricevuto","Código incorrecto recibido","Código incorreto recebido","Onjuiste code ontvangen","誤ったコードを受信");break;
            case 5:text+=tr("Code de test reçu","Test code received","Testcode empfangen",
                "Codice di test ricevuto","Código de prueba recibido","Código de teste recebido","Testcode ontvangen","テストコードを受信");break;
            case 6:text+=tr("Code réservé reçu","Reserved code received","Reservierter Code empfangen",
                "Codice riservato ricevuto","Código reservado recibido","Código reservado recebido","Gereserveerde code ontvangen","予約コードを受信");break;
            default:text+=unknown;break;
            }
        }else if(testState==QStringLiteral("engine_not_confirmed_stopped")){
            text+=I18n::text(297761004);
        }else if(testState==QStringLiteral("contact_off")){
            text+=I18n::text(297761005);
        }else if(testState==QStringLiteral("contact_on")){
            text+=tr("Contact encore mis — coupez-le puis recommencez.","Ignition still on — switch off and retry.",
                "Zündung noch ein — ausschalten und erneut testen.","Quadro ancora acceso — spegnere e riprovare.",
                "Contacto aún conectado — quítelo y repita.","Ignição ainda ligada — desligue e repita.","Contact nog aan — zet uit en probeer opnieuw.","イグニッションがONのままです。OFFにして再試行してください。");
        }else if(testState==QStringLiteral("deadline")){
            text+=tr("Aucun résultat final dans le délai","No final result within the time limit",
                "Kein Endergebnis innerhalb der Frist","Nessun risultato finale entro il limite","Sin resultado final dentro del plazo",
                "Sem resultado final no prazo","Geen eindresultaat binnen de tijdslimiet","制限時間内に最終結果が得られませんでした");
        }else if(testState==QStringLiteral("start_refused")||testState==QStringLiteral("result_refused")){
            text+=tr("Requête refusée par le calculateur","Request refused by ECU","Anfrage vom Steuergerät abgelehnt",
                "Richiesta rifiutata dalla ECU","Solicitud rechazada por la ECU","Pedido recusado pela ECU","Verzoek geweigerd door ECU","ECUが要求を拒否しました");
        }else if(testState==QStringLiteral("no_response")){
            text+=tr("Absence de réponse","No response","Keine Antwort","Nessuna risposta","Sin respuesta","Sem resposta","Geen antwoord","応答なし");
        }else if(testState==QStringLiteral("interrupted")){
            text+=tr("Test interrompu","Test interrupted","Test unterbrochen","Test interrotto","Prueba interrumpida","Teste interrompido","Test onderbroken","テスト中断");
        }else if(testState==QStringLiteral("malformed")||testState==QStringLiteral("unknown_result")){
            text+=tr("Réponse non interprétable","Unrecognised response","Nicht interpretierbare Antwort",
                "Risposta non interpretabile","Respuesta no interpretable","Resposta não interpretável","Onherkenbaar antwoord","応答を解釈できません");
            if(report.contains(QStringLiteral("signal_test_result_raw")))
                text+=QStringLiteral(" (0x%1)").arg(report.value(QStringLiteral("signal_test_result_raw")).toInt(),2,16,QLatin1Char('0'));
        }else{
            text+=tr("Test non effectué","Test not performed","Test nicht ausgeführt","Test non eseguito",
                "Prueba no realizada","Teste não realizado","Test niet uitgevoerd","テスト未実施");
        }
        if(testState==QStringLiteral("deadline")&&report.value(QStringLiteral("signal_test_pending_seen")).toBool())
            text+=QStringLiteral("\n")+tr("État en attente observé","Pending state observed","Wartezustand beobachtet",
                "Stato di attesa osservato","Estado de espera observado","Estado pendente observado","Wachtstatus waargenomen","待機状態を確認");
        if((testState==QStringLiteral("start_refused")||testState==QStringLiteral("result_refused")||testState==QStringLiteral("deadline"))&&
            report.contains(QStringLiteral("signal_test_last_nrc")))
            text+=QStringLiteral(" (NRC 0x%1)").arg(report.value(QStringLiteral("signal_test_last_nrc")).toInt(),2,16,QLatin1Char('0'));
        if(report.value(QStringLiteral("association")).toBool()){
            const bool observed=!interrupted&&report.value(QStringLiteral("association_observed_now")).toBool();
            text=I18n::text(observed?297761006:297761007)+QStringLiteral("\n\n")+text;
            if(report.value(QStringLiteral("signal_test_acknowledged")).toBool())
                text+=QStringLiteral("\n\n")+I18n::text(297761008);
            if(report.value(QStringLiteral("recovery_required")).toBool())
                text+=QStringLiteral("\n\n")+I18n::text(297761009);
            QMessageBox::information(this,QStringLiteral("MEMS 2J"),text);
            return;
        }
        // A diagnostic result is not proof of starting or a configuration change.
        text+=QStringLiteral("\n\n")+tr("Diagnostic uniquement. Aucun changement de sécurité ni essai de démarrage.",
            "Diagnostics only. No security change or starting test.","Nur Diagnose. Keine Sicherheitsänderung oder Startprüfung.",
            "Solo diagnosi. Nessuna modifica di sicurezza o prova di avviamento.","Solo diagnóstico. Sin cambio de seguridad ni prueba de arranque.",
            "Só diagnóstico. Sem alteração de segurança ou teste de arranque.","Alleen diagnose. Geen beveiligingswijziging of starttest.","診断のみ。セキュリティ状態の変更や始動試験は行いません。");
        if(legacy&&report.value(QStringLiteral("legacy_exchange_attempted")).toBool())
            text+=QStringLiteral("\n\n")+tr(
                "La reprise des mesures moteur n’est pas encore confirmée.",
                "Resumption of engine measurements is not yet confirmed.",
                "Die Wiederaufnahme der Motormesswerte ist noch nicht bestätigt.",
                "La ripresa delle misure del motore non è ancora confermata.",
                "La reanudación de las mediciones del motor aún no está confirmada.",
                "A retoma das medições do motor ainda não foi confirmada.",
                "De hervatting van de motormetingen is nog niet bevestigd.",
                "エンジン測定の再開はまだ確認されていません。");
        QMessageBox::information(this,title,text);
    }

    void set5AsStatus(int key,const QString &arg=QString())
    {
        m_5asStatusKey=key;
        m_5asStatusArg=arg;
        update5AsStatus();
    }
    void update5AsStatus()
    {
        const QString text=I18n::text(m_5asStatusKey);
        m_5asStatus->setText(
            m_5asStatusArg.isEmpty()?text:text.arg(m_5asStatusArg));
    }
    void update5AsPort()
    {
        m_5asPortLabel->setText(m_5asPort.isEmpty()
            ?QString():I18n::text(16823).arg(m_5asPort));
    }
    void update5AsButtons()
    {
        updateUiConnectionProgress(m_5asProgress,m_5asConnected?UiConnectionState::Connected:
            (m_5asConnecting?UiConnectionState::Connecting:UiConnectionState::Disconnected));
        m_5asConnect->setEnabled(!m_5asConnected && !m_5asBusy);
        m_5asDisconnect->setEnabled(!m_5asCancelRequested && (m_5asConnected || m_5asBusy));
        m_5asRead->setEnabled(m_5asConnected && !m_5asBusy && !m_plipLearning && m_5asActiveLockOutput<0);
        m_5asLive->setEnabled(!m_5asCancelRequested && m_5asConnected && !m_plipLearning && m_5asActiveLockOutput<0);
        m_5asLive->setText(I18n::text(m_5asLiveActive?16941:16940));
        for(QPushButton *button:{m_5asHorn,m_5asLed,m_5asHazards})
            button->setEnabled(m_5asConnected && !m_5asBusy && !m_plipLearning && m_5asActiveLockOutput<0);
        m_5asLockTests->setEnabled(m_5asConnected && !m_5asBusy && !m_plipLearning && !m_plipLearningPending && m_5asActiveLockOutput<0);
        m_5asLockStop->setEnabled(m_5asConnected && !m_5asBusy && m_5asActiveLockOutput>=0);
        m_5asSaveLog->setEnabled(!m_5asTrace->toPlainText().isEmpty());
        m_5asConfiguration->setEnabled(!m_5asBusy && !m_plipLearning && !m_plipLearningPending && !m_5asConfigurationOpen && m_5asActiveLockOutput<0);
        updatePlipButtons();
    }
    // Configuration is a separate modal workspace. No changes to the
    // existing 5AS status table, RC5 or engine ECU panels.
    void open5AsConfiguration()
    {
        using namespace Lucas5AsConfiguration;
        if(m_5asBusy || m_plipLearning || m_plipLearningPending || m_5asConfigurationOpen || m_5asActiveLockOutput>=0)return;
        m_5asConfigurationOpen=true;
        sync5AsPolling();
        update5AsButtons();
        class ConfigurationDialog final : public QDialog {
        public:
            explicit ConfigurationDialog(QWidget *parent):QDialog(parent){}
            bool pending=false;
            void reject() override {if(!pending)QDialog::reject();}
        protected:
            void closeEvent(QCloseEvent *event) override {
                if(pending)event->ignore();else QDialog::closeEvent(event);
            }
        };
        ConfigurationDialog dialog(this);
        dialog.setObjectName(QStringLiteral("lucas5asConfigurationDialog"));
        dialog.setWindowTitle(I18n::text(297762100));
        dialog.resize(700,560);
        auto *root=new QVBoxLayout(&dialog);
        auto *note=new QLabel(I18n::text(297762102),&dialog);
        note->setWordWrap(true);
        root->addWidget(note);
        auto *actions=new QGridLayout;
        QPushButton *readLive=new QPushButton(I18n::text(297762103),&dialog);
        QPushButton *openImage=new QPushButton(I18n::text(297762104),&dialog);
        QPushButton *openJson=new QPushButton(I18n::text(297762105),&dialog);
        QPushButton *saveJson=new QPushButton(I18n::text(297762106),&dialog);
        QPushButton *compareJson=new QPushButton(I18n::text(297762107),&dialog);
        QPushButton *verifyLive=new QPushButton(I18n::text(297762108),&dialog);
        readLive->setObjectName(QStringLiteral("lucas5asReadConfigurationButton"));
        openImage->setObjectName(QStringLiteral("lucas5asOpenConfigurationImageButton"));
        openJson->setObjectName(QStringLiteral("lucas5asOpenConfigurationButton"));
        saveJson->setObjectName(QStringLiteral("lucas5asSaveConfigurationButton"));
        compareJson->setObjectName(QStringLiteral("lucas5asCompareConfigurationButton"));
        verifyLive->setObjectName(QStringLiteral("lucas5asVerifyConfigurationButton"));
        QPushButton *backupLive=new QPushButton(I18n::text(297762140),&dialog);
        QPushButton *restoreLocal=new QPushButton(I18n::text(297762141),&dialog);
        backupLive->setObjectName(QStringLiteral("lucas5asBackupLiveButton"));
        restoreLocal->setObjectName(QStringLiteral("lucas5asRestoreLocalButton"));
        backupLive->setToolTip(I18n::text(297762146));
        restoreLocal->setToolTip(I18n::text(297762147));
        QPushButton *buttons[]={readLive,openImage,openJson,saveJson,compareJson,verifyLive,backupLive,restoreLocal};
        for(int i=0;i<8;++i)actions->addWidget(buttons[i],i/2,i%2);
        auto *inspectRecoveryButton=new QPushButton(I18n::text(297762148),&dialog);
        inspectRecoveryButton->setObjectName(QStringLiteral("lucas5asInspectRecoveryButton"));
        inspectRecoveryButton->setToolTip(I18n::text(297762149));
        actions->addWidget(inspectRecoveryButton,4,0,1,2);
        auto *applyLive=new QPushButton(I18n::text(297762159),&dialog);
        auto *restoreLive=new QPushButton(I18n::text(297762160),&dialog);
        applyLive->setObjectName(QStringLiteral("lucas5asApplyNamedSettingsButton"));
        restoreLive->setObjectName(QStringLiteral("lucas5asRestoreNamedSettingsButton"));
        applyLive->setToolTip(I18n::text(297762161));
        restoreLive->setToolTip(I18n::text(297762162));
        actions->addWidget(applyLive,5,0);
        actions->addWidget(restoreLive,5,1);
        root->addLayout(actions);
        const char *names[]={"flashHazardsOnAlarm","lowBatteryLedOnUnlock",
            "lowBatteryDoublePressOnUnlock","bonnetGroundedWhenOpen",
            "ledPatternDisarmed","ledPatternArmed"};
        auto *formPanel=new QWidget(&dialog);
        auto *form=new QFormLayout(formPanel);
        form->setContentsMargins(0,0,0,0);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        QComboBox *flags[4];
        QSpinBox *masks[2];
        for(int i=0;i<4;++i){
            flags[i]=new QComboBox(&dialog);
            flags[i]->addItem(I18n::text(297762109),false);
            flags[i]->addItem(I18n::text(297762110),true);
            form->addRow(I18n::text(297762111+i),flags[i]);
        }
        for(int i=0;i<2;++i){
            masks[i]=new QSpinBox(&dialog);masks[i]->setRange(0,255);
            form->addRow(I18n::text(297762115+i),masks[i]);
        }
        root->addWidget(formPanel);
        auto *details=new QPlainTextEdit(&dialog);
        details->setReadOnly(true);
        details->setObjectName(QStringLiteral("lucas5asConfigurationDetails"));
        root->addWidget(details,1);
        auto *status=new QLabel(I18n::text(297762117),&dialog);
        status->setWordWrap(true);root->addWidget(status);
        auto *closeButton=new QPushButton(I18n::text(16897),&dialog);
        root->addWidget(closeButton);
        QObject::connect(closeButton,&QPushButton::clicked,&dialog,&QDialog::reject);
        bool loaded=false;
        QVariantMap sourceDetails;
        Settings baseline;
        const auto current=[&](){
            Settings v;
            v.flashHazardsOnAlarm=flags[0]->currentData().toBool();
            v.lowBatteryLedOnUnlock=flags[1]->currentData().toBool();
            v.lowBatteryDoublePressOnUnlock=flags[2]->currentData().toBool();
            v.bonnetGroundedWhenOpen=flags[3]->currentData().toBool();
            v.ledPatternDisarmed=quint8(masks[0]->value());
            v.ledPatternArmed=quint8(masks[1]->value());
            return v;
        };
        const auto applyValues=[&](const Settings &v){
            const auto fields=values(v);
            for(int i=0;i<4;++i)
                flags[i]->setCurrentIndex(fields.value(QString::fromLatin1(names[i])).toBool()?1:0);
            for(int i=0;i<2;++i)
                masks[i]->setValue(fields.value(QString::fromLatin1(names[4+i])).toInt());
        };
        const auto update=[&](){
            const bool idle=!dialog.pending;
            const bool connected=m_5asConnected && !m_5asBusy && !m_plipLearning;
            readLive->setEnabled(idle&&connected);
            verifyLive->setEnabled(idle&&connected);
            backupLive->setEnabled(idle&&connected);
            inspectRecoveryButton->setEnabled(idle&&connected);
            applyLive->setEnabled(idle&&connected);
            restoreLive->setEnabled(idle&&connected);
            restoreLocal->setEnabled(idle&&loaded&&!differences(baseline,current()).isEmpty());
            openImage->setEnabled(idle);openJson->setEnabled(idle);
            saveJson->setEnabled(idle&&loaded);compareJson->setEnabled(idle&&loaded);
            formPanel->setVisible(loaded);
            for(auto *w:flags)w->setEnabled(idle&&loaded);
            for(auto *w:masks)w->setEnabled(idle&&loaded);
            closeButton->setEnabled(idle);
        };
        const auto showDetails=[&](){
            if(!loaded){details->clear();return;}
            QStringList lines;
            const auto add=[&](const QVariantMap &map,const char *key,int label){
                const auto k=QString::fromLatin1(key);
                if(map.contains(k))lines<<I18n::text(label)+QStringLiteral(" : ")+map.value(k).toString();
            };
            const auto id=sourceDetails.value(QStringLiteral("identification")).toMap();
            add(id,"internalSerial",297762118);add(id,"externalSerial98MyCandidate",297762119);
            add(id,"manufactureWeek",297762120);add(id,"manufactureYear",297762121);
            add(id,"registeredRemoteCount",297762122);
            const auto timers=sourceDetails.value(QStringLiteral("timerDiagnostics")).toMap();
            add(timers,"noIgnitionSeconds",297762123);add(timers,"ignitionOnlySeconds",297762124);
            add(timers,"ignitionAndDoorSeconds",297762125);
            const auto lock=sourceDetails.value(QStringLiteral("superlockingDiagnostics")).toMap();
            if(lock.contains(QStringLiteral("complementaryFields")))
                lines<<I18n::text(297762126)+QStringLiteral(" : ")+
                    I18n::text(lock.value(QStringLiteral("complementaryFields")).toBool()?297762127:297762128);
            const auto now=current();
            for(int i=0;i<2;++i){
                const auto timing=ledTiming(i==0?now.ledPatternDisarmed:now.ledPatternArmed);
                lines<<I18n::text(297762115+i)+QStringLiteral(" — ")+I18n::text(297762129)
                    .arg(timing.value(QStringLiteral("onMsPerCycle")).toInt())
                    .arg(timing.value(QStringLiteral("offMsPerCycle")).toInt())
                    .arg(timing.value(QStringLiteral("pulsesPerCycle")).toInt());
            }
            const auto diff=differences(baseline,now);
            lines<<I18n::text(297762130).arg(diff.size());
            details->setPlainText(lines.join(QLatin1Char('\n')));
        };
        const auto formatDiff=[&](const QVariantMap &diff){
            QStringList lines;
            for(int i=0;i<6;++i){
                const QString key=QString::fromLatin1(names[i]);
                if(!diff.contains(key))continue;
                const auto pair=diff.value(key).toMap();
                const auto format=[i](const QVariant &v){
                    return i<4?I18n::text(v.toBool()?297762110:297762109):v.toString();
                };
                lines<<I18n::text(297762111+i)+QStringLiteral(" : ")+
                    format(pair.value(QStringLiteral("before")))+QStringLiteral(" → ")+
                    format(pair.value(QStringLiteral("after")));
            }
            return lines.join(QLatin1Char('\n'));
        };
        const auto finish=[&](){
            dialog.pending=false;update();
        };
        const auto loadResult=[&](bool ok,const QVariantMap &fields){
            Settings candidate;
            if(ok)ok=settingsFromFields(fields,&candidate);
            if(ok){
                loaded=false;
                applyValues(candidate);
                baseline=candidate;sourceDetails=fields;loaded=true;
            }
            showDetails();
            status->setText(I18n::text(ok?297762131:(loaded?297762145:297762132)));
            finish();
        };
        for(auto *w:flags)QObject::connect(w,QOverload<int>::of(&QComboBox::currentIndexChanged),&dialog,[&](int){showDetails();update();});
        for(auto *w:masks)QObject::connect(w,QOverload<int>::of(&QSpinBox::valueChanged),&dialog,[&](int){showDetails();update();});
        QObject::connect(m_5asWorker,&Lucas5AsWorker::configurationImageRead,&dialog,loadResult);
        QObject::connect(m_5asWorker,&Lucas5AsWorker::namedConfigurationRead,&dialog,loadResult);
        QObject::connect(m_5asWorker,&Lucas5AsWorker::liveConfigurationRead,&dialog,
            [&](bool ok,const QVariantMap &fields,const QString &){loadResult(ok,fields);});
        QObject::connect(m_5asWorker,&Lucas5AsWorker::liveConfigurationVerified,&dialog,
            [&](bool ok,bool matches,const QVariantMap &diff,const QString &){
                showDetails();
                status->setText(I18n::text(!ok?297762132:matches?297762133:297762134));
                if(ok&&!matches)details->appendPlainText(formatDiff(diff));
                finish();
            });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::liveNamedConfigurationSaved,&dialog,
            [&](bool ok,const QString &,const QString &){
                status->setText(I18n::text(ok?297762142:297762143));
                finish();
            });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::liveConfigurationRecoveryInspected,&dialog,
            [&](bool referencesOk,int state,const QVariantMap &fields){
                showDetails();
                if(!referencesOk)status->setText(I18n::text(297762132));
                else{
                    const auto recovery=static_cast<RecoveryState>(state);
                    int key=297762152;
                    switch(recovery){
                    case RecoveryState::Original:key=297762153;break;
                    case RecoveryState::Target:key=297762154;break;
                    case RecoveryState::Mixed:key=297762155;break;
                    case RecoveryState::Unexpected:key=297762156;break;
                    case RecoveryState::IdenticalReferences:key=297762157;break;
                    case RecoveryState::Unavailable:break;
                    }
                    status->setText(I18n::text(key));
                    if(!fields.isEmpty()){
                        details->appendPlainText(I18n::text(297762158));
                        for(int i=0;i<6;++i){
                            const auto k=QString::fromLatin1(names[i]);
                            if(!fields.contains(k))continue;
                            const auto v=fields.value(k).toMap();
                            const auto format=[i](const QVariant &value){
                                return i<4?I18n::text(value.toBool()?297762110:297762109):value.toString();
                            };
                            details->appendPlainText(I18n::text(297762111+i)+QStringLiteral(" : ")+
                                format(v.value(QStringLiteral("original")))+QStringLiteral(" / ")+
                                format(v.value(QStringLiteral("target")))+QStringLiteral(" / ")+
                                format(v.value(QStringLiteral("actual"))));
                        }
                    }
                }
                finish();
            });
        QObject::connect(m_5asWorker,&Lucas5AsWorker::liveConfigurationApplied,&dialog,
            [&](int state,bool writeAttempted,const QVariantMap &verifiedFields){
                int key=297762166;
                switch(static_cast<ApplyState>(state)){
                case ApplyState::OriginalMismatch:key=297762167;break;
                case ApplyState::Unchanged:key=297762168;break;
                case ApplyState::Unverified:key=297762169;break;
                case ApplyState::Verified:key=297762170;break;
                case ApplyState::NormalModeNotRecovered:key=writeAttempted?297762171:297762172;break;
                case ApplyState::InvalidReferences:key=297762132;break;
                case ApplyState::Unavailable:break;
                }
                if(state==int(ApplyState::Verified) || state==int(ApplyState::Unchanged)){
                    Settings candidate;
                    if(settingsFromFields(verifiedFields,&candidate)){
                        loaded=false;
                        applyValues(candidate);
                        baseline=candidate;
                        sourceDetails=verifiedFields;
                        loaded=true;
                        showDetails();
                    }else key=297762132;
                }
                status->setText(I18n::text(key));
                finish();
            });
        const auto begin=[&](){
            dialog.pending=true;status->setText(I18n::text(297762135));update();
        };
        const auto failedQueue=[&](){
            status->setText(I18n::text(297762132));finish();
        };
        QObject::connect(readLive,&QPushButton::clicked,&dialog,[&](){
            if(dialog.pending || !m_5asConnected || m_5asBusy)return;
            begin();
            if(!QMetaObject::invokeMethod(m_5asWorker,"readLiveConfiguration",Qt::QueuedConnection))failedQueue();
        });
        QObject::connect(openImage,&QPushButton::clicked,&dialog,[&](){
            const auto path=QFileDialog::getOpenFileName(&dialog,I18n::text(297762104),QString(),I18n::text(297762136));
            if(path.isEmpty())return;
            begin();
            if(!QMetaObject::invokeMethod(m_5asWorker,"readConfigurationImage",Qt::QueuedConnection,Q_ARG(QString,path)))failedQueue();
        });
        QObject::connect(openJson,&QPushButton::clicked,&dialog,[&](){
            const auto path=QFileDialog::getOpenFileName(&dialog,I18n::text(297762105),QString(),I18n::text(297762137));
            if(path.isEmpty())return;
            begin();
            if(!QMetaObject::invokeMethod(m_5asWorker,"readNamedConfiguration",Qt::QueuedConnection,Q_ARG(QString,path)))failedQueue();
        });
        QObject::connect(saveJson,&QPushButton::clicked,&dialog,[&](){
            if(!loaded || dialog.pending)return;
            auto path=QFileDialog::getSaveFileName(&dialog,I18n::text(297762106),QStringLiteral("Lucas5AS.json"),I18n::text(297762137),nullptr,QFileDialog::DontConfirmOverwrite);
            if(path.isEmpty())return;
            if(!path.endsWith(QStringLiteral(".json"),Qt::CaseInsensitive))path+=QStringLiteral(".json");
            const bool ok=saveNewNamedSettingsFile(path,current());
            status->setText(I18n::text(ok?297762138:297762139));
        });
        QObject::connect(compareJson,&QPushButton::clicked,&dialog,[&](){
            if(!loaded || dialog.pending)return;
            const auto path=QFileDialog::getOpenFileName(&dialog,I18n::text(297762107),QString(),I18n::text(297762137));
            if(path.isEmpty())return;
            QFile file(path);Settings reference;
            const bool ok=file.open(QIODevice::ReadOnly)&&file.size()<=4096&&
                parseNamedSettingsSnapshot(file.read(4097),&reference);
            showDetails();
            if(!ok){status->setText(I18n::text(297762132));return;}
            const auto diff=differences(reference,current());
            status->setText(I18n::text(diff.isEmpty()?297762133:297762134));
            if(!diff.isEmpty())details->appendPlainText(formatDiff(diff));
        });
        QObject::connect(verifyLive,&QPushButton::clicked,&dialog,[&](){
            if(dialog.pending || !m_5asConnected || m_5asBusy)return;
            const auto path=QFileDialog::getOpenFileName(&dialog,I18n::text(297762108),QString(),I18n::text(297762137));
            if(path.isEmpty())return;
            begin();
            if(!QMetaObject::invokeMethod(m_5asWorker,"verifyLiveConfigurationFile",Qt::QueuedConnection,Q_ARG(QString,path)))failedQueue();
        });
        QObject::connect(backupLive,&QPushButton::clicked,&dialog,[&](){
            if(dialog.pending || !m_5asConnected || m_5asBusy || m_plipLearning)return;
            auto path=QFileDialog::getSaveFileName(&dialog,I18n::text(297762140),
                QStringLiteral("Lucas5AS-original.json"),I18n::text(297762137),
                nullptr,QFileDialog::DontConfirmOverwrite);
            if(path.isEmpty())return;
            if(!path.endsWith(QStringLiteral(".json"),Qt::CaseInsensitive))path+=QStringLiteral(".json");
            begin();
            if(!QMetaObject::invokeMethod(m_5asWorker,"saveLiveNamedConfiguration",
                    Qt::QueuedConnection,Q_ARG(QString,path)))failedQueue();
        });
        QObject::connect(restoreLocal,&QPushButton::clicked,&dialog,[&](){
            if(dialog.pending || !loaded)return;
            loaded=false;
            applyValues(baseline);
            loaded=true;
            showDetails();
            status->setText(I18n::text(297762144));
            update();
        });
        QObject::connect(inspectRecoveryButton,&QPushButton::clicked,&dialog,[&](){
            if(dialog.pending || !m_5asConnected || m_5asBusy || m_plipLearning)return;
            const auto original=QFileDialog::getOpenFileName(&dialog,I18n::text(297762150),QString(),I18n::text(297762137));
            if(original.isEmpty())return;
            const auto target=QFileDialog::getOpenFileName(&dialog,I18n::text(297762151),QString(),I18n::text(297762137));
            if(target.isEmpty())return;
            begin();
            if(!QMetaObject::invokeMethod(m_5asWorker,"inspectLiveConfigurationRecovery",
                Qt::QueuedConnection,Q_ARG(QString,original),Q_ARG(QString,target)))failedQueue();
        });
        const auto chooseAndApply=[&](bool restore){
            if(dialog.pending || !m_5asConnected || m_5asBusy || m_plipLearning)return;
            const auto originalPath=QFileDialog::getOpenFileName(&dialog,
                I18n::text(297762163),QString(),I18n::text(297762137));
            if(originalPath.isEmpty())return;
            const auto targetPath=QFileDialog::getOpenFileName(&dialog,
                I18n::text(restore?297762150:297762151),QString(),I18n::text(297762137));
            if(targetPath.isEmpty())return;
            Settings expected,target;
            if(!loadNamedSettingsFile(originalPath,&expected) || !loadNamedSettingsFile(targetPath,&target)){
                status->setText(I18n::text(297762132));return;
            }
            const auto diff=differences(expected,target);
            if(diff.isEmpty()){status->setText(I18n::text(297762173));return;}
            QMessageBox confirm(QMessageBox::Warning,I18n::text(restore?297762160:297762159),
                I18n::text(297762164)+QStringLiteral("\n\n")+formatDiff(diff),
                QMessageBox::Ok|QMessageBox::Cancel,&dialog);
            confirm.setTextFormat(Qt::PlainText);
            confirm.setDefaultButton(QMessageBox::Cancel);
            confirm.button(QMessageBox::Ok)->setText(I18n::text(297762165));
            confirm.button(QMessageBox::Cancel)->setText(I18n::text(16966));
            if(confirm.exec()!=QMessageBox::Ok || !m_5asConnected || m_5asBusy)return;
            begin();
            if(!QMetaObject::invokeMethod(m_5asWorker,"applyLiveConfiguration",
                    Qt::QueuedConnection,Q_ARG(QVariantMap,values(expected)),
                    Q_ARG(QVariantMap,values(target))))failedQueue();
        };
        QObject::connect(applyLive,&QPushButton::clicked,&dialog,[&](){chooseAndApply(false);});
        QObject::connect(restoreLive,&QPushButton::clicked,&dialog,[&](){chooseAndApply(true);});
        update();
        dialog.exec();
        m_5asConfigurationOpen=false;
        sync5AsPolling();
        update5AsButtons();
    }
    void show5AsFields()
    {
        static const char *const fields[]={
            "model","serial","ignition","doors","bonnet","possibleBoot",
            "plip1","plip2","plip3","plip4"
        };
        // Preserve the ten existing rows and append only input levels
        // actually present in the most recent coherent status reply.
        // Missing data is not a low level. No extra serial request.
        static const char *const inputNames[]={
            "ignitionSwitchInput","lockBarrelInput","driverDoorSwitchInput",
            "passengerDoorSwitchInput","driverSillUpInput","driverSillDownInput",
            "passengerSillUpInput","bonnetSwitchInput","bootSwitchInput",
            "inertiaSwitchInput","volumetricSensorInput"
        };
        const auto inputs=m_5asFields.value(QStringLiteral("revillInputLevels")).toMap();
        int available=0;
        for(const auto *name:inputNames)
            if(inputs.contains(QString::fromLatin1(name)))++available;
        const int rows=m_5asFields.isEmpty()?0:10;
        m_5asTable->setRowCount(rows+available);
        for(int row=0;row<rows;++row){
            const QString label=I18n::text(16910+row);
            const QString value=m_5asFields.value(
                QString::fromLatin1(fields[row])).toString();
            QTableWidgetItem *left=new QTableWidgetItem(label);
            QTableWidgetItem *right=new QTableWidgetItem(value);
            left->setToolTip(label);
            right->setToolTip(value);
            m_5asTable->setItem(row,0,left);
            m_5asTable->setItem(row,1,right);
        }
        int row=rows;
        for(int i=0;i<11;++i){
            const QString key=QString::fromLatin1(inputNames[i]);
            if(!inputs.contains(key))continue;
            const QString label=I18n::text(297762186+i);
            const QString value=I18n::text(inputs.value(key).toBool()?297762198:297762197);
            auto *left=new QTableWidgetItem(label);
            auto *right=new QTableWidgetItem(value);
            const QString help=label+QStringLiteral("\n")+I18n::text(297762199);
            left->setToolTip(help);
            right->setToolTip(value+QStringLiteral("\n")+I18n::text(297762199));
            m_5asTable->setItem(row,0,left);
            m_5asTable->setItem(row,1,right);
            ++row;
        }
    }
    void connect5As()
    {
        if(m_5asBusy || m_5asConnected)return;
        const QList<DetectedSerialAdapter> adapters=
            SerialAdapterDetector::availableAdapters();
        QStringList ports;
        for(const DetectedSerialAdapter &adapter:adapters)
            if(adapter.detectedBySystem && !adapter.qtPortName.isEmpty() &&
               !ports.contains(adapter.qtPortName))
                ports.append(adapter.qtPortName);
        if(ports.isEmpty()){
            set5AsStatus(16825);
            if(m_plipPendingConnect){
                m_plipPendingConnect=false;
                setPlipStatus(16957);
                updatePlipButtons();
            }
            return;
        }
        m_5asFields.clear();
        m_5asPort.clear();
        m_5asLiveActive=false;
        if(m_5asLiveTimer)m_5asLiveTimer->stop();
        m_5asTrace->clear();
        show5AsFields();
        update5AsPort();
        m_5asCancelRequested=false;
        m_5asBusy=true;
        m_5asConnecting=true;
        m_5asWorker->allowRequests();
        set5AsStatus(16900);
        update5AsButtons();
        if(!QMetaObject::invokeMethod(m_5asWorker,"connectCandidates",
                                  Qt::QueuedConnection,Q_ARG(QStringList,ports))){
            m_5asBusy=false;
            m_5asConnecting=false;
            m_5asPort.clear();
            m_plipPendingConnect=false;
            setPlipStatus(16957);
            set5AsStatus(16902);
            update5AsPort();
            update5AsButtons();
        }
    }
    void disconnect5As()
    {
        if(m_5asCancelRequested||(!m_5asBusy && !m_5asConnected))return;
        // Only cancel in-flight work after the closing request was accepted
        // by the worker queue. Otherwise keep its real current state.
        if(!QMetaObject::invokeMethod(m_5asWorker,"disconnectModule",
                                  Qt::QueuedConnection)){
            set5AsStatus(16904);
            return;
        }
        m_5asLiveActive=false;
        m_plipMonitoring=false;
        m_plipPendingConnect=false;
        setPlipStatus(16946);
        sync5AsPolling();
        m_5asCancelRequested=true;
        m_5asWorker->requestCancel();
        m_5asBusy=true;
        update5AsButtons();
    }
    void read5As()
    {
        if(!m_5asConnected || m_5asBusy || m_plipLearning || m_5asActiveLockOutput>=0)return;
        m_5asBusy=true;
        set5AsStatus(16903);
        update5AsButtons();
        if(!QMetaObject::invokeMethod(m_5asWorker,"readStatus",
                                  Qt::QueuedConnection)){
            m_5asBusy=false;
            m_5asFields.clear();
            show5AsFields();
            m_5asLiveActive=false;
            if(m_plipMonitoring){
                m_plipMonitoring=false;
                setPlipStatus(16958);
            }
            sync5AsPolling();
            set5AsStatus(16904);
            update5AsButtons();
        }
    }

    void toggle5AsLive()
    {
        if(m_5asCancelRequested||!m_5asConnected || m_plipLearning)return;
        m_5asLiveActive=!m_5asLiveActive;
        sync5AsPolling();
        if(m_5asLiveActive && !m_5asBusy)read5As();
        update5AsButtons();
    }

    void test5AsOutput(int output)
    {
        quint8 start=0,stop=0;
        if(!m_5asConnected || m_5asBusy || m_plipLearning || m_plipLearningPending ||
           m_5asActiveLockOutput>=0 || Lucas5AsProtocol::isLockOutput(output) ||
           !Lucas5AsProtocol::outputTestCommands(output,&start,&stop))return;
        // This physical output may operate audible or visible vehicle
        // equipment. Explain the consequence and require an affirmative
        // choice BEFORE queueing any diagnostic test command.
        const int warningKey=output==8?16930:(output==9?16931:16932);
        QMessageBox confirmation(QMessageBox::Warning,I18n::text(16929),
                                 I18n::text(warningKey),
                                 QMessageBox::Ok|QMessageBox::Cancel,this);
        confirmation.setDefaultButton(QMessageBox::Cancel);
        confirmation.button(QMessageBox::Ok)->setText(I18n::text(16933));
        confirmation.button(QMessageBox::Cancel)->setText(I18n::text(16934));
        if(confirmation.exec()!=QMessageBox::Ok)return;
        if(!m_5asConnected || m_5asBusy || m_plipLearning || m_plipLearningPending)return;
        m_5asBusy=true;
        update5AsButtons();
        if(!QMetaObject::invokeMethod(m_5asWorker,"pulseOutput",
                                  Qt::QueuedConnection,Q_ARG(int,output))){
            m_5asBusy=false;
            set5AsStatus(16928);
            update5AsButtons();
        }
    }

    void start5AsLockOutput(int output)
    {
        if(!m_5asConnected || m_5asBusy || m_plipLearning || m_plipLearningPending ||
           m_5asActiveLockOutput>=0 || !Lucas5AsProtocol::isLockOutput(output))return;
        QMessageBox confirm(QMessageBox::Warning,I18n::text(16929),I18n::text(297762178),
                            QMessageBox::Ok|QMessageBox::Cancel,this);
        confirm.setDefaultButton(QMessageBox::Cancel);
        confirm.button(QMessageBox::Ok)->setText(I18n::text(16933));
        confirm.button(QMessageBox::Cancel)->setText(I18n::text(16934));
        if(confirm.exec()!=QMessageBox::Ok || !m_5asConnected || m_5asBusy ||
           m_plipLearning || m_plipLearningPending || m_5asActiveLockOutput>=0)return;
        m_5asBusy=true;
        update5AsButtons();
        if(!QMetaObject::invokeMethod(m_5asWorker,"startLockOutput",
                                     Qt::QueuedConnection,Q_ARG(int,output))){
            m_5asBusy=false;
            set5AsStatus(16928);
            update5AsButtons();
        }
    }

    void stop5AsLockOutput()
    {
        if(!m_5asConnected || m_5asBusy || m_5asActiveLockOutput<0)return;
        m_5asBusy=true;
        update5AsButtons();
        if(!QMetaObject::invokeMethod(m_5asWorker,"stopLockOutput",Qt::QueuedConnection)){
            m_5asBusy=false;
            set5AsStatus(297762183);
            update5AsButtons();
        }
    }

    void save5AsLog()
    {
        if(m_5asTrace->toPlainText().isEmpty())return;
        const QString path=QFileDialog::getSaveFileName(
            this,I18n::text(16935),QStringLiteral("Lucas5AS-Diagnostic.log"),
            I18n::text(16936));
        if(path.isEmpty())return;
        QFile file(path);
        const QByteArray content=m_5asTrace->toPlainText().toUtf8();
        if(!file.open(QIODevice::WriteOnly|QIODevice::Truncate|QIODevice::Text) ||
           file.write(content)!=content.size()){
            set5AsStatus(16938);
            return;
        }
        file.close();
        set5AsStatus(16937,path);
    }

    void setStatus(int key,const QString &arg=QString())
    {
        m_statusKey=key;
        m_statusArg=arg;
        updateStatus();
    }
    void updateStatus()
    {
        const QString translated=I18n::text(m_statusKey);
        m_status->setText(m_statusArg.isEmpty()?translated:translated.arg(m_statusArg));
    }
    void updatePortLabels()
    {
        m_portLabel->setText(m_port.isEmpty()?QString():I18n::text(16823).arg(m_port));
        m_rawLabel->setText(m_raw.isEmpty()?QString():I18n::text(16824).arg(m_raw));
    }
    void updateButtons()
    {
        updateUiConnectionProgress(m_rc5Progress,m_connected?UiConnectionState::Connected:
            (m_rc5Connecting?UiConnectionState::Connecting:UiConnectionState::Disconnected));
        m_connect->setEnabled(!m_connected && !m_busy);
        m_disconnect->setEnabled(!m_cancelRequested && (m_connected || m_busy));
        m_read->setEnabled(m_connected && !m_busy);
        m_identify->setEnabled(m_connected && !m_busy);
        m_clear->setEnabled(m_connected && !m_busy);
        m_saveRc5Log->setEnabled(!m_rc5Trace.isEmpty());
    }
    void applyRc5Connection(bool connected,const QString &port)
    {
        const bool closedSession=m_connected;
        const bool cancelledProbe=m_rc5Connecting && m_cancelRequested;
        m_busy=connected; // The worker performs the first read before going idle.
        m_connected=connected;
        m_rc5Connecting=false;
        m_cancelRequested=false;
        m_port=port;
        if(connected){
            setStatus(16811,port);
        }else{
            m_raw.clear();
            m_faults.clear();
            showFaults();
            setStatus(closedSession?16809:(cancelledProbe?16826:16812));
        }
        updatePortLabels();
        updateButtons();
    }
    void showFaults()
    {
        m_table->setRowCount(m_faults.size());
        for(int row=0;row<m_faults.size();++row){
            const QVariantMap info=m_faults.at(row).toMap();
            const int id=info.value(QStringLiteral("code")).toInt();
            const int key=info.value(QStringLiteral("descriptionKey")).toInt();
            const QString code=QStringLiteral("%1").arg(id,4,16,QLatin1Char('0')).toUpper();
            const QString state=I18n::text(
                info.value(QStringLiteral("known")).toBool()
                ?(info.value(QStringLiteral("historical")).toBool()?16832:16831)
                :16833);
            const QString details=I18n::text(key);
            const QStringList values={code,state,details};
            for(int col=0;col<3;++col){
                QTableWidgetItem *cell=new QTableWidgetItem(values.at(col));
                QString tooltip=values.at(col);
                if(col==2 && info.contains(QStringLiteral("supplementaryValue")))
                    tooltip+=QLatin1Char('\n')+I18n::text(297763022)
                        .arg(info.value(QStringLiteral("supplementaryValue")).toInt());
                cell->setToolTip(tooltip);
                m_table->setItem(row,col,cell);
            }
        }
    }
    void connectRc5()
    {
        if(m_busy || m_connected)return;
        const QList<DetectedSerialAdapter> adapters=
            SerialAdapterDetector::availableAdapters();
        QStringList ports;
        for(const DetectedSerialAdapter &adapter:adapters)
            if(adapter.detectedBySystem && !adapter.qtPortName.isEmpty() &&
               !ports.contains(adapter.qtPortName))
                ports.append(adapter.qtPortName);
        if(ports.isEmpty()){
            setStatus(16825);
            return;
        }
        m_faults.clear();
        m_raw.clear();
        m_port.clear();
        m_rc5Trace.clear();
        showFaults();
        updatePortLabels();
        m_cancelRequested=false;
        m_busy=true;
        m_rc5Connecting=true;
        m_worker->allowRequests();
        setStatus(16810);
        updateButtons();
        if(!QMetaObject::invokeMethod(m_worker,"connectCandidates",Qt::QueuedConnection,
                                     Q_ARG(QStringList,ports)))
            applyRc5Connection(false,QString());
    }
    void disconnectRc5()
    {
        if(m_cancelRequested || (!m_busy && !m_connected))return;
        if(!QMetaObject::invokeMethod(m_worker,"disconnectModule",Qt::QueuedConnection))return;
        m_cancelRequested=true;
        m_worker->requestCancel();
        m_busy=true;
        updateButtons();
    }
    void readRc5Identification()
    {
        if(!m_connected || m_busy)return;
        if(!QMetaObject::invokeMethod(m_worker,"readIdentification",Qt::QueuedConnection)){
            setStatus(297763004);
            return;
        }
        m_busy=true;
        setStatus(297763003);
        updateButtons();
    }
    void showRc5Identification(const QVariantMap &identity,const QString &raw)
    {
        const QByteArray payload=identity.value(QStringLiteral("payload")).toByteArray();
        const QString unavailable=I18n::text(297763011);
        const int variant=identity.value(QStringLiteral("variant")).toInt();
        const QString type=variant==1?QStringLiteral("EC5"):(variant==2?QStringLiteral("RC5"):
            (identity.contains(QStringLiteral("variant"))?I18n::text(16833):unavailable));
        QStringList lines;
        if(payload.size()<15)lines<<I18n::text(297763010).arg(payload.size());
        lines<<I18n::text(297763005).arg(type);
        lines<<I18n::text(297763006).arg(identity.value(QStringLiteral("barcode"),unavailable).toString());
        if(identity.contains(QStringLiteral("configuration"))){
            const int cfg=identity.value(QStringLiteral("configuration")).toInt();
            const int mask=identity.value(QStringLiteral("circuits")).toInt();
            QStringList circuits;
            for(int bit=0;bit<5;++bit)if(mask&(1<<bit))circuits<<I18n::text(297763012+bit);
            QString configuration=circuits.isEmpty()?I18n::text(297763017):circuits.join(QStringLiteral(", "));
            if(cfg<0xE0)configuration=cfg==1
                ?QStringLiteral("%1 (%2)").arg(configuration,I18n::text(297763019))
                :I18n::text(297763018);
            lines<<I18n::text(297763007).arg(configuration);
            lines<<I18n::text(297763008).arg(QStringLiteral("%1").arg(cfg,2,16,QLatin1Char('0')).toUpper());
        }else{
            lines<<I18n::text(297763007).arg(unavailable);
        }
        lines<<I18n::text(297763009).arg(payload.isEmpty()?unavailable:Rc5Protocol::hexBytes(payload));
        lines<<I18n::text(297763020).arg(raw);
        QMessageBox message(QMessageBox::Information,I18n::text(297763002),
                            QString(),QMessageBox::Ok,this);
        message.setTextFormat(Qt::PlainText);
        message.setText(lines.join(QLatin1Char('\n')));
        message.button(QMessageBox::Ok)->setText(I18n::text(16897));
        message.exec();
    }
    void readRc5()
    {
        if(!m_connected || m_busy)return;
        if(!QMetaObject::invokeMethod(m_worker,"readFaults",Qt::QueuedConnection)){
            setStatus(16816);
            return;
        }
        m_busy=true;
        setStatus(16813);
        updateButtons();
    }
    void clearRc5()
    {
        if(!m_connected || m_busy)return;
        if(!QMetaObject::invokeMethod(m_worker,"clearFaults",Qt::QueuedConnection)){
            setStatus(16819);
            return;
        }
        m_busy=true;
        setStatus(16817);
        updateButtons();
    }
    void saveRc5Log()
    {
        if(m_rc5Trace.isEmpty())return;
        const QString path=QFileDialog::getSaveFileName(this,I18n::text(16935),
            QStringLiteral("SRS-RC5-Diagnostic.log"),QStringLiteral("SRS-RC5 (*.log)"));
        if(path.isEmpty())return;
        const QByteArray content=(m_rc5Trace.join(QLatin1Char('\n'))+QLatin1Char('\n')).toUtf8();
        QSaveFile file(path);
        if(!file.open(QIODevice::WriteOnly) || file.write(content)!=content.size() || !file.commit()){
            setStatus(16938);
            return;
        }
        setStatus(16937,path);
    }

    QFrame *m_panels[3]={nullptr,nullptr,nullptr};
    QLabel *m_headings[3]={nullptr,nullptr,nullptr};
    QFrame *m_dividers[3]={nullptr,nullptr,nullptr};
    QPushButton *m_cableHelpButtons[3]={nullptr,nullptr,nullptr};
    QWidget *m_rc5Progress=nullptr;
    QLabel *m_status=nullptr;
    QLabel *m_portLabel=nullptr;
    QLabel *m_rawLabel=nullptr;
    QLabel *m_cableNote=nullptr;
    QPushButton *m_connect=nullptr;
    QPushButton *m_disconnect=nullptr;
    QPushButton *m_read=nullptr;
    QPushButton *m_clear=nullptr;
    QPushButton *m_saveRc5Log=nullptr;
    QPushButton *m_identify=nullptr;
    QTableWidget *m_table=nullptr;
    QThread m_rc5Thread;
    Rc5Worker *m_worker=nullptr;
    QVariantList m_faults;
    QString m_port,m_raw,m_statusArg;
    QStringList m_rc5Trace;
    int m_statusKey=16809;
    bool m_connected=false;
    bool m_rc5Connecting=false;
    bool m_busy=false;
    bool m_cancelRequested=false;

    QPointer<MEMSInterface> m_engine;
    QPushButton *m_engineImmobiliserTest=nullptr;
    QPushButton *m_engineImmobiliserAssociate=nullptr;
    QPushButton *m_engineImmobiliserEnable=nullptr;
    QPushButton *m_engineImmobiliserDisable=nullptr;
    QPushButton *m_engineRemoteArmedTest=nullptr;
    QPushButton *m_engineRemoteDisarmedTest=nullptr;
    quint64 m_engineImmobiliserToken=0,m_legacySignalToken=0;

    // Lucas 5AS owns its independent thread/serial port/diagnostic workspace.
    QThread m_5asThread;
    Lucas5AsWorker *m_5asWorker=nullptr;
    QWidget *m_5asProgress=nullptr;
    QLabel *m_5asStatus=nullptr;
    QLabel *m_5asPortLabel=nullptr;
    QLabel *m_5asCableNote=nullptr;
    QPushButton *m_5asConnect=nullptr;
    QPushButton *m_5asDisconnect=nullptr;
    QPushButton *m_5asRead=nullptr;
    QPushButton *m_5asLive=nullptr;
    QPushButton *m_5asHorn=nullptr;
    QPushButton *m_5asLed=nullptr;
    QPushButton *m_5asHazards=nullptr;
    QPushButton *m_5asLockTests=nullptr;
    QPushButton *m_5asLockStop=nullptr;
    int m_5asActiveLockOutput=-1;
    QPushButton *m_5asSaveLog=nullptr;
    QPushButton *m_5asConfiguration=nullptr;
    bool m_5asConfigurationOpen=false;
    QTimer *m_5asLiveTimer=nullptr;
    QTableWidget *m_5asTable=nullptr;
    QPlainTextEdit *m_5asTrace=nullptr;
    QVariantMap m_5asFields;
    QString m_5asPort,m_5asStatusArg;
    int m_5asStatusKey=16809;
    bool m_5asConnected=false;
    bool m_5asConnecting=false;
    bool m_5asBusy=false;
    bool m_5asCancelRequested=false;
    bool m_5asLiveActive=false;
    // PLIP monitor and confirmed learning share the existing 5AS worker.
    Lucas5AsPlip::Monitor m_plipTracker;
    QPushButton *m_plipControl=nullptr;
    QPushButton *m_plipReset=nullptr;
    QPushButton *m_plipLearnStart=nullptr;
    QPushButton *m_plipLearnStop=nullptr;
    QLabel *m_plipLearningStatus=nullptr;
    QLabel *m_plipIntro=nullptr;
    QLabel *m_plipStatus=nullptr;
    QLabel *m_plipLastEvent=nullptr;
    QLabel *m_plipWarning=nullptr;
    QTableWidget *m_plipTable=nullptr;
    QString m_plipLastSlots,m_plipLastTime;
    int m_plipStatusKey=16946;
    int m_plipLearningStatusKey=16962;
    bool m_plipMonitoring=false;
    bool m_plipPendingConnect=false;
    bool m_plipLearning=false;
    bool m_plipLearningPending=false;
    bool m_plipLearningActionStart=false;
};
#endif // OTHERCONTROLUNITSTAB_H

