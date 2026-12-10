#!/usr/bin/env python3
"""Source-only regression guard for Qt auto-connected ECU adjustment buttons."""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
w = (root/"mainwindow.cpp").read_text(encoding="utf8")
h = (root/"mainwindow.h").read_text(encoding="utf8")
m = (root/"memsinterface.cpp").read_text(encoding="utf8")
cmd = (root/"librosco-x64/rosco.h").read_text(encoding="utf8")
widgets = {x.get("name"): x.get("class") for x in ET.parse(root/"mainwindow.ui").iter("widget")}
command_map = {
    "fuel_trim_plus":("MEMS_FuelTrimPlus","0x79"),
    "fuel_trim_minus":("MEMS_FuelTrimMinus","0x7A"),
    "idle_decay_plus":("MEMS_IdleDecayPlus","0x89"),
    "idle_decay_minus":("MEMS_IdleDecayMinus","0x8A"),
    "idle_speed_plus":("MEMS_IdleSpeedPlus","0x91"),
    "idle_speed_minus":("MEMS_IdleSpeedMinus","0x92"),
    "ignition_advance_plus":("MEMS_IgnitionAdvancePlus","0x93"),
    "ignition_advance_minus":("MEMS_IgnitionAdvanceMinus","0x94"),
}
assert "m_ui->setupUi(this);" in w
worker_flat = re.sub(r"\s+", "", m)
assert "private slots:" in h
for name,(constant,hexval) in command_map.items():
    widget="m_"+name+"Button"
    slot="on_"+widget+"_clicked"
    assert widgets.get(widget)=="QPushButton", name
    assert h.count("void "+slot+"();")==1, name
    assert w.count("void MainWindow::"+slot+"()")==1, name
    assert "emit "+name+"();" in w, name
    assert "connect(this, SIGNAL("+name+"()), m_mems, SLOT("+slot+"()))" in w, name
    assert m.count("void MEMSInterface::"+slot+"()")==1, name
    assert re.search(r"\b"+constant+r"\s*=\s*"+hexval,cmd), name
    assert "guardedMemsTestActuator("+constant+",NULL)" in worker_flat, name
    assert not re.search(r"connect\s*\(\s*m_ui->"+widget+r"\s*,\s*SIGNAL\s*\(\s*clicked",w), name
assert "saveTimeouts.ReadTotalTimeoutConstant = 700;" in m
assert "SAVE81_ACK_00_DUREE_TRANSACTION_MS=%1" in m
# Preserve every legacy route above, and check the new 2J routes per slot.
routes_2j = {
    "fuel_trim_plus": (0xdb, "+1"),
    "fuel_trim_minus": (0xdb, "-1"),
    "idle_speed_plus": (0xc6, "+1"),
    "idle_speed_minus": (0xc6, "-1"),
    "ignition_advance_plus": (0xc5, "+1"),
    "ignition_advance_minus": (0xc5, "-1"),
}
for name,(constant,_) in command_map.items():
    slot = "void MEMSInterface::on_m_"+name+"Button_clicked()"
    body = re.split(r"\bvoid MEMSInterface::", m.split(slot,1)[1], maxsplit=1)[0]
    flat = re.sub(r"\s+", "", body)
    legacy_call = "guardedMemsTestActuator("+constant+",NULL)"
    assert flat.count(legacy_call)==1, name
    if name in routes_2j:
        ident,direction=routes_2j[name]
        route="if(ecuFamily()==MemsEcuFamily::Mems2J){adjustLearnedSetting2J("+hex(ident)+","+direction+");return;}"
        assert flat.count(route)==1 and flat.index(route)<flat.index(legacy_call), name
    else:
        assert "adjustLearnedSetting2J(" not in flat, name
# Explicit typed widget binding replaces the six auto-connections, not the
# worker dispatch. The two legacy hot-position controls remain unchanged.
binding=w.split("const auto bindMaintenanceButton=",1)[1].split("connect(this, SIGNAL(interactive_mode())",1)[0]
assert "QObject::disconnect(button,nullptr,this,nullptr);" in binding
assert "QObject::connect(button,&QPushButton::clicked,this,handler,Qt::UniqueConnection);" in binding
for name in routes_2j:
    assert binding.count("bindMaintenanceButton(m_ui->m_"+name+"Button,&MainWindow::on_m_"+name+"Button_clicked);")==1, name
assert "idle_decay" not in binding
for method in ("adjustLearnedSetting2J","manageLearnedSettings2J"):
    transaction=m.split("void MEMSInterface::"+method+"(",1)[1].split("\nvoid MEMSInterface::",1)[0]
    assert transaction.count("const auto prior=mems2jValues();")==1, method
    assert transaction.count('emit structuredDiagnosticReceipt(record,QStringLiteral("MEMS2J"),m_mems2j->faults());')==1, method
    assert transaction.index("MemsStructuredSample::hasNewEvidence(after,prior)")<transaction.index("emit structuredDiagnosticReceipt(")<transaction.rindex("emit settings2JResult("), method
    assert 'if(cancelled()||m_stopPolling)publishTerminalEvidence(after,QStringLiteral("MEMS2J"));' in transaction, method
print("MEMS2J_EXPLICIT_SINGLE_CLICK_AND_IMMEDIATE_RECEIPT_SOURCE_PASS")
print("ADJUSTMENTS_SIX_2J_ROUTES_AND_TWO_LEGACY_ONLY_PASS")
print("ADJUSTMENTS_EIGHT_SINGLE_QT_SLOT_CONNECTIONS_PASS")
print("SAVE81_CONFIRMED_PATH_PRESERVED")

# Reset regression: historical byte assignments retained, response exposed and
# assessed before success, no extra write or interleaved polling.
dispatcher=(root/"memsinterface_dispatch.cpp").read_text(encoding="utf8")
start=m.index("void MEMSInterface::executeResetCommand(")
end=m.index("void MEMSInterface::onResetAdjustmentsRequested()",start)
reset=m[start:end]
assert "executeResetCommand(0x0Fu);" in m
assert "executeResetCommand(0xFAu);" in m
assert reset.count("guardedResetCommand(command,&reply)")==1
assert "received && reply==0x00" in reset
assert reset.index("received && reply==0x00")<reset.index("emit adjustmentsResetSuccess();")<reset.index("emit ECUResetSuccess();")
assert "if (!received)m_stopPolling=true;" in reset
assert "SetCommTimeouts(port,&previousTimeouts)" in reset
assert reset.index("SetCommTimeouts(port,&resetTimeouts)")<reset.index("guardedResetCommand(command,&reply)")
assert "processEvents(" not in reset
assert "injectionRamTestRunning" in reset and "mappedInjectionModeActive" in reset
assert "allowsMutation(ecuFamily(),diagnosticMode(),command)" in reset
guard=dispatcher.split("bool MEMSInterface::guardedResetCommand(",1)[1].split("void MEMSInterface::onProtocolCommandRequested",1)[0]
assert "mems_command_kline19(&m_memsinfo,command,m_kline19LocalEcho,reply)" in guard
assert "mems_test_actuator(&m_memsinfo,static_cast<actuator_cmd>(command),reply)" in guard
assert "resetCommandDiagnostic" in w
assert "EcuCommunicationLog::note(detail)" in w
print("RESET_0F_FA_ACK_AND_SERIAL_ISOLATION_SOURCE_CONTRACT_PASS")

# The reset buttons must not follow the actuator-test eligibility byte.
actuator_enable=w.split("void MainWindow::setActuatorTestsEnabled(bool enabled)",1)[1].split("void MainWindow::setActuatorsOffEnabled",1)[0]
for widget in ("m_saveAdjustmentsButton","m_resetAdjustmentsButton","m_resetECUButton"):
    assert widget not in actuator_enable
    expected = "roscoCommands||family==MemsEcuFamily::Mems2J"
    assert w.count(widget+"->setEnabled("+expected+")")==1, widget
    assert w.count(widget+"->setEnabled(false)")>=3
# Save/reset corrections have their own 2J route; retain legacy commands.
save2j=m.split("void MEMSInterface::onSaveAdjustmentsRequested()",1)[1].split("\n}",1)[0]
reset_adj=m.split("void MEMSInterface::onResetAdjustmentsRequested()",1)[1].split("\n}",1)[0]
assert save2j.count("manageLearnedSettings2J(false)")==1
assert save2j.index("if(family==MemsEcuFamily::Mems2J){manageLearnedSettings2J(false);return;}")<save2j.index("guardedMemsTestActuator(saveAdjustments, &reply)")
assert reset_adj.count("manageLearnedSettings2J(true)")==1
assert reset_adj.index("if(ecuFamily()==MemsEcuFamily::Mems2J){manageLearnedSettings2J(true);return;}")<reset_adj.index("executeResetCommand(0x0Fu)")
print("MEMS2J_SAVE_RESET_CORRECTIONS_ROUTES_PASS")
# The added MEMS 2J reset must use its own command and verified readback.
assert "family==MemsEcuFamily::Rosco13_16 ||" in w and "family==MemsEcuFamily::Mems19;" in w
reset2j=m.split("void MEMSInterface::onResetECURequested()",1)[1].split("\n}",1)[0]
assert "if(ecuFamily()!=MemsEcuFamily::Mems2J){executeResetCommand(0xFAu);return;}" in reset2j
assert reset2j.count("m_mems2j->resetLearnedData(")==1
assert reset2j.index("if(status==Status::Positive&&!cancelled()&&readback.liveConfirmed())")<reset2j.index("emit ECUResetSuccess();")
assert reset2j.count("emit ECUResetSuccess();")==1
protocol2j=(root/"mems2jprotocol.h").read_text(encoding="utf8")
assert "bool consistent() const{return adaptationsAtDefaults()&&historiesAtDefaults();}" in protocol2j
assert "bool liveConfirmed() const{return !interrupted&&faultsLive&&adaptationsLive&&consistent();}" in protocol2j
settings=(root/"settingspage.cpp").read_text(encoding="utf8")
assert "content.width()+40" in settings
assert "QStyle::CT_PushButton" in settings
assert 'button->maximumWidth()-24' not in settings
assert '?208:' not in settings
assert "fitSettingsControlText(page,adjust);" in settings
print("RESET_SAVE_BUTTONS_PROTOCOL_ELIGIBILITY_AND_TRANSLATED_WIDTH_SOURCE_PASS")

# MEMS 2J historical ECU DTCs must not be confused with legacy local history.
clear_recorded=w.split("void MainWindow::clearRecordedAnomalies()",1)[1].split("void MainWindow::onRecordedAnomaliesCleared(",1)[0]
assert 'm_clearRecordedAnomalies, SIGNAL(clicked()), this, SLOT(clearRecordedAnomalies())' in w
assert 'm_clearFaultsButton, SIGNAL(clicked()), m_mems, SLOT(onFaultCodesClearRequested())' in w
route_2j, legacy=clear_recorded.split("m_recordedAnomalyClearPending=true;",1)
assert "m_mems->ecuFamily()==MemsEcuFamily::Mems2J" in route_2j
assert route_2j.count('QMetaObject::invokeMethod(m_mems,"onFaultCodesClearRequested",Qt::QueuedConnection)')==1
assert route_2j.index("!m_mems->isConnected()")<route_2j.index("MemsEcuFamily::Mems2J")
assert "clearLocalRecordedAnomalies" not in route_2j
assert route_2j.index("onFaultCodesClearRequested")<route_2j.rindex("return;")
assert 'QMetaObject::invokeMethod(m_mems,"clearLocalRecordedAnomalies",Qt::QueuedConnection)' in legacy
clear_worker=m.split("void MEMSInterface::onFaultCodesClearRequested()",1)[1].split("void MEMSInterface::onSaveAdjustmentsRequested()",1)[0]
assert clear_worker.count("guardedClearFaults()")==1
assert "if (!isConnected())" in clear_worker
clear_dispatch=dispatcher.split("bool MEMSInterface::guardedClearFaults()",1)[1].split("bool MEMSInterface::guardedResetCommand(",1)[0]
assert clear_dispatch.count("m_mems2j->clearFaults(")==1
assert clear_dispatch.count("m_mems2j->readFaultsAfterClear(")==1
assert clear_dispatch.index("m_mems2j->clearFaults(")<clear_dispatch.index("if(ok)")<clear_dispatch.index("m_mems2j->readFaultsAfterClear(")
assert "CLEAR2J_CB_ACK_RELECTURE_5_HISTORIQUES_ZERO" in clear_dispatch
assert "CLEAR2J_CB_ACK_RELECTURE_HISTORIQUES_NON_NULS" in clear_dispatch
assert "CLEAR2J_CB_ACK_RELECTURE_NON_CONCLUANTE" in clear_dispatch
assert 'QByteArray command=QByteArray::fromHex("31cb");' in protocol2j
assert 'faultClearAcknowledged(reply)' in protocol2j
print("MEMS2J_BOTH_CLEAR_BUTTONS_ECU_CB_READBACK_SOURCE_PASS")
