#!/usr/bin/env python3
"""Scope-specific source contract for the real-car SAVE 0x81 follow-up.
No serial device is touched and no ECU command is transmitted by this test.
"""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
worker = (root / "memsinterface.cpp").read_text(encoding="utf-8")
header = (root / "memsinterface.h").read_text(encoding="utf-8")
window = (root / "mainwindow.cpp").read_text(encoding="utf-8")
protocol = (root / "librosco-x64" / "protocol.c").read_text(encoding="utf-8")
setup = (root / "librosco-x64" / "setup.c").read_text(encoding="utf-8")

start = worker.index("void MEMSInterface::onSaveAdjustmentsRequested()")
end = worker.index("\n/**", start)
save = worker[start:end]
assert "static_cast<actuator_cmd>(0x81)" in save
assert save.count("guardedMemsTestActuator(saveAdjustments, &reply)") == 1
assert "family != MemsEcuFamily::Mems19" in save
assert "family == MemsEcuFamily::Mems19" not in save
assert save.index("SetCommTimeouts(port, &saveTimeouts)") < save.index("guardedMemsTestActuator(saveAdjustments, &reply)")
assert "if (!received) m_stopPolling=true;" in save
assert "saveTimeouts.ReadTotalTimeoutConstant = 700;" in save
assert "saveTimeouts.ReadTotalTimeoutMultiplier = 0;" in save
assert "GetCommTimeouts(port, &previousTimeouts)" in save
assert "SetCommTimeouts(port, &saveTimeouts)" in save
assert "SetCommTimeouts(port, &previousTimeouts)" in save
assert save.index("SetCommTimeouts(port, &previousTimeouts)") < save.index(
    "emit adjustmentsSaveAcknowledged();", save.index("QElapsedTimer transactionTimer;")
)
rosco = save[save.index("QElapsedTimer transactionTimer;"):]
assert "emit errorSendingCommand();" not in rosco, "No false error after 0x81"
assert "SAVE81_ACK_00_DUREE_TRANSACTION_MS=%1" in rosco
assert "SAVE81_CONFIRMATION_NON_RECUE_DUREE_TRANSACTION_MS=%1_REPONSE=%2" in rosco
assert "void adjustmentsSaveDiagnostic(QString detail);" in header
assert "EcuCommunicationLog::note(detail)" in window
assert "m_serviceLoopRunning" in worker
assert "QCoreApplication::processEvents();" in worker
assert "commTimeouts.ReadTotalTimeoutConstant = 100;" in setup
assert "mems_test_actuator(mems_info* info, actuator_cmd cmd, uint8_t* data)" in protocol

# This historical trace demonstrates the actual defect. The new timeout
# includes 145 ms; compilation cannot validate an actual ECU response.
previous_wait_ms, new_wait_ms = 100, 700
for observed_ack_ms in (145, 186, 189, 190):
    assert previous_wait_ms < observed_ack_ms < new_wait_ms

# Exercise the exact production slot with fake serial timing and signals.
# The fake transport models the already established one-byte ACK contract;
# no ECU, DLL or Qt runtime is needed for this isolated regression.
import subprocess
import tempfile

harness = r'''
#include <cassert>
#include <cstdint>
#include <vector>
#include <string>
using qint64=long long;
using actuator_cmd=uint8_t;
using HANDLE=void*;
#define WIN32
#define INVALID_HANDLE_VALUE reinterpret_cast<HANDLE>(-1)
#define emit
#define QStringLiteral(x) QString(x)
struct QLatin1Char { explicit QLatin1Char(char){} };
struct QString {
    QString(const char*){}
    QString arg(qint64) const {return *this;}
    QString arg(int,int,int,QLatin1Char) const {return *this;}
    QString arg(const QString&) const {return *this;}
    QString toUpper() const {return *this;}
};
struct QElapsedTimer {void start(){} qint64 elapsed() const{return 190;}};
struct COMMTIMEOUTS {
    unsigned ReadIntervalTimeout,ReadTotalTimeoutMultiplier,ReadTotalTimeoutConstant;
    unsigned WriteTotalTimeoutMultiplier,WriteTotalTimeoutConstant;
};
static COMMTIMEOUTS current{100,5,120,2,100};
static const COMMTIMEOUTS original{100,5,120,2,100};
static bool getOK=true,setOK=true,restoreOK=true,wireOK=true;
static unsigned sends=0,sets=0,ackDelay=190;
static uint8_t ackByte=0;
static bool same(const COMMTIMEOUTS&a,const COMMTIMEOUTS&b){
    return a.ReadIntervalTimeout==b.ReadIntervalTimeout &&
      a.ReadTotalTimeoutMultiplier==b.ReadTotalTimeoutMultiplier &&
      a.ReadTotalTimeoutConstant==b.ReadTotalTimeoutConstant &&
      a.WriteTotalTimeoutMultiplier==b.WriteTotalTimeoutMultiplier &&
      a.WriteTotalTimeoutConstant==b.WriteTotalTimeoutConstant;
}
static bool GetCommTimeouts(HANDLE,COMMTIMEOUTS* out){if(!getOK)return false;*out=current;return true;}
static bool SetCommTimeouts(HANDLE,const COMMTIMEOUTS* in){
    ++sets;
    if(in->ReadTotalTimeoutConstant==700 ? !setOK : !restoreOK)return false;
    current=*in;return true;
}
enum class MemsEcuFamily{Rosco13_16,Mems19,Mems2J,Mems3};
enum class MemsDiagnosticMode{Normal,Mode4};
struct Info{HANDLE sd=reinterpret_cast<HANDLE>(1);};
static bool mems_is_connected(Info* i){return i->sd && i->sd!=INVALID_HANDLE_VALUE;}
struct MEMSInterface {
    Info m_memsinfo;
    bool connected=true,m_initComplete=true,m_stopPolling=false;
    MemsEcuFamily family=MemsEcuFamily::Mems19;
    MemsDiagnosticMode mode=MemsDiagnosticMode::Normal;
    unsigned success=0,errors=0,notConnectedCount=0,diagnostics=0;
    unsigned learnedCalls=0;
    bool learnedReset=false;
    void manageLearnedSettings2J(bool reset){++learnedCalls;learnedReset=reset;}
    bool isConnected() const{return connected;}
    MemsEcuFamily ecuFamily() const{return family;}
    MemsDiagnosticMode diagnosticMode() const{return mode;}
    void notConnected(){++notConnectedCount;}
    void errorSendingCommand(){++errors;}
    void adjustmentsSaveDiagnostic(QString){++diagnostics;}
    void adjustmentsSaveAcknowledged(){++success;}
    bool guardedMemsTestActuator(actuator_cmd cmd,uint8_t* reply){
        ++sends;
        assert(cmd==0x81 && current.ReadTotalTimeoutConstant==700 &&
               current.ReadTotalTimeoutMultiplier==0);
        assert(current.ReadIntervalTimeout==original.ReadIntervalTimeout &&
               current.WriteTotalTimeoutConstant==original.WriteTotalTimeoutConstant &&
               current.WriteTotalTimeoutMultiplier==original.WriteTotalTimeoutMultiplier);
        if(!wireOK || ackDelay>current.ReadTotalTimeoutConstant)return false;
        *reply=ackByte;return true;
    }
    void onSaveAdjustmentsRequested();
};
''' + save + r'''
static void reset(){
    current=original;getOK=setOK=restoreOK=wireOK=true;
    sends=sets=0;ackDelay=190;ackByte=0;
}
int main(){
    for(auto family:{MemsEcuFamily::Rosco13_16,MemsEcuFamily::Mems19}){
        for(unsigned delay:{145u,186u,189u,190u,700u}){
            reset();MEMSInterface m;m.family=family;ackDelay=delay;
            m.onSaveAdjustmentsRequested();
            assert(sends==1&&sets==2&&m.success==1&&!m.errors&&!m.m_stopPolling&&same(current,original));
        }
        reset();MEMSInterface missing;missing.family=family;ackDelay=701;
        missing.onSaveAdjustmentsRequested();
        assert(sends==1&&!missing.success&&!missing.errors&&missing.m_stopPolling&&same(current,original));
        reset();MEMSInterface negative;negative.family=family;ackByte=1;
        negative.onSaveAdjustmentsRequested();
        assert(sends==1&&!negative.success&&!negative.errors&&!negative.m_stopPolling&&same(current,original));
        reset();MEMSInterface restore;restore.family=family;restoreOK=false;
        restore.onSaveAdjustmentsRequested();
        assert(sends==1&&restore.m_stopPolling&&restore.success==1&&restore.diagnostics==2);
        reset();MEMSInterface setup;setup.family=family;setOK=false;
        setup.onSaveAdjustmentsRequested();
        assert(!sends&&setup.errors==1&&!setup.success&&same(current,original));
        reset();MEMSInterface read;read.family=family;getOK=false;
        read.onSaveAdjustmentsRequested();
        assert(!sends&&!sets&&read.errors==1&&!read.success);
        reset();MEMSInterface mode;mode.family=family;mode.mode=MemsDiagnosticMode::Mode4;
        mode.onSaveAdjustmentsRequested();
        assert(!sends&&!sets&&mode.errors==1);
    }
    reset();MEMSInterface other;other.family=MemsEcuFamily::Mems2J;
    other.onSaveAdjustmentsRequested();
    assert(!sends&&!sets&&!other.errors&&!other.success&&other.learnedCalls==1&&!other.learnedReset);
    reset();MEMSInterface unsupported;unsupported.family=MemsEcuFamily::Mems3;
    unsupported.onSaveAdjustmentsRequested();assert(!sends&&!sets&&unsupported.errors==1&&!unsupported.learnedCalls);
    reset();MEMSInterface closed;closed.connected=false;
    closed.onSaveAdjustmentsRequested();assert(!sends&&!sets&&closed.notConnectedCount==1&&!closed.learnedCalls);
    reset();MEMSInterface closed2j;closed2j.family=MemsEcuFamily::Mems2J;closed2j.connected=false;
    closed2j.onSaveAdjustmentsRequested();assert(!sends&&!sets&&closed2j.notConnectedCount==1&&!closed2j.learnedCalls);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    source=Path(tmp)/"save81.cpp"
    binary=Path(tmp)/"save81"
    source.write_text(harness,encoding="utf-8")
    subprocess.run(["g++","-std=c++11","-Wall","-Wextra","-Werror",str(source),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)

about=(root/"aboutbox.cpp").read_text(encoding="utf-8")
assert 'QStringLiteral("<li>Rover MEMS 1.9</li>")' in about
assert 'QStringLiteral("<li>Rover MEMS 1.2 (") + I18n::text(6206)' in about

print("SAVE81_SERIAL_TIMEOUT_ISOLATED_SOURCE_CONTRACT_PASS")
print("SAVE81_NO_REAL_ECU_TEST_CI_ONLY")
