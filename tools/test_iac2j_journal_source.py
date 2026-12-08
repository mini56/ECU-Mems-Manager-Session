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
assert move.count("send(forceRequest,")==2
assert move.count("++renewalCount;")==1
assert move.index("iacFirstRenewalAllowed(")<move.index("++renewalCount;")<move.index("send(forceRequest,renewStop)")
assert move.index("readIacRemainingCounter(observeStop,&counter)")<move.index("send(forceRequest,renewStop)")
assert move.index("send(forceRequest,renewStop)")<move.index("readIacRemainingCounter(observeStop,&afterCounter)")
assert "completeIacRelease(uncertain," in move
assert 'report.insert(QStringLiteral("physical_confirmed"),false);' in move
print("IAC_FIRST_SUPERVISED_RENEWAL_AND_CONNECTION_CONFIRMATION_SOURCE_PASS")
