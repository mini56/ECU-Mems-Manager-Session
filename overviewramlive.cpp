#ifndef MEMS_DIAGNOSTIC_WORKER_ONLY
#include "mainwindow.h"
#endif
#include "overviewramlive.h"
#include "memsinterface.h"
#include "ecuidentification.h"
#include "i18n.h"
#include "mems_structured_sample_qt.h"
#include <QDateTime>

#include <QApplication>
#include <QCoreApplication>
#include <QEvent>
#include <QLabel>
#include <QMetaObject>
#include <QTabWidget>
#include <QWidget>

// Historical compatibility slot. Aperçu must never enter Mode 4 anymore.
void MEMSInterface::onOverviewLiveModeRequested(bool enabled)
{
    Q_UNUSED(enabled);
    setProperty("overviewLiveRequested", false);
    setProperty("overviewLiveModeActive", false);
}

#ifndef MEMS_DIAGNOSTIC_WORKER_ONLY
void initializeOverviewLive(MainWindow *window)
{
    if (!window || !window->memsInterface())
        return;

    QWidget *dwellSource=window->findChild<QWidget*>(QStringLiteral("m_injector_time"));
    if (!dwellSource){
        dwellSource=new QWidget(window);
        dwellSource->setObjectName(QStringLiteral("m_injector_time"));
        dwellSource->hide();
    }
    dwellSource->setProperty("minimum",0.0);
    dwellSource->setProperty("maximum",5.0);
    dwellSource->setProperty("value",QStringLiteral("--"));
    dwellSource->setProperty("session220Unavailable",true);

    window->setProperty("ecuExtendedIdentifier",QString());
    MEMSInterface *mems=window->memsInterface();

    // The immutable acquisition is the source of the existing gauge.
    // A later poll or optional D1 must not erase the queued measurement.
    const auto setDwell=[dwellSource](const MemsOverview::Dwell &d,bool structured){
        dwellSource->setProperty("sessionGaugeTitle",structured&&d.available?I18n::text(29153):QString());
        dwellSource->setProperty("session220Unavailable",!d.available);
        dwellSource->setProperty("value",d.available?QVariant(d.milliseconds):QVariant());
    };
    QObject::connect(mems,&MEMSInterface::ordinaryDiagnosticReceipt,window,
        [mems,setDwell](const OrdinaryDiagnosticReceipt &receipt){
            if(!mems->isConnected()||mems->ecuFamily()!=receipt.family)return;
            setDwell(MemsOverview::ordinaryDwell(receipt.evidence,&receipt.data),false);
        },Qt::QueuedConnection);
    QObject::connect(mems,&MEMSInterface::partialOrdinaryDiagnosticReceipt,window,
        [mems,setDwell](const OrdinaryDiagnosticReceipt &receipt){
            if(!mems->isConnected()||mems->ecuFamily()!=receipt.family||!receipt.evidence.partialPair())return;
            setDwell(MemsOverview::ordinaryDwell(receipt.evidence,nullptr),false);
        },Qt::QueuedConnection);
    QObject::connect(mems,&MEMSInterface::structuredDiagnosticReceipt,window,
        [mems,setDwell](const QVariantMap &values,const QString &family){
            if(family!=QStringLiteral("MEMS2J")&&family!=QStringLiteral("MEMS3"))return;
            const auto receivedFamily=family==QStringLiteral("MEMS3")?MemsEcuFamily::Mems3:MemsEcuFamily::Mems2J;
            if(!mems->isConnected()||mems->ecuFamily()!=receivedFamily)return;
            const bool is2J=receivedFamily==MemsEcuFamily::Mems2J;
            const auto key=is2J?QStringLiteral("coil1_ms"):QStringLiteral("coil1_us");
            const auto now=QDateTime::currentMSecsSinceEpoch();
            const bool available=MemsStructuredSample::fieldAvailableForDisplay(values,key,now)&&
                (!is2J||MemsStructuredSample::coilWordWithoutDuration(values,key,now).isEmpty());
            setDwell({available,available?values.value(key).toDouble()/(is2J?1.0:1000.0):0.0},!is2J);
        },Qt::QueuedConnection);

    // The worker already reads the extended identity at session start.
    // Keep the manual protocol command available without queuing a duplicate here.
    QObject::connect(mems,&MEMSInterface::connected,window,[window,dwellSource](){
        window->setProperty("ecuExtendedIdentifier",QString());
        dwellSource->setProperty("value",QStringLiteral("--"));
        dwellSource->setProperty("session220Unavailable",true);
        dwellSource->setProperty("sessionGaugeTitle",QString());
    });

    QObject::connect(mems,&MEMSInterface::protocolResponse,window,[window,mems](quint8 command,const QByteArray &){
        if(command!=quint8(0xD1))return;
        // The worker has already validated D0/D1 correlation and decided
        // whether the identity changed. A silent optional reply is not a
        // reason to clear its previously verified firmware name.
        Mems16Na::SessionEvidence evidence;
        mems->getData(&evidence);
        const auto &name=evidence.firmwareName();
        window->setProperty("ecuExtendedIdentifier",QString::fromLatin1(name.data(),int(name.size())));
        // D1 is the firmware, not the D0 ECU identity. MainWindow owns the header.
    });

    QObject::connect(mems,&MEMSInterface::disconnected,window,[window,dwellSource](){
        window->setProperty("ecuExtendedIdentifier",QString());
        dwellSource->setProperty("value",QStringLiteral("--"));
        dwellSource->setProperty("session220Unavailable",true);
        dwellSource->setProperty("sessionGaugeTitle",QString());
    });
}
#endif
