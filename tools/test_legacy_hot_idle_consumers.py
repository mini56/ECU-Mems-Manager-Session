from pathlib import Path
for file,count in {"logger.cpp":1,"analysistab_impl_part1.inc":1,"mainwindow.cpp":1,
                   "summarytab.cpp":1,"diagnosticpanel.cpp":2}.items():
    text=Path(file).read_text(encoding="utf-8")
    assert text.count("LegacyHotIdle::corrected(")==count, file
    assert "LegacyHotIdle::raw(" in text, file
print("LEGACY_HOT_IDLE_CONSUMERS_PASS")

# The legacy convention is calculated, never the raw 7D/14-15 word.
main=Path("mainwindow.cpp").read_text(encoding="utf-8")
assert 'm_7D_15->setText(QString::number(raw7d1415))' in main
assert 'm_7D_15->setText(QString::number(idleErrorHotCorrected))' not in main

worker=Path("memsinterface.cpp").read_text(encoding="utf-8")
iac=worker.split("void MEMSInterface::onIdleAirControlMovementRequest(int desiredPos)",1)[1].split("\n}",1)[0]
assert iac.index("emit moveIACComplete()")<iac.index("emit errorSendingCommand()")
for key in ("lambda_mv","idle_steps","coil1_us"):
    assert any("labelValue(" in line and '"'+key+'"' in line for line in main.splitlines())
assert "updateSettingsStateIndicators(this,false,false)" not in main
