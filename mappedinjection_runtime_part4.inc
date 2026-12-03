    // RPM qualifies the interpretation of a RAM sample, not the right to
    // read it. At zero or unknown RPM, publish raw measurements only.
    Mems16Na::SessionEvidence rpmEvidence;
    const mems_data *normalData=getData(&rpmEvidence);
    // A normal acquisition must precede entry. A valid partial pair is
    // sufficient; neither a known RPM nor a running engine is required.
    if(!normalData&&!rpmEvidence.partialPair()){onMappedInjectionRequestState(false);return;}
    const auto partialValues=MemsPartial::values(rpmEvidence);
    bool rpmKnown=normalData!=nullptr||
        (rpmEvidence.partialPair()&&partialValues.contains(QStringLiteral("rpm")));
    bool engineRunning=normalData?normalData->engine_rpm>0:
        (rpmEvidence.partialPair()&&partialValues.contains(QStringLiteral("rpm"))&&partialValues.value(QStringLiteral("rpm")).toDouble()>0);
    // Resolve addresses independently of conversion semantics.
    // RAM locations must come from this worker's actual session, not a queued
    // display label. Unknown identities retain the generic read path.
    Q_UNUSED(firmwareIdentifier);
    const QString firmwareId=QString::fromLatin1(m_naSession.firmwareName().data(),int(m_naSession.firmwareName().size()));
    const bool exactIdentity=m_naSession.hasIdentity()&&firmwareId==firmwareId.trimmed().toUpper();
    InjectionCalculationProfile profile;
    const bool calculationKnown=exactIdentity&&validatedInjectionProfileForFirmware(firmwareId,&profile);
    InjectionRamMap rawMap{0,0,0};
    const bool addressKnown=calculationKnown||(exactIdentity&&injectionRamMapForFirmware(firmwareId,&rawMap));
    const InjectionRamMap &map=calculationKnown?profile.map:rawMap;
    const quint16 rpmAddress=exactIdentity?InjectionMode4Rpm::address(family,firmwareId.toLatin1().constData(),
                                                       firmwareId.toLatin1().constData()):0;
    const bool mems13ConditionalRead=(firmwareId==QStringLiteral("KBE6R003")||firmwareId==QStringLiteral("MGE7R002"));
    // MEMS 1.9 correlated profiles use one x8 scheduler contribution plus one
    // 0x8000-biased injector compensation word. The normal families keep the
    // contribution at 0x004E; TBP7F015 uses the independently proven special
    // path 0x0056 + compensation 0x0040. The KLH4/KLQ4 normal path is doubled
    // at the output stage and therefore uses 0.016 ms/raw.
    const bool mems19NormalScheduledRead=(map.baseAddress==0x004Eu&&map.transientSourceAddress!=0u&&map.transientCounterAddress==0u&&
                                          (profile.baseMsPerRaw==0.008||profile.baseMsPerRaw==0.016));
    const bool mems19Tbp7f015ScheduledRead=(firmwareId==QStringLiteral("TBP7F015")&&
                                            map.baseAddress==0x0056u&&map.transientSourceAddress==0x0040u&&
                                            map.transientCounterAddress==0u&&profile.baseMsPerRaw==0.008);
    const bool mems19ScheduledRead=mems19NormalScheduledRead||mems19Tbp7f015ScheduledRead;
    const bool directFinalRead=(!mems19ScheduledRead&&map.transientSourceAddress==0u&&map.transientCounterAddress==0u);

    setProperty("mappedInjectionModeActive",true);
    setDiagnosticMode(MemsDiagnosticMode::Transition);
    emit readModeChanged(QStringLiteral("transition"));
    // K-Line already established its echo at connection. ROSCO learns
    // it from the exact first F0 response, not from RAM data.
    MappedSerialContext transport(&m_memsinfo,family==MemsEcuFamily::Mems19&&m_kline19LocalEcho,
                                  family==MemsEcuFamily::Mems19,family==MemsEcuFamily::Mems19);
    bool entered=false;
    bool ok=ensureNormalSession(transport);
    if(ok)setDiagnosticMode(MemsDiagnosticMode::Normal);
    if(ok&&m_mappedInjectionRequested.loadAcquire()!=0)
    {
        setDiagnosticMode(MemsDiagnosticMode::Transition);
        ok=enterMode4(transport);
    }
    if(ok&&m_mappedInjectionRequested.loadAcquire()!=0)
    {
        entered=true;
        setDiagnosticMode(MemsDiagnosticMode::Mode4);
        emit readModeChanged(QStringLiteral("injection"));
    }

    // Raw-only acquisition needs no RPM conversion or catalogue match.
    // Check the actual Mode 4 state periodically without a normal-mode
    // polling detour. Only a physical calculation needs current RPM.
    QElapsedTimer rpmCheckClock;rpmCheckClock.start();
    bool refreshRpm=false;
    int failures=0;
    bool blockSelectionFailed=false;
    bool havePreviousCounter=false;
    quint8 previousCounter=0;
    const auto cancelled=[&](){
        return m_mappedInjectionRequested.loadAcquire()==0||
            m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
            m_stopPolling||m_shutdownThread;
    };
    // This historical receipt is separate from calculated/live injection.
    // Each successfully read address is recorded even if a later read fails.
    while(entered&&!cancelled()&&mems_is_connected(&m_memsinfo))
    {
        const auto refresh=InjectionMode4Rpm::refreshAction(rpmAddress,rpmCheckClock.elapsed(),
                                                             calculationKnown);
        if(refresh==InjectionMode4Rpm::Refresh::ReturnToDiagnostic){refreshRpm=true;break;}
        if(refresh==InjectionMode4Rpm::Refresh::CheckMode4){
            if(!readMode(transport,0x1E))break;
            rpmCheckClock.restart();
        }
        if(!addressKnown){
            // No semantic map: verify read access at an aligned raw address only.
            // Do not publish this word as an injection measurement.
            quint16 rawWord=0;
            if(!selectMode4Block(transport,0)||!readMappedWordInBlock(transport,0,0,&rawWord))break;
            // Keep the generic read distinct from a mapped injection sample.
            const qint64 at=QDateTime::currentMSecsSinceEpoch();
            QVariantMap raw{{QStringLiteral("ram_0000_word"),int(rawWord)}};
            raw.insert(QStringLiteral("_received_at"),QVariantMap{{QStringLiteral("ram_0000_word"),at}});
            raw.insert(QStringLiteral("_firmware"),firmwareId);
            emit mode4DiagnosticEvidence(raw);
            emit mode4RawProbeSample(0,rawWord);
            QThread::msleep(100);
            continue;
        }
        quint8 counter=0;quint16 transientRaw=0,baseRaw=0,stateRaw=0;quint8 selected=0xFF;
        const auto ensureBlock=[&](quint8 block)->bool{if(selected==block)return true;if(!selectMode4Block(transport,block)){blockSelectionFailed=true;return false;}selected=block;return true;};
        QVariantMap rawReceipt,receiptTimes;
        const auto retain=[&](quint16 address,unsigned width,unsigned value){
            const QString key=QStringLiteral("ram_%1_%2").arg(unsigned(address),4,16,QLatin1Char('0')).arg(width==1?QStringLiteral("byte"):QStringLiteral("word"));
            rawReceipt.insert(key,value);
            receiptTimes.insert(key,QDateTime::currentMSecsSinceEpoch());
        };
        const auto readWord=[&](quint16 address,quint16 *value){
            if(!ensureBlock(quint8(address>>8))||!readMappedWordInBlock(transport,address,selected,value))return false;
            retain(address,2,*value);return true;
        };
        const auto readByte=[&](quint16 address,quint8 *value){
            if(!ensureBlock(quint8(address>>8))||!readMappedByteInBlock(transport,address,selected,value))return false;
            retain(address,1,*value);return true;
        };
        const auto retainReceipt=[&](bool interrupted){
            if(rawReceipt.isEmpty())return;
            rawReceipt.insert(QStringLiteral("_received_at"),receiptTimes);
            rawReceipt.insert(QStringLiteral("_firmware"),firmwareId);
            if(interrupted)publishTerminalEvidence(rawReceipt,QStringLiteral("MODE4"));
            else emit mode4DiagnosticEvidence(rawReceipt);
        };
        bool sampleOk=true;
        bool transientActive=false,stateKnown=false;
        if(!calculationKnown)
        {
            // Correlated addresses are readable without assuming a calculation or counter policy.
            if(map.transientCounterAddress)sampleOk=readByte(map.transientCounterAddress,&counter);
            stateRaw=counter;
            if(sampleOk&&map.transientSourceAddress)sampleOk=readWord(map.transientSourceAddress,&transientRaw);
        }
        else if(mems13ConditionalRead)
        {
            // KBE6R003/MGE7R002 only: the firmware tests the complete 16-bit
            // state word at 0x0078 against 0x8000 before applying the biased
            // signed correction.  Keep every read inside this same Mode-4
            // sample cycle; no diagnostic 7D/80 value is mixed into it.
            sampleOk=readWord(map.transientCounterAddress,&stateRaw);
            stateKnown=sampleOk;
            transientActive=sampleOk&&stateRaw==0x8000u;
            if(sampleOk&&transientActive)sampleOk=readWord(map.transientSourceAddress,&transientRaw);
        }
        else if(mems19ScheduledRead)
        {
            sampleOk=readWord(map.transientSourceAddress,&transientRaw);
        }
        else if(!directFinalRead)
        {
            sampleOk=readByte(map.transientCounterAddress,&counter);
            stateRaw=counter;
            stateKnown=sampleOk&&(profile.counterPolicy!=InjectionCounterPolicy::IncrementEvent||havePreviousCounter);
            transientActive=sampleOk&&injectionTransientActive(profile,counter,havePreviousCounter,previousCounter);
            if(sampleOk&&transientActive)sampleOk=readWord(map.transientSourceAddress,&transientRaw);
        }
        if(sampleOk)sampleOk=readWord(map.baseAddress,&baseRaw);
        // Read RPM in the same Mode-4 cycle, after the injection fields.
        // Never publish an injection sample using a stale RPM after a failure.
        if(sampleOk&&rpmAddress){
            if(cancelled()){retainReceipt(true);break;}
            quint16 rpmRaw=0;
            sampleOk=readWord(rpmAddress,&rpmRaw);
            if(sampleOk){rpmKnown=true;engineRunning=rpmRaw!=0;}
        }
        if(!sampleOk){
            retainReceipt(true);
            // On the continuous path, stop immediately and confirm restoration
            // rather than retrying RAM commands in a potentially lost mode.
            if(rpmAddress||blockSelectionFailed||!transport.timingsOk||++failures>=3)break;
            QThread::msleep(20);continue;
        }
        failures=0;
        if(cancelled()){retainReceipt(true);break;}

        if(!calculationKnown){
            retainReceipt(false);
            emit injectionRawSample(baseRaw,transientRaw,stateRaw,map.transientSourceAddress!=0,map.transientCounterAddress!=0,false);
            QThread::msleep(8);
            continue;
        }
        if(!directFinalRead&&!mems13ConditionalRead&&!mems19ScheduledRead){previousCounter=counter;havePreviousCounter=true;}
        // A conditional source not read in this cycle is not a measured zero.
        const bool stateReceived=!directFinalRead&&!mems19ScheduledRead;
        const bool transientRawReceived=mems19ScheduledRead||(stateReceived&&transientActive);
        if(!engineRunning){
            retainReceipt(false);
            emit injectionRawSample(baseRaw,transientRaw,stateRaw,transientRawReceived,stateReceived,rpmKnown);
            QThread::msleep(8);
            continue;
        }
        double finalMs=0.0,baseMs=0.0,transientMs=0.0;
        if(mems13ConditionalRead)
        {
            // Exact 80196 operation used immediately before injector service 5:
            //   final16 = base + correction + 0x8000 (16-bit wrap)
            //   if bit 15 remains set, clamp the pulse to zero.
            // The correction word is a 0x8000-biased signed quantity.
            quint16 finalRaw=baseRaw;
            if(transientActive)
            {
                quint16 adjusted=quint16(quint32(baseRaw)+quint32(transientRaw)+0x8000u);
                if((adjusted&0x8000u)!=0u)adjusted=0u;
                finalRaw=adjusted;
            }
            baseMs=double(baseRaw)*profile.baseMsPerRaw;
            finalMs=double(finalRaw)*profile.baseMsPerRaw;
            transientMs=transientActive?(finalMs-baseMs):0.0;
        }
        else if(mems19ScheduledRead)
        {
            const qint64 compensation=qint64(transientRaw)-qint64(0x8000u);
            baseMs=double(baseRaw)*profile.baseMsPerRaw;
            if(profile.baseMsPerRaw==0.016)
            {
                // KLH4/KLQ4 scheduler family: calculate the pre-output width,
                // apply the firmware's large-pulse half-base fallback, then
                // double the result immediately before the injector HSO call.
                qint64 pre=qint64(baseRaw)*8+compensation;
                if(pre>0x7FFB)
                {
                    pre=qint64(baseRaw)*4+compensation;
                    if(pre>0x7FFB)pre=0x7FFB;
                }
                if(pre<0)pre=0;
                qint64 outputRaw=pre*2;
                if(outputRaw>0xFFFF)outputRaw=0xFFFF;
                finalMs=double(outputRaw)*0.001;
            }
            else
            {
                qint64 outputRaw=qint64(baseRaw)*8+compensation;
                if(outputRaw<0)outputRaw=0;
                if(outputRaw>0xFFFF)outputRaw=0xFFFF;
                finalMs=double(outputRaw)*0.001;
            }
            // Compensation/dead-time is not an asynchronous enrichment pulse.
            transientMs=0.0;
        }
        else if(!calculateValidatedInjectionSample(profile,baseRaw,transientRaw,transientActive,&finalMs,&baseMs,&transientMs)){retainReceipt(true);break;}
        retainReceipt(false);
        emit injectionLiveSample(finalMs,baseMs,transientMs,baseRaw,transientRaw,stateRaw,transientActive,transientRawReceived,stateReceived,stateKnown);
        QThread::msleep(8);
    }

    setDiagnosticMode(MemsDiagnosticMode::Transition);
    emit readModeChanged(QStringLiteral("transition"));
    // Query the actual mode before sending a restoration command, especially
    // after a failed block selection. No further command if F0 is ambiguous.
    const bool restored=transport.timingsOk&&ensureNormalSession(transport);
    const bool resumeAfterRpm=refreshRpm&&m_mappedInjectionRequested.loadAcquire()!=0&&
        m_disconnectRequested.loadAcquire()==0&&m_shutdownRequested.loadAcquire()==0&&!m_stopPolling;
    onMappedInjectionRequestState(false);setProperty("mappedInjectionModeActive",false);
    if(restored)
    {
        setDiagnosticMode(MemsDiagnosticMode::Normal);
        emit readModeChanged(QStringLiteral("diagnostic"));
        if(resumeAfterRpm)emit injectionRpmRefreshRequested();
    }
    else
    {
        setDiagnosticMode(MemsDiagnosticMode::Unknown);
        emit readError();m_stopPolling=true;
    }
}


quint64 MEMSInterface::requestMode4BenchProbe()
{
    const auto family=ecuFamily();
    if(!isConnected()||diagnosticMode()!=MemsDiagnosticMode::Normal||
       (family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)||
       m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
       m_mappedInjectionRequested.loadAcquire()!=0||m_instrumentRequest.loadAcquire()!=0||
       m_instrumentOtherForced.loadAcquire()!=0)return 0;
    const quint64 token=m_mode4BenchSequence.fetchAndAddOrdered(1)+1;
    if(!token||!m_mode4BenchRequest.testAndSetOrdered(0,token))return 0;
    if(!QMetaObject::invokeMethod(this,[this,token](){runMode4BenchProbe(token);},Qt::QueuedConnection)){
        cancelMode4BenchProbe(token);return 0;
    }
    return token;
}

void MEMSInterface::cancelMode4BenchProbe(quint64 token)
{
    if(token)m_mode4BenchRequest.testAndSetOrdered(token,0);
}

void MEMSInterface::runMode4BenchProbe(quint64 token)
{
    if(m_mode4BenchRequest.loadAcquire()!=token)return;
    QVariantMap raw,rawReceipt,receiptTimes;
    bool entered=false,normalConfirmed=false,allMappedReads=false;
    QString detail;
    const auto cancelled=[&](){
        return m_mode4BenchRequest.loadAcquire()!=token||
            m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
            m_stopPolling||m_shutdownThread;
    };
    const auto finish=[&](){
        if(!rawReceipt.isEmpty()){
            rawReceipt.insert(QStringLiteral("_received_at"),receiptTimes);
            emit mode4DiagnosticEvidence(rawReceipt);
        }
        cancelMode4BenchProbe(token);
        emit mode4BenchFinished(token,entered,normalConfirmed,allMappedReads,raw,detail);
    };
    const auto family=ecuFamily();
    if(cancelled()||!m_serviceLoopRunning||!m_initComplete||!isConnected()||
       diagnosticMode()!=MemsDiagnosticMode::Normal||!mems_is_connected(&m_memsinfo)||
       (family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)||
       m_mappedInjectionRequested.loadAcquire()!=0||m_instrumentRequest.loadAcquire()!=0||
       m_instrumentOtherForced.loadAcquire()!=0){
        detail=QStringLiteral("bench-request-unavailable");finish();return;
    }

    // This is an explicitly requested stationary-engine test, not detection
    // of a bench or a vehicle. Unknown RPM is not zero. The worker executes
    // between ordinary polling transactions and uses the actual session D1.
    Mems16Na::SessionEvidence evidence;
    const mems_data *data=getData(&evidence);
    const auto partial=MemsPartial::values(evidence);
    const bool stopped=evidence.partialPair()
        ? partial.contains(QStringLiteral("rpm"))&&partial.value(QStringLiteral("rpm")).toDouble()==0.0
        : data&&data->engine_rpm==0;
    if(!stopped){detail=QStringLiteral("bench-rpm-not-confirmed-zero");finish();return;}
    const QString firmware=QString::fromLatin1(m_naSession.firmwareName().data(),int(m_naSession.firmwareName().size()));
    const auto retainBenchRead=[&](quint16 address,bool byteValue,quint16 value){
        const QString key=QStringLiteral("ram_%1_%2").arg(unsigned(address),4,16,QLatin1Char('0'))
            .arg(byteValue?QStringLiteral("byte"):QStringLiteral("word"));
        rawReceipt.insert(key,int(value));
        rawReceipt.insert(QStringLiteral("_firmware"),firmware);
        receiptTimes.insert(key,QDateTime::currentMSecsSinceEpoch());
    };
    const bool exactIdentity=m_naSession.hasIdentity()&&firmware==firmware.trimmed().toUpper();
    InjectionCalculationProfile profile;
    const bool calculationKnown=exactIdentity&&validatedInjectionProfileForFirmware(firmware,&profile);
    InjectionRamMap rawMap{0,0,0};
    const bool mapped=calculationKnown||(exactIdentity&&injectionRamMapForFirmware(firmware,&rawMap));
    MappedSerialContext transport(&m_memsinfo,family==MemsEcuFamily::Mems19&&m_kline19LocalEcho,true,
                                  family==MemsEcuFamily::Mems19);

    // From here no event processing or ordinary commands until restoration.
    setProperty("mappedInjectionModeActive",true);
    setDiagnosticMode(MemsDiagnosticMode::Transition);
    emit readModeChanged(QStringLiteral("transition"));
    normalConfirmed=readMode(transport,0x50);
    const bool initialConfirmed=normalConfirmed;
    bool modeAttempted=false;
    if(!initialConfirmed)detail=QStringLiteral("initial-f0-50-unconfirmed");
    else if(cancelled())detail=QStringLiteral("bench-cancelled");
    else{
        QByteArray response;
        modeAttempted=true;
        exchangeByte(transport,0xF5,response,30);
        if(!readMode(transport,0x14))detail=QStringLiteral("mode3-f0-14-unconfirmed");
        else if(cancelled())detail=QStringLiteral("bench-cancelled");
        else{
            exchangeByte(transport,0xC4,response,30);
            entered=readMode(transport,0x1E);
            if(!entered)detail=QStringLiteral("mode4-f0-1e-unconfirmed");
            else{
                setDiagnosticMode(MemsDiagnosticMode::Mode4);
                emit readModeChanged(QStringLiteral("injection"));
                detail=QStringLiteral("mode4-confirmed-no-validated-ram-map");
                if(mapped&&!cancelled()){
                    int selected=-1;
                    const auto readField=[&](const QString &key,quint16 address,bool byteValue){
                        if(cancelled())return false;
                        const quint8 block=quint8(address>>8);
                        if(selected!=int(block)){
                            if(!selectMode4Block(transport,block))return false;
                            selected=int(block);
                        }
                        if(cancelled())return false;
                        quint16 value=0;
                        if(byteValue){
                            quint8 byte=0;
                            if(!readMappedByteInBlock(transport,address,block,&byte))return false;
                            value=byte;
                        }else if(!readMappedWordInBlock(transport,address,block,&value))return false;
                        retainBenchRead(address,byteValue,value);
                        raw.insert(key,int(value));
                        raw.insert(key+QStringLiteral("_address"),int(address));
                        return true;
                    };
                    const auto &map=calculationKnown?profile.map:rawMap;
                    const bool stateWord=firmware==QStringLiteral("KBE6R003")||firmware==QStringLiteral("MGE7R002");
                    // Independent raw reads of already validated locations only.
                    // No arithmetic or injection sample is emitted at standstill.
                    bool ok=readField(QStringLiteral("base"),map.baseAddress,false);
                    if(ok&&map.transientSourceAddress)
                        ok=readField(QStringLiteral("source"),map.transientSourceAddress,false);
                    if(ok&&map.transientCounterAddress)
                        ok=readField(QStringLiteral("state"),map.transientCounterAddress,!stateWord);
                    allMappedReads=ok;
                    detail=ok?QStringLiteral("mode4-ram-read-ok"):
                              cancelled()?QStringLiteral("bench-cancelled"):QStringLiteral("mode4-ram-read-failed");
                }else if(cancelled())detail=QStringLiteral("bench-cancelled");
                else {
                    quint16 value=0;
                    const bool ok=selectMode4Block(transport,0)&&readMappedWordInBlock(transport,0,0,&value);
                    if(ok){
                        retainBenchRead(0,false,value);
                        raw.insert(QStringLiteral("raw_word"),int(value));raw.insert(QStringLiteral("raw_word_address"),0);
                    }
                    detail=ok?QStringLiteral("mode4-raw-read-ok"):QStringLiteral("mode4-raw-read-failed");
                }
            }
        }
    }

    // Never claim normal mode after a failed or partial transition without
    // a real F0 50 reply. Recovery also runs after cancellation.
    setDiagnosticMode(MemsDiagnosticMode::Transition);
    emit readModeChanged(QStringLiteral("transition"));
    if(modeAttempted)
        normalConfirmed=transport.timingsOk&&(readMode(transport,0x50)||restoreNormalSession(transport));
    else normalConfirmed=initialConfirmed&&transport.timingsOk;
    setProperty("mappedInjectionModeActive",false);
    if(normalConfirmed){
        setDiagnosticMode(MemsDiagnosticMode::Normal);
        emit readModeChanged(QStringLiteral("diagnostic"));
    }else{
        detail+=QStringLiteral(" restore-f0-50-unconfirmed");
        setDiagnosticMode(MemsDiagnosticMode::Unknown);
        m_stopPolling=true;
    }
    detail=QStringLiteral("rpm=0 firmware=%1 %2").arg(firmware.isEmpty()?QStringLiteral("--"):firmware,detail);
    for(const auto &key:{QStringLiteral("base"),QStringLiteral("source"),QStringLiteral("state"),QStringLiteral("raw_word")}){
        if(raw.contains(key))detail+=QStringLiteral(" %1[0x%2]=0x%3").arg(key)
            .arg(raw.value(key+QStringLiteral("_address")).toUInt(),4,16,QLatin1Char('0'))
            .arg(raw.value(key).toUInt(),4,16,QLatin1Char('0'));
    }
    finish();
    if(!normalConfirmed)emit readError();
}
