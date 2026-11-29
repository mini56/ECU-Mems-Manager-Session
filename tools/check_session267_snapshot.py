from pathlib import Path
app=Path("mainwindow.cpp").read_text(encoding="utf-8")
worker=Path("memsinterface.cpp").read_text(encoding="utf-8")
assert app.count("m_mems->mems2jValues(&faults)")==2
assert "m_mems->mems2jFaults()" not in app
getter=worker.split("QVariantMap MEMSInterface::mems2jValues(QStringList *faults) const",1)[1].split("QStringList MEMSInterface::mems2jFaults",1)[0]
assert getter.index("QMutexLocker")<getter.index("*faults=m_mems2jFaults")<getter.index("return m_mems2jValues")
block=worker.split("const bool instrumentOk=serviceInstrumentTest",1)[1].split("emit readSuccess()",1)[0]
assert block.index("if(!instrumentOk)")<block.index("m_sampleAvailability.invalidate()")<block.index("break;")<block.index("m_sampleAvailability.publishComplete()")
print("SESSION_267_SNAPSHOT_SOURCE_CHECK_OK")
