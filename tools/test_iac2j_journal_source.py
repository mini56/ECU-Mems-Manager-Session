"""Source contract for IAC journal delivery; no ECU or GUI is opened."""
from pathlib import Path

def source(name):
    return Path(name).read_text(encoding="utf-8-sig")

def section(text, start, end):
    return text[text.index(start):text.index(end, text.index(start)+len(start))]

w = source("memsinterface.cpp")
m = source("mainwindow.cpp")
p = source("ecupages.cpp")
h = source("memsinterface.h")
admission = section(w, "quint64 MEMSInterface::request2JIacMove(", "quint64 MEMSInterface::request2JIacObservation(")
service = section(w, "void MEMSInterface::service2JDiscreteTest()", "void MEMSInterface::discardPending2JDiscreteTest()")
discard = section(w, "void MEMSInterface::discardPending2JDiscreteTest()", "bool MEMSInterface::requestInstrumentTest(")
b2 = section(service, "if(id==0xb2){", "DiscreteOutputTestResult result;")
close = section(m, "void MainWindow::closeEvent(", "void MainWindow::LambdaMaxOnce(")
disconnect = section(m, "void MainWindow::onDisconnect()", "void MainWindow::onReadSuccess()")
assert "worker->request2JIacMove(relative,requested,true,EcuCommunicationLog::currentPath())" in p
assert "m_iac2JLogPath=logPath;" in admission
assert "if(id==0xb2)iacLogPath=m_iac2JLogPath;" in service
assert b2.count("emit iac2JJournalReceipt(iacLogPath,report);")==1
assert b2.index("m_mems2j->testIacMove(")<b2.index("emit iac2JJournalReceipt(")<b2.index("emit discrete2JTestFinished(")
assert "m_iac2JLogPath.clear();" in b2
assert "if(token&&id==0xb2)iacLogPath=m_iac2JLogPath;" in discard
assert discard.count("if(id==0xb2)emit iac2JJournalReceipt(iacLogPath,report);")==1
assert discard.index("m_discrete2JToken=0;")<discard.index("if(token){")<discard.index("emit iac2JJournalReceipt(")
assert "discarded_before_send" in discard
assert "void iac2JJournalReceipt(QString logPath,QVariantMap result);" in h
assert m.count("connect(m_mems,&MEMSInterface::iac2JJournalReceipt,m_iac2JLogReceiver,")==1
callback=section(m,"connect(m_mems,&MEMSInterface::iac2JJournalReceipt,m_iac2JLogReceiver,","  m_reconnectTimer =")
assert "Qt::QueuedConnection" in callback
assert "logPath==EcuCommunicationLog::currentPath()" in callback
assert callback.count("MEMS2J actuator b2: ")==1
assert "if(id!=0xb2&&!logPath.isEmpty()" in p
drain="QCoreApplication::sendPostedEvents(m_iac2JLogReceiver,QEvent::MetaCall);"
assert close.index("m_memsThread->wait();")<close.index(drain)<close.index("EcuCommunicationLog::finish()")
assert disconnect.index(drain)<disconnect.index("EcuCommunicationLog::finish(csvSaved)")
assert m.count(drain)==3
print("SESSION_361_IAC_JOURNAL_SOURCE_PASS")

# P10-IAC-L: the confirmation is scoped to the same connection epoch.
iac = section(p, "const auto requestIac=", "QObject::connect(worker,&MEMSInterface::discrete2JTestFinished")
assert iac.index("worker->cancel2JDiscreteTest(token)") < iac.index('panel->property("iac2JPrecautionsConfirmed")')
assert iac.count("QMessageBox::question(")==1
assert iac.index('panel->property("iac2JPrecautionsConfirmed")')<iac.index("QMessageBox::question(")
assert iac.index('epoch!=panel->property("discreteEpoch")')<iac.index("worker->request2JIacMove(")
assert iac.index("if(accepted){")<iac.index('panel->setProperty("iac2JPrecautionsConfirmed",true)')
update = section(p,"void update2JActuatorControls(","void buildEcuControlPages(")
assert 'panel->setProperty("iac2JPrecautionsConfirmed",false);' in update
assert update.index("if(connected!=wasConnected)")<update.index('panel->setProperty("iac2JPrecautionsConfirmed",false);')
assert 'if(result.value("recovery_required").toBool())panel->setProperty("iac2JPrecautionsConfirmed",false);' in p
protocol = source("mems2jprotocol.h")
move = section(protocol,"QVariantMap testIacMove(","// Synchronous test on the existing serial owner")
assert move.count("send(forceRequest,")==3
assert move.count("++renewalCount;")==2
maintained = section(move,"if(maintain&&start.acknowledged","}else if(!maintain&&start.acknowledged")
relative = section(move,"}else if(!maintain&&start.acknowledged",'report.insert(QStringLiteral("renewal_attempts")')
assert relative.index("iacFirstRenewalAllowed(")<relative.index("++renewalCount;")<relative.index("send(forceRequest,renewStop)")
assert relative.index("readIacRemainingCounter(observeStop,&counter)")<relative.index("send(forceRequest,renewStop)")
assert relative.index("send(forceRequest,renewStop)")<relative.index("readIacRemainingCounter(observeStop,&afterCounter)")
assert maintained.count("send(forceRequest,renewStop)")==1
assert maintained.index("iacMaintainedRenewalAllowed(")<maintained.index("++renewalCount;")<maintained.index("send(forceRequest,renewStop)")
assert maintained.index("readIacRemainingCounter(observeStop,&counter)")<maintained.index("send(forceRequest,renewStop)")
assert maintained.index("send(forceRequest,renewStop)")<maintained.index("readIacRemainingCounter(observeStop,&afterCounter)")<maintained.index("iacCounterReloadObserved(")<maintained.index("lastTxMs=tx;")
assert maintained.index("stopped=stoppedEngine(cycleStop)")<maintained.index("snapshot=readIacControlState(cycleStop)")<maintained.index("position(cycleStop,&observed)")
assert "renewalCount>=iacMaintainedRenewalLimit()" in maintained
assert 'const bool maintain=mode==IacTargetMode::CalibratedQuarter;' in move
assert 'const int deadline=maintain?iacMaintainedDeadlineMs():iacFirstHoldDeadlineMs();' in move
assert 'report.insert(QStringLiteral("renewal_history"),renewalHistory)' in move
assert "completeIacRelease(uncertain," in move
assert 'report.insert(QStringLiteral("physical_confirmed"),false);' in move
print("IAC_FIRST_SUPERVISED_RENEWAL_AND_CONNECTION_CONFIRMATION_SOURCE_PASS")
print("IAC_BOUNDED_MAINTENANCE_SOURCE_PASS")

# P10-IAC-P: only forward a validated read from the transaction already in
# progress. No extra exchange, general receipt, fabricated target or slider.
position = section(move,"const auto position=","reply.clear();")
assert position.count('QByteArray::fromHex("2112")')==1
assert position.count("exchange(")==1
assert position.index("Status::Positive")<position.index("publishIacPositionReadback(")
publisher=section(protocol,"inline bool publishIacPositionReadback(","// Export only fields actually projected")
assert publisher.index("decodeMeasurement(0x12,packet,values)")<publisher.index("positionObserved(*raw)")
assert "exchange(" not in publisher and "target" not in publisher
assert "void iac2JPositionObserved(quint64 token,int halfSteps);" in h
assert b2.count("emit iac2JPositionObserved(token,halfSteps);")==1
assert b2.index("emit iac2JPositionObserved(")<b2.index("emit discrete2JTestFinished(")
assert 'panel->setProperty("iac2JPositionEpoch",QVariant::fromValue<qulonglong>(epoch));' in iac
progress=section(p,"QObject::connect(worker,&MEMSInterface::iac2JPositionObserved,panel,","if(auto *tabs=window->findChild<QTabWidget*>")
assert "token!=panel->property" in progress and 'panel->property("discreteId").toInt()!=0xb2' in progress
assert 'panel->property("iac2JPositionEpoch").toULongLong()!=panel->property("discreteEpoch").toULongLong()' in progress
assert "!worker->isConnected()" in progress and "worker->ecuFamily()!=MemsEcuFamily::Mems2J" in progress
assert "visible!=page" in progress and "Qt::QueuedConnection" in progress
assert 'const double steps=halfSteps*0.5;' in progress
assert "bar->setValue(qRound(steps));" in progress and "I18n::text(29065)" in progress
assert "request2J" not in progress and "exchange(" not in progress and "setSlider" not in progress
assert 'm_idleBypassPosBar_2' in progress and "structuredDiagnosticReceipt" not in progress
print("IAC_PASSIVE_POSITION_DISPLAY_SOURCE_PASS")

# T08: retain a diagnostic receipt even when the dialog is dismissed or the
# transaction is cancelled. Same session only; preserve existing IAC path.
other = source("othercontrolunitstab.h")
security_admission=section(w,"quint64 MEMSInterface::request2JImmobiliserStatus(","quint64 MEMSInterface::request2JImmobiliserAssociation(")
association_admission=section(w,"quint64 MEMSInterface::request2JImmobiliserAssociation(","void MEMSInterface::cancel2JDiscreteTest(")
security_service=section(service,"if(id==immobiliserStatusObservationId()||id==immobiliserAssociationId()){","if(id==0){")
assert "request2JImmobiliserStatus(const QString &logPath);" in h
# The dialog captures the session path before confirmation and checks it
# again before dispatch. Assert the stronger same-session contract.
status_ui=section(other,"void testEngineImmobiliser(int remoteOperation=-1)","void showEngineImmobiliserResult(")
status_2j=status_ui[status_ui.index("if(!engineImmobiliserConnected())return;"):]
assert status_2j.count("const QString path=EcuCommunicationLog::currentPath();")==1
assert status_2j.index("const QString path=EcuCommunicationLog::currentPath();")<status_2j.index("QMessageBox::question(")<status_2j.index("EcuCommunicationLog::currentPath()==path")<status_2j.index("m_engine->request2JImmobiliserStatus(path)")
assert "if(engineImmobiliserConnected()&&!m_engineImmobiliserToken&&!m_legacySignalToken&&\n            EcuCommunicationLog::currentPath()==path)" in status_2j
assert status_2j.count("m_engine->request2JImmobiliserStatus(path)")==1
assert security_admission.index("m_discrete2JToken!=0")<security_admission.index("m_immobiliser2JLogPath=logPath;")
assert "if(id==Mems2JProtocol::immobiliserStatusObservationId()||id==Mems2JProtocol::immobiliserAssociationId())\n            immobiliserLogPath=m_immobiliser2JLogPath;" in service
assert security_service.count("emit immobiliser2JJournalReceipt(immobiliserLogPath,report);")==1
assert security_service.index("readImmobiliserStatus(cancelled)")<security_service.index("m_immobiliser2JLogPath.clear();")<security_service.index("emit immobiliser2JJournalReceipt(")<security_service.index("emit discrete2JTestFinished(")
assert 'if(cancelled())report.insert(QStringLiteral("interrupted"),true);' in security_service
assert 'if(report.value(QStringLiteral("recovery_required")).toBool())m_stopPolling=true;' in security_service
assert "if(token&&(id==Mems2JProtocol::immobiliserStatusObservationId()||id==Mems2JProtocol::immobiliserAssociationId()))\n            immobiliserLogPath=m_immobiliser2JLogPath;" in discard
assert discard.index("m_immobiliser2JLogPath.clear();")<discard.index("if(token){")<discard.index("emit immobiliser2JJournalReceipt(")
assert discard.count("if(id==Mems2JProtocol::immobiliserStatusObservationId()||id==Mems2JProtocol::immobiliserAssociationId())\n            emit immobiliser2JJournalReceipt(immobiliserLogPath,report);")==1
assert "void immobiliser2JJournalReceipt(QString logPath,QVariantMap result);" in h
assert m.count("connect(m_mems,&MEMSInterface::immobiliser2JJournalReceipt,m_iac2JLogReceiver,")==1
security_log=section(m,"connect(m_mems,&MEMSInterface::immobiliser2JJournalReceipt,m_iac2JLogReceiver,","  m_reconnectTimer =")
assert "if(!logPath.isEmpty()&&logPath==EcuCommunicationLog::currentPath())" in security_log
assert "QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)" in security_log
assert "Qt::QueuedConnection" in security_log
assert "request2JImmobiliserAssociation(const QString &logPath);" in h
assert "m_engine->request2JImmobiliserAssociation(EcuCommunicationLog::currentPath())" in other
assert association_admission.index("m_discrete2JToken!=0")<association_admission.index("m_immobiliser2JLogPath=logPath;")
assert "m_discrete2JId=Mems2JProtocol::immobiliserAssociationId();" in association_admission
assert "association?m_mems2j->associateImmobiliser(cancelled):m_mems2j->readImmobiliserStatus(cancelled)" in security_service
assert security_service.index("associateImmobiliser(cancelled)")<security_service.index("m_immobiliser2JLogPath.clear();")<security_service.index("emit immobiliser2JJournalReceipt(")
assert 'if(association)report.insert(QStringLiteral("association"),true);' in security_service
assert 'if(id==Mems2JProtocol::immobiliserAssociationId())report.insert(QStringLiteral("association"),true);' in discard
assert "else report.insert(QStringLiteral(\"protection_observed_now\"),immobiliserProtectionObserved(report));" in security_service
print("MEMS2J_IMMOBILISER_DIAGNOSTIC_JOURNAL_SOURCE_PASS")
print("MEMS2J_IMMOBILISER_ASSOCIATION_JOURNAL_SOURCE_PASS")

# 5AS: refresh ordinary observations after the existing explicit learning
# cycle, without treating a transmitted STOP as successful pairing.
plip_start=section(other,"void startPlipLearning()","void finishPlipLearning()")
assert plip_start.index("confirmation.exec()")<plip_start.index("m_5asFields.clear();")<plip_start.index("resetPlipObservations();")<plip_start.index('invokeMethod(m_5asWorker,"startFobLearning"')
learning=section(other,"QObject::connect(m_5asWorker,&Lucas5AsWorker::fobLearningChanged","QObject::connect(m_5asConnect")
assert learning.index("if(m_5asCancelRequested)return;")<learning.index("m_plipLearningPending=false;")
assert learning.count("read5As();")==1
assert learning.index("m_5asBusy=false;")<learning.index("if(finishing&&sent&&!active)")<learning.index("read5As();")
status=section(other,"QObject::connect(m_5asWorker,&Lucas5AsWorker::statusRead","QObject::connect(m_5asWorker,&Lucas5AsWorker::outputTested")
assert status.index("if(m_5asCancelRequested)")<status.index("m_5asBusy=false;")
assert status.index("}else{")<status.index("m_5asFields.clear();")<status.index("show5AsFields();",status.index("m_5asFields.clear();"))
print("LUCAS_5AS_POST_LEARNING_REFRESH_SOURCE_PASS")
