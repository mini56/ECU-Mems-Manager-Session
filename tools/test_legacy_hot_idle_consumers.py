from pathlib import Path
for file,count in {"logger.cpp":1,"analysistab_impl_part1.inc":1,"mainwindow.cpp":2,
                   "summarytab.cpp":1,"diagnosticpanel.cpp":2}.items():
    text=Path(file).read_text(encoding="utf-8")
    assert text.count("LegacyHotIdle::corrected(")==count, file
    assert "LegacyHotIdle::raw(" in text, file
print("LEGACY_HOT_IDLE_CONSUMERS_PASS")

# The legacy convention is calculated, never the raw 7D/14-15 word.
main=Path("mainwindow.cpp").read_text(encoding="utf-8")
# The second consumer is the independent partial-frame calculated cell.
partial=main.split("static void applyOrdinaryCalculatedRows(",1)[1].split("// Mirror received ordinary rows",1)[0]
assert "if(s.incompleteReceipt())" in partial
assert "if(!Mems217::ordinary19(s)&&!reading&&Mems217::present(a,16)&&Mems217::present(b,21))" in partial
assert 'field(first,"m_7D_15",QString::number(LegacyHotIdle::corrected(int(word(b,20)),a.bytes[16]))' in partial
assert partial.count("LegacyHotIdle::corrected(")==1
assert "calc->setText(value)" in partial
assert "raw->setText(" not in partial
assert "const int idleErrorHotCorrected = LegacyHotIdle::corrected(raw7d1415,data->idle_hot);" in main
assert 'm_7D_15->setText(QString::number(raw7d1415))' in main
assert 'm_7D_15->setText(QString::number(idleErrorHotCorrected))' not in main

worker=Path("memsinterface.cpp").read_text(encoding="utf-8")
iac=worker.split("void MEMSInterface::onIdleAirControlMovementRequest(int desiredPos)",1)[1].split("\n}",1)[0]
assert iac.index("emit moveIACComplete()")<iac.index("emit errorSendingCommand()")
for key in ("lambda_mv","idle_steps","coil1_us"):
    assert any("labelValue(" in line and '"'+key+'"' in line for line in main.splitlines())
assert "updateSettingsStateIndicators(this,false,false)" not in main
