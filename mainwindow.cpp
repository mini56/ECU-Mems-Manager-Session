#include "legacyhotidle.h"
#include <cmath>
#include <QtMath>
#include <QCloseEvent>
#include <QShowEvent>
#include <QResizeEvent>
#include <QEvent>
#include <QJsonDocument>
#include <QAbstractButton>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QTextEdit>
#include <QTextCursor>
#include <QProcess>
#include <QList>
#include <QLabel>
#include <QDateTime>
#include <QDir>
#include <QHBoxLayout>
#include <QThread>
#include <QFileDialog>
#include <QMenu>
#include <QProgressDialog>
#include <QSaveFile>
#include <QDesktopWidget>
#include <QCryptographicHash>
#include <QGraphicsOpacityEffect>
#include "mainwindow.h"
#include "mems16na_presentation.h"
#include "mems16na_received.h"
#include "mems_structured_display.h"
#include "memsextendeddtc_presentation.h"
#include "expert/IaMemsService.h"
#include <QSizePolicy>
#include "overviewramlive.h"
#include "injectionramtestui.h"
#include "nativewindowstyle.h"
#include "sessioninformationmessage.h"
#include "uishell.h"
#include "applicationvisualstyle.h"
#include "ui_mainwindow.h"
#include "styles.h"
#include "captureviewer.h"
#include "tooltipbubblemanager.h"
#include "analogwidgets/widgetwithbackground.h"
#include "analysistab.h"
#include "ecucommunicationlog.h"
#include "mems19testtab.h"
#include "mems19protocol.h"
#include <QFileInfo>
#include <QFile>
#include "ecuidentification.h"
#include "mems217_passive.h"
#include "mems219_units.h"
#include "mems_partial_values.h"
#include "mems_partial_state.h"
#include "mems_structured_sample_qt.h"
#include "mems2jprotocol.h"
#include "memscorrection_presentation.h"
#include "mems220_presentation.h"
#include "ecupages.h"
#include "summarytab.h"
#include "rawpage.h"
#include "mems2jrowhelp.h"
#include "mems2jfaultpresentation.h"
#include <qapplication.h>
#include <QLCDNumber>
#include <QDir>
#include <QDateTime>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QScreen>
#include <QStatusBar>
#include <QGroupBox>
#include <QSlider>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QTextStream>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStyle>
#include <QFrame>
#include <QTabWidget>
#include <QTabBar>
#include "workshoptestpage.h"
#include "i18n.h"
#define tr I18n::text

namespace {

// The Help menu uses the same orange, thin-stroke vocabulary as the
// navigation icons. Avoid platform-specific blue/grey QStyle icons.
static QIcon sessionHelpMenuIcon(bool about)
{
    QPixmap image(24,24);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing,true);
    const QColor accent(QStringLiteral("#ff8a1c"));
    painter.setPen(QPen(accent,1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QRectF(3.5,3.5,17.0,17.0));
    if(about){
        painter.setBrush(accent);
        painter.drawEllipse(QRectF(11.1,6.9,1.8,1.8));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(12,10.8),QPointF(12,16.9));
    }else{
        QPainterPath question;
        question.moveTo(8.9,8.6);
        question.cubicTo(9.0,5.6,14.8,5.6,15.1,8.9);
        question.cubicTo(15.3,11.4,12.0,11.5,12.0,14.1);
        painter.drawPath(question);
        painter.drawPoint(QPointF(12.0,17.0));
    }
    painter.end();
    return QIcon(image);
}

// Options-menu pictograms share the Help menu's orange stroke and transparent
// background. They are drawn locally, without platform-native QStyle icons.
static QIcon sessionOptionsMenuIcon(bool alwaysOnTop)
{
    QPixmap image(24,24);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing,true);
    const QColor accent(QStringLiteral("#ff8a1c"));
    painter.setPen(QPen(accent,1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    if(alwaysOnTop){
        // A pushpin for the existing "always on top" toggle.
        painter.drawRoundedRect(QRectF(7.5,4.5,9.0,4.0),1.2,1.2);
        painter.drawLine(QPointF(9.0,8.5),QPointF(8.0,13.5));
        painter.drawLine(QPointF(15.0,8.5),QPointF(16.0,13.5));
        painter.drawLine(QPointF(6.5,13.5),QPointF(17.5,13.5));
        painter.drawLine(QPointF(12.0,13.5),QPointF(12.0,20.0));
    }else{
        // A simple gear, legible at the menu's native 16px icon size.
        painter.drawEllipse(QRectF(6.3,6.3,11.4,11.4));
        painter.drawEllipse(QRectF(9.6,9.6,4.8,4.8));
        constexpr qreal pi=3.14159265358979323846;
        for(int i=0;i<8;++i){
            const qreal angle=i*pi/4.0;
            painter.drawLine(
                QPointF(12.0+6.4*std::cos(angle),12.0+6.4*std::sin(angle)),
                QPointF(12.0+9.4*std::cos(angle),12.0+9.4*std::sin(angle)));
        }
    }
    painter.end();
    return QIcon(image);
}

// Preserve the native Qt close pictogram while matching the orange menu style.
static QIcon sessionQuitMenuIcon(QStyle *style)
{
    QPixmap native=style->standardIcon(QStyle::SP_DialogCloseButton).pixmap(24,24);
    if(native.isNull())
        native=style->standardIcon(QStyle::SP_DialogCancelButton).pixmap(24,24);
    if(native.isNull())
        return QIcon();
    QPixmap colored(native.size());
    colored.fill(Qt::transparent);
    QPainter painter(&colored);
    painter.drawPixmap(0,0,native);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(colored.rect(),QColor(QStringLiteral("#ff8a1c")));
    painter.end();
    return QIcon(colored);
}

struct ExitConfirmationText
{
    QString title;
    QString message;
    QString yes;
    QString no;
};

static ExitConfirmationText exitConfirmationText()
{
    return {I18n::text(2982000), I18n::text(2982001), I18n::text(2982002), I18n::text(2982003)};
}

static bool confirmMainWindowClose(QMainWindow *window)
{
    if (!window)
        return true;

    const ExitConfirmationText text = exitConfirmationText();
    QMessageBox box(QMessageBox::Question, text.title, text.message,
                    QMessageBox::NoButton, window);

    QPushButton *yesButton = box.addButton(text.yes, QMessageBox::YesRole);
    QPushButton *noButton = box.addButton(text.no, QMessageBox::NoRole);
    box.setDefaultButton(noButton);
    box.setEscapeButton(noButton);

    const bool dark = qApp && qApp->property("ecuDarkTheme").toBool();
    if (dark)
    {
        box.setStyleSheet(QStringLiteral(
            "QMessageBox{background:#090e13;color:#e7ecef;}"
            "QMessageBox QLabel{color:#e7ecef;background:transparent;}"
            "QMessageBox QPushButton{background:#151d25;color:#edf2f5;border:1px solid #35414c;border-radius:5px;padding:6px 16px;font-weight:700;min-width:72px;}"
            "QMessageBox QPushButton:hover{background:#1b252e;border-color:#ff7a00;}"));
        yesButton->setStyleSheet(QStringLiteral(
            "QPushButton{background:#ff7a00;color:#101419;border:1px solid #ff9828;border-radius:5px;padding:6px 16px;font-weight:700;min-width:72px;}"
            "QPushButton:hover{background:#ff9828;}"
            "QPushButton:pressed{background:#d96500;}"));
    }

    applyNativeTitleBar(&box, dark);
    box.exec();
    return box.clickedButton() == yesButton;
}

static void showConnectionError(QWidget *parent, const QString &title, const QString &description)
{
    QMessageBox box(QMessageBox::Warning, title, description, QMessageBox::Ok, parent);
    const bool dark = qApp && qApp->property("ecuDarkTheme").toBool();
    if (dark)
    {
        box.setStyleSheet(QStringLiteral(
            "QMessageBox{background:#090e13;color:#e7ecef;}"
            "QMessageBox QLabel{color:#e7ecef;background:transparent;}"
            "QMessageBox QPushButton{background:#151d25;color:#edf2f5;border:1px solid #35414c;border-radius:5px;padding:6px 16px;font-weight:700;min-width:72px;}"
            "QMessageBox QPushButton:hover{background:#1b252e;border-color:#ff7a00;}"));
        if (QAbstractButton *okButton = box.button(QMessageBox::Ok))
            okButton->setStyleSheet(QStringLiteral(
                "QPushButton{background:#ff7a00;color:#101419;border:1px solid #ff9828;border-radius:5px;padding:6px 16px;font-weight:700;min-width:72px;}"
                "QPushButton:hover{background:#ff9828;}"
                "QPushButton:pressed{background:#d96500;}"));
    }
    applyNativeTitleBar(&box, dark);
    box.exec();
}


} // namespace

MainWindow::MainWindow(QWidget* parent):QMainWindow(parent),
m_ui(new Ui::MainWindow),
m_memsThread(0),
m_mems(0), m_diagnosticPanel(0), m_options(0), m_pleaseWaitBox(0), m_helpViewerDialog(0), m_actuatorTestsEnabled(false), m_adjustmentsEnabled(false), m_actuatorsOffEnabled(false), m_protocolOutput(nullptr), m_protocolModeLabel(nullptr)

{
  buildSpeedAndTempUnitTables();
  m_ui->setupUi(this);
  m_ui->label_0x20->setToolTip(I18n::text(2972318));

  // Le .ui historique fixe Tab_main à 1300x3441. Cette taille empêchait
  // Qt de réduire correctement la fenêtre sur un écran 1300x768.
  // On remet le bandeau de connexion et les onglets dans un vrai layout
  // extensible ; le défilement est ensuite assuré page par page.
  QWidget *central = m_ui->centralWidget;
  QWidget *connectionBar = central ? central->findChild<QWidget*>("layoutWidget_7") : nullptr;
  if (central && !central->layout())
  {
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    if (connectionBar)
      centralLayout->addWidget(connectionBar);
    centralLayout->addWidget(m_ui->Tab_main, 1);
  }
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  resize(1300, 690);
  qApp->processEvents();
  this->setWindowTitle(QStringLiteral(APP_NAME) + QString(" ") +
      QString::number(VER_MAJOR) + "." +
      QString::number(VER_MINOR) + "." +
      QString::number(VER_PATCH));

  m_options = new OptionsDialog(this->windowTitle(), this);
  qApp->processEvents();
  qApp->setProperty("ecuDarkTheme", m_options->getTheme() == "dark");
  qApp->setStyleSheet(m_options->getTheme() == "dark" ? STYLE_DARK : STYLE_LIGHT);
  const QList<WidgetWithBackground*> startupMeters = findChildren<WidgetWithBackground*>();
  for (WidgetWithBackground *meter : startupMeters)
    meter->updateWithBackground();

  m_mems = new MEMSInterface(m_options->getSerialDeviceName());
  qApp->processEvents();
  m_logger = new Logger(m_mems);
  // A separate GUI-thread receiver lets shutdown drain only logging
  // callbacks, not arbitrary UI events, after the serial worker has stopped.
  m_structuredLogReceiver=new QObject(this);
  // B2 evidence is independent of the actuator panel and its lifetime.
  // Drain this receiver even if the worker has already reset its family.
  m_iac2JLogReceiver=new QObject(this);
  m_legacySignalLogReceiver=new QObject(this);
  connect(m_mems,&MEMSInterface::iac2JJournalReceipt,m_iac2JLogReceiver,
      [](const QString &logPath,const QVariantMap &result){
          if(!logPath.isEmpty()&&logPath==EcuCommunicationLog::currentPath())
              EcuCommunicationLog::note(QStringLiteral("MEMS2J actuator b2: ")+
                  QString::fromUtf8(QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)));
      },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::legacyStepperTestFinished,m_iac2JLogReceiver,
      [](quint64 token,const QString &logPath,const QVariantMap &result){
          if(!logPath.isEmpty()&&logPath==EcuCommunicationLog::currentPath())
              EcuCommunicationLog::note(QStringLiteral("ROSCO stepper host check token=%1 ").arg(token)+
                  QString::fromUtf8(QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)));
      },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::legacyOutputTestFinished,m_iac2JLogReceiver,
      [](quint64 token,const QString &logPath,const QVariantMap &result){
          if(!logPath.isEmpty()&&logPath==EcuCommunicationLog::currentPath())
              EcuCommunicationLog::note(QStringLiteral("ROSCO output test token=%1 ").arg(token)+
                  QString::fromUtf8(QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)));
      },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::legacyTemperatureTestFinished,m_iac2JLogReceiver,
      [](quint64 token,const QString &logPath,const QVariantMap &result){
          if(!logPath.isEmpty()&&logPath==EcuCommunicationLog::currentPath())
              EcuCommunicationLog::note(QStringLiteral("DAVP0011 temperature token=%1 ").arg(token)+
                  QString::fromUtf8(QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)));
      },Qt::QueuedConnection);
  // Same drained GUI receiver; never append a late result to a new session.
  connect(m_mems,&MEMSInterface::immobiliser2JJournalReceipt,m_iac2JLogReceiver,
      [](const QString &logPath,const QVariantMap &result){
          if(!logPath.isEmpty()&&logPath==EcuCommunicationLog::currentPath())
              EcuCommunicationLog::note(QStringLiteral("MEMS2J immobiliser diagnostic: ")+
                  QString::fromUtf8(QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)));
      },Qt::QueuedConnection);

  m_reconnectTimer = new QTimer(this);
  m_reconnectTimer->setInterval(3000);
  m_reconnectTimer->setSingleShot(true);
  connect(m_reconnectTimer, SIGNAL(timeout()), this, SLOT(onReconnectAttempt()));

  m_faultAlertHistory.reset();

  // Use the receipt itself, rather than a delayed read of the mutable cache.
  // This includes data acquired before optional D1 identification completes.
  connect(m_mems,&MEMSInterface::ordinaryDiagnosticReceipt,this,[this](const OrdinaryDiagnosticReceipt &receipt){
      observeLegacyResume(receipt,true);
      displayDiagnosticReceipt(receipt.family,receipt.evidence,&receipt.data);
  },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::partialOrdinaryDiagnosticReceipt,this,[this](const OrdinaryDiagnosticReceipt &receipt){
      if(receipt.evidence.partialPair()){
          observeLegacyResume(receipt,false);
          displayDiagnosticReceipt(receipt.family,receipt.evidence,nullptr);
      }
  },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::structuredDiagnosticReceipt,this,
      [this](const QVariantMap &values,const QString &family,const QStringList &faults){
          if(family==QStringLiteral("MEMS2J")||family==QStringLiteral("MEMS3")){
              // A different negotiated family may have no ordinary ROSCO
              // receipt. Do not leave a legacy recovery pending indefinitely.
              if(m_legacyResume.phase()==EcuAcquisitionResume::Phase::AwaitReceipt&&m_reconnectPolicy.connected())
                  finishLegacyResume(QStringLiteral("CONTEXT_MISMATCH"));
              displayDiagnosticReceipt(family==QStringLiteral("MEMS3")?MemsEcuFamily::Mems3:MemsEcuFamily::Mems2J,
                  Mems16Na::SessionEvidence{},nullptr,values,faults);
          }
      },Qt::QueuedConnection);
  const auto logEvidence=[this](const QVariantMap &values,const QString &family){
      const bool saved=family==QStringLiteral("MODE4")?m_logger->logMode4Receipt(values):m_logger->logStructuredData(values,family);
      if(!saved){
          if(m_final2JLogDrain){m_final2JLogError=true;return;}
          onStopLogging();
          QMessageBox::warning(this,I18n::text(7054),I18n::text(7055).arg(m_logger->getLogPath()),QMessageBox::Ok);
      }
  };
  connect(m_mems,&MEMSInterface::terminalDiagnosticEvidence,m_structuredLogReceiver,logEvidence,Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::structuredDiagnosticReceipt,m_structuredLogReceiver,logEvidence,Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::ordinaryDiagnosticReceipt,this,[this](const OrdinaryDiagnosticReceipt &receipt){
      if(!m_logger->logData(&receipt.data,receipt.evidence,receipt.family,receipt.receivedAt)){
          onStopLogging();
          QMessageBox::warning(this,I18n::text(7054),I18n::text(7055).arg(m_logger->getLogPath()),QMessageBox::Ok);
      }
  },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::mode4DiagnosticEvidence,this,[logEvidence](const QVariantMap &values){
      logEvidence(values,QStringLiteral("MODE4"));
  },Qt::QueuedConnection);
  connect(m_mems, &MEMSInterface::serialInterfaceDetected, this,
          [this](const QString &portName, const QString &, const QString &) {
              // This signal precedes connected() for every supported transport.
              if (!m_closing && m_reconnectPolicy.starting())
                  m_activeSerialPort = portName;
          });
  connect(m_mems, SIGNAL(connected()), this, SLOT(onConnect()));
  connect(m_mems, SIGNAL(disconnected()), this, SLOT(onDisconnect()));
  connect(m_mems,&MEMSInterface::legacySignalReadFinished,m_legacySignalLogReceiver,
      [this](quint64 token,const QVariantMap &report){
          const bool attempted=report.value(QStringLiteral("legacy_exchange_attempted")).toBool();
          const bool follow=attempted&&!m_closing&&m_reconnectPolicy.connected();
          QString line=QStringLiteral("ROSCO_SIGNAL_CYCLE TOKEN=%1 STATE=%2 ATTEMPTED=%3 PENDING=%4 PROTECTION=UNAVAILABLE RESUME=%5")
              .arg(token)
              .arg(report.value(QStringLiteral("signal_test_state")).toString())
              .arg(attempted?1:0)
              .arg(report.value(QStringLiteral("signal_test_pending_seen")).toBool()?1:0)
              .arg(follow?QStringLiteral("AWAIT_CLOSURE"):attempted?QStringLiteral("CANCELLED"):QStringLiteral("NOT_REQUESTED"));
          if(report.contains(QStringLiteral("signal_test_result")))
              line+=QStringLiteral(" RESULT=%1").arg(report.value(QStringLiteral("signal_test_result")).toInt());
          EcuCommunicationLog::note(line);
          if(follow){
              if(m_legacyResume.active())finishLegacyResume(QStringLiteral("SUPERSEDED"));
              m_legacyResumeToken=token;
              m_legacyResumeDirectory=EcuCommunicationLog::currentDirectory();
              m_legacyResumePort=m_activeSerialPort;
              m_legacyResumeId=m_rawEcuId;
              m_legacyResumeFamily=static_cast<MemsEcuFamily>(report.value(
                  QStringLiteral("legacy_family_code"),static_cast<int>(MemsEcuFamily::Unknown)).toInt());
              m_legacyResume.begin();
          }
      },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::interactive2JFinished,this,
      [this](int,QByteArray,QByteArray,QByteArray){m_interactive2JPending=false;},Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::mems2jTransportDiagnostic,this,[](const QString &detail){
      EcuCommunicationLog::note(detail);
  },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::mems2jManualReconnectRequired,this,[this](){
      m_reconnectPolicy.requireManualAfterClose();
      EcuCommunicationLog::note(QStringLiteral("MEMS2J_RECONNEXION_MANUELLE_REQUISE_COMMANDE_ACTIVE_INCERTAINE"));
  },Qt::QueuedConnection);
  connect(m_mems,&MEMSInterface::ram2JRecoveryRequested,this,[](){
      EcuCommunicationLog::note(QStringLiteral("MEMS2J_RAM_REPRISE_SESSION"));
  },Qt::QueuedConnection);
  connect(m_mems, SIGNAL(readError()), this, SLOT(onReadError()));
  connect(m_mems, SIGNAL(readSuccess()), this, SLOT(onReadSuccess()));
  connect(m_mems, SIGNAL(failedToConnect(QString)), this, SLOT(onFailedToConnect(QString)));
  connect(m_mems,&MEMSInterface::connectionDetectionFailed,this,
          [](const QString &configuredPort,const QStringList &attemptedPorts){
              EcuCommunicationLog::note(QStringLiteral("DETECTION_EPUISEE port_configure=%1 ports_tentes=%2")
                  .arg(configuredPort,attemptedPorts.isEmpty()?QStringLiteral("aucun"):attemptedPorts.join(QLatin1Char(','))));
          });
  connect(m_mems,&MEMSInterface::mems19WakeupDiagnostic,this,
          [](const QString &port,const QString &detail){
              EcuCommunicationLog::note(QStringLiteral("WAKEUP port=%1 status=%2").arg(port,detail));
          });
  connect(m_mems,&MEMSInterface::mems2jWakeupDiagnostic,this,
          [](const QString &port,const QString &detail){
              EcuCommunicationLog::note(QStringLiteral("WAKEUP_2J port=%1 status=%2").arg(port,detail));
          });
  connect(m_mems, SIGNAL(interfaceThreadReady()), this, SLOT(onInterfaceThreadReady()));
  connect(m_mems, SIGNAL(notConnected()), this, SLOT(onNotConnected()));
  connect(m_mems, &MEMSInterface::gotEcuId, this, &MainWindow::onEcuIdReceived);
  connect(m_mems, &MEMSInterface::ecuIdentityDetected, this,
          [this](const QString &identity) {
              EcuCommunicationLog::identify(identity);
              m_rawEcuIdText.clear();
              m_recordingEcuIdentity = QStringLiteral("ECU : ") + identity;
              m_ui->m_ecuIdLabel->setText(m_recordingEcuIdentity);
              if(m_logger)m_logger->EcuIdTransmitted(m_recordingEcuIdentity);
              if (m_diagnosticPanel) m_diagnosticPanel->setEcuId(QByteArray());
          });
  connect(m_mems, SIGNAL(errorSendingCommand()), this, SLOT(onCommandError()));
  connect(m_mems,&MEMSInterface::actuatorExchangeFinished,this,[this](int command,bool received,int reply){
      Q_UNUSED(this);
      const QString hex=QStringLiteral("%1").arg(command,2,16,QLatin1Char('0')).toUpper();
      const QString result=received?QStringLiteral("%1").arg(reply,2,16,QLatin1Char('0')).toUpper():QStringLiteral("ABSENTE");
      EcuCommunicationLog::note(QStringLiteral("COMMANDE_ACTIONNEUR %1 REPONSE=%2").arg(hex,result));
  });
  connect(m_mems,&MEMSInterface::actuatorTestReply,this,[this](bool coil,bool received,int reply,QString){
    if(m_closing||!m_reconnectPolicy.connected())return;
    auto *label=findChild<QLabel*>(coil?QStringLiteral("coilTestReply"):QStringLiteral("injectorTestReply"));
    if(!label)return;
    // An ECU reply alone never establishes physical actuation, for ANY ECU.
    // Preserve the reply value for diagnosis; do not privilege a firmware.
    const QString result=received
        ? I18n::text(2972202).arg(reply)+QStringLiteral(" — ")+I18n::text(2972204)
        : I18n::text(2972203);
    label->setText(result);
    label->setToolTip(received?I18n::text(2972205):QString());
  });
  connect(this, SIGNAL(requestProtocolCommand(quint8)), m_mems, SLOT(onProtocolCommandRequested(quint8)));
  connect(m_mems, SIGNAL(protocolResponse(quint8,QByteArray)), this, SLOT(onProtocolResponse(quint8,QByteArray)));

  connect(m_mems, SIGNAL(fuelPumpTestComplete()), this, SLOT(onFuelPumpTestComplete()));
  connect(m_mems, SIGNAL(acRelayTestComplete()), this, SLOT(onACRelayTestComplete()));
  connect(m_mems, SIGNAL(ptcRelayTestComplete()), this, SLOT(onPTCRelayTestComplete()));
  connect(m_mems, SIGNAL(O2HeaterTestComplete()), this, SLOT(onO2HeaterTestComplete()));
  connect(m_mems, SIGNAL(BoostValveTestComplete()), this, SLOT(onBoostValveTestComplete()));
  connect(m_mems, SIGNAL(PurgeValveTestComplete()), this, SLOT(onPurgeValveTestComplete()));
  connect(m_mems, SIGNAL(Fan1TestComplete()), this, SLOT(onFan1TestComplete()));
  connect(m_mems, SIGNAL(Fan2TestComplete()), this, SLOT(onFan2TestComplete()));
  connect(m_mems, SIGNAL(Fan3TestComplete()), this, SLOT(onFan3TestComplete()));
  connect(m_mems, SIGNAL(moveIACComplete()), this, SLOT(onMoveIACComplete()));
  connect(m_mems, &MEMSInterface::actuatorOffUnconfirmed, this, [this](int command){
      if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
      switch(command){
      case int(MEMS_FuelPumpOff):
          m_ui->m_testFuelPumpRelayButton->setEnabled(false);
          m_ui->m_testFuelPumpOnButton->setEnabled(false);
          m_ui->m_testFuelPumpOffButton->setEnabled(true);
          break;
      case int(MEMS_PTCRelayOff):
          m_ui->m_testPTCRelayButton->setEnabled(false);
          m_ui->m_onPTCRelayButton->setEnabled(false);
          m_ui->m_offPTCRelayButton->setEnabled(true);
          break;
      case int(MEMS_ACRelayOff):
          m_ui->m_testACRelayButton->setEnabled(false);
          m_ui->m_onACRelayButton->setEnabled(false);
          m_ui->m_offACRelayButton->setEnabled(true);
          break;
      case int(MEMS_PurgeValveOff):
          m_ui->m_Purge_Valve_TestButton->setEnabled(false);
          m_ui->m_Purge_Valve_OnButton->setEnabled(false);
          m_ui->m_Purge_Valve_OffButton->setEnabled(true);
          break;
      case int(MEMS_O2HeaterOff):
          m_ui->m_O2Heater_TestButton->setEnabled(false);
          m_ui->m_O2Heater_OnButton->setEnabled(false);
          m_ui->m_O2Heater_OffButton->setEnabled(true);
          break;
      case int(MEMS_BoostValveOff):
          m_ui->m_Boost_Valve_TestButton->setEnabled(false);
          m_ui->m_Boost_Valve_OnButton->setEnabled(false);
          m_ui->m_Boost_Valve_OffButton->setEnabled(true);
          break;
      case int(MEMS_Fan1Off):
          m_ui->m_Fan1_TestButton->setEnabled(false);
          m_ui->m_Fan1_OnButton->setEnabled(false);
          m_ui->m_Fan1_OffButton->setEnabled(true);
          break;
      case int(MEMS_Fan2Off):
          m_ui->m_Fan2_TestButton->setEnabled(false);
          m_ui->m_Fan2_OnButton->setEnabled(false);
          m_ui->m_Fan2_OffButton->setEnabled(true);
          break;
      case int(MEMS_Fan3Off):
          m_ui->m_Fan3_TestButton->setEnabled(false);
          m_ui->m_Fan3_OnButton->setEnabled(false);
          m_ui->m_Fan3_OffButton->setEnabled(true);
          break;
      default: break;
      }
  });
  connect(m_mems, &MEMSInterface::allActuatorsOffAcknowledged, this, [this](){
      if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
      setActuatorTestsEnabled(true);
      setActuatorsOffEnabled(false);
  });
  connect(m_mems, SIGNAL(turnO2HeaterOff()), this, SLOT(on_m_O2Heater_OffButton_clicked()));
  connect(this, SIGNAL(moveIAC(int)), m_mems, SLOT(onIdleAirControlMovementRequest(int)));

  connect(this, SIGNAL(fuelPumpTest()), m_mems, SLOT(onFuelPumpTest()));
  connect(this, SIGNAL(fuelPumpOn()), m_mems, SLOT(onFuelPumpOn()));
  connect(this, SIGNAL(fuelPumpOff()), m_mems, SLOT(onFuelPumpOff()));
  connect(this, SIGNAL(acRelayTest()), m_mems, SLOT(onACRelayTest()));
  connect(this, SIGNAL(acRelayOn()), m_mems, SLOT(onACRelayOn()));
  connect(this, SIGNAL(acRelayOff()), m_mems, SLOT(onACRelayOff()));
  connect(this, SIGNAL(ptcRelayTest()), m_mems, SLOT(onPTCRelayTest()));
  connect(this, SIGNAL(ptcRelayOn()), m_mems, SLOT(onPTCRelayOn()));
  connect(this, SIGNAL(ptcRelayOff()), m_mems, SLOT(onPTCRelayOff()));
  connect(this, SIGNAL(ResetAdjustmentsRequested()), m_mems, SLOT(onResetAdjustmentsRequested()));
  connect(this, SIGNAL(ResetECURequested()), m_mems, SLOT(onResetECURequested()));

  connect(m_mems,&MEMSInterface::faultClear2JComparisonReady,this,[this](const QVariantMap &report){
      m_pending2JClearComparison=report;
  },Qt::QueuedConnection);
  connect(m_mems, SIGNAL(faultCodesClearSuccess()), this, SLOT(onFaultCodeClearComplete()));
  connect(m_mems, SIGNAL(adjustmentsResetSuccess()), this, SLOT(onAdjustmentsResetComplete()));
  connect(m_mems, SIGNAL(ECUResetSuccess()), this, SLOT(onECUResetComplete()));

  connect(this, SIGNAL(requestToStartPolling()), m_mems, SLOT(onStartPollingRequest()));
  connect(this, SIGNAL(requestThreadShutdown()), m_mems, SLOT(onShutdownThreadRequest()));

  connect(this, SIGNAL(Purge_Valve_Test()), m_mems, SLOT(on_m_Purge_Valve_TestButton_clicked()));
  connect(this, SIGNAL(Purge_Valve_On()), m_mems, SLOT(on_m_Purge_Valve_OnButton_clicked()));
  connect(this, SIGNAL(Purge_Valve_Off()), m_mems, SLOT(on_m_Purge_Valve_OffButton_clicked()));
  connect(this, SIGNAL(O2Heater_Test()), m_mems, SLOT(on_m_O2Heater_TestButton_clicked()));
  connect(this, SIGNAL(O2Heater_On()), m_mems, SLOT(on_m_O2Heater_OnButton_clicked()));
  connect(this, SIGNAL(O2Heater_Off()), m_mems, SLOT(on_m_O2Heater_OffButton_clicked()));
  connect(this, SIGNAL(Boost_Valve_Test()), m_mems, SLOT(on_m_Boost_Valve_TestButton_clicked()));
  connect(this, SIGNAL(Boost_Valve_On()), m_mems, SLOT(on_m_Boost_Valve_OnButton_clicked()));
  connect(this, SIGNAL(Boost_Valve_Off()), m_mems, SLOT(on_m_Boost_Valve_OffButton_clicked()));
  connect(this, SIGNAL(Fan1_Test()), m_mems, SLOT(on_m_Fan1_TestButton_clicked()));
  connect(this, SIGNAL(Fan2_Test()), m_mems, SLOT(on_m_Fan2_TestButton_clicked()));
  connect(this, SIGNAL(Fan3_Test()), m_mems, SLOT(on_m_Fan3_TestButton_clicked()));
  connect(this, SIGNAL(Fan1_On()), m_mems, SLOT(on_m_Fan1_OnButton_clicked()));
  connect(this, SIGNAL(Fan2_On()), m_mems, SLOT(on_m_Fan2_OnButton_clicked()));
  connect(this, SIGNAL(Fan3_On()), m_mems, SLOT(on_m_Fan3_OnButton_clicked()));
  connect(this, SIGNAL(Fan1_Off()), m_mems, SLOT(on_m_Fan1_OffButton_clicked()));
  connect(this, SIGNAL(Fan2_Off()), m_mems, SLOT(on_m_Fan2_OffButton_clicked()));
  connect(this, SIGNAL(Fan3_Off()), m_mems, SLOT(on_m_Fan3_OffButton_clicked()));
  connect(this, SIGNAL(CloseIAC()), m_mems, SLOT(on_m_IACMinusButton_clicked()));
  connect(this, SIGNAL(OpenIAC()), m_mems, SLOT(on_m_IACPlusButton_clicked()));
  connect(this, SIGNAL(AllActuators_Off()), m_mems, SLOT(on_m_AllActuatorsOffButton_clicked()));

  connect(this, SIGNAL(fuel_trim_plus()), m_mems, SLOT(on_m_fuel_trim_plusButton_clicked()));
  connect(this, SIGNAL(fuel_trim_minus()), m_mems, SLOT(on_m_fuel_trim_minusButton_clicked()));
  connect(this, SIGNAL(idle_decay_plus()), m_mems, SLOT(on_m_idle_decay_plusButton_clicked()));
  connect(this, SIGNAL(idle_decay_minus()), m_mems, SLOT(on_m_idle_decay_minusButton_clicked()));
  connect(this, SIGNAL(idle_speed_plus()), m_mems, SLOT(on_m_idle_speed_plusButton_clicked()));
  connect(this, SIGNAL(idle_speed_minus()), m_mems, SLOT(on_m_idle_speed_minusButton_clicked()));
  connect(this, SIGNAL(ignition_advance_plus()), m_mems, SLOT(on_m_ignition_advance_plusButton_clicked()));
  connect(this, SIGNAL(ignition_advance_minus()), m_mems, SLOT(on_m_ignition_advance_minusButton_clicked()));
  // Explicit single click route for the six maintenance correction controls.
  // setupUi may already have connected the same named slots. Remove only
  // the existing connections from these specific buttons to this window,
  // then install one typed connection; the worker route above is unchanged.
  const auto bindMaintenanceButton=[this](QPushButton *button,void (MainWindow::*handler)()){
      QObject::disconnect(button,nullptr,this,nullptr);
      QObject::connect(button,&QPushButton::clicked,this,handler,Qt::UniqueConnection);
  };
  bindMaintenanceButton(m_ui->m_fuel_trim_plusButton,&MainWindow::on_m_fuel_trim_plusButton_clicked);
  bindMaintenanceButton(m_ui->m_fuel_trim_minusButton,&MainWindow::on_m_fuel_trim_minusButton_clicked);
  bindMaintenanceButton(m_ui->m_idle_speed_plusButton,&MainWindow::on_m_idle_speed_plusButton_clicked);
  bindMaintenanceButton(m_ui->m_idle_speed_minusButton,&MainWindow::on_m_idle_speed_minusButton_clicked);
  bindMaintenanceButton(m_ui->m_ignition_advance_plusButton,&MainWindow::on_m_ignition_advance_plusButton_clicked);
  bindMaintenanceButton(m_ui->m_ignition_advance_minusButton,&MainWindow::on_m_ignition_advance_minusButton_clicked);
  connect(this, SIGNAL(interactive_mode()),m_mems,SLOT(on_interactive_push_button_clicked()));
 setWindowIcon(QIcon(":/icons/key.png"));

  qApp->processEvents();
  setupWidgets();

  // ------------------------------------------------------------
  // ROSCO / ECU session panel
  // This panel exposes documented read/session commands that are
  // not otherwise exposed by the application. It does not expose
  // the undocumented D3 recoding command.
  // ------------------------------------------------------------
  QWidget *protocolTab = new QWidget(this);
  QVBoxLayout *protocolLayout = new QVBoxLayout(protocolTab);
  protocolLayout->setContentsMargins(10,8,10,8);
  protocolLayout->setSpacing(8);

  QGroupBox *sessionBox = new QGroupBox(I18n::text(7000) /* EN: Session ECU / ROSCO */, protocolTab);
  sessionBox->setObjectName(QStringLiteral("workshopRoscoSession"));
  QGridLayout *sessionGrid = new QGridLayout(sessionBox);
  sessionGrid->setContentsMargins(10,14,10,10);
  sessionGrid->setSpacing(7);
  for(int column=0;column<4;++column)sessionGrid->setColumnStretch(column,1);

  QLabel *sessionInfo = new QLabel(
      I18n::text(7001) /* EN: Read : D0 / D1 / D2 / F0    |    Session : F2 / F3 / F4 / F5 */,
      sessionBox);
  sessionInfo->setWordWrap(true);
  sessionGrid->addWidget(sessionInfo, 0, 0, 1, 4);

  m_protocolModeLabel = new QLabel(I18n::text(7002) /* EN: Mode: unknown */, sessionBox);
  sessionGrid->addWidget(m_protocolModeLabel, 1, 0, 1, 4);

  const QList<QPair<QString, quint8> > readCommands = {
      qMakePair(I18n::text(7003) /* EN: D0  • Identification */, quint8(0xD0)),
      qMakePair(I18n::text(7004) /* EN: D1  • Extended identifier */, quint8(0xD1)),
      qMakePair(I18n::text(7005) /* EN: D2  • Immobiliser signal read */, quint8(0xD2)),
      qMakePair(I18n::text(7006) /* EN: F0  • Status session */, quint8(0xF0))
  };

  int col = 0;
  for (const auto &entry : readCommands)
  {
    QPushButton *button = new QPushButton(entry.first, sessionBox);
    button->setMinimumHeight(34);
    sessionGrid->addWidget(button, 2+col/2, (col%2)*2, 1, 2);
    ++col;
    connect(button, &QPushButton::clicked, this, [this, entry]() {
      emit requestProtocolCommand(entry.second);
    });
  }

  QLabel *modeWarning = new QLabel(
      I18n::text(7079) /* EN: Mode change: the command is sent only on request. D3 (ECU recoding) remains intentionally disabled. */,
      sessionBox);
  modeWarning->setWordWrap(true);
  sessionGrid->addWidget(modeWarning, 4, 0, 1, 4);

  const QList<QPair<QString, quint8> > modeCommands = {
      qMakePair(I18n::text(7007) /* EN: F2  → mode 6 */, quint8(0xF2)),
      qMakePair(I18n::text(7008) /* EN: F3  → mode 4 */, quint8(0xF3)),
      qMakePair(I18n::text(7009) /* EN: F4  → normal session */, quint8(0xF4)),
      qMakePair(I18n::text(7010) /* EN: F5  → mode 3 */, quint8(0xF5))
  };

  col = 0;
  for (const auto &entry : modeCommands)
  {
    QPushButton *button = new QPushButton(entry.first, sessionBox);
    button->setMinimumHeight(34);
    sessionGrid->addWidget(button, 5+col/2, (col%2)*2, 1, 2);
    ++col;
    connect(button, &QPushButton::clicked, this, [this, entry]() {
      emit requestProtocolCommand(entry.second);
    });
  }

  protocolLayout->addWidget(sessionBox);

  m_protocolOutput = new QTextEdit(protocolTab);
  m_protocolOutput->setReadOnly(true);
  m_protocolOutput->setMinimumHeight(130);
  m_protocolOutput->setPlaceholderText(
      I18n::text(7011) /* EN: ROSCO responses will appear here in hexadecimal. */);
  protocolLayout->addWidget(m_protocolOutput, 1);

  // Keep the original ROSCO controls and their receiver intact. Only the
  // presentation changes; the new repair page shares the original panel.
  m_diagnosticPanel = new DiagnosticPanel(this);
  m_diagnosticPanel->setTestBookWorker(m_mems);
  auto *workshopHost=new QWidget(this);
  workshopHost->setObjectName(QStringLiteral("ecu_rosco_tab")); // stable rank 9 during migration
  auto *workshopLayout=new QVBoxLayout(workshopHost);
  workshopLayout->setContentsMargins(0,0,0,0);
  auto *sections=new QTabWidget(workshopHost);
  sections->setObjectName(QStringLiteral("workshopSections"));
  sections->tabBar()->setElideMode(Qt::ElideNone);
  sections->tabBar()->setUsesScrollButtons(true);
  sections->tabBar()->setExpanding(false);
  sections->tabBar()->setStyleSheet(QStringLiteral("QTabBar::tab{padding:7px 14px;min-height:20px;min-width:145px;}QTabBar::tab:selected{color:#ff9828;border-bottom:2px solid #ff9828;}QTabBar::tab:hover{color:#ff9828;}"));
  auto *repair=new WorkshopTestPage(m_diagnosticPanel,sections);
  sections->addTab(repair,WorkshopTestPage::repairTitle());
  protocolTab->setObjectName(QStringLiteral("workshopRoscoProtocol"));
  auto *technical=new QScrollArea(sections);
  technical->setObjectName(QStringLiteral("workshopTechnicalScroll"));
  technical->setWidgetResizable(true);
  technical->setWidget(protocolTab);
  sections->addTab(technical,WorkshopTestPage::technicalTitle());
  workshopLayout->addWidget(sections);
  m_ui->Tab_main->addTab(workshopHost,DiagnosticPanel::workshopTitle());
  connect(sections,&QTabWidget::currentChanged,this,[this,repair](int){update2JAcquisitionNeeds();repair->refresh();});
  connect(this,&MainWindow::offlineEcuPresentationChanged,repair,[repair](const QString &){repair->refresh();});
  m_ui->Tab_main->addTab(m_diagnosticPanel, I18n::text(7013) /* EN: Automatic diagnostics */);

  // Navigation des onglets : sur les écrans étroits, Qt affiche des
  // boutons de défilement plutôt que de couper les onglets sur les côtés.
  QTabBar *mainTabBar = m_ui->Tab_main->tabBar();
  mainTabBar->setUsesScrollButtons(true);
  mainTabBar->setElideMode(Qt::ElideRight);
  mainTabBar->setExpanding(false);

  // Adaptation automatique des pages fixes aux différentes résolutions.
  makeFixedTabsScrollable();
  m_ui->Tab_main->setCurrentIndex(0); // Toujours démarrer sur Aperçu
  initializeInjectionRamTestUi(this);
  I18n::apply(this); // save translated baseline before showing offline reference
  setDefaultFaultLabels();
  showNaPages(Mems16Na::SessionEvidence(),true);
  // Keep the scoped reference help independently of the live decoder profile.
  for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2}){
    for(int row=1;row<grid->rowCount();++row){
      auto *item=grid->itemAtPosition(row,1);
      auto *name=item?qobject_cast<QLabel*>(item->widget()):nullptr;
      if(name&&!name->toolTip().isEmpty())
        name->setProperty("sessionRawReferenceHelp",name->toolTip());
    }
  }
  TooltipBubbleManager::install(this);
  initializeOverviewLive(this);
  refreshConnectionHeader();
}




MainWindow::~MainWindow()
{
  delete m_tempLimits;
  delete m_airtempLimits;
  delete m_tempRange;
  delete m_airtempRange;
  delete m_tempUnitSuffix;
  delete m_options;
  delete m_mems;
  delete m_memsThread;
}

/**
 * Populates hash tables with unit-of-measure suffixes and temperature thresholds
 */
void MainWindow::buildSpeedAndTempUnitTables()
{
  m_tempUnitSuffix = new QHash <TemperatureUnits, QString>;
  m_tempUnitSuffix->insert(Fahrenheit, QStringLiteral("°F"));
  m_tempUnitSuffix->insert(Celsius, "°C");

  m_tempRange = new QHash <TemperatureUnits, QPair <int, int> >;
  m_airtempRange = new QHash <TemperatureUnits, QPair <int, int> >;

  m_tempRange->insert(Fahrenheit, qMakePair(0, 280));
  m_tempRange->insert(Celsius, qMakePair(0, 120));
  m_airtempRange->insert(Fahrenheit, qMakePair(0, 200));
  m_airtempRange->insert(Celsius, qMakePair(-20, 80));

  m_tempLimits = new QHash <TemperatureUnits, QPair <int, int> >;
  m_airtempLimits = new QHash <TemperatureUnits, QPair <int, int> >;

  m_tempLimits->insert(Fahrenheit, qMakePair(183.75, 218.75));
  m_tempLimits->insert(Celsius, qMakePair(86.25, 105));
  m_airtempLimits->insert(Fahrenheit, qMakePair(120, 120));
  m_airtempLimits->insert(Celsius, qMakePair(50, 50));
}

/**
 * Instantiates widgets used in the main window.
 */
void MainWindow::setupWidgets()
{
  // Mise en page multilingue : les boutons des Réglages sont espacés de 30 px
  // dans la page historique. Une hauteur fixe de 28 px évite tout chevauchement
  // tout en laissant assez de place aux jambages (g/p/q/y).
  const QList<QPushButton*> settingsButtons = m_ui->emission_tab->findChildren<QPushButton*>();
  for (QPushButton *button : settingsButtons)
    button->setFixedHeight(28);

  // Actionneurs : libellés et boutons ont la même hauteur minimale.
  // Le QGridLayout assure ainsi un alignement vertical propre dans toutes les langues.
  const QList<QLabel*> actuatorLabels = m_ui->actuators->findChildren<QLabel*>();
  for (QLabel *label : actuatorLabels)
  {
    label->setMinimumHeight(28);
    label->setAlignment(label->alignment() | Qt::AlignVCenter);
  }

  const QList<QPushButton*> actuatorButtons = m_ui->actuators->findChildren<QPushButton*>();
  for (QPushButton *button : actuatorButtons)
    button->setMinimumHeight(28);

  // Largeur confortable dans les deux langues.
  const int connectButtonWidth = qMax(120, m_ui->m_connectButton->fontMetrics().horizontalAdvance(m_ui->m_connectButton->text()) + 30);
  const int disconnectButtonWidth = qMax(120, m_ui->m_disconnectButton->fontMetrics().horizontalAdvance(m_ui->m_disconnectButton->text()) + 30);
  m_ui->m_connectButton->setFixedWidth(connectButtonWidth);
  m_ui->m_disconnectButton->setFixedWidth(disconnectButtonWidth);
  if (m_ui->horizontalLayoutecuconnect)
    m_ui->horizontalLayoutecuconnect->setContentsMargins(10, 0, 0, 0);
  // set menu and button icons
  m_ui->m_exitAction->setIcon(sessionQuitMenuIcon(style()));
  m_ui->m_editSettingsAction->setIcon(sessionOptionsMenuIcon(false));
  m_ui->m_helpContentsAction->setIcon(sessionHelpMenuIcon(false));
  m_ui->m_helpAboutAction->setIcon(sessionHelpMenuIcon(true));
  m_ui->m_startLoggingButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
  m_ui->m_stopLoggingButton->setIcon(style()->standardIcon(QStyle::SP_MediaStop));

  // Ajout de l'option "Toujours au premier plan" dans le menu Options
  QAction *alwaysOnTopAction = new QAction(I18n::text(7014) /* EN: Always on top */, this);
  alwaysOnTopAction->setObjectName(QStringLiteral("sessionAlwaysOnTopAction"));
  alwaysOnTopAction->setIcon(sessionOptionsMenuIcon(true));
  alwaysOnTopAction->setCheckable(true);
  alwaysOnTopAction->setChecked(false);
  m_ui->m_optionsMenu->addAction(alwaysOnTopAction);
  connect(alwaysOnTopAction, SIGNAL(toggled(bool)), this, SLOT(onToggleAlwaysOnTop(bool)));

  // Ajout du bouton "Vue instantanée" dans la barre de statut ECU, après Erreurs ECU.
  QPushButton *snapshotButton = new QPushButton(I18n::text(7015) /* EN: Snapshot */, this);
  QPushButton *viewCapturesButton = new QPushButton(I18n::text(7016) /* EN: View captures */, this);
  if (m_ui->ecuStatusLayout) {
    m_ui->ecuStatusLayout->setContentsMargins(10, 0, 10, 0);
    m_ui->ecuStatusLayout->addWidget(snapshotButton);
    m_ui->ecuStatusLayout->addWidget(viewCapturesButton);
  }
  connect(snapshotButton, SIGNAL(clicked()), this, SLOT(onSnapshotClicked()));
  connect(viewCapturesButton, SIGNAL(clicked()), this, SLOT(onViewCapturesClicked()));

  // Ajout de l'onglet "toutes les mesures" (reconstruit : son contenu
  // d'origine était resté commenté dans le fichier .ui, le rendant vide)
  m_summaryTab = new SummaryTab(this);
  m_ui->Tab_main->insertTab(2, m_summaryTab, I18n::text(7017) /* EN: All measurements */);


  // Ajout de l'onglet "Analyse" (lecture de fichiers CSV enregistrés)
  AnalysisTab *analysisTab = new AnalysisTab(this);
  m_ui->Tab_main->addTab(analysisTab, I18n::text(7018) /* EN: Analysis */);
  connect(analysisTab,&AnalysisTab::acquisitionSourceChanged,this,[this](){update2JAcquisitionNeeds();});
  connect(m_ui->Tab_main,&QTabWidget::currentChanged,this,[this](int){update2JAcquisitionNeeds();});
  update2JAcquisitionNeeds();

  // connect menu item signals
  setupFirmwareBackupMenu();
  connect(m_ui->m_exitAction, SIGNAL(triggered()), this, SLOT(onExitSelected()));
  connect(m_ui->m_editSettingsAction, SIGNAL(triggered()), this, SLOT(onEditOptionsClicked()));
  connect(m_ui->m_helpContentsAction, SIGNAL(triggered()), this, SLOT(onHelpContentsClicked()));
  connect(m_ui->m_helpAboutAction, SIGNAL(triggered()), this, SLOT(onHelpAboutClicked()));

  // connect button signals
  connect(m_ui->m_connectButton, SIGNAL(clicked()), this, SLOT(onConnectClicked()));
  connect(m_ui->m_disconnectButton, SIGNAL(clicked()), this, SLOT(onDisconnectClicked()));
  connect(m_ui->m_startLoggingButton, SIGNAL(clicked()), this, SLOT(onStartLogging()));
  connect(m_ui->m_stopLoggingButton, SIGNAL(clicked()), this, SLOT(onStopLogging()));
  connect(m_ui->m_clearFaultsButton, SIGNAL(clicked()), m_mems, SLOT(onFaultCodesClearRequested()));
  connect(m_ui->m_clearRecordedAnomalies, SIGNAL(clicked()), this, SLOT(clearRecordedAnomalies()));
  connect(m_mems, &MEMSInterface::recordedAnomaliesCleared, this, &MainWindow::onRecordedAnomaliesCleared);
  connect(m_ui->m_saveAdjustmentsButton, &QPushButton::clicked,
          m_mems, &MEMSInterface::onSaveAdjustmentsRequested);
  // Record the outcome and elapsed time on the GUI thread, where the
  // communications journal is managed; never turn a missing ACK into a
  // misleading modal error.
  connect(m_mems, &MEMSInterface::adjustmentsSaveDiagnostic, this,
          [](const QString &detail) { EcuCommunicationLog::note(detail); });
  connect(m_mems, &MEMSInterface::resetCommandDiagnostic, this,
          [](const QString &detail) { EcuCommunicationLog::note(detail); });
  connect(m_mems,&MEMSInterface::settings2JResult,this,[this](int outcome){
      if(m_closing||m_mems->ecuFamily()!=MemsEcuFamily::Mems2J)return;
      using O=Mems2JProtocol::LearnedSettingOutcome;
      const QString lang=I18n::language();
      const int l=lang=="en"?1:lang=="de"?2:lang=="es"?3:lang=="it"?4:lang=="pt"?5:lang=="nl"?6:lang=="ja"?7:0;
      static const char *messages[][8]={
          {"Commande non envoyée.","Command not sent.","Befehl nicht gesendet.","Orden no enviada.","Comando non inviato.","Comando não enviado.","Opdracht niet verzonden.","コマンドは送信されていません。"},
          {"Lecture préalable 61/3A indisponible : aucune modification envoyée.","Initial 61/3A reading unavailable: no change sent.","Vorherige Abfrage 61/3A fehlt: keine Änderung gesendet.","Lectura previa 61/3A no disponible: no se envió ningún cambio.","Lettura iniziale 61/3A non disponibile: nessuna modifica inviata.","Leitura inicial 61/3A indisponível: nenhuma alteração enviada.","Voorafgaande uitlezing 61/3A niet beschikbaar: geen wijziging verzonden.","事前の61/3A読み出しができないため、変更は送信されていません。"},
          {"Adaptation sur deux bancs : cette commande ne règle pas uniquement le banc 1.","Two-bank adaptation: this command does not adjust bank 1 alone.","Zweibank-Adaption: dieser Befehl ändert nicht nur Bank 1.","Adaptación de dos bancos: esta orden no ajusta solo el banco 1.","Adattamento a due banchi: il comando non regola solo il banco 1.","Adaptação de dois bancos: este comando não regula apenas o banco 1.","Adaptatie op twee banken: deze opdracht stelt niet alleen bank 1 af.","2バンクの学習値：このコマンドはバンク1だけを調整するものではありません。"},
          {"Limite du mot de réglage atteinte.","Setting word limit reached.","Grenze des Einstellworts erreicht.","Límite de la palabra de ajuste alcanzado.","Limite della parola di regolazione raggiunto.","Limite da palavra de ajuste atingido.","Grens van de instelwaarde bereikt.","設定ワードの限界に達しました。"},
          {"Modification refusée par le calculateur.","Change refused by ECU.","Änderung vom Steuergerät abgelehnt.","Cambio rechazado por la ECU.","Modifica rifiutata dalla centralina.","Alteração recusada pela ECU.","Wijziging door de ECU geweigerd.","ECUが変更を拒否しました。"},
          {"Émission incertaine : aucune répétition automatique.","Submission uncertain: no automatic retry.","Übertragung ungewiss: keine automatische Wiederholung.","Envío incierto: sin reintento automático.","Invio incerto: nessun nuovo tentativo automatico.","Envio incerto: sem repetição automática.","Verzending onzeker: geen automatische herhaling.","送信結果が不明です。自動再送は行いません。"},
          {"Commande acquittée, modification non confirmée par relecture.","Command acknowledged, change not confirmed by readback.","Befehl quittiert, Änderung durch Rücklesen nicht bestätigt.","Orden aceptada, cambio no confirmado por relectura.","Comando accettato, modifica non confermata dalla rilettura.","Comando aceite, alteração não confirmada pela releitura.","Opdracht bevestigd, wijziging niet bevestigd door heruitlezing.","コマンドは受理されましたが、再読み出しで変更を確認できませんでした。"},
          {"Réglage confirmé par relecture ECU.","Setting confirmed by ECU readback.","Einstellung durch Rücklesen bestätigt.","Ajuste confirmado por relectura de la ECU.","Regolazione confermata dalla rilettura ECU.","Ajuste confirmado pela releitura da ECU.","Instelling bevestigd door heruitlezing van de ECU.","ECUの再読み出しで設定を確認しました。"},
          {"Réinitialisation acquittée, résultat non confirmé par relecture.","Reset acknowledged, result not confirmed by readback.","Rücksetzung quittiert, Ergebnis nicht durch Rücklesen bestätigt.","Reinicio aceptado, resultado no confirmado por relectura.","Ripristino accettato, risultato non confermato dalla rilettura.","Reposição aceite, resultado não confirmado pela releitura.","Reset bevestigd, resultaat niet bevestigd door heruitlezing.","リセットは受理されましたが、再読み出しで結果を確認できませんでした。"},
          {"Adaptations relues à zéro ; effacement des historiques non confirmé.","Adaptations read back as zero; clearing stored faults not confirmed.","Adaptionen als null gelesen; Löschen der gespeicherten Fehler nicht bestätigt.","Adaptaciones releídas a cero; borrado de históricos no confirmado.","Adattamenti riletti a zero; cancellazione dello storico non confermata.","Adaptações relidas a zero; limpeza do histórico não confirmada.","Adaptaties opnieuw als nul uitgelezen; wissen van opgeslagen storingen niet bevestigd.","学習値がゼロであることを再読み出しで確認しました。故障履歴の消去は未確認です。"},
          {"Demande de sauvegarde acquittée, corrections relues inchangées. Écriture non volatile non vérifiée.","Save request acknowledged, corrections read back unchanged. Nonvolatile write not verified.","Speicheranforderung quittiert, Korrekturen unverändert zurückgelesen. Nichtflüchtiger Schreibvorgang nicht bestätigt.","Solicitud de guardado aceptada, correcciones releídas sin cambios. Escritura no volátil no verificada.","Richiesta di salvataggio accettata, correzioni rilette invariate. Scrittura non volatile non verificata.","Pedido de gravação aceite, correções relidas sem alterações. Escrita não volátil não verificada.","Opslagverzoek bevestigd, correcties ongewijzigd teruggelezen. Niet-vluchtige opslag niet geverifieerd.","保存要求は受理され、再読み出しで補正値に変化はありませんでした。不揮発性メモリーへの書き込みは未確認です。"},
          {"Corrections d'allumage, régime et injection relues à zéro. Position de base apprise non réinitialisée.","Ignition, idle-speed and injection corrections read back as zero. Learned base position not reset.","Zündungs-, Leerlaufdrehzahl- und Einspritzkorrekturen als null zurückgelesen. Erlernte Grundposition nicht zurückgesetzt.","Correcciones de encendido, ralentí e inyección releídas a cero. Posición base aprendida no reiniciada.","Correzioni di accensione, regime minimo e iniezione rilette a zero. Posizione base appresa non azzerata.","Correções de ignição, ralenti e injeção relidas a zero. Posição base aprendida não reiniciada.","Ontstekings-, toerental- en injectiecorrecties als nul teruggelezen. Aangeleerde basispositie niet gereset.","点火、回転数、噴射の補正値がゼロであることを再読み出しで確認しました。学習済み基準位置はリセットされていません。"},
          {"Réinitialisation des corrections incomplète ou non confirmée. Consulter les valeurs relues.","Correction reset incomplete or unconfirmed. Check the readback values.","Rücksetzung der Korrekturen unvollständig oder unbestätigt. Rücklesewerte prüfen.","Reinicio de correcciones incompleto o no confirmado. Consulte los valores releídos.","Azzeramento delle correzioni incompleto o non confermato. Controllare i valori riletti.","Reposição das correções incompleta ou não confirmada. Consulte os valores relidos.","Reset van correcties onvolledig of niet bevestigd. Raadpleeg de opnieuw uitgelezen waarden.","補正値のリセットが不完全、または未確認です。再読み出し値を確認してください。"}
      };
      if(outcome<0||outcome>=int(sizeof(messages)/sizeof(messages[0])))return;
      const QString message=QString::fromUtf8(messages[outcome][l]);
      statusBar()->showMessage(message,6000);
      if(outcome!=int(O::Confirmed))QMessageBox::information(this,QStringLiteral("MEMS 2J"),message,QMessageBox::Ok);
  });
  connect(m_mems, &MEMSInterface::adjustmentsSaveAcknowledged, this, [this]() {
      QMessageBox::information(this, I18n::text(7080), I18n::text(7081));
  });
  connect(m_ui->m_resetAdjustmentsButton, SIGNAL(clicked()), this, SLOT(onConfirmResetAdjustments()));
  connect(m_ui->m_resetECUButton, SIGNAL(clicked()), this, SLOT(onConfirmResetECU()));
  connect(m_ui->m_testACRelayButton, SIGNAL(clicked()), this, SLOT(onTestACRelayClicked()));
  connect(m_ui->m_onACRelayButton, SIGNAL(clicked()), this, SLOT(onOnACRelayClicked()));
  connect(m_ui->m_offACRelayButton, SIGNAL(clicked()), this, SLOT(onOffACRelayClicked()));
  connect(m_ui->m_testFuelPumpRelayButton, SIGNAL(clicked()), this, SLOT(onTestFuelPumpRelayClicked()));
  connect(m_ui->m_testFuelPumpOnButton, SIGNAL(clicked()), this, SLOT(onTestFuelPumpOnClicked()));
  connect(m_ui->m_testFuelPumpOffButton, SIGNAL(clicked()), this, SLOT(onTestFuelPumpOffClicked()));
  connect(m_ui->m_testPTCRelayButton, SIGNAL(clicked()), this, SLOT(onTestPTCRelayClicked()));
  connect(m_ui->m_onPTCRelayButton, SIGNAL(clicked()), this, SLOT(onOnPTCRelayClicked()));
  connect(m_ui->m_offPTCRelayButton, SIGNAL(clicked()), this, SLOT(onOffPTCRelayClicked()));
  connect(m_ui->m_testIgnitionCoilButton, SIGNAL(clicked()), m_mems, SLOT(onIgnitionCoilTest()));
  connect(m_ui->m_testFuelInjectorButton, SIGNAL(clicked()), m_mems, SLOT(onFuelInjectorTest()));
  connect(m_ui->m_moveIACButton, SIGNAL(clicked()), this, SLOT(onMoveIACClicked()));
  // The 21 on_<objectName>_clicked slots are connected by setupUi/connectSlotsByName.
  // Do not connect them again: a single physical click must emit one ECU request.



  // set the LED colors
  m_ui->m_commsGoodLed->setOnColor1(QColor(102, 255, 102));
  m_ui->m_commsGoodLed->setOnColor2(QColor(82, 204, 82));
  m_ui->m_commsGoodLed->setOffColor1(QColor(0, 102, 0));
  m_ui->m_commsGoodLed->setOffColor2(QColor(0, 51, 0));
  m_ui->m_commsBadLed->setOnColor1(QColor(255, 0, 0));
  m_ui->m_commsBadLed->setOnColor2(QColor(176, 0, 2));
  m_ui->m_commsBadLed->setOffColor1(QColor(20, 0, 0));
  m_ui->m_commsBadLed->setOffColor2(QColor(90, 0, 2));

  m_ui->m_idleSwitchLed->setOnColor1(QColor(102, 255, 102));
  m_ui->m_idleSwitchLed->setOnColor2(QColor(82, 204, 82));
  m_ui->m_idleSwitchLed->setOffColor1(QColor(0, 102, 0));
  m_ui->m_idleSwitchLed->setOffColor2(QColor(0, 51, 0));

  m_ui->m_closedLoopLed->setOnColor1(QColor(102, 255, 102));
  m_ui->m_closedLoopLed->setOnColor2(QColor(82, 204, 82));
  m_ui->m_closedLoopLed->setOffColor1(QColor(0, 102, 0));
  m_ui->m_closedLoopLed->setOffColor2(QColor(0, 51, 0));

  m_ui->closedloop_led->setOnColor1(QColor(102, 255, 102));
  m_ui->closedloop_led->setOnColor2(QColor(82, 204, 82));
  m_ui->closedloop_led->setOffColor1(QColor(0, 102, 0));
  m_ui->closedloop_led->setOffColor2(QColor(0, 51, 0));
  
  m_ui->idleswitch_led->setOnColor1(QColor(102, 255, 102));
  m_ui->idleswitch_led->setOnColor2(QColor(82, 204, 82));
  m_ui->idleswitch_led->setOffColor1(QColor(0, 102, 0));
  m_ui->idleswitch_led->setOffColor2(QColor(0, 51, 0));

  m_ui->m_faultLedATS->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedATS->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedATS->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedATS->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedFTS->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedFTS->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedFTS->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedFTS->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedCTS->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedCTS->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedCTS->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedCTS->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedFuelPump->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedFuelPump->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedFuelPump->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedFuelPump->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedFuelPumpSupply->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedFuelPumpSupply->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedFuelPumpSupply->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedFuelPumpSupply->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedPurge->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedPurge->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedPurge->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedPurge->setOffColor2(QColor(90, 0, 2));  
  m_ui->m_faultLedTps->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedTps->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedTps->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedTps->setOffColor2(QColor(90, 0, 2));
  m_ui->m_engine_error->setOnColor1(QColor(255, 0, 0));
  m_ui->m_engine_error->setOnColor2(QColor(176, 0, 2));
  m_ui->m_engine_error->setOffColor1(QColor(20, 0, 0));
  m_ui->m_engine_error->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed03->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed03->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed03->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed03->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed04->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed04->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed04->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed04->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed05->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed05->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed05->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed05->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed07->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed07->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed07->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed07->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed08->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed08->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed08->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed08->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed09->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed09->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed09->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed09->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed12->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed12->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed12->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed12->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed15->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed15->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed15->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed15->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed18->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed18->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed18->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed18->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed21->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed21->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed21->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed21->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed22->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed22->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed22->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed22->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed23->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed23->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed23->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed23->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLed24->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLed24->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLed24->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLed24->setOffColor2(QColor(90, 0, 2));
  m_ui->m_LambdaSensor->setOnColor1(QColor(255, 0, 0));
  m_ui->m_LambdaSensor->setOnColor2(QColor(176, 0, 2));
  m_ui->m_LambdaSensor->setOffColor1(QColor(20, 0, 0));
  m_ui->m_LambdaSensor->setOffColor2(QColor(90, 0, 2));
  m_ui->m_JackCount->setOnColor1(QColor(255, 0, 0));
  m_ui->m_JackCount->setOnColor2(QColor(176, 0, 2));
  m_ui->m_JackCount->setOffColor1(QColor(20, 0, 0));
  m_ui->m_JackCount->setOffColor2(QColor(90, 0, 2));
  m_ui->m_LambdaMax->setOnColor1(QColor(255, 0, 0));
  m_ui->m_LambdaMax->setOnColor2(QColor(176, 0, 2));
  m_ui->m_LambdaMax->setOffColor1(QColor(20, 0, 0));
  m_ui->m_LambdaMax->setOffColor2(QColor(90, 0, 2));
  m_ui->m_LambdaMaxOnce->setOnColor1(QColor(255, 0, 0));
  m_ui->m_LambdaMaxOnce->setOnColor2(QColor(176, 0, 2));
  m_ui->m_LambdaMaxOnce->setOffColor1(QColor(20, 0, 0));
  m_ui->m_LambdaMaxOnce->setOffColor2(QColor(90, 0, 2));
  m_ui->m_LambdaMin->setOnColor1(QColor(255, 0, 0));
  m_ui->m_LambdaMin->setOnColor2(QColor(176, 0, 2));
  m_ui->m_LambdaMin->setOffColor1(QColor(20, 0, 0));
  m_ui->m_LambdaMin->setOffColor2(QColor(90, 0, 2));
  m_ui->m_LambdaMinOnce->setOnColor1(QColor(255, 0, 0));
  m_ui->m_LambdaMinOnce->setOnColor2(QColor(176, 0, 2));
  m_ui->m_LambdaMinOnce->setOffColor1(QColor(20, 0, 0));
  m_ui->m_LambdaMinOnce->setOffColor2(QColor(90, 0, 2));
  m_ui->m_IACMin->setOnColor1(QColor(255, 0, 0));
  m_ui->m_IACMin->setOnColor2(QColor(176, 0, 2));
  m_ui->m_IACMin->setOffColor1(QColor(20, 0, 0));
  m_ui->m_IACMin->setOffColor2(QColor(90, 0, 2));
  m_ui->m_IACMinOnce->setOnColor1(QColor(255, 0, 0));
  m_ui->m_IACMinOnce->setOnColor2(QColor(176, 0, 2));
  m_ui->m_IACMinOnce->setOffColor1(QColor(20, 0, 0));
  m_ui->m_IACMinOnce->setOffColor2(QColor(90, 0, 2));
  
  m_ui->m_faultLedTpsSupply->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedTpsSupply->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedTpsSupply->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedTpsSupply->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedLambdaCircuit->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedLambdaCircuit->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedLambdaCircuit->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedLambdaCircuit->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedLambdaSupply->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedLambdaSupply->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedLambdaSupply->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedLambdaSupply->setOffColor2(QColor(90, 0, 2));
  m_ui->m_faultLedMap->setOnColor1(QColor(255, 0, 0));
  m_ui->m_faultLedMap->setOnColor2(QColor(176, 0, 2));
  m_ui->m_faultLedMap->setOffColor1(QColor(20, 0, 0));
  m_ui->m_faultLedMap->setOffColor2(QColor(90, 0, 2));

  m_ui->m_logFileNameBox->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd_hh.mm"));
  m_ui->m_logFileNameBox->setProperty("initialLogName",m_ui->m_logFileNameBox->text());

  m_ui->m_mapGauge->setMinimum(0.0);
  m_ui->m_mapGauge->setMaximum(100.0);
  m_ui->m_mapGauge->setSuffix(" kPa");
  m_ui->m_mapGauge->setNominal(100.0);
  m_ui->m_mapGauge->setCritical(110.0);

  m_ui->m_revCounter->setMinimum(0.0);
  m_ui->m_revCounter->setMaximum(8000);
  m_ui->m_revCounter->setSuffix(" RPM");
  m_ui->m_revCounter->setNominal(8000);
  m_ui->m_revCounter->setCritical(6500);

  m_ui->m_revCounter_exhaust->setMinimum(0.0);
  m_ui->m_revCounter_exhaust->setMaximum(2000);
  m_ui->m_revCounter_exhaust->setSuffix(" RPM");
  m_ui->m_revCounter_exhaust->setNominal(2000);
  m_ui->m_revCounter_exhaust->setCritical(6500);
  
  m_ui->e_idle_error->setMinimum(0.0);
  m_ui->e_idle_error->setMaximum(200);
  m_ui->e_idle_error->setSuffix(" RPM");
  m_ui->e_idle_error->setNominal(75);
  m_ui->e_idle_error->setCritical(75);
  
  m_ui->e_ignition_advance->setMinimum(0);
  m_ui->e_ignition_advance->setMaximum(40);
  m_ui->e_ignition_advance->setSuffix("°");
  m_ui->e_ignition_advance->setNominal(45);
  m_ui->e_ignition_advance->setCritical(45);
  
  m_ui->e_short_term_fuel_trim->setMinimum(-20);
  m_ui->e_short_term_fuel_trim->setMaximum(20);
  m_ui->e_short_term_fuel_trim->setSuffix("%");
  m_ui->e_short_term_fuel_trim->setNominal(20);
  m_ui->e_short_term_fuel_trim->setCritical(20);
  
  m_ui->e_lambda->setMinimum(0);
  m_ui->e_lambda->setMaximum(900);
  m_ui->e_lambda->setSuffix(" mV");
  m_ui->e_lambda->setNominal(900);
  m_ui->e_lambda->setCritical(950);
  
  TemperatureUnits tempUnits = m_options->getTemperatureUnits();
  int tempMin = m_tempRange->value(tempUnits).first;
  int tempMax = m_tempRange->value(tempUnits).second;
  int airtempMin = m_airtempRange->value(tempUnits).first;
  int airtempMax = m_airtempRange->value(tempUnits).second;

  m_ui->m_waterTempGauge->setValue(tempMin);
  m_ui->m_waterTempGauge->setMaximum(tempMax);
  m_ui->m_waterTempGauge->setMinimum(tempMin);
  m_ui->m_waterTempGauge->setSuffix(m_tempUnitSuffix->value(tempUnits));
  m_ui->m_waterTempGauge->setProperty("session219Unit",m_tempUnitSuffix->value(tempUnits));
  m_ui->m_waterTempGauge->setNominal(m_tempLimits->value(tempUnits).first);
  m_ui->m_waterTempGauge->setCritical(m_tempLimits->value(tempUnits).second);

  m_ui->m_airTempGauge->setValue(airtempMin);
  m_ui->m_airTempGauge->setMaximum(airtempMax);
  m_ui->m_airTempGauge->setMinimum(airtempMin);
  m_ui->m_airTempGauge->setSuffix(m_tempUnitSuffix->value(tempUnits));
  m_ui->m_airTempGauge->setProperty("session219Unit",m_tempUnitSuffix->value(tempUnits));
  m_ui->m_airTempGauge->setNominal(m_airtempLimits->value(tempUnits).first);
  m_ui->m_airTempGauge->setCritical(m_airtempLimits->value(tempUnits).second);

  m_ui->m_throttle_pos->setMinimum(0.0);
  m_ui->m_throttle_pos->setMaximum(100.0);
  m_ui->m_throttle_pos->setSuffix("%");
  m_ui->m_throttle_pos->setNominal(101.0);
  m_ui->m_throttle_pos->setCritical(101.0);

  m_ui->m_lambda_voltage->setMinimum(0.0);
  m_ui->m_lambda_voltage->setMaximum(900.0);
  m_ui->m_lambda_voltage->setSuffix(" mV");
  m_ui->m_lambda_voltage->setNominal(900.0);
  m_ui->m_lambda_voltage->setCritical(950.0);

  m_ui->m_idle_position->setMinimum(0.0);
  m_ui->m_idle_position->setMaximum(100.0);
  m_ui->m_idle_position->setSuffix("%");
  m_ui->m_idle_position->setNominal(101.0);
  m_ui->m_idle_position->setCritical(101.0);

  m_ui->m_battery->setMinimum(12);
  m_ui->m_battery->setMaximum(16);
  m_ui->m_battery->setSuffix(" V");
  m_ui->m_battery->setNominal(13.25);
  m_ui->m_battery->setCritical(14.5);

  m_ui->m_ignition_advance->setMinimum(0);
  m_ui->m_ignition_advance->setMaximum(40);
  m_ui->m_ignition_advance->setSuffix("°");
  m_ui->m_ignition_advance->setNominal(45);
  m_ui->m_ignition_advance->setCritical(45);

  m_ui->m_short_term_correction->setMinimum(-20);
  m_ui->m_short_term_correction->setMaximum(20);
  m_ui->m_short_term_correction->setSuffix("%");
  m_ui->m_short_term_correction->setNominal(20);
  m_ui->m_short_term_correction->setCritical(20);

}

/**
 * Attempts to open the serial device connected to the ECU,
 * and starts updating the display with data if successful.
 */
void MainWindow::onConnectClicked()
{
  const QString origin=m_ui->m_connectButton->property("connectionRequestOrigin").toString();
  if (m_closing || m_interactive2JPending || !m_reconnectPolicy.startManual())
    return;
  m_mems->arm2JRamRecovery();
  m_mems->setDirectMems2J(origin==QStringLiteral("test2j_demarrer"));
  startConnectionAttempt(origin.isEmpty()?QStringLiteral("barre_superieure"):origin);
}

void MainWindow::update2JAcquisitionNeeds(bool recordingOverride)
{
  if(!m_mems||!m_logger||!m_ui->Tab_main)return;
  auto *page=m_ui->Tab_main->currentWidget();
  const auto contains=[&](const char *name){
      auto *target=findChild<QWidget*>(QString::fromLatin1(name));
      return page&&target&&(page==target||page->isAncestorOf(target));
  };
  using namespace Mems2JAcquisition;
  auto *analysis=findChild<AnalysisTab*>();
  const bool fileAnalysis=page&&analysis&&(page==analysis||page->isAncestorOf(analysis))&&analysis->fileSourceSelected();
  // These pages consume documentation, port status or their own explicit
  // transactions, not the motor ECU's complete live measurement stream.
  const bool passive=contains("database_tab")||contains("usb_cable_diagnostic_tab")||
      contains("other_ecus_tab")||contains("ecu_rosco_tab")||contains("ECU")||contains("connection_tests_tab");
   auto *connectionSections=findChild<QTabWidget*>(QStringLiteral("connection_tests_tab"));
   const bool connection2J=contains("connection_tests_tab")&&connectionSections&&connectionSections->currentWidget()&&
       connectionSections->currentWidget()->objectName()==QStringLiteral("mems2j_test_tab");
  auto *sections=findChild<QTabWidget*>(QStringLiteral("workshopSections"));
  const bool repairPage=contains("ecu_rosco_tab")&&sections&&sections->currentIndex()==0;
  const bool workshop=repairPage||(page&&m_diagnosticPanel&&(page==m_diagnosticPanel||page->isAncestorOf(m_diagnosticPanel)));
  const int scope=workshop?Workshop:contains("overview_tab")?Overview:contains("injection_tab")?Injection:
      contains("emission_tab")?Settings:contains("errors")?Errors:contains("actuators")?Actuators:
      fileAnalysis?AnalysisFile:connection2J?ConnectionTest:passive?PassivePage:Full;
  m_mems->set2JAcquisitionScope(scope,recordingOverride||m_logger->recordingRequested());
}

void MainWindow::startConnectionAttempt(const QString &origin)
{
  update2JAcquisitionNeeds();
  clearOfflineEcuPresentation();
  m_activeSerialPort.clear();
  m_rawEcuIdText.clear();
  m_rawEcuId.clear();
  m_recordingEcuIdentity.clear();
  setProperty("session2JFirmware",QVariant());
  if(auto *label=findChild<QLabel*>(QStringLiteral("statusFirmware")))
    label->setText(I18n::text(7916).arg(QStringLiteral("--")));
  if(EcuCommunicationLog::beginAttempt(origin==QStringLiteral("reconnexion_automatique"))){
    if(auto *test=dynamic_cast<Mems19TestTab*>(findChild<QWidget*>(QStringLiteral("mems19_test_tab"))))test->attachSessionDirectory();
  }else{
    QMessageBox::warning(this,I18n::text(7054),I18n::text(7055).arg(EcuCommunicationLog::rootDirectory()),QMessageBox::Ok);
  }
  const auto *tabs=findChild<QTabWidget*>(QStringLiteral("Tab_main"));
  const auto *page=tabs?tabs->currentWidget():nullptr;
  EcuCommunicationLog::note(QStringLiteral("CONNEXION_ORIGINE=%1 ONGLET=%2 INDEX=%3")
      .arg(origin,page?page->objectName():QStringLiteral("inconnu"))
      .arg(tabs?tabs->currentIndex():-1));
  if(m_legacyResume.active()&&origin==QStringLiteral("reconnexion_automatique"))
    EcuCommunicationLog::note(QStringLiteral("ROSCO_ACQUISITION_RESUME TOKEN=%1 ATTEMPT=%2 SOURCE=%3")
        .arg(m_legacyResumeToken).arg(m_reconnectPolicy.attempts())
        .arg(QFileInfo(m_legacyResumeDirectory).fileName()));
  m_mems->prepareConnectionRequest();
  setProperty("ecuConnectInProgress", true);
  m_ui->m_connectButton->setEnabled(false);
  m_ui->m_disconnectButton->setEnabled(true);
  refreshConnectionHeader();

  // If the worker thread hasn't been created yet, do that now.
  if (m_memsThread == 0)
  {
    m_memsThread = new QThread(this);
    m_mems->moveToThread(m_memsThread);
    connect(m_memsThread, SIGNAL(started()), m_mems, SLOT(onParentThreadStarted()));
  }

  // If the worker thread is alreay running, ask it to start polling the ECU.
  // Otherwise, start the worker thread, but don't ask it to begin polling
  // yet; it'll signal us when it's ready.
  if (m_memsThread->isRunning())
  {
    emit requestToStartPolling();
  }
  else
  {
    m_memsThread->start();
  }
}

void MainWindow::onInterfaceThreadReady()
{
  if (!m_closing && (m_reconnectPolicy.starting() || m_reconnectPolicy.cancelling()))
    emit requestToStartPolling();
}

void MainWindow::onEcuIdReceived(QByteArray id)
{
  if(id.size()!=4)return;
  m_rawEcuId=id;
  m_rawEcuIdText = I18n::text(2982023).arg(QString::fromLatin1(id.toHex(' ').toUpper()));
  m_recordingEcuIdentity = m_rawEcuIdText;
  m_ui->m_ecuIdLabel->setText(m_rawEcuIdText);
  if(m_logger)m_logger->EcuIdTransmitted(m_recordingEcuIdentity);
  // Log the family only after the transport has confirmed it in onConnect().
  if (m_diagnosticPanel)
    m_diagnosticPanel->setEcuId(id);
}

/**
 * Sets a flag in the worker thread that tells it to disconnect from the
 * serial device.
 */
void MainWindow::onDisconnectClicked()
{
  finishLegacyResume(QStringLiteral("CANCELLED"));
  m_reconnectTimer->stop();
  const bool awaitWorker=m_reconnectPolicy.cancel();
  updateGaugeTestAvailability(this,false,nullptr);
  update2JActuatorControls(this,false,false);
  updateAdditionalErrors(this,false,nullptr);
  for(const char *name:{"injectorTestReply","coilTestReply"})if(auto *label=findChild<QLabel*>(QString::fromLatin1(name))){label->clear();label->setToolTip(QString());}
  if(m_diagnosticPanel)m_diagnosticPanel->invalidateCoolantTest();
  IaMemsService::instance()->clearNaDiagnostic(true);
  m_ui->m_disconnectButton->setEnabled(false);
  m_ui->m_commsGoodLed->setChecked(false);
  m_ui->m_commsBadLed->setChecked(true);
  m_ui->m_connectButton->setEnabled(!awaitWorker);
  setProperty("ecuConnectInProgress", awaitWorker);
  if(awaitWorker)m_mems->disconnectFromECU();
  setActuatorTestsEnabled(false);
  setAdjustmentsEnabled(false);
  setActuatorsOffEnabled(false);
  m_ui->m_clearFaultsButton->setEnabled(false);
  m_ui->m_saveAdjustmentsButton->setEnabled(false);
  m_ui->m_resetAdjustmentsButton->setEnabled(false);
  m_ui->m_resetECUButton->setEnabled(false);
  refreshConnectionHeader();
  refreshOfflineEcuPresentation();
}

/**
 * Closes the main window and terminates the application.
 */
void MainWindow::onExitSelected()
{
  this->close();
}

/**
 * Converts temperature in Fahrenheit degrees to the desired units.
 * @param tempF Temperature in Fahrenheit degrees
 * @return Temperature in the desired units
 */
int MainWindow::convertTemperature(int tempF)
{
  double temp = tempF;

  switch (m_options->getTemperatureUnits())
  {
  case Celsius:
    temp = Mems219::temperatureC(tempF);
    break;
  case Fahrenheit:
	temp = Mems219::celsiusToFahrenheit(Mems219::temperatureC(tempF));
    break;
  }

  return (int)temp;
}

/**
 * Converts lambda entry depending on the scale selected
 */
/* int MainWindow::convertLambda(int scaleMems)
{
  double scale = scaleMems;

  switch (m_options->getLambdaScale())
  {
  case _4mV_steps:
    scale = (scale * 4);
    break;
  case _5mV_steps:
	scale = (scale * 5);
    break;
  }

  return (int)scale;
} */

void MainWindow::setActuatorTestsEnabled(bool enabled)
{
  if(!enabled)finishIacMoveUi();
  m_ui->m_testACRelayButton->setEnabled(enabled);
  m_ui->m_onACRelayButton->setEnabled(enabled);
  m_ui->m_testFuelInjectorButton->setEnabled(enabled);
  m_ui->m_testFuelPumpRelayButton->setEnabled(enabled);
  m_ui->m_testFuelPumpOnButton->setEnabled(enabled);
  m_ui->m_moveIACButton->setEnabled(enabled&&!m_iacMovePending);
  m_ui->m_testIgnitionCoilButton->setEnabled(enabled);
  m_ui->m_testPTCRelayButton->setEnabled(enabled);
  m_ui->m_onPTCRelayButton->setEnabled(enabled);
  m_ui->m_O2Heater_OnButton->setEnabled(enabled);
  m_ui->m_O2Heater_TestButton->setEnabled(enabled);
  m_ui->m_Purge_Valve_OnButton->setEnabled(enabled);
  m_ui->m_Purge_Valve_TestButton->setEnabled(enabled);
  m_ui->m_Boost_Valve_TestButton->setEnabled(enabled);
  m_ui->m_Boost_Valve_OnButton->setEnabled(enabled);
  m_ui->m_Fan1_TestButton->setEnabled(enabled);
  m_ui->m_Fan2_TestButton->setEnabled(enabled);
  m_ui->m_Fan3_TestButton->setEnabled(enabled);
  m_ui->m_Fan1_OnButton->setEnabled(enabled);
  m_ui->m_Fan2_OnButton->setEnabled(enabled);
  m_ui->m_Fan3_OnButton->setEnabled(enabled);
  m_ui->m_IACMinusButton->setEnabled(enabled);
  m_ui->m_IACPlusButton->setEnabled(enabled);
  m_ui->m_AllActuatorsOffButton->setEnabled(enabled);
  m_ui->m_moveIACButton->setEnabled(enabled&&!m_iacMovePending);
  // Reset/save operations use the adjustment session, not the actuator
  // test eligibility byte (which can vary with live measurements).
  m_actuatorTestsEnabled = enabled;
}

void MainWindow::setActuatorsOffEnabled(bool enabled)
{
  m_ui->m_testFuelPumpOffButton->setEnabled(enabled);
  m_ui->m_offACRelayButton->setEnabled(enabled);
  m_ui->m_offPTCRelayButton->setEnabled(enabled);
  m_ui->m_O2Heater_OffButton->setEnabled(enabled);
  m_ui->m_Purge_Valve_OffButton->setEnabled(enabled); 
  m_ui->m_Boost_Valve_OffButton->setEnabled(enabled);
  m_ui->m_Fan1_OffButton->setEnabled(enabled);
  m_ui->m_Fan2_OffButton->setEnabled(enabled);
  m_ui->m_Fan3_OffButton->setEnabled(enabled);
  m_actuatorsOffEnabled = enabled;
}

void MainWindow::setAdjustmentsEnabled(bool enabled)
{
  m_ui->m_fuel_trim_plusButton->setEnabled(enabled);
  m_ui->m_fuel_trim_minusButton->setEnabled(enabled);
  m_ui->m_idle_decay_plusButton->setEnabled(enabled);
  m_ui->m_idle_decay_minusButton->setEnabled(enabled);
  m_ui->m_idle_speed_plusButton->setEnabled(enabled);
  m_ui->m_idle_speed_minusButton->setEnabled(enabled);
  m_ui->m_ignition_advance_minusButton->setEnabled(enabled);
  m_ui->m_ignition_advance_plusButton->setEnabled(enabled);
  m_ui->m_clearFaultsButton->setEnabled(enabled);
  m_ui->m_clearRecordedAnomalies->setEnabled(enabled);
  m_adjustmentsEnabled = enabled;
}


static void setPartialLamp(QLedIndicator *led,MemsPartial::Lamp state);
static void updateSettingsStateIndicators(QWidget *window,MemsPartial::Lamp iacMinimum=MemsPartial::Lamp::Unknown,
                                         MemsPartial::Lamp lambdaValid=MemsPartial::Lamp::Unknown,
                                         MemsPartial::Lamp idle=MemsPartial::Lamp::Unknown,
                                         MemsPartial::Lamp closedLoop=MemsPartial::Lamp::Unknown)
{
  if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("idleswitch_led")))setPartialLamp(led,idle);
  if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("closedloop_led")))setPartialLamp(led,closedLoop);
  if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("settingsIacMinimumLed")))setPartialLamp(led,iacMinimum);
  if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("settingsLambdaValidLed")))setPartialLamp(led,lambdaValid);
}

/**
 * Updates the gauges and indicators with the latest data available from
 * the ECU.
 */
static void setPartialLamp(QLedIndicator *led,MemsPartial::Lamp state)
{
  led->setProperty("session261Unavailable",state==MemsPartial::Lamp::Unknown);
  led->setChecked(state==MemsPartial::Lamp::On);
  led->update();
}
static void restorePartialLamps(QWidget *window)
{
  for(auto *led:window->findChildren<QLedIndicator*>()){
    if(!led->property("session261Unavailable").toBool())continue;
    led->setProperty("session261Unavailable",false);
    led->update();
  }
}

// Every displayed raw row must have a calculated/status cell, even when
// a firmware-specific interpretation is not established.
static void completeRawCalculatedRows(QGridLayout *grid,QHash<QLabel*,QLabel*> &extras,
                                      bool noFrame=false,Mems16Na::Frame frame={nullptr,0})
{
  for(int row=1;row<grid->rowCount();++row){
    auto *rawItem=grid->itemAtPosition(row,2);
    auto *raw=rawItem?qobject_cast<QLabel*>(rawItem->widget()):nullptr;
    if(!raw)continue;
    auto *resultItem=grid->itemAtPosition(row,3);
    auto *result=resultItem?qobject_cast<QLabel*>(resultItem->widget()):nullptr;
    if(!result){
      result=new QLabel(raw->parentWidget());
      result->setObjectName(raw->objectName()+QStringLiteral("_naCalculated"));
      result->setFont(raw->font());
      result->setStyleSheet(raw->styleSheet());
      result->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
      grid->addWidget(result,row,3);
      extras.insert(raw,result);
    }
    auto *descriptionItem=grid->itemAtPosition(row,1);
    auto *description=descriptionItem?qobject_cast<QLabel*>(descriptionItem->widget()):nullptr;
    if(description&&description->toolTip().isEmpty()){
      const QString help=description->property("sessionRawReferenceHelp").toString();
      if(!help.isEmpty())description->setToolTip(help);
    }
    QString received=raw->text().trimmed();
    const QString name=raw->objectName();
    bool validOffset=false;
    const unsigned offset=name.right(2).toUInt(&validOffset,16);
    const bool combined7d=name==QStringLiteral("m_7D_15");
    const unsigned start=combined7d?20u:offset;
    const bool wide=combined7d||name==QStringLiteral("m_80_01")||
        name==QStringLiteral("m_80_13")||name==QStringLiteral("m_80_17");
    const bool haveFrame=frame.bytes&&frame.size>0;
    const bool frameMissing=haveFrame&&validOffset&&
        (!Mems217::present(frame,start)||(wide&&!Mems217::present(frame,start+1)));
    // Raw transport bytes, including zero, are independent of firmware
    // recognition and of the availability of a physical conversion.
    if(!noFrame&&haveFrame&&validOffset&&!frameMissing){
      const unsigned value=wide?unsigned(frame.bytes[start])*256u+frame.bytes[start+1]:frame.bytes[start];
      received=QString::number(value);
    }
    const bool absent=noFrame||frameMissing||received.isEmpty()||received.startsWith(QStringLiteral("--"));
    const QString value=result->text().trimmed();
    raw->setText(absent?QStringLiteral("--"):received);
    result->setToolTip(absent?QString():value);
    result->setText(absent?QStringLiteral("--"):
      haveFrame&&validOffset?Mems16Na::receivedResult(received,value):Mems16Na::measurementCellText(value));
    result->show();
  }
}

// Colour the already decoded fault groups on the two data pages only.
static void updateOrdinaryFaultText(QWidget *rawPage,SummaryTab *summary,
                                   const Mems16Na::SessionEvidence &evidence,const mems_data *received)
{
  const char *names[]={"m_80_0D","m_80_0E","m_7D_05","m_7D_0E","m_7D_11","m_7D_16","m_7D_10"};
  unsigned groups=0;bool aggregate=false;
  QStringList ids;
  for(unsigned i=0;i<7;++i){
    const auto d=Mems16Na::receivedDtc(evidence,static_cast<Mems16Na::Group>(i),received);
    if(!d.faultBits)continue;
    groups|=1u<<i;ids.append(QString::fromLatin1(names[i]));
    if((i==0&&(d.faultBits&3))||(i==1&&(d.faultBits&0x82)))aggregate=true;
  }
  setRawFaultText(rawPage,ids);
  if(summary)summary->setOrdinaryFaultText(groups,aggregate);
}

// Apply the same passive decode to complete and short frames, without
// changing table geometry, descriptions or received bytes. Only real fields
// are considered. The optional constant metadata never authorizes decoding.
static void applyOrdinaryCalculatedRows(QGridLayout *first,QGridLayout *second,
                                        const Mems16Na::SessionEvidence &s,const mems_data *data)
{
  using namespace Mems16Na;
  const auto a=s.frame80(),b=s.frame7d();
  const auto m=Mems220::decode(s,data);
  const auto field=[&](QGridLayout *grid,const char *id,const QString &value){
    for(int row=1;row<grid->rowCount();++row){
      auto *ri=grid->itemAtPosition(row,2),*ci=grid->itemAtPosition(row,3);
      auto *raw=ri?qobject_cast<QLabel*>(ri->widget()):nullptr;
      auto *calc=ci?qobject_cast<QLabel*>(ci->widget()):nullptr;
      if(raw&&calc&&raw->objectName()==QString::fromLatin1(id)&&raw->text()!=QStringLiteral("--")){
        calc->setText(value);calc->setToolTip(value);break;
      }
    }
  };
  const auto numericField=[&](QGridLayout *grid,const char *id,const Value &v,const QString &value){
    if(v.availability==Availability::Available||v.availability==Availability::NotUsed)field(grid,id,value);
  };
  // DTC0/1 use the known common bit interpretation even without a D1 name.
  const auto dtc0=receivedDtc(s,Group::Dtc0,data),dtc1=receivedDtc(s,Group::Dtc1,data);
  const auto *reading=s.readingProfile().documented;
  if(dtc0.availability!=Availability::Missing)field(second,"m_80_0D",dtcText(reading,Group::Dtc0,dtc0));
  if(dtc1.availability!=Availability::Missing)field(second,"m_80_0E",dtcText(reading,Group::Dtc1,dtc1));
  const char *dtcNames[]={"m_7D_05","m_7D_0E","m_7D_11","m_7D_16","m_7D_10"};
  for(int g=2;g<=6;++g){
    const auto d=receivedDtc(s,static_cast<Group>(g),data);
    if(d.availability==Availability::Missing)continue;
    const QString value=reading?dtcText(reading,static_cast<Group>(g),d):
        g==2?MemsExtendedDtc::diagnosticDtc2Text(&s,d.raw):MemsExtendedDtc::text(&s,g,d.raw);
    field(first,dtcNames[g-2],receivedResult(QString::number(d.raw),value));
  }
  if(!reading||s.incompleteReceipt()){
    numericField(second,"m_80_10",m.hotPosition,steps(m.hotPosition));
    numericField(second,"m_80_11",m.learnVoltage,Mems220::voltage(m));
    if(!reading){
      numericField(second,"m_80_0B",m.dn,Mems220::pnState(s,m.dn));
      numericField(second,"m_80_0C",m.ac,Mems220::acState(s,m.ac));
    }

    numericField(first,"m_7D_13",m.idleCorrection,numeric(m.idleCorrection,0,QStringLiteral(" RPM")));
    numericField(first,"m_7D_15",m.idleError,Mems220::idleError(m));
    numericField(first,"m_7D_1F",m.learnCount,Mems220::count(m));
    const char *hi[]={"m_7D_17","m_7D_19","m_7D_1B","m_7D_1D"};
    const char *lo[]={"m_7D_18","m_7D_1A","m_7D_1C","m_7D_1E"};
    for(unsigned i=0;i<4;++i){
      numericField(first,hi[i],m.references[i],Mems220::reference(m,i));
      numericField(first,lo[i],m.references[i],Mems220::reference(m,i));
    }
  }
  if(Mems217::present(b,11))field(first,"m_7D_0B",MemsCorrection::detail(Mems219::correctionReading(s,false),false));
  if(Mems217::present(b,12))field(first,"m_7D_0C",MemsCorrection::detail(Mems219::correctionReading(s,true),true));
  const auto decoded=receivedMeasurements(s,data);
  const auto helpField=[&](QGridLayout *grid,const char *id,int key){
    for(int row=1;row<grid->rowCount();++row){
      auto *rawItem=grid->itemAtPosition(row,2),*nameItem=grid->itemAtPosition(row,1);
      auto *raw=rawItem?qobject_cast<QLabel*>(rawItem->widget()):nullptr;
      auto *name=nameItem?qobject_cast<QLabel*>(nameItem->widget()):nullptr;
      if(raw&&name&&raw->objectName()==QString::fromLatin1(id)){name->setToolTip(I18n::text(key));break;}
    }
  };
  if(Mems217::ordinary19(s)){
    // The offline documentation titles must not overwrite live input meaning.
    for(int row=1;row<second->rowCount();++row){
      auto *ri=second->itemAtPosition(row,2),*ni=second->itemAtPosition(row,1);
      auto *raw=ri?qobject_cast<QLabel*>(ri->widget()):nullptr;
      auto *name=ni?qobject_cast<QLabel*>(ni->widget()):nullptr;
      if(!raw||!name)continue;
      if(raw->objectName()==QStringLiteral("m_80_0B"))name->setText(I18n::text(Mems220::pnTitle(s)));
      if(raw->objectName()==QStringLiteral("m_80_0C"))name->setText(I18n::text(Mems220::acTitle(s)));
    }
    helpField(second,"m_80_0F",2972314);helpField(first,"m_7D_12",2972315);
    if(Mems220::pnAcKnown(s)){
      helpField(second,"m_80_0B",2972316);helpField(second,"m_80_0C",2972316);
    }
    if(decoded.idleAmplitude.availability!=Availability::Missing)
      field(second,"m_80_0F",Mems220::idleAmplitudeText(decoded.idleAmplitude));
  }
  const auto adjustment=Mems219::ordinaryIgnitionAdjustment(s,data);
  if(Mems217::ordinary19(s)&&adjustment.availability!=Availability::Missing)
    field(first,"m_7D_12",Mems220::ignitionAdjustmentText(adjustment));
  if(Mems217::ordinary19(s)||s.identifiedProfile()){
    if(m.ignition80.availability!=Availability::Missing)
      field(second,"m_80_1B",Mems220::ignitionOffState(m.ignition80));
    if(m.ignition7d.availability!=Availability::Missing)
      field(first,"m_7D_01",Mems220::ignitionOnState(m.ignition7d));
  }
  for(int row=1;row<first->rowCount();++row){
    auto *ri=first->itemAtPosition(row,2),*ni=first->itemAtPosition(row,1);
    auto *raw=ri?qobject_cast<QLabel*>(ri->widget()):nullptr;
    auto *name=ni?qobject_cast<QLabel*>(ni->widget()):nullptr;
    if(raw&&name&&raw->objectName()==QStringLiteral("m_7D_20")){
      name->setText(Mems220::fanTitle(s));
      name->setToolTip(I18n::text(2972318));break;
    }
  }
  if(Mems217::present(b,32))
    field(first,"m_7D_20",Mems220::inputState(m.fanRequest));
  // 80/13-14 is an unsigned magnitude in RPM, already displayed as such;
  // 7D/14-15 is the separate signed measurement. Do not copy its sign.
  const auto offset=Mems219::ignitionOffsetMagnitude(s,data);
  if(offset.availability==Availability::Available)
    field(second,"m_80_15",Mems220::ignitionOffsetText(offset));
  const auto unused80x1a=Mems219::ordinary80x1A(s,data);
  if(unused80x1a.availability==Availability::NotUsed)
    field(second,"m_80_1A",statusText(unused80x1a));
  numericField(first,"m_7D_0A",decoded.closedLoop,state(decoded.closedLoop,7025,7026));
  numericField(first,"m_7D_0F",decoded.idleBase,steps(decoded.idleBase));
  numericField(first,"m_7D_02",decoded.throttleAngle,numeric(decoded.throttleAngle,1,QStringLiteral(" °")));
  // Fill the existing calculated cells for each independently received
  // measurement. The shorter packet does not change the decoder's units.
  if(s.incompleteReceipt()){
    const auto common=ordinaryCommonMeasurements(s);
    numericField(second,"m_80_04",decoded.ambient,numeric(decoded.ambient,0,QStringLiteral(" °C")));
    numericField(second,"m_80_06",decoded.fuel,numeric(decoded.fuel,0,QStringLiteral(" °C")));
    numericField(second,"m_80_09",decoded.throttleVoltage,numeric(decoded.throttleVoltage,2,QStringLiteral(" V")));
    numericField(second,"m_80_0A",common.idleContact,state(common.idleContact,7037,7036));
    numericField(second,"m_80_13",common.idleDeviation,numeric(common.idleDeviation,0,QStringLiteral(" RPM")));
    numericField(second,"m_80_19",common.crankSignal,state(common.crankSignal,7046,7047));
    numericField(first,"m_7D_01",common.ignitionOn,state(common.ignitionOn,7019,7020));
    numericField(first,"m_7D_04",common.airFuelRatio,numeric(common.airFuelRatio,1,QStringLiteral(" AFR")));
    numericField(first,"m_7D_08",common.lambdaDuty,numeric(common.lambdaDuty,0,QStringLiteral(" %")));
    numericField(first,"m_7D_09",decoded.lambdaFault,state(decoded.lambdaFault,7023,7024));
    numericField(first,"m_7D_0D",common.canisterDuty,numeric(common.canisterDuty,0,QStringLiteral(" %")));
    // Use the same qualified value as the full sample, without suppressing
    // NA data when the legacy structure cannot be populated.
    if(reading){
      numericField(second,"m_80_0F",decoded.idleAmplitude,numeric(decoded.idleAmplitude,0,QStringLiteral(" RPM")));
      numericField(second,"m_80_0C",decoded.ac,state(decoded.ac,29036,29037));
      if(decoded.pn.availability==Availability::Available)
        field(second,"m_80_0B",decoded.pn.calculated?QStringLiteral("P/N"):I18n::text(29035));
    }
    // Historical legacy calculation: both actual input fields are necessary.
    // The independently decoded 1.9/NA signed error always takes priority.
    if(!Mems217::ordinary19(s)&&!reading&&Mems217::present(a,16)&&Mems217::present(b,21))
      field(first,"m_7D_15",QString::number(LegacyHotIdle::corrected(int(word(b,20)),a.bytes[16]))+QStringLiteral(" RPM"));
  }
  const auto constant=[&](QGridLayout *grid,Frame f,unsigned command,unsigned offset,const char *id,unsigned fallback){
    const bool present=Mems217::present(f,offset);
    if((present||(data&&!s.partialPair()))&&(present?f.bytes[offset]:fallback)==255&&
        Mems19FieldFacts::constantFF(s.firmwareName().c_str(),command,offset))
      field(grid,id,I18n::text(29001));
  };
  constant(second,a,0x80,4,"m_80_04",data?data->ambient_temp:0);
  constant(second,a,0x80,6,"m_80_06",data?data->fuel_temp:0);
  constant(first,b,0x7d,3,"m_7D_03",data?data->uk6:0);
  constant(first,b,0x7d,7,"m_7D_07",data?data->lambda_sensor_frequency:0);
  constant(first,b,0x7d,8,"m_7D_08",data?data->lambda_sensor_dutycycle:0);
  constant(first,b,0x7d,16,"m_7D_10",data?data->uk7:0);
}

// Mirror received ordinary rows into both views, with the same conversion
// and reference help. Do not copy padded or missing fields as measurements.
static QVariantMap ordinaryReceivedRows(QGridLayout *first,QGridLayout *second,
                                        Mems16Na::Frame b,Mems16Na::Frame a)
{
  QVariantMap rows;
  for(QGridLayout *grid:{first,second}){
    const auto frame=grid==first?b:a;
    if(!frame.bytes||!frame.size||frame.bytes[0]!=frame.size)continue;
    for(int row=1;row<grid->rowCount();++row){
      auto *rawItem=grid->itemAtPosition(row,2);
      auto *calcItem=grid->itemAtPosition(row,3);
      auto *raw=rawItem?qobject_cast<QLabel*>(rawItem->widget()):nullptr;
      auto *calc=calcItem?qobject_cast<QLabel*>(calcItem->widget()):nullptr;
      if(raw&&calc){
        QStringList pair{raw->text(),calc->text()};
        const auto id=raw->objectName();
        if(id==QStringLiteral("m_80_0F")||id==QStringLiteral("m_7D_12")||
           id==QStringLiteral("m_80_0B")||id==QStringLiteral("m_80_0C")||id==QStringLiteral("m_7D_20")){
          auto *nameItem=grid->itemAtPosition(row,1);
          auto *name=nameItem?qobject_cast<QLabel*>(nameItem->widget()):nullptr;
          if(name){pair<<name->toolTip();if(id==QStringLiteral("m_7D_20")||id==QStringLiteral("m_80_0B")||id==QStringLiteral("m_80_0C"))pair<<name->text();}
        }
        rows.insert(id,pair);
      }
    }
  }
  return rows;
}

// Preserve the last actual protocol's descriptions while disconnected,
// never its measured values. References remain scoped to their source.
static QHash<QLabel*,QStringList> rawLayoutSnapshot(QGridLayout *first,QGridLayout *second)
{
  QHash<QLabel*,QStringList> snapshot;
  for(QGridLayout *grid:{first,second}){
    for(int row=0;row<grid->rowCount();++row){
      for(int col=0;col<(row==0?1:2);++col){
        auto *item=grid->itemAtPosition(row,col);
        auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr;
        if(!label)continue;
        QString help;
        if(col==1&&label->text()!=QStringLiteral("--")){
          help=label->property("sessionRawStaticHelp").toString();
          if(help.isEmpty())help=label->property("sessionRawReferenceHelp").toString();
          if(help.isEmpty())help=label->toolTip();
        }
        snapshot.insert(label,QStringList()<<label->text()<<help);
      }
    }
  }
  return snapshot;
}

// The ordinary 80/7D reference descriptions must not depend on firmware identity.
static void retainOrdinaryReferenceTitles(QGridLayout *first,QGridLayout *second)
{
  for(QGridLayout *grid:{first,second}){
    for(int row=1;row<grid->rowCount();++row){
      auto *item=grid->itemAtPosition(row,1);
      auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr;
      if(!label)continue;
      const QString title=label->property("sessionRawReferenceTitle").toString();
      if(title.isEmpty())continue;
      label->setText(title);
      const QString help=label->property("sessionRawReferenceHelp").toString();
      if(!help.isEmpty())label->setToolTip(help);
    }
  }
}

void MainWindow::onDataReady()
{
  // Preserve the existing callable slot for a synchronous refresh.
  // The worker's asynchronous acquisitions use the immutable signal above.
  if(m_closing || !m_reconnectPolicy.connected() || !m_mems->isConnected())return;
  const auto family=m_mems->ecuFamily();
  if(family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3){
    QStringList faults;
    const auto values=m_mems->mems2jValues(&faults);
    displayDiagnosticReceipt(family,Mems16Na::SessionEvidence{},nullptr,values,faults);
  }else if(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19){
    Mems16Na::SessionEvidence evidence;
    const auto *received=m_mems->getData(&evidence);
    displayDiagnosticReceipt(family,evidence,received);
  }
}

// Shared renderer of the actual pages. Only display metadata is supplied
// offline; the receipt handler, logger, IA and worker are not invoked.
void MainWindow::refreshOfflineEcuPresentation()
{
    if(m_closing||!m_options||!m_reconnectPolicy.idle()||m_mems->isConnected())return;
    showOfflineEcuPresentation(m_options->defaultEcu());
}

void MainWindow::clearOfflineEcuPresentation()
{
    if(m_offlineEcu.isEmpty())return;
    const bool structured=m_offlineEcu==QStringLiteral("2J")||m_offlineEcu==QStringLiteral("3");
    m_offlineEcu.clear();
    setProperty("offlineEcuPresentation",QVariant());
    for(auto it=m_offlineVisibility.cbegin();it!=m_offlineVisibility.cend();++it)it.key()->setVisible(it.value());
    m_offlineVisibility.clear();
    update2JActuatorControls(this,false,false);
    restoreNaPages();
    m_ui->raw->setProperty("sessionRawOfflineSnapshot",false);
    m_ui->raw->setProperty("sessionRawHasLayout",false);
    if(structured){
        if(property("session2JAdjustmentLabels").toBool()){
            m_ui->emi_shorttermftrim->setText(property("session2JFuelLabelText").toString());
            m_ui->emi_shorttermftrim->setToolTip(property("session2JFuelLabelTip").toString());
            m_ui->m_long_trim_label->setText(property("session2JLongTrimLabel").toString());
            setProperty("session2JAdjustmentLabels",false);
        }
        auto *bar=m_ui->m_idleBypassPosBar_2;
        if(bar->property("session2JPosition").toBool()){
            bar->setRange(bar->property("session2JPositionMin").toInt(),bar->property("session2JPositionMax").toInt());
            bar->setFormat(bar->property("session2JPositionFormat").toString());
            bar->setProperty("session2JPosition",false);
        }
        for(auto it=m_offlineGaugeProperties.cbegin();it!=m_offlineGaugeProperties.cend();++it)
            for(auto p=it.value().cbegin();p!=it.value().cend();++p)
                it.key()->setProperty(p.key().toLatin1().constData(),p.value());
        m_offlineGaugeProperties.clear();
        restorePartialLamps(this);
        updateAdditionalErrors(this,false,nullptr);
        setDefaultFaultLabels();
    }
    showNaPages(Mems16Na::SessionEvidence(),true);
    if(m_summaryTab)m_summaryTab->showNaDocumentation(false);
    if(m_diagnosticPanel)m_diagnosticPanel->endNaSession();
    emit offlineEcuPresentationChanged(QString());
}

bool MainWindow::showOfflineEcuPresentation(const QString &selection)
{
    if(m_closing||!m_reconnectPolicy.idle()||m_mems->isConnected())return false;
    if(!QStringList{QStringLiteral("1.3"),QStringLiteral("1.6"),QStringLiteral("1.9"),QStringLiteral("2J"),QStringLiteral("3")}.contains(selection))return false;
    if(m_offlineEcu==selection)return true;
    clearOfflineEcuPresentation();
    m_offlineEcu=selection;
    setProperty("offlineEcuPresentation",selection);
    const bool is2J=selection==QStringLiteral("2J");
    const bool is3=selection==QStringLiteral("3");
    const QString family=QStringLiteral("MEMS ")+selection;
    const auto hide=[&](QWidget *widget){
        if(!widget)return;
        if(!m_offlineVisibility.contains(widget))m_offlineVisibility.insert(widget,!widget->isHidden());
        widget->hide();
    };
    const auto hideNamed=[&](const char *name){hide(findChild<QWidget*>(QString::fromLatin1(name)));};
    // No worker request or session state is synthesized.
    restoreNaPages();
    m_ui->raw->setProperty("sessionRawOfflineSnapshot",false);
    m_ui->raw->setProperty("sessionRawHasLayout",false);
    if(is2J||is3){
        for(const char *name:{"m_short_term_correction","e_short_term_fuel_trim","e_idle_error",
            "e_ignition_advance","e_lambda","m_revCounter_exhaust","m_revCounter","m_mapGauge",
            "m_battery","m_lambda_voltage","m_throttle_pos","m_idle_position","m_ignition_advance",
            "m_injector_time","m_waterTempGauge","m_airTempGauge"}){
            if(auto *g=findChild<QObject*>(QString::fromLatin1(name))){
                QVariantMap properties;
                for(const char *p:{"session220Unavailable","sessionCorrectionHistorical","sessionCorrectionValue",
                    "session219Unit","sessionGaugeTitle","sessionGaugeMin","sessionGaugeMax",
                    "session217LambdaUnavailable","session217LambdaCorrection","session2JDwell","session2JIacDisplay"})
                    properties.insert(QString::fromLatin1(p),g->property(p));
                m_offlineGaugeProperties.insert(g,properties);
            }
        }
        renderStructuredPresentation(is2J?MemsEcuFamily::Mems2J:MemsEcuFamily::Mems3,{}, {},QDateTime::currentMSecsSinceEpoch(),true);
        const QVariantMap absent;
        updateErrorStructuredFaults(this,family,{},false,false,&absent,true);
        // Only existing display widgets are affected. Restore them before
        // detection, including on an ECU of a different generation.
        if(is3){
            hideNamed("actuatorListCard");
            for(const char *name:{"actuatorRevCounterTestCard","actuatorGaugeTestCard",
                "m_IACMinusButton","m_IACPlusButton","m_moveIACButton"})
                hideNamed(name);
            if(auto *section=findChild<QWidget*>(QStringLiteral("actuatorStepperControls")))
                for(auto *slider:section->findChildren<QSlider*>())hide(slider);
        }
        // The 2J Settings page must retain its complete existing layout
        // offline. Visibility is independent of permission to send commands.
        // Only MEMS 3 keeps the existing unsupported-settings exclusions.
        if(is3){
            for(const char *name:{"m_saveAdjustmentsButton","m_resetAdjustmentsButton","m_fuel_trim_plusButton","m_fuel_trim_minusButton",
                "m_idle_decay_plusButton","m_idle_decay_minusButton","m_idle_speed_plusButton","m_idle_speed_minusButton",
                "m_ignition_advance_plusButton","m_ignition_advance_minusButton","emi_idledecay","e_IdleDecay_lcd",
                "lineEdit_3"})
                hideNamed(name);
        }else{
            for(auto *button:{m_ui->m_saveAdjustmentsButton,m_ui->m_resetAdjustmentsButton,m_ui->m_resetECUButton,
                m_ui->m_fuel_trim_plusButton,m_ui->m_fuel_trim_minusButton,
                m_ui->m_idle_decay_plusButton,m_ui->m_idle_decay_minusButton,
                m_ui->m_idle_speed_plusButton,m_ui->m_idle_speed_minusButton,
                m_ui->m_ignition_advance_plusButton,m_ui->m_ignition_advance_minusButton}){
                if(!m_offlineVisibility.contains(button))m_offlineVisibility.insert(button,!button->isHidden());
                button->show();
                button->setEnabled(false);
            }
            for(QWidget *widget:{static_cast<QWidget*>(m_ui->emi_idledecay),static_cast<QWidget*>(m_ui->e_IdleDecay_lcd)}){
                if(!m_offlineVisibility.contains(widget))m_offlineVisibility.insert(widget,!widget->isHidden());
                widget->show();
            }
        }
        if(auto *page=findChild<QWidget*>(QStringLiteral("ecu_rosco_tab")))
            for(auto *box:page->findChildren<QGroupBox*>())hide(box);
        if(is3){
            for(const char *name:{"actuatorIacCard","settingsAdjust","settingsStates","darkTuneGaugeIdle",
                "darkTuneGaugeIgnition","layoutWidget_3","errorsCompactSignals","errorsDtcGroups","errorsReceivedDetails"})
                hideNamed(name);
            for(const char *source:{"m_battery","m_idle_position","m_ignition_advance","m_injector_time"})
                hideNamed(qPrintable(QStringLiteral("overviewGauge_")+QString::fromLatin1(source)));
            for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2})
                for(int row=1;row<grid->rowCount();++row){
                    auto *item=grid->itemAtPosition(row,1);
                    auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr;
                    if(label&&label->text()==QStringLiteral("--"))
                        for(int col=0;col<4;++col)if(auto *cell=grid->itemAtPosition(row,col))hide(cell->widget());
                }
        }
    }else{
        // Ordinary families share the existing reference layout. No
        // firmware or received frame is created to select the descriptions.
        showNaPages(Mems16Na::SessionEvidence(),true);
        if(m_summaryTab)m_summaryTab->showOrdinaryFamilyDocumentation(selection);
        if(selection==QStringLiteral("1.3")){
            rememberNaLabel(m_ui->label_0x03);
            m_ui->label_0x03->setText(I18n::text(2972312));
            m_ui->label_0x03->setToolTip(I18n::text(2972313));
        }else if(selection==QStringLiteral("1.9")){
            rememberNaLabel(m_ui->label_0x01);
            m_ui->label_0x01->setText(I18n::text(2972303));
            m_ui->label_0x01->setToolTip(I18n::text(2972307));
        }
    }
    update2JActuatorControls(this,is2J,false);
    if(m_diagnosticPanel)m_diagnosticPanel->showOfflinePresentation(family);
    setProperty("session221DisplayConnected",false);
    emit offlineEcuPresentationChanged(selection);
    return true;
}

void MainWindow::renderStructuredPresentation(MemsEcuFamily sampleFamily,const QVariantMap &values,
                                               const QStringList &faults,qint64 now,bool offline)
{
    const QString family=sampleFamily==MemsEcuFamily::Mems3?QStringLiteral("MEMS 3"):QStringLiteral("MEMS 2J");
    const auto current=[&](const QString &key){
        return sampleFamily==MemsEcuFamily::Mems2J?MemsStructuredSample::currentDataRow2J(values,key,now):
            MemsStructuredSample::fieldCurrentForReport(values,key,now);
    };
    const bool is2J=sampleFamily==MemsEcuFamily::Mems2J;
    const auto available=[&](const QString &key){return MemsStructuredSample::fieldAvailableForDisplay(values,key,now);};
    const auto numericAvailable=[&](const QString &key){
        double number=0;
        return is2J?MemsStructuredSample::numeric2J(values,key,now,&number):available(key);
    };
    const auto structuredLamp=[&](const char *name){
        const QString key=QString::fromLatin1(name);
        return available(key)?(values.value(key).toBool()?MemsPartial::Lamp::On:MemsPartial::Lamp::Off):MemsPartial::Lamp::Unknown;
    };
    using Lamp=MemsPartial::Lamp;
    setProperty("session2JLiveGauge",is2J&&!offline);
    const auto backupReceipt=[&](const QString &key)->qint64{
        if(!is2J||offline||!MemsStructuredSample::currentComplementaryDiagnostic2J(values,key,now)||
           !values.value(key).toBool())return 0;
        // During full recording, the validated RAM status spans the complete rotation.
        if(m_mems&&m_mems->acquisitionNeeds2J()==Mems2JAcquisition::Full)return now;
        return MemsStructuredSample::receivedAt(values,key);
    };
    m_ui->m_mapGauge->setProperty("session2JBackupAt",backupReceipt(QStringLiteral("map_backup_active")));
    m_ui->m_airTempGauge->setProperty("session2JBackupAt",backupReceipt(QStringLiteral("intake_air_backup_active")));
    const auto expandedMax=[&](QObject *g,double base,double value,double step,bool accepted){
        return MemsStructuredSample::expandedDisplayMax2J(base,
            offline?base:g->property("sessionGaugeMax").toDouble(),value,step,accepted);
    };
    double iacSteps=0;
    const bool iacKnown=is2J&&MemsStructuredSample::numeric2J(values,QStringLiteral("idle_steps"),now,&iacSteps);
    // A negative counter may occur during referencing, not proof of a
    // mechanically closed IAC. Keep the existing minimum-state safeguard.
    const bool iacMinimumKnown=iacKnown&&iacSteps>=0;
    updateSettingsStateIndicators(this,iacMinimumKnown?(iacSteps==0?Lamp::On:Lamp::Off):Lamp::Unknown,Lamp::Unknown,
        structuredLamp("throttle_closed"),structuredLamp("closed_loop"));
    setPartialLamp(m_ui->m_idleSwitchLed,structuredLamp("throttle_closed"));
    setPartialLamp(m_ui->m_closedLoopLed,structuredLamp("closed_loop"));
    if(is2J){
      // Read back actual adjustment values from 61/3A, not ROSCO scales.
      const auto number=[&](const char *name,int decimals){
          double v=0;
          return MemsStructuredSample::numeric2J(values,QString::fromLatin1(name),now,&v)?
              QString::number(v,'f',decimals):QStringLiteral("--");
      };
      if(!property("session2JAdjustmentLabels").toBool()){
          setProperty("session2JAdjustmentLabels",true);
          setProperty("session2JFuelLabelText",m_ui->emi_shorttermftrim->text());
          setProperty("session2JFuelLabelTip",m_ui->emi_shorttermftrim->toolTip());
          setProperty("session2JLongTrimLabel",m_ui->m_long_trim_label->text());
      }
      m_ui->emi_shorttermftrim->setText(I18n::mems2JFieldLabel(QStringLiteral("injection_adaptation_us")));
      m_ui->emi_shorttermftrim->setToolTip(QStringLiteral("61/3A — fa_adapt_offset[1]"));
      m_ui->e_FuelTrim_lcd->display(number("injection_adaptation_us",0));
      if(auto *unit=findChild<QLabel*>(QStringLiteral("session217InjectionUnit")))unit->setText(QStringLiteral("µs"));
      m_ui->e_IdleDecay_lcd->display(number("idle_learned_base_steps",1));
      m_ui->e_IdleSpeed_lcd->display(number("idle_target_correction_rpm",0));
      m_ui->e_IgnitionAdvance_lcd->display(number("ignition_correction_deg",1));
      m_ui->m_long_trim_label->setText(I18n::mems2JFieldLabel(QStringLiteral("injection_adaptation_us")));
      const QString adaptation=number("injection_adaptation_us",0);
      m_ui->m_long_trim->setText(adaptation==QStringLiteral("--")?adaptation:adaptation+QStringLiteral(" µs"));
      // The actuator position readback is in steps, not a percent of a
      // guessed mechanical stroke. Preserve the existing indicator.
      auto *bar=m_ui->m_idleBypassPosBar_2;
      if(!bar->property("session2JPosition").toBool()){
          bar->setProperty("session2JPosition",true);
          bar->setProperty("session2JPositionMin",bar->minimum());
          bar->setProperty("session2JPositionMax",bar->maximum());
          bar->setProperty("session2JPositionFormat",bar->format());
          bar->setRange(0,200);
      }
      bar->setRange(int(MemsStructuredSample::expandedDisplayMin2J(0,offline?0:bar->minimum(),iacSteps,200,iacKnown)),
                    int(MemsStructuredSample::expandedDisplayMax2J(200,offline?200:bar->maximum(),iacSteps,200,iacKnown)));
      bar->setValue(iacKnown?qRound(iacSteps):0);
      bar->setFormat(iacKnown?QString::number(iacSteps,'f',1)+QStringLiteral(" ")+I18n::text(29065):QStringLiteral("--"));
      setPartialLamp(m_ui->m_IACMin,iacMinimumKnown?(iacSteps==0?Lamp::On:Lamp::Off):Lamp::Unknown);
    }
    // The structured protocols already decode a lambda feedback percentage.
    // Keep its own scale and label: it is not the legacy signed trim offset.
    const bool feedbackAvailable=numericAvailable(QStringLiteral("lambda_feedback_percent"));
    const double feedback=values.value(QStringLiteral("lambda_feedback_percent")).toDouble();
    for(QObject *g:{static_cast<QObject*>(m_ui->m_short_term_correction),static_cast<QObject*>(m_ui->e_short_term_fuel_trim)}){
      g->setProperty("session220Unavailable",!feedbackAvailable);
      g->setProperty("sessionCorrectionHistorical",false);
      g->setProperty("sessionCorrectionValue",feedbackAvailable?QVariant(feedback):QVariant());
      g->setProperty("session219Unit",QStringLiteral("%"));
      g->setProperty("sessionGaugeTitle",I18n::text(29127));
      g->setProperty("sessionGaugeMin",0.0);
      g->setProperty("sessionGaugeMax",is2J?expandedMax(g,200.0,feedback,200.0,feedbackAvailable):qMax(200.0,feedback));
    }
    m_ui->e_short_term_fuel_trim->setProperty("session217LambdaUnavailable",!feedbackAvailable);
    m_ui->e_short_term_fuel_trim->setProperty("session217LambdaCorrection",false);
    // The 2J decoder provides a signed RPM deviation; MEMS 3 only a raw word.
    const bool rpmErrorAvailable=numericAvailable(QStringLiteral("rpm_error"));
    const double rpmError=values.value(QStringLiteral("rpm_error")).toDouble();
    m_ui->e_idle_error->setProperty("session220Unavailable",!rpmErrorAvailable);
    m_ui->e_idle_error->setProperty("sessionCorrectionValue",rpmErrorAvailable?QVariant(rpmError):QVariant());
    m_ui->e_idle_error->setProperty("sessionGaugeTitle",I18n::text(29133));
    const double rpmErrorBound=is2J?expandedMax(m_ui->e_idle_error,200.0,qAbs(rpmError),200.0,rpmErrorAvailable):qMax(200.0,qAbs(rpmError));
    m_ui->e_idle_error->setProperty("sessionGaugeMin",-rpmErrorBound);
    m_ui->e_idle_error->setProperty("sessionGaugeMax",rpmErrorBound);
    const auto advanceKey=QStringLiteral("ignition_advance_deg");
    const bool advanceAvailable=sampleFamily==MemsEcuFamily::Mems2J&&numericAvailable(advanceKey);
    m_ui->e_ignition_advance->setProperty("session220Unavailable",!advanceAvailable);
    m_ui->e_ignition_advance->setProperty("sessionCorrectionValue",advanceAvailable?values.value(advanceKey):QVariant());
    if(advanceAvailable)m_ui->e_ignition_advance->setValue(values.value(advanceKey).toDouble());
    const QString lambdaKey=is2J?QStringLiteral("lambda_sensor_estimated_mv"):QStringLiteral("lambda_mv");
    for(QObject *g:{static_cast<QObject*>(m_ui->m_lambda_voltage),static_cast<QObject*>(m_ui->e_lambda)}){
        g->setProperty("session220Unavailable",!numericAvailable(lambdaKey));
        if(is2J){
            g->setProperty("sessionGaugeTitle",I18n::text(297416302));
            g->setProperty("sessionGaugeMin",0.0);
            g->setProperty("sessionGaugeMax",1000.0);
            g->setProperty("sessionCorrectionValue",numericAvailable(lambdaKey)?values.value(lambdaKey):QVariant());
        }else for(const char *p:{"sessionGaugeTitle","sessionGaugeMin","sessionGaugeMax","sessionCorrectionValue"})
            g->setProperty(p,QVariant());
    }
    m_ui->m_revCounter_exhaust->setProperty("session220Unavailable",!numericAvailable(QStringLiteral("rpm")));
    m_ui->m_revCounter->setProperty("session220Unavailable",!numericAvailable(QStringLiteral("rpm")));
    // 2J: use the sensor reading from 61/06, never the ECU substitute in 61/06 or 61/07.
    const QString mapKey=is2J?QStringLiteral("map_acquired_kpa"):QStringLiteral("map_kpa");
    const bool mapAvailable=numericAvailable(mapKey)&&(!is2J||MemsStructuredSample::fieldFresh(values,mapKey,now));
    m_ui->m_mapGauge->setProperty("session220Unavailable",!mapAvailable);
    if(mapAvailable)m_ui->m_mapGauge->setValue(values.value(mapKey).toDouble());
    m_ui->m_battery->setProperty("session220Unavailable",!numericAvailable(QStringLiteral("battery_v")));
    // Both lambda gauges were updated together above.
    const bool throttleDegrees=is2J||(!offline&&values.contains(QStringLiteral("throttle_deg")));
    const bool throttleAvailable=numericAvailable(throttleDegrees?QStringLiteral("throttle_deg"):QStringLiteral("throttle_mv"));
    const double throttle=values.value(throttleDegrees?QStringLiteral("throttle_deg"):QStringLiteral("throttle_mv")).toDouble();
    m_ui->m_throttle_pos->setProperty("session220Unavailable",!throttleAvailable);
    m_ui->m_throttle_pos->setProperty("sessionCorrectionValue",throttleAvailable?QVariant(throttle):QVariant());
    m_ui->m_throttle_pos->setProperty("sessionGaugeTitle",I18n::text(throttleDegrees?29125:29151));
    m_ui->m_throttle_pos->setProperty("session219Unit",throttleDegrees?QStringLiteral("°"):QStringLiteral("mV"));
    m_ui->m_throttle_pos->setProperty("sessionGaugeMin",0.0);
    const double throttleBase=throttleDegrees?90.0:5000.0;
    m_ui->m_throttle_pos->setProperty("sessionGaugeMax",is2J?expandedMax(m_ui->m_throttle_pos,throttleBase,throttle,throttleBase,throttleAvailable):qMax(throttleBase,throttle));
    const bool idleAvailable=numericAvailable(QStringLiteral("idle_steps"));
    const double idle=values.value(QStringLiteral("idle_steps")).toDouble();
    m_ui->m_idle_position->setProperty("session220Unavailable",!idleAvailable);
    m_ui->m_idle_position->setProperty("sessionCorrectionValue",idleAvailable?QVariant(idle):QVariant());
    m_ui->m_idle_position->setProperty("sessionGaugeTitle",I18n::text(29130));
    m_ui->m_idle_position->setProperty("session219Unit",QStringLiteral(" "));
    auto *idleGauge=m_ui->m_idle_position;
    idleGauge->setProperty("session2JIacDisplay",is2J);
    if(is2J){
        idleGauge->setProperty("sessionGaugeMin",MemsStructuredSample::expandedDisplayMin2J(0,
            offline?0:idleGauge->property("sessionGaugeMin").toDouble(),idle,200,idleAvailable));
        idleGauge->setProperty("sessionGaugeMax",MemsStructuredSample::expandedDisplayMax2J(200,
            offline?200:idleGauge->property("sessionGaugeMax").toDouble(),idle,200,idleAvailable));
    }else{
        idleGauge->setProperty("sessionGaugeMin",0.0);
        idleGauge->setProperty("sessionGaugeMax",qMax(200.0,idle));
    }
    // Aperçu 2J only: use the same first calculated slot (61/0C) as
    // Injection. The advance gauge in Réglages retains its RAM source.
    auto *overviewGauge=m_ui->m_ignition_advance;
    if(is2J){
        double injectionMs=0.0;
        const bool injectionAvailable=MemsStructuredSample::calculatedInjection2J(values,1,now,&injectionMs);
        overviewGauge->setProperty("sessionGaugeTitle",I18n::text(297416301));
        overviewGauge->setProperty("session219Unit",QStringLiteral("ms"));
        overviewGauge->setProperty("sessionGaugeMin",0.0);
        // Keep the 20 ms initial scale; extend only for a valid larger
        // reading, and do not contract on a later sample or a missing reply.
        overviewGauge->setProperty("sessionGaugeMax",MemsStructuredSample::expandedDisplayMax2J(20,
            offline?20:overviewGauge->property("sessionGaugeMax").toDouble(),injectionMs,20,injectionAvailable));
        overviewGauge->setProperty("session220Unavailable",!injectionAvailable);
        overviewGauge->setProperty("sessionCorrectionValue",injectionAvailable?QVariant(injectionMs):QVariant());
    }else{
        for(const char *p:{"sessionGaugeTitle","session219Unit","sessionGaugeMin","sessionGaugeMax"})
            overviewGauge->setProperty(p,QVariant());
        overviewGauge->setProperty("session220Unavailable",!advanceAvailable);
        overviewGauge->setProperty("sessionCorrectionValue",advanceAvailable?values.value(advanceKey):QVariant());
        if(advanceAvailable)overviewGauge->setValue(values.value(advanceKey).toDouble());
    }
    // This existing overview gauge is labelled Dwell, not injection pulse.
    if(auto *dwell=findChild<QObject*>(QStringLiteral("m_injector_time"))){
      const bool valid=sampleFamily==MemsEcuFamily::Mems2J&&numericAvailable(QStringLiteral("coil1_ms"))&&
        MemsStructuredSample::coilWordWithoutDuration(values,QStringLiteral("coil1_ms"),now).isEmpty();
      dwell->setProperty("session220Unavailable",!valid);
      dwell->setProperty("sessionCorrectionValue",valid?values.value(QStringLiteral("coil1_ms")):QVariant());
      dwell->setProperty("session2JDwell",sampleFamily==MemsEcuFamily::Mems2J);
    }
    m_ui->m_waterTempGauge->setProperty("session220Unavailable",!numericAvailable(QStringLiteral("coolant_c")));
    m_ui->m_airTempGauge->setProperty("session220Unavailable",!numericAvailable(QStringLiteral("intake_c")));
    const bool continuing2J=is2J&&!offline&&m_ui->raw->property("session2JRawRows").toBool()&&
        m_ui->raw->property("sessionRawHasLayout").toBool();
    // Do not restore legacy names/placeholders and then overwrite them
    // on every 2J receipt. Restore only at the actual presentation boundary.
    if(!continuing2J)restoreNaPages(is2J);
    m_ui->raw->setProperty("sessionRawOfflineSnapshot",false);
    clearNaIdentityStatus();
    // Structured MEMS 2J/3 data have their own packet identifiers.
    // Reuse the existing grids, not the legacy 80/7D byte positions.
    const auto mechanicFields=MemsStructuredSample::mechanic2JBaseFields();
    const auto fields=is2J?MemsStructuredDisplay::List{mechanicFields.constData(),int(mechanicFields.size())}:
        MemsStructuredDisplay::fields(sampleFamily==MemsEcuFamily::Mems3);
    const QVariantMap received=values.value(QStringLiteral("_received")).toMap();
    int index=0;
    int gridIndex=0;
    QStringList faultTextIds;
    const auto components=Mems2JRowHelp::reportedComponents(values,now,offline||!is2J);
    const auto dtcReceipt=is2J?Mems2JProtocol::faultReportReceipt(values,now):Mems2JProtocol::FaultReportReceipt{};
    const bool confirmedFaults=is2J?dtcReceipt.current&&!dtcReceipt.faults.isEmpty():
        MemsStructuredSample::currentFaultRead(values,now)&&!faults.isEmpty();
    for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2}){
      if(!continuing2J)completeRawCalculatedRows(grid,m_naExtraValues,true);
      auto cell=[&](int row,int column)->QLabel*{
        auto *item=grid->itemAtPosition(row,column);
        return item?qobject_cast<QLabel*>(item->widget()):nullptr;
      };
      if(auto *header=cell(0,0)){rememberNaLabel(header);header->setText(family);}
      const int limit=gridIndex++==0?(fields.count+1)/2:fields.count;
      for(int row=1;row<grid->rowCount();++row){
        auto *position=cell(row,0),*name=cell(row,1),*raw=cell(row,2),*result=cell(row,3);
        if(!position||!name||!raw||!result)continue;
        rememberNaLabel(position);rememberNaLabel(name);
        if(index>=limit){
          position->setText(QStringLiteral("--"));name->setText(QStringLiteral("--"));
          raw->setText(QStringLiteral("--"));result->setText(QStringLiteral("--"));
          name->setToolTip(QString());name->setProperty("sessionRawStaticHelp",QVariant());
          continue;
        }
        const auto &f=fields.rows[index++];
        const QString key=QString::fromLatin1(f.key);
        const QString reported=Mems2JRowHelp::reportedFault(key,components);
        if(!reported.isEmpty()||(key==QStringLiteral("faults_raw")&&confirmedFaults&&values.contains(key)))faultTextIds.append(raw->objectName());
        const bool rawOnly=key.endsWith(QStringLiteral("_raw"),Qt::CaseInsensitive);
        const bool state=QString::fromLatin1(f.unit)==QStringLiteral("0/1");
        const QString unit=key==QStringLiteral("idle_steps")?I18n::text(29065):
          state?QString():QString::fromUtf8(f.unit);
        const QString title=is2J?I18n::mems2JFieldLabel(key,f.label,f.rawLabel):
            f.rawLabel?QString::fromUtf8(f.rawLabel):I18n::text(f.label);
        QString help=rawOnly?I18n::text(29112):unit;
        if(sampleFamily==MemsEcuFamily::Mems2J)help=Mems2JRowHelp::text(key);
        const QString packet=is2J?MemsStructuredSample::dataRowPacket2J(values,key,QString::fromLatin1(f.packet)):
            QString::fromLatin1(f.packet);
        position->setText(packet);name->setText(title);
        name->setProperty("sessionRawStaticHelp",help);
        QString tip=help;
        if(values.contains(key)&&!current(key))tip+=QStringLiteral("\n")+I18n::text(2974001);
        const QString coilWord=sampleFamily==MemsEcuFamily::Mems2J?
          MemsStructuredSample::coilWordWithoutDuration(values,key,now,false):QString();
        if(!coilWord.isEmpty()){
          raw->setText(coilWord);result->setText(I18n::text(29002));
          if(!offline&&!current(MemsStructuredSample::coilDurationRawKey2J(key)))
              result->setText(result->text()+QStringLiteral(" — ")+I18n::text(2974001));
        }else if(values.contains(key)){
          const QString rawValue=rawOnly?values.value(key).toString():
            received.contains(key)?received.value(key).toString():QStringLiteral("--");
          raw->setText(rawValue);
          if(rawOnly&&!rawValue.isEmpty())tip+=QStringLiteral("\n")+rawValue;
          if(key==QStringLiteral("faults_raw"))
            result->setText((is2J?dtcReceipt.current:MemsStructuredSample::currentFaultRead(values,now))?I18n::text(29113):I18n::text(2974001));
          else if(!rawOnly){
            const QString value=state?I18n::text(values.value(key).toBool()?29038:29039):
              QString::number(values.value(key).toDouble(),'f',key==QStringLiteral("battery_v")?3:2);
            result->setText(unit.isEmpty()?value:value+QStringLiteral(" ")+unit);
          }else if(continuing2J)result->setText(QStringLiteral("--"));
        }else if(continuing2J){
          raw->setText(QStringLiteral("--"));result->setText(QStringLiteral("--"));
        }
        if(sampleFamily==MemsEcuFamily::Mems2J){
          const QString refusal=MemsStructuredSample::latest2JBlockRefusal(values,packet);
          if(!refusal.isEmpty()){
            tip+=QStringLiteral("\n")+refusal;
            if(!values.contains(key)){raw->setText(refusal);result->setText(I18n::text(29000));}
          }
          if(rawOnly&&key!=QStringLiteral("faults_raw")&&values.contains(key))
            result->setText(I18n::text(29002));
          if(!offline&&values.contains(key)&&!current(key)&&key!=QStringLiteral("faults_raw")&&coilWord.isEmpty())
            result->setText(result->text()+QStringLiteral(" — ")+I18n::text(2974001));
        }
        if(!reported.isEmpty())result->setText(Mems2JRowHelp::withFault(result->text(),reported));
        name->setToolTip(is2J?help:tip);
      }
    }
    if(sampleFamily==MemsEcuFamily::Mems2J)updateRawData2JBytes(m_ui->raw,values,offline);
    m_ui->raw->setProperty("sessionRawHasLayout",!offline);
    if(is2J)update2JIdleMonitoring(this,values,offline);
    if(!offline){
      updateGaugeTestAvailability(this,true,nullptr);
      update2JActuatorControls(this,is2J,true);
      if(sampleFamily!=MemsEcuFamily::Mems2J)updateAdditionalErrors(this,true,nullptr);
    }
    setRawFaultText(m_ui->raw,faultTextIds);
    m_summaryTab->update2JData(values,family,confirmedFaults,offline);
}

void MainWindow::displayDiagnosticReceipt(MemsEcuFamily sampleFamily,
    Mems16Na::SessionEvidence naEvidence,const mems_data *received,
    const QVariantMap &structuredValues,const QStringList &faults)
{
  if(m_closing || !m_reconnectPolicy.connected() || !m_mems->isConnected() ||
     m_mems->ecuFamily()!=sampleFamily)return;
  if (sampleFamily==MemsEcuFamily::Mems2J || sampleFamily==MemsEcuFamily::Mems3)
  {
    // 2J updates its own lamps directly from each qualified receipt.
    // Do not temporarily restore all unknown lamps to the legacy state
    // before applying the same 2J observation again. Family/session
    // transitions retain their existing restoration paths.
    if(sampleFamily!=MemsEcuFamily::Mems2J)restorePartialLamps(this);
    // Each K-Line ECU has its own frame and decoder: neither uses ROSCO
    // 0x80/0x7D, and legacy adjustments must never be sent to these ECUs.
    const QString family=sampleFamily==MemsEcuFamily::Mems3
        ? QStringLiteral("MEMS 3") : QStringLiteral("MEMS 2J");
    const QVariantMap &values=structuredValues;
    if(values.isEmpty())return;
    if(sampleFamily==MemsEcuFamily::Mems2J){
      const QString firmware=MemsStructuredSample::firmwareName2J(values);
      if(!firmware.isEmpty()){
        if(property("session2JFirmware").toString()!=firmware){
          setProperty("session2JFirmware",firmware);
          EcuCommunicationLog::identify(QStringLiteral("MEMS-2J"),firmware);
        }
      }
    }
    setProperty("session221DisplayConnected",true);
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    const auto available=[&](const QString &key){
        double number=0;
        return sampleFamily==MemsEcuFamily::Mems2J?
            MemsStructuredSample::numeric2J(values,key,now,&number):
            MemsStructuredSample::fieldAvailableForDisplay(values,key,now);
    };
    renderStructuredPresentation(sampleFamily,values,faults,now);

    if (m_diagnosticPanel) m_diagnosticPanel->update2JData(values,faults,family);
    IaMemsService::instance()->setStructuredDiagnostic(family,values,
        m_diagnosticPanel?m_diagnosticPanel->structuredDiagnosticReport():QString());
    if (available(QStringLiteral("rpm")))
    {
      m_ui->m_revCounter->setValue(values.value(QStringLiteral("rpm")).toDouble());
      m_ui->m_revCounter_exhaust->setValue(values.value(QStringLiteral("rpm")).toDouble());
    }
    if (available(QStringLiteral("battery_v")))
      m_ui->m_battery->setValue(values.value(QStringLiteral("battery_v")).toDouble());
    const QString lambdaKey=sampleFamily==MemsEcuFamily::Mems2J?
        QStringLiteral("lambda_sensor_estimated_mv"):QStringLiteral("lambda_mv");
    if (available(lambdaKey))
    {
      const double mv=values.value(lambdaKey).toDouble();
      m_ui->m_lambda_voltage->setValue(mv);
      m_ui->e_lambda->setValue(mv);
    }
    if (available(QStringLiteral("coolant_c")))
    {
      double c=values.value(QStringLiteral("coolant_c")).toDouble();
      m_ui->m_waterTempGauge->setValue(m_options->getTemperatureUnits()==Fahrenheit ? c*1.8+32.0 : c);
    }
    if (available(QStringLiteral("intake_c")))
    {
      double c=values.value(QStringLiteral("intake_c")).toDouble();
      m_ui->m_airTempGauge->setValue(m_options->getTemperatureUnits()==Fahrenheit ? c*1.8+32.0 : c);
    }
    const bool is2J=sampleFamily==MemsEcuFamily::Mems2J;
    const auto dtc=is2J?Mems2JProtocol::faultReportReceipt(values,now):Mems2JProtocol::FaultReportReceipt{};
    const bool faultRead=is2J?dtc.current:MemsStructuredSample::currentFaultRead(values,now);
    const bool complete=is2J?dtc.complete:values.value(QStringLiteral("_faults_complete")).toBool();
    updateErrorStructuredFaults(this,family,faults,faultRead,complete,&values);
    if(is2J){
      if(faultRead){
      const auto packet=MemsStructuredSample::diagnosticPayload(values.value(QStringLiteral("faults_raw")));
      if(Mems2JProtocol::updateFaultAlertBaseline(packet,complete,&m_previousStructuredFaults,&m_previousStructuredFaultsValid)){
        notifyNewEcuFault();
      }
      }
      // The 2J general lamp was updated with the component lamps by
      // updateErrorStructuredFaults, from the very same qualified packet.
    }else if(faultRead){
      QSet<QString> currentFaults;
      for(const auto &fault:faults)currentFaults.insert(fault);
      if(m_previousStructuredFaultsValid&&!(currentFaults-m_previousStructuredFaults).isEmpty()){
        notifyNewEcuFault();
      }
      // Only a complete fault read can establish that a fault disappeared.
      // Preserve a valid baseline across truncated responses, recording new
      // positively decoded faults only once.
      if(values.value(QStringLiteral("_faults_complete")).toBool()){
        m_previousStructuredFaults=currentFaults;
        m_previousStructuredFaultsValid=true;
      }else if(m_previousStructuredFaultsValid){
        m_previousStructuredFaults.unite(currentFaults);
      }
      setPartialLamp(m_ui->m_engine_error,MemsPartial::structuredFaultLamp(true,
          MemsStructuredSample::faultInterpretationComplete(values),!currentFaults.isEmpty()));
    }else{
      // No reply is not evidence of either a cleared fault or a healthy ECU.
      setPartialLamp(m_ui->m_engine_error,MemsPartial::Lamp::Unknown);
    }
    // Recording consumes the worker's immutable receipt, not this live cache.
    return;
  }
  setProperty("session2JLiveGauge",false);
  if(property("session2JAdjustmentLabels").toBool()){
    m_ui->emi_shorttermftrim->setText(property("session2JFuelLabelText").toString());
    m_ui->emi_shorttermftrim->setToolTip(property("session2JFuelLabelTip").toString());
    m_ui->m_long_trim_label->setText(property("session2JLongTrimLabel").toString());
    setProperty("session2JAdjustmentLabels",false);
  }
  if(m_ui->m_idleBypassPosBar_2->property("session2JPosition").toBool()){
    auto *bar=m_ui->m_idleBypassPosBar_2;
    bar->setRange(bar->property("session2JPositionMin").toInt(),bar->property("session2JPositionMax").toInt());
    bar->setFormat(bar->property("session2JPositionFormat").toString());
    bar->setProperty("session2JPosition",false);
  }
  for(QObject *g:{static_cast<QObject*>(m_ui->m_lambda_voltage),static_cast<QObject*>(m_ui->e_lambda)})
      for(const char *p:{"sessionGaugeTitle","sessionGaugeMin","sessionGaugeMax","sessionCorrectionValue"})
          g->setProperty(p,QVariant());
  m_ui->m_idle_position->setProperty("session2JIacDisplay",QVariant());
  // Restore the original overview semantics before either complete or
  // partial ordinary-family presentation.
  for(const char *p:{"sessionGaugeTitle","session219Unit","sessionGaugeMin","sessionGaugeMax"})
      m_ui->m_ignition_advance->setProperty(p,QVariant());
  m_ui->m_ignition_advance->setProperty("sessionCorrectionValue",QVariant());
  m_ui->e_ignition_advance->setProperty("sessionCorrectionValue",QVariant());
  if(auto *dwell=findChild<QObject*>(QStringLiteral("m_injector_time"))){
    if(dwell->property("session2JDwell").toBool()){
      dwell->setProperty("session2JDwell",false);
      dwell->setProperty("sessionCorrectionValue",QVariant());
      dwell->setProperty("session220Unavailable",true);
    }
  }
  // Preserve the exact data of the incoming receipt even if the latest
  // worker cache has already advanced or D1 invalidated that cache.
  mems_data sample{};
  if(received)sample=*received;
  mems_data *data=received?&sample:nullptr;
  if(!data&&!naEvidence.partialPair())return;
  // Control eligibility must still be derived from the latest worker sample,
  // never from a queued historical measurement used for passive diagnosis.
  Mems16Na::SessionEvidence controlEvidence;
  const mems_data *controlReceived=m_mems->getData(&controlEvidence);
  mems_data controlSample{};
  if(controlReceived)controlSample=*controlReceived;
  const auto *controlData=controlReceived?&controlSample:nullptr;
  const bool controlsConnected=m_mems->isConnected()&&m_mems->ecuFamily()==sampleFamily;
  const auto controlFrame=controlEvidence.frame80();
  const bool testAllowed=controlsConnected&&(controlEvidence.partialPair()?
      Mems217::present(controlFrame,25)&&controlFrame.bytes[25]==0:controlData&&controlData->uk3==0);
  // Ordinary adjustments and DTC clearing require the existing live protocol,
  // not a supplementary firmware identification or complete measurement.
  const bool adjustmentsAllowed=controlsConnected;
  setProperty("session221DisplayConnected",true);
  if(naEvidence.partialPair()){
    const auto values=MemsPartial::values(naEvidence);
    const bool kline=sampleFamily==MemsEcuFamily::Mems19;
    const QString family=MemsPartial::name(kline);
    restoreNaPages();setDefaultFaultLabels();clearNaIdentityStatus();
    m_ui->raw->setProperty("sessionRawOfflineSnapshot",false);
    for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2})completeRawCalculatedRows(grid,m_naExtraValues,true);
    updateSettingsStateIndicators(this);
    updateGaugeTestAvailability(this,controlsConnected,&controlEvidence,controlData);
    updateAdditionalErrors(this,true,&naEvidence);
    m_previousStructuredFaultsValid=false;
    if(m_faultAlertHistory.observe(naEvidence)){
      notifyNewEcuFault();
    }
    for(QObject *g:{static_cast<QObject*>(m_ui->m_throttle_pos),static_cast<QObject*>(m_ui->m_idle_position),
        static_cast<QObject*>(m_ui->e_idle_error),static_cast<QObject*>(m_ui->m_short_term_correction),
        static_cast<QObject*>(m_ui->e_short_term_fuel_trim)}){
      for(const char *p:{"sessionCorrectionValue","sessionGaugeTitle","sessionGaugeMin","sessionGaugeMax","session219Unit"})
        g->setProperty(p,QVariant());
      g->setProperty("sessionCorrectionHistorical",false);
    }
    auto gauge=[&](auto *g,const char *key,double scale){
      const QString k=QString::fromLatin1(key);
      g->setProperty("session220Unavailable",!values.contains(k));
      if(values.contains(k))g->setValue(values.value(k).toDouble()*scale);
    };
    gauge(m_ui->m_revCounter,"rpm",1.0);gauge(m_ui->m_revCounter_exhaust,"rpm",1.0);
    gauge(m_ui->m_mapGauge,"map_kpa",1.0);gauge(m_ui->m_battery,"battery_v",1.0);
    gauge(m_ui->m_lambda_voltage,"lambda_mv",1.0);gauge(m_ui->e_lambda,"lambda_mv",1.0);
    const auto &a=naEvidence.extended80(), &b=naEvidence.extended7d();
    using MemsPartial::Lamp;
    // Distinguish an unmeasured state from a measured negative state.
    updateSettingsStateIndicators(this,
        MemsPartial::zeroLamp(a,18),
        MemsPartial::present(b,9)&&b[9]<=1?(b[9]==1?Lamp::On:Lamp::Off):Lamp::Unknown,
        MemsPartial::zeroLamp(a,10),MemsPartial::lamp(b,10,1));
    // Partial samples cannot establish a complete fault diagnosis. Display
    // unknown explicitly rather than retaining an old lamp or showing "OK".
    for(auto *led:findChildren<QLedIndicator*>())
      if(led->objectName().startsWith(QStringLiteral("m_faultLed")))
        setPartialLamp(led,Lamp::Unknown);
    // Each received group uses the same documented bit mapping and labels
    // as a complete sample, regardless of unrelated missing fields.
    if(naEvidence.identifiedProfile())applyNaFaultLabels(naEvidence,nullptr);
    else applyOrdinaryFaultLabels(naEvidence);
    QLedIndicator *faultLamps[]={
      m_ui->m_faultLedCTS,m_ui->m_faultLedATS,m_ui->m_faultLed03,m_ui->m_faultLed04,
      m_ui->m_faultLed05,m_ui->m_faultLedFTS,m_ui->m_faultLed07,m_ui->m_faultLed08,
      m_ui->m_faultLed09,m_ui->m_faultLedFuelPump,m_ui->m_faultLedFuelPumpSupply,m_ui->m_faultLed12,
      m_ui->m_faultLedPurge,m_ui->m_faultLedMap,m_ui->m_faultLed15,m_ui->m_faultLedTps,
      m_ui->m_faultLedTpsSupply,m_ui->m_faultLed18,m_ui->m_faultLedLambdaCircuit,m_ui->m_faultLedLambdaSupply,
      m_ui->m_faultLed21,m_ui->m_faultLed22,m_ui->m_faultLed23,m_ui->m_faultLed24};
    for(unsigned group=0;group<3;++group)for(unsigned bit=0;bit<8;++bit)
        setPartialLamp(faultLamps[group*8+bit],MemsPartial::documentedFaultLamp(naEvidence,group,1u<<bit));
    setPartialLamp(m_ui->m_faultLed21,MemsPartial::synchronizationFaultLamp(naEvidence));
    setPartialLamp(m_ui->m_engine_error,MemsPartial::systemLamp(naEvidence));
    setPartialLamp(m_ui->m_RPMSensor,MemsPartial::lamp(a,25,1));
    setPartialLamp(m_ui->m_idleSwitchLed,MemsPartial::zeroLamp(a,10));
    setPartialLamp(m_ui->idleswitch_led,MemsPartial::zeroLamp(a,10));
    setPartialLamp(m_ui->m_closedLoopLed,MemsPartial::lamp(b,10,1));
    setPartialLamp(m_ui->closedloop_led,MemsPartial::lamp(b,10,1));
    setPartialLamp(m_ui->m_LambdaSensor,MemsPartial::lambdaFault(b,naEvidence.identifiedProfile()!=nullptr));
    setPartialLamp(m_ui->m_LambdaMax,MemsPartial::lamp(b,6,200));
    setPartialLamp(m_ui->m_LambdaMin,MemsPartial::zeroLamp(b,6));
    setPartialLamp(m_ui->m_IACMin,MemsPartial::zeroLamp(a,18));
    const bool learnReceived=MemsPartial::present(b,31);
    const bool learnQualified=naEvidence.identifiedProfile()||Mems220::profile19(naEvidence);
    setPartialLamp(m_ui->m_JackCount,!learnReceived||!learnQualified?Lamp::Unknown:b[31]==255?Lamp::On:Lamp::Off);
    m_ui->m_JackCountLabel->setText(I18n::text(29033)+QStringLiteral(" : ")+
        (learnReceived?(learnQualified?QString::number(b[31]):I18n::text(29063).arg(b[31])):QStringLiteral("--")));
    m_ui->m_JackCountLabel->setToolTip(I18n::text(2972308));
    if(MemsPartial::lamp(b,6,200)==Lamp::On)emit LambdaMaxOnce();
    if(MemsPartial::zeroLamp(b,6)==Lamp::On)emit LambdaMinOnce();
    if(MemsPartial::recordedIacMinimum(a,naEvidence.identifiedProfile()!=nullptr))emit IACMinOnce();
    const bool throttleReceived=MemsPartial::present(a,9);
    m_ui->m_throttle_pos->setProperty("session220Unavailable",!throttleReceived);
    if(throttleReceived)m_ui->m_throttle_pos->setValue(round(Mems219::throttleVoltagePercent(a[9],naEvidence.identifiedProfile()!=nullptr)));
    if(a.size()>18){
      const int iac=qMin(int(a[18]),IAC_MAXIMUM);
      const double percent=100.0*iac/IAC_MAXIMUM;
      m_ui->m_idle_position->setProperty("session220Unavailable",false);
      m_ui->m_idle_position->setValue(round(percent));
      m_ui->m_idleBypassPosBar_2->resetFormat();
      m_ui->m_idleBypassPosBar_2->setValue(int(percent));
    }else{
      m_ui->m_idle_position->setProperty("session220Unavailable",true);
      m_ui->m_idleBypassPosBar_2->setValue(0);
      m_ui->m_idleBypassPosBar_2->setFormat(QStringLiteral("--"));
    }
    auto temperature=[&](auto *g,const char *key){
      const QString k=QString::fromLatin1(key);
      g->setProperty("session220Unavailable",!values.contains(k));
      if(values.contains(k)){const double c=values.value(k).toDouble();
        g->setValue(m_options->getTemperatureUnits()==Fahrenheit?c*1.8+32.0:c);}
    };
    temperature(m_ui->m_waterTempGauge,"coolant_c");temperature(m_ui->m_airTempGauge,"intake_c");
    gauge(m_ui->m_ignition_advance,"ignition_advance_deg",1.0);
    gauge(m_ui->e_ignition_advance,"ignition_advance_deg",1.0);
    for(QObject *g:{static_cast<QObject*>(m_ui->e_idle_error),static_cast<QObject*>(m_ui->m_short_term_correction),
        static_cast<QObject*>(m_ui->e_short_term_fuel_trim)})
      g->setProperty("session220Unavailable",true);
    // Restore the existing idle-deviation gauge calculation when its
    // three actual input fields are present; do not change its range.
    const auto commonIdle=Mems16Na::ordinaryCommonMeasurements(naEvidence);
    if(commonIdle.idleDeviation.availability==Mems16Na::Availability::Available&&
       MemsPartial::present(a,10)&&MemsPartial::present(a,25)){
      m_ui->e_idle_error->setProperty("session220Unavailable",false);
      m_ui->e_idle_error->setValue(a[10]!=0||a[25]!=16?0:qMin(int(commonIdle.idleDeviation.calculated),200));
    }
    const auto partialLambda=Mems219::correctionReading(naEvidence,true);
    const bool partialLambdaAvailable=Mems219::correctionDisplayable(partialLambda);
    for(QObject *g:{static_cast<QObject*>(m_ui->m_short_term_correction),static_cast<QObject*>(m_ui->e_short_term_fuel_trim)}){
      g->setProperty("session220Unavailable",!partialLambdaAvailable);
      g->setProperty("sessionCorrectionValue",partialLambdaAvailable?QVariant(partialLambda.value):QVariant());
      g->setProperty("sessionCorrectionHistorical",partialLambda.kind==Mems219::CorrectionKind::Historical);
      g->setProperty("session219Unit",MemsCorrection::unit(partialLambda,true));
      if(partialLambda.kind==Mems219::CorrectionKind::Unqualified){g->setProperty("sessionGaugeMin",0);g->setProperty("sessionGaugeMax",255);}
    }
    if(partialLambdaAvailable){m_ui->m_short_term_correction->setValue(partialLambda.value);m_ui->e_short_term_fuel_trim->setValue(partialLambda.value);}
    m_ui->e_short_term_fuel_trim->setProperty("session217LambdaUnavailable",!partialLambdaAvailable);
    m_ui->e_short_term_fuel_trim->setProperty("session217LambdaCorrection",partialLambda.kind==Mems219::CorrectionKind::Qualified);
    const auto partialInjection=Mems219::correctionReading(naEvidence,false);
    m_ui->m_long_trim->setText(MemsCorrection::compact(partialInjection,false));
    m_ui->e_FuelTrim_lcd->display(MemsCorrection::number(partialInjection));
    if(auto *unit=findChild<QLabel*>(QStringLiteral("session217InjectionUnit")))
        unit->setText(partialInjection.kind==Mems219::CorrectionKind::Unqualified?I18n::text(29112):MemsCorrection::unit(partialInjection,false));
    // Short frames can still carry either adjustment independently.
    // A field-specific injection proof does not establish the hot-idle scale.
    const bool partialInjectionProfile=Mems217::ordinary19(naEvidence)||Mems217::injectionProfile(naEvidence);
    if(MemsPartial::present(a,16))
        m_ui->e_IdleDecay_lcd->display(partialInjectionProfile?int(a[16]):int(a[16])-35);
    else m_ui->e_IdleDecay_lcd->display(QStringLiteral("--"));
    if(MemsPartial::present(b,19))
        m_ui->e_IdleSpeed_lcd->display(Mems217::idleRpm(b[19]));
    else m_ui->e_IdleSpeed_lcd->display(QStringLiteral("--"));
    m_ui->e_IgnitionAdvance_lcd->display(values.contains(QStringLiteral("ignition_adjustment_deg"))?
        QString::number(values.value(QStringLiteral("ignition_adjustment_deg")).toDouble(),'f',1):QStringLiteral("--"));
    for(auto *label:findChildren<QLabel*>()){
      const QString n=label->objectName();
      if(n.startsWith(QStringLiteral("r_80_"))||n.startsWith(QStringLiteral("r_7D_")))label->setText(QStringLiteral("--"));
      if(!(n.startsWith(QStringLiteral("m_80_"))||n.startsWith(QStringLiteral("m_7D_")))||n.size()!=7)continue;
      bool ok=false;const unsigned off=n.right(2).toUInt(&ok,16);
      const auto &v=n.startsWith(QStringLiteral("m_80_"))?a:b;
      if(!ok)continue;
      const bool wide=n==QStringLiteral("m_80_01")||n==QStringLiteral("m_80_13")||n==QStringLiteral("m_80_17")||n==QStringLiteral("m_7D_15");
      const unsigned start=n==QStringLiteral("m_7D_15")?20u:off;
      label->setText(start<v.size()&&(!wide||start+1<v.size())?
        QString::number(wide?unsigned(v[start])*256u+v[start+1]:unsigned(v[start])):QStringLiteral("--"));
    }
    // Restore the same physical-unit labels as the ordinary decoder for
    // the fields that are present in this sample, without reusing old values.
    const auto labelValue=[&](QLabel *label,const char *key,const QString &unit,int decimals,double scale=1.0){
        const QString k=QString::fromLatin1(key);
        if(values.contains(k))label->setText(QString::number(values.value(k).toDouble()*scale,'f',decimals)+unit);
    };
    labelValue(m_ui->r_80_01,"rpm",QStringLiteral(" RPM"),0);
    labelValue(m_ui->r_80_03,"coolant_c",QStringLiteral(" °C"),0);
    labelValue(m_ui->r_80_05,"intake_c",QStringLiteral(" °C"),0);
    labelValue(m_ui->r_80_07,"map_kpa",QStringLiteral(" kPa"),0);
    labelValue(m_ui->r_80_08,"battery_v",QStringLiteral(" V"),1);
    labelValue(m_ui->r_80_16,"ignition_advance_deg",QStringLiteral(" °"),1);
    labelValue(m_ui->r_7D_02,"throttle_deg",QStringLiteral(" °"),1);
    if(MemsPartial::present(a,9))m_ui->r_80_09->setText(QString::number(Mems219::throttleVoltage(a[9],naEvidence.identifiedProfile()!=nullptr),'f',2)+QStringLiteral(" V"));
    labelValue(m_ui->r_7D_12,"ignition_adjustment_deg",QStringLiteral(" °"),1);
    labelValue(m_ui->r_7D_06,"lambda_mv",QStringLiteral(" mV"),0);
    labelValue(m_ui->r_80_12,"idle_steps",QStringLiteral(" ")+I18n::text(29065),0);
    labelValue(m_ui->r_80_17,"coil1_us",QStringLiteral(" ms"),3,0.001);
    if(testAllowed!=m_actuatorTestsEnabled)setActuatorTestsEnabled(testAllowed);
    if(!testAllowed)setActuatorsOffEnabled(false);
    setAdjustmentsEnabled(adjustmentsAllowed);
    // The ordinary summary must keep its full reference layout for partial 80/7D frames.
    if(m_diagnosticPanel)m_diagnosticPanel->update2JData(values,values.value(QStringLiteral("_confirmed_faults")).toStringList(),family,&naEvidence);
    IaMemsService::instance()->setStructuredDiagnostic(family,values,m_diagnosticPanel?m_diagnosticPanel->structuredDiagnosticReport():QString(),&naEvidence);
    IaMemsService::instance()->setOrdinaryDtcEvidence(naEvidence,nullptr,family);
    retainOrdinaryReferenceTitles(m_ui->HF_table,m_ui->HF_table_2);
    completeRawCalculatedRows(m_ui->HF_table,m_naExtraValues,false,{b.data(),b.size()});
    completeRawCalculatedRows(m_ui->HF_table_2,m_naExtraValues,false,{a.data(),a.size()});
    applyOrdinaryCalculatedRows(m_ui->HF_table,m_ui->HF_table_2,naEvidence,nullptr);
    m_summaryTab->updatePartialOrdinaryRows(ordinaryReceivedRows(m_ui->HF_table,m_ui->HF_table_2,
      {b.data(),b.size()},{a.data(),a.size()}));
    updateOrdinaryFaultText(m_ui->raw,m_summaryTab,naEvidence,nullptr);
    m_ui->raw->setProperty("sessionRawHasLayout",true);
    return;
  }
  if(!data)return; // no complete sample for this session yet
  restorePartialLamps(this);
  IaMemsService::instance()->clearPartialDiagnostic(true,&naEvidence);
  m_ui->m_idleBypassPosBar_2->resetFormat();
  updateGaugeTestAvailability(this,controlsConnected,&controlEvidence,controlData);
  // Passive display and diagnostic decoding follow the negotiated family.
  const bool naIdentified=naEvidence.readingProfile().documented!=nullptr;
  if(!naIdentified||m_ui->raw->property("sessionRawOfflineSnapshot").toBool())restoreNaPages();
  m_ui->raw->setProperty("sessionRawOfflineSnapshot",false);
  // Reset the previous sample, without hiding any result cell.
  for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2})completeRawCalculatedRows(grid,m_naExtraValues,true);
  // A complete current sample has already passed getData() and the partial
  // frame branch above. Its ordinary measurements do not depend on D1,
  // profile recognition or an additional raw-frame capture.
  const bool measurementValid=data!=nullptr;
  // Restore the ordinary-family gauge paths on return from a structured session.
  for(QObject *g:{static_cast<QObject*>(m_ui->m_throttle_pos),static_cast<QObject*>(m_ui->m_idle_position),
                  static_cast<QObject*>(m_ui->e_idle_error)}){
      g->setProperty("sessionCorrectionValue",QVariant());
      g->setProperty("sessionGaugeTitle",QVariant());
      g->setProperty("sessionGaugeMin",QVariant());
      g->setProperty("sessionGaugeMax",QVariant());
      g->setProperty("session219Unit",QVariant());
  }
  for(QObject *g:{static_cast<QObject*>(m_ui->m_revCounter),static_cast<QObject*>(m_ui->m_mapGauge),
                  static_cast<QObject*>(m_ui->m_battery),static_cast<QObject*>(m_ui->m_lambda_voltage),
                  static_cast<QObject*>(m_ui->m_throttle_pos),static_cast<QObject*>(m_ui->m_idle_position),
                  static_cast<QObject*>(m_ui->m_ignition_advance)})
      g->setProperty("session220Unavailable",false);
  for(QObject *g:{static_cast<QObject*>(m_ui->e_idle_error),static_cast<QObject*>(m_ui->e_ignition_advance),
                  static_cast<QObject*>(m_ui->e_lambda),static_cast<QObject*>(m_ui->m_revCounter_exhaust)})
      g->setProperty("session220Unavailable",false);
  for(QObject *g:{static_cast<QObject*>(m_ui->m_short_term_correction),static_cast<QObject*>(m_ui->e_short_term_fuel_trim)}){
      g->setProperty("sessionGaugeTitle",QVariant());
      g->setProperty("sessionGaugeMin",QVariant());
      g->setProperty("sessionGaugeMax",QVariant());
      g->setProperty("session220Unavailable",false);
  }
  const auto lambdaReading=Mems219::correctionReading(naEvidence,true,data->short_term_fuel_trim);
  const bool lambdaAvailable=Mems219::correctionDisplayable(lambdaReading);
  const bool lambdaHistorical=lambdaReading.kind==Mems219::CorrectionKind::Historical;
  const bool lambdaRaw=lambdaReading.kind==Mems219::CorrectionKind::Unqualified;
  for(QObject *g:{static_cast<QObject*>(m_ui->m_short_term_correction),static_cast<QObject*>(m_ui->e_short_term_fuel_trim)}){
      g->setProperty("sessionCorrectionHistorical",lambdaHistorical);
      g->setProperty("sessionCorrectionValue",lambdaAvailable?QVariant(lambdaReading.value):QVariant());
      if(lambdaRaw){
          g->setProperty("sessionGaugeMin",0);
          g->setProperty("sessionGaugeMax",255);
      }
  }
  m_ui->m_short_term_correction->setProperty("session220Unavailable",!lambdaAvailable);
  m_ui->m_short_term_correction->setProperty("session219Unit",MemsCorrection::unit(lambdaReading,true));
  m_ui->m_waterTempGauge->setProperty("session220Unavailable",!measurementValid||!Mems219::temperatureAvailable(data->coolant_temp));
  m_ui->m_airTempGauge->setProperty("session220Unavailable",!measurementValid||!Mems219::temperatureAvailable(data->intake_air_temp));
  const auto naMeasurements=Mems16Na::receivedMeasurements(naEvidence,data);
  const auto settingsFrame80=Mems217::frame80(naEvidence);
  const auto settingsFrame7d=Mems217::frame7d(naEvidence);
  using SettingsLamp=MemsPartial::Lamp;
  const bool settingsIacKnown=Mems217::present(settingsFrame80,18)||measurementValid;
  const bool settingsLambdaKnown=Mems217::present(settingsFrame7d,9)?
      settingsFrame7d.bytes[9]<=1:measurementValid&&data->lambda_sensor_status<=1;
  const unsigned settingsIac=Mems217::present(settingsFrame80,18)?settingsFrame80.bytes[18]:data->iac_position;
  const unsigned settingsLambda=Mems217::present(settingsFrame7d,9)?settingsFrame7d.bytes[9]:data->lambda_sensor_status;
  updateSettingsStateIndicators(this,
      settingsIacKnown?(settingsIac==0?SettingsLamp::On:SettingsLamp::Off):SettingsLamp::Unknown,
      settingsLambdaKnown?(settingsLambda==1?SettingsLamp::On:SettingsLamp::Off):SettingsLamp::Unknown,
      measurementValid?(data->idle_switch==0?SettingsLamp::On:SettingsLamp::Off):SettingsLamp::Unknown,
      measurementValid?(data->closed_loop!=0?SettingsLamp::On:SettingsLamp::Off):SettingsLamp::Unknown);
  // The header explains the active decoding without sending a new command.
  if(sampleFamily==MemsEcuFamily::Rosco13_16) {
    if(!m_naIdentityTipActive) {
      m_naIdentityTipOriginal=m_ui->m_ecuIdLabel->toolTip();
      m_naIdentityTipActive=true;
    }
    QString tip=naIdentified?
      I18n::text(29049)+QStringLiteral(" : ")+QString::fromLatin1(naEvidence.identifiedProfile()->firmware)+
      QStringLiteral("\n")+I18n::text(29050):I18n::text(29070);
    if(!measurementValid)tip+=QStringLiteral("\n")+I18n::text(29048);
    if(m_ui->m_ecuIdLabel->toolTip()!=tip)m_ui->m_ecuIdLabel->setToolTip(tip);
  } else clearNaIdentityStatus();
  const quint8 fault0=naIdentified?Mems16Na::receivedDtc(naEvidence,Mems16Na::Group::Dtc0,data).faultBits:data->dtc0;
  const quint8 fault1=naIdentified?Mems16Na::receivedDtc(naEvidence,Mems16Na::Group::Dtc1,data).faultBits:data->dtc1;
  const bool knownDtc2=!naIdentified&&MemsExtendedDtc::dtc2Known(naEvidence.firmwareName().c_str());
  const auto genericDtc2=MemsExtendedDtc::diagnosticDtc2(&naEvidence,data->dtc2);
  // Keep raw-bit alerts on previously unqualified profiles, with neutral labels.
  // Confirmed profiles retain their existing fault mask and raw data display.
  quint8 fault2=naIdentified?Mems16Na::receivedDtc(naEvidence,Mems16Na::Group::Dtc2,data).faultBits:
      knownDtc2?genericDtc2.faults:genericDtc2.raw;
  const auto d3=naEvidence.extendedDtc(3,data->dtc3);
  const auto d4=naEvidence.extendedDtc(4,data->dtc4);
  const quint8 receivedFault2=fault2;
  const bool syncProfile=MemsExtendedDtc::sync19(naEvidence.firmwareName().c_str());
  // DTC3 synchronization shares existing row 21: no duplicate warning.
  if(syncProfile){
    if(!knownDtc2)fault2&=quint8(~0x10);
    if(d3.faults&1)fault2|=0x10;
  }
  const unsigned extraFaults=updateAdditionalErrors(this,true,&naEvidence,fault0,fault1,receivedFault2,data->dtc0,data->dtc1,data->dtc2,data->dtc3,data->dtc4,data->dtc5,data);
  applyOrdinaryFaultLabels(naEvidence);
  m_summaryTab->updateData(data,&naEvidence);
  if (m_diagnosticPanel) m_diagnosticPanel->updateData(data,&naEvidence);
  if(naIdentified && m_diagnosticPanel)
    IaMemsService::instance()->setNaDiagnostic(naEvidence,*data,m_diagnosticPanel->naDiagnosticReport());
  else {
    IaMemsService::instance()->clearNaDiagnostic(true);
    if(m_diagnosticPanel)IaMemsService::instance()->setOrdinaryDiagnosticReport(m_diagnosticPanel->receivedDiagnosticReport());
    IaMemsService::instance()->setOrdinaryDtcEvidence(naEvidence,data,
      MemsPartial::name(sampleFamily==MemsEcuFamily::Mems19));
  }
  int corrected_iac = (data->iac_position > IAC_MAXIMUM) ? IAC_MAXIMUM : data->iac_position;
  const double ignitionAdvanceDeg = static_cast<double>(data->ignition_advance) * 0.5 - 24.0;
  const auto ignitionAdjustment=Mems219::ordinaryIgnitionAdjustment(naEvidence,data);
/*   float corrected_throttle = ((data->throttle_pot * 0.02) > 5.0) ? 5.0 : data->throttle_pot; */

  if(testAllowed!=m_actuatorTestsEnabled)setActuatorTestsEnabled(testAllowed);
  if(!testAllowed)setActuatorsOffEnabled(false);
  setAdjustmentsEnabled(adjustmentsAllowed);
//  m_ui->m_throttlePotVolts->setText(QString::number(data->throttle_pot, 'f', 2) + "V");
 m_ui->m_idleBypassPosBar_2->setValue((float)corrected_iac / (float)IAC_MAXIMUM * 100);
 // m_ui->m_idle_base_pos->setValue(data->idle_base_pos);
//  m_ui->m_iacPositionSteps->setText(QString::number(data->iac_position));
 m_ui->m_short_term_correction->setValue(lambdaAvailable?lambdaReading.value:0);
 m_ui->m_revCounter->setValue(data->engine_rpm);
 m_ui->m_revCounter_exhaust->setValue(data->engine_rpm);
 if (((data->idle_switch) != 0) || ((data->uk3) != 16))
    {m_ui->e_idle_error->setValue(0);}
	else if ((data->idle_error)>=200)
	{m_ui->e_idle_error->setValue(200);}
    else
    {m_ui->e_idle_error->setValue(data->idle_error);}
 m_ui->e_ignition_advance->setValue(ignitionAdvanceDeg);
 m_ui->e_short_term_fuel_trim->setValue(lambdaAvailable?lambdaReading.value:0);
 m_ui->e_lambda->setValue(data->lambda_voltage * 5);
 m_ui->m_throttle_pos->setValue(round(Mems219::throttleVoltagePercent(data->throttle_pot,naIdentified)));
 m_ui->m_idle_position->setValue(round((float)corrected_iac / (float)IAC_MAXIMUM * 100));
 m_ui->m_battery->setValue(data->battery_voltage / 10.0);
 m_ui->m_mapGauge->setValue(data->map_kpa);
 m_ui->m_ignition_advance->setValue(ignitionAdvanceDeg);
 m_ui->m_waterTempGauge->setValue(convertTemperature(data->coolant_temp));
 m_ui->m_airTempGauge->setValue(convertTemperature(data->intake_air_temp));
 m_ui->m_faultLedCTS->setChecked((fault0 & 0x01) != 0);
 m_ui->m_faultLedATS->setChecked((fault0 & 0x02) != 0);
 m_ui->m_faultLed03->setChecked((fault0 & 0x04) != 0);
 m_ui->m_faultLed04->setChecked((fault0 & 0x08) != 0);
 m_ui->m_faultLed05->setChecked((fault0 & 0x10) != 0);
 m_ui->m_faultLedFTS->setChecked((fault0 & 0x20) != 0);
 m_ui->m_faultLed07->setChecked((fault0 & 0x40) != 0);
 m_ui->m_faultLed08->setChecked((fault0 & 0x80) != 0);
 m_ui->m_faultLed09->setChecked((fault1 & 0x01) != 0);
 m_ui->m_faultLedFuelPump->setChecked((fault1 & 0x02) != 0);
 m_ui->m_faultLedFuelPumpSupply->setChecked((fault1 & 0x04) != 0);
 m_ui->m_faultLed12->setChecked((fault1 & 0x08) != 0);
 m_ui->m_faultLedPurge->setChecked((fault1 & 0x10) != 0);
 m_ui->m_faultLedMap->setChecked((fault1 & 0x20) != 0);
 m_ui->m_faultLed15->setChecked((fault1 & 0x40) != 0);
 m_ui->m_faultLedTps->setChecked((fault1 & 0x80) != 0);
 m_ui->m_faultLedTpsSupply->setChecked((fault2 & 0x01) != 0);
 m_ui->m_faultLed18->setChecked((fault2 & 0x02) != 0);
 m_ui->m_faultLedLambdaCircuit->setChecked((fault2 & 0x04) != 0);
 m_ui->m_faultLedLambdaSupply->setChecked((fault2 & 0x08) != 0);
 m_ui->m_faultLed21->setChecked((fault2 & 0x10) != 0);
 m_ui->m_faultLed22->setChecked((fault2 & 0x20) != 0);
 m_ui->m_faultLed23->setChecked((fault2 & 0x40) != 0);
 m_ui->m_faultLed24->setChecked((fault2 & 0x80) != 0);

  // Preserve the existing engine lamp mask. Alert independently on all
  // received DTC groups, including partial pairs and newly received DTC3.
  const quint32 dtc4Flags=((d4.faults&1u)?0x01000000u:0u)|((d4.faults&2u)?0x80000000u:0u);
  const quint32 currentFaultMask=(quint32)fault0|((quint32)fault1<<8)|
      ((quint32)fault2<<16)|(quint32(extraFaults)<<24)|dtc4Flags;
  if(m_faultAlertHistory.observe(naEvidence,data)){
    notifyNewEcuFault();
  }

 m_ui->m_RPMSensor->setChecked(measurementValid && (data->uk3) != 0);
 m_ui->m_LambdaSensor->setChecked(naIdentified?
    naMeasurements.lambdaFault.availability==Mems16Na::Availability::Available&&naMeasurements.lambdaFault.calculated:
    (data->lambda_sensor_status)!=1);
 // 7D/1F: indicate the maximum received learning count, not a reset fault.
 const auto &learnFrame=naEvidence.extended7d();
 const bool learnKnown=naIdentified||Mems220::profile19(naEvidence);
 const unsigned learnCount=MemsPartial::present(learnFrame,31)?learnFrame[31]:data->uk1C;
 setPartialLamp(m_ui->m_JackCount,!learnKnown?MemsPartial::Lamp::Unknown:learnCount==255?MemsPartial::Lamp::On:MemsPartial::Lamp::Off);
 if(!naIdentified&&!Mems220::profile19(naEvidence)){
   m_ui->m_JackCountLabel->setText(I18n::text(29033)+QStringLiteral(" : ")+
     I18n::text(29063).arg(learnCount));
   m_ui->m_JackCountLabel->setToolTip(I18n::text(2972308));
 }
 m_ui->m_LambdaMax->setChecked(measurementValid && (data->lambda_voltage)>=200);
    if (measurementValid && data->lambda_voltage>=200)
	{
		emit LambdaMaxOnce();
	}
 m_ui->m_LambdaMin->setChecked(measurementValid && (data->lambda_voltage)==0);
	if (measurementValid && data->lambda_voltage==0)
	{
		emit LambdaMinOnce();
	}
 m_ui->m_IACMin->setChecked(measurementValid && (data->iac_position)==0);
    // The historical recorded anomaly criterion is not validated for NA.
	if (!naIdentified && data->engine_rpm>0 && (data->iac_position==0) && (data->idle_error>=50) && (data->idle_switch==0) && (data->uk3!=0))
	{
		emit IACMinOnce();
	}
    if (currentFaultMask != 0)
    {
      m_ui->m_engine_error->setChecked(true);
    }
    else
    {
	  m_ui->m_engine_error->setChecked(false);
    }
    if ((data->idle_switch)!= 0)
    {
      m_ui->m_idleSwitchLed->setChecked(false);
    }
    else
    {
      m_ui->m_idleSwitchLed->setChecked(true);
    }
    if ((data->closed_loop)!= 0)
    {
      m_ui->m_closedLoopLed->setChecked(true);
    }
    else
    {
      m_ui->m_closedLoopLed->setChecked(false);
    }
 /* m_ui->rpm_lcd->display(data->engine_rpm);
 m_ui->watertemp_lcd->display(data->coolant_temp);
 m_ui->ambientair_lcd->display(data->ambient_temp);
 m_ui->intakeair_lcd->display(data->intake_air_temp);
 m_ui->fuel_temp_lcd->display(data->fuel_temp);
 m_ui->map_lcd->display(data->map_kpa);
 m_ui->voltage_lcd->display(data->battery_voltage);
 m_ui->throttlepot_lcd->display(data->throttle_pot);
 m_ui->idleswitch_lcd->display(data->idle_switch);
 m_ui->unknown1_lcd->display(data->uk1);
 m_ui->park_lcd->display(data->park_neutral_switch);
 m_ui->fcodes_lcd->display(data->fault_codes);
 m_ui->idlesetpoint_lcd->display(data->idle_set_point);
 m_ui->idlehot_lcd->display(data->idle_hot);
 m_ui->unknown4_lcd->display(data->uk2);
 m_ui->iac_lcd->display(data->iac_position);
 m_ui->idlespeeddev_lcd->display(data->idle_error);
 m_ui->ignadvanceoffset_lcd->display(data->ignition_advance_offset);
 m_ui->ignadvance_lcd->display(data->ignition_advance);
 m_ui->coiltime_lcd->display(data->coil_time);
 m_ui->unknown6_lcd->display(data->uk3);
 m_ui->unknown7_lcd->display(data->uk4);
 m_ui->unknown8_lcd->display(data->uk5);
 //*************************************
 m_ui->ignitionswitch_lcd->display(data->ignition_switch);
 m_ui->throttle_angle_lcd->display(data->throttle_angle);
 m_ui->unknown11_lcd->display(data->uk6);
 m_ui->air_fuel_lcd->display(data->air_fuel_ratio);
 m_ui->faultcode0_lcd->display(data->dtc2);
 m_ui->lambda_voltage_lcd->display(data->lambda_voltage * 1);
 m_ui->lambda_frequency_lcd->display(data->lambda_sensor_frequency);
 m_ui->lambda_dutycycle_lcd->display(data->lambda_sensor_dutycycle);
 m_ui->lambda_status_lcd->display(data->lambda_sensor_status);
 m_ui->closed_loop_lcd->display(data->closed_loop);
 m_ui->longterm_fuel_lcd->display(data->long_term_fuel_trim);
 m_ui->shortterm_fuel_lcd->display(data->short_term_fuel_trim);
 m_ui->carboncanister_lcd->display(data->carbon_canister_dutycycle);
 m_ui->faultcode1_lcd->display(data->dtc3);
 m_ui->idle_base_lcd->display(data->idle_base_pos);
 m_ui->unknown15_lcd->display(data->uk7);
 m_ui->unknown16_lcd->display(data->dtc4);
 m_ui->ignadvance2_lcd->display(data->ignition_advance2);
 m_ui->unknown18_lcd->display(data->idle_speed_offset);
 m_ui->idleerror2_lcd->display(data->idle_error2);
 m_ui->unknown20_lcd->display(data->uk10);
 m_ui->faultcode4_lcd->display(data->dtc5);
 m_ui->unknown22_lcd->display(data->uk11);
 m_ui->unknown23_lcd->display(data->uk12);
 m_ui->unknown24_lcd->display(data->uk13);
 m_ui->unknown25_lcd->display(data->uk14);
 m_ui->unknown26_lcd->display(data->uk15);
 m_ui->unknown27_lcd->display(data->uk16);
 m_ui->unknown28_lcd->display(data->uk1A);
 m_ui->unknown29_lcd->display(data->uk1B);
 m_ui->unknown30_lcd->display(data->uk1C);
 m_ui->m_rpm_2->setText(QString::number(data->engine_rpm));
 m_ui->m_waterT_2->setText(QString::number(convertTemperature(data->coolant_temp)));
 m_ui->m_ambientT_2->setText(QString::number(convertTemperature(data->ambient_temp)));
 m_ui->m_airT_2->setText(QString::number(convertTemperature(data->intake_air_temp)));
 m_ui->m_fuelT_2->setText(QString::number(data->fuel_temp));
 m_ui->m_map_2->setText(QString::number(data->map_kpa));
 m_ui->m_voltage_2->setText(QString::number(data->battery_voltage));
 m_ui->m_throttlepot_2->setText(QString::number(data->throttle_pot));
 m_ui->m_idleswitch_2->setText(QString::number(data->idle_switch));
 m_ui->m_uk1_2->setText(QString::number(data->uk1));
 m_ui->m_park_2->setText(QString::number(data->park_neutral_switch));
 m_ui->m_fcodes_2->setText(QString::number(data->fault_codes));
 m_ui->m_idlesetpoint_2->setText(QString::number(data->idle_set_point));
 m_ui->m_uk4_2->setText(QString::number(data->uk2));
 m_ui->m_iacpos_2->setText(QString::number(data->iac_position));
 m_ui->m_idlespeeddev_2->setText(QString::number(data->idle_error));
 m_ui->m_ignadvanceoffset_2->setText(QString::number(data->ignition_advance_offset));
 m_ui->m_ignadvance_2->setText(QString::number(data->ignition_advance));
 // The raw frame field above must not overwrite the degree-valued gauge.
 m_ui->m_coiltime_2->setText(QString::number(data->coil_time));
 m_ui->m_uk6_2->setText(QString::number(data->uk3));
 m_ui->m_uk7_2->setText(QString::number(data->uk4));
 m_ui->m_uk8_2->setText(QString::number(data->uk5));

 m_ui->m_ignitionswitch_2->setText(QString::number(data->ignition_switch));
 m_ui->m_throttleangle_2->setText(QString::number(data->throttle_angle));

 m_ui->m_uk11_2->setText(QString::number(data->uk6));
 m_ui->m_airratio_2->setText(QString::number(data->air_fuel_ratio));
 m_ui->m_faultcode0_2->setText(QString::number(data->dtc2));
 m_ui->m_lambdavoltage_2->setText(QString::number(data->lambda_voltage * 1));
 m_ui->m_lambdafrequency_2->setText(QString::number(data->lambda_sensor_frequency));
 m_ui->m_lambdadutycycle_2->setText(QString::number(data->lambda_sensor_dutycycle));
 m_ui->m_lambdastatus_2->setText(QString::number(data->lambda_sensor_status));
 m_ui->m_closedloop_2->setText(QString::number(data->closed_loop));
 m_ui->m_longtermftrim_2->setText(QString::number(data->long_term_fuel_trim));
 m_ui->m_shorttermftrim_2->setText(QString::number(data->short_term_fuel_trim));
 m_ui->m_carbondutycycle_2->setText(QString::number(data->carbon_canister_dutycycle));
 m_ui->m_faultcode1_2->setText(QString::number(data->dtc3));
 m_ui->m_idlebase_2->setText(QString::number(data->idle_base_pos));
 m_ui->m_uk15_2->setText(QString::number(data->uk7));
 m_ui->m_uk16_2->setText(QString::number(data->dtc4));
 m_ui->m_ignadvance2_2->setText(QString::number(data->ignition_advance2));
 m_ui->m_uk18_2->setText(QString::number(data->idle_speed_offset));
 m_ui->m_idleerror2_2->setText(QString::number(data->idle_error2));
 m_ui->m_uk20_2->setText(QString::number(data->uk10));
 m_ui->m_faultcode4_2->setText(QString::number(data->dtc5));
 m_ui->m_uk22_2->setText(QString::number(data->uk11));
 m_ui->m_uk23_2->setText(QString::number(data->uk12));
 m_ui->m_uk24_2->setText(QString::number(data->uk13));
 m_ui->m_uk25_2->setText(QString::number(data->uk14));
 m_ui->m_uk26_2->setText(QString::number(data->uk15));
 m_ui->m_uk27_2->setText(QString::number(data->uk16));
 m_ui->m_uk28_2->setText(QString::number(data->uk1A));
 m_ui->m_uk29_2->setText(QString::number(data->uk1B));
 m_ui->m_uk30_2->setText(QString::number(data->uk1C)); */

 // m_ui->e_lambdavoltage_lcd->display(data->lambda_voltage * 4) ;
 // Both paths display the shared injection reading; this flag concerns the
 // historical hot-idle scale and must not be extended by injection-only proof.
 const bool injectionProfile=Mems217::ordinary19(naEvidence)||Mems217::injectionProfile(naEvidence);
 const auto frame7d=Mems217::frame7d(naEvidence);
 const auto frame80=Mems217::frame80(naEvidence);
 const auto injectionReading=Mems219::correctionReading(naEvidence,false,data->long_term_fuel_trim);
 m_ui->emi_shorttermftrim->setText(I18n::text(2971701));
 if(auto *unit=findChild<QLabel*>(QStringLiteral("session217InjectionUnit")))
     unit->setText(MemsCorrection::unit(injectionReading,false));
 m_ui->e_short_term_fuel_trim->setProperty("session217LambdaCorrection",
     Mems217::lambdaConversionProfile(naEvidence));
 m_ui->e_short_term_fuel_trim->setProperty("session217LambdaUnavailable",!lambdaAvailable);
 if(injectionProfile) {
     m_ui->e_FuelTrim_lcd->display(MemsCorrection::number(injectionReading));
     m_ui->emi_idledecay->setText(I18n::text(2971704));
     // The complete sample contains the same received bytes even without
     // a secondary frame capture. Combined idle-amplitude consistency is
     // not a prerequisite for the independent signed adjustment reading.
     m_ui->e_IdleDecay_lcd->display(Mems217::present(frame80,16)?int(frame80.bytes[16]):int(data->idle_hot));
     m_ui->e_IdleSpeed_lcd->display(Mems217::idleRpm(Mems217::present(frame7d,19)?frame7d.bytes[19]:data->idle_speed_offset));
 } else {
     m_ui->emi_idledecay->setText(I18n::text(2022));
     m_ui->e_FuelTrim_lcd->display(MemsCorrection::number(injectionReading));
     m_ui->e_IdleDecay_lcd->display(data->idle_hot - 35);
     m_ui->e_IdleSpeed_lcd->display((data->idle_speed_offset - 128) * 25);
 }
 m_ui->e_IgnitionAdvance_lcd->display(ignitionAdjustment.availability==Mems16Na::Availability::Available&&
     ignitionAdjustment.minHalfDegrees==ignitionAdjustment.maxHalfDegrees?
     QString::number(ignitionAdjustment.minHalfDegrees*0.5,'f',1):QStringLiteral("--"));
//  m_ui->m_fuel_trim->setText(QString::number(data->short_term_fuel_trim, 'f', 1));
 // m_ui->shorttimefueltrim_lcd->display(data->short_term_fuel_trim);

 m_ui->m_long_trim_label->setText(I18n::text(2971701));
 m_ui->m_long_trim->setText(MemsCorrection::compact(injectionReading,false));
 m_ui->m_lambda_voltage->setValue(data->lambda_voltage * 5);
 // m_ui->m_idlehot_2->setText(QString::number(data->idle_hot));

 m_ui->m_7D_01->setText(QString::number(data->ignition_switch));
 if ((data->ignition_switch)!= 0)
    {m_ui->r_7D_01->setText(I18n::text(7019) /* EN: On */);}
    else
    {m_ui->r_7D_01->setText(I18n::text(7020) /* EN: Off */);}
 m_ui->m_7D_02->setText(QString::number(data->throttle_angle));
 m_ui->r_7D_02->setText(QString::number(Mems219::ordinaryThrottleDeg(naEvidence,data->throttle_angle),'f',1)+QStringLiteral(" °"));
 m_ui->m_7D_03->setText(QString::number(data->uk6));
 if(MemsExtendedDtc::short13(naEvidence.firmwareName().c_str())){
    rememberNaLabel(m_ui->label_0x03);
    m_ui->label_0x03->setText(I18n::text(2972312));
    m_ui->label_0x03->setToolTip(I18n::text(2972313));
    const auto &b=naEvidence.extended7d();
    m_ui->m_7D_03->setText(MemsPartial::present(b,3)?QString::number(b[3]):QString::number(data->uk6));
 }
 m_ui->m_7D_04->setText(QString::number(data->air_fuel_ratio));
 m_ui->r_7D_04->setText(QString::number(data->air_fuel_ratio / 10.0) + " AFR");
 m_ui->m_7D_05->setText(QString::number(data->dtc2));
   if ((data->dtc2)!= 0)
    {m_ui->r_7D_05->setText(I18n::text(7021) /* EN: FAULTS */);}
    else
    {m_ui->r_7D_05->setText(I18n::text(7022) /* EN: no fault */);} 
 if(!naIdentified){m_ui->m_7D_05->setText(MemsExtendedDtc::diagnosticDtc2Raw(&naEvidence,data->dtc2));m_ui->r_7D_05->setText(MemsExtendedDtc::diagnosticDtc2Text(&naEvidence,data->dtc2));}
 m_ui->m_7D_06->setText(QString::number(data->lambda_voltage));
 m_ui->r_7D_06->setText(QString::number(data->lambda_voltage * 5) + " mV" );
 m_ui->m_7D_07->setText(QString::number(data->lambda_sensor_frequency));
 m_ui->m_7D_08->setText(QString::number(data->lambda_sensor_dutycycle));
 if(auto *out=m_naExtraValues.value(m_ui->m_7D_08,nullptr))out->setText(data->lambda_sensor_dutycycle<=100?QString::number(data->lambda_sensor_dutycycle)+QStringLiteral(" %"):QStringLiteral("--"));
 m_ui->m_7D_09->setText(QString::number(data->lambda_sensor_status));
 if ((data->lambda_sensor_status)!= 1)
    {m_ui->r_7D_09->setText(I18n::text(7023) /* EN: SENSOR FAULT */);}
    else
    {m_ui->r_7D_09->setText(I18n::text(7024) /* EN: Sensor OK */);} 
 m_ui->m_7D_0A->setText(QString::number(data->closed_loop));
 if ((data->closed_loop)!= 0)
    {m_ui->r_7D_0A->setText(I18n::text(7025) /* EN: Closed loop */);}
    else
    {m_ui->r_7D_0A->setText(I18n::text(7026) /* EN: Open loop */);} 
 m_ui->m_7D_0B->setText(Mems217::present(frame7d,11)?QString::number(frame7d.bytes[11]):QString::number(data->long_term_fuel_trim));
 m_ui->r_7D_0B->setText(MemsCorrection::detail(injectionReading,false));
 m_ui->m_7D_0C->setText(Mems217::present(frame7d,12)?QString::number(frame7d.bytes[12]):QString::number(data->short_term_fuel_trim));
 m_ui->r_7D_0C->setText(MemsCorrection::detail(lambdaReading,true));
 m_ui->m_7D_0D->setText(QString::number(data->carbon_canister_dutycycle));
 m_ui->r_7D_0D->setText(QString::number(data->carbon_canister_dutycycle) + "%");
 m_ui->m_7D_0E->setText(MemsExtendedDtc::raw(&naEvidence,3,data->dtc3));
 m_ui->r_7D_0E->setText(MemsExtendedDtc::text(&naEvidence,3,data->dtc3));  
 m_ui->m_7D_0F->setText(QString::number(data->idle_base_pos));
 // Preserve the historical value; only the qualified decoder assigns a physical unit.
 m_ui->r_7D_0F->setText(QString::number(data->idle_base_pos));
 m_ui->m_7D_10->setText(MemsExtendedDtc::raw(&naEvidence,6,data->uk7));
 m_ui->r_7D_10->setText(MemsExtendedDtc::text(&naEvidence,6,data->uk7)); 
 m_ui->m_7D_11->setText(MemsExtendedDtc::raw(&naEvidence,4,data->dtc4));
 m_ui->r_7D_11->setText(MemsExtendedDtc::text(&naEvidence,4,data->dtc4)); 
 m_ui->m_7D_12->setText(QString::number(data->ignition_advance2));
 m_ui->r_7D_12->setText(Mems220::ignitionAdjustmentText(ignitionAdjustment));
 m_ui->m_7D_13->setText(QString::number(data->idle_speed_offset));
 m_ui->r_7D_13->setText(QString::number((data->idle_speed_offset - 128) * 25) + " RPM");
 // m_ui->m_7D_14->setText(QString::number(data->idle_error2));
 const int raw7d1415 = LegacyHotIdle::raw(data->idle_error2,data->uk10);
 const int idleErrorHotCorrected = LegacyHotIdle::corrected(raw7d1415,data->idle_hot);
 m_ui->m_7D_15->setText(QString::number(raw7d1415));
 m_ui->m_7D_15->setToolTip(I18n::text(7033));
 // Keep the historical calculated convention out of the received column.
 // Qualified NA/1.9 presentation below may replace this interpretation.
 if(auto *out=m_naExtraValues.value(m_ui->m_7D_15,nullptr)){
   out->setText(QString::number(idleErrorHotCorrected)+QStringLiteral(" RPM"));
   out->show();
 }
 m_ui->m_7D_16->setText(MemsExtendedDtc::raw(&naEvidence,5,data->dtc5));
 m_ui->r_7D_16->setText(MemsExtendedDtc::text(&naEvidence,5,data->dtc5)); 
 m_ui->m_7D_17->setText(QString::number(data->uk11));
 m_ui->m_7D_18->setText(QString::number(data->uk12));
 m_ui->m_7D_19->setText(QString::number(data->uk13));
 m_ui->m_7D_1A->setText(QString::number(data->uk14));
 m_ui->m_7D_1B->setText(QString::number(data->uk15));
 m_ui->m_7D_1C->setText(QString::number(data->uk16));
 m_ui->m_7D_1D->setText(QString::number(data->uk1A));
 m_ui->m_7D_1E->setText(QString::number(data->uk1B));
 m_ui->m_7D_1F->setText(QString::number(data->uk1C));
 m_ui->m_7D_20->setText(Mems217::present(frame7d,32)?QString::number(frame7d.bytes[32]):QStringLiteral("--"));
 m_ui->r_7D_20->setText(QStringLiteral("--"));

 m_ui->m_80_01->setText(QString::number(data->engine_rpm));
 m_ui->r_80_01->setText(QString::number(data->engine_rpm) + " RPM");
 m_ui->m_80_03->setText(QString::number(data->coolant_temp));
 m_ui->r_80_03->setText(Mems219::temperatureAvailable(data->coolant_temp)?QString::number(Mems219::temperatureC(data->coolant_temp))+QStringLiteral(" °C"):I18n::text(29002));
 m_ui->m_80_04->setText(QString::number(data->ambient_temp));
 m_ui->r_80_04->setText(Mems219::temperatureAvailable(data->ambient_temp)?QString::number(Mems219::temperatureC(data->ambient_temp))+QStringLiteral(" °C"):I18n::text(29002));
 m_ui->m_80_05->setText(QString::number(data->intake_air_temp));
 m_ui->r_80_05->setText(Mems219::temperatureAvailable(data->intake_air_temp)?QString::number(Mems219::temperatureC(data->intake_air_temp))+QStringLiteral(" °C"):I18n::text(29002));
 m_ui->m_80_06->setText(QString::number(data->fuel_temp));
 m_ui->r_80_06->setText(Mems219::temperatureAvailable(data->fuel_temp)?QString::number(Mems219::temperatureC(data->fuel_temp))+QStringLiteral(" °C"):I18n::text(29002));
 m_ui->m_80_07->setText(QString::number(data->map_kpa));
 m_ui->r_80_07->setText(QString::number(data->map_kpa) + " kPa");
 m_ui->m_80_08->setText(QString::number(data->battery_voltage));
 m_ui->r_80_08->setText(QString::number(data->battery_voltage / 10.0) + " V");
 m_ui->m_80_09->setText(QString::number(data->throttle_pot));
 m_ui->r_80_09->setText(QString::number(Mems219::throttleVoltage(data->throttle_pot,naIdentified),'f',2) + " V");
 m_ui->m_80_0A->setText(QString::number(data->idle_switch));
  if ((data->idle_switch)!= 0)
    {m_ui->r_80_0A->setText(I18n::text(7036) /* EN: Off */);}
    else
    {m_ui->r_80_0A->setText(I18n::text(7037) /* EN: On */);}
 m_ui->m_80_0B->setText(QString::number(data->uk1));
  if ((data->uk1)!= 0)
    {m_ui->r_80_0B->setText(I18n::text(7038) /* EN: On */);}
    else
    {m_ui->r_80_0B->setText(I18n::text(7039) /* EN: Off */);}
 m_ui->m_80_0C->setText(QString::number(data->park_neutral_switch));
  if ((data->park_neutral_switch)!= 0)
    {m_ui->r_80_0C->setText(I18n::text(7040) /* EN: On */);}
    else
    {m_ui->r_80_0C->setText(I18n::text(7041) /* EN: Off */);} 
 m_ui->m_80_0D->setText(QString::number(data->dtc0));
  m_ui->r_80_0D->setText(Mems16Na::dtcText(naEvidence.identifiedProfile(),Mems16Na::Group::Dtc0,
      Mems16Na::receivedDtc(naEvidence,Mems16Na::Group::Dtc0,data)));
 m_ui->m_80_0E->setText(QString::number(data->dtc1));
  m_ui->r_80_0E->setText(Mems16Na::dtcText(naEvidence.identifiedProfile(),Mems16Na::Group::Dtc1,
      Mems16Na::receivedDtc(naEvidence,Mems16Na::Group::Dtc1,data)));
 m_ui->m_80_0F->setText(QString::number(data->idle_set_point));
 if(auto *out=m_naExtraValues.value(m_ui->m_80_0F,nullptr))out->setText(QString::number(data->idle_set_point)+QStringLiteral(" RPM"));
 m_ui->m_80_10->setText(QString::number(data->idle_hot));
 m_ui->r_80_10->setText(injectionProfile&&Mems217::present(frame80,16)?QString::number(frame80.bytes[16])+QStringLiteral(" ")+I18n::text(29065):QString::number(data->idle_hot - 35)+QStringLiteral(" ")+I18n::text(29065));
 m_ui->m_80_11->setText(QString::number(data->uk2));
 m_ui->m_80_12->setText(QString::number(data->iac_position));
 m_ui->r_80_12->setText(QString::number(data->iac_position)+QStringLiteral(" ")+I18n::text(29065));
 m_ui->m_80_13->setText(QString::number(data->idle_error));
 m_ui->r_80_13->setText(QString::number(data->idle_error) + " RPM");
 m_ui->m_80_15->setText(QString::number(data->ignition_advance_offset));
 m_ui->m_80_16->setText(QString::number(data->ignition_advance));
 m_ui->r_80_16->setText(QString::number(ignitionAdvanceDeg, 'f', 1) + "°");
 m_ui->m_80_17->setText(QString::number(data->coil_time));
 m_ui->r_80_17->setText(QString::number(data->coil_time * 0.002) + " ms");
 m_ui->m_80_19->setText(QString::number(data->uk3));
  if ((data->uk3)!= 0)
    {m_ui->r_80_19->setText(I18n::text(7046) /* EN: signal */);}
    else
    {m_ui->r_80_19->setText(I18n::text(7047) /* EN: NO SIGNAL */);}  
 m_ui->m_80_1A->setText(QString::number(data->uk4));
 m_ui->m_80_1B->setText(QString::number(data->uk5));

  if(naIdentified)showNaPages(naEvidence,false,data);
  else if(Mems220::hasReceivedFields(naEvidence,data)){
    const auto m=Mems220::decode(naEvidence,data);
    using namespace Mems16Na;
    rememberNaLabel(m_ui->m_JackCountLabel);
    m_ui->m_JackCountLabel->setText(I18n::text(29033)+QStringLiteral(" : ")+Mems220::displayed(m.learnCount,Mems220::count(m)));
    m_ui->m_JackCountLabel->setToolTip(I18n::text(2972308));
    auto extra=[&](QLabel *raw,QGridLayout *grid)->QLabel*{
      if(m_naExtraValues.contains(raw)){auto *label=m_naExtraValues.value(raw);label->show();return label;}
      const int index=grid->indexOf(raw);if(index<0)return nullptr;
      int row=0,col=0,rs=0,cs=0;grid->getItemPosition(index,&row,&col,&rs,&cs);
      if(grid->itemAtPosition(row,3))return qobject_cast<QLabel*>(grid->itemAtPosition(row,3)->widget());
      auto *label=new QLabel(raw->parentWidget());label->setObjectName(raw->objectName()+QStringLiteral("_naCalculated"));
      label->setFont(raw->font());label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
      grid->addWidget(label,row,3);m_naExtraValues.insert(raw,label);label->show();return label;
    };
    auto field=[&](QLabel *name,QLabel *raw,QLabel *out,int title,const Value &v,const QString &value,int help){
      rememberNaLabel(name);name->setText(I18n::text(title));name->setToolTip(I18n::text(help));
      name->setProperty("sessionRawStaticHelp",I18n::text(help));
      if(v.availability!=Availability::Missing){
        raw->setText(rawText(v));
        if(out)out->setText(Mems220::displayed(v,value));
      }
    };
    field(m_ui->label_80x0B,m_ui->m_80_0B,m_ui->r_80_0B,Mems220::pnTitle(naEvidence),m.dn,Mems220::pnState(naEvidence,m.dn),2972307);
    field(m_ui->label_80x0C,m_ui->m_80_0C,m_ui->r_80_0C,Mems220::acTitle(naEvidence),m.ac,Mems220::acState(naEvidence,m.ac),2972307);
    field(m_ui->label_80x1B,m_ui->m_80_1B,extra(m_ui->m_80_1B,m_ui->HF_table_2),29028,m.ignition80,Mems220::ignitionOffState(m.ignition80),2972307);
    field(m_ui->label_0x01,m_ui->m_7D_01,m_ui->r_7D_01,2972303,m.ignition7d,Mems220::ignitionOnState(m.ignition7d),2972307);
    field(m_ui->label_80x10,m_ui->m_80_10,m_ui->r_80_10,29025,m.hotPosition,steps(m.hotPosition),29054);
    field(m_ui->label_80x11,m_ui->m_80_11,extra(m_ui->m_80_11,m_ui->HF_table_2),29026,m.learnVoltage,Mems220::voltage(m),29054);
    field(m_ui->label_0x13,m_ui->m_7D_13,m_ui->r_7D_13,29024,m.idleCorrection,numeric(m.idleCorrection,0,QStringLiteral(" RPM")),29054);
    rememberNaLabel(m_ui->m_7D_15);m_ui->m_7D_15->setToolTip(QString());
    field(m_ui->label_0x15,m_ui->m_7D_15,extra(m_ui->m_7D_15,m_ui->HF_table),29031,m.idleError,Mems220::idleError(m),29043);
    QLabel *names[]={m_ui->label_0x17,m_ui->label_0x19,m_ui->label_0x1B,m_ui->label_0x1D};
    QLabel *lowNames[]={m_ui->label_0x18,m_ui->label_0x1A,m_ui->label_0x1C,m_ui->label_0x1E};
    QLabel *raws[]={m_ui->m_7D_17,m_ui->m_7D_19,m_ui->m_7D_1B,m_ui->m_7D_1D};
    QLabel *lows[]={m_ui->m_7D_18,m_ui->m_7D_1A,m_ui->m_7D_1C,m_ui->m_7D_1E};
    const auto b=Mems217::frame7d(naEvidence);
    for(int i=0;i<4;++i){
      rememberNaLabel(names[i]);rememberNaLabel(lowNames[i]);
      names[i]->setText(i==0?I18n::text(2972001):I18n::text(2972002).arg(i+1));
      lowNames[i]->setText(names[i]->text()+QStringLiteral(" (LSB)"));
      names[i]->setToolTip(I18n::text(2972004));lowNames[i]->setToolTip(I18n::text(2972004));
      const unsigned hi=23+2*i,lo=hi+1;
      if(Mems217::present(b,hi))raws[i]->setText(QString::number(b.bytes[hi]));
      if(Mems217::present(b,lo))lows[i]->setText(QString::number(b.bytes[lo]));
      const QString converted=m.references[i].availability==Availability::Available?Mems220::reference(m,unsigned(i)):QStringLiteral("--");
      if(auto *out=extra(lows[i],m_ui->HF_table))out->setText(converted);
      if(auto *out=extra(raws[i],m_ui->HF_table))out->setText(converted);
    }
    field(m_ui->label_0x1F,m_ui->m_7D_1F,extra(m_ui->m_7D_1F,m_ui->HF_table),29033,m.learnCount,Mems220::count(m),29054);
  }
  retainOrdinaryReferenceTitles(m_ui->HF_table,m_ui->HF_table_2);
  const auto &raw7d=naEvidence.extended7d();
  const auto &raw80=naEvidence.extended80();
  completeRawCalculatedRows(m_ui->HF_table,m_naExtraValues,false,
    raw7d.empty()?Mems217::frame7d(naEvidence):Mems16Na::Frame{raw7d.data(),raw7d.size()});
  completeRawCalculatedRows(m_ui->HF_table_2,m_naExtraValues,false,
    raw80.empty()?Mems217::frame80(naEvidence):Mems16Na::Frame{raw80.data(),raw80.size()});
  applyOrdinaryCalculatedRows(m_ui->HF_table,m_ui->HF_table_2,naEvidence,data);
  m_summaryTab->updatePartialOrdinaryRows(ordinaryReceivedRows(m_ui->HF_table,m_ui->HF_table_2,
    raw7d.empty()?Mems217::frame7d(naEvidence):Mems16Na::Frame{raw7d.data(),raw7d.size()},
    raw80.empty()?Mems217::frame80(naEvidence):Mems16Na::Frame{raw80.data(),raw80.size()}),false);
  updateOrdinaryFaultText(m_ui->raw,m_summaryTab,naEvidence,data);
  m_ui->raw->setProperty("sessionRawHasLayout",true);
}

/**
 * Opens the settings dialog, where the user may change the
 * serial device, timer interval, gauge settings, and
 * correction factors.
 */
void MainWindow::notifyNewEcuFault()
{
  // Preserve all qualified fault detection/baseline updates and visual
  // notification, even when the user has muted the audible alert.
  if(m_options->faultAlarmEnabled())QApplication::beep();
  QApplication::alert(this,3000);
}

void MainWindow::onEditOptionsClicked()
{
  // if the user doesn't cancel the options dialog...
  const auto previousUnits=m_options->getTemperatureUnits();
  const bool previousFaultAlarm=m_options->faultAlarmEnabled();
  if (m_options->exec() == QDialog::Accepted)
  {
    if (m_options->getThemeChanged() || m_options->getLanguageChanged())
    {
      // Options confirmed any active session before saving. Use the normal
      // shutdown path, then launch a single replacement after the event loop.
      qApp->setProperty("ecuRestartRequested", true);
      setProperty("ecuSkipExitConfirmation", true);
      close();
      qApp->quit();
      return;
    }

    if(m_options->defaultEcuChanged() && previousUnits==m_options->getTemperatureUnits() && !m_options->getSerialDeviceChanged()){
      refreshOfflineEcuPresentation();
      return;
    }
    // A sound-only change is immediate, including in an active session.
    // Do not reset gauges or reconnect the ECU for this preference.
    if(previousFaultAlarm!=m_options->faultAlarmEnabled() &&
       previousUnits==m_options->getTemperatureUnits() &&
       !m_options->getSerialDeviceChanged() && !m_options->defaultEcuChanged())return;
    if(!m_offlineEcu.isEmpty())clearOfflineEcuPresentation();
    TemperatureUnits tempUnits = m_options->getTemperatureUnits();
	LambdaScale LScale= m_options->getLambdaScale();
    QString tempUnitStr = m_tempUnitSuffix->value(tempUnits);

    int tempMin = m_tempRange->value(tempUnits).first;
    int tempMax = m_tempRange->value(tempUnits).second;
    int tempNominal = m_tempLimits->value(tempUnits).first;
    int tempCritical = m_tempLimits->value(tempUnits).second;
    int airtempMin = m_airtempRange->value(tempUnits).first;
    int airtempMax = m_airtempRange->value(tempUnits).second;
    int airtempNominal = m_airtempLimits->value(tempUnits).first;
    int airtempCritical = m_airtempLimits->value(tempUnits).second;

    m_ui->m_airTempGauge->setSuffix(tempUnitStr);
    m_ui->m_airTempGauge->setProperty("session219Unit",tempUnitStr);
    m_ui->m_airTempGauge->setProperty("session220Unavailable",true);
    m_ui->m_airTempGauge->setValue(airtempMin);
    m_ui->m_airTempGauge->setMaximum(airtempMax);
    m_ui->m_airTempGauge->setMinimum(airtempMin);
    m_ui->m_airTempGauge->setNominal(airtempNominal);
    m_ui->m_airTempGauge->setCritical(airtempCritical);
    m_ui->m_airTempGauge->repaint();

    m_ui->m_waterTempGauge->setSuffix(tempUnitStr);
    m_ui->m_waterTempGauge->setProperty("session219Unit",tempUnitStr);
    m_ui->m_waterTempGauge->setProperty("session220Unavailable",true);
    m_ui->m_waterTempGauge->setValue(tempMin);
    m_ui->m_waterTempGauge->setMaximum(tempMax);
    m_ui->m_waterTempGauge->setMinimum(tempMin);
    m_ui->m_waterTempGauge->setNominal(tempNominal);
    m_ui->m_waterTempGauge->setCritical(tempCritical);
    m_ui->m_waterTempGauge->repaint();

    // if the user changed the serial device name and/or the polling
    // interval, stop the timer, re-connect to the ECU (if neccessary),
    // and restart the timer
    if (m_options->getSerialDeviceChanged())
    {
      if (!m_reconnectPolicy.idle())
      {
        onDisconnectClicked();
      }
      m_mems->setSerialDevice(m_options->getSerialDeviceName());
    }
    refreshConnectionHeader();
    refreshOfflineEcuPresentation();
  }
}

/**
 * Responds to a 'close' event on the main window by first shutting down
 * the other thread.
 * @param event The event itself.
 */
void MainWindow::showEvent(QShowEvent* event)
{
  QMainWindow::showEvent(event);
  applyNativeTitleBar(this, qApp && qApp->property("ecuDarkTheme").toBool());

  if (!m_uiShellScheduled)
  {
    m_uiShellScheduled = true;
    // Normal startup already constructs the shell behind the splash.
    // Keep the standalone UI smoke-test and other callers working.
    if (!property("uiShellReady").toBool())
      QTimer::singleShot(0, this, [this]() { buildUiShell(this); });
  }
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
  QMainWindow::resizeEvent(event);
  resizeUiShell(this);
}

namespace {
enum FirmwareText { FirmwareMenu, FirmwareSave, FirmwareVerify, FirmwareConnect,
    FirmwareConfirm, FirmwareReading, FirmwareCancel, FirmwareBusy, FirmwareFailed,
    FirmwareSaved, FirmwareInvalid, FirmwareValid, FirmwareUnknown, FirmwareIO };
QString firmwareBackupText(FirmwareText entry)
{
    static const char *words[][8]={
      {"Firmware MEMS 2J","MEMS 2J firmware","MEMS 2J Firmware","Firmware MEMS 2J","Firmware MEMS 2J","Firmware MEMS 2J","MEMS 2J-firmware","MEMS 2J ファームウェア"},
      {"Sauvegarder la zone firmware…","Back up firmware region…","Firmware-Bereich sichern…","Guardar región de firmware…","Salva area firmware…","Guardar região do firmware…","Firmwaregebied opslaan…","ファームウェア領域を保存…"},
      {"Vérifier une sauvegarde…","Verify backup…","Sicherung prüfen…","Verificar copia…","Verifica backup…","Verificar cópia…","Back-up controleren…","バックアップを検証…"},
      {"Connectez un MEMS 2J en diagnostic normal.","Connect a MEMS 2J in normal diagnostics.","MEMS 2J im normalen Diagnosemodus verbinden.","Conecte un MEMS 2J en diagnóstico normal.","Collegare un MEMS 2J in diagnosi normale.","Ligue um MEMS 2J em diagnóstico normal.","Verbind een MEMS 2J in normale diagnose.","通常診断モードで MEMS 2J に接続してください。"},
      {"Moteur arrêté, contact et alimentation stables. Deux lectures de la zone code/calibration (128 Kio) peuvent durer plusieurs minutes. Ni EEPROM, ni bootloader, ni restauration ECU ne sont couverts. Continuer ?","Keep the engine stopped, ignition and supply stable. Two reads of the 128 KiB code/calibration region may take several minutes. EEPROM, bootloader and ECU restoration are not covered. Continue?","Motor aus, Zündung und Versorgung stabil halten. Zwei Lesevorgänge des 128-KiB-Code-/Kalibrierbereichs können mehrere Minuten dauern. EEPROM, Bootloader und ECU-Wiederherstellung sind nicht abgedeckt. Fortfahren?","Motor parado, contacto y alimentación estables. Dos lecturas de la región de código/calibración de 128 KiB pueden tardar minutos. No incluye EEPROM, bootloader ni restauración de ECU. ¿Continuar?","Motore fermo, quadro e alimentazione stabili. Due letture dell'area codice/calibrazione di 128 KiB possono richiedere minuti. EEPROM, bootloader e ripristino ECU esclusi. Continuare?","Motor parado, ignição e alimentação estáveis. Duas leituras da região de código/calibração de 128 KiB podem demorar minutos. Não inclui EEPROM, bootloader nem restauro da ECU. Continuar?","Motor uit, contact en voeding stabiel. Twee lezingen van 128 KiB code/kalibratie kunnen minuten duren. EEPROM, bootloader en ECU-herstel vallen hier niet onder. Doorgaan?","エンジン停止、イグニッションと電源を安定させてください。128 KiB のコード・校正領域の 2 回の読出しには数分かかります。EEPROM、ブートローダー、ECU の復元は対象外です。続行しますか？"},
      {"Lecture et comparaison des deux passages…","Reading and comparing both passes…","Zwei Lesevorgänge vergleichen…","Lectura y comparación de dos pasadas…","Lettura e confronto dei due passaggi…","Leitura e comparação das duas passagens…","Beide leesrondes lezen en vergelijken…","2 回の読出しを比較中…"},
      {"Annuler","Cancel","Abbrechen","Cancelar","Annulla","Cancelar","Annuleren","キャンセル"},
      {"Opération indisponible : vérifiez la connexion et les tests en cours.","Operation unavailable: check connection and running tests.","Vorgang nicht verfügbar: Verbindung und laufende Tests prüfen.","Operación no disponible: compruebe conexión y pruebas.","Operazione non disponibile: verificare connessione e test.","Operação indisponível: verifique a ligação e os testes.","Bewerking niet beschikbaar: controleer verbinding en tests.","接続と実行中のテストを確認してください。"},
      {"Sauvegarde interrompue, incomplète ou lectures différentes. Aucun nouveau fichier validé.","Backup interrupted, incomplete or reads differed. No new file validated.","Sicherung unterbrochen, unvollständig oder Leseergebnisse unterschiedlich. Keine neue Datei validiert.","Copia interrumpida, incompleta o lecturas distintas. No se validó ningún archivo nuevo.","Backup interrotto, incompleto o letture diverse. Nessun nuovo file convalidato.","Cópia interrompida, incompleta ou leituras diferentes. Nenhum novo ficheiro validado.","Back-up afgebroken, onvolledig of lezingen verschilden. Geen nieuw bestand gevalideerd.","バックアップ中断、不完全、または読出し不一致。新規ファイルは検証されていません。"},
      {"Sauvegarde enregistrée et relue : 128 Kio, deux lectures identiques.","Backup saved and read back: 128 KiB, two matching reads.","Sicherung gespeichert und erneut gelesen: 128 KiB, zwei identische Lesevorgänge.","Copia guardada y releída: 128 KiB, dos lecturas idénticas.","Backup salvato e riletto: 128 KiB, due letture identiche.","Cópia guardada e relida: 128 KiB, duas leituras idênticas.","Back-up opgeslagen en teruggelezen: 128 KiB, twee gelijke lezingen.","バックアップ保存・再読込済み：128 KiB、2 回の読出しが一致。"},
      {"Fichier invalide, incomplet ou empreinte incorrecte.","Invalid or incomplete file, or hash mismatch.","Ungültige/unvollständige Datei oder falscher Hash.","Archivo no válido, incompleto o huella incorrecta.","File non valido, incompleto o hash errato.","Ficheiro inválido, incompleto ou hash incorreto.","Ongeldig/onvolledig bestand of onjuiste hash.","ファイルが無効・不完全、またはハッシュ不一致。"},
      {"Intégrité du fichier vérifiée (128 Kio). Cela ne garantit ni son authenticité, ni sa compatibilité pour une réécriture ECU.","File integrity verified (128 KiB). This does not guarantee authenticity or compatibility for ECU programming.","Dateiintegrität geprüft (128 KiB). Authentizität und Eignung zur ECU-Programmierung sind nicht bestätigt.","Integridad del archivo verificada (128 KiB). No garantiza autenticidad ni compatibilidad para programar la ECU.","Integrità del file verificata (128 KiB). Non garantisce autenticità o compatibilità per la programmazione ECU.","Integridade do ficheiro verificada (128 KiB). Não garante autenticidade nem compatibilidade para programar a ECU.","Bestandsintegriteit gecontroleerd (128 KiB). Authenticiteit en geschiktheid voor ECU-programmering zijn niet bevestigd.","ファイル整合性を確認 (128 KiB)。真正性や ECU 書込みの互換性は保証されません。"},
      {"Identité non disponible","Identity unavailable","Identität nicht verfügbar","Identidad no disponible","Identità non disponibile","Identidade indisponível","Identiteit niet beschikbaar","識別情報なし"},
      {"Impossible d'enregistrer ou de vérifier le fichier.","Unable to save or verify the file.","Datei konnte nicht gespeichert oder geprüft werden.","No se pudo guardar o verificar el archivo.","Impossibile salvare o verificare il file.","Não foi possível guardar ou verificar o ficheiro.","Bestand kon niet worden opgeslagen of gecontroleerd.","ファイルの保存または検証に失敗しました。"}
    };
    const QString lang=I18n::language();
    const int column=lang=="en"?1:lang=="de"?2:lang=="es"?3:lang=="it"?4:lang=="pt"?5:lang=="nl"?6:lang=="ja"?7:0;
    return QString::fromUtf8(words[int(entry)][column]);
}
bool readFirmwareBackupFile(const QString &path,QByteArray *image,QString *identity)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly)&&file.size()<=Mems2JFirmwareBackup::maxFileSize()&&
        Mems2JFirmwareBackup::decode(file.read(Mems2JFirmwareBackup::maxFileSize()+1),image,identity);
}
}
void MainWindow::setupFirmwareBackupMenu()
{
    m_firmwareBackupMenu=new QMenu(m_ui->m_fileMenu);
    m_firmwareBackupMenu->setObjectName(QStringLiteral("mems2jFirmwareMenu"));
    m_ui->m_fileMenu->insertMenu(m_ui->m_exitAction,m_firmwareBackupMenu);
    m_firmwareBackupAction=m_firmwareBackupMenu->addAction(QString());
    m_firmwareBackupAction->setObjectName(QStringLiteral("mems2jFirmwareBackupAction"));
    m_firmwareVerifyAction=m_firmwareBackupMenu->addAction(QString());
    m_firmwareVerifyAction->setObjectName(QStringLiteral("mems2jFirmwareVerifyAction"));
    retranslateFirmwareBackupMenu();
    connect(m_firmwareBackupAction,&QAction::triggered,this,&MainWindow::startFirmwareBackup);
    connect(m_firmwareVerifyAction,&QAction::triggered,this,&MainWindow::verifyFirmwareBackup);
    connect(m_mems,&MEMSInterface::firmware2JBackupProgress,this,[this](quint64 token,int done,int total){
        if(token==m_firmwareBackupToken&&!m_firmwareBackupCancelRequested&&m_firmwareBackupProgress&&total>0){
            m_firmwareBackupProgress->setMaximum(total);
            m_firmwareBackupProgress->setValue(done);
        }
    },Qt::QueuedConnection);
    connect(m_mems,&MEMSInterface::discrete2JTestFinished,this,[this](quint64 token,int id,const QVariantMap &report){
        if(id!=Mems2JProtocol::firmwareBackupId()||!token||token!=m_firmwareBackupToken)return;
        m_firmwareBackupToken=0;
        const bool cancelRequested=m_firmwareBackupCancelRequested;m_firmwareBackupCancelRequested=false;
        if(m_firmwareBackupProgress){
            m_firmwareBackupProgress->hide();m_firmwareBackupProgress->deleteLater();m_firmwareBackupProgress=nullptr;
        }
        m_firmwareBackupAction->setEnabled(true);
        const QString path=m_firmwareBackupPath;m_firmwareBackupPath.clear();
        if(m_closing)return;
        const QByteArray image=report.value(QStringLiteral("image")).toByteArray();
        const QString identity=report.value(QStringLiteral("identity")).toString();
        if(cancelRequested||report.value(QStringLiteral("interrupted")).toBool()||
           report.value(QStringLiteral("state")).toString()!=QStringLiteral("verified")||
           image.size()!=Mems2JFirmwareBackup::regionSize()){
            QMessageBox::warning(this,firmwareBackupText(FirmwareMenu),firmwareBackupText(FirmwareFailed));
            return;
        }
        const auto data=Mems2JFirmwareBackup::encode(image,identity);
        QSaveFile file(path);
        if(data.isEmpty()||!file.open(QIODevice::WriteOnly)||file.write(data)!=data.size()||!file.commit()){
            QMessageBox::warning(this,firmwareBackupText(FirmwareMenu),firmwareBackupText(FirmwareIO));return;
        }
        QByteArray reread;QString rereadIdentity;
        if(!readFirmwareBackupFile(path,&reread,&rereadIdentity)||reread!=image||rereadIdentity!=identity){
            QMessageBox::warning(this,firmwareBackupText(FirmwareMenu),firmwareBackupText(FirmwareIO));return;
        }
        QMessageBox::information(this,firmwareBackupText(FirmwareMenu),
            firmwareBackupText(FirmwareSaved)+QStringLiteral("\nSHA-256: ")+
            QString::fromLatin1(Mems2JFirmwareBackup::digest(image)));
    },Qt::QueuedConnection);
}
void MainWindow::retranslateFirmwareBackupMenu()
{
    if(!m_firmwareBackupMenu)return;
    m_firmwareBackupMenu->setTitle(firmwareBackupText(FirmwareMenu));
    m_firmwareBackupAction->setText(firmwareBackupText(FirmwareSave));
    m_firmwareVerifyAction->setText(firmwareBackupText(FirmwareVerify));
}
void MainWindow::startFirmwareBackup()
{
    if(m_firmwareBackupToken)return;
    const auto title=firmwareBackupText(FirmwareMenu);
    if(!m_mems||!m_mems->isConnected()||m_mems->ecuFamily()!=MemsEcuFamily::Mems2J||
       m_mems->diagnosticMode()!=MemsDiagnosticMode::Normal){
        QMessageBox::warning(this,title,firmwareBackupText(FirmwareConnect));return;
    }
    if(QMessageBox::question(this,title,firmwareBackupText(FirmwareConfirm),
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
    QFileDialog chooser(this,firmwareBackupText(FirmwareSave),QString(),QStringLiteral("MEMS 2J (*.mems2jbackup)"));
    chooser.setAcceptMode(QFileDialog::AcceptSave);chooser.setFileMode(QFileDialog::AnyFile);
    chooser.setDefaultSuffix(QStringLiteral("mems2jbackup"));
    if(chooser.exec()!=QDialog::Accepted||chooser.selectedFiles().isEmpty())return;
    m_firmwareBackupPath=chooser.selectedFiles().first();
    m_firmwareBackupCancelRequested=false;
    m_firmwareBackupToken=m_mems->request2JFirmwareBackup();
    if(!m_firmwareBackupToken){
        m_firmwareBackupPath.clear();
        QMessageBox::warning(this,title,firmwareBackupText(FirmwareBusy));return;
    }
    m_firmwareBackupAction->setEnabled(false);
    m_firmwareBackupProgress=new QProgressDialog(firmwareBackupText(FirmwareReading),
        firmwareBackupText(FirmwareCancel),0,Mems2JFirmwareBackup::totalReadBytes(),this);
    m_firmwareBackupProgress->setWindowTitle(title);
    m_firmwareBackupProgress->setWindowModality(Qt::WindowModal);
    m_firmwareBackupProgress->setMinimumDuration(0);
    m_firmwareBackupProgress->setAutoClose(false);m_firmwareBackupProgress->setAutoReset(false);
    const quint64 token=m_firmwareBackupToken;
    connect(m_firmwareBackupProgress,&QProgressDialog::canceled,this,[this,token](){
        if(token==m_firmwareBackupToken&&m_mems){
            m_firmwareBackupCancelRequested=true;m_mems->cancel2JDiscreteTest(token);
        }
    });
    m_firmwareBackupProgress->setValue(0);m_firmwareBackupProgress->show();
}
void MainWindow::verifyFirmwareBackup()
{
    const QString path=QFileDialog::getOpenFileName(this,firmwareBackupText(FirmwareVerify),
        QString(),QStringLiteral("MEMS 2J (*.mems2jbackup)"));
    if(path.isEmpty())return;
    QByteArray image;QString identity;
    if(!readFirmwareBackupFile(path,&image,&identity)){
        QMessageBox::warning(this,firmwareBackupText(FirmwareMenu),firmwareBackupText(FirmwareInvalid));return;
    }
    QMessageBox::information(this,firmwareBackupText(FirmwareMenu),firmwareBackupText(FirmwareValid)+
        QStringLiteral("\n")+(identity.isEmpty()?firmwareBackupText(FirmwareUnknown):identity)+
        QStringLiteral("\nSHA-256: ")+QString::fromLatin1(Mems2JFirmwareBackup::digest(image)));
}
void MainWindow::changeEvent(QEvent* event)
{
  QMainWindow::changeEvent(event);
  if (event && event->type() == QEvent::LanguageChange) {
    if (m_ui && m_ui->m_saveAdjustmentsButton)
      m_ui->m_saveAdjustmentsButton->setText(I18n::text(7080));
    retranslateUiShell(this);
    retranslateFirmwareBackupMenu();
    if(auto *sections=findChild<QTabWidget*>(QStringLiteral("workshopSections"))){
        sections->setTabText(0,WorkshopTestPage::repairTitle());
        sections->setTabText(1,WorkshopTestPage::technicalTitle());
        if(auto *repair=dynamic_cast<WorkshopTestPage*>(sections->widget(0)))repair->refresh();
    }
  }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
  if (!property("ecuSkipExitConfirmation").toBool() && !confirmMainWindowClose(this))
  {
    event->ignore();
    return;
  }
  m_closing = true;
  finishLegacyResume(QStringLiteral("APPLICATION_CLOSED"));
  setUiConnectionProgress(this,UiConnectionState::Disconnected);
  finishIacMoveUi();
  m_reconnectPolicy.cancel();
  setProperty("ecuConnectInProgress", false);
  if (m_reconnectTimer)
    m_reconnectTimer->stop();

  // Only 2J changes its shutdown ordering. Keep the existing CSV open
  // until the worker has published its final structured/terminal receipts.
  m_final2JLogDrain=m_mems&&m_mems->ecuFamily()==MemsEcuFamily::Mems2J;
  m_final2JLogError=false;
  bool csvSaved=m_final2JLogDrain?true:m_logger->closeLog();

  if ((m_memsThread != 0) && m_memsThread->isRunning())
  {
    m_mems->requestShutdown();
    emit requestThreadShutdown();
    m_memsThread->quit();
    m_memsThread->wait();
  }
  if(m_final2JLogDrain){
    // No serial producer remains. Drain only the immutable receipts
    // destined for this logger before the final file/directory barrier.
    QCoreApplication::sendPostedEvents(m_structuredLogReceiver,QEvent::MetaCall);
    csvSaved=m_logger->closeLog()&&!m_final2JLogError;
  }
  if(auto *test=dynamic_cast<Mems19TestTab*>(findChild<QWidget*>(QStringLiteral("mems19_test_tab"))))test->prepareSessionClosure();
  QCoreApplication::sendPostedEvents(m_iac2JLogReceiver,QEvent::MetaCall);
  QCoreApplication::sendPostedEvents(m_legacySignalLogReceiver,QEvent::MetaCall);
  const bool traceSaved=EcuCommunicationLog::finish();
  if(!csvSaved||!traceSaved)
    QMessageBox::warning(this,I18n::text(7054),I18n::text(7055).arg(EcuCommunicationLog::lastDirectory()),QMessageBox::Ok);

  event->accept();
}

void MainWindow::LambdaMaxOnce()
{
	m_ui->m_LambdaMaxOnce->setChecked(true);
}
void MainWindow::LambdaMinOnce()
{
	m_ui->m_LambdaMinOnce->setChecked(true);
}
void MainWindow::IACMinOnce()
{
	m_ui->m_IACMinOnce->setChecked(true);
}

void MainWindow::clearRecordedAnomalies()
{
    if(m_recordedAnomalyClearPending || !m_reconnectPolicy.connected() || !m_mems->isConnected())return;
    if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J){
        // The 2J historical DTCs are ECU registers, not the legacy local
        // NA observations. Both clear buttons use the same proven 31 CB
        // path, including serial isolation, exact ACK and 21/19 readback.
        EcuCommunicationLog::note(QStringLiteral("CLEAR2J_ORIGINE_ANOMALIES_ENREGISTREES"));
        if(!QMetaObject::invokeMethod(m_mems,"onFaultCodesClearRequested",Qt::QueuedConnection))
            onCommandError();
        return;
    }
    m_recordedAnomalyClearPending=true;
    // Preserve the legacy local history path on the other generations.
    // The worker owns the session evidence; never erase ECU data here.
    if(!QMetaObject::invokeMethod(m_mems,"clearLocalRecordedAnomalies",Qt::QueuedConnection))
        m_recordedAnomalyClearPending=false;
}

void MainWindow::onRecordedAnomaliesCleared(bool workerHadHistory)
{
    if(!m_recordedAnomalyClearPending)return;
    m_recordedAnomalyClearPending=false;
    const bool lampsHadHistory=m_ui->m_LambdaMaxOnce->isChecked() ||
        m_ui->m_LambdaMinOnce->isChecked() || m_ui->m_IACMinOnce->isChecked();
    m_ui->m_LambdaMaxOnce->setChecked(false);
    m_ui->m_LambdaMinOnce->setChecked(false);
    m_ui->m_IACMinOnce->setChecked(false);
    const bool panelHadHistory=m_diagnosticPanel && m_diagnosticPanel->clearRecordedAnomalies();
    const bool hadHistory=workerHadHistory||lampsHadHistory||panelHadHistory;
    // Do not reset the current DTC comparison baseline, live lamps, or logs.
    EcuCommunicationLog::note(hadHistory?QStringLiteral("ANOMALIES_LOCALES_EFFACEES"):
                                        QStringLiteral("ANOMALIES_LOCALES_AUCUNE_A_EFFACER"));
    const QString message=I18n::text(hadHistory?2982004:2982005);
    QMessageBox::information(this,I18n::text(7064),message,QMessageBox::Ok);
}

/**
 * Reponds to the "connect" signal from the MEMSInterface by enabling/disabling
 * the appropriate buttons and setting a message in the status bar.
 */
bool MainWindow::isEcuDisconnected() const
{
  return m_ui->m_connectButton->isEnabled() &&
         !m_ui->m_disconnectButton->isEnabled();
}

bool MainWindow::requestInteractive2J(const QByteArray &request,bool secure,int confirmedTopology)
{
  if(m_closing||m_interactive2JPending)return false;
  QString port;
  if(m_reconnectPolicy.connected()){
    if(!m_mems->isConnected()||m_mems->ecuFamily()!=MemsEcuFamily::Mems2J)return false;
  }else{
    if(!m_reconnectPolicy.idle()||m_mems->isConnected())return false;
    port=communicationPortForDisplay();
    if(port.isEmpty()||port==QStringLiteral("--"))return false;
    m_mems->prepareConnectionRequest();
  }
  if(!m_memsThread){
    m_memsThread=new QThread(this);
    m_mems->moveToThread(m_memsThread);
    connect(m_memsThread,SIGNAL(started()),m_mems,SLOT(onParentThreadStarted()));
  }
  if(!m_memsThread->isRunning())m_memsThread->start();
  m_interactive2JPending=true;
  const bool queued=QMetaObject::invokeMethod(m_mems,"onInteractive2JRequested",Qt::QueuedConnection,
      Q_ARG(QByteArray,request),Q_ARG(bool,secure),Q_ARG(QString,port),Q_ARG(int,confirmedTopology));
  if(!queued)m_interactive2JPending=false;
  return queued;
}

QString MainWindow::communicationPortForDisplay() const
{
  // Read only GUI-owned state, not the serial worker's mutable device name.
  QString port = m_reconnectPolicy.connected()
      ? m_activeSerialPort.trimmed()
      : (m_options ? m_options->getSerialDeviceName().trimmed() : QString());
#ifdef Q_OS_WIN
  const QString windowsPrefix = QStringLiteral("\\\\.\\");
  if (port.startsWith(windowsPrefix, Qt::CaseInsensitive))
    port.remove(0, windowsPrefix.size());
#endif
  if (port.isEmpty())
    port = QStringLiteral("--");

  return port;
}

void MainWindow::refreshConnectionHeader()
{
  // State only: no additional polling, no dependence on packet cadence.
  // Cancellation or loss clears green immediately; a retry uses orange.
  const auto connectionState=m_closing?UiConnectionState::Disconnected:
      (m_reconnectPolicy.starting()||m_reconnectPolicy.waiting())?UiConnectionState::Connecting:
      (m_reconnectPolicy.connected()&&m_mems->isConnected())?UiConnectionState::Connected:
      UiConnectionState::Disconnected;
  setUiConnectionProgress(this,connectionState);
  // Single owner of the port labels after the shell is constructed.
  const QString port = communicationPortForDisplay();

  if (QLabel *portLabel = findChild<QLabel*>(QStringLiteral("uiRebuildPortLabel")))
    portLabel->setText(I18n::text(7114) + QStringLiteral("\n") + port);
  if (QLabel *statusPort = findChild<QLabel*>(QStringLiteral("statusPort")))
    statusPort->setText(QStringLiteral("%1 : %2").arg(I18n::text(7114), port));

  if(!m_reconnectPolicy.connected()){
    setProperty("session221DisplayConnected",false);
    setProperty("session2JLiveGauge",false);
    for(QObject *g:{static_cast<QObject*>(m_ui->m_short_term_correction),static_cast<QObject*>(m_ui->m_waterTempGauge),static_cast<QObject*>(m_ui->m_airTempGauge)})g->setProperty("session220Unavailable",true);
  }
  const bool disconnected = isEcuDisconnected();
  if (disconnected)
  {
    m_ui->m_commsGoodLed->setChecked(false);
    m_ui->m_commsBadLed->setChecked(true);
  }
  else if (m_ui->m_commsGoodLed->isChecked() && m_ui->m_commsBadLed->isChecked())
  {
    m_ui->m_commsBadLed->setChecked(false);
  }
}

void MainWindow::onConnect()
{
  if(m_closing || !m_reconnectPolicy.established())return;
  m_legacyResume.established();
  m_faultAlertHistory.reset();
  m_previousStructuredFaults.clear();
  m_previousStructuredFaultsValid=false;
  updateSettingsStateIndicators(this);
  EcuCommunicationLog::confirmSession();
  setProperty("ecuConnectInProgress", false);
  m_reconnectTimer->stop();
  m_ui->m_connectButton->setEnabled(false);
  m_ui->m_disconnectButton->setEnabled(true);
  m_ui->m_commsGoodLed->setChecked(false);
  m_ui->m_commsBadLed->setChecked(false);
  m_ui->m_closedLoopLed->setChecked(false);
  m_ui->m_idleSwitchLed->setChecked(false);
  // Explicit clear-fault is available for every *connected* family.
  // MEMS 2J/3 have their own service; ROSCO reset/adjustment is not theirs.
  const MemsEcuFamily family=m_mems->ecuFamily();
  const QString hexId=QString::fromLatin1(m_rawEcuId.toHex().toUpper());
  if(family==MemsEcuFamily::Mems19)
    EcuCommunicationLog::identify(QStringLiteral("MEMS-1.9"),hexId);
  else if(family==MemsEcuFamily::Rosco13_16)
    EcuCommunicationLog::identify(hexId==QStringLiteral("41414E4D")
        ?QStringLiteral("MEMS-1.6"):QStringLiteral("MEMS-1.3-1.6"),hexId);
  else if(family==MemsEcuFamily::Mems2J)
    EcuCommunicationLog::identify(QStringLiteral("MEMS-2J"));
  else if(family==MemsEcuFamily::Mems3)
    EcuCommunicationLog::identify(QStringLiteral("MEMS-3"));
  const bool roscoCommands=family==MemsEcuFamily::Rosco13_16 ||
                           family==MemsEcuFamily::Mems19;
  m_ui->m_clearFaultsButton->setEnabled(true);
  m_ui->m_clearRecordedAnomalies->setEnabled(true);
  m_ui->m_saveAdjustmentsButton->setEnabled(roscoCommands||family==MemsEcuFamily::Mems2J);
  m_ui->m_resetAdjustmentsButton->setEnabled(roscoCommands||family==MemsEcuFamily::Mems2J);
  m_ui->m_resetECUButton->setEnabled(roscoCommands||family==MemsEcuFamily::Mems2J);
  if(family==MemsEcuFamily::Mems2J){
      // These six existing buttons now dispatch C5/C6/DB in the serial worker.
      // No legacy commands or firmware gate; save/reset corrections use the same serial owner.
      for(auto *button:{m_ui->m_fuel_trim_plusButton,m_ui->m_fuel_trim_minusButton,
                        m_ui->m_idle_speed_plusButton,m_ui->m_idle_speed_minusButton,
                        m_ui->m_ignition_advance_plusButton,m_ui->m_ignition_advance_minusButton})
          button->setEnabled(true);
  }
  update2JActuatorControls(this,family==MemsEcuFamily::Mems2J,true);
  refreshConnectionHeader();
}

/**
 * Reponds to the "disconnect" signal from the MEMSInterface by enabling/disabling
 * the appropriate buttons and setting a message in the status bar.
 */
void MainWindow::onDisconnect()
{
  // Final legacy results belong to the closing session. Drain them before
  // clearing its identity, port and journal, not during the next attempt.
  QCoreApplication::sendPostedEvents(m_legacySignalLogReceiver,QEvent::MetaCall);
  const auto rawSnapshot=m_ui->raw->property("sessionRawHasLayout").toBool()?
      rawLayoutSnapshot(m_ui->HF_table,m_ui->HF_table_2):QHash<QLabel*,QStringList>();
  m_activeSerialPort.clear();
  m_rawEcuIdText.clear();
  m_rawEcuId.clear();
  m_recordedAnomalyClearPending=false;
  m_recordingEcuIdentity.clear();
  restorePartialLamps(this);
  IaMemsService::instance()->clearPartialDiagnostic(true);
  if(property("session2JAdjustmentLabels").toBool()){
    m_ui->emi_shorttermftrim->setText(property("session2JFuelLabelText").toString());
    m_ui->emi_shorttermftrim->setToolTip(property("session2JFuelLabelTip").toString());
    m_ui->m_long_trim_label->setText(property("session2JLongTrimLabel").toString());
    setProperty("session2JAdjustmentLabels",false);
  }
  if(m_ui->m_idleBypassPosBar_2->property("session2JPosition").toBool()){
    auto *bar=m_ui->m_idleBypassPosBar_2;
    bar->setRange(bar->property("session2JPositionMin").toInt(),bar->property("session2JPositionMax").toInt());
    bar->setFormat(bar->property("session2JPositionFormat").toString());
    bar->setProperty("session2JPosition",false);
  }
  m_ui->m_idleBypassPosBar_2->resetFormat();
  updateSettingsStateIndicators(this);
  updateGaugeTestAvailability(this,false,nullptr);
  update2JActuatorControls(this,false,false);
  updateAdditionalErrors(this,false,nullptr);
  for(const char *name:{"injectorTestReply","coilTestReply"})if(auto *label=findChild<QLabel*>(QString::fromLatin1(name))){label->clear();label->setToolTip(QString());}
  restoreNaPages();
  setDefaultFaultLabels();
  clearNaIdentityStatus();
  const bool csvSaved=!m_logger||m_logger->endNaSession();
  if(m_summaryTab)m_summaryTab->showNaDocumentation(true);
  showNaPages(Mems16Na::SessionEvidence(),true);
  for(auto it=rawSnapshot.constBegin();it!=rawSnapshot.constEnd();++it){
    rememberNaLabel(it.key());
    it.key()->setText(it.value().value(0));
    it.key()->setToolTip(it.value().value(1));
    it.key()->setProperty("sessionRawStaticHelp",it.value().value(1));
  }
  m_ui->raw->setProperty("sessionRawOfflineSnapshot",!rawSnapshot.isEmpty());
  setRawFaultText(m_ui->raw,{});
  if(m_diagnosticPanel)m_diagnosticPanel->endNaSession();
  IaMemsService::instance()->clearNaDiagnostic(true);
  if(auto *test=dynamic_cast<Mems19TestTab*>(findChild<QWidget*>(QStringLiteral("mems19_test_tab"))))test->prepareSessionClosure();
  QCoreApplication::sendPostedEvents(m_iac2JLogReceiver,QEvent::MetaCall);
  const bool traceSaved=EcuCommunicationLog::finish(csvSaved);
  if(!csvSaved||!traceSaved)
    QMessageBox::warning(this,I18n::text(7054),I18n::text(7055).arg(EcuCommunicationLog::lastDirectory()),QMessageBox::Ok);
  setProperty("session2JFirmware",QVariant());
  if(auto *label=findChild<QLabel*>(QStringLiteral("statusFirmware")))
    label->setText(I18n::text(7916).arg(QStringLiteral("--")));
  const auto outcome=m_reconnectPolicy.closed();
  updateLegacyResumeAfterClosure(outcome);
  m_ui->m_saveAdjustmentsButton->setEnabled(false);
  m_ui->m_resetAdjustmentsButton->setEnabled(false);
  m_ui->m_resetECUButton->setEnabled(false);
  setProperty("ecuConnectInProgress", false);
  m_ui->m_connectButton->setEnabled(!m_closing && m_reconnectPolicy.idle());
  m_ui->m_disconnectButton->setEnabled(!m_closing && m_reconnectPolicy.waiting());
  m_ui->m_engine_error->setChecked(false);
  m_ui->m_commsGoodLed->setChecked(false);
  m_ui->m_commsBadLed->setChecked(true);
  m_ui->m_ecuIdLabel->setText(I18n::text(7050) /* EN: ECU ID: */);
  m_ui->m_mapGauge->setValue(0.0);
  m_ui->m_revCounter->setValue(0.0);
  m_ui->m_waterTempGauge->setValue(m_ui->m_waterTempGauge->minimum());
  m_ui->m_airTempGauge->setValue(m_ui->m_airTempGauge->minimum());
  for(QObject *g:{static_cast<QObject*>(m_ui->m_throttle_pos),static_cast<QObject*>(m_ui->m_idle_position),
                  static_cast<QObject*>(m_ui->e_idle_error)}){
      g->setProperty("sessionCorrectionValue",QVariant());
      g->setProperty("sessionGaugeTitle",QVariant());
      g->setProperty("sessionGaugeMin",QVariant());
      g->setProperty("sessionGaugeMax",QVariant());
      g->setProperty("session219Unit",QVariant());
  }
  m_ui->m_idle_position->setProperty("session2JIacDisplay",QVariant());
  m_ui->m_idle_position->setValue(0);
  m_ui->m_throttle_pos->setValue(0); 
  for(const char *p:{"sessionGaugeTitle","session219Unit","sessionGaugeMin","sessionGaugeMax"})
      m_ui->m_ignition_advance->setProperty(p,QVariant());
  m_ui->m_ignition_advance->setProperty("sessionCorrectionValue",QVariant());
  m_ui->e_ignition_advance->setProperty("sessionCorrectionValue",QVariant());
  m_ui->m_ignition_advance->setValue(0);
  m_ui->e_ignition_advance->setValue(0);
  m_ui->e_short_term_fuel_trim->setValue(0);
  m_ui->e_short_term_fuel_trim->setProperty("session217LambdaCorrection",false);
  m_ui->e_short_term_fuel_trim->setProperty("session217LambdaUnavailable",true);
  for(QObject *g:{static_cast<QObject*>(m_ui->m_short_term_correction),static_cast<QObject*>(m_ui->e_short_term_fuel_trim)}){
      g->setProperty("sessionCorrectionHistorical",false);
      g->setProperty("sessionCorrectionValue",QVariant());
      g->setProperty("sessionGaugeTitle",QVariant());
      g->setProperty("sessionGaugeMin",QVariant());
      g->setProperty("sessionGaugeMax",QVariant());
  }
  m_ui->m_short_term_correction->setProperty("session219Unit",QStringLiteral("%"));
  m_ui->emi_shorttermftrim->setText(I18n::text(2971701));
  m_ui->emi_idledecay->setText(I18n::text(2022));
  setProperty("session221DisplayConnected",false);
  if(auto *unit=findChild<QLabel*>(QStringLiteral("session217InjectionUnit")))unit->setText(QStringLiteral("µs"));
  m_ui->e_FuelTrim_lcd->display(0);
  m_ui->e_IdleDecay_lcd->display(0);
  m_ui->e_IdleSpeed_lcd->display(0);
  m_ui->e_IgnitionAdvance_lcd->display(0);
  for(QObject *g:{static_cast<QObject*>(m_ui->m_lambda_voltage),static_cast<QObject*>(m_ui->e_lambda)})
      for(const char *p:{"sessionGaugeTitle","sessionGaugeMin","sessionGaugeMax","sessionCorrectionValue"})
          g->setProperty(p,QVariant());
  m_ui->e_lambda->setValue(0);
  m_ui->m_revCounter_exhaust->setValue(0);
  m_ui->e_idle_error->setValue(0);
  m_ui->m_short_term_correction->setValue(0);
  m_ui->m_long_trim->setText("--");
  m_ui->m_idleBypassPosBar_2->setValue(0);
  m_ui->m_idleSwitchLed->setChecked(false);
  m_ui->m_lambda_voltage->setValue(0);
  m_ui->m_battery->setValue(0);
  m_ui->m_faultLedCTS->setChecked(false);
  m_ui->m_faultLedATS->setChecked(false);
  m_ui->m_faultLed03->setChecked(false);
  m_ui->m_faultLed04->setChecked(false);
  m_ui->m_faultLed05->setChecked(false);
  m_ui->m_faultLedFTS->setChecked(false);
  m_ui->m_faultLed07->setChecked(false);
  m_ui->m_faultLed08->setChecked(false);
  m_ui->m_faultLed09->setChecked(false);
  m_ui->m_faultLedFuelPump->setChecked(false);
  m_ui->m_faultLedFuelPumpSupply->setChecked(false);
  m_ui->m_faultLed12->setChecked(false);
  m_ui->m_faultLedPurge->setChecked(false);
  m_ui->m_faultLedMap->setChecked(false);
  m_ui->m_faultLed15->setChecked(false);
  m_ui->m_faultLedTps->setChecked(false);
  m_ui->m_faultLedTpsSupply->setChecked(false);
  m_ui->m_faultLed18->setChecked(false);
  m_ui->m_faultLedLambdaCircuit->setChecked(false);
  m_ui->m_faultLedLambdaSupply->setChecked(false);
  m_ui->m_faultLed21->setChecked(false);
  m_ui->m_faultLed22->setChecked(false);
  m_ui->m_faultLed23->setChecked(false);
  m_ui->m_faultLed24->setChecked(false);
  m_ui->m_LambdaMaxOnce->setChecked(false);
  m_ui->m_LambdaMinOnce->setChecked(false);
  m_ui->m_IACMinOnce->setChecked(false);
  m_ui->closedloop_led->setChecked(false);
  m_ui->m_closedLoopLed->setChecked(false);
  m_ui->idleswitch_led->setChecked(false);
  setActuatorTestsEnabled(false);
  setAdjustmentsEnabled(false);
  setActuatorsOffEnabled(false);
  m_faultAlertHistory.reset();
  refreshConnectionHeader();
  refreshOfflineEcuPresentation();
  handleConnectionOutcome(outcome);
}

/**
 * Responds to the "read error" signal from the worker thread by turning
 * on a red lamp.
 */
void MainWindow::onReadError()
{
  if(m_closing || !m_reconnectPolicy.lost())return;
  m_faultAlertHistory.reset();
  const auto rawSnapshot=m_ui->raw->property("sessionRawHasLayout").toBool()?
      rawLayoutSnapshot(m_ui->HF_table,m_ui->HF_table_2):QHash<QLabel*,QStringList>();
  restorePartialLamps(this);
  IaMemsService::instance()->clearPartialDiagnostic(true);
  updateSettingsStateIndicators(this);
  updateGaugeTestAvailability(this,false,nullptr);
  update2JActuatorControls(this,false,false);
  updateAdditionalErrors(this,false,nullptr);
  for(const char *name:{"injectorTestReply","coilTestReply"})if(auto *label=findChild<QLabel*>(QString::fromLatin1(name))){label->clear();label->setToolTip(QString());}
  restoreNaPages();
  for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2})completeRawCalculatedRows(grid,m_naExtraValues,true);
  for(auto it=rawSnapshot.constBegin();it!=rawSnapshot.constEnd();++it){
    rememberNaLabel(it.key());
    it.key()->setText(it.value().value(0));
    it.key()->setToolTip(it.value().value(1));
    it.key()->setProperty("sessionRawStaticHelp",it.value().value(1));
  }
  m_ui->raw->setProperty("sessionRawOfflineSnapshot",!rawSnapshot.isEmpty());
  setRawFaultText(m_ui->raw,{});
  if(m_summaryTab)m_summaryTab->showNaDocumentation(true);
  setDefaultFaultLabels();
  if(m_diagnosticPanel)m_diagnosticPanel->invalidateCoolantTest();
  IaMemsService::instance()->clearNaDiagnostic(true);
  EcuCommunicationLog::note(QStringLiteral("ERREUR_LECTURE"));
  // Do not arm the timer until disconnected() acknowledges worker closure.
  setProperty("ecuConnectInProgress", true);
  m_ui->m_commsGoodLed->setChecked(false);
  m_ui->m_commsBadLed->setChecked(true);
  setActuatorTestsEnabled(false);
  setAdjustmentsEnabled(false);
  setActuatorsOffEnabled(false);
  m_ui->m_clearFaultsButton->setEnabled(false);
  m_ui->m_saveAdjustmentsButton->setEnabled(false);
  m_ui->m_resetAdjustmentsButton->setEnabled(false);
  m_ui->m_resetECUButton->setEnabled(false);
  m_ui->m_connectButton->setEnabled(false);
  m_ui->m_disconnectButton->setEnabled(true);
  m_ui->m_engine_error->setChecked(false);
  refreshConnectionHeader();
}

// No request is sent by this observer. It consumes only newly delivered
// ordinary receipts after the existing reconnect lifecycle.
void MainWindow::observeLegacyResume(const OrdinaryDiagnosticReceipt &receipt,bool complete)
{
  if(m_closing||!m_legacyResume.active()||!m_reconnectPolicy.connected())return;
  const bool freshNormal=receipt.receivedAt>0&&receipt.modeAtReceipt==MemsDiagnosticMode::Normal&&
      (complete||receipt.evidence.rawPairValid());
  const bool contextKnown=m_legacyResumeFamily!=MemsEcuFamily::Unknown&&
      receipt.family!=MemsEcuFamily::Unknown&&!m_legacyResumePort.isEmpty()&&!m_activeSerialPort.isEmpty();
  const bool idKnown=!m_legacyResumeId.isEmpty()&&!m_rawEcuId.isEmpty();
  const bool matches=m_legacyResumeFamily==receipt.family&&
      m_legacyResumePort.compare(m_activeSerialPort,Qt::CaseInsensitive)==0&&
      (!idKnown||m_legacyResumeId==m_rawEcuId);
  using Result=EcuAcquisitionResume::Result;
  switch(m_legacyResume.receipt(freshNormal,contextKnown,matches)){
  case Result::None:return;
  case Result::IncompleteContext:
      finishLegacyResume(QStringLiteral("CONTEXT_UNCONFIRMED"));return;
  case Result::ContextMismatch:
      finishLegacyResume(QStringLiteral("CONTEXT_MISMATCH"));return;
  case Result::Confirmed:
      finishLegacyResume(QStringLiteral("%1 IDENTITY=%2 RECEIVED_AT=%3")
          .arg(complete?QStringLiteral("CONFIRMED_COMPLETE"):QStringLiteral("CONFIRMED_PARTIAL"))
          .arg(idKnown?QStringLiteral("D0_MATCH"):QStringLiteral("D0_UNAVAILABLE"))
          .arg(receipt.receivedAt));return;
  }
}

void MainWindow::finishLegacyResume(const QString &result)
{
  if(!m_legacyResume.active())return;
  const QString current=EcuCommunicationLog::currentDirectory();
  const QString line=QStringLiteral("ROSCO_ACQUISITION_RESUME TOKEN=%1 RESULT=%2 SESSION=%3")
      .arg(m_legacyResumeToken).arg(result)
      .arg(current.isEmpty()?QStringLiteral("NONE"):QFileInfo(current).fileName());
  EcuCommunicationLog::note(line);
  // Preserve the original finalized TX/RX trace. The outcome is a small
  // companion record in its directory, even when cancellation occurs
  // between attempts and no communication journal is open.
  const bool saved=EcuCommunicationLog::saveAcquisitionResume(m_legacyResumeDirectory,m_legacyResumeToken,line);
  if(!saved){
      EcuCommunicationLog::note(QStringLiteral("ROSCO_ACQUISITION_RESUME_SAVE_FAILED"));
      qWarning("Could not save legacy acquisition recovery companion record");
  }
  m_legacyResume.reset();
  m_legacyResumeToken=0;
  m_legacyResumeDirectory.clear();m_legacyResumePort.clear();m_legacyResumeId.clear();
  m_legacyResumeFamily=MemsEcuFamily::Unknown;
}

void MainWindow::updateLegacyResumeAfterClosure(EcuReconnectPolicy::Outcome outcome)
{
  if(!m_legacyResume.active())return;
  using Outcome=EcuReconnectPolicy::Outcome;
  if(outcome==Outcome::Retry)m_legacyResume.retryAfterClose();
  else finishLegacyResume(outcome==Outcome::Alert?QStringLiteral("RETRIES_EXHAUSTED"):QStringLiteral("NOT_RESUMED"));
}

void MainWindow::onReconnectAttempt()
{
  if(m_closing || !m_reconnectPolicy.startRetry())return;
  startConnectionAttempt(QStringLiteral("reconnexion_automatique"));
}

void MainWindow::handleConnectionOutcome(EcuReconnectPolicy::Outcome outcome,const QString &device)
{
  if(m_closing)return;
  using Outcome=EcuReconnectPolicy::Outcome;
  if(outcome==Outcome::Retry) {
    m_reconnectTimer->start();
    return;
  }
  m_reconnectTimer->stop();
  if(outcome==Outcome::Alert) {
    showConnectionError(this,I18n::text(29160),I18n::text(29161).arg(EcuReconnectPolicy::maxRetries));
  } else if(outcome==Outcome::ManualFailure) {
    if(device.isEmpty())
      showConnectionError(this,I18n::text(7056),I18n::text(7057)+I18n::text(7058));
    else
      showConnectionError(this,I18n::text(7059),I18n::text(7060).arg(device));
  }
}

/**
 * Bascule l'option "toujours au premier plan" pour la fenêtre principale.
 */
void MainWindow::onToggleAlwaysOnTop(bool checked)
{
  Qt::WindowFlags flags = this->windowFlags();
  if (checked)
  {
    flags |= Qt::WindowStaysOnTopHint;
  }
  else
  {
    flags &= ~Qt::WindowStaysOnTopHint;
  }
  this->setWindowFlags(flags);
  this->show();
}

/**
 * Prend une capture d'écran de la fenêtre à l'instant présent (utile pendant
 * l'enregistrement d'un journal, pour garder une image des informations à
 * un moment précis) et l'enregistre dans un dossier "captures", à côté de
 * l'exécutable, avec un nom de fichier horodaté.
 */
void MainWindow::onSnapshotClicked()
{
  QString capturesPath=EcuCommunicationLog::currentDirectory();
  const bool sessionCapture=!capturesPath.isEmpty();
  if(!sessionCapture){
    if(!isEcuDisconnected()||property("ecuConnectInProgress").toBool()){
      QMessageBox::warning(this,I18n::text(7052),I18n::text(7053),QMessageBox::Ok);return;
    }
    capturesPath=QCoreApplication::applicationDirPath()+QStringLiteral("/captures");
  }
  QDir capturesDir(capturesPath);
  if (!capturesDir.exists())
  {
    capturesDir.mkpath(".");
  }

  const QString stem=QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss-zzz"));
  QString fileName=stem+QStringLiteral(".png");
  QString fullPath=capturesDir.filePath(fileName);
  for(int i=1;QFileInfo::exists(fullPath);++i){
    fileName=stem+QStringLiteral("_")+QString::number(i)+QStringLiteral(".png");
    fullPath=capturesDir.filePath(fileName);
  }

  QPixmap snapshot = this->grab();
  if (snapshot.save(fullPath, "PNG"))
  {
    QString message=I18n::text(7051);
    if(sessionCapture)message.replace(QStringLiteral("captures/"),QString());
    statusBar()->showMessage(message+(sessionCapture?QDir::toNativeSeparators(fullPath):fileName),4000);
  }
  else
  {
    QMessageBox::warning(this, I18n::text(7052) /* EN: Error */, I18n::text(7053) /* EN: Failed to save the screenshot. */, QMessageBox::Ok);
  }
}

void MainWindow::onViewCapturesClicked()
{
  CaptureViewer viewer(this);
  viewer.exec();
}


/**
 * Responds to the "read success" signal from the worker thread by turning
 * on a green lamp.
 */
void MainWindow::onReadSuccess()
{
  if(m_closing || !m_reconnectPolicy.connected() || !m_mems->isConnected())return;
  m_reconnectPolicy.receivedData();
  setProperty("ecuConnectInProgress", false);
  m_ui->m_commsGoodLed->setChecked(true);
  m_ui->m_commsBadLed->setChecked(false);
  m_ui->m_connectButton->setEnabled(false);
  m_ui->m_disconnectButton->setEnabled(true);
  refreshConnectionHeader();
}

/**
 * Opens the log file for writing.
 */
void MainWindow::onStartLogging()
{
  m_logger->EcuIdTransmitted(m_recordingEcuIdentity.isEmpty() ? m_ui->m_ecuIdLabel->text() : m_recordingEcuIdentity);
  // An explicit successful recording request selects full 2J acquisition.
  // Automatic communication buffering remains independent of this request.
  const QString requestedName=m_ui->m_logFileNameBox->text();
  const bool defaultName=requestedName==m_ui->m_logFileNameBox->property("initialLogName").toString();
  if (m_logger->openLog(requestedName,defaultName))
  {
    update2JAcquisitionNeeds();
	m_ui->m_startLoggingButton->setEnabled(false);
    m_ui->m_startLoggingButton->setStyleSheet(
      "QPushButton:disabled { background-color: #22c55e; color: #ffffff; border: 1px solid #16803c; }");
    m_ui->m_stopLoggingButton->setEnabled(true);
  }
  else
  {
    update2JAcquisitionNeeds();
    QMessageBox::warning(this, I18n::text(7054) /* EN: Error */, I18n::text(7055) /* EN: Failed to open log file (%1). */.arg(m_logger->getLogPath()), QMessageBox::Ok);
  }
}

/**
 * Closes the open log file.
 */
void MainWindow::onStopLogging()
{
  const bool saved=m_logger->closeLog();
  if(!saved)QMessageBox::warning(this,I18n::text(7054),I18n::text(7055).arg(m_logger->getLogPath()),QMessageBox::Ok);
  update2JAcquisitionNeeds();
  m_ui->m_stopLoggingButton->setEnabled(false);
  m_ui->m_startLoggingButton->setStyleSheet("");
  m_ui->m_startLoggingButton->setEnabled(true);
}

/**
 * Displays an dialog box with information about the program.
 */
void MainWindow::onHelpAboutClicked()  
{  
  AboutBox::showAbout(this);  
}
/**
 * Displays the online help.
 */
void MainWindow::onHelpContentsClicked()
{
  if (m_helpViewerDialog == 0)
  {
    m_helpViewerDialog = new HelpViewer(this->windowTitle(), this);
  }
  m_helpViewerDialog->show();
}

/**
 * Displays a message box indicating that an error in connecting to the
 * serial device.
 * @param Name of the serial device that the software attempted to open
 */
void MainWindow::onFailedToConnect(QString dev)
{
  EcuCommunicationLog::note(QStringLiteral("ECHEC_CONNEXION port_configure=%1").arg(dev));
  const bool csvSaved=!m_logger||m_logger->endNaSession();
  if(auto *test=dynamic_cast<Mems19TestTab*>(findChild<QWidget*>(QStringLiteral("mems19_test_tab"))))test->prepareSessionClosure();
  QCoreApplication::sendPostedEvents(m_iac2JLogReceiver,QEvent::MetaCall);
  const bool traceSaved=EcuCommunicationLog::finish(csvSaved);
  if(!csvSaved||!traceSaved)
    QMessageBox::warning(this,I18n::text(7054),I18n::text(7055).arg(EcuCommunicationLog::lastDirectory()),QMessageBox::Ok);
  const auto outcome=m_reconnectPolicy.failed();
  updateLegacyResumeAfterClosure(outcome);
  if (!m_reconnectPolicy.connected()) m_activeSerialPort.clear();
  setProperty("ecuConnectInProgress", false);
  m_ui->m_connectButton->setEnabled(!m_closing && m_reconnectPolicy.idle());
  m_ui->m_disconnectButton->setEnabled(!m_closing && m_reconnectPolicy.waiting());
  refreshConnectionHeader();
  refreshOfflineEcuPresentation();
  handleConnectionOutcome(outcome,dev);
}

/**
 * Displays a message box indicating that an action cannot be completed due
 * to the software not being connected to the ECU.
 */
void MainWindow::onNotConnected()
{
  if (m_closing || (!m_reconnectPolicy.idle() && !m_reconnectPolicy.connected()))
    return;

  if (m_pleaseWaitBox != 0)
  {
    m_pleaseWaitBox->hide();
  }

  QMessageBox::warning(this, I18n::text(7061) /* EN: Error */,
                       I18n::text(7062) /* EN: The software must first be connected to the ECU ("Connect" button). */,
                       QMessageBox::Ok);
}

void MainWindow::onFuelPumpTestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_testFuelPumpRelayButton->setEnabled(true);
  m_ui->m_testFuelPumpOnButton->setEnabled(true);
  m_ui->m_testFuelPumpOffButton->setEnabled(false);
}

void MainWindow::onACRelayTestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_testACRelayButton->setEnabled(true);
  m_ui->m_onACRelayButton->setEnabled(true);
  m_ui->m_offACRelayButton->setEnabled(false);
}

void MainWindow::onPTCRelayTestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_testPTCRelayButton->setEnabled(true);
  m_ui->m_onPTCRelayButton->setEnabled(true);
  m_ui->m_offPTCRelayButton->setEnabled(false);
}

void MainWindow::onO2HeaterTestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_O2Heater_TestButton->setEnabled(true);
  m_ui->m_O2Heater_OnButton->setEnabled(true);
  m_ui->m_O2Heater_OffButton->setEnabled(false);
}

void MainWindow::onBoostValveTestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_Boost_Valve_TestButton->setEnabled(true);
  m_ui->m_Boost_Valve_OnButton->setEnabled(true);
  m_ui->m_Boost_Valve_OffButton->setEnabled(false);
}

void MainWindow::onPurgeValveTestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_Purge_Valve_TestButton->setEnabled(true);
  m_ui->m_Purge_Valve_OnButton->setEnabled(true);
  m_ui->m_Purge_Valve_OffButton->setEnabled(false);
}

void MainWindow::onFan1TestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_Fan1_TestButton->setEnabled(true);
  m_ui->m_Fan1_OnButton->setEnabled(true);
  m_ui->m_Fan1_OffButton->setEnabled(false);
}

void MainWindow::onFan2TestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_Fan2_TestButton->setEnabled(true);
  m_ui->m_Fan2_OnButton->setEnabled(true);
  m_ui->m_Fan2_OffButton->setEnabled(false);
}

void MainWindow::onFan3TestComplete()
{
  if(!m_actuatorTestsEnabled||!m_reconnectPolicy.connected()||!m_mems->isConnected())return;
  m_ui->m_Fan3_TestButton->setEnabled(true);
  m_ui->m_Fan3_OnButton->setEnabled(true);
  m_ui->m_Fan3_OffButton->setEnabled(false);
}

void MainWindow::onTestFuelPumpRelayClicked()
{
  m_ui->m_testFuelPumpRelayButton->setEnabled(false);
  m_ui->m_testFuelPumpOnButton->setEnabled(false);
  m_ui->m_testFuelPumpOffButton->setEnabled(false);
  emit fuelPumpTest();
}

void MainWindow::onTestFuelPumpOnClicked()
{
  m_ui->m_testFuelPumpRelayButton->setEnabled(false);
  m_ui->m_testFuelPumpOnButton->setEnabled(false);
  m_ui->m_testFuelPumpOffButton->setEnabled(true);
  emit fuelPumpOn();
}

void MainWindow::onTestFuelPumpOffClicked()
{
    emit fuelPumpOff();
}

void MainWindow::onTestACRelayClicked()
{
  m_ui->m_testACRelayButton->setEnabled(false);
  m_ui->m_onACRelayButton->setEnabled(false);
  m_ui->m_offACRelayButton->setEnabled(false);
  emit acRelayTest();
}

void MainWindow::onOnACRelayClicked()
{
  m_ui->m_testACRelayButton->setEnabled(false);
  m_ui->m_onACRelayButton->setEnabled(false);
  m_ui->m_offACRelayButton->setEnabled(true);
  emit acRelayOn();
}

void MainWindow::onOffACRelayClicked()
{
    emit acRelayOff();
}

void MainWindow::onTestPTCRelayClicked()
{
  m_ui->m_testPTCRelayButton->setEnabled(false);
  m_ui->m_onPTCRelayButton->setEnabled(false);
  m_ui->m_offPTCRelayButton->setEnabled(false);
  emit ptcRelayTest();
}

void MainWindow::onOnPTCRelayClicked()
{
  m_ui->m_testPTCRelayButton->setEnabled(false);
  m_ui->m_onPTCRelayButton->setEnabled(false);
  m_ui->m_offPTCRelayButton->setEnabled(true);
  emit ptcRelayOn();
}

void MainWindow::onOffPTCRelayClicked()
{
    emit ptcRelayOff();
}

void MainWindow::onMoveIACClicked()
{
  // 2J uses the exclusive B2 transaction in the actuator page.
  if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J)return;
  if(m_iacMovePending)return;
  m_iacMovePending=true;
  m_ui->m_moveIACButton->setEnabled(false);
  QApplication::setOverrideCursor(Qt::WaitCursor);
  float percent = (float)m_ui->m_iacPositionSlider->value() * 25.0 / 100.0;
  int desiredPos = (int)((float)IAC_MAXIMUM * percent);
  emit moveIAC(desiredPos);
}

void MainWindow::finishIacMoveUi()
{
  if(!m_iacMovePending)return;
  m_iacMovePending=false;
  QApplication::restoreOverrideCursor();
}

void MainWindow::onMoveIACComplete()
{
  finishIacMoveUi();
  m_ui->m_moveIACButton->setEnabled(m_actuatorTestsEnabled&&m_reconnectPolicy.connected()&&m_mems->isConnected());
}

void MainWindow::onCommandError()
{
  EcuCommunicationLog::note(QStringLiteral("ERREUR_COMMANDE"));
  QMessageBox::warning(this, I18n::text(7063) /* EN: Error */, I18n::text(2982006), QMessageBox::Ok);
}

void MainWindow::onFaultCodeClearComplete()
{
  // Both signals originate in the same worker transaction and are queued
  // in order. Consume once; never reconstruct the result from a later poll.
  const QVariantMap comparison=m_pending2JClearComparison;
  m_pending2JClearComparison.clear();
  const auto showReceipt=[&](){
      if(comparison.isEmpty()){
          QMessageBox::information(this,I18n::text(7064),I18n::text(2982007),QMessageBox::Ok);
          return;
      }
      const auto receipt=Mems2JFaultPresentation::clearComparisonText(comparison);
      if(m_mems->ecuFamily()!=MemsEcuFamily::Mems2J){
          // Preserve the legacy dialog even if a pending comparison is present.
          QMessageBox box(QMessageBox::Information,I18n::text(7064),receipt.summary,QMessageBox::Ok,this);
          box.setTextFormat(Qt::PlainText);
          if(!receipt.details.isEmpty())box.setDetailedText(receipt.details);
          box.exec();
          return;
      }
      // A real resizable report, not a tiny collapsed native details field.
      // Only a 2J comparison reaches this branch; other receipts stay unchanged.
      QDialog report(this);
      report.setObjectName(QStringLiteral("mems2JClearReceiptDialog"));
      report.setWindowTitle(Mems2JFaultPresentation::clearComparisonTitle());
      auto *layout=new QVBoxLayout(&report);
      auto *body=new QTextEdit(&report);
      body->setObjectName(QStringLiteral("mems2JClearReceiptText"));
      body->setReadOnly(true);
      body->setAcceptRichText(false);
      body->setPlainText(receipt.summary+(receipt.details.isEmpty()?QString():QStringLiteral("\n\n")+receipt.details));
      body->moveCursor(QTextCursor::Start);
      layout->addWidget(body,1);
      auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok,&report);
      QObject::connect(buttons,&QDialogButtonBox::accepted,&report,&QDialog::accept);
      layout->addWidget(buttons);
      const QRect available=QApplication::desktop()->availableGeometry(this);
      report.resize(qMin(780,available.width()-40),qMin(560,available.height()-60));
      report.exec();
  };
  if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J||m_mems->ecuFamily()==MemsEcuFamily::Mems3){
    const QString family=m_mems->ecuFamily()==MemsEcuFamily::Mems3?QStringLiteral("MEMS 3"):QStringLiteral("MEMS 2J");
    QStringList faults;
    const QVariantMap values=m_mems->mems2jValues(&faults);
    if(m_diagnosticPanel)m_diagnosticPanel->update2JData(values,faults,family);
    const bool is2J=family==QStringLiteral("MEMS 2J");
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    const auto dtc=is2J?Mems2JProtocol::faultReportReceipt(values,now):Mems2JProtocol::FaultReportReceipt{};
    const bool current=is2J?dtc.current:MemsStructuredSample::currentFaultRead(values,now);
    const bool complete=is2J?dtc.complete:values.value(QStringLiteral("_faults_complete")).toBool();
    const bool hasFaults=is2J?!dtc.faults.isEmpty():!faults.isEmpty();
    m_summaryTab->update2JData(values,family,is2J?current&&hasFaults:hasFaults);
    IaMemsService::instance()->setStructuredDiagnostic(family,values,
        m_diagnosticPanel?m_diagnosticPanel->structuredDiagnosticReport():QString());
    m_previousStructuredFaults.clear();
    m_previousStructuredFaultsValid=false;
    if(is2J&&current)
        Mems2JProtocol::updateFaultAlertBaseline(MemsStructuredSample::diagnosticPayload(values.value(QStringLiteral("faults_raw"))),
            complete,&m_previousStructuredFaults,&m_previousStructuredFaultsValid);
    updateErrorStructuredFaults(this,family,faults,current,complete,&values);
    if(!is2J)setPartialLamp(m_ui->m_engine_error,MemsPartial::structuredFaultLamp(
        current,MemsStructuredSample::faultInterpretationComplete(values),hasFaults));
    showReceipt();
    return;
  }
  showReceipt();
}

void MainWindow::onAdjustmentsResetComplete()
{
  QMessageBox::information(this, I18n::text(7065) /* EN: Completed */, I18n::text(2982008), QMessageBox::Ok);
}

void MainWindow::onConfirmResetAdjustments()
{
  if(QMessageBox::warning(this, I18n::text(7066) /* EN: You are about to lose all settings! */, I18n::text(2982009), QMessageBox::Ok | QMessageBox::Cancel) == QMessageBox::Ok)
	 {emit ResetAdjustmentsRequested();}	
}

void MainWindow::onECUResetComplete()
{
  QMessageBox::information(this, I18n::text(7067) /* EN: Completed */, I18n::text(2982010), QMessageBox::Ok);
}

void MainWindow::onConfirmResetECU()
{
  if(QMessageBox::warning(this, I18n::text(7068) /* EN: You are about to lose all data! */, I18n::text(2982011), QMessageBox::Ok | QMessageBox::Cancel) == QMessageBox::Ok)
	 {emit ResetECURequested();}	
}

void MainWindow::on_m_fuel_trim_plusButton_clicked()
{
/*     int i;
    m_ui->m_fuel_trim_plusButton->setEnabled(false);
    QApplication::setOverrideCursor(Qt::WaitCursor);
 */ emit fuel_trim_plus();
// QApplication::restoreOverrideCursor();
     m_ui->m_fuel_trim_plusButton->setEnabled(true);
}

void MainWindow::on_m_fuel_trim_minusButton_clicked()
{
  emit fuel_trim_minus();
}

void MainWindow::on_m_idle_decay_plusButton_clicked()
{
   emit idle_decay_plus();
}

void MainWindow::on_m_idle_decay_minusButton_clicked()
{
   emit idle_decay_minus();
}

void MainWindow::on_m_idle_speed_plusButton_clicked()
{
   emit idle_speed_plus();
}

void MainWindow::on_m_idle_speed_minusButton_clicked()
{
   emit idle_speed_minus();
}

void MainWindow::on_exitButton_clicked()
{
  this->close();
}

void MainWindow::on_m_ignition_advance_plusButton_clicked()
{
    emit ignition_advance_plus();
}

void MainWindow::on_m_ignition_advance_minusButton_clicked()
{
    emit ignition_advance_minus();
}

void MainWindow::on_m_idle_air_plusButton_clicked()
{
  emit moveIAC(+1);
}

void MainWindow::on_m_idle_air_minusButton_clicked()
{
    emit moveIAC(-1);
}

void MainWindow::on_interactive_push_button_clicked()
{
    emit interactive_mode();
}

void MainWindow::on_m_Purge_Valve_TestButton_clicked()
{
    m_ui->m_Purge_Valve_TestButton->setEnabled(false);
	m_ui->m_Purge_Valve_OnButton->setEnabled(false);
	m_ui->m_Purge_Valve_OffButton->setEnabled(false);
	emit Purge_Valve_Test();
}

void MainWindow::on_m_Purge_Valve_OnButton_clicked()
{
    m_ui->m_Purge_Valve_TestButton->setEnabled(false);
	m_ui->m_Purge_Valve_OnButton->setEnabled(false);
	m_ui->m_Purge_Valve_OffButton->setEnabled(true);
	emit Purge_Valve_On();
}

void MainWindow::on_m_Purge_Valve_OffButton_clicked()
{
    emit Purge_Valve_Off();
}

void MainWindow::on_m_O2Heater_TestButton_clicked()
{
    m_ui->m_O2Heater_TestButton->setEnabled(false);
	m_ui->m_O2Heater_OnButton->setEnabled(false);
	m_ui->m_O2Heater_OffButton->setEnabled(false);
	emit O2Heater_Test();
}

void MainWindow::on_m_O2Heater_OnButton_clicked()
{
    if(QMessageBox::warning(this, I18n::text(7069) /* EN: ATTENTION : RISQUE D'ENDOMMAGER LA sensor */, I18n::text(2982012), QMessageBox::Ok | QMessageBox::Cancel) == QMessageBox::Ok)
	 {
		m_ui->m_O2Heater_TestButton->setEnabled(false);
		m_ui->m_O2Heater_OnButton->setEnabled(false);
		m_ui->m_O2Heater_OffButton->setEnabled(true);
		emit O2Heater_On(); 
	 }
}

void MainWindow::on_m_O2Heater_OffButton_clicked()
{
    emit O2Heater_Off();
}

void MainWindow::on_m_Boost_Valve_TestButton_clicked()
{
    m_ui->m_Boost_Valve_TestButton->setEnabled(false);
	m_ui->m_Boost_Valve_OnButton->setEnabled(false);
	m_ui->m_Boost_Valve_OffButton->setEnabled(false);
	emit Boost_Valve_Test();
}

void MainWindow::on_m_Boost_Valve_OnButton_clicked()
{
    m_ui->m_Boost_Valve_TestButton->setEnabled(false);
	m_ui->m_Boost_Valve_OnButton->setEnabled(false);
	m_ui->m_Boost_Valve_OffButton->setEnabled(true);
	emit Boost_Valve_On();
}

void MainWindow::on_m_Boost_Valve_OffButton_clicked()
{
    emit Boost_Valve_Off();
}

void MainWindow::on_m_Fan1_TestButton_clicked()
{
    m_ui->m_Fan1_TestButton->setEnabled(false);
	m_ui->m_Fan1_OnButton->setEnabled(false);
	m_ui->m_Fan1_OffButton->setEnabled(false);
	emit Fan1_Test();
}


void MainWindow::on_m_Fan2_TestButton_clicked()
{
    m_ui->m_Fan2_TestButton->setEnabled(false);
	m_ui->m_Fan2_OnButton->setEnabled(false);
	m_ui->m_Fan2_OffButton->setEnabled(false);
	emit Fan2_Test();
}

void MainWindow::on_m_Fan3_TestButton_clicked()
{
    m_ui->m_Fan3_TestButton->setEnabled(false);
	m_ui->m_Fan3_OnButton->setEnabled(false);
	m_ui->m_Fan3_OffButton->setEnabled(false);
	emit Fan3_Test();
}

void MainWindow::on_m_Fan1_OnButton_clicked()
{
    m_ui->m_Fan1_TestButton->setEnabled(false);
	m_ui->m_Fan1_OnButton->setEnabled(false);
	m_ui->m_Fan1_OffButton->setEnabled(true);
	emit Fan1_On();
}

void MainWindow::on_m_Fan2_OnButton_clicked()
{
	m_ui->m_Fan2_TestButton->setEnabled(false);
	m_ui->m_Fan2_OnButton->setEnabled(false);
	m_ui->m_Fan2_OffButton->setEnabled(true);
	emit Fan2_On();
}

void MainWindow::on_m_Fan3_OnButton_clicked()
{
    m_ui->m_Fan3_TestButton->setEnabled(false);
	m_ui->m_Fan3_OnButton->setEnabled(false);
	m_ui->m_Fan3_OffButton->setEnabled(true);
	emit Fan3_On();
}

void MainWindow::on_m_Fan1_OffButton_clicked()
{
    emit Fan1_Off();
}

void MainWindow::on_m_Fan2_OffButton_clicked()
{
    emit Fan2_Off();
}

void MainWindow::on_m_Fan3_OffButton_clicked()
{
    emit Fan3_Off();
}

void MainWindow::on_m_IACMinusButton_clicked()
{
    if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J)return;
	emit CloseIAC();
}

void MainWindow::on_m_IACPlusButton_clicked()
{
    if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J)return;
	emit OpenIAC();
}

void MainWindow::on_m_AllActuatorsOffButton_clicked()
{
    // Preserve current buttons until the ECU acknowledges the cancellation.
    emit AllActuators_Off();
}
void MainWindow::makeFixedTabsScrollable()
{
  if (!m_ui || !m_ui->Tab_main)
    return;

  QTabWidget *tabs = m_ui->Tab_main;
  for (int i = 0; i < tabs->count(); ++i)
  {
    QWidget *page = tabs->widget(i);
    if (!page || page->property("wrappedInScrollArea").toBool())
      continue;

    const QString title = tabs->tabText(i);
    const QIcon icon = tabs->tabIcon(i);

    // Conserve la taille de conception : les pages historiques du projet
    // font souvent plus de 3000 px de haut. C'est cette taille qui doit
    // devenir la zone défilable, et non la fenêtre principale.
    QSize contentSize = page->size().expandedTo(page->sizeHint())
                                    .expandedTo(page->minimumSizeHint());
    if (contentSize.width() < 1300) contentSize.setWidth(1300);
    if (contentSize.height() < 768) contentSize.setHeight(768);

    tabs->removeTab(i);

    QScrollArea *scroll = new QScrollArea(tabs);
    scroll->setObjectName(I18n::text(7070) /* EN: scrollArea_%1 */.arg(page->objectName()));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(false);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    page->setProperty("wrappedInScrollArea", true);
    page->setParent(scroll);
    page->setMinimumSize(contentSize);
    page->resize(contentSize);
    scroll->setWidget(page);

    tabs->insertTab(i, scroll, icon, title);
  }
}

void MainWindow::onProtocolResponse(quint8 command, QByteArray response)
{
  // Preserve the raw display and existing serial dialogue. A decoded
  // legacy signal receipt is neither a protection state nor a resume proof.
  if(command==quint8(0xD2) && m_reconnectPolicy.connected() &&
     (m_mems->ecuFamily()==MemsEcuFamily::Rosco13_16 ||
      m_mems->ecuFamily()==MemsEcuFamily::Mems19))
    EcuCommunicationLog::note(Mems19Protocol::signalObservationJournal(response));

  if (command == quint8(0xD1) && m_reconnectPolicy.connected() && !m_rawEcuIdText.isEmpty())
  {
    const QString firmware = EcuIdentification::extendedIdentifierFromReply(response);
    if (!firmware.isEmpty())
    {
      const QString reference = EcuIdentification::referenceForExtendedIdentifier(firmware);
      const QString suffix = reference.isEmpty() ? QString() : QString::fromUtf8(" — ") + reference;
      // Preserve the historical header: D1 firmware and verified reference.
      // D0 remains separate for identification, diagnostics and the initial display.
      QString legacyText = I18n::text(7050);
      if (!legacyText.endsWith(QLatin1Char(' '))) legacyText += QLatin1Char(' ');
      m_recordingEcuIdentity = legacyText + firmware + suffix;
      m_ui->m_ecuIdLabel->setText(m_recordingEcuIdentity);
    }
  }

  // Réponse ROSCO reçue depuis MEMSInterface.
  // Cette méthode doit rester exactement compatible avec la déclaration
  // du slot dans mainwindow.h : QByteArray est passé par valeur.
  if (!m_protocolOutput)
    return;

  const QString commandText = QStringLiteral("%1").arg(command, 2, 16, QLatin1Char('0')).toUpper();
  const QString rxHex = response.isEmpty()
      ? I18n::text(7071) /* EN: <no response> */
      : response.toHex(' ').toUpper();

  QString line = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
  line += I18n::text(7072) /* EN:   TX: %1    RX: %2 */ .arg(commandText, rxHex);

  // Décodages utiles pour les commandes de session.
  if (command == 0xF0)
  {
    // Use the same exact normalized reply as the serial worker.
    const auto status=MemsProtocolSafety::modeFromNormalizedReply(
        reinterpret_cast<const std::uint8_t*>(response.constData()),
        static_cast<std::size_t>(response.size()));
    QString mode = I18n::text(7073) /* EN: unknown */;
    if (status == MemsDiagnosticMode::Mode3)
      mode = QStringLiteral("3");
    else if (status == MemsDiagnosticMode::Mode4)
      mode = QStringLiteral("4");
    else if (status == MemsDiagnosticMode::Normal)
      mode = QStringLiteral("5 / 6");

    if (m_protocolModeLabel)
      m_protocolModeLabel->setText(I18n::text(7074) /* EN: Mode: %1  (F0 = %2) */.arg(mode, rxHex));
    line += I18n::text(7075) /* EN:     [Mode diagnostic : %1] */.arg(mode);
  }
  else if (command == 0xD1 && !response.isEmpty())
  {
    QByteArray printable;
    for (char c : response)
    {
      const unsigned char u = static_cast<unsigned char>(c);
      printable.append((u >= 0x20 && u <= 0x7E) ? c : '.');
    }
    line += I18n::text(7076) /* EN:     [ASCII : %1] */.arg(QString::fromLatin1(printable));
  }
  else if (command == 0xD2 && !response.isEmpty())
  {
    line += I18n::text(7077) /* EN:     [D2 diagnostic reply received] */;
  }
  else if (command == 0xD0 && !response.isEmpty())
  {
    line += I18n::text(7078) /* EN:     [ECU identification received] */;
  }

  m_protocolOutput->append(line);
  m_protocolOutput->ensureCursorVisible();
}


void MainWindow::setDefaultFaultLabels()
{
  m_ui->m_faultCode03Label->setText(I18n::text(29253));
  m_ui->m_faultCode11Label->setText(QStringLiteral("11 - ")+I18n::text(29010));
  m_ui->m_faultCode19Label->setText(QStringLiteral("19 - ")+I18n::text(29017));
  m_ui->m_JackCountLabel->setText(I18n::text(29033));
  m_ui->m_JackCountLabel->setToolTip(I18n::text(2972308));
  m_ui->m_JackCount->setChecked(false);
  m_ui->m_RPMSensor->setChecked(false);
  m_ui->m_faultCode08Label->setText(QStringLiteral("08 - ")+I18n::text(2972310));
  m_ui->m_faultCode17Label->setText(QStringLiteral("17 - ")+I18n::text(2972401));
  m_ui->m_faultCode18Label->setText(QStringLiteral("18 - ")+I18n::text(2972402));
  m_ui->m_faultCode17Label->setToolTip(I18n::text(2972403));
  m_ui->m_faultCode18Label->setToolTip(I18n::text(2972313));
}
void MainWindow::rememberNaLabel(QLabel *label)
{
  if(!label || m_naOriginalLabels.contains(label))return;
  m_naOriginalLabels.insert(label,QStringList()<<label->text()<<label->toolTip());
  m_naOriginalMargins.insert(label,label->contentsMargins());
}

void MainWindow::restoreNaPages(bool keep2JRawRows)
{
  if(!keep2JRawRows)clearRawData2JBytes(m_ui->raw);
  for(auto it=m_naOriginalLabels.constBegin();it!=m_naOriginalLabels.constEnd();++it) {
    QLabel *label=it.key();
    label->setText(it.value().value(0));
    label->setToolTip(it.value().value(1));
    label->setContentsMargins(m_naOriginalMargins.value(label));
    label->setProperty("sessionRawStaticHelp",QVariant());
  }
  m_naOriginalLabels.clear();
  m_naOriginalMargins.clear();
  for(QLabel *label:m_naExtraValues) { label->setText(QStringLiteral("--")); label->show(); }
  // Presentation restoration does not end the ECU fault observation session.
}

void MainWindow::clearNaIdentityStatus()
{
  if(!m_naIdentityTipActive)return;
  m_ui->m_ecuIdLabel->setToolTip(m_naIdentityTipOriginal);
  m_naIdentityTipOriginal.clear();
  m_naIdentityTipActive=false;
}

void MainWindow::showNaPages(const Mems16Na::SessionEvidence &na,bool documentationOnly,const mems_data *received)
{
  using namespace Mems16Na;
  const Profile *p=na.readingProfile().documented;
  if(!p&&!documentationOnly)return;
  const auto m=receivedMeasurements(na,documentationOnly?nullptr:received);
  if(documentationOnly) {
    // Only the offline reference has no received sample. A live DLL sample
    // must keep its raw cells even without the independent NA frame capture.
    for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2}) {
      for(int i=0;i<grid->count();++i) {
        int row=0,col=0,rs=0,cs=0;
        grid->getItemPosition(i,&row,&col,&rs,&cs);
        if(row==0||col<2)continue;
        if(QLabel *label=qobject_cast<QLabel*>(grid->itemAt(i)->widget()))
          label->setText(col==2?QStringLiteral("--"):I18n::text(29048));
      }
    }
  }
  // Existing grid, no added rows. New calculated cells are visible only in NA.
  auto extra=[&](QLabel *raw,QGridLayout *grid)->QLabel*{
    if(m_naExtraValues.contains(raw)) {
      QLabel *result=m_naExtraValues.value(raw); result->show(); return result;
    }
    const int index=grid->indexOf(raw);
    if(index<0)return nullptr;
    int row=0,col=0,rs=0,cs=0;
    grid->getItemPosition(index,&row,&col,&rs,&cs);
    if(grid->itemAtPosition(row,3))return nullptr;
    QLabel *result=new QLabel(raw->parentWidget());
    result->setObjectName(raw->objectName()+QStringLiteral("_naCalculated"));
    result->setFont(raw->font());
    result->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    grid->addWidget(result,row,3);
    m_naExtraValues.insert(raw,result);
    result->show();
    return result;
  };
  auto cell=[&](QLabel *name,QLabel *raw,QLabel *result,const QString &title,
                const QString &received,const QString &calculated,const QString &help=QString()){
    rememberNaLabel(name);
    // Raw/result text is restored by the historical poll; save the original
    // raw label tooltip for the one legacy combined word.
    if(!title.isEmpty())name->setText(title);
    if(documentationOnly||received!=QStringLiteral("--"))raw->setText(received);
    if(result)result->setText(calculated);
    // Full text remains accessible through the existing permanent bubble.
    // No extra row or global scroll for multiple simultaneous faults.
    if(documentationOnly) {
      name->setToolTip(help.isEmpty()?documentation(title.isEmpty()?name->text():title):documentation(help));
      name->setProperty("sessionRawReferenceHelp",name->toolTip());
    } else if(!help.isEmpty() || !result)
      name->setToolTip(calculated+(help.isEmpty()?QString():QStringLiteral("\n\n")+help));
  };
  auto row=[&](QLabel *name,QLabel *raw,QLabel *result,int key,
               const Value &v,const QString &calc,const QString &help=QString()){
    cell(name,raw,result,I18n::text(key),rawText(v),calc,help);
  };
  row(m_ui->label_80x04,m_ui->m_80_04,m_ui->r_80_04,29046,m.ambient,numeric(m.ambient,0,QStringLiteral(" °C")));
  row(m_ui->label_80x06,m_ui->m_80_06,m_ui->r_80_06,29047,m.fuel,numeric(m.fuel,0,QStringLiteral(" °C")));
  row(m_ui->label_80x09,m_ui->m_80_09,m_ui->r_80_09,29027,m.throttleVoltage,numeric(m.throttleVoltage,2,QStringLiteral(" V")));
  row(m_ui->label_80x0B,m_ui->m_80_0B,m_ui->r_80_0B,29022,m.pn,
      m.pn.availability==Availability::Available?(m.pn.calculated?QStringLiteral("P/N"):I18n::text(29035)):statusText(m.pn),I18n::text(29045));
  row(m_ui->label_80x0C,m_ui->m_80_0C,m_ui->r_80_0C,29023,m.ac,state(m.ac,29036,29037),I18n::text(29045));
  row(m_ui->label_80x0F,m_ui->m_80_0F,extra(m_ui->m_80_0F,m_ui->HF_table_2),29024,m.idleAmplitude,idleCorrection(m));
  row(m_ui->label_80x10,m_ui->m_80_10,m_ui->r_80_10,29025,m.idleHot,steps(m.idleHot));
  row(m_ui->label_80x11,m_ui->m_80_11,extra(m_ui->m_80_11,m_ui->HF_table_2),29026,m.learnVoltage,numeric(m.learnVoltage,1,QStringLiteral(" V")));
  row(m_ui->label_80x1B,m_ui->m_80_1B,extra(m_ui->m_80_1B,m_ui->HF_table_2),29028,m.ignitionOff,state(m.ignitionOff,29038,29039),I18n::text(29045));
  row(m_ui->label_0x02,m_ui->m_7D_02,m_ui->r_7D_02,6627,m.throttleAngle,numeric(m.throttleAngle,1,QStringLiteral(" °")));
  const auto signedIdle=qualifiedIdleSigned(m);
  cell(m_ui->label_0x13,m_ui->m_7D_13,m_ui->r_7D_13,QString(),rawText(signedIdle),
      numeric(signedIdle,0,QStringLiteral(" RPM")),I18n::text(29054));
  cell(m_ui->label_0x06,m_ui->m_7D_06,m_ui->r_7D_06,QString(),rawText(m.lambdaMv),
      numeric(m.lambdaMv,0,QStringLiteral(" mV")));
  cell(m_ui->label_0x09,m_ui->m_7D_09,m_ui->r_7D_09,QString(),rawText(m.lambdaFault),
      state(m.lambdaFault,7023,7024),I18n::text(29053).arg(state(m.lambdaFault,29038,29039)));
  cell(m_ui->label_0x0A,m_ui->m_7D_0A,m_ui->r_7D_0A,QString(),rawText(m.closedLoop),
      state(m.closedLoop,7025,7026));
  if(!documentationOnly) {
  // Overview is a physical reading, not the service adjustment scale.
  rememberNaLabel(m_ui->m_long_trim_label);
  m_ui->m_long_trim_label->setText(I18n::text(29073));
  m_ui->m_long_trim_label->setToolTip(I18n::text(29029)+QStringLiteral("\n")+numeric(m.injectionTime,0,QStringLiteral(" µs")));
  if(m.injectionTime.availability==Availability::Available)
      m_ui->m_long_trim->setText(QString::number(m.injectionTime.calculated,'f',0)+QStringLiteral(" µs"));
  rememberNaLabel(m_ui->m_JackCountLabel);
  m_ui->m_JackCountLabel->setText(I18n::text(29033)+QStringLiteral(" : ")+
      (m.learnCount.availability==Availability::Available?numeric(m.learnCount,0):m_ui->m_7D_1F->text()));
  m_ui->m_JackCountLabel->setToolTip(I18n::text(2972308));
  rememberNaLabel(m_ui->m_LambdaSensorLabel);
  m_ui->m_LambdaSensorLabel->setToolTip(I18n::text(29053).arg(state(m.lambdaFault,29038,29039)));
  rememberNaLabel(m_ui->m_engineerrorLabel);
  m_ui->m_engineerrorLabel->setToolTip(na.qualifiedPair()?I18n::text(29021):I18n::text(29048));
  }
  row(m_ui->label_0x0B,m_ui->m_7D_0B,m_ui->r_7D_0B,29029,m.injectionTime,numeric(m.injectionTime,0,QStringLiteral(" µs")),I18n::text(29044));
  row(m_ui->label_0x0F,m_ui->m_7D_0F,m_ui->r_7D_0F,29030,m.idleBase,steps(m.idleBase));
  rememberNaLabel(m_ui->m_7D_15);
  m_ui->m_7D_15->setToolTip(QString());
  row(m_ui->label_0x15,m_ui->m_7D_15,extra(m_ui->m_7D_15,m_ui->HF_table),29031,m.idleError,numeric(m.idleError,0,QStringLiteral(" RPM")),I18n::text(29043));
  QLabel *names[]={m_ui->label_0x17,m_ui->label_0x19,m_ui->label_0x1B,m_ui->label_0x1D};
  QLabel *loNames[]={m_ui->label_0x18,m_ui->label_0x1A,m_ui->label_0x1C,m_ui->label_0x1E};
  QLabel *hiRaw[]={m_ui->m_7D_17,m_ui->m_7D_19,m_ui->m_7D_1B,m_ui->m_7D_1D};
  QLabel *loRaw[]={m_ui->m_7D_18,m_ui->m_7D_1A,m_ui->m_7D_1C,m_ui->m_7D_1E};
  QString refHelp=I18n::text(29041);
  if(p&&p->repeatedThrottleReference)refHelp+=QStringLiteral("\n")+I18n::text(29042);
  for(int i=0;i<4;++i) {
    const Value &v=m.throttleReference[i];
    const QString hi=v.availability==Availability::Missing?QStringLiteral("--"):QString::number(v.raw>>8);
    const QString lo=v.availability==Availability::Missing?QStringLiteral("--"):QString::number(v.raw&255);
    cell(names[i],hiRaw[i],extra(hiRaw[i],m_ui->HF_table),I18n::text(29032).arg(i+1),hi,numeric(v,2,QStringLiteral(" TPS")),refHelp);
    rememberNaLabel(loNames[i]);
    loNames[i]->setText(I18n::text(29032).arg(i+1)+QStringLiteral(" (LSB)"));
    loNames[i]->setToolTip(documentation(refHelp));
    if(documentationOnly||lo!=QStringLiteral("--"))loRaw[i]->setText(lo);
    if(auto *out=extra(loRaw[i],m_ui->HF_table))out->setText(numeric(v,2,QStringLiteral(" TPS"))+QStringLiteral(" (LSB)"));
  }
  row(m_ui->label_0x1F,m_ui->m_7D_1F,extra(m_ui->m_7D_1F,m_ui->HF_table),29033,m.learnCount,numeric(m.learnCount,0));
  struct DtcRow {QLabel *name,*raw,*result;Group group;};
  const DtcRow groups[]={
    {m_ui->label_80x0D,m_ui->m_80_0D,m_ui->r_80_0D,Group::Dtc0},
    {m_ui->label_80x0E,m_ui->m_80_0E,m_ui->r_80_0E,Group::Dtc1},
    {m_ui->label_0x05,m_ui->m_7D_05,m_ui->r_7D_05,Group::Dtc2},
    {m_ui->label_0x0E,m_ui->m_7D_0E,m_ui->r_7D_0E,Group::Dtc3},
    {m_ui->label_0x11,m_ui->m_7D_11,m_ui->r_7D_11,Group::Dtc4},
    {m_ui->label_0x16,m_ui->m_7D_16,m_ui->r_7D_16,Group::Dtc5},
    {m_ui->label_0x10,m_ui->m_7D_10,m_ui->r_7D_10,Group::Indirect7D10}};
  for(const auto &r:groups) {
    const auto d=receivedDtc(na,r.group,documentationOnly?nullptr:received);
    cell(r.name,r.raw,r.result,QString(),rawDtc(d),dtcText(p,r.group,d),
         documentationOnly?dtcDocumentation(r.group):dtcHelp(p,r.group));
  }
  const struct {QLabel *name;int key;} retained[]={
    {m_ui->label_80x19,29076},{m_ui->label_80x1A,29077},
    {m_ui->label_0x03,29078},{m_ui->label_0x07,29078},{m_ui->label_0x08,29078}};
  for(const auto &r:retained) {
    rememberNaLabel(r.name);
    r.name->setToolTip(documentation(I18n::text(r.key)));
  }
  m_ui->label_80x1A->setText(I18n::text(29079));
  m_ui->label_0x03->setText(I18n::text(29080));
  m_ui->label_0x10->setText(I18n::text(29081));
  if(documentationOnly) {
    for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2}) {
      for(int row=1;row<grid->rowCount();++row){
        auto *item=grid->itemAtPosition(row,1);
        if(auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr){
          label->setProperty("sessionRawReferenceTitle",label->text());
          label->setProperty("sessionRawReferenceHelp",label->toolTip());
        }
      }
      for(int i=0;i<grid->count();++i) {
        int row=0,col=0,rs=0,cs=0;
        grid->getItemPosition(i,&row,&col,&rs,&cs);
        if(row==0||col<2)continue;
        if(QLabel *label=qobject_cast<QLabel*>(grid->itemAt(i)->widget()))
          label->setText(QStringLiteral("--"));
      }
    }
    for(QGridLayout *grid:{m_ui->HF_table,m_ui->HF_table_2})completeRawCalculatedRows(grid,m_naExtraValues,true);
    setRawFaultText(m_ui->raw,{});
    return; // no diagnosis or change of settings while disconnected
  }
  applyNaFaultLabels(na,received);
}

void MainWindow::applyNaFaultLabels(const Mems16Na::SessionEvidence &na,const mems_data *received)
{
  using namespace Mems16Na;
  const auto *p=na.readingProfile().documented;
  if(!p)return;
  // The existing Errors page has one label/LED per bit. Keep its geometry
  // but replace the legacy meanings only for the confirmed NA profile.
  QLabel *faultLabels[]={
    m_ui->m_faultCode01Label,m_ui->m_faultCode02Label,m_ui->m_faultCode03Label,m_ui->m_faultCode04Label,
    m_ui->m_faultCode05Label,m_ui->m_faultCode06Label,m_ui->m_faultCode07Label,m_ui->m_faultCode08Label,
    m_ui->m_faultCode09Label,m_ui->m_faultCode10Label,m_ui->m_faultCode11Label,m_ui->m_faultCode12Label,
    m_ui->m_faultCode13Label,m_ui->m_faultCode14Label,m_ui->m_faultCode15Label,m_ui->m_faultCode16Label,
    m_ui->m_faultCode17Label,m_ui->m_faultCode18Label,m_ui->m_faultCode19Label,m_ui->m_faultCode20Label,
    m_ui->m_faultCode21Label,m_ui->m_faultCode22Label,m_ui->m_faultCode23Label,m_ui->m_faultCode24Label};
  const Group faultGroups[]={Group::Dtc0,Group::Dtc1,Group::Dtc2};
  for(int g=0;g<3;++g) {
    const auto group=faultGroups[g];
    const auto def=definition(p,group);
    const auto d=receivedDtc(na,group,received);
    for(int i=0;i<8;++i) {
      const unsigned mask=1u<<i;
      QLabel *label=faultLabels[g*8+i];
      rememberNaLabel(label);
      const bool supported=((def.faultMask|def.stateMask)&mask)!=0;
      const int faultNumber=g*8+i+1;
      const QString name=supported?describe(circuit(p,group,mask),mask):
          I18n::text(faultNumber==17?2972401:faultNumber==18?2972402:2972201);
      QString detail=supported?name:I18n::text(2972201);
      if(supported && circuit(p,group,mask)==Circuit::AuxiliaryPtc)
        detail+=QStringLiteral("\n")+I18n::text(29020);
      if(d.availability==Availability::Missing)detail+=QStringLiteral("\n")+I18n::text(29048);
      else if(d.availability==Availability::Unverified)detail+=QStringLiteral("\n")+I18n::text(29063).arg(d.raw);
      else if(def.stateMask&mask)detail+=QStringLiteral("\n")+I18n::text((d.stateBits&mask)?29038:29039);
      else if(def.faultMask&mask)detail+=QStringLiteral("\n")+I18n::text((d.faultBits&mask)?circuitKey(circuit(p,group,mask)):29003);
      label->setText(QStringLiteral("%1 - ").arg(g*8+i+1,2,10,QLatin1Char('0'))+name);
      label->setToolTip(detail+QStringLiteral("\n")+I18n::text(29021));
    }
  }
}

void MainWindow::applyOrdinaryFaultLabels(const Mems16Na::SessionEvidence &naEvidence)
{
  const bool naIdentified=naEvidence.identifiedProfile()!=nullptr;
  const bool knownDtc2=!naIdentified&&MemsExtendedDtc::dtc2Known(naEvidence.firmwareName().c_str());
  const bool short13Dtc2=!naIdentified&&MemsExtendedDtc::short13(naEvidence.firmwareName().c_str());
  const bool syncProfile=MemsExtendedDtc::sync19(naEvidence.firmwareName().c_str());
  if(!naIdentified){
    rememberNaLabel(m_ui->m_faultCode03Label);
    m_ui->m_faultCode03Label->setText(I18n::text(MemsExtendedDtc::pressurePipeLabelKey(naEvidence.firmwareName().c_str(),false)));
    for(QLabel *label:{m_ui->m_faultCode08Label,m_ui->m_faultCode11Label,m_ui->m_faultCode19Label}){
      rememberNaLabel(label);label->setText(label->text().left(2)+QStringLiteral(" - ")+I18n::text(knownDtc2?2972201:2972310));
    }
  }
  if(!naIdentified){
    const bool short13=MemsExtendedDtc::short13(naEvidence.firmwareName().c_str());
    rememberNaLabel(m_ui->m_faultCode17Label);
    rememberNaLabel(m_ui->m_faultCode18Label);
    m_ui->m_faultCode17Label->setText(QStringLiteral("17 - ")+I18n::text(2972401));
    m_ui->m_faultCode18Label->setText(QStringLiteral("18 - ")+I18n::text(2972402));
    m_ui->m_faultCode17Label->setToolTip(I18n::text(short13?2972403:knownDtc2?2972201:2972310));
    m_ui->m_faultCode18Label->setToolTip(I18n::text(short13?2972313:knownDtc2?2972201:2972310));
  }
  if(!naIdentified&&!knownDtc2){
    QLabel *labels[]={m_ui->m_faultCode17Label,m_ui->m_faultCode18Label,m_ui->m_faultCode19Label,
        m_ui->m_faultCode20Label,m_ui->m_faultCode21Label,m_ui->m_faultCode22Label,m_ui->m_faultCode23Label,m_ui->m_faultCode24Label};
    for(int i=0;i<8;++i){
      if(short13Dtc2&&i<2)continue; // stable labels even when fault is absent
      rememberNaLabel(labels[i]);
      labels[i]->setText(QString::number(17+i)+QStringLiteral(" - ")+I18n::text(2972310));
      labels[i]->setToolTip(I18n::text(2972310)); // no technical raw masks in help bubbles
    }
  }
  if(syncProfile){rememberNaLabel(m_ui->m_faultCode21Label);m_ui->m_faultCode21Label->setText(QStringLiteral("21 - ")+I18n::text(29018));}
  if(knownDtc2){
    rememberNaLabel(m_ui->m_faultCode19Label);m_ui->m_faultCode19Label->setText(QStringLiteral("19 - ")+I18n::text(29017));
    for(QLabel *label:{m_ui->m_faultCode20Label,m_ui->m_faultCode23Label}){
      rememberNaLabel(label);label->setText(label->text().left(2)+QStringLiteral(" - ")+I18n::text(2972201));
    }
    rememberNaLabel(m_ui->m_faultCode21Label);m_ui->m_faultCode21Label->setText(QStringLiteral("21 - ")+I18n::text(29018));
    rememberNaLabel(m_ui->m_faultCode22Label);m_ui->m_faultCode22Label->setText(QStringLiteral("22 - ")+I18n::text(29251));
    rememberNaLabel(m_ui->m_faultCode24Label);m_ui->m_faultCode24Label->setText(QStringLiteral("24 - ")+I18n::text(29252));
  }
}
