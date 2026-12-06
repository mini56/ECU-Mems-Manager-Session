        m_firmware=new QLabel(raw);m_baseRaw=new QLabel(raw);m_transientRaw=new QLabel(raw);m_counterRaw=new QLabel(raw);m_mode=new QLabel(raw);
        for(QLabel *l:{m_firmware,m_baseRaw,m_transientRaw,m_counterRaw,m_mode}){l->setStyleSheet(QStringLiteral("border-bottom:1px solid #25313a;padding:4px 2px;"));rv->addWidget(l);}
        rv->addStretch();bottom->addWidget(raw,1);root->addLayout(bottom,1);
        m_clock.start();m_modeText=I18n::text(7912);clearValues();
    }

    void setMapping(const QString &firmware,bool mappingKnown,bool ecuConnected,quint16 baseAddr=0,quint16 transientAddr=0,quint16 counterAddr=0)
    {
        if(m_firmwareId!=firmware||m_baseAddr!=baseAddr||m_transientAddr!=transientAddr||m_counterAddr!=counterAddr){
            clearCurrentValues(false);
            resetCounterScale();
        }
        m_firmwareId=firmware;m_baseAddr=baseAddr;m_transientAddr=transientAddr;m_counterAddr=counterAddr;
        m_firmware->setText(I18n::text(7916).arg(firmware.isEmpty()?QStringLiteral("--"):firmware));
        // Restore the original 1.3/1.6/1.9 presentation after a 2J session.
        if(m_structuredPresentation){
            m_structuredPresentation=false;
            for(auto *card:{m_final,m_base,m_transient,m_counter})card->setLive2J(false);
            m_final->setRange(0,20);m_base->setRange(0,20);
            m_final->setTitle(I18n::text(7901));
            m_transient->setUnit(QStringLiteral("ms"));m_transient->setRange(0,5);
            m_transient->setToolTip(QString());
            m_counter->setUnit(QString());resetCounterScale();
        }
        // Titles describe the measurements, not the internal addressing.
        m_base->setTitle(I18n::text(7902));
        m_transient->setTitle(I18n::text(7903));
        m_counter->setTitle(I18n::text(7904));
        if(!ecuConnected){
            m_status->clear();
        } else if(mappingKnown){
            m_status->setText(I18n::text(7917));m_status->setStyleSheet(QStringLiteral("color:#65db79;"));
        } else {
            m_status->setText(I18n::text(7922));m_status->setStyleSheet(QStringLiteral("color:#ff9828;"));
        }
        synchronizeGaugeTitles();
        refreshRaw();
    }

    void setReadMode(const QString &state)
    {
        if(state==QStringLiteral("diagnostic"))m_modeText=I18n::text(7910);
        else if(state==QStringLiteral("injection"))m_modeText=I18n::text(7911);
        else if(state==QStringLiteral("transition"))m_modeText=I18n::text(7926);
        else if(state==QStringLiteral("rom"))m_modeText=I18n::text(7927);
        else if(state==QStringLiteral("mode3"))m_modeText=I18n::text(7928);
        else m_modeText=I18n::text(7912);
        refreshRaw();
    }

    void clearCurrentValues(bool available)
    {
        m_final->setToolTip(QString());m_lastStructuredInjectionSequence=0;
        m_rawSampleReceived=false;
        m_transientRawReceived=false;
        m_stateReceived=false;
        m_2JCorrection=0;m_2JCorrectionRaw=0;
        m_finalValue=m_baseValue=m_transientValue=0.0;m_counterValue=0;m_baseRawValue=m_transientRawValue=0;
        for(auto *card:{m_final,m_base,m_transient,m_counter}){card->setValue(0);card->setAvailable(available);}
        // Engine stopped establishes zero injection, not a RAM counter value.
        m_counter->setAvailable(false);
        refreshRaw();
    }
    void clearValues()
    {
        clearCurrentValues(false);resetCounterScale();
        if(m_structuredPresentation)resetStructured2JScales();
        m_time.clear();m_finalHistory.clear();if(m_history)m_history->setData(m_time,m_finalHistory);
    }

    // RAM remains readable at standstill or with no measured RPM. Keep raw
    // measurements separate from the calculated running-engine time series.
    void appendRawSample(quint16 baseRaw,quint16 transientRaw,quint16 stateRaw,
                         bool transientRawReceived,bool stateReceived,bool rpmKnown)
    {
        m_rawSampleReceived=true;m_transientRawReceived=transientRawReceived;m_stateReceived=stateReceived;
        m_baseRawValue=baseRaw;m_transientRawValue=transientRaw;m_counterValue=stateRaw;
        m_finalValue=m_baseValue=m_transientValue=0.0;
        for(auto *card:{m_final,m_base,m_transient}){card->setValue(0);card->setAvailable(rpmKnown);}
        if(stateReceived){
            const unsigned maximum=injectionStateGaugeMaximum(stateRaw,m_counterMaximum);
            if(maximum!=m_counterMaximum){m_counterMaximum=maximum;m_counter->setRange(0,m_counterMaximum);}
        }
        m_counter->setAvailable(stateReceived);m_counter->setValue(stateRaw);
        refreshRaw();
    }

    void appendSample(double finalMs,double baseMs,double transientMs,quint16 baseRaw,quint16 transientRaw,quint16 stateRaw,bool transientRawReceived,bool stateReceived,bool stateKnown)
    {
        m_rawSampleReceived=true;m_transientRawReceived=transientRawReceived;m_stateReceived=stateReceived;
        m_finalValue=finalMs;m_baseValue=baseMs;m_transientValue=transientMs;m_counterValue=stateRaw;m_baseRawValue=baseRaw;m_transientRawValue=transientRaw;
        m_final->setAvailable(true);m_base->setAvailable(true);
        m_transient->setAvailable(injectionTransientGaugeAvailable(stateReceived,stateKnown));
        m_final->setValue(finalMs);m_base->setValue(baseMs);m_transient->setValue(transientMs);
        if(stateReceived){
            const unsigned maximum=injectionStateGaugeMaximum(stateRaw,m_counterMaximum);
            if(maximum!=m_counterMaximum){m_counterMaximum=maximum;m_counter->setRange(0,m_counterMaximum);}
        }
        m_counter->setAvailable(stateReceived);m_counter->setValue(stateRaw);
        const double now=m_clock.elapsed()/1000.0;m_time.append(now);m_finalHistory.append(finalMs);const double cutoff=now-120.0;while(!m_time.isEmpty()&&m_time.first()<cutoff){m_time.remove(0);m_finalHistory.remove(0);}m_history->setData(m_time,m_finalHistory);refreshRaw();
    }

    void setStructured2JMapping(const QString &firmware,bool received,bool live)
    {
        // Identification is asynchronous evidence, not the start of a new
        // acquisition. Do not clear the chart when the ROM name arrives.
        m_firmwareId=firmware;
        m_baseAddr=m_transientAddr=m_counterAddr=0;
        if(!m_structuredPresentation||!live)resetStructured2JScales();
        m_structuredPresentation=true;
        for(auto *card:{m_final,m_base,m_transient,m_counter})card->setLive2J(live);
        m_final->setTitle(I18n::text(297419624));
        m_base->setTitle(I18n::text(7902));
        m_transient->setTitle(I18n::text(297419625));
        m_transient->setUnit(QStringLiteral("%"));
        m_counter->setTitle(I18n::text(7904));
        m_counter->setUnit(QString());
        synchronizeGaugeTitles();
        m_status->setText(I18n::text(received?7917:6803));
        m_status->setStyleSheet(received?QStringLiteral("color:#65db79;"):QStringLiteral("color:#89959e;"));
        refreshRaw();
    }

    // 2J uses its own received base and final durations. Do not equate
    // asynchronous injection or a percentage to the ROSCO transient duration
    // or the 0..40 counter.
    void appendStructured2J(const QVariantMap &values)
    {
        const qint64 now=QDateTime::currentMSecsSinceEpoch();
        double finalMs=0;
        const bool available=MemsStructuredSample::calculatedInjection2J(values,1,now,&finalMs);
        m_rawSampleReceived=false;m_transientRawReceived=false;m_stateReceived=false;
        const auto correctionKey=QStringLiteral("injection_transient_percent");
        const auto stateKey=QStringLiteral("injection_transient_state");
        double correction=0,state=0;
        const bool correctionKnown=MemsStructuredSample::numeric2J(values,correctionKey,now,&correction);
        const auto receivedRaw=values.value(QStringLiteral("_received")).toMap();
        const bool stateKnown=MemsStructuredSample::numeric2J(values,stateKey,now,&state)&&receivedRaw.contains(stateKey);
        // Keep a signed percentage distinct from a duration. The state gauge
        // shows the exact received byte (not the legacy 0..40 counter).
        m_transient->setRange(
            MemsStructuredSample::expandedDisplayMin2J(-100.0,m_transient->minimum(),correction,100.0,correctionKnown),
            MemsStructuredSample::expandedDisplayMax2J(100.0,m_transient->maximum(),correction,100.0,correctionKnown));
        m_transient->setAvailable(correctionKnown);m_transient->setValue(correctionKnown?correction:0);
        const unsigned stateByte=stateKnown?receivedRaw.value(stateKey).toUInt():0;
        m_counter->setRange(0,255);m_counter->setAvailable(stateKnown);m_counter->setValue(stateByte);
        m_stateReceived=stateKnown;m_counterValue=quint16(stateByte);
        m_transientRawReceived=correctionKnown&&receivedRaw.contains(correctionKey);
        m_2JCorrection=correction;
        m_2JCorrectionRaw=m_transientRawReceived?receivedRaw.value(correctionKey).toUInt():0;
        const auto baseKey=QStringLiteral("injection_base1_ms");
        const auto raw=values.value(QStringLiteral("_received")).toMap();
        double base=0;
        const bool baseReceived=MemsStructuredSample::numeric2J(values,baseKey,now,&base);
        const bool baseAvailable=baseReceived&&base>=0;
        // Same initial scales and expansion rule as the 2J overview.
        m_base->setRange(0,MemsStructuredSample::expandedDisplayMax2J(20,m_base->maximum(),base,20,baseAvailable));
        m_final->setRange(0,MemsStructuredSample::expandedDisplayMax2J(20,m_final->maximum(),finalMs,20,available));
        m_base->setAvailable(baseAvailable);m_base->setValue(baseAvailable?base:0.0);
        m_rawSampleReceived=baseReceived&&raw.contains(baseKey);
        m_baseRawValue=m_rawSampleReceived?raw.value(baseKey).toUInt():0;
        m_final->setAvailable(available);m_final->setValue(available?finalMs:0.0);
        // The first internal slot drives the existing single-value gauge.
        // Every other actual slot remains distinct in the data/analysis views.
        QStringList details;
        for(int slot=1;slot<=6;++slot){
            double ms=0;
            if(MemsStructuredSample::calculatedInjection2J(values,slot,now,&ms))
                details<<QStringLiteral("sf_pw_final[%1] : %2 ms").arg(slot).arg(ms,0,'f',3);
        }
        m_final->setToolTip(details.join(QLatin1Char('\n')));
        const auto seq=MemsStructuredSample::fieldReceiptSequence(values,QStringLiteral("injection_calculated1_ms"));
        if(available&&seq&&seq!=m_lastStructuredInjectionSequence){
            m_lastStructuredInjectionSequence=seq;
            const double at=m_clock.elapsed()/1000.0;
            m_time.append(at);m_finalHistory.append(finalMs);
            const double cutoff=at-120.0;
            while(!m_time.isEmpty()&&m_time.first()<cutoff){m_time.remove(0);m_finalHistory.remove(0);}
            m_history->setData(m_time,m_finalHistory);
        }
        refreshRaw();
         QStringList correctionDetails;
        for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()})
            for(int i=0;i<list.count;++i){
                const auto &f=list.rows[i];const QString key=QString::fromLatin1(f.key);
                if(!key.startsWith(QStringLiteral("injection_transient_"))&&!key.startsWith(QStringLiteral("injection_async_")))continue;
                double v=0;
                if(MemsStructuredSample::numeric2J(values,key,now,&v))
                    correctionDetails<<I18n::mems2JFieldLabel(key,f.label,f.rawLabel)+QStringLiteral(" : ")+
                        QString::number(v,'g',8)+QStringLiteral(" ")+QString::fromUtf8(f.unit);
            }
        m_transient->setToolTip(correctionDetails.join(QLatin1Char('\n')));
    }

private:
    void resetStructured2JScales()
    {
        m_final->setRange(0,20);m_base->setRange(0,20);
        m_transient->setRange(-100,100);m_counter->setRange(0,255);
    }
    void resetCounterScale()
    {
        m_counterMaximum=40u;
        m_counter->setRange(0,m_counterMaximum);
    }

    void synchronizeGaugeTitles()
    {
        // The longest of the four visible titles sets one shared font size.
        // Recalculate when the firmware changes the Injection header labels.
        InjectionGaugeCard *cards[]={m_final,m_base,m_transient,m_counter};
        QStringList titles;
        for(InjectionGaugeCard *card:cards)titles.append(card->title());
        const qreal size=GaugeHeading::sharedPointSize(m_final->font(),titles,164.0);
        for(InjectionGaugeCard *card:cards)card->setTitlePointSize(size);
    }

    void refreshRaw()
    {
        if(!m_firmware)return;
        m_firmware->setText(I18n::text(7916).arg(m_firmwareId.isEmpty()?QStringLiteral("--"):m_firmwareId));
        m_baseRaw->setText(I18n::text(7913).arg(m_rawSampleReceived?QString::number(m_baseRawValue):QStringLiteral("--")));
        m_transientRaw->setText(I18n::text(7914).arg(m_transientRawReceived?QString::number(m_transientRawValue):QStringLiteral("--")));
        m_counterRaw->setText(I18n::text(7915).arg(m_stateReceived?QString::number(m_counterValue):QStringLiteral("--")));
        if(m_structuredPresentation){
            m_transientRaw->setText(m_transientRawReceived?
                I18n::text(297419626).arg(m_2JCorrection,0,'f',2)
                    .arg(m_2JCorrectionRaw,8,16,QLatin1Char('0')):
                I18n::text(297419627));
            m_counterRaw->setText(I18n::text(297419628).arg(m_stateReceived?QString::number(m_counterValue):QStringLiteral("--")));
        }
        m_mode->setText(I18n::text(7909).arg(m_modeText.isEmpty()?I18n::text(7912):m_modeText));
    }
    QLabel *m_status=nullptr,*m_firmware=nullptr,*m_baseRaw=nullptr,*m_transientRaw=nullptr,*m_counterRaw=nullptr,*m_mode=nullptr;
    InjectionGaugeCard *m_final=nullptr,*m_base=nullptr,*m_transient=nullptr,*m_counter=nullptr;InjectionHistoryWidget *m_history=nullptr;
    bool m_structuredPresentation=false;
    double m_2JCorrection=0;
    quint32 m_2JCorrectionRaw=0;
    unsigned m_counterMaximum=40u;
    qulonglong m_lastStructuredInjectionSequence=0;
    bool m_rawSampleReceived=false,m_transientRawReceived=false,m_stateReceived=false;
    QElapsedTimer m_clock;QVector<double> m_time,m_finalHistory;QString m_firmwareId,m_modeText;quint16 m_baseAddr=0,m_transientAddr=0,m_counterAddr=0;quint32 m_baseRawValue=0;quint16 m_transientRawValue=0;quint16 m_counterValue=0;double m_finalValue=0,m_baseValue=0,m_transientValue=0;
};

static bool responseMode(const QByteArray &response,quint8 *mode)
{
    return decodeKnownModeReply(response,mode);
}

static void stopMappedInjectionDirect(MEMSInterface *mems)
{
    if(!mems)return;
    QMetaObject::invokeMethod(mems,"onMappedInjectionStopRequested",Qt::DirectConnection);
}

static void startMappedInjection(MEMSInterface *mems,const QString &firmware)
{
    if(!mems||mems->ecuFamily()==MemsEcuFamily::Mems2J||mems->ecuFamily()==MemsEcuFamily::Mems3)return;
    // Arm the desired state immediately in a thread-safe atomic before the
    // worker receives the queued start. A rapid tab change can then cancel a
    // not-yet-processed start and cannot leave a stale Mode-4 request queued.
    QMetaObject::invokeMethod(mems,"onMappedInjectionRequestState",Qt::DirectConnection,Q_ARG(bool,true));
    QMetaObject::invokeMethod(mems,"onMappedInjectionModeRequested",Qt::QueuedConnection,
                              Q_ARG(bool,true),Q_ARG(QString,firmware));
}

class InjectionModeController : public QObject
{
public:
    InjectionModeController(MainWindow *window,MEMSInterface *mems,QTabWidget *tabs,AnalysisTab *analysis,InjectionDashboard *dashboard,QWidget *injectionTab)
        : QObject(window),m_window(window),m_mems(mems),m_tabs(tabs),m_analysis(analysis),m_dashboard(dashboard),m_injectionTab(injectionTab),m_previous(tabs?tabs->currentWidget():nullptr)
    {
        if(!m_window||!m_mems||!m_tabs||!m_analysis||!m_dashboard)return;
        m_ecuConnected=m_mems->isConnected();
        m_window->setProperty("ecuReadMode",m_ecuConnected?QStringLiteral("diagnostic"):QStringLiteral("disconnected"));
        m_dashboard->setReadMode(m_ecuConnected?QStringLiteral("diagnostic"):QStringLiteral("disconnected"));
        m_analysis->setDiagnosticLiveAvailable(m_ecuConnected);

        QObject::connect(m_mems,&MEMSInterface::connected,m_window,[this](){m_ecuConnected=true;m_analysis->setDiagnosticLiveAvailable(true);updateFirmware(QString());m_window->setProperty("ecuReadMode",QStringLiteral("diagnostic"));m_dashboard->setReadMode(QStringLiteral("diagnostic"));updateStatusSoon();});
        QObject::connect(m_mems,&MEMSInterface::disconnected,m_window,[this](){m_ecuConnected=false;m_analysis->setDiagnosticLiveAvailable(false);updateFirmware(QString());m_window->setProperty("ecuReadMode",QStringLiteral("disconnected"));m_dashboard->setReadMode(QStringLiteral("disconnected"));presentOffline(m_window->property("offlineEcuPresentation").toString());updateStatusSoon();});
        QObject::connect(m_mems,&MEMSInterface::readModeChanged,m_window,[this](const QString &mode){
            // Returning from Mode 4 restores the ECU diagnostic session first,
            // but the displayed mode must remain "transition" until a fresh
            // 7D/80 frame has actually arrived. This prevents stale pre-Mode-4
            // values from being presented as current diagnostic data.
            if(mode==QStringLiteral("diagnostic")&&m_window->property("ecuReadMode").toString()==QStringLiteral("transition")){
                m_dashboard->setReadMode(QStringLiteral("transition"));updateStatusSoon();return;
            }
            if(mode==QStringLiteral("transition")){
                m_dashboard->clearCurrentValues(false);
                m_window->setProperty("lastInjectionMs",QVariant());
            }
            m_window->setProperty("ecuReadMode",mode);m_dashboard->setReadMode(mode);updateStatusSoon();
        });
        QObject::connect(m_mems,&MEMSInterface::injectionRpmRefreshRequested,m_window,[this](){
            m_resumeInjectionAfterRpmCheck=true;
        });
        // Analysis consumes the actual immutable receipt, not a notification
        // to reread a cache which D1 or the next poll may have replaced.
        // Queued connected/disconnected signals delimit the acquisition
        // session; this is history only, never the actuator safety sample.
        QObject::connect(m_mems,&MEMSInterface::ordinaryDiagnosticReceipt,m_window,[this](const OrdinaryDiagnosticReceipt &receipt){
            if(!m_ecuConnected||!m_analysis->diagnosticLiveSelected())return;
            m_analysis->appendDiagnosticData(&receipt.data,&receipt.evidence,receipt.receivedAt);
        },Qt::QueuedConnection);
        QObject::connect(m_mems,&MEMSInterface::partialOrdinaryDiagnosticReceipt,m_window,[this](const OrdinaryDiagnosticReceipt &receipt){
            if(!m_ecuConnected||!m_analysis->diagnosticLiveSelected()||!receipt.evidence.partialPair())return;
            m_analysis->appendStructuredDiagnosticData(MemsPartial::values(receipt.evidence),
                MemsPartial::name(receipt.family==MemsEcuFamily::Mems19),&receipt.evidence);
        },Qt::QueuedConnection);
        QObject::connect(m_mems,&MEMSInterface::structuredDiagnosticReceipt,m_window,[this](const QVariantMap &values,const QString &family){
            if(!m_ecuConnected)return;
            if(family==QStringLiteral("MEMS2J")){
                // Same received identity for the dashboard and the status timer.
                const QString name=MemsStructuredSample::firmwareName2J(values);
                if(!m_structured2J){
                    m_structured2J=true;
                    m_dashboard->clearValues();
                }
                m_firmware=name;
                double ms=0;
                const bool available=MemsStructuredSample::calculatedInjection2J(values,1,QDateTime::currentMSecsSinceEpoch(),&ms);
                m_dashboard->setStructured2JMapping(name,available,true);
                m_dashboard->appendStructured2J(values);
                m_analysis->setInjectionRamReadAvailable(true,QString());
                updateStatusSoon();
            }
            // Ordinary partial receipts are handled by the preceding signal.
            if((m_analysis->diagnosticLiveSelected()&&(family==QStringLiteral("MEMS2J")||family==QStringLiteral("MEMS3")))||
               (m_analysis->injectionLiveSelected()&&family==QStringLiteral("MEMS2J")))
                m_analysis->appendStructuredDiagnosticData(values,
                    family==QStringLiteral("MEMS3")?QStringLiteral("MEMS 3"):QStringLiteral("MEMS 2J"));
        },Qt::QueuedConnection);
        QObject::connect(m_mems,&MEMSInterface::dataReady,m_window,[this](){
            if(!m_mems->isConnected())return;
            const auto family=m_mems->ecuFamily();
            if(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19){
                Mems16Na::SessionEvidence na;
                const mems_data *data=m_mems->getData(&na);
                bool running=false;
                if(na.partialPair()){
                    const auto values=MemsPartial::values(na);
                    running=values.contains(QStringLiteral("rpm"))&&values.value(QStringLiteral("rpm")).toDouble()>0;
                }else if(data){running=data->engine_rpm>0;}
                else return; // no fresh diagnostic sample after an identity change
                const bool started=!m_haveDiagnosticSample||m_resumeInjectionAfterRpmCheck;
                m_haveDiagnosticSample=true;
                m_resumeInjectionAfterRpmCheck=false;
                m_engineRunning=running;
                const bool selected=m_tabs->currentWidget()==m_injectionTab||
                    (m_tabs->currentWidget()==m_analysis&&m_analysis->injectionLiveSelected());
                if(!running&&!selected){
                    const bool rpmKnown=na.partialPair()?MemsPartial::values(na).contains(QStringLiteral("rpm")):data!=nullptr;
                    m_dashboard->clearCurrentValues(rpmKnown&&m_hasKnownInjectionMap);
                    m_window->setProperty("lastInjectionMs",QVariant());
                }
                if(started&&selected)
                    startMappedInjection(m_mems,m_firmware);
            }
            // A dataReady emitted by the normal polling loop is the proof that
            // the first fresh post-Mode-4 diagnostic frame is available.
            if(m_window->property("ecuReadMode").toString()==QStringLiteral("transition")){
                m_window->setProperty("ecuReadMode",QStringLiteral("diagnostic"));
                m_dashboard->setReadMode(QStringLiteral("diagnostic"));
                updateStatusSoon();
            }
        });
        QObject::connect(m_mems,&MEMSInterface::injectionLiveSample,m_window,[this](double finalMs,double baseMs,double transientMs,quint16 baseRaw,quint16 transientRaw,quint16 stateRaw,bool transientActive,bool transientRawReceived,bool stateReceived,bool stateKnown){
            if(!m_mems->isConnected()||m_window->property("ecuReadMode").toString()!=QStringLiteral("injection"))return;
            m_window->setProperty("lastInjectionMs",finalMs);
            m_dashboard->appendSample(finalMs,baseMs,transientMs,baseRaw,transientRaw,stateRaw,transientRawReceived,stateReceived,stateKnown);
            m_analysis->appendInjectionSample(finalMs,baseMs,transientMs,baseRaw,transientRaw,transientActive,transientRawReceived,stateKnown);
        });
        QObject::connect(m_mems,&MEMSInterface::injectionRawSample,m_window,[this](quint16 baseRaw,quint16 transientRaw,quint16 stateRaw,bool transientRawReceived,bool stateReceived,bool rpmKnown){
            if(!m_mems->isConnected()||m_window->property("ecuReadMode").toString()!=QStringLiteral("injection"))return;
            if(m_tabs->currentWidget()!=m_injectionTab&&
               !(m_tabs->currentWidget()==m_analysis&&m_analysis->injectionLiveSelected()))return;
            m_window->setProperty("lastInjectionMs",QVariant());
            m_dashboard->appendRawSample(baseRaw,transientRaw,stateRaw,transientRawReceived,stateReceived,rpmKnown);
            // Retain actual raw RAM samples in the existing analysis channels.
            // Unknown calculation/engine state is a gap, never a fabricated
            // zero injection time or a claimed transient state.
            m_analysis->appendInjectionSample(qQNaN(),qQNaN(),qQNaN(),
                baseRaw,transientRaw,false,transientRawReceived,false);
        });
        QObject::connect(m_mems,&MEMSInterface::protocolResponse,m_window,[this](quint8 command,const QByteArray &response){
            if(command==quint8(0xD1)){
                Mems16Na::SessionEvidence evidence;
                m_mems->getData(&evidence);
                const auto &name=evidence.firmwareName();
                const QString id=QString::fromLatin1(name.data(),int(name.size()));
                m_window->setProperty("ecuExtendedIdentifier",id);updateFirmware(id);
            } else if(command==quint8(0xF0)){
                quint8 mode=0;if(responseMode(response,&mode)){
                    if(mode==0x50)m_window->setProperty("ecuReadMode",QStringLiteral("diagnostic"));
                    else if(mode==0x1E)m_window->setProperty("ecuReadMode",QStringLiteral("injection"));
                    else if(mode==0x14)m_window->setProperty("ecuReadMode",QStringLiteral("mode3"));
                    m_dashboard->setReadMode(m_window->property("ecuReadMode").toString());updateStatusSoon();
                }
            }
        });
        QObject::connect(m_analysis,&AnalysisTab::liveSourceRequested,m_window,[this](bool injection){
            // A correlated address permits raw reading; a separate calculation profile permits conversion.
            if(injection){if(m_ecuConnected&&m_haveDiagnosticSample)startMappedInjection(m_mems,m_firmware);}else stopMappedInjectionDirect(m_mems);
        });
        QObject::connect(m_tabs,&QTabWidget::currentChanged,m_window,[this](int index){onTabChanged(index);});

        QObject::connect(m_window,&MainWindow::offlineEcuPresentationChanged,this,[this](const QString &selection){
            if(m_ecuConnected)return;
            presentOffline(selection);
        });
        updateFirmware(m_window->property("ecuExtendedIdentifier").toString());
        QTimer *probe=new QTimer(this);probe->setInterval(250);QObject::connect(probe,&QTimer::timeout,this,[this,probe](){if(bindStatusBar()){probe->stop();probe->deleteLater();}});probe->start();
        QTimer::singleShot(20,this,[this](){bindStatusBar();});
    }

private:
    void presentOffline(const QString &selection)
    {
        m_dashboard->setVisible(selection!=QStringLiteral("3"));
        m_dashboard->clearCurrentValues(false);
        if(selection==QStringLiteral("2J")){
            m_dashboard->setStructured2JMapping(QString(),false,false);
            // Same display scales as the live 2J presentation, no sample.
            m_dashboard->appendStructured2J(QVariantMap{});
        }
        else m_dashboard->setMapping(QString(),false,false);
        m_dashboard->setReadMode(QStringLiteral("disconnected"));
    }

    void updateFirmware(const QString &firmware)
    {
        m_dashboard->show();
        if(m_ecuConnected&&m_mems->ecuFamily()==MemsEcuFamily::Mems2J){
            if(!m_structured2J)m_dashboard->clearValues();
            m_structured2J=true;m_firmware=firmware;
            m_haveDiagnosticSample=false;m_hasKnownInjectionMap=false;
            m_engineRunning=false;m_resumeInjectionAfterRpmCheck=false;m_map={0,0,0};
            // 2J injection is acquired by its native diagnostic dialogue.
            // Selecting the analysis source never starts legacy Mode 4.
            m_analysis->setInjectionRamReadAvailable(true,QString());
            m_dashboard->setStructured2JMapping(firmware,false,true);
            return;
        }
        m_structured2J=false;
        const QString next=firmware;
        const bool identityChanged=next!=m_firmware;
        if(identityChanged||!m_ecuConnected){
            m_engineRunning=false;m_haveDiagnosticSample=false;m_resumeInjectionAfterRpmCheck=false;
            m_dashboard->clearValues();
            m_window->setProperty("lastInjectionMs",QVariant());
        }
        m_firmware=next;
        InjectionCalculationProfile profile;
        const bool exactName=m_firmware==m_firmware.trimmed().toUpper();
        const bool calculationKnown=exactName&&validatedInjectionProfileForFirmware(m_firmware,&profile);
        InjectionRamMap rawMap{0,0,0};
        m_hasKnownInjectionMap=calculationKnown||(exactName&&injectionRamMapForFirmware(m_firmware,&rawMap));
        if(m_hasKnownInjectionMap){
            m_map=calculationKnown?profile.map:rawMap;
            const InjectionRamMap &map=m_map;
            m_dashboard->setMapping(m_firmware,true,m_ecuConnected,map.baseAddress,map.transientSourceAddress,map.transientCounterAddress);
            m_analysis->setInjectionRamReadAvailable(m_ecuConnected,QString());
            // Identification alone is not a validated diagnostic acquisition.
            // The first dataReady for this identity starts a selected reader.
        } else {
            m_map={0,0,0};
            m_dashboard->setMapping(m_firmware,false,m_ecuConnected);
            const auto family=m_mems->ecuFamily();
            m_analysis->setInjectionRamReadAvailable(m_ecuConnected&&(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19),QString());
        }
    }

    void onTabChanged(int index)
    {