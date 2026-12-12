#include "mems19protocol.h"
#include "serialadapterdetector.h"

#include <cstdlib>
#include <iostream>

static void require(bool pass, const char *message)
{
    if (!pass)
    {
        std::cerr << "MEMS19 TEST FAILED: " << message << '\n';
        std::exit(1);
    }
}

int main()
{
    // ISO 9141 slow init 0x16: start, 8 bits LSB-first, stop.
    const bool expected[10] = {
        false, false, true, true, false, true, false, false, false, true
    };
    require(Mems19Protocol::kSlowBitCount == 10, "ten bits");
    require(Mems19Protocol::kSlowBitDurationMs == 200, "five baud");
    for (int i = 0; i < Mems19Protocol::kSlowBitCount; ++i)
        require(Mems19Protocol::slowBitHigh(i) == expected[i],
                "incorrect 0x16 slow-init bit order");

    // Reproduce the closure-to-waveform interval from the successful
    // hardware trace without any intervening protocol probe. A cold or
    // sufficiently rested connection keeps the original 2 s idle.
    require(Mems19Protocol::quietBeforeSlowInitMs(-1)==2000,"cold connection idle");
    require(Mems19Protocol::quietBeforeSlowInitMs(0)==5200,"immediate reopen recovery");
    require(Mems19Protocol::quietBeforeSlowInitMs(451)==4749,"guided reconnect recovery");
    require(Mems19Protocol::quietBeforeSlowInitMs(3117)==2083,"historical recovery interval");
    require(Mems19Protocol::quietBeforeSlowInitMs(3200)==2000,"ordinary idle is minimum");
    require(Mems19Protocol::quietBeforeSlowInitMs(10000)==2000,"no extra delay after recovery");

    require(Mems19Protocol::retryableWakeFailure(QStringLiteral("no-iso9141-key-bytes"))&&
        Mems19Protocol::retryableWakeFailure(QStringLiteral("address-confirmation-missing")),
        "both incomplete slow handshakes qualify for existing retry");
    for(const char *failure:{"port-open-failed","break-control-unavailable","key-ack-write-failed",
                            "connection-cancelled","shutdown-requested",""})
        require(!Mems19Protocol::retryableWakeFailure(QString::fromLatin1(failure)),
            "hardware failure or cancellation must not trigger retry");
    // The serial read may be fragmented, echoed, or preceded by zeroes.
    quint8 complementedKey = 0;
    require(!Mems19Protocol::keyComplement(QByteArray(), &complementedKey),
            "empty reply must not pass");
    require(!Mems19Protocol::keyComplement(QByteArray::fromHex("005576"),
                                           &complementedKey),
            "partial reply must not pass");
    require(Mems19Protocol::keyComplement(QByteArray::fromHex("0000557683"),
                                          &complementedKey),
            "expected ISO9141 sync was not found");
    require(complementedKey == 0x7Cu,
            "complement of 0x83 must be 0x7C");

    require(Mems19Protocol::keyComplement(QByteArray::fromHex("556512"),
                                          &complementedKey),
            "alternative key bytes must not be hardcoded away");
    require(complementedKey == 0xEDu, "alternative key complement wrong");
    require(!Mems19Protocol::keyComplement(QByteArray::fromHex("557683"),
                                           nullptr),
            "null output argument must not be used");
    require(!Mems19Protocol::hasAddressConfirmation(
                QByteArray::fromHex("007CE8")), "wrong address ack");
    require(Mems19Protocol::hasAddressConfirmation(
                QByteArray::fromHex("007CE9")), "E9 address confirmation");

    // Confirmed user cables: KKL CH340 first, legacy FT232 ROSCO first.
    DetectedSerialAdapter cable;
    cable.hasVendorId = true;
    cable.hasProductId = true;
    cable.vendorId = 0x1A86u;
    cable.productId = 0x7523u;
    require(SerialAdapterDetector::prefersKLineFirst(cable),
            "known CH340 KKL adapter must try MEMS 1.9 first");
    cable.vendorId = 0x0403u;
    cable.productId = 0x6001u;
    require(!SerialAdapterDetector::prefersKLineFirst(cable),
            "FT232 historical ROSCO adapter must retain its priority");
    cable.vendorId = 0x1A86u;
    cable.productId = 0x7522u;
    require(!SerialAdapterDetector::prefersKLineFirst(cable),
            "USB manufacturer alone must not classify a KKL cable");
    cable.productId = 0x7523u;
    cable.hasProductId = false;
    require(!SerialAdapterDetector::prefersKLineFirst(cable),
            "incomplete USB identity must not be assumed");

    require(!SerialAdapterDetector::explicitlyKLine(cable),"USB chipset alone is not a physical-interface proof");
    cable.vendorId=0x0403u;cable.productId=0x6001u;cable.hasProductId=true;
    cable.description=QStringLiteral("FT232 KKL diagnostic interface");
    require(SerialAdapterDetector::explicitlyKLine(cable)&&SerialAdapterDetector::prefersKLineFirst(cable),
            "Explicit KKL interface must use K-Line priority regardless of chipset");
    cable.description=QStringLiteral("USB K-Line interface");
    require(SerialAdapterDetector::explicitlyKLine(cable),"Explicit K-Line description");
    cable.description=QStringLiteral("USB Serial Port");
    require(!SerialAdapterDetector::explicitlyKLine(cable)&&!SerialAdapterDetector::prefersKLineFirst(cable),
            "Generic FT232 must retain historical fallback");

    // K-Line cable echo must be removed without touching ECU data.
    require(Mems19Protocol::normalizedReply(
                QByteArray::fromHex("D1D1414243"), 0xD1u, true) ==
                QByteArray::fromHex("D1414243"),
            "K-Line local command echo should be removed");
    require(Mems19Protocol::normalizedReply(
                QByteArray::fromHex("D1414243"), 0xD1u, false) ==
                QByteArray::fromHex("D1414243"),
            "no-echo cable must preserve ECU response");
    require(Mems19Protocol::normalizedReply(
                QByteArray::fromHex("D1D1414243"), 0xD1u, false) ==
                QByteArray::fromHex("D1D1414243"),
            "disabled cable echo must not strip bytes");
    require(Mems19Protocol::normalizedReply(
                QByteArray::fromHex("D1"), 0xD1u, true) ==
                QByteArray::fromHex("D1"),
            "incomplete reply must remain unchanged");

    // Offline read-only signal observation: no ECU access or security write.
    using Mems19Protocol::SignalReceipt;
    const auto observe=[](const char *hex){
        return Mems19Protocol::decodeSignalObservation(QByteArray::fromHex(hex));
    };
    require(observe("").receipt==SignalReceipt::Missing,"missing reply");
    for(const char *hex:{"D2","D202","D2020100","D1D202","D2D20201"}){
        const auto r=observe(hex);
        require(r.receipt==SignalReceipt::Malformed&&r.result==-1,"malformed normalized signal reply");
    }
    for(const char *hex:{"D20001","D20101","D20208","D202FF"}){
        const auto r=observe(hex);
        require(r.receipt==SignalReceipt::Unrecognized&&r.result==-1,"unrecognized signal reply");
    }
    require(observe("D20207").receipt==SignalReceipt::Pending&&
        observe("D20207").result==-1,"pending is not a terminal result");
    for(int value=0;value<=6;++value){
        QByteArray frame=QByteArray::fromHex("D20200");
        frame[2]=char(value);
        const auto r=Mems19Protocol::decodeSignalObservation(frame);
        require(r.receipt==SignalReceipt::Terminal&&r.result==value,"terminal signal result");
    }
    // A previous valid reply must never survive a failed or missing read.
    require(observe("D20203").result==3&&observe("").result==-1,
        "no stale signal observation");

    const auto journal=[](const char *hex){
        return Mems19Protocol::signalObservationJournal(QByteArray::fromHex(hex));
    };
    const QString suffix=QStringLiteral(" PROTECTION=UNAVAILABLE RESUME=NOT_EVALUATED");
    require(journal("")==QStringLiteral("ROSCO_SIGNAL_READ RECEIPT=MISSING")+suffix,"missing journal observation");
    require(journal("D2")==QStringLiteral("ROSCO_SIGNAL_READ RECEIPT=MALFORMED")+suffix,"malformed journal observation");
    require(journal("D20001")==QStringLiteral("ROSCO_SIGNAL_READ RECEIPT=UNRECOGNIZED")+suffix,"unrecognized journal observation");
    require(journal("D20207")==QStringLiteral("ROSCO_SIGNAL_READ RECEIPT=PENDING")+suffix,"pending is not a result");
    for(int value=0;value<=6;++value){
        QByteArray frame=QByteArray::fromHex("D20200");
        frame[2]=char(value);
        require(Mems19Protocol::signalObservationJournal(frame)==
            QStringLiteral("ROSCO_SIGNAL_READ RECEIPT=TERMINAL RESULT=%1").arg(value)+suffix,
            "terminal receipt must not infer protection or resume");
    }
    require(!journal("").contains(QStringLiteral("RESULT=")),"no stale journal result");

    // Exercise the same bounded read-only cycle as the serial worker.
    int calls=0;
    qint64 elapsed=0;
    bool cancelled=false;
    const auto run=[&](auto read){
        calls=0;elapsed=0;cancelled=false;
        return Mems19Protocol::observeSignalCycle(
            [&](QByteArray &reply){++calls;return read(reply);},
            [&](){return cancelled;},[&](){return elapsed;});
    };
    auto cycle=run([&](QByteArray &reply){
        reply=QByteArray::fromHex(calls==1?"D20207":"D20203");return true;
    });
    require(cycle.state==QStringLiteral("completed")&&cycle.result==3&&
        cycle.pendingSeen&&cycle.attempted&&calls==2,"pending followed by terminal");
    cycle=run([&](QByteArray &reply){
        reply=QByteArray::fromHex("D20207");elapsed+=2500;return true;
    });
    require(cycle.state==QStringLiteral("deadline")&&cycle.result==-1&&
        cycle.pendingSeen&&calls==2,"deadline stops further reads");
    cycle=run([&](QByteArray &reply){
        reply=QByteArray::fromHex("D20203");cancelled=true;return true;
    });
    require(cycle.state==QStringLiteral("interrupted")&&cycle.result==-1&&calls==1,
        "cancelled read cannot publish a result");
    cycle=run([](QByteArray &){return false;});
    require(cycle.state==QStringLiteral("no_response")&&cycle.result==-1&&calls==1,
        "transport failure is not retried");
    cycle=run([](QByteArray &reply){reply=QByteArray::fromHex("D202");return true;});
    require(cycle.state==QStringLiteral("malformed")&&cycle.result==-1&&calls==1,
        "malformed read is not retried");
    cycle=run([](QByteArray &reply){reply=QByteArray::fromHex("D202FF");return true;});
    require(cycle.state==QStringLiteral("unknown_result")&&cycle.result==-1&&calls==1,
        "unknown read is not retried");
    calls=0;
    cycle=Mems19Protocol::observeSignalCycle(
        [&](QByteArray &){++calls;return false;},[](){return true;},[](){return qint64(0);});
    require(cycle.state==QStringLiteral("interrupted")&&!cycle.attempted&&cycle.result==-1&&calls==0,
        "pre-cancelled read never touches transport");

    std::cout << "PASS MEMS 1.9 slow init, fragmented ISO9141, cable preference\n";
    return 0;
}
