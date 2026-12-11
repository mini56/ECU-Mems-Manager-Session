#ifndef MEMS2JTESTTAB_H
#define MEMS2JTESTTAB_H
#include "memsinterface.h"
#include "i18n.h"
#include "mems2jfaultpresentation.h"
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
#include <QComboBox>
#include <QMessageBox>
#include <QJsonDocument>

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
        auto *instrumentButtons=new QHBoxLayout;
        m_instrument=new QComboBox(this);m_instrument->setObjectName(QStringLiteral("mems2jInstrumentSelection"));
        m_runInstrument=new QPushButton(this);m_runInstrument->setObjectName(QStringLiteral("mems2jInstrumentRun"));
        instrumentButtons->addWidget(m_instrument,1);instrumentButtons->addWidget(m_runInstrument);root->addLayout(instrumentButtons);
        m_instrument->setEnabled(false);m_runInstrument->setEnabled(false);
        m_eventsTitle=new QLabel(this);root->addWidget(m_eventsTitle);
        m_events=new QPlainTextEdit(this);m_events->setReadOnly(true);m_events->setMaximumBlockCount(5000);
        m_events->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));root->addWidget(m_events,1);
        retranslate();m_status->setText(I18n::text(19017));m_stop->setEnabled(false);m_open->setEnabled(false);
        connect(m_start,&QPushButton::clicked,this,[this]{
            auto *button=window()->findChild<QPushButton*>(QStringLiteral("m_connectButton"));
            if(m_active||!m_mems||!button||!button->isEnabled()||m_mems->isConnected()){
                m_status->setText(I18n::text(19057));return;
            }
            m_folder.clear();m_open->setEnabled(false);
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
        connect(m_open,&QPushButton::clicked,this,[this]{
            const QString folder=EcuCommunicationLog::resolveDirectory(m_folder);
            if(!folder.isEmpty())QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
        });
        if(!m_mems){m_start->setEnabled(false);return;}
        // No automatic observation or command: the button is the only entry.
        connect(m_observe,&QPushButton::clicked,this,[this]{
            if(m_observationToken||!m_mems->isConnected())return;
            m_observationToken=m_mems->request2JIacObservation();
            if(m_observationToken){m_experimentId=0;m_requestLog=EcuCommunicationLog::currentPath();}
            append(m_observationToken?translated("Lecture IAC demandée — moteur arrêté obligatoire.","IAC read requested — engine must be stopped.","IAC-Lesung angefordert — Motor muss stehen.","Lettura IAC richiesta — motore spento obbligatorio.","Lectura IAC solicitada — motor parado obligatorio.","Leitura IAC pedida — motor parado obrigatório.","IAC-uitlezing aangevraagd — motor moet stilstaan.","IACの読み出しを要求しました。エンジン停止が必須です。"):I18n::text(19057));
            refreshObservation();
        });
        connect(m_cancelObserve,&QPushButton::clicked,this,[this]{if(m_observationToken)m_mems->cancel2JDiscreteTest(m_observationToken);});
        connect(m_runInstrument,&QPushButton::clicked,this,[this]{
            if(m_observationToken||m_recoveryRequired||!m_mems->isConnected())return;
            const auto epoch=m_connectionEpoch;
            const int selection=m_instrument->currentData().toInt();
            const quint8 id=quint8(selection>>8);const bool high=(selection&0xff)==0xff;
            const auto precautions=translated("Véhicule immobilisé, moteur arrêté. Vérifier la compatibilité du montage et prévoir une coupure d’alimentation sûre. Test temporisé puis demande de retour normal ; aucune confirmation physique automatique.","Vehicle immobilized, engine stopped. Check installation compatibility and prepare safe power isolation. Timed test followed by a return-to-normal request; no automatic physical confirmation.","Fahrzeug sichern, Motor aus. Einbauverträglichkeit prüfen und sichere Stromabschaltung vorbereiten. Zeitgesteuerter Test, danach Normalbetrieb anfordern; keine automatische physische Bestätigung.","Veicolo immobilizzato, motore spento. Verificare la compatibilità e predisporre un isolamento sicuro. Test temporizzato seguito dalla richiesta di ritorno normale; nessuna conferma fisica automatica.","Vehículo inmovilizado, motor parado. Compruebe la compatibilidad y prepare una desconexión segura. Prueba temporizada y solicitud de retorno normal; sin confirmación física automática.","Veículo imobilizado, motor parado. Verificar a compatibilidade e preparar um corte seguro. Teste temporizado e pedido de retorno normal; sem confirmação física automática.","Voertuig vastgezet, motor uit. Controleer de compatibiliteit en bereid veilige stroomonderbreking voor. Getimede test met terugkeer naar normaal; geen automatische fysieke bevestiging.","車両を固定し、エンジンを停止してください。取り付けの適合性を確認し、安全に電源を遮断できるようにしてください。時間制限付きテスト後に通常制御への復帰を要求します。実際の作動は自動確認されません。");
            if(QMessageBox::question(this,QStringLiteral("MEMS 2J"),precautions,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(epoch!=m_connectionEpoch||m_observationToken||m_recoveryRequired||!isVisible()||!m_mems->isConnected())return;
            m_observationToken=m_mems->request2JInstrumentExperiment(id,high,true);
            if(m_observationToken){m_experimentId=id;m_requestLog=EcuCommunicationLog::currentPath();append(m_instrument->currentText());}
            else append(I18n::text(19057));
            refreshObservation();
        });
        connect(m_mems,&MEMSInterface::discrete2JTestFinished,this,[this](quint64 token,int id,const QVariantMap &report){
            if(id!=m_experimentId||!m_observationToken||token!=m_observationToken)return;
            m_observationToken=0;
            if(id==0)append(translated("Résultat lecture seule — états logiques, pas de confirmation mécanique.","Read-only result — logical states, not mechanical confirmation.","Nur-Lese-Ergebnis — logische Zustände, keine mechanische Bestätigung.","Risultato in sola lettura — stati logici, non conferma meccanica.","Resultado de solo lectura — estados lógicos, sin confirmación mecánica.","Resultado só de leitura — estados lógicos, sem confirmação mecânica.","Alleen-lezenresultaat — logische toestanden, geen mechanische bevestiging.","読み出し専用の結果：論理状態であり、機械的な作動は確認されていません。"));
            const auto json=QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact));
            if(id==0){for(auto it=report.cbegin();it!=report.cend();++it)append(it.key()+QStringLiteral(" = ")+it.value().toString());}
            else append(json);
            if(!m_requestLog.isEmpty()&&m_requestLog==EcuCommunicationLog::currentPath())
                EcuCommunicationLog::note(QStringLiteral("MEMS2J experiment %1: ").arg(id,2,16,QLatin1Char('0'))+json);
            m_requestLog.clear();
            if(id!=0&&report.value(QStringLiteral("recovery_required")).toBool()){
                m_recoveryRequired=true;
                const auto warning=translated("Retour normal non garanti : sécuriser le véhicule et vérifier la sortie physiquement.","Normal control not guaranteed: secure the vehicle and check the output physically.","Normalbetrieb nicht garantiert: Fahrzeug sichern und Ausgang physisch prüfen.","Controllo normale non garantito: mettere in sicurezza il veicolo e verificare fisicamente l’uscita.","Control normal no garantizado: asegure el vehículo y compruebe físicamente la salida.","Controlo normal não garantido: proteja o veículo e verifique fisicamente a saída.","Normale regeling niet gegarandeerd: beveilig het voertuig en controleer de uitgang fysiek.","通常制御への復帰は保証されません。車両を安全な状態にし、出力を実際に確認してください。");
                append(warning);if(window()->isVisible()){auto *box=new QMessageBox(QMessageBox::Warning,QStringLiteral("MEMS 2J"),warning,QMessageBox::Ok,window());box->setAttribute(Qt::WA_DeleteOnClose);box->open();}
            }
            if(id==0&&(report.isEmpty()||!report.value(QStringLiteral("engine_stopped")).toBool()))
                append(translated("Lecture non effectuée : régime nul non confirmé.","Read not performed: zero RPM not confirmed.","Lesung nicht ausgeführt: Drehzahl null nicht bestätigt.","Lettura non eseguita: regime zero non confermato.","Lectura no realizada: régimen cero no confirmado.","Leitura não realizada: rotação zero não confirmada.","Uitlezing niet uitgevoerd: nul toerental niet bevestigd.","読み出し未実施：回転数ゼロを確認できませんでした。"));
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
            ++m_connectionEpoch;m_recoveryRequired=false;
            if(m_active&&m_mems->ecuFamily()==MemsEcuFamily::Mems2J){m_status->setText(I18n::text(19019));append(I18n::text(19019));}
        });
        connect(m_mems,&MEMSInterface::structuredDiagnosticReceipt,this,[this](const QVariantMap &values,const QString &family,const QStringList &faults){
            if(!m_active||family!=QStringLiteral("MEMS2J"))return;
            ++m_reads;
            const auto field=[&](const char *key){return values.contains(QString::fromLatin1(key))?values.value(QString::fromLatin1(key)).toString():QStringLiteral("--");};
            append(I18n::text(19025).arg(QString::number(m_reads),field("rpm"),field("battery_v"),field("map_kpa")));
            if(values.contains(QStringLiteral("faults_raw")))append(QStringLiteral("DTC: ")+field("faults_raw")+QStringLiteral(" ")+Mems2JFaultPresentation::labels(faults).join(QStringLiteral("; ")));
        });
        connect(m_mems,&MEMSInterface::failedToConnect,this,[this](const QString &port){if(m_active){append(I18n::text(19049).arg(port));finish(19051);}});
        connect(m_mems,&MEMSInterface::readError,this,[this]{if(m_active){append(I18n::text(19053));finish(19053);}});
        connect(m_mems,&MEMSInterface::disconnected,this,[this]{++m_connectionEpoch;if(m_active)finish(19018);refreshObservation();});
    }
    void retranslate(){
        m_title->setText(title());m_instruction->setText(I18n::text(19004));
        m_start->setText(I18n::text(19020));m_stop->setText(I18n::text(19021));m_open->setText(I18n::text(19023));m_eventsTitle->setText(I18n::text(19024));
        m_observe->setText(translated("Lire IAC et calibrations (moteur arrêté)","Read IAC and calibrations (engine stopped)","IAC und Kalibrierung lesen (Motor aus)","Leggi IAC e calibrazioni (motore spento)","Leer IAC y calibraciones (motor parado)","Ler IAC e calibrações (motor parado)","IAC en kalibraties lezen (motor uit)","IACと校正値を読み出す（エンジン停止）"));
        m_cancelObserve->setText(translated("Arrêter l’essai","Stop test","Test stoppen","Ferma test","Detener prueba","Parar teste","Test stoppen","テスト停止"));
        m_runInstrument->setText(translated("Tester l’instrument","Test instrument","Instrument testen","Test strumento","Probar instrumento","Testar instrumento","Instrument testen","計器テスト"));
        const int previous=m_instrument->currentIndex();m_instrument->clear();
        m_instrument->addItem(translated("B7 — signal compte-tours (FF)","B7 — tachometer signal (FF)","B7 — Drehzahlsignal (FF)","B7 — segnale contagiri (FF)","B7 — señal cuentarrevoluciones (FF)","B7 — sinal conta-rotações (FF)","B7 — toerentalsignaal (FF)","B7 — タコメーター信号 (FF)"),0xb7ff);
        m_instrument->addItem(translated("BA — jauge, mode FF","BA — gauge, FF mode","BA — Anzeige, Modus FF","BA — indicatore, modo FF","BA — indicador, modo FF","BA — indicador, modo FF","BA — meter, modus FF","BA — ゲージ、FFモード"),0xbaff);
        m_instrument->addItem(translated("BA — jauge, mode F0","BA — gauge, F0 mode","BA — Anzeige, Modus F0","BA — indicatore, modo F0","BA — indicador, modo F0","BA — indicador, modo F0","BA — meter, modus F0","BA — ゲージ、F0モード"),0xbaf0);
        m_instrument->addItem(QStringLiteral("A2 — MIL (FF)"),0xa2ff);
        if(previous>=0&&previous<m_instrument->count())m_instrument->setCurrentIndex(previous);
    }
private:
    static QString translated(const char *fr,const char *en,const char *de,const char *it,const char *es,const char *pt,const char *nl,const char *ja){
        const auto lang=I18n::language();
        return QString::fromUtf8(lang==QStringLiteral("fr")?fr:lang==QStringLiteral("de")?de:lang==QStringLiteral("it")?it:lang==QStringLiteral("es")?es:lang==QStringLiteral("pt")?pt:lang==QStringLiteral("nl")?nl:lang==QStringLiteral("ja")?ja:en);
    }
    void refreshObservation(){
        m_observe->setEnabled(m_mems&&m_mems->isConnected()&&m_mems->ecuFamily()==MemsEcuFamily::Mems2J&&m_mems->diagnosticMode()==MemsDiagnosticMode::Normal&&!m_observationToken);
        m_cancelObserve->setEnabled(m_observationToken!=0);
        m_instrument->setEnabled(m_observe->isEnabled()&&!m_recoveryRequired);
        m_runInstrument->setEnabled(m_instrument->isEnabled());
    }
    void append(const QString &line){m_events->appendPlainText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz "))+line);}
    void finish(int key){m_active=false;m_status->setText(I18n::text(key));m_start->setEnabled(true);m_stop->setEnabled(false);}
    MEMSInterface *m_mems=nullptr;
    QLabel *m_title=nullptr,*m_instruction=nullptr,*m_status=nullptr,*m_eventsTitle=nullptr;
    QPushButton *m_start=nullptr,*m_stop=nullptr,*m_open=nullptr,*m_observe=nullptr,*m_cancelObserve=nullptr;
    QComboBox *m_instrument=nullptr;
    QPushButton *m_runInstrument=nullptr;
    quint64 m_observationToken=0,m_connectionEpoch=0;
    int m_experimentId=0;
    bool m_recoveryRequired=false;
    QString m_requestLog;
    QPlainTextEdit *m_events=nullptr;
    QString m_folder;
    bool m_active=false;
    unsigned m_reads=0;
};
#endif
