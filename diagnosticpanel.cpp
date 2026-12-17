#include "legacyhotidle.h"
#include "diagnosticpanel.h"
#include "diagnosticreportfile.h"
#include "mems_structured_display.h"
#include <QRegularExpression>
#include <initializer_list>

#include <QDateTime>
#include <QTimer>
#include <QDialog>
#include <QDialogButtonBox>
#include "workshopinputdialog.h"
#include <QComboBox>
#include "testbook2jsensors.h"
#include "mems2jworkshop.h"
#include "memsinterface.h"
#include <QJsonDocument>
#include <QApplication>
#include <QFile>
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include "ecucommunicationlog.h"
#include <QFont>
#include <QGroupBox>
#include <QEvent>
#include <QStyleOptionGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QObject>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include "i18n.h"
#include "mems16na_presentation.h"
#include "mems16na_received.h"
#include "mems219_units.h"
#include "mems_structured_sample_qt.h"
#include "mems2jprotocol.h"
#include "mems2jfaultpresentation.h"
#include "memscorrection_presentation.h"
#include "mems220_presentation.h"
#include "memsextendeddtc_presentation.h"
#include "faulttextpresentation.h"
#include <QTextEdit>
#include <QTextCursor>
#define tr I18n::text
static QString tb(const char *,const char *,const char *,const char *,const char *,const char *,const char *,const char *);
namespace { constexpr int ReportKeyRole=Qt::UserRole+119; }

namespace {
// Keep the native group-box title and its existing theme styling.
// The export button alone is positioned on the right of the title bar.
class ReportGroupBox final : public QGroupBox
{
public:
    ReportGroupBox(const QString &title,QWidget *parent):QGroupBox(title,parent){}
    void setExportButton(QPushButton *button)
    {
        m_button=button;
        button->installEventFilter(this);
        positionExportButton();
    }
protected:
    bool event(QEvent *e) override
    {
        const bool handled=QGroupBox::event(e);
        switch(e->type()){
        case QEvent::Resize:case QEvent::Show:case QEvent::StyleChange:
        case QEvent::FontChange:case QEvent::LayoutRequest:
            positionExportButton();break;
        default:break;
        }
        return handled;
    }
    bool eventFilter(QObject *object,QEvent *e) override
    {
        if(object==m_button&&(e->type()==QEvent::StyleChange||e->type()==QEvent::FontChange||e->type()==QEvent::Show))
            QTimer::singleShot(0,this,[this](){positionExportButton();});
        return QGroupBox::eventFilter(object,e);
    }
private:
    void positionExportButton()
    {
        if(!m_button||!layout())return;
        QStyleOptionGroupBox option;initStyleOption(&option);
        const QRect titleRect=style()->subControlRect(QStyle::CC_GroupBox,&option,QStyle::SC_GroupBoxLabel,this);
        const QSize size=m_button->sizeHint().expandedTo(m_button->minimumSize());
        const int y=qMax(0,titleRect.center().y()-size.height()/2);
        const QRect content=contentsRect();
        const QMargins margins=layout()->contentsMargins();
        // Reserve only the extra space, if any, needed to keep the report
        // clear of the button; the native title position is not changed.
        const int top=qMax(margins.top(),y+size.height()-content.top());
        if(top!=margins.top())layout()->setContentsMargins(margins.left(),top,margins.right(),margins.bottom());
        m_button->setGeometry(content.right()-margins.right()-size.width()+1,y,size.width(),size.height());
        m_button->raise();
    }
    QPushButton *m_button=nullptr;
};

QString stateFor(bool ok, bool warn = false)
{
    return ok ? I18n::text(6800) /* EN: OK */ : (warn ? I18n::text(6801) /* EN: SURVEILLER */ : I18n::text(6802) /* EN: anomaly */);
}
}

static QString tbTitle();
DiagnosticPanel::DiagnosticPanel(QWidget *parent) : QWidget(parent)
{
    setProperty("sessionWorkshopDialogOwner",true);
    QVBoxLayout *root = new QVBoxLayout(this);

    QHBoxLayout *top = new QHBoxLayout;
    m_status = new QLabel(I18n::text(6803) /* EN: Waiting for ECU data */, this);
    m_score = new QLabel(I18n::text(6804) /* EN: Diagnostics: -- */, this);
    QFont scoreFont = m_score->font();
    scoreFont.setBold(true);
    scoreFont.setPointSize(scoreFont.pointSize() + 2);
    m_score->setFont(scoreFont);
    top->addWidget(m_status, 1);
    top->addWidget(m_score);
    m_testBook=new QPushButton(tbTitle(),this);
    m_testBook->setObjectName(QStringLiteral("testBook2JSensors"));
    m_testBook->hide();m_testBook->setEnabled(false);
    top->addWidget(m_testBook);
    connect(m_testBook,&QPushButton::clicked,this,&DiagnosticPanel::runTestBookSensor);
    root->addLayout(top);

    m_checks = new QTableWidget(0, 4, this);
    m_checks->setHorizontalHeaderLabels(QStringList()
        << I18n::text(6808) /* EN: Check */ << I18n::text(6809) /* EN: Value */
        << I18n::text(6810) /* EN: Status */ << I18n::text(6811) /* EN: Interpretation / action */);
    m_checks->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_checks->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_checks->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_checks->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_checks->horizontalHeader()->setMinimumSectionSize(55);
    m_checks->horizontalHeader()->setStretchLastSection(true);
    m_checks->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_checks->setWordWrap(false);
    m_checks->verticalHeader()->setVisible(false);
    // The diagnostic table owns its readability, without a late UI patch.
    m_checks->setStyleSheet(m_checks->styleSheet()+QStringLiteral(
        "QTableWidget{color:#ffffff;}"
        "QTableWidget:disabled{color:#ffffff;}"
        "QTableWidget::item{color:#ffffff;}"
        "QTableWidget::item:disabled{color:#ffffff;}"));
    root->addWidget(m_checks, 3);

    auto *reportBox = new ReportGroupBox(I18n::text(6812) /* EN: Automatic report */, this);
    QVBoxLayout *reportLayout = new QVBoxLayout(reportBox);
    m_report = new QPlainTextEdit(reportBox);
    m_report->setReadOnly(true);
    reportLayout->addWidget(m_report);
    m_export = new QPushButton(I18n::text(6807) /* EN: Export report */, reportBox);
    reportBox->setExportButton(m_export);
    root->addWidget(reportBox, 2);

    connect(m_export, &QPushButton::clicked, this, &DiagnosticPanel::exportReport);
    QTimer *freshness=new QTimer(this);freshness->setInterval(500);
    connect(freshness,&QTimer::timeout,this,[this](){
        if(m_coolantFresh.isValid()&&!diagnosticFresh()){
            invalidateCoolantTest(false);
        }
    });
    freshness->start();refreshExportButton();
}

QString DiagnosticPanel::hexByte(quint8 v)
{
    return QStringLiteral("0x%1").arg(v, 2, 16, QLatin1Char('0')).toUpper();
}

void DiagnosticPanel::setEcuId(const QByteArray &id)
{
    // An identity notification is not a new measurement.
    // Never rebuild an expired report or route a structured ECU through ROSCO.
    if(id!=m_ecuId)endNaSession();
    m_ecuId = id;
}

void DiagnosticPanel::checkObservationIdentity(const Mems16Na::SessionEvidence *evidence)
{
    const auto &previous=m_observationIdentity;
    // Missing optional metadata is not evidence that the ECU changed.
    // The transport lifecycle and a proven conflicting identity still reset.
    const bool changed=evidence&&
        ((previous.hasIdentity()&&evidence->hasIdentity()&&previous.identity()!=evidence->identity())||
        (!previous.firmwareName().empty()&&!evidence->firmwareName().empty()&&previous.firmwareName()!=evidence->firmwareName()));
    if(changed){
        m_passive.reset();m_sensorObservation.reset();resetReceivedSensors();resetCoolantTest();
        m_observationIdentity.reset();
    }
    if(evidence&&evidence->hasIdentity()&&(!m_observationIdentity.hasIdentity()||!evidence->firmwareName().empty()))
        m_observationIdentity=*evidence;
}

void DiagnosticPanel::updateData(const mems_data *data,const Mems16Na::SessionEvidence *na)
{
    if (!data)return;
    if(m_showing2J){
        if(!na||!m_structuredEcuName.endsWith(QStringLiteral("80/7D")))endNaSession();
        else {m_mems2jValues.clear();m_mems2jFaults.clear();}
    }
    checkObservationIdentity(na);
    if(na)m_naEvidence=*na;
    else m_naEvidence.reset();
    m_passive.sample(m_naEvidence,data);
    m_sensorObservation.observe(Mems222::sample(m_naEvidence,data));
    // These are received fields of the complete DLL sample, not new physical conversions.
    const int received[]={data->lambda_voltage,data->coolant_temp,data->intake_air_temp,
        data->throttle_pot,data->idle_switch,data->map_kpa};
    for(int i=0;i<6;++i)m_receivedSensors[i].add(received[i],false);
    m_coolantConnected=true;m_coolantFresh.start();
    m_showing2J=false;
    m_last = *data;
    m_haveData = true;
    const auto family=m_testBookWorker?m_testBookWorker->ecuFamily():MemsEcuFamily::Unknown;
    const bool guided=family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19;
    m_testBook->setText(tbTitle());m_testBook->setVisible(guided);m_testBook->setEnabled(guided);
    refreshExportButton();
    rebuild(m_last);
}

bool DiagnosticPanel::clearRecordedAnomalies()
{
    const bool coolant=m_naEvidence.clearRecordedCoolantAnomaly();
    const bool stored=m_sensorObservation.air.stored||m_sensorObservation.tps.stored||
                      m_sensorObservation.map.stored;
    // Reset local sticky fault observations only. Keep the samples, min/max,
    // transitions and the ECU's actual DTC values. The next fresh sample may
    // legitimately record a still-present fault again.
    m_sensorObservation.air.stored=false;
    m_sensorObservation.tps.stored=false;
    m_sensorObservation.map.stored=false;
    return coolant||stored;
}

void DiagnosticPanel::endNaSession()
{
    restoreNaChecksStyle();
    m_passive.reset();m_sensorObservation.reset();resetReceivedSensors();resetCoolantTest();m_coolantConnected=false;
    m_naEvidence.reset();m_observationIdentity.reset();
    m_workshopStart.reset();
    m_mems2jValues.clear();
    m_mems2jFaults.clear();
    m_testBook->hide();m_testBook->setEnabled(false);
    m_showing2J=false;
    m_haveData=false;
    m_checks->setRowCount(0);
    m_status->setText(I18n::text(6803));
    m_score->setText(I18n::text(6804));
    m_report->clear();
    m_reportOriginDirectory.clear();
    m_reportAppendixTitle.clear();
    m_reportStaleText.clear();
    m_report->setExtraSelections({});
    refreshExportButton();
}

bool DiagnosticPanel::diagnosticFresh() const
{
    if(!m_haveData||!m_coolantConnected||!m_coolantFresh.isValid()||m_coolantFresh.elapsed()>3000)return false;
    if(m_showing2J)
        return MemsStructuredSample::fresh(MemsStructuredSample::latestEvidenceReceived(m_mems2jValues),QDateTime::currentMSecsSinceEpoch());
    return true;
}

void DiagnosticPanel::refreshExportButton()
{
    // A previously received report can still be exported, visibly marked as historical.
    m_export->setEnabled(m_haveData);
}

void DiagnosticPanel::addCheck(const QString &name, const QString &value,
                               const QString &state, const QString &advice,const QString &reportKey)
{
    int row = m_checks->rowCount();
    m_checks->insertRow(row);
    m_checks->setItem(row, 0, new QTableWidgetItem(name));
    m_checks->item(row,0)->setData(ReportKeyRole,reportKey);
    m_checks->setItem(row, 1, new QTableWidgetItem(value));
    m_checks->setItem(row, 2, new QTableWidgetItem(state));
    m_checks->setItem(row, 3, new QTableWidgetItem(advice));
    // Use the existing diagnostic result, in the selected language. Neither
    // warning, informational, unavailable nor undecoded states are errors.
    const bool fault=state==I18n::text(6802)||state==I18n::text(6815)||
        state==I18n::text(29051)||state==I18n::text(6853)||state==I18n::text(2982211);
    for (int col=0; col<4; ++col)
      if (QTableWidgetItem *item=m_checks->item(row,col)){
        item->setData(Qt::ForegroundRole, QColor(QStringLiteral("#ffffff")));
        item->setData(FaultTextPresentation::FaultRole,fault);
      }
}

void DiagnosticPanel::refreshFaultTextColors()
{
    const bool dark=FaultTextPresentation::darkTheme();
    const QString style=m_checks->styleSheet();
    // Keep the last existing item colour in the local theme; otherwise
    // use exactly the original application item colour for that theme.
    const int white=style.lastIndexOf(QStringLiteral("QTableWidget::item{color:#ffffff;}"));
    const int light=style.lastIndexOf(QStringLiteral("QTableWidget::item{color:#202936;}"));
    const QColor normal(white>light?"#ffffff":light>=0?"#202936":dark?"#e6e8ee":"#1f2430");
    FaultTextPresentation::applyTableColors(m_checks,normal);

    // Every report row is generated from the same four table fields. Apply
    // only a foreground selection, without changing its text or the export.
    QList<QTextEdit::ExtraSelection> selections;
    const QString report=m_report->toPlainText();
    int from=m_reportAppendixTitle.isEmpty()?0:qMax(0,report.indexOf(m_reportAppendixTitle));
    auto color=[&](int start,int length){
        if(start<0||length<=0)return;
        QTextEdit::ExtraSelection selection;
        selection.cursor=QTextCursor(m_report->document());
        selection.cursor.setPosition(start);
        selection.cursor.setPosition(start+length,QTextCursor::KeepAnchor);
        selection.format.setForeground(FaultTextPresentation::orange(dark));
        selections.append(selection);
    };
    for(int row=0;row<m_checks->rowCount();++row){
        QStringList fields;
        for(int col=0;col<4;++col)if(auto *item=m_checks->item(row,col))fields<<item->text();
        QString line=fields.join(QStringLiteral(" | "));
        if(!m_reportStaleText.isEmpty())line.replace(QStringLiteral(" — ")+m_reportStaleText,QStringLiteral(" *"));
        const int start=report.indexOf(line,from);
        if(start<0)continue;
        if(m_checks->item(row,2)->data(FaultTextPresentation::FaultRole).toBool())color(start,line.size());
        from=start+line.size();
    }
    if(m_showing2J&&m_checks->rowCount()>0&&
       (m_structuredEcuName.endsWith(QStringLiteral("80/7D"))||
        MemsStructuredSample::currentFaultRead(m_mems2jValues,QDateTime::currentMSecsSinceEpoch()))){
        const auto displayedFaults=m_structuredEcuName==QStringLiteral("MEMS 2J")?
            Mems2JFaultPresentation::labels(m_mems2jFaults):m_mems2jFaults;
        for(const QString &fault:displayedFaults){
            const int start=report.indexOf(fault,from);
            if(start<0)continue;
            color(start,fault.size());from=start+fault.size();
        }
    }
    m_report->setExtraSelections(selections);
}

void DiagnosticPanel::rebuild(const mems_data &d)
{
    if(m_naEvidence.readingProfile().documented) { rebuildNa(d); return; }
    restoreNaChecksStyle();
    m_checks->setRowCount(0);
    int issues = 0;
    int warnings = 0;
    bool incomplete = false;

    const bool knownDtc2=MemsExtendedDtc::dtc2Known(m_naEvidence.firmwareName().c_str());
    const auto dtc2=MemsExtendedDtc::diagnosticDtc2(&m_naEvidence,d.dtc2);
    const unsigned fault2=dtc2.faults;
    const auto dtc0=Mems16Na::receivedDtc(m_naEvidence,Mems16Na::Group::Dtc0,&d);
    const auto dtc1=Mems16Na::receivedDtc(m_naEvidence,Mems16Na::Group::Dtc1,&d);
    const MemsExtendedDtc::Result extendedDtc[]={m_naEvidence.extendedDtc(3,d.dtc3),
        m_naEvidence.extendedDtc(4,d.dtc4),m_naEvidence.extendedDtc(5,d.dtc5)};
    bool hasDtc = (dtc0.faultBits || dtc1.faultBits || fault2);
    bool extendedIncomplete=false;
    for(const auto &v:extendedDtc){
        hasDtc=hasDtc||v.faults;
        extendedIncomplete=extendedIncomplete||v.status==MemsExtendedDtc::Status::Missing||
            v.status==MemsExtendedDtc::Status::Unverified;
    }
    const bool incompleteDtc2=dtc2.status==MemsExtendedDtc::Status::Missing||dtc2.status==MemsExtendedDtc::Status::Unverified;
    const bool incompleteDtc=extendedIncomplete||incompleteDtc2||
        dtc0.availability==Mems16Na::Availability::Unverified||dtc1.availability==Mems16Na::Availability::Unverified||
        dtc0.availability==Mems16Na::Availability::Missing||
        dtc1.availability==Mems16Na::Availability::Missing||dtc0.unknownBits||dtc1.unknownBits;
    incomplete=incompleteDtc;
    // Count confirmed faults here, once, not again in their sensor checks.
    const auto countBits=[](unsigned n){int count=0;for(;n;n&=n-1)++count;return count;};
    issues+=countBits(dtc0.faultBits)+countBits(dtc1.faultBits)+countBits(fault2);
    if(dtc2.indicators)++warnings;
    QString allDtc=I18n::text(6814).arg(dtc0.availability==Mems16Na::Availability::Missing?QStringLiteral("--"):hexByte(dtc0.raw),
        dtc1.availability==Mems16Na::Availability::Missing?QStringLiteral("--"):hexByte(dtc1.raw),
        dtc2.status==MemsExtendedDtc::Status::Missing?QStringLiteral("--"):hexByte(dtc2.raw));
    for(int i=0;i<3;++i)
        allDtc+=QStringLiteral("  DTC%1=%2").arg(i+3).arg(extendedDtc[i].status==MemsExtendedDtc::Status::Missing?
            QStringLiteral("--"):hexByte(extendedDtc[i].raw));
    addCheck(I18n::text(6813) /* EN: ECU faults */,allDtc,
             hasDtc ? I18n::text(6815) /* EN: anomaly */ : incompleteDtc?I18n::text(29002):I18n::text(6816) /* EN: OK */,
             hasDtc ? I18n::text(6817) /* EN: Read the relevant bits before clearing anything. */
                    : incompleteDtc?I18n::text(29002):I18n::text(6818) /* EN: No active fault bit in 0x7D/0x80 frames. */);
    // Individual DTC groups supplement the aggregate; do not recount faults.
    const Mems16Na::DtcResult baseDtc[]={dtc0,dtc1};
    for(int group=0;group<2;++group){
        const auto &v=baseDtc[group];
        addCheck(QStringLiteral("DTC %1").arg(group),Mems16Na::rawDtc(v),
            v.faultBits?I18n::text(29051):
            v.availability==Mems16Na::Availability::Missing||v.availability==Mems16Na::Availability::Unverified||v.unknownBits?I18n::text(6849):I18n::text(6816),
            Mems16Na::dtcText(m_naEvidence.readingProfile().documented,static_cast<Mems16Na::Group>(group),v,m_naEvidence.firmwareName().c_str()));
    }
    // Observe the same historical bit for every ordinary-frame ECU, without
    // presenting its circuit assignment as proven on unqualified firmware.
    const bool qualifiedCoolant=m_naEvidence.coolantFaultMappingQualified();
    if(m_naEvidence.coolantFaultSeenAt()){
        addCheck(I18n::text(qualifiedCoolant?2972901:2974101),
            QDateTime::fromMSecsSinceEpoch(m_naEvidence.coolantFaultSeenAt()).toString(QStringLiteral("hh:mm:ss")),
            I18n::text(qualifiedCoolant?6841:6849),I18n::text(qualifiedCoolant?2972902:2974103));
    }else if(m_naEvidence.coolantFaultAtFirstSample()){
        addCheck(I18n::text(qualifiedCoolant?2972903:2974102),I18n::text(2972904),
            I18n::text(qualifiedCoolant?6841:6849),I18n::text(qualifiedCoolant?2972905:2974103));
    }
    addCheck(QStringLiteral("DTC 2"),MemsExtendedDtc::diagnosticDtc2Raw(&m_naEvidence,d.dtc2),
        fault2?I18n::text(29051):dtc2.indicators?I18n::text(6801):
        (dtc2.status==MemsExtendedDtc::Status::Decoded||dtc2.status==MemsExtendedDtc::Status::NotUsed)?I18n::text(6841):I18n::text(6849),
        MemsExtendedDtc::diagnosticDtc2Text(&m_naEvidence,d.dtc2));
    for(int group=3;group<=5;++group){
        const unsigned legacy=group==3?d.dtc3:group==4?d.dtc4:d.dtc5;
        const auto &r=extendedDtc[group-3];
        if(r.status==MemsExtendedDtc::Status::Missing||r.status==MemsExtendedDtc::Status::Unverified)incomplete=true;
        addCheck(QStringLiteral("DTC %1").arg(group),MemsExtendedDtc::raw(&m_naEvidence,group,legacy),
            r.faults?I18n::text(29051):
                (r.status==MemsExtendedDtc::Status::Missing||r.status==MemsExtendedDtc::Status::Unverified)
                    ?I18n::text(6849):I18n::text(6841),
            MemsExtendedDtc::text(&m_naEvidence,group,int(legacy)));
        // DTC2/10 and DTC3/01 are the same stored synchronization fault on KBHBG009.
        const unsigned duplicate=(group==3&&knownDtc2&&(fault2&0x10))?1u:0u;
        issues+=countBits(r.faults&~duplicate);
    }

    const double battery = d.battery_voltage / 10.0;
    const bool batteryOk = battery >= 11.5 && battery <= 15.2;
    addCheck(I18n::text(6819) /* EN: Battery voltage */, I18n::text(6820) /* EN: %1 V */.arg(battery, 0, 'f', 1),
             stateFor(batteryOk, true),
             battery < 11.5 ? I18n::text(6821) /* EN: Low voltage: check battery, grounds and ECU supply. */
                            : (battery > 15.2 ? I18n::text(6822) /* EN: High voltage: check charging system/regulator. */
                                              : I18n::text(6823) /* EN: Range is consistent for a check while the engine is running. */));
    if (!batteryOk) ++warnings;

    const double coolant = d.coolant_temp;
    const bool coolantPlausible = coolant > 0 && coolant < 250;
    addCheck(I18n::text(2971903),coolantPlausible?QString::number(Mems219::temperatureC(d.coolant_temp))+QStringLiteral(" °C"):I18n::text(29002),
             stateFor(coolantPlausible, true),
             coolantPlausible ? I18n::text(6825) /* EN: Usable value; interpret it according to the ECU's MEMS scale. */
                              : I18n::text(6826) /* EN: Value outside plausible range: check the sensor and its circuit. */);
    if (!coolantPlausible) ++issues;

    const bool rpmPlausible = d.engine_rpm <= 8000;
    addCheck(I18n::text(6827) /* EN: Engine speed */, I18n::text(6828) /* EN: %1 tr/min */.arg(d.engine_rpm),
             stateFor(rpmPlausible, true),
             rpmPlausible ? I18n::text(6829) /* EN: Engine-speed frame is consistent. */
                          : I18n::text(6830) /* EN: Abnormal engine-speed value: check engine-speed signal and wiring. */);
    if (!rpmPlausible) ++issues;

    const bool mapPlausible = d.map_kpa <= 160;
    addCheck(I18n::text(6831) /* EN: MAP */, I18n::text(6832) /* EN: %1 kPa */.arg(d.map_kpa),
             stateFor(mapPlausible, true),
             mapPlausible ? I18n::text(6833) /* EN: Value is within the range decoded by MEMS. */
                          : I18n::text(6834) /* EN: Decoded value out of range: check MAP measurement. */);
    if (!mapPlausible) ++issues;

    const bool tpsFault = (dtc1.faultBits & 0x80) != 0 || (MemsExtendedDtc::short13(m_naEvidence.firmwareName().c_str()) && (fault2 & 0x01) != 0);
    addCheck(I18n::text(6835) /* EN: TPS */, QStringLiteral("%1 / 255").arg(d.throttle_pot),
             tpsFault ? I18n::text(6802) : I18n::text(6849),
             tpsFault
                 ? I18n::text(6836) /* EN: A TPS/TPS-supply fault is reported: check supply, ground and sensor progression. */
                 : I18n::text(2971705));

    const bool lambdaFault = knownDtc2 && (fault2 & 0x04);
    const auto lambdaFrame=Mems217::frame7d(m_naEvidence);
    const auto lambdaByte=[&](unsigned offset,unsigned fallback){
        return Mems217::present(lambdaFrame,offset)?unsigned(lambdaFrame.bytes[offset]):fallback;
    };
    const auto lambdaAux=[&](unsigned offset,unsigned fallback){
        const unsigned raw=lambdaByte(offset,fallback);
        return raw==255&&Mems19FieldFacts::constantFF(m_naEvidence.firmwareName().c_str(),0x7d,offset)
            ?I18n::text(29001):QString::number(raw);
    };
    const unsigned lambdaStatus=lambdaByte(9,d.lambda_sensor_status);
    const auto lambdaState=lambdaStatus<=1?Mems16Na::available(lambdaStatus,lambdaStatus==0):Mems16Na::unverified(lambdaStatus);
    const unsigned loop=lambdaByte(10,d.closed_loop);
    const bool loopQualified=Mems217::ordinaryLoopKnown(m_naEvidence,loop);
    if(!loopQualified)incomplete=true;
    addCheck(I18n::text(6838) /* EN: lambda */,
             I18n::text(6839) /* EN: U=%1  freq=%2  duty=%3  status=%4 */
                 .arg(QString::number(Mems219::lambdaMv(lambdaByte(6,d.lambda_voltage)))+QStringLiteral(" mV")).arg(lambdaAux(7,d.lambda_sensor_frequency))
                 .arg(lambdaAux(8,d.lambda_sensor_dutycycle)).arg(Mems16Na::state(lambdaState,6672,6671)+QStringLiteral(" (%1)").arg(lambdaStatus)),
             lambdaFault ? I18n::text(6840) /* EN: anomaly */ : loopQualified?I18n::text(6841):I18n::text(6849),
             lambdaFault ? I18n::text(6842) /* EN: Lambda circuit/supply fault: check heater, supply and wiring. */
                         : !loopQualified?I18n::text(2974301)
                         : (loop ? I18n::text(6843) /* EN: Closed loop active: lambda corrections are being applied. */
                                          : I18n::text(6844) /* EN: Closed loop is currently inactive; interpret together with temperature and engine conditions. */));

    const auto shortReading=Mems219::correctionReading(m_naEvidence,true,d.short_term_fuel_trim);
    const auto longReading=Mems219::correctionReading(m_naEvidence,false,d.long_term_fuel_trim);
    const int shortFuelTrim=shortReading.value;
    const bool shortQualified=shortReading.kind==Mems219::CorrectionKind::Qualified;
    const bool longQualified=longReading.kind==Mems219::CorrectionKind::Qualified;
    if(!shortQualified||!longQualified)incomplete=true;
    const bool trimWatch=shortQualified&&qAbs(shortFuelTrim)>20;
    addCheck(I18n::text(6845) /* EN: Corrections fuel */,
             I18n::text(6846) /* EN: short-term=%1  long-term=%2 */
                 .arg(MemsCorrection::detail(shortReading,true))
                 .arg(MemsCorrection::detail(longReading,false)),
             shortQualified?stateFor(!trimWatch,true):I18n::text(6849),
             trimWatch ? I18n::text(6847) /* EN: Large correction: check for air leaks, fuel pressure/supply, injection or lambda measurement before changing settings. */
                       : shortQualified?I18n::text(6848):I18n::text(29002));
    if (trimWatch) ++warnings;

    // Vérification indicative MEMS 1.3/1.6 : moteur tournant, tension
    // entre 13,5 et 14,5 V. Une durée isolée ne prouve pas une panne de bobine.
    const double coilTime = static_cast<double>(d.coil_time) * 0.002;
    const bool batteryNear14 = battery >= 13.5 && battery <= 14.5;
    const bool coilOk = coilTime >= 2.0 && coilTime <= 3.5;
    QString coilState;
    QString coilAdvice;
    if (d.engine_rpm == 0) {
        coilState = I18n::text(6849) /* EN: NOT EVALUATED */;
        coilAdvice = I18n::text(18122) /* EN: Engine stopped; no automatic coil diagnosis. */;
    } else if (!batteryNear14) {
        coilState = I18n::text(6849) /* EN: NOT EVALUATED */;
        coilAdvice = I18n::text(6850) /* EN: Reference check requires 13.5–14.5 V. */;
    } else if (coilOk) {
        coilState = I18n::text(6851) /* EN: OK */;
        coilAdvice = I18n::text(6852) /* EN: Indicative 2.0–3.5 ms range. */;
    } else if (coilTime > 4.0) {
        coilState = I18n::text(6853) /* EN: POSSIBLE ANOMALY */;
        coilAdvice = I18n::text(6854) /* EN: Over 4.0 ms: verify the primary circuit; not proof of a bad coil. */;
        ++issues;
    } else if (coilTime > 3.5) {
        coilState = I18n::text(6855) /* EN: WATCH */;
        coilAdvice = I18n::text(18121) /* EN: Over 3.5 to 4.0 ms: monitor. */;
        ++warnings;
    } else {
        coilState = I18n::text(6855) /* EN: WATCH */;
        coilAdvice = I18n::text(6856) /* EN: Below 2.0 ms: verify the reading and supply. */;
        ++warnings;
    }
    addCheck(I18n::text(6857) /* EN: Coil charge time */, I18n::text(6858) /* EN: %1 ms  | battery %2 V */.arg(coilTime, 0, 'f', 2).arg(battery, 0, 'f', 1),
             coilState, coilAdvice);

    // Décodage du champ 7D14-15. La correction de -3 n'est pas une constante :
    // elle correspond au réglage actuel « Position ralenti chaud » (idle_hot - 35).
    const int raw7d1415 = LegacyHotIdle::raw(d.idle_error2,d.uk10);
    const int hotIdleCorrection = LegacyHotIdle::adjustment(d.idle_hot);
    const int hotIdleErrorCorrected = LegacyHotIdle::corrected(raw7d1415,d.idle_hot);
    const auto extended=Mems220::decode(m_naEvidence,&d);
    if(Mems220::hasReceivedFields(m_naEvidence,&d)){
        using Mems16Na::Availability;
        auto add=[&](int title,const Mems16Na::Value &field,const QString &value,int help,bool fresh=true){
            const bool qualified=fresh&&field.availability==Availability::Available;
            if(!qualified)incomplete=true;
            addCheck(I18n::text(title),fresh?Mems220::displayed(field,value):QStringLiteral("--"),
                I18n::text(qualified?6841:6849),I18n::text(help));
        };
        add(29031,extended.idleError,Mems220::idleError(extended),29043);
        add(29026,extended.learnVoltage,Mems220::voltage(extended),29054);
        add(29025,extended.hotPosition,Mems16Na::steps(extended.hotPosition),29054);
        add(29024,extended.idleCorrection,Mems16Na::numeric(extended.idleCorrection,0,QStringLiteral(" RPM")),29054);
        for(unsigned i=0;i<4;++i){
            const auto &ref=extended.references[i];
            addCheck(I18n::text(29032).arg(i+1),Mems220::reference(extended,i),
                I18n::text(ref.availability==Availability::Available?6841:6849),I18n::text(2972004));
        }
        add(29033,extended.learnCount,Mems220::count(extended),29054);
        const bool fresh=m_coolantConnected&&m_coolantFresh.isValid()&&m_coolantFresh.elapsed()<=3000;
        const int inputHelp=Mems220::pnAcKnown(m_naEvidence)?2972316:2972307;
        add(Mems220::pnTitle(m_naEvidence),extended.dn,Mems220::pnState(m_naEvidence,extended.dn),inputHelp,fresh);
        add(Mems220::acTitle(m_naEvidence),extended.ac,Mems220::acState(m_naEvidence,extended.ac),inputHelp,fresh);
        add(29028,extended.ignition80,Mems220::ignitionOffState(extended.ignition80),2972307,fresh);
        add(2972303,extended.ignition7d,Mems220::ignitionOnState(extended.ignition7d),2972307,fresh);
        addCheck(Mems220::fanTitle(m_naEvidence),fresh?Mems220::inputState(extended.fanRequest):QStringLiteral("--"),
            I18n::text(fresh&&extended.fanRequest.availability==Availability::Available?6841:6849),I18n::text(2972318));
        if(Mems217::ordinary19(m_naEvidence)){
            const auto decoded=Mems16Na::receivedMeasurements(m_naEvidence,&d);
            addCheck(I18n::text(29024)+QStringLiteral(" (80/0F)"),Mems220::idleAmplitudeText(decoded.idleAmplitude),
                I18n::text(decoded.idleAmplitude.availability==Availability::Available?6841:6849),I18n::text(2972314));
            const auto adjustment=Mems219::ordinaryIgnitionAdjustment(m_naEvidence,&d);
            addCheck(I18n::text(6643),Mems220::ignitionAdjustmentText(adjustment),
                I18n::text(adjustment.availability==Availability::Available?6841:6849),I18n::text(2972315));
        }
    } else {
    const bool hotIdleErrorOk = qAbs(hotIdleErrorCorrected) <= 15;
    addCheck(I18n::text(6859) /* EN: Hot idle error */,
             I18n::text(6860) /* EN: %1 ECU | brut 7D14-15=%2 | correction=%3 */
                 .arg(hotIdleErrorCorrected).arg(raw7d1415).arg(hotIdleCorrection),
             stateFor(hotIdleErrorOk, true),
             I18n::text(6897) /* EN: Decoding: (raw 7D14-15 - 32768) - Hot idle position correction. The correction follows the value configured in the Settings tab; it is not hard-coded. The indicative value is consistent when it remains close to zero. */);
    if (!hotIdleErrorOk) ++warnings;
    }

    const bool iacEvaluable=d.engine_rpm>0&&d.idle_switch==0&&d.uk3!=0;
    const bool iacSuspicious = iacEvaluable&&d.iac_position==0&&d.idle_error>=50;
    addCheck(I18n::text(6861) /* EN: IAC idle command */,
             I18n::text(6862) /* EN: position=%1  error=%2 */.arg(d.iac_position).arg(d.idle_error),
             !iacEvaluable?I18n::text(6849):iacSuspicious?I18n::text(6863):I18n::text(6864),
             !iacEvaluable?I18n::text(29054):iacSuspicious?I18n::text(6865):I18n::text(6866));
    if (iacSuspicious) ++issues;

    addPassiveChecks();
    addSensorObservations();
    const int total = issues * 2 + warnings;
    for(int row=0;row<m_checks->rowCount();++row){
        const QString state=m_checks->item(row,2)->text();
        if(state==I18n::text(6849)||state==I18n::text(29002))incomplete=true;
    }
    QString level=issues?I18n::text(6873):warnings?I18n::text(6872):I18n::text(6871);
    if(incomplete)level+=QStringLiteral(" — ")+I18n::text(2973301);
    m_score->setText(I18n::text(6874) /* EN: Diagnostics : %1  |  %2 anomaly(s), %3 warning(s) */.arg(level).arg(issues).arg(warnings));
    m_status->setText(I18n::text(6875) /* EN: Last analysis : %1  |  score interne=%2 */
                      .arg(QDateTime::currentDateTime().toString("dd/MM/yyyy hh:mm:ss")).arg(total));
    captureReport(buildReport());
    refreshFaultTextColors();
}

QString DiagnosticPanel::buildReport() const
{
    if (!m_haveData)
        return I18n::text(6878) /* EN: No ECU data available. */;
    if (m_showing2J)
    {
        QStringList report;
        const bool partial=m_structuredEcuName.endsWith(QStringLiteral("80/7D"));
        const qint64 received=MemsStructuredSample::latestEvidenceReceived(m_mems2jValues);
        const QString stamp=received>0?QDateTime::fromMSecsSinceEpoch(received).toString(QStringLiteral("dd/MM/yyyy hh:mm:ss")):I18n::text(29048);
        report << QStringLiteral("ECU MEMS MANAGER — %1").arg(m_structuredEcuName)
               << I18n::text(2982200).arg(stamp)
               << (partial?I18n::text(2982201)
                  :m_structuredEcuName==QStringLiteral("MEMS 2J")
                  ? I18n::text(2982202)
                  : I18n::text(2982203));
        for(int row=0;row<m_checks->rowCount();++row){
            QStringList fields;
            for(int col=0;col<4;++col)if(m_checks->item(row,col))fields<<m_checks->item(row,col)->text();
            report<<fields.join(QStringLiteral(" | "));
        }
        // A valid 61 response need not contain a documented numeric field.
        // Keep the original raw payload in the report, with its own date.
        const auto packets=m_mems2jValues.value(QStringLiteral("_measurement_packets")).toMap();
        const auto times=m_mems2jValues.value(QStringLiteral("_measurement_packets_at")).toMap();
        for(auto it=packets.cbegin();it!=packets.cend();++it){
            const auto payload=it.value().toByteArray();
            const qint64 ms=times.value(it.key()).toLongLong();
            if(payload.isEmpty()||ms<=0)continue;
            report<<I18n::text(29062).arg(QStringLiteral("61/")+it.key())+QStringLiteral(" : ")+
                QString::fromLatin1(payload.toHex(' ').toUpper())+QStringLiteral(" — ")+
                QDateTime::fromMSecsSinceEpoch(ms).toString(QStringLiteral("dd/MM/yyyy hh:mm:ss"));
        }
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const bool is2J=m_structuredEcuName==QStringLiteral("MEMS 2J");
        const auto receipt=is2J?Mems2JProtocol::faultReportReceipt(m_mems2jValues,now):Mems2JProtocol::FaultReportReceipt{};
        const bool current=is2J?receipt.current:MemsStructuredSample::currentFaultRead(m_mems2jValues,now);
        const bool complete=is2J?receipt.complete:(!partial&&current&&m_mems2jValues.value(QStringLiteral("_faults_complete")).toBool());
        if (!complete)report<<I18n::text(29048);
        const auto unassigned=is2J?receipt.unassigned:m_mems2jValues.value(QStringLiteral("_faults_uninterpreted")).toStringList();
        if(!unassigned.isEmpty()){
            if(is2J&&!current)report<<I18n::text(2974001);
            report<<I18n::text(29002)<<unassigned;
        }
        if (complete && unassigned.isEmpty() && m_mems2jFaults.isEmpty())
            report << (m_structuredEcuName==QStringLiteral("MEMS 3")?I18n::text(2974302):I18n::text(2982204));
        else if(!m_mems2jFaults.isEmpty()){
            if(!partial&&!current)
                report<<I18n::text(2974001);
            report << (is2J?Mems2JFaultPresentation::labels(m_mems2jFaults):m_mems2jFaults);
        }
        return report.join(QLatin1Char('\n'));
    }

    if(m_naEvidence.readingProfile().documented)return buildNaReport();
    const mems_data &d = m_last;
    QStringList lines;
    lines<<I18n::text(6879).trimmed()
         <<I18n::text(6880).arg(QDateTime::currentDateTime().toString("dd/MM/yyyy hh:mm:ss")).trimmed();
    if(!m_ecuId.isEmpty())lines<<I18n::text(6881).arg(QString::fromLatin1(m_ecuId.toHex(' ').toUpper())).trimmed();
    const auto dtc0=Mems16Na::receivedDtc(m_naEvidence,Mems16Na::Group::Dtc0,&d);
    const auto dtc1=Mems16Na::receivedDtc(m_naEvidence,Mems16Na::Group::Dtc1,&d);
    const auto dtc2=MemsExtendedDtc::diagnosticDtc2(&m_naEvidence,d.dtc2);
    lines<<I18n::text(6882).arg(hexByte(dtc0.raw),hexByte(dtc1.raw),hexByte(dtc2.raw)).trimmed();
    // Exactly one export entry per displayed check, without localized title filters.
    for(int row=0;row<m_checks->rowCount();++row){
        QStringList fields;
        for(int col=0;col<4;++col)if(m_checks->item(row,col))fields<<m_checks->item(row,col)->text();
        lines<<fields.join(QStringLiteral(" | "));
    }
    lines<<I18n::text(6883).arg(Mems219::coilMs(d.coil_time),0,'f',2).trimmed();
    if(!Mems220::hasReceivedFields(m_naEvidence,&d)){
        const int raw=LegacyHotIdle::raw(d.idle_error2,d.uk10);
        lines<<I18n::text(6884).arg(raw).arg(LegacyHotIdle::adjustment(d.idle_hot))
              .arg(LegacyHotIdle::corrected(raw,d.idle_hot)).trimmed();
    }
    lines<<I18n::text(6885).arg(d.engine_rpm).arg(d.map_kpa).arg(d.battery_voltage/10.0,0,'f',1)
        .arg(d.throttle_pot).arg(d.iac_position).arg(d.idle_error).trimmed();
    lines<<I18n::text(6886).arg(d.coolant_temp).arg(d.intake_air_temp).arg(d.lambda_voltage)
        .arg([&]{const auto frame=Mems217::frame7d(m_naEvidence);
            const unsigned loop=Mems217::present(frame,10)?frame.bytes[10]:d.closed_loop;
            return Mems217::ordinaryLoopKnown(m_naEvidence,loop)?I18n::text(loop?6887:6888):I18n::text(29063).arg(loop);}()).trimmed();
    lines<<m_score->text()<<I18n::text(6890).trimmed();
    return lines.join(QLatin1Char('\n'));
}

namespace {
enum ReportGroup { ReportFaults, ReportSensors, ReportInjection, ReportIgnition, ReportActuators, ReportStarting, ReportOther, ReportGroupCount };
bool reportNamed(const QString &name,std::initializer_list<int> ids)
{
    for(int id:ids)if(name==I18n::text(id))return true;
    return false;
}
int reportGroup(const QString &key,const QString &name)
{
    if(key==QStringLiteral("report_dtc")||name.startsWith(QStringLiteral("DTC"))||
       name==QStringLiteral("7D/10")||reportNamed(name,{6813,297419742,2982225}))return ReportFaults;
    if(key==QStringLiteral("report_starting")||key==QStringLiteral("rpm")||
       key==QStringLiteral("primary_sync")||key==QStringLiteral("secondary_sync")||
       key==QStringLiteral("engine_cranking")||key==QStringLiteral("engine_started")||
       key==QStringLiteral("sync_loss_logged")||reportNamed(name,{6827}))return ReportStarting;
    // Keep the main report selective: raw words, calibration references,
    // undocumented keys and internal strategy details remain in the annex.
    if(key==QStringLiteral("report_injection_comparison")||
       key.startsWith(QStringLiteral("injection_calculated"))||
       key.startsWith(QStringLiteral("injection_electrical"))||
       key==QStringLiteral("lambda_feedback_percent")||key==QStringLiteral("lambda_other_correction_percent")||
       key==QStringLiteral("closed_loop")||reportNamed(name,{6845,29029,29055}))return ReportInjection;
    if(key==QStringLiteral("report_coil_comparison")||
       (key.startsWith(QStringLiteral("coil"))&&(key.endsWith(QStringLiteral("_ms"))||key.endsWith(QStringLiteral("_us"))))||
       key==QStringLiteral("ignition_advance_deg")||key==QStringLiteral("ignition_correction_deg")||
       reportNamed(name,{6857,6643}))return ReportIgnition;
    if(key==QStringLiteral("idle_steps")||key==QStringLiteral("rpm_error")||
       key==QStringLiteral("idle_target_correction_rpm")||key==QStringLiteral("purge_requested_percent")||
       key.startsWith(QStringLiteral("output_request_"))||reportNamed(name,{6859,6861,29025,29030,29031}))return ReportActuators;
    if(key==QStringLiteral("coolant_c")||key==QStringLiteral("intake_c")||key==QStringLiteral("oil_c")||
       key==QStringLiteral("ambient_c")||key==QStringLiteral("fuel_temp_c")||
       key==QStringLiteral("map_kpa")||key==QStringLiteral("throttle_deg")||key==QStringLiteral("throttle_mv")||
       key==QStringLiteral("battery_v")||key==QStringLiteral("lambda_voltage_v")||key==QStringLiteral("lambda_mv")||
       reportNamed(name,{6819,2971903,6831,6835,6838,29027,29046,29047}))return ReportSensors;
    return ReportOther;
}
QString reportHeading(int group)
{
    switch(group){
    case ReportFaults:return tb("Défauts et points à contrôler","Faults and checks","Fehler und Prüfpunkte","Guasti e controlli","Fallos y comprobaciones","Avarias e verificações","Storingen en controles","故障と点検項目");
    case ReportSensors:return tb("Capteurs et alimentation","Sensors and power supply","Sensoren und Versorgung","Sensori e alimentazione","Sensores y alimentación","Sensores e alimentação","Sensoren en voeding","センサーと電源");
    case ReportInjection:return tb("Injection et richesse","Injection and mixture","Einspritzung und Gemisch","Iniezione e miscela","Inyección y mezcla","Injeção e mistura","Injectie en mengsel","噴射と混合気");
    case ReportIgnition:return tb("Allumage","Ignition","Zündung","Accensione","Encendido","Ignição","Ontsteking","点火");
    case ReportActuators:return tb("Actionneurs et ralenti — états reçus","Actuators and idle — received states","Aktuatoren und Leerlauf — empfangene Zustände","Attuatori e minimo — stati ricevuti","Actuadores y ralentí — estados recibidos","Atuadores e ralenti — estados recebidos","Actuatoren en stationair — ontvangen toestanden","アクチュエーターとアイドル — 受信状態");
    case ReportStarting:return tb("Démarrage et synchronisation","Starting and synchronization","Start und Synchronisation","Avviamento e sincronizzazione","Arranque y sincronización","Arranque e sincronização","Starten en synchronisatie","始動と同期");
    default:return QString();
    }
}
QString reportFieldLabel(const QString &key,const QString &name,bool mems3)
{
    if(key.isEmpty()||key!=name)return name;
    for(const auto list:{MemsStructuredDisplay::fields(mems3),MemsStructuredDisplay::additional2JFields()})
        for(int i=0;i<list.count;++i){
            const auto &f=list.rows[i];
            if(key==QString::fromLatin1(f.key))
                return mems3&&f.label?I18n::text(f.label):I18n::mems2JFieldLabel(key,f.label,f.rawLabel);
        }
    return name;
}
}
void DiagnosticPanel::captureReport(const QString &technical)
{
    m_reportOriginDirectory=EcuCommunicationLog::currentDirectory();
    m_reportStaleText=I18n::text(2974001);
    m_reportAppendixTitle=tb("ANNEXE TECHNIQUE — relevé intégral","TECHNICAL APPENDIX — complete record","TECHNISCHER ANHANG — vollständiger Datensatz","APPENDICE TECNICA — registrazione integrale","ANEXO TÉCNICO — registro completo","ANEXO TÉCNICO — registo integral","TECHNISCHE BIJLAGE — volledig verslag","技術付録 — 全記録");
    QStringList groups[ReportGroupCount];
    QStringList attention;
    const QRegularExpression datePrefix(QStringLiteral("^\\d{2}/\\d{2}/\\d{4} \\d{2}:\\d{2}:\\d{2}"));
    const auto heading=tb("RAPPORT DE DIAGNOSTIC AUTOMOBILE","VEHICLE DIAGNOSTIC REPORT","FAHRZEUGDIAGNOSEBERICHT","RAPPORTO DI DIAGNOSI AUTO","INFORME DE DIAGNÓSTICO DEL VEHÍCULO","RELATÓRIO DE DIAGNÓSTICO AUTOMÓVEL","VOERTUIGDIAGNOSERAPPORT","車両診断レポート");
    QStringList lines{heading,QString(heading.size(),QLatin1Char('=')),
        technical.section(QLatin1Char('\n'),0,1),
        m_score->text(),QString(),
        tb("* = donnée non actualisée ; date de chaque mesure dans l’annexe. Une absence de défaut signalé ne garantit pas l’absence de panne.",
           "* = stale reading; each measurement date is in the appendix. No reported fault does not guarantee fault-free operation.",
           "* = nicht aktueller Messwert; Einzelzeitpunkte im Anhang. Kein gemeldeter Fehler garantiert keine Fehlerfreiheit.",
           "* = misura non aggiornata; data di ogni misura in appendice. Nessun guasto segnalato non garantisce assenza di guasti.",
           "* = medición no actualizada; fecha de cada medida en el anexo. Ningún fallo indicado no garantiza ausencia de averías.",
           "* = medição não atualizada; data de cada medida no anexo. Ausência de avaria assinalada não garante ausência de falhas.",
           "* = niet-actuele meting; meetdatums in de bijlage. Geen gemelde storing garandeert geen storingsvrije werking.",
           "* = 未更新の測定値。各測定日時は付録に記載。故障表示なしでも故障がないとは限りません。")};
    if(m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 3")&&m_mems2jValues.contains(QStringLiteral("VIN")))
        lines.insert(4,QStringLiteral("VIN : ")+m_mems2jValues.value(QStringLiteral("VIN")).toString());
    // Keep the existing ECU interpretations and diagnostic states. Do not
    // derive a new DTC, a physical actuator result or a universal threshold.
    for(int row=0;row<m_checks->rowCount();++row){
        const auto *nameItem=m_checks->item(row,0),*valueItem=m_checks->item(row,1),
                   *stateItem=m_checks->item(row,2),*adviceItem=m_checks->item(row,3);
        if(!nameItem||!valueItem||!stateItem||!adviceItem)continue;
        const QString name=nameItem->text(),key=nameItem->data(ReportKeyRole).toString(),
            value=valueItem->text(),state=stateItem->text(),advice=adviceItem->text();
        const int group=reportGroup(key,name);
        const bool fault=stateItem->data(FaultTextPresentation::FaultRole).toBool();
        const bool warning=state==I18n::text(6801)||state==I18n::text(6855);
        if(group==ReportOther&&!fault&&!warning)continue;
        const bool stale=state.contains(m_reportStaleText);
        const bool dated=datePrefix.match(state).hasMatch();
        const bool mems3=m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 3");
        const QString label=reportFieldLabel(key,name,mems3);
        QString displayValue=value;
        // Generic MEMS 3 rows retain their original raw table value. In
        // the summary attach only units from its existing field catalogue.
        if(mems3&&key==name&&!key.isEmpty()){
            const auto list=MemsStructuredDisplay::fields(true);
            for(int i=0;i<list.count;++i){
                const auto &field=list.rows[i];
                if(key!=QString::fromLatin1(field.key))continue;
                const QString unit=QString::fromUtf8(field.unit);
                if(!unit.isEmpty()&&unit!=QStringLiteral("0/1")&&value!=QStringLiteral("--"))
                    displayValue+=QStringLiteral(" ")+unit;
                break;
            }
        }
        // In the main body use the actual fault description, not a raw
        // register dump. The original code and value are in the annex.
        const bool rawDtc=group==ReportFaults&&key!=QStringLiteral("report_dtc")&&
            (name.startsWith(QStringLiteral("DTC"))||name==QStringLiteral("7D/10")||name==I18n::text(6813));
        QString line=QStringLiteral("- ")+label;
        if(!rawDtc&&!displayValue.isEmpty())line+=QStringLiteral(" : ")+displayValue;
        if(stale)line+=QStringLiteral(" *");
        if(!dated&&!state.isEmpty()&&state!=m_reportStaleText)line+=QStringLiteral(" — ")+state;
        if((group==ReportFaults||fault||warning||key.startsWith(QStringLiteral("report_")))&&!advice.isEmpty()){
            // Retain full help/detail in the appendix, but make each main
            // entry readable even when its diagnostic guidance is multiline.
            QString detail=advice;
            // Legacy DTC advice contains a decoded result followed by a
            // complete reference guide. Keep the result in the main report,
            // not the repeated entire guide; the annex retains both.
            if(rawDtc)detail=detail.section(QLatin1Char('\n'),0,0);
            detail.replace(QLatin1Char('\n'),QStringLiteral("\n  "));
            line+=QStringLiteral("\n  ")+detail;
        }
        if(group==ReportFaults||fault||warning)attention<<line;
        if(group!=ReportOther&&group!=ReportFaults)groups[group]<<line;
    }
    const auto unavailable=tb("Aucune information exploitable dans ce relevé.","No usable information in this record.","Keine auswertbaren Angaben in diesem Datensatz.","Nessuna informazione utilizzabile in questo rilevamento.","Sin información utilizable en este registro.","Sem informação utilizável neste registo.","Geen bruikbare informatie in dit verslag.","この記録に利用可能な情報がありません。");
    lines<<QString()<<reportHeading(ReportFaults)<<QStringLiteral("----------------------------------------");
    if(attention.isEmpty())lines<<unavailable;else lines<<attention;
    for(int g=ReportSensors;g<ReportOther;++g){
        lines<<QString()<<reportHeading(g)<<QStringLiteral("----------------------------------------");
        if(groups[g].isEmpty())lines<<unavailable;else lines<<groups[g];
    }
    lines<<QString()<<tb("CONCLUSIONS","CONCLUSIONS","SCHLUSSFOLGERUNGEN","CONCLUSIONI","CONCLUSIONES","CONCLUSÕES","CONCLUSIES","結論")
         <<tb("Vérifier les défauts et les points signalés avant tout remplacement. Les états de commande ne prouvent pas le fonctionnement physique. Consulter les journaux de session pour les essais actifs et l’annexe pour les données non résumées.",
               "Check reported faults and observations before replacing parts. Command states do not prove physical operation. See session logs for active tests and the appendix for data not summarized.",
               "Gemeldete Fehler und Prüfpunkte vor Teiletausch prüfen. Befehlszustände beweisen keine physische Funktion. Aktive Tests siehe Sitzungsprotokoll, weitere Daten im Anhang.",
               "Verificare guasti e osservazioni prima di sostituire componenti. Gli stati dei comandi non provano il funzionamento fisico. Consultare i registri per le prove attive e l’appendice per gli altri dati.",
               "Comprobar fallos y observaciones antes de sustituir piezas. Los estados de mando no prueban el funcionamiento físico. Consultar registros de sesión para pruebas activas y anexo para otros datos.",
               "Verificar avarias e observações antes de substituir peças. Estados de comando não provam funcionamento físico. Consultar registos de sessão para testes ativos e anexo para outros dados.",
               "Controleer gemelde storingen en waarnemingen vóór vervanging. Opdrachttoestanden bewijzen geen fysieke werking. Zie sessielogboeken voor actieve tests en de bijlage voor overige gegevens.",
               "部品交換前に故障表示と観測結果を確認してください。指令状態は実作動を証明しません。作動試験はセッションログ、その他のデータは付録を参照してください。");
    QString appendix=technical;
    if(!m_reportStaleText.isEmpty())appendix.replace(QStringLiteral(" — ")+m_reportStaleText,QStringLiteral(" *"));
    lines<<QString()<<m_reportAppendixTitle<<QStringLiteral("========================================")<<appendix;
    m_report->setPlainText(lines.join(QLatin1Char('\n')));
}
QString DiagnosticPanel::formattedDiagnosticReport() const
{
    // The preview and exported file share the same snapshot. A report that
    // lost communication keeps its original values and stale warning.
    return m_reportAppendixTitle.isEmpty()?QString():m_report->toPlainText();
}

void DiagnosticPanel::exportReport()
{
    if(m_haveData&&!diagnosticFresh())invalidateCoolantTest(false);
    const QString snapshot=formattedDiagnosticReport();
    if(snapshot.isEmpty()){
        QMessageBox::information(this,I18n::text(6891),I18n::text(6892));return;
    }
    // Freeze both report and session before opening the nested dialog.
    // Automatic reconnection or a session rename must not mix two ECUs.
    const QString origin=m_reportOriginDirectory;
    const QString session=EcuCommunicationLog::resolveDirectory(origin);
    const auto failure=[&](const QString &detail){
        QMessageBox::warning(this,I18n::text(6895),I18n::text(6896)+QStringLiteral("\n")+detail);
    };
    if(session.isEmpty()){
        failure(tb("Dossier d’origine du rapport introuvable.","Original report folder unavailable.","Ursprünglicher Berichtsordner nicht verfügbar.","Cartella originale del rapporto non disponibile.","Carpeta original del informe no disponible.","Pasta original do relatório indisponível.","Oorspronkelijke rapportmap niet beschikbaar.","レポートの元フォルダーが見つかりません。"));
        return;
    }
    const QString suggested=QDir(session).filePath(QStringLiteral("diagnostic_mems_%1.txt").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss_zzz"))));
    const QString fileName=QFileDialog::getSaveFileName(this,I18n::text(6893),suggested,I18n::text(6894),nullptr,QFileDialog::DontConfirmOverwrite);
    if(fileName.isEmpty())return;
    const QString resolved=EcuCommunicationLog::resolveDirectory(origin);
    const QString selectedDir=QDir::cleanPath(QFileInfo(fileName).absolutePath());
#ifdef Q_OS_WIN
    const auto caseMode=Qt::CaseInsensitive;
#else
    const auto caseMode=Qt::CaseSensitive;
#endif
    if(resolved.isEmpty()||(selectedDir.compare(QDir::cleanPath(session),caseMode)!=0&&
                            selectedDir.compare(QDir::cleanPath(resolved),caseMode)!=0)){
        failure(tb("Le rapport doit rester dans son dossier de session d’origine.","The report must stay in its original session folder.","Der Bericht muss im ursprünglichen Sitzungsordner bleiben.","Il rapporto deve restare nella cartella della sessione originale.","El informe debe permanecer en la carpeta de su sesión original.","O relatório deve permanecer na pasta da sessão original.","Het rapport moet in de oorspronkelijke sessiemap blijven.","レポートは元のセッションフォルダーに保存してください。")+QStringLiteral("\n")+QDir::toNativeSeparators(resolved.isEmpty()?session:resolved));
        return;
    }
    QString saved,error;
    if(!DiagnosticReportFile::save(resolved,QFileInfo(fileName).fileName(),snapshot,&saved,&error)){
        failure(QDir::toNativeSeparators(resolved)+QStringLiteral("\n")+error);return;
    }
    QMessageBox::information(this,I18n::text(6893),
        tb("Rapport enregistré :","Report saved:","Bericht gespeichert:","Rapporto salvato:","Informe guardado:","Relatório guardado:","Rapport opgeslagen:","レポートを保存しました：")+QStringLiteral("\n")+QDir::toNativeSeparators(saved));
}


void DiagnosticPanel::update2JData(const QVariantMap &values, const QStringList &faults,
                                   const QString &family, const Mems16Na::SessionEvidence *ordinaryEvidence)
{
    if(!m_showing2J||m_structuredEcuName!=family){
        const bool sameOrdinary=ordinaryEvidence&&family.endsWith(QStringLiteral("80/7D"))&&
            m_haveData&&m_coolantConnected&&(!m_showing2J||m_structuredEcuName==family);
        if(!sameOrdinary)endNaSession();
        else restoreNaChecksStyle();
    }
    if(ordinaryEvidence){
        checkObservationIdentity(ordinaryEvidence);
        m_naEvidence=*ordinaryEvidence;
        m_passive.sample(m_naEvidence);
        m_sensorObservation.observe(Mems222::sample(m_naEvidence));
        const auto a=Mems217::frame80(m_naEvidence), b=Mems217::frame7d(m_naEvidence);
        const unsigned offsets[]={6,3,5,9,10,7};
        for(int i=0;i<6;++i){
            const auto frame=i==0?b:a;
            if(Mems217::present(frame,offsets[i]))m_receivedSensors[i].add(frame.bytes[offsets[i]],false);
        }
    }
    m_showing2J=true;
    m_structuredEcuName=family;
    m_haveData=true;
    m_mems2jValues=values;
    if(family==QStringLiteral("MEMS 2J"))m_workshopStart.observe(values,QDateTime::currentMSecsSinceEpoch());
    m_mems2jFaults=family==QStringLiteral("MEMS 2J")?
        Mems2JProtocol::faultReportReceipt(values,QDateTime::currentMSecsSinceEpoch()).faults:faults;
    m_coolantConnected=true;m_coolantFresh.start();
    if(!diagnosticFresh()){
        invalidateCoolantTest(false);
        return;
    }
    refreshExportButton();
    m_testBook->setText(tbTitle());
    const auto protocol=m_testBookWorker?m_testBookWorker->ecuFamily():MemsEcuFamily::Unknown;
    const bool guided=family==QStringLiteral("MEMS 2J")||family==QStringLiteral("MEMS 3")||
        (ordinaryEvidence&&(protocol==MemsEcuFamily::Rosco13_16||protocol==MemsEcuFamily::Mems19));
    m_testBook->setVisible(guided);
    m_testBook->setEnabled(guided);
    rebuildStructured();
}

void DiagnosticPanel::showOfflinePresentation(const QString &family)
{
    endNaSession();
    if(family==QStringLiteral("MEMS 2J")||family==QStringLiteral("MEMS 3")){
        m_structuredEcuName=family;
        m_testBook->setText(tbTitle());
        m_testBook->setVisible(true);
        m_testBook->setEnabled(false);
        rebuildStructured(true);
        m_report->clear();
    }else{
        m_status->setText(family+QStringLiteral(" — ")+I18n::text(6803));
        m_testBook->setVisible(family==QStringLiteral("MEMS 1.3")||family==QStringLiteral("MEMS 1.6")||family==QStringLiteral("MEMS 1.9"));
        m_testBook->setEnabled(false);
    }
}

void DiagnosticPanel::rebuildStructured(bool offline)
{
    const auto &family=m_structuredEcuName;
    const auto &values=m_mems2jValues;
    const auto faults=family==QStringLiteral("MEMS 2J")?
        Mems2JFaultPresentation::labels(m_mems2jFaults):m_mems2jFaults;
    m_checks->setRowCount(0);
    const bool partial=family.endsWith(QStringLiteral("80/7D"));
    const qint64 received=MemsStructuredSample::latestEvidenceReceived(values);
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    const QString stampText=received>0?QDateTime::fromMSecsSinceEpoch(received).toString(QStringLiteral("dd/MM/yyyy hh:mm:ss")):I18n::text(29048);
    m_status->setText(QStringLiteral("%1 — %2").arg(family,stampText));
    if(family.endsWith(QStringLiteral("80/7D"))){
        m_score->setText(I18n::text(2982205));
        addCheck(I18n::text(2982206),family,I18n::text(2982207),
                 I18n::text(2982208));
        for(auto it=values.cbegin();it!=values.cend();++it)
            if(!it.key().startsWith(QLatin1Char('_')))
                addCheck(it.key(),it.value().toString(),I18n::text(2982209),I18n::text(2982210));
        if(m_naEvidence.partialPair()){
            for(int group=0;group<=5;++group){
                const auto g=static_cast<Mems16Na::Group>(group);
                const auto v=Mems16Na::receivedDtc(m_naEvidence,g,nullptr);
                addCheck(QStringLiteral("DTC %1").arg(group),Mems16Na::rawDtc(v),
                    v.faultBits?I18n::text(29051):
                    v.availability==Mems16Na::Availability::Missing||v.availability==Mems16Na::Availability::Unverified||v.unknownBits?I18n::text(6849):I18n::text(6816),
                    Mems16Na::dtcText(m_naEvidence.readingProfile().documented,g,v,m_naEvidence.firmwareName().c_str()));
            }
        }
        for(const auto &fault:faults)
            addCheck(QStringLiteral("DTC"),fault,I18n::text(2982211),
                     I18n::text(2982212));
        addCheck(QStringLiteral("DTC"),faults.isEmpty()?QStringLiteral("--"):QString::number(faults.size())+QStringLiteral("+"),
                 I18n::text(29048),I18n::text(2982213));
        addPassiveChecks();addSensorObservations();
        captureReport(buildReport());
        refreshFaultTextColors();
        return;
    }
    const bool is2J=family==QStringLiteral("MEMS 2J");
    const auto receipt=is2J?Mems2JProtocol::faultReportReceipt(values,now):Mems2JProtocol::FaultReportReceipt{};
    const bool currentFaultRead=is2J?receipt.current:MemsStructuredSample::currentFaultRead(values,now);
    const bool complete=is2J?receipt.complete:values.value(QStringLiteral("_faults_complete")).toBool();
    const bool interpreted=is2J?receipt.interpreted():MemsStructuredSample::faultInterpretationComplete(values);
    m_score->setText(QStringLiteral("%1 : %2")
         .arg(family==QStringLiteral("MEMS 3")?I18n::text(2982214):
                  I18n::text(2982215))
         .arg(!currentFaultRead?QStringLiteral("--"):
            interpreted?QString::number(faults.size()):
            faults.isEmpty()?QStringLiteral("--"):QString::number(faults.size())+QStringLiteral("+")));

    addCheck(I18n::text(2982206),family,
             I18n::text(2982207),family==QStringLiteral("MEMS 3")
               ? I18n::text(2982216)
               : I18n::text(2982217));
    auto stamp=[&](const QString &key){
        const qint64 ms=MemsStructuredSample::receivedAt(values,key);
        QString result=ms>0?QDateTime::fromMSecsSinceEpoch(ms).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")):I18n::text(29048);
        // A VIN and the raw identification receipt are fixed to this
        // connected MEMS 3 session; their timestamps are acquisition dates,
        // not a periodic sensor freshness requirement.
        const bool sessionIdentity=family==QStringLiteral("MEMS 3")&&
            (key==QStringLiteral("VIN")||key==QStringLiteral("VIN_raw")||key==QStringLiteral("ECU_identification_raw"))&&
            ms>0&&!values.value(QStringLiteral("_terminal_receipt")).toBool();
        if(!sessionIdentity&&!MemsStructuredSample::fieldCurrentForReport(values,key,now))result+=QStringLiteral(" — ")+I18n::text(2974001);
        return result;
    };
    QStringList shown;
    if(offline&&family==QStringLiteral("MEMS 3")){
        const auto list=MemsStructuredDisplay::fields(true);
        for(int i=0;i<list.count;++i){
            const auto &f=list.rows[i];
            addCheck(I18n::text(f.label),QStringLiteral("--"),I18n::text(29048),
                     QString::fromLatin1(f.packet)+QStringLiteral(" ")+QString::fromUtf8(f.unit));
        }
    }
    if(family==QStringLiteral("MEMS 2J")){
        for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()})
            for(int i=0;i<list.count;++i){
                const auto &f=list.rows[i];const QString key=QString::fromLatin1(f.key);
                if(key==QStringLiteral("faults_raw")||(!offline&&!values.contains(key))||shown.contains(key))continue;
                shown<<key;
                const QString name=I18n::mems2JFieldLabel(key,f.label,f.rawLabel);
                const QString unit=QString::fromUtf8(f.unit);
                if(offline){
                    addCheck(name,QStringLiteral("--"),I18n::text(29048),QString::fromLatin1(f.packet)+QStringLiteral(" ")+unit);
                    continue;
                }
                QString reading=MemsStructuredSample::diagnosticNumberText2J(values.value(key));
                if(unit==QStringLiteral("0/1"))reading=I18n::text(values.value(key).toBool()?29038:29039);
                else if(!unit.isEmpty())reading+=QStringLiteral(" ")+unit;
                addCheck(name,reading,stamp(key),QString::fromLatin1(f.packet),key);
            }
        // Automatic workshop assessment in the existing diagnostic table.
        // Do not mix channels from different packets or infer physical faults from commands.
        if(!offline){
            using namespace Mems2JWorkshop;
            const auto observed=tb("Observation calculateur","ECU observation","Steuergerätebeobachtung","Osservazione ECU","Observación ECU","Observação ECU","ECU-waarneming","ECU 観察");
            const auto unavailable=I18n::text(29048);
            const auto guidance=tb("Comparer les voies logiques ; confirmer électriquement avant de remplacer une pièce.","Compare logical channels; verify electrically before replacing parts.","Logische Kanäle vergleichen; vor Teiletausch elektrisch prüfen.","Confrontare i canali logici; verificare elettricamente prima di sostituire componenti.","Comparar canales lógicos; comprobar eléctricamente antes de sustituir piezas.","Comparar canais lógicos; verificar eletricamente antes de substituir peças.","Vergelijk logische kanalen; controleer elektrisch vóór vervanging.","論理チャンネルを比較し、部品交換前に電気的に確認。");
            for(bool injection:{true,false}){
                const auto spread=compare(values,now,injection);
                const auto title=injection?tb("Comparaison des voies d'injection","Injection channel comparison","Vergleich Einspritzkanäle","Confronto canali iniezione","Comparación canales de inyección","Comparação canais de injeção","Vergelijking injectiekanalen","噴射チャンネル比較"):
                    tb("Comparaison des charges de bobines","Coil charge comparison","Vergleich Spulenladezeiten","Confronto carica bobine","Comparación carga de bobinas","Comparação carga de bobinas","Vergelijking bobinelaadtijden","コイル充電時間比較");
                const auto result=spread.complete?QStringLiteral("n=%1 | min [%2]=%3 ms | max [%4]=%5 ms | Δ=%6 ms")
                    .arg(spread.count).arg(spread.minSlot).arg(spread.minimum,0,'f',3).arg(spread.maxSlot).arg(spread.maximum,0,'f',3).arg(spread.difference(),0,'f',3):QStringLiteral("--");
                addCheck(title,result,spread.complete?observed:unavailable,guidance,
                    injection?QStringLiteral("report_injection_comparison"):QStringLiteral("report_coil_comparison"));
            }
            const auto liveStart=starting(values,now);
            const bool historical=(liveStart==StartEvidence::Unavailable||liveStart==StartEvidence::NotCranking)&&m_workshopStart.at>0;
            const auto start=historical?m_workshopStart.evidence:liveStart;
            QString startText,advice;
            switch(start){
            case StartEvidence::RpmZero:
                startText=tb("Démarrage signalé, régime reçu nul","Cranking reported, received RPM zero","Startvorgang gemeldet, Drehzahl null","Avviamento segnalato, giri nulli","Arranque indicado, RPM cero","Arranque indicado, RPM zero","Start gemeld, toerental nul","始動中、受信回転数ゼロ");
                advice=tb("Vérifier le signal vilebrequin, son câblage et la rotation réelle.","Check crankshaft signal, wiring and actual rotation.","Kurbelwellensignal, Verkabelung und tatsächliche Drehung prüfen.","Controllare segnale albero motore, cablaggio e rotazione reale.","Comprobar señal del cigüeñal, cableado y giro real.","Verificar sinal da cambota, cablagem e rotação real.","Controleer krukassignaal, bedrading en werkelijke rotatie.","クランク信号、配線、実際の回転を確認。");break;
            case StartEvidence::PrimaryNotSynchronized:
                startText=tb("Régime reçu, synchronisation primaire absente","RPM received, primary synchronization absent","Drehzahl empfangen, Primärsynchronisation fehlt","Giri ricevuti, sincronizzazione primaria assente","RPM recibidas, sin sincronización primaria","RPM recebidas, sincronização primária ausente","Toerental ontvangen, primaire synchronisatie ontbreekt","回転数受信、一次同期なし");
                advice=tb("Contrôler capteur vilebrequin, connectique et cible mécanique.","Check crankshaft sensor, connector and mechanical target.","Kurbelwellensensor, Stecker und Geberrad prüfen.","Controllare sensore albero motore, connettore e ruota fonica.","Comprobar sensor del cigüeñal, conector y rueda fónica.","Verificar sensor da cambota, ficha e roda fónica.","Controleer krukassensor, stekker en triggerwiel.","クランクセンサー、コネクター、ターゲットを確認。");break;
            case StartEvidence::PrimarySynchronized:
                startText=tb("Régime et synchronisation primaire reçus","RPM and primary synchronization received","Drehzahl und Primärsynchronisation empfangen","Giri e sincronizzazione primaria ricevuti","RPM y sincronización primaria recibidas","RPM e sincronização primária recebidas","Toerental en primaire synchronisatie ontvangen","回転数と一次同期を受信");
                advice=tb("Poursuivre les contrôles d'alimentation carburant, d'allumage et de compression si le moteur ne part pas.","If the engine does not start, continue fuel supply, ignition and compression checks.","Bei Nichtstart Kraftstoffversorgung, Zündung und Kompression prüfen.","Se il motore non parte, controllare alimentazione carburante, accensione e compressione.","Si no arranca, comprobar combustible, encendido y compresión.","Se não pegar, verificar combustível, ignição e compressão.","Controleer bij niet starten brandstoftoevoer, ontsteking en compressie.","始動しない場合は燃料供給、点火、圧縮を確認。");break;
            default:
                startText=QStringLiteral("--");
                advice=tb("Observer pendant une tentative de démarrage ; données fraîches nécessaires.","Observe during a start attempt; fresh readings required.","Beim Startversuch beobachten; aktuelle Daten erforderlich.","Osservare durante l'avviamento; servono dati recenti.","Observar durante el arranque; se requieren datos recientes.","Observar durante o arranque; são necessários dados recentes.","Observeer tijdens startpoging; actuele gegevens vereist.","始動試行中に観察。新しいデータが必要。");break;
            }
            const auto startStatus=historical?
                tb("Dernière observation","Last observation","Letzte Beobachtung","Ultima osservazione","Última observación","Última observação","Laatste waarneming","前回の観察")+QStringLiteral(" — ")+QDateTime::fromMSecsSinceEpoch(m_workshopStart.at).toString(QStringLiteral("HH:mm:ss.zzz")):
                startText==QStringLiteral("--")?unavailable:observed;
            addCheck(tb("Diagnostic du démarrage","Starting diagnosis","Startdiagnose","Diagnosi avviamento","Diagnóstico de arranque","Diagnóstico de arranque","Startdiagnose","始動診断"),startText,startStatus,advice,QStringLiteral("report_starting"));
        }
        // A matching advertised calibration name only selects documentary
        // reference values; it never confirms the ECU's calibration bytes.
        const auto reference=MemsStructuredSample::miniMpiReference2J(values,now);
        if(!reference.isEmpty()){
            const QString state=I18n::mems2JAdditionalText(QStringLiteral("Référence MM2 — non mesurée"));
            const QString caution=I18n::mems2JAdditionalText(QStringLiteral("Identifiant 61/32 concordant ; contenu réel non vérifié"));
            addCheck(I18n::mems2JAdditionalText(QStringLiteral("Calibration de référence")),reference,state,caution);
            const auto analog=MemsStructuredSample::miniMpiAnalogReference2J();
            for(int index=0;index<analog.size();++index){
                const auto &r=analog.at(index);
                addCheck(I18n::mems2JAdditionalText(QStringLiteral("ADC %1 — %2")).arg(index).arg(I18n::mems2JAdditionalText(QString::fromUtf8(r.name))),
                    I18n::mems2JAdditionalText(QStringLiteral("Bas %1 ; haut %2 ; secours %3")).arg(r.low).arg(r.high).arg(r.backup),
                    state,I18n::mems2JAdditionalText(QStringLiteral("Valeurs ADC brutes de référence ; aucun défaut déduit")));
            }
            for(const auto &r:MemsStructuredSample::miniMpiFunctionalReference2J())
                addCheck(QString::fromLatin1(r.symbol),I18n::mems2JAdditionalText(QString::fromUtf8(r.value)),state,
                    I18n::mems2JAdditionalText(QStringLiteral("Brut %1 ; conditions d’activation à respecter")).arg(r.raw));
        }
        const auto registers=values.value(QStringLiteral("_faults_2j_registers")).toMap();
        for(auto it=registers.cbegin();it!=registers.cend();++it){
            const auto r=it.value().toMap();
            addCheck(QStringLiteral("61/19 — ")+it.key(),r.value(QStringLiteral("raw")).toString(),
                stamp(QStringLiteral("faults_raw")),r.value(QStringLiteral("complete")).toBool()?I18n::text(2982218):I18n::text(29048));
        }
    }
    for (auto it=values.cbegin();it!=values.cend();++it)
    {
        if(it.key().startsWith(QLatin1Char('_'))||shown.contains(it.key()))continue;
        addCheck(it.key(),it.value().toString(),stamp(it.key()),
                 it.key().endsWith(QStringLiteral("_raw"))
                    ? I18n::text(2982218)
                    : I18n::text(2982219),it.key());
    }
    addCheck(family==QStringLiteral("MEMS 3")?I18n::text(2982220):
             I18n::text(2982221),
             values.value(QStringLiteral("faults_raw"),QStringLiteral("--")).toString(),
             stamp(QStringLiteral("faults_raw")),
             family==QStringLiteral("MEMS 3")
                ? I18n::text(2982222)
                : I18n::text(2982223));
    for (const QString &fault : faults)
        addCheck(family==QStringLiteral("MEMS 3")?QStringLiteral("DTC MEMS 3"):
                 I18n::text(297419742),fault,
                 currentFaultRead?I18n::text(2982211):I18n::text(2974001),I18n::text(2982224),QStringLiteral("report_dtc"));
    if(!currentFaultRead||!complete)
        addCheck(QStringLiteral("DTC"),QStringLiteral("--"),I18n::text(6849),I18n::text(29048));
    else if (faults.isEmpty()&&interpreted)
        addCheck(family==QStringLiteral("MEMS 3")?QStringLiteral("DTC MEMS 3"):I18n::text(2982225),
                 family==QStringLiteral("MEMS 3")?I18n::text(2974302):I18n::text(2982226),
                 I18n::text(2982227),I18n::text(2982228),QStringLiteral("report_dtc"));
    const auto unassigned=is2J?receipt.unassigned:values.value(QStringLiteral("_faults_uninterpreted")).toStringList();
    for(const auto &raw:unassigned)
        addCheck(QStringLiteral("61/19"),raw,I18n::text(29002),
                 currentFaultRead?I18n::text(29112):I18n::text(2974001));
    captureReport(buildReport());
    refreshFaultTextColors();
}

void DiagnosticPanel::restoreNaChecksStyle()
{
    if(!m_naStyleActive)return;
    m_checks->setStyleSheet(m_naOriginalChecksStyle);
    m_naOriginalChecksStyle.clear();
    m_naStyleActive=false;
}

void DiagnosticPanel::rebuildNa(const mems_data &d)
{
    using namespace Mems16Na;
    const auto *p=m_naEvidence.readingProfile().documented;
    if(!p)return;
    if(!m_naStyleActive) {
        m_naOriginalChecksStyle=m_checks->styleSheet();
        m_naStyleActive=true;
    }
    const bool dark=qApp&&qApp->property("ecuDarkTheme").toBool();
    const QString style=m_naOriginalChecksStyle+(dark?QString():QStringLiteral(
        "QTableWidget{color:#202936;}QTableWidget:disabled{color:#536172;}"
        "QTableWidget::item{color:#202936;}QTableWidget::item:disabled{color:#536172;}"));
    if(m_checks->styleSheet()!=style)m_checks->setStyleSheet(style);
    m_checks->setRowCount(0);
    int issues=0,warnings=0;
    bool incomplete=false;
    const QString info=I18n::text(6841);
    const QString notEvaluated=I18n::text(6849);
    auto add=[&](const QString &name,const QString &value,const QString &state,const QString &advice) {
        addCheck(name,value,state,advice);
        const int row=m_checks->rowCount()-1;
        for(int col=0;col<4;++col) {
            auto *item=m_checks->item(row,col);
            // Respect the active palette and retain the complete multi-fault detail.
            item->setData(Qt::ForegroundRole,QVariant());
            item->setToolTip(name+QStringLiteral("\n")+value+QStringLiteral("\n")+state+QStringLiteral("\n")+advice);
        }
    };
    add(I18n::text(29049),QString::fromLatin1(p->firmware),info,I18n::text(29050));
    const bool coolantMapping=m_naEvidence.coolantFaultMappingQualified();
    if(m_naEvidence.coolantFaultSeenAt()) {
        const QString observed=QDateTime::fromMSecsSinceEpoch(m_naEvidence.coolantFaultSeenAt()).toString(QStringLiteral("hh:mm:ss"));
        add(I18n::text(coolantMapping?2972901:2974101),observed,coolantMapping?info:notEvaluated,
            I18n::text(coolantMapping?2972902:2974103));
    } else if(m_naEvidence.coolantFaultAtFirstSample()) {
        add(I18n::text(coolantMapping?2972903:2974102),I18n::text(2972904),coolantMapping?info:notEvaluated,
            I18n::text(coolantMapping?2972905:2974103));
    }
    const Group groups[]={Group::Dtc0,Group::Dtc1,Group::Dtc2,Group::Dtc3,Group::Dtc4,Group::Dtc5,Group::Indirect7D10};
    for(int i=0;i<7;++i) {
        const auto r=Mems16Na::receivedDtc(m_naEvidence,groups[i],&d);
        if(r.availability==Availability::Missing||r.availability==Availability::Unverified||r.unknownBits)incomplete=true;
        for(unsigned bit=1;bit<=128;bit<<=1) {
            if(r.faultBits&bit)++issues;
            if(r.unknownBits&bit)++warnings;
        }
        const QString name=i<6?QStringLiteral("DTC %1").arg(i):QStringLiteral("7D/10");
        const QString state=r.availability==Availability::Missing?notEvaluated:
            r.faultBits?I18n::text(29051):r.unknownBits||r.availability==Availability::Unverified?I18n::text(29002):
            r.availability==Availability::NotUsed?info:r.stateBits?info:I18n::text(6816);
        add(name,rawDtc(r),state,
            dtcText(p,groups[i],r)+QStringLiteral("\n")+dtcHelp(p,groups[i]));
    }
    // updateData() already received a complete current DLL sample.
    // Missing auxiliary packet capture must not hide these measurements.
    const auto m=receivedMeasurements(m_naEvidence,&d);
    // The complete current sample supplies the independent fields. Missing
    // auxiliary trace alone does not make the diagnostic incomplete; the
    // per-field and per-DTC checks determine that below.
    // Retain the existing independent consistency checks. No threshold from
    // the old dimensionless correction or the old idle-error formula is reused.
    const double battery=d.battery_voltage/10.0;
    const bool batteryOk=battery>=11.5&&battery<=15.2;
    add(I18n::text(6819),I18n::text(6820).arg(battery,0,'f',1),stateFor(batteryOk,true),
        battery<11.5?I18n::text(6821):battery>15.2?I18n::text(6822):I18n::text(6823));
    if(!batteryOk)++warnings;
    const bool coolantOk=d.coolant_temp>0&&d.coolant_temp<250;
    add(I18n::text(2971903),coolantOk?QString::number(Mems219::temperatureC(d.coolant_temp))+QStringLiteral(" °C"):I18n::text(29002),stateFor(coolantOk,true),I18n::text(coolantOk?6825:6826));
    if(!coolantOk)++issues;
    const bool rpmOk=d.engine_rpm<=8000;
    add(I18n::text(6827),I18n::text(6828).arg(d.engine_rpm),stateFor(rpmOk,true),I18n::text(rpmOk?6829:6830));
    if(!rpmOk)++issues;
    const bool mapOk=d.map_kpa<=160;
    add(I18n::text(6831),I18n::text(6832).arg(d.map_kpa),stateFor(mapOk,true),I18n::text(mapOk?6833:6834));
    if(!mapOk)++issues;
    const auto dtc1=receivedDtc(m_naEvidence,Group::Dtc1,&d),dtc2=receivedDtc(m_naEvidence,Group::Dtc2,&d);
    add(I18n::text(29027),numeric(m.throttleVoltage,2,QStringLiteral(" V")),
        (dtc1.faultBits&0x80)?I18n::text(29051):info,
        (dtc1.faultBits&0x80)?describe(Circuit::ThrottlePot,0x80):I18n::text(6837));
    QString lambda=state(m.closedLoop,6843,6844);
    if(m.lambdaFault.availability==Availability::Available)
        lambda+=QStringLiteral(" ; ")+I18n::text(29053).arg(I18n::text(m.lambdaFault.calculated?29038:29039));
    else lambda+=QStringLiteral(" ; ")+statusText(m.lambdaFault);
    if(((dtc2.faultBits&4)&&circuit(p,Group::Dtc2,4)==Circuit::LambdaHeater)||
       ((dtc1.faultBits&4)&&circuit(p,Group::Dtc1,4)==Circuit::LambdaHeater))
        lambda+=QStringLiteral(" ; ")+describe(Circuit::LambdaHeater,4);
    add(I18n::text(6838),numeric(m.lambdaMv,0,QStringLiteral(" mV")),info,lambda);
    add(I18n::text(29029),numeric(m.injectionTime,0,QStringLiteral(" µs")),notEvaluated,
        I18n::text(29044)+QStringLiteral(" ")+I18n::text(29054));
    add(I18n::text(29031),numeric(m.idleError,0,QStringLiteral(" RPM")),notEvaluated,
        I18n::text(29043)+QStringLiteral(" ")+I18n::text(29054));
    add(I18n::text(29025),steps(m.idleHot),info,I18n::text(29054));
    add(I18n::text(29030),steps(m.idleBase),info,I18n::text(29054));
    for(unsigned i=0;i<4;++i)
        add(I18n::text(29032).arg(i+1),numeric(m.throttleReference[i],2,QStringLiteral(" TPS")),
            m.throttleReference[i].availability==Availability::Available?info:notEvaluated,I18n::text(29041));
    const auto input=Mems220::decode(m_naEvidence,&d);
    add(I18n::text(29028),Mems220::ignitionOffState(input.ignition80),
        input.ignition80.availability==Availability::Available?info:notEvaluated,I18n::text(2972307));
    add(I18n::text(2972303),Mems220::ignitionOnState(input.ignition7d),
        input.ignition7d.availability==Availability::Available?info:notEvaluated,I18n::text(2972307));
    add(I18n::text(29046),numeric(m.ambient,0,QStringLiteral(" °C")),info,I18n::text(29054));
    add(I18n::text(29047),numeric(m.fuel,0,QStringLiteral(" °C")),info,I18n::text(29054));
    const double coilTime=static_cast<double>(d.coil_time)*0.002;
    QString coilState,coilAdvice;
    if(d.engine_rpm==0) {coilState=notEvaluated;coilAdvice=I18n::text(18122);}
    else if(battery<13.5||battery>14.5) {coilState=notEvaluated;coilAdvice=I18n::text(6850);}
    else if(coilTime>=2.0&&coilTime<=3.5) {coilState=I18n::text(6851);coilAdvice=I18n::text(6852);}
    else if(coilTime>4.0) {coilState=I18n::text(6853);coilAdvice=I18n::text(6854);++issues;}
    else {coilState=I18n::text(6855);coilAdvice=I18n::text(coilTime>3.5?18121:6856);++warnings;}
    add(I18n::text(6857),I18n::text(6858).arg(coilTime,0,'f',2).arg(battery,0,'f',1),coilState,coilAdvice);
    // Existing short-term correction retained as an indicative check only on
    // standard transmission profiles; the three alternate encodings are not
    // generalized. No new long-term µs threshold is invented.
    const auto shortReading=Mems219::correctionReading(m_naEvidence,true,d.short_term_fuel_trim);
    if(shortReading.kind==Mems219::CorrectionKind::Qualified) {
        const int shortTrim=shortReading.value;
        const bool watch=qAbs(shortTrim)>20;
        add(I18n::text(29055),QString::number(shortTrim)+QStringLiteral(" %"),stateFor(!watch,true),
            I18n::text(watch?6847:6848));
        if(watch)++warnings;
    } else add(I18n::text(29055),MemsCorrection::detail(shortReading,true),notEvaluated,I18n::text(29002));
    addPassiveChecks();
    addSensorObservations();
    for(int row=0;row<m_checks->rowCount();++row){
        const QString state=m_checks->item(row,2)->text();
        if(state==I18n::text(6849)||state==I18n::text(29002))incomplete=true;
    }
    QString level=issues?I18n::text(6873):warnings?I18n::text(6872):I18n::text(6871);
    if(incomplete)level+=QStringLiteral(" — ")+I18n::text(2973301);
    m_score->setText(I18n::text(6874).arg(level).arg(issues).arg(warnings));
    m_status->setText(I18n::text(6875).arg(QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy hh:mm:ss"))).arg(2*issues+warnings));
    captureReport(buildNaReport());
    refreshFaultTextColors();
}

void DiagnosticPanel::resetCoolantTest()
{
    m_coolantFresh.invalidate();
}

void DiagnosticPanel::invalidateCoolantTest(bool connectionLost)
{
    m_coolantConnected=false;m_coolantFresh.invalidate();
    if(connectionLost)m_workshopStart.reset();
    m_testBook->setEnabled(false);
    m_sensorObservation.reset();m_passive.reset();resetReceivedSensors();m_naEvidence.discardPair();
    if(m_haveData){
        const QString stale=I18n::text(2974001);
        QString previous=m_report->toPlainText();
        if(!previous.startsWith(stale)){
            previous=stale+QStringLiteral("\n\n")+previous;
            m_report->setPlainText(previous);
        }
        // Do not rebuild old samples with a new timestamp or a current health score.
        m_checks->setRowCount(0);
        m_status->setText(stale);
        m_score->setText(I18n::text(6804));
        m_report->setExtraSelections({});
    }
    refreshExportButton();
}

void DiagnosticPanel::resetReceivedSensors()
{
    for(auto &range:m_receivedSensors)range.clear();
}

QString DiagnosticPanel::receivedSensorRange(int index) const
{
    const auto &r=m_receivedSensors[index];
    if(!r.count)return QStringLiteral("--");
    return I18n::text(29063).arg(QStringLiteral("%1 | %2 – %3").arg(r.last).arg(r.low).arg(r.high));
}

void DiagnosticPanel::addPassiveChecks()
{
    const auto &o=m_passive;
    const QString unavailable=I18n::text(6849);
    auto add=[&](int title,const QString &value,int result,int advice){
        addCheck(I18n::text(title),value,result?I18n::text(result):unavailable,I18n::text(advice));
        const int row=m_checks->rowCount()-1;
        for(int col=0;col<4;++col) {
            auto *item=m_checks->item(row,col);
            item->setData(Qt::ForegroundRole,QVariant());
            item->setToolTip(I18n::text(advice));
        }
    };
    // Qualified readings add a conclusion; otherwise retain raw current/min/max.
    if(o.lambdaValid)
        add(2971710,QStringLiteral("%1 mV | %2").arg(o.mv).arg(o.crossings),
            o.lambdaFault?6802:o.lambdaObserved&&o.lambdaStateQualified?2971712:0,
            o.lambdaFault?2971714:!o.lambdaStateQualified?29112:!o.closedLoop?2971715:o.lambdaObserved?2971716:2971717);
    else add(2971710,receivedSensorRange(0),o.lambdaFault?6802:0,o.lambdaFault?2971714:29112);
    if(o.coolantValid)
        add(2971711,QStringLiteral("%1 °C (%2–%3)").arg(int(o.coolantRaw)-55).arg(int(o.low)-55).arg(int(o.high)-55),
            o.coolantFault?6802:o.coolantObserved&&o.coolantFaultQualified?2971712:0,
            !o.coolantFaultQualified?29112:o.coolantFault?2971718:o.coolantObserved?2971719:2971720);
    else add(2971711,receivedSensorRange(1),o.coolantFault?6802:0,o.coolantFault?2971718:29112);
}

void DiagnosticPanel::addSensorObservations()
{
    const auto &o=m_sensorObservation;
    auto row=[&](int title,const QString &value,bool stored,bool observed,int advice){
        addCheck(I18n::text(title),value,stored?I18n::text(29051):observed?I18n::text(2971712):I18n::text(6849),I18n::text(advice));
    };
    auto range=[&](const Mems222::Range &r,const QString &unit,double factor,int decimals){
        if(!r.count)return QStringLiteral("--");
        return QStringLiteral("%1 %2 | %3 – %4 %2").arg(r.last*factor,0,'f',decimals).arg(unit)
            .arg(r.low*factor,0,'f',decimals).arg(r.high*factor,0,'f',decimals);
    };
    row(2972206,o.air.count?range(o.air,QStringLiteral("°C"),1,0):receivedSensorRange(2),
        o.air.stored,o.air.changed()&&!o.air.stored,o.air.stored?2972210:o.air.count?2972211:29112);
    row(2972207,o.tps.count?range(o.tps,QStringLiteral("V"),5.0/255.0,2):receivedSensorRange(3),
        o.tps.stored,o.tps.changed()&&!o.tps.stored,o.tps.stored?2972210:o.tps.count?2972212:29112);
    row(2972208,o.switchKnown?I18n::text(2972213).arg(o.transitions):receivedSensorRange(4),
        false,o.switchResponse(),o.switchKnown?2972214:29112);
    row(2972209,o.map.count?range(o.map,QStringLiteral("kPa"),1,0):receivedSensorRange(5),
        o.map.stored,o.map.changed()&&!o.map.stored,o.map.stored?2972215:o.map.count?2972216:29112);
}
QString DiagnosticPanel::buildNaReport() const
{
    QStringList lines;
    lines<<I18n::text(6879).trimmed()
         <<I18n::text(6880).arg(QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy hh:mm:ss"))).trimmed();
    if(!m_ecuId.isEmpty())lines<<I18n::text(6881).arg(QString::fromLatin1(m_ecuId.toHex(' ').toUpper())).trimmed();
    // Export exactly the same decoded and qualified values as the live table.
    for(int row=0;row<m_checks->rowCount();++row) {
        QStringList fields;
        for(int col=0;col<4;++col)fields<<m_checks->item(row,col)->text();
        lines<<fields.join(QStringLiteral(" | "));
    }
    lines<<m_score->text();
    lines<<I18n::text(6890).trimmed();
    return lines.join(QLatin1Char('\n'));
}

// Only the newly requested TestBook guided tests use these strings.
static QString tb(const char *fr,const char *en,const char *de,const char *it,const char *es,const char *pt,const char *nl,const char *ja)
{
    const auto l=I18n::language();
    return QString::fromUtf8(l=="fr"?fr:l=="de"?de:l=="it"?it:l=="es"?es:l=="pt"?pt:l=="nl"?nl:l=="ja"?ja:en);
}
static QString tbTitle(){return DiagnosticPanel::workshopTitle();}
static QString tbIncomplete(){return tb("Test incomplet : aucune conclusion.","Incomplete test: no conclusion.","Test unvollständig: keine Schlussfolgerung.","Test incompleto: nessuna conclusione.","Prueba incompleta: sin conclusión.","Teste incompleto: sem conclusão.","Test onvolledig: geen conclusie.","テスト未完了：判定なし。");}
// Typed verdicts are published only by the directly selected procedure.
namespace {
using WorkshopState=DiagnosticPanel::WorkshopState;
using WorkshopResult=DiagnosticPanel::WorkshopResult;
struct WorkshopCapture {
    WorkshopResult result;
    QString group;
    int index;
    TestBook2JSensors::Verdict primaryFan=TestBook2JSensors::Verdict::Incomplete;
    WorkshopCapture(const QString &g,int i):group(g),index(i){}
};
static thread_local WorkshopCapture *workshopCapture=nullptr;
struct WorkshopCaptureScope {
    WorkshopCapture *previous;
    explicit WorkshopCaptureScope(WorkshopCapture *next):previous(workshopCapture){workshopCapture=next;}
    ~WorkshopCaptureScope(){workshopCapture=previous;}
};
// A guided route owns a separate capture for its chosen test. This also
// preserves handlers which inspect the active index (e.g. current tests).
// Prerequisite results cannot overwrite the chosen child's conclusion.
struct GuidedWorkshopCapture {
    WorkshopCapture *parent=nullptr;
    WorkshopCapture child{QStringLiteral("2J"),-1};
    bool qualified=false;
    bool warmPath=false;
    bool directPath=false;
    QString title;
    void start(int index,const QString &name,bool prerequisitesQualified,bool warm=false,bool direct=false){
        if(parent||!workshopCapture||workshopCapture->group!=QStringLiteral("2J")||
           (workshopCapture->index!=28&&workshopCapture->index!=31&&workshopCapture->index!=32))return;
        parent=workshopCapture;child.index=index;title=name;qualified=prerequisitesQualified;warmPath=warm;directPath=direct;
        workshopCapture=&child;
    }
    ~GuidedWorkshopCapture(){
        if(!parent)return;
        workshopCapture=parent;
        parent->result.state=DiagnosticPanel::guidedWorkshopState(child.result.state,qualified);
        parent->result.details.append(title);
        parent->result.details.append(qualified&&warmPath?
            tb("Moteur tournant et mise en température confirmés ; conclusion limitée au sous-test sélectionné.",
               "Running engine and warm-up confirmed; conclusion limited to the selected subtest.",
               "Motorlauf und Warmlauf bestätigt; Ergebnis nur für gewählte Teilprüfung.",
               "Motore in moto e riscaldamento confermati; conclusione limitata alla sottoprova scelta.",
               "Motor en marcha y calentamiento confirmados; conclusión limitada a la subprueba elegida.",
               "Motor em funcionamento e aquecimento confirmados; conclusão limitada ao subteste escolhido.",
               "Draaiende motor en opwarming bevestigd; conclusie beperkt tot gekozen deeltest.",
               "エンジン運転と暖機を確認済み。選択した部分試験のみ判定。"):
            qualified&&directPath?
            tb("Appel direct DDBR2907 ; conclusion limitée au sous-test exécuté.",
               "Direct DDBR2907 call; conclusion limited to the executed subtest.",
               "Direktaufruf DDBR2907; Ergebnis nur für ausgeführte Teilprüfung.",
               "Chiamata diretta DDBR2907; conclusione limitata alla sottoprova eseguita.",
               "Llamada directa DDBR2907; conclusión limitada a la subprueba ejecutada.",
               "Chamada direta DDBR2907; conclusão limitada ao subteste executado.",
               "Directe DDBR2907-aanroep; conclusie beperkt tot uitgevoerde deeltest.",
               "DDBR2907直接呼出。実施した部分試験のみ判定。"):
            qualified?
            tb("Prérequis K confirmés ; conclusion limitée au sous-test sélectionné.",
               "K prerequisites confirmed; conclusion limited to the selected subtest.",
               "K-Voraussetzungen bestätigt; Ergebnis nur für gewählte Teilprüfung.",
               "Prerequisiti K confermati; conclusione limitata alla sottoprova scelta.",
               "Requisitos K confirmados; conclusión limitada a la subprueba elegida.",
               "Pré-requisitos K confirmados; conclusão limitada ao subteste escolhido.",
               "K-voorwaarden bevestigd; conclusie beperkt tot gekozen deeltest.",
               "K前提条件確認済み。選択した部分試験のみ判定。"):
            tb("Dépendances constructeur non entièrement établies ; parcours global non concluant, défaut observé conservé.",
               "OEM dependencies not fully established; overall route inconclusive, observed fault retained.",
               "Herstellerabhängigkeiten nicht vollständig belegt; Gesamtpfad nicht schlüssig, beobachteter Fehler bleibt erhalten.",
               "Dipendenze costruttore non completamente accertate; percorso globale non conclusivo, guasto osservato conservato.",
               "Dependencias del fabricante no totalmente establecidas; ruta global no concluyente, fallo observado conservado.",
               "Dependências do fabricante não totalmente estabelecidas; percurso global inconclusivo, falha observada mantida.",
               "Fabrieksafhankelijkheden niet volledig bewezen; totaaltraject onbeslist, waargenomen fout behouden.",
               "メーカー依存条件未確定。全体経路は判定不能、観察故障は保持。"));
        if(child.result.details.isEmpty())parent->result.details.append(tbIncomplete());
        else parent->result.details.append(child.result.details);
    }
};
static void workshopVerdict(const QString &group,int index,WorkshopState state,const QString &detail){
    if(!workshopCapture||workshopCapture->group!=group||workshopCapture->index!=index)return;
    workshopCapture->result.state=state;
    if(!detail.isEmpty())workshopCapture->result.details.append(detail);
}
static void workshopComparison(const QString &group,int index,TestBook2JSensors::Verdict verdict,const QString &detail){
    workshopVerdict(group,index,verdict==TestBook2JSensors::Verdict::Within?WorkshopState::Conform:
        verdict==TestBook2JSensors::Verdict::Outside?WorkshopState::Fault:WorkshopState::Incomplete,detail);
}
// Prefer the complete message when a typed verdict already recorded an
// identical measurement block. Keep distinct stage evidence and raw logs.
static void appendWorkshopInformation(QStringList &details,const QString &title,const QString &message){
    const QString full=title+QStringLiteral("\n")+message;
    if(details.contains(full))return;
    for(int i=details.size()-1;i>=0;--i){
        const QString block=details.at(i).trimmed();
        if(!block.isEmpty()&&message.contains(block))details.removeAt(i);
    }
    details.append(full);
}
static QMessageBox::StandardButton workshopInformation(QWidget *parent,const QString &title,const QString &message,
        QMessageBox::StandardButtons buttons=QMessageBox::Ok,QMessageBox::StandardButton defaultButton=QMessageBox::NoButton){
    if(workshopCapture&&workshopCapture->result.details.size()<100&&!message.isEmpty())
        appendWorkshopInformation(workshopCapture->result.details,title,message);
    return QMessageBox::information(parent,title,message,buttons,defaultButton);
}
static QMessageBox::StandardButton workshopWarning(QWidget *parent,const QString &title,const QString &message,
        QMessageBox::StandardButtons buttons=QMessageBox::Ok,QMessageBox::StandardButton defaultButton=QMessageBox::NoButton){
    if(workshopCapture){
        if(workshopCapture->result.details.size()<100&&!message.isEmpty())
            workshopCapture->result.details.append(title+QStringLiteral("\n")+message);
        if(workshopCapture->result.state==WorkshopState::Conform)workshopCapture->result.state=WorkshopState::Incomplete;
    }
    return QMessageBox::warning(parent,title,message,buttons,defaultButton);
}
}
template<typename Fresh>
static void runLegacyStepper(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    if(!worker||!fresh()||!worker->legacySignalReadAvailable())return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto instructions=tb("Confirmer un montage où le pas-à-pas agit sur le papillon (sans dérivation). Véhicule immobilisé, moteur arrêté, contact mis. Ne pas démarrer, ne pas toucher la pédale ni les pièces mobiles. Contrôle actif limité à trois unités de position puis retour et libération. Ce n'est pas le balayage constructeur complet.",
        "Confirm a layout where the stepper acts on the throttle (non-bypass). Secure vehicle, engine stopped, ignition on. Do not start, touch pedal or moving parts. Active check limited to three position counts, then return and release. Not the full OEM scan.",
        "Ausführung bestätigen, bei der der Schrittmotor die Drosselklappe betätigt (kein Bypass). Fahrzeug sichern, Motor aus, Zündung ein. Nicht starten, Pedal oder bewegliche Teile nicht berühren. Aktive Prüfung auf drei Positionseinheiten, dann Rückkehr und Freigabe. Kein vollständiger Herstellerscan.",
        "Confermare configurazione con motorino che agisce sulla farfalla (senza bypass). Veicolo fermo, motore spento, quadro acceso. Non avviare, non toccare pedale o parti mobili. Prova attiva limitata a tre unità di posizione, ritorno e rilascio. Non è la scansione costruttore completa.",
        "Confirmar montaje donde el motor paso a paso actúa sobre la mariposa (sin derivación). Vehículo inmovilizado, motor parado, contacto puesto. No arrancar ni tocar pedal o partes móviles. Prueba activa limitada a tres unidades de posición, retorno y liberación. No es el barrido completo del fabricante.",
        "Confirmar montagem em que o motor passo a passo atua na borboleta (sem derivação). Veículo imobilizado, motor parado, ignição ligada. Não arrancar nem tocar no pedal ou partes móveis. Teste ativo limitado a três unidades de posição, retorno e libertação. Não é o varrimento completo do fabricante.",
        "Bevestig montage waarbij de stappenmotor de gasklep bedient (geen bypass). Voertuig vast, motor uit, contact aan. Niet starten, pedaal of bewegende delen niet aanraken. Actieve test beperkt tot drie positie-eenheden, terugkeer en vrijgave. Geen volledige fabrieksscan.",
        "ステッパーがスロットルを直接動かす構成（バイパスなし）を確認。車両固定、エンジン停止、イグニッションON。始動せず、ペダルや可動部に触れない。3位置単位までの能動テスト後に復帰・解除。メーカーの全走査ではない。");
    if(QMessageBox::question(parent,title,instructions,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||
       !fresh()||!worker->legacySignalReadAvailable()||origin!=EcuCommunicationLog::currentPath())return;
    QDialog pending(parent);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel label(tb("Commande en cours…","Request in progress…","Anfrage läuft…","Richiesta in corso…","Solicitud en curso…","Pedido em curso…","Aanvraag bezig…","要求処理中…"),&pending);layout.addWidget(&label);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    quint64 token=0;QVariantMap report;bool received=false;
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){
        if(token)worker->cancelLegacySignalRead(token);
        buttons.setEnabled(false);
    });
    QObject::connect(worker,&MEMSInterface::legacyStepperTestFinished,&pending,[&](quint64 id,const QString &path,QVariantMap result){
        if(!token||id!=token||path!=origin)return;
        report=result;received=true;pending.accept();
    },Qt::QueuedConnection);
    token=worker->requestLegacyStepperTest(origin);
    if(!token){workshopInformation(parent,title,tbIncomplete());return;}
    QTimer deadline;deadline.setSingleShot(true);
    QObject::connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(45000);pending.exec();deadline.stop();
    if(!received)worker->cancelLegacySignalRead(token);
    const auto warning=tb("Retour de position ou libération non confirmé : ne pas démarrer. Couper le contact et contrôler la position avant de reprendre.",
        "Position return or release not confirmed: do not start. Switch off ignition and check position before resuming.",
        "Positionsrückkehr oder Freigabe nicht bestätigt: nicht starten. Zündung ausschalten und Position vor Wiederaufnahme prüfen.",
        "Ritorno posizione o rilascio non confermato: non avviare. Spegnere il quadro e controllare la posizione prima di riprendere.",
        "Retorno de posición o liberación no confirmados: no arrancar. Quitar el contacto y comprobar la posición antes de continuar.",
        "Retorno de posição ou libertação não confirmados: não arrancar. Desligar a ignição e verificar a posição antes de retomar.",
        "Positieterugkeer of vrijgave niet bevestigd: niet starten. Contact uit en positie controleren voor hervatten.",
        "位置復帰または解除未確認：始動しない。イグニッションOFF、再開前に位置を確認。");
    if(!received||origin!=EcuCommunicationLog::currentPath()){workshopWarning(parent,title,tbIncomplete()+QStringLiteral("\n\n")+warning);return;}
    QString result=tbIncomplete();
    if(report.value(QStringLiteral("complete")).toBool())result=tb("Déplacement aller-retour du compteur et libération acquittée. La variation du signal reçue ne certifie pas à elle seule le mouvement mécanique.",
        "Counter travel and return received, release acknowledged. Received signal variation alone does not certify mechanical movement.",
        "Zähler-Hin- und Rücklauf empfangen, Freigabe bestätigt. Empfangene Signaländerung allein bestätigt nicht die Mechanik.",
        "Andata e ritorno del contatore ricevuti, rilascio confermato. La variazione ricevuta non certifica da sola il movimento meccanico.",
        "Ida y vuelta del contador recibidas, liberación confirmada. La variación recibida no certifica por sí sola el movimiento mecánico.",
        "Ida e volta do contador recebidas, libertação confirmada. A variação recebida não certifica por si só o movimento mecânico.",
        "Heen- en terugloop van teller ontvangen, vrijgave bevestigd. Ontvangen signaalvariatie alleen certificeert geen mechanische beweging.",
        "カウンターの往復を受信し解除確認。信号変化だけでは機械動作を保証しない。");
    else if(report.value(QStringLiteral("attempted")).toBool()&&(!report.value(QStringLiteral("position_restored")).toBool()||!report.value(QStringLiteral("released")).toBool()))result+=QStringLiteral("\n\n")+warning;
    const auto value=[&](const char *key){const auto k=QString::fromLatin1(key);return report.contains(k)&&report.value(k).toInt()>=0?QString::number(report.value(k).toInt()):QStringLiteral("--");};
    const auto positions=tb("Position initiale / cible / dernière reçue","Initial / target / last received position","Anfangs- / Ziel- / zuletzt empfangene Position","Posizione iniziale / obiettivo / ultima ricevuta","Posición inicial / objetivo / última recibida","Posição inicial / alvo / última recebida","Begin- / doel- / laatst ontvangen positie","初期位置 / 目標 / 最終受信位置");
    const auto details=positions+QStringLiteral(" (FB): %1 / %2 / %3\nTPS 80/09: %4–%5 | FD/FE: %6/%7")
        .arg(value("initial"),value("target"),value("last_position"),value("tps_min"),value("tps_max"),value("outward_commands"),value("return_commands"));
    const auto tpsEndpoints=tb("TPS initial / cible / retour","TPS initial / target / return","TPS Start / Ziel / Rückkehr","TPS iniziale / obiettivo / ritorno","TPS inicial / objetivo / retorno","TPS inicial / alvo / retorno","TPS begin / doel / terugkeer","TPS 初期 / 目標 / 復帰");
    QString tpsDetail=tpsEndpoints+QStringLiteral(": %1 / %2 / %3").arg(value("tps_initial"),value("tps_target"),value("tps_returned"));
    if(report.contains(QStringLiteral("tps_initial"))&&report.contains(QStringLiteral("tps_target"))&&report.contains(QStringLiteral("tps_returned"))){
        const int initial=report.value(QStringLiteral("tps_initial")).toInt(),target=report.value(QStringLiteral("tps_target")).toInt(),returned=report.value(QStringLiteral("tps_returned")).toInt();
        tpsDetail+=QStringLiteral(" | Δ: %1 / %2").arg(target-initial).arg(returned-initial);
        if(initial==target)tpsDetail+=QStringLiteral("\n")+tb("Pas de variation TPS reçue à la cible.","No TPS change received at target.","Keine TPS-Änderung am Ziel empfangen.","Nessuna variazione TPS ricevuta all'obiettivo.","Sin variación TPS recibida en el objetivo.","Sem variação TPS recebida no alvo.","Geen TPS-verandering ontvangen op doel.","目標位置でTPS変化を受信していません。");
    }
    workshopVerdict(QStringLiteral("legacy"),5,report.value(QStringLiteral("complete")).toBool()?WorkshopState::Conform:WorkshopState::Incomplete,details+QStringLiteral("\n")+tpsDetail);
    workshopInformation(parent,title,result+QStringLiteral("\n\n")+details+QStringLiteral("\n")+tpsDetail);
}
template<typename Fresh>
static void runLegacyTemperatureCycle(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    if(!worker||!fresh()||!worker->legacySignalReadAvailable())return;
    const auto origin=EcuCommunicationLog::currentPath();
    if(origin.isEmpty())return;
    const auto warning=tb("Contact mis, moteur arrêté. Ce test efface TOUS les défauts mémorisés après enregistrement de leur état, puis observe leur réapparition pendant 10 secondes. Ne pas démarrer. Autoriser cet effacement ?",
        "Ignition on, engine stopped. This test clears ALL stored faults after recording them, then checks recurrence for 10 seconds. Do not start. Authorise clearing?",
        "Zündung ein, Motor aus. Nach Aufzeichnung werden ALLE gespeicherten Fehler gelöscht und 10 Sekunden auf Wiederkehr geprüft. Nicht starten. Löschen erlauben?",
        "Quadro acceso, motore spento. Registra e cancella TUTTI i guasti memorizzati, poi verifica il ritorno per 10 secondi. Non avviare. Autorizzare?",
        "Contacto puesto, motor parado. Registra y borra TODOS los fallos memorizados y comprueba su reaparición durante 10 segundos. No arrancar. ¿Autorizar?",
        "Ignição ligada, motor parado. Regista e apaga TODOS os erros memorizados e observa o retorno por 10 segundos. Não arrancar. Autorizar?",
        "Contact aan, motor uit. Registreert en wist ALLE opgeslagen fouten en controleert terugkeer gedurende 10 seconden. Niet starten. Wissen toestaan?",
        "イグニッションON、エンジン停止。全記憶故障を記録後に消去し、10秒間再発を確認します。始動しないでください。消去を許可しますか？");
    if(QMessageBox::question(parent,title,warning,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||
        !fresh()||!worker->legacySignalReadAvailable()||origin!=EcuCommunicationLog::currentPath())return;
    QDialog pending(parent);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel label(tb("Commande en cours…","Request in progress…","Anfrage läuft…","Richiesta in corso…","Solicitud en curso…","Pedido em curso…","Aanvraag bezig…","要求処理中…"),&pending);layout.addWidget(&label);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    quint64 token=0;QVariantMap report;bool received=false;
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){
        if(token)worker->cancelLegacySignalRead(token);
        buttons.setEnabled(false);
    });
    QObject::connect(worker,&MEMSInterface::legacyTemperatureTestFinished,&pending,[&](quint64 id,const QString &path,QVariantMap result){
        if(!token||id!=token||path!=origin)return;
        report=result;received=true;pending.accept();
    },Qt::QueuedConnection);
    token=worker->requestLegacyTemperatureTest(origin);
    if(!token){workshopInformation(parent,title,tbIncomplete());return;}
    QTimer deadline;deadline.setSingleShot(true);
    QObject::connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(45000);pending.exec();deadline.stop();
    if(!received)worker->cancelLegacySignalRead(token);
    if(!received||origin!=EcuCommunicationLog::currentPath()){workshopWarning(parent,title,tbIncomplete()+QStringLiteral("\n\n")+warning);return;}
    const bool complete=report.value(QStringLiteral("complete")).toBool();
    const auto state=complete?tb("Observation après effacement terminée. Les bits réapparus sont des observations, pas une preuve de l'origine électrique du défaut.",
        "Post-clear observation complete. Recurring bits are observations, not proof of the electrical cause.",
        "Beobachtung nach Löschen abgeschlossen. Wiederkehrende Bits belegen nicht die elektrische Ursache.",
        "Osservazione dopo cancellazione conclusa. I bit ricomparsi non provano la causa elettrica.",
        "Observación tras borrado terminada. Los bits reaparecidos no prueban la causa eléctrica.",
        "Observação após limpeza concluída. Bits reaparecidos não provam a causa elétrica.",
        "Observatie na wissen voltooid. Teruggekeerde bits bewijzen de elektrische oorzaak niet.",
        "消去後の観察完了。再発ビットは電気的原因を証明しません。"):tbIncomplete();
    const auto mask=[&](const char *name){const auto key=QString::fromLatin1(name);return report.contains(key)?QStringLiteral("%1").arg(report.value(key).toUInt(),2,16,QLatin1Char('0')).toUpper():QStringLiteral("--");};
    const auto detail=QStringLiteral("CC: %1 | 80/0D: %2 → %3 | OR: %4 | n=%5").arg(mask("clear_reply"),mask("before_dtc0"),mask("after_dtc0"),mask("seen_dtc0")).arg(report.value(QStringLiteral("samples")).toUInt());
    QStringList sensors;
    const auto present=tb("Présent","Present","Vorhanden","Presente","Presente","Presente","Aanwezig","あり");
    const auto absent=tb("Non observé","Not observed","Nicht beobachtet","Non osservato","No observado","Não observado","Niet waargenomen","未観測");
    const auto heading=tb("Avant → dernière lecture | observations | première détection reçue",
        "Before → last reading | observations | first received detection",
        "Vorher → letzte Lesung | Beobachtungen | erster empfangener Nachweis",
        "Prima → ultima lettura | osservazioni | primo rilevamento ricevuto",
        "Antes → última lectura | observaciones | primera detección recibida",
        "Antes → última leitura | observações | primeira deteção recebida",
        "Voor → laatste meting | waarnemingen | eerste ontvangen detectie",
        "前 → 最終読取 | 観測回数 | 最初の検出受信");
    const bool fuelKnown=report.value(QStringLiteral("fuel_mask_qualified")).toBool();
    const auto masks=report.value(QStringLiteral("temperature_masks")).toList();
    if(!masks.isEmpty())sensors<<heading;
    for(const auto &entry:masks){
        const auto item=entry.toMap();
        const unsigned bit=item.value(QStringLiteral("mask")).toUInt();
        QString name;
        switch(bit){
        case 1:name=tb("Liquide de refroidissement","Coolant","Kühlmittel","Liquido refrigerante","Refrigerante","Líquido de arrefecimento","Koelvloeistof","冷却水");break;
        case 2:name=tb("Air d'admission","Intake air","Ansaugluft","Aria aspirata","Aire de admisión","Ar de admissão","Inlaatlucht","吸気");break;
        case 0x20:if(fuelKnown){name=tb("Température carburant","Fuel temperature","Kraftstofftemperatur","Temperatura carburante","Temperatura combustible","Temperatura combustível","Brandstoftemperatuur","燃料温度");break;}Q_FALLTHROUGH();
        case 0x10:name=tb("Indicateur non identifié","Unidentified indicator","Nicht identifizierte Anzeige","Indicatore non identificato","Indicador no identificado","Indicador não identificado","Onbekende indicator","未特定インジケーター");break;
        default:continue;
        }
        const unsigned hits=item.value(QStringLiteral("hits")).toUInt();
        const QString first=item.contains(QStringLiteral("first_ms"))?QString::number(item.value(QStringLiteral("first_ms")).toLongLong())+QStringLiteral(" ms"):QStringLiteral("--");
        sensors<<name+QStringLiteral(" [%1]: %2 → %3 | %4/%5 | %6")
            .arg(bit,2,16,QLatin1Char('0')).arg(item.value(QStringLiteral("before")).toBool()?present:absent,
            item.value(QStringLiteral("after")).toBool()?present:absent).arg(hits).arg(report.value(QStringLiteral("samples")).toUInt()).arg(first);
    }
    workshopInformation(parent,title,state+QStringLiteral("\n\n")+detail+QStringLiteral("\n")+sensors.join(QLatin1Char('\n')));
}
void DiagnosticPanel::runTestBookThrottleSweep()
{
    using namespace Mems222;
    auto *worker=m_testBookWorker;
    if(!worker||!worker->isConnected()||!diagnosticFresh()||worker->diagnosticMode()!=MemsDiagnosticMode::Normal)return;
    const auto family=worker->ecuFamily();
    const bool mems3=family==MemsEcuFamily::Mems3;
    if(!mems3&&family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto title=tb("Contrôle du potentiomètre papillon","Throttle potentiometer check","Drosselklappenpotentiometer prüfen","Controllo potenziometro farfalla","Comprobación del potenciómetro","Verificação do potenciómetro","Gaskleppotentiometer controleren","スロットルポテンショメータ点検");
    const auto origin=EcuCommunicationLog::currentPath();
    int referenceThreshold=0;
    QString throttleReference;
    bool homologousThreshold=false;
    if(!mems3){
        const QStringList references{
            tb("Référence non établie","Reference not established","Referenz nicht nachgewiesen","Riferimento non stabilito","Referencia no establecida","Referência não estabelecida","Referentie niet vastgesteld","基準未確定"),
            QStringLiteral("DDBC2906 / DDBC3902 — 100"),
            QStringLiteral("DDBW3902 — R8GMPI1416 / 1616 / 1616CVT / 1816 — 130"),
            QStringLiteral("DDBF3902 — R6TBI11_8 / R6TBI14_8 / R6TBI14_8CVT / R6TBI14_16 — 100"),
            QStringLiteral("DDBG3902 — R6MPC14_16 / R6MPB14_16 — 100"),
            QStringLiteral("DDBK3902 — SYNCHRO_T2PS — 100")};
        bool chosen=false;
        const auto reference=WorkshopInputDialog::getItem(this,title,
            tb("Choisir uniquement la référence TestBook confirmée pour le véhicule et la branche de diagnostic. Sinon conserver la référence non établie.",
               "Select only the confirmed TestBook reference for the vehicle and diagnostic branch. Otherwise keep the reference unestablished.",
               "Nur die bestätigte TestBook-Referenz für Fahrzeug und Diagnosezweig wählen. Sonst Referenz unbestätigt lassen.",
               "Selezionare solo il riferimento TestBook confermato per veicolo e ramo diagnostico. Altrimenti lasciarlo non stabilito.",
               "Seleccionar solo la referencia TestBook confirmada para el vehículo y la rama diagnóstica. Si no, conservar la referencia no establecida.",
               "Selecionar apenas a referência TestBook confirmada para o veículo e ramo de diagnóstico. Caso contrário manter referência não estabelecida.",
               "Kies alleen de bevestigde TestBook-referentie voor voertuig en diagnosetak. Laat anders de referentie onbepaald.",
               "車両と診断分岐の確認済みTestBook基準のみ選択。不明なら未確定のまま。"),
            references,0,false,&chosen);
        if(!chosen||!worker->isConnected()||worker->ecuFamily()!=family||
           worker->diagnosticMode()!=MemsDiagnosticMode::Normal||!diagnosticFresh()||EcuCommunicationLog::currentPath()!=origin)return;
        const int index=references.indexOf(reference);
        if(index<0)return;
        referenceThreshold=index==0?0:index==2?130:100;
        if(referenceThreshold)throttleReference=reference;
        homologousThreshold=index>=3;
    }
    const auto instruction=tb("Contact mis, moteur arrêté, véhicule immobilisé. Pédale relâchée au départ : attendre une mesure, enfoncer lentement à fond puis relâcher lentement jusqu'en butée. Après le cycle complet, confirmer uniquement le déplacement de la pédale. Le logiciel analyse les mesures.",
        "Ignition on, engine stopped, vehicle stationary. Start with pedal released: wait for a reading, slowly press fully, then slowly release fully. After the complete sweep, confirm pedal movement only. The software evaluates the readings.",
        "Zündung ein, Motor aus, Fahrzeug steht. Pedal zunächst loslassen, Messwert abwarten, langsam ganz drücken und ganz loslassen. Nach vollständigem Weg nur Pedalbewegung bestätigen. Software wertet Messwerte aus.",
        "Quadro acceso, motore spento, veicolo fermo. Pedale rilasciato: attendere una misura, premere lentamente a fondo e rilasciare lentamente del tutto. Dopo la corsa completa confermare solo il movimento del pedale. Il software valuta le misure.",
        "Contacto puesto, motor parado, vehículo inmóvil. Pedal suelto: esperar una lectura, pisar lentamente a fondo y soltar lentamente por completo. Tras el recorrido completo confirmar solo el movimiento del pedal. El programa evalúa las medidas.",
        "Ignição ligada, motor parado, veículo imobilizado. Pedal solto: aguardar leitura, pressionar lentamente até ao fundo e soltar lentamente. Após o curso completo confirmar apenas o movimento do pedal. O software avalia as medições.",
        "Contact aan, motor uit, voertuig stil. Pedaal los: wacht op een meting, trap langzaam volledig in en laat langzaam geheel los. Bevestig na de volledige slag alleen de pedaalbeweging. Software beoordeelt de metingen.",
        "イグニッションON、エンジン停止、車両停止。ペダルを離して測定を待ち、ゆっくり全開にし、ゆっくり完全に戻す。全行程完了後はペダル操作のみ確認。測定値はソフトウェアが判定する。");
    auto caution=referenceThreshold?tb("Comparaison de l'amplitude reçue au seuil TestBook sélectionné. Les extrema non transmis et la course mécanique ne sont pas certifiés.",
        "Comparison of received amplitude with the selected TestBook threshold. Untransmitted extrema and mechanical travel are not certified.",
        "Vergleich der empfangenen Amplitude mit der gewählten TestBook-Schwelle. Nicht übertragene Extremwerte und mechanischer Weg sind nicht bestätigt.",
        "Confronto dell'ampiezza ricevuta con la soglia TestBook selezionata. Estremi non trasmessi e corsa meccanica non certificati.",
        "Comparación de la amplitud recibida con el umbral TestBook seleccionado. Extremos no transmitidos y recorrido mecánico no certificados.",
        "Comparação da amplitude recebida com o limiar TestBook selecionado. Extremos não transmitidos e curso mecânico não certificados.",
        "Vergelijking van ontvangen amplitude met de gekozen TestBook-drempel. Niet-verzonden extrema en mechanische slag niet gecertificeerd.",
        "受信振幅を選択したTestBook基準と比較。未送信の極値と機械的ストロークは未確認。"):tb("Observation du signal uniquement : seuil constructeur de course non établi pour ce véhicule.",
        "Signal observation only: the manufacturer's travel threshold is not established for this vehicle.",
        "Nur Signalbeobachtung: Herstellergrenzwert für dieses Fahrzeug nicht ermittelt.",
        "Sola osservazione del segnale: soglia costruttore non stabilita per questo veicolo.",
        "Solo observación de señal: umbral de recorrido del fabricante no establecido para este vehículo.",
        "Só observação do sinal: limiar do fabricante não estabelecido para este veículo.",
        "Alleen signaalobservatie: fabrieksgrens voor deze auto niet vastgesteld.",
        "信号観察のみ：この車両のメーカー基準値は未確定。");
    QDialog dialog(this);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    if(homologousThreshold)caution+=QStringLiteral("\n")+tb("Paramètre SML homologue : interprétation du seuil sur 80/09 indicative, sans verdict constructeur.","Related SML parameter: threshold interpretation on 80/09 is indicative, no OEM verdict.","Verwandter SML-Parameter: Schwelle auf 80/09 nur orientierend, kein Herstellerurteil.","Parametro SML analogo: soglia su 80/09 indicativa, nessun verdetto del costruttore.","Parámetro SML homólogo: umbral en 80/09 orientativo, sin veredicto del fabricante.","Parâmetro SML homólogo: limiar em 80/09 indicativo, sem veredicto do fabricante.","Verwante SML-parameter: drempel op 80/09 indicatief, geen fabrieksoordeel.","同系統SMLパラメータ：80/09の閾値は参考、メーカー判定なし。");
    QLabel instructions(instruction+QStringLiteral("\n\n")+caution,&dialog);instructions.setWordWrap(true);layout.addWidget(&instructions);
    QLabel live(QStringLiteral("--"),&dialog);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    auto *finished=buttons.addButton(tb("Cycle de pédale effectué","Pedal sweep completed","Pedalweg abgeschlossen","Corsa pedale completata","Recorrido del pedal realizado","Curso do pedal concluído","Pedaalslag voltooid","ペダル往復完了"),QDialogButtonBox::ActionRole);
    finished->setEnabled(false);
    connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto started=now();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin;};
    ThrottleSweep sweep;
    bool active=true;
    const auto abort=[&](){sweep.interrupted=true;dialog.reject();};
    connect(finished,&QPushButton::clicked,&dialog,[&](){
        if(!ready()||!diagnosticFresh()||!sweep.ready(now())){abort();return;}
        dialog.accept();
    });
    connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    qulonglong sequence=mems3?MemsStructuredSample::fieldReceiptSequence(worker->mems2jValues(),QStringLiteral("throttle_mv")):0;
    if(mems3){
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&dialog,[&](const QVariantMap &values,const QString &name,const QStringList &){
            if(!active||name!=QStringLiteral("MEMS3")||!ready())return;
            const auto t=values.value(QStringLiteral("_cycle_received_at")).toLongLong();
            if(t<=started||values.value(QStringLiteral("_terminal_receipt")).toBool())return;
            TestBook2JSensors::Reading throttle,rpm;
            const bool have=TestBook2JSensors::reading(values,QStringLiteral("throttle_mv"),t,throttle)&&
                TestBook2JSensors::reading(values,QStringLiteral("rpm"),t,rpm)&&throttle.sequence==rpm.sequence&&throttle.at>started;
            if(!have){if(sweep.range.count)abort();return;}
            if(throttle.sequence<=sequence)return;
            sequence=throttle.sequence;
            sweep.add(rpm.value==0,true,int(throttle.value),throttle.at);
            if(sweep.interrupted)abort();
        },Qt::QueuedConnection);
    }else{
        const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
            if(!active||r.family!=family||!ready()||r.receivedAt<=started)return;
            if(r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
            const auto s=sample(r.evidence,complete?&r.data:nullptr);
            sweep.add(s.stationary,s.tpsValid,int(s.tps),r.receivedAt);
            if(sweep.interrupted)abort();
        };
        // Both immutable receipt kinds are consumed. A partial packet never
        // borrows missing fields from the zero-initialized complete structure.
        connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&,receive](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
        connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&,receive](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    }
    const auto unit=mems3?QStringLiteral("mV"):QStringLiteral("80/09 raw");
    QTimer timer;timer.setInterval(100);
    connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||!diagnosticFresh()||t-started>60000||sweep.interrupted||(sweep.last&&t-sweep.last>3000)){abort();return;}
        const bool canFinish=sweep.ready(t);
        finished->setEnabled(canFinish);
        if(sweep.range.count)live.setText(QStringLiteral("%1 | n=%2 | min=%3 | max=%4 | %5").arg(sweep.range.last).arg(sweep.range.count).arg(sweep.range.low).arg(sweep.range.high).arg(unit));
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&ready()&&diagnosticFresh();
    const auto result=sweep.automaticResult(accepted,now());
    auto details=QStringLiteral("n=%1 | min=%2 | max=%3 | first=%4 | last=%5 | %6").arg(sweep.range.count)
        .arg(sweep.range.count?QString::number(sweep.range.low):QStringLiteral("--")).arg(sweep.range.count?QString::number(sweep.range.high):QStringLiteral("--"))
        .arg(sweep.range.count?QString::number(sweep.range.first):QStringLiteral("--")).arg(sweep.range.count?QString::number(sweep.range.last):QStringLiteral("--")).arg(unit);
    if(referenceThreshold){
        const auto comparison=accepted&&result!=SweepResult::Contradictory?
            sweep.referenceComparison(!mems3,referenceThreshold,now()):SweepReference::Unavailable;
        const auto amplitude=tb("Amplitude reçue","Received amplitude","Empfangene Amplitude","Ampiezza ricevuta","Amplitud recibida","Amplitude recebida","Ontvangen amplitude","受信振幅");
        const auto threshold=tb("Seuil TestBook","TestBook threshold","TestBook-Schwelle","Soglia TestBook","Umbral TestBook","Limiar TestBook","TestBook-drempel","TestBook基準");
        details+=QStringLiteral("\n%1: %2 | %3: %4").arg(amplitude,
            comparison==SweepReference::Unavailable?QStringLiteral("--"):QString::number(sweep.range.high-sweep.range.low),threshold,QString::number(referenceThreshold));
        if(comparison==SweepReference::Unavailable)details+=QStringLiteral("\n")+tbIncomplete();
        else details+=QStringLiteral("\n%1 %2 %3").arg(amplitude,
            comparison==SweepReference::Below?QStringLiteral("<"):comparison==SweepReference::Above?QStringLiteral(">"):QStringLiteral("="),threshold);
        details+=QStringLiteral(" | reference_comparison=%1 | ").arg(int(comparison))+throttleReference;
        if(homologousThreshold)details+=QStringLiteral("\n")+caution;
    }
    EcuCommunicationLog::note(QStringLiteral("THROTTLE_SWEEP family=%1 procedure=%2 result=%3 physical_sweep_confirmed=%4 ").arg(int(family)).arg(mems3?QStringLiteral("signal_observation"):QStringLiteral("DDBC5704_BYPASS")).arg(int(result)).arg(accepted?1:0)+details);
    if(outcome!=QDialog::Accepted&&!sweep.interrupted)return;
    QString verdict=tbIncomplete();
    switch(result){
    case SweepResult::RegularObserved:verdict=tb("Variation aller-retour mesurée. La régularité complète du signal n'est pas certifiée par cet échantillonnage.","Both directions measured. Full signal regularity is not certified by this sampling.","Hin- und Rücklauf gemessen. Vollständige Signalgleichmäßigkeit nicht durch Stichproben bestätigt.","Andata e ritorno misurati. Il campionamento non certifica la regolarità completa del segnale.","Ida y vuelta medidas. El muestreo no certifica la regularidad completa.","Ida e volta medidas. A amostragem não certifica a regularidade completa.","Heen- en terugloop gemeten. Volledige signaalregelmaat niet bevestigd door steekproeven.","往復変化を測定。サンプリングのみでは信号全体の滑らかさを保証しない。");break;
    case SweepResult::NoVariation:verdict=tb("Aucune variation reçue pendant le cycle confirmé. Contrôler le capteur et son alimentation.","No variation received during confirmed sweep. Check sensor and supply.","Keine Änderung beim bestätigten Hub empfangen. Sensor und Versorgung prüfen.","Nessuna variazione ricevuta durante la corsa confermata. Controllare sensore e alimentazione.","Sin variación durante el recorrido confirmado. Comprobar sensor y alimentación.","Sem variação durante o percurso confirmado. Verificar sensor e alimentação.","Geen variatie tijdens bevestigde slag. Controleer sensor en voeding.","確認済みの行程で変化なし。センサーと電源を確認。");break;
    default:break;
    }
    workshopVerdict(mems3?QStringLiteral("3"):QStringLiteral("legacy"),0,
        result==SweepResult::NoVariation?WorkshopState::Fault:WorkshopState::Incomplete,verdict+QStringLiteral("\n")+details);
    workshopInformation(this,title,verdict+QStringLiteral("\n\n")+details+QStringLiteral("\n\n")+caution);
}
void DiagnosticPanel::runTestBookLegacyBattery(const QString &title)
{
    using namespace Mems222;
    auto *worker=m_testBookWorker;
    if(!worker||!worker->isConnected()||!diagnosticFresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&diagnosticFresh();};
    if(!ready())return;
    const auto instruction=tb("Contact mis, moteur arrêté. Laisser le véhicule immobilisé. Mesure automatique de la tension reçue par le calculateur ; comparaison à la plage de référence 11–16 V.",
        "Ignition on, engine stopped. Keep the vehicle stationary. Automatic measurement of ECU-reported voltage; comparison with the 11–16 V reference range.",
        "Zündung ein, Motor aus. Fahrzeug steht. Automatische Messung der vom Steuergerät gemeldeten Spannung; Vergleich mit 11–16 V.",
        "Quadro acceso, motore spento, veicolo fermo. Misura automatica della tensione ricevuta dalla centralina; confronto con 11–16 V.",
        "Contacto puesto, motor parado, vehículo inmóvil. Medición automática de la tensión recibida por la ECU; comparación con 11–16 V.",
        "Ignição ligada, motor parado, veículo imobilizado. Medição automática da tensão recebida pela ECU; comparação com 11–16 V.",
        "Contact aan, motor uit, voertuig stil. Automatische meting van de ECU-spanning; vergelijking met 11–16 V.",
        "イグニッションON、エンジン停止、車両停止。ECU受信電圧を自動測定し、11～16 Vの基準範囲と比較。");
    if(QMessageBox::question(this,title,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(this);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instructions(instruction,&dialog);instructions.setWordWrap(true);layout.addWidget(&instructions);
    QLabel live(QStringLiteral("--"),&dialog);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto started=now();
    BatteryObservation observation;
    bool active=true;
    const auto abort=[&](){observation.interrupted=true;dialog.reject();};
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=started)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        const auto data=complete?&r.data:nullptr;
        unsigned raw=0;const bool available=batteryRaw(r.evidence,data,raw);
        observation.add(sample(r.evidence,data).stationary,available,raw,r.receivedAt);
        if(observation.interrupted)abort();
    };
    connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    QTimer timer;timer.setInterval(100);
    connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||t-started>15000||observation.interrupted||(observation.last&&t-observation.last>3000)){abort();return;}
        if(observation.range.count)live.setText(QStringLiteral("%1 V | n=%2").arg(observation.meanV(),0,'f',2).arg(observation.range.count));
        if(observation.ready(t))dialog.accept();
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const auto result=outcome==QDialog::Accepted&&ready()?observation.result(now()):BatteryResult::Incomplete;
    const auto details=observation.range.count?QStringLiteral("n=%1 | avg=%2 V | min=%3 V | max=%4 V").arg(observation.range.count)
        .arg(observation.meanV(),0,'f',2).arg(observation.range.low/10.0,0,'f',1).arg(observation.range.high/10.0,0,'f',1):QStringLiteral("n=0");
    workshopVerdict(QStringLiteral("legacy"),1,result==BatteryResult::WithinReference?WorkshopState::Conform:
        (result==BatteryResult::BelowReference||result==BatteryResult::AboveReference)?WorkshopState::Fault:WorkshopState::Incomplete,details);
    EcuCommunicationLog::note(QStringLiteral("DDBC3907 reference observation family=%1 result=%2 ").arg(int(family)).arg(int(result))+details);
    if(outcome!=QDialog::Accepted&&!observation.interrupted)return;
    QString verdict=tbIncomplete();
    switch(result){
    case BatteryResult::BelowReference:verdict=tb("Tension moyenne inférieure à 11 V : contrôler batterie, alimentation et masses.","Mean voltage below 11 V: check battery, supply and grounds.","Mittlere Spannung unter 11 V: Batterie, Versorgung und Masse prüfen.","Tensione media sotto 11 V: controllare batteria, alimentazione e masse.","Tensión media inferior a 11 V: revisar batería, alimentación y masas.","Tensão média inferior a 11 V: verificar bateria, alimentação e massas.","Gemiddelde spanning onder 11 V: controleer accu, voeding en massa.","平均電圧11 V未満：バッテリー、電源、アースを確認。");break;
    case BatteryResult::WithinReference:verdict=tb("Tension moyenne dans la plage de référence 11–16 V. Ne certifie pas l'état de la batterie.","Mean voltage within the 11–16 V reference range. Does not certify battery condition.","Mittlere Spannung im Referenzbereich 11–16 V. Kein Nachweis des Batteriezustands.","Tensione media nel riferimento 11–16 V. Non certifica lo stato della batteria.","Tensión media en el rango 11–16 V. No certifica el estado de la batería.","Tensão média na referência 11–16 V. Não certifica o estado da bateria.","Gemiddelde spanning binnen 11–16 V. Geen bewijs van accustaat.","平均電圧は11～16 Vの基準内。バッテリー状態を保証しない。");break;
    case BatteryResult::AboveReference:verdict=tb("Tension moyenne supérieure à 16 V : vérifier l'alimentation et la mesure au multimètre.","Mean voltage above 16 V: check the supply and measure with a multimeter.","Mittlere Spannung über 16 V: Versorgung und Messung mit Multimeter prüfen.","Tensione media sopra 16 V: verificare alimentazione e misura con multimetro.","Tensión media superior a 16 V: verificar alimentación y medida con multímetro.","Tensão média superior a 16 V: verificar alimentação e medição com multímetro.","Gemiddelde spanning boven 16 V: controleer voeding en meting met multimeter.","平均電圧16 V超：電源を確認し、テスターで測定。");break;
    default:break;
    }
    workshopInformation(this,title,verdict+QStringLiteral("\n\n")+details);
}
template<typename Fresh>
static void runLegacyCrank(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    const auto instruction=tb("Véhicule immobilisé, frein de stationnement serré, boîte au point mort ou P, ventilation suffisante. Contact mis, moteur arrêté. Démarrer l'acquisition puis effectuer un démarrage normal ; si le moteur ne part pas, relâcher le démarreur après 3 secondes au maximum. Terminer l'essai immédiatement après. Aucun ordre envoyé au démarreur.",
        "Secure vehicle, parking brake applied, neutral or P, adequate ventilation. Ignition on, engine stopped. Start acquisition then make a normal start attempt; if the engine does not start, release the starter within 3 seconds. Finish immediately afterwards. No starter command sent.",
        "Fahrzeug sichern, Feststellbremse anziehen, Leerlauf oder P, ausreichend belüften. Zündung ein, Motor aus. Erfassung starten, normal anlassen; bei Nichtstart nach höchstens 3 Sekunden loslassen. Sofort danach beenden. Kein Anlasserbefehl.",
        "Veicolo fermo, freno di stazionamento inserito, folle o P, ventilazione adeguata. Quadro acceso, motore spento. Avviare acquisizione e tentare avviamento normale; se non parte, rilasciare entro 3 secondi. Terminare subito dopo. Nessun comando al motorino.",
        "Vehículo inmovilizado, freno de estacionamiento, punto muerto o P, ventilación suficiente. Contacto puesto, motor parado. Iniciar adquisición y arranque normal; si no arranca, soltar antes de 3 segundos. Finalizar inmediatamente después. Sin mando al motor de arranque.",
        "Veículo imobilizado, travão de estacionamento, ponto morto ou P, ventilação adequada. Ignição ligada, motor parado. Iniciar aquisição e arranque normal; se não pegar, soltar em até 3 segundos. Terminar logo após. Sem comando ao motor de arranque.",
        "Voertuig vast, parkeerrem aan, neutraal of P, voldoende ventilatie. Contact aan, motor uit. Start meting en start normaal; bij niet aanslaan binnen 3 seconden loslaten. Direct daarna afronden. Geen startercommando.",
        "車両固定、駐車ブレーキ、ニュートラルまたはP、十分な換気。イグニッションON、エンジン停止。取得開始後通常始動し、始動しなければ3秒以内に停止。直後に終了。スターター指令なし。");
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instructions(instruction,&dialog);instructions.setWordWrap(true);layout.addWidget(&instructions);
    QLabel live(QStringLiteral("--"),&dialog);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    auto *start=buttons.addButton(tb("Démarrer l'acquisition","Start acquisition","Erfassung starten","Avvia acquisizione","Iniciar adquisición","Iniciar aquisição","Meting starten","取得開始"),QDialogButtonBox::ActionRole);
    auto *finish=buttons.addButton(tb("Tentative effectuée","Attempt performed","Versuch ausgeführt","Tentativo effettuato","Intento realizado","Tentativa realizada","Poging uitgevoerd","試行完了"),QDialogButtonBox::ActionRole);
    start->setEnabled(false);finish->setEnabled(false);
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto began=now();LegacyCrankObservation observation;
    bool active=true;
    const auto abort=[&](){observation.interrupted=true;dialog.reject();};
    QObject::connect(start,&QPushButton::clicked,&dialog,[&](){
        if(!ready()||!observation.start(now())){abort();return;}start->setEnabled(false);
    });
    QObject::connect(finish,&QPushButton::clicked,&dialog,[&](){if(ready()&&observation.receipts>=2)dialog.accept();else abort();});
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=began)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        const auto value=crankReading(r.evidence,complete?&r.data:nullptr);
        if(observation.startedAt)observation.add(value,r.receivedAt);else observation.baseline(value,r.receivedAt);
        if(observation.interrupted)abort();
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    const auto details=[&](){
        const auto range=[](const Range &v){return v.count?QStringLiteral("%1–%2 | n=%3").arg(v.low).arg(v.high).arg(v.count):QStringLiteral("--");};
        return QStringLiteral("RPM: %1\n80/19: %2\nn=%3 | paired=%4 | positive=%5").arg(range(observation.rpm),range(observation.signal)).arg(observation.receipts).arg(observation.paired).arg(observation.positivePair);
    };
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||t-began>60000||(observation.startedAt&&t-observation.startedAt>15000)||(observation.last&&t-observation.last>3000)){abort();return;}
        start->setEnabled(observation.canStart(t));
        finish->setEnabled(observation.startedAt&&observation.receipts>=2&&observation.last&&t-observation.last<=3000);
        live.setText(details());
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const auto result=observation.result(outcome==QDialog::Accepted&&ready(),now());
    workshopVerdict(QStringLiteral("legacy"),8,result==CrankResult::RotationAndSignal?WorkshopState::Conform:WorkshopState::Incomplete,details());
    QString verdict=tbIncomplete();
    switch(result){
    case CrankResult::RotationAndSignal:verdict=tb("Régime et signal vilebrequin reçus ensemble. Ne certifie pas la synchronisation complète.","RPM and crank signal received together. Full synchronization not certified.","Drehzahl und Kurbelwellensignal gemeinsam empfangen. Vollständige Synchronisierung nicht bestätigt.","Giri e segnale albero motore ricevuti insieme. Sincronizzazione completa non certificata.","RPM y señal de cigüeñal recibidas juntas. Sincronización completa no certificada.","RPM e sinal da cambota recebidos juntos. Sincronização completa não certificada.","Toerental en krukassignaal samen ontvangen. Volledige synchronisatie niet bevestigd.","回転数とクランク信号を同時受信。完全同期は未確認。");break;
    case CrankResult::RotationOnly:case CrankResult::SignalOnly:verdict=tb("Indicateurs partiels ou discordants : contrôler les données disponibles et le circuit du capteur.","Partial or inconsistent indicators: check available data and sensor circuit.","Teilweise oder widersprüchliche Anzeigen: Daten und Sensorkreis prüfen.","Indicatori parziali o discordanti: controllare dati e circuito sensore.","Indicadores parciales o discordantes: revisar datos y circuito del sensor.","Indicadores parciais ou discordantes: verificar dados e circuito do sensor.","Gedeeltelijke of afwijkende signalen: controleer gegevens en sensorcircuit.","指標が部分的または不一致。データとセンサー回路を確認。");break;
    case CrankResult::NeitherObserved:verdict=tb("Ni régime ni signal observés dans les trames reçues. Vérifier la rotation réelle et le circuit ; un événement bref peut échapper aux lectures.","No RPM or signal observed in received frames. Check actual rotation and circuit; a short event may be missed.","Keine Drehzahl und kein Signal empfangen. Reale Drehung und Kreis prüfen; kurzes Ereignis kann fehlen.","Nessun regime o segnale osservato. Verificare rotazione reale e circuito; eventi brevi possono sfuggire.","No se observó RPM ni señal. Verificar giro real y circuito; puede perderse un evento breve.","Sem RPM ou sinal observado. Verificar rotação real e circuito; evento breve pode escapar.","Geen toerental of signaal ontvangen. Controleer werkelijke rotatie en circuit; korte gebeurtenis kan gemist zijn.","回転数・信号なし。実回転と回路を確認。短い事象は取り逃がす可能性あり。");break;
    default:break;
    }
    EcuCommunicationLog::note(QStringLiteral("LEGACY CRANK 80 observation family=%1 result=%2 ").arg(int(family)).arg(int(result))+details());
    if(outcome==QDialog::Accepted||observation.interrupted)workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+details());
}
// DDBC2906 ENGINESTART, LINKFAIL and TEMPGAUGE: independent passive host observations.
template<typename Fresh>
static void runLegacyWorkshopObservation(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh,int kind)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh()||kind<0||kind>4)return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    if(!ready())return;
    const auto instruction=tb("Véhicule immobilisé, frein serré, point mort ou P, ventilation suffisante. Ne pas modifier le contact ni accélérer pendant la mesure. Pour le contrôle moteur tournant, démarrer normalement avant de continuer. Pour la jauge, observer le tableau de bord sans provoquer de surchauffe.",
        "Secure vehicle, parking brake, neutral or P, adequate ventilation. Do not change ignition or accelerate during measurement. For running-engine check, start normally before continuing. For the gauge, observe the dashboard without causing overheating.",
        "Fahrzeug sichern, Feststellbremse, N oder P, ausreichende Belüftung. Während der Messung weder Zündung ändern noch beschleunigen. Für Motorlaufprüfung vorher normal starten. Anzeige beobachten, keine Überhitzung verursachen.",
        "Veicolo fermo, freno inserito, folle o P, ventilazione adeguata. Non cambiare il quadro né accelerare durante la misura. Per il controllo motore in moto avviare normalmente prima. Osservare l'indicatore senza provocare surriscaldamento.",
        "Vehículo inmovilizado, freno aplicado, punto muerto o P, ventilación suficiente. No cambiar el contacto ni acelerar durante la medición. Para comprobar el motor en marcha, arrancar normalmente antes. Observar el indicador sin provocar sobrecalentamiento.",
        "Veículo imobilizado, travão acionado, ponto morto ou P, ventilação adequada. Não mudar a ignição nem acelerar durante a medição. Para verificar motor em funcionamento, arrancar normalmente antes. Observar o indicador sem provocar sobreaquecimento.",
        "Voertuig stil, handrem, neutraal of P, voldoende ventilatie. Contact niet wijzigen of accelereren tijdens de meting. Voor motorloopcontrole eerst normaal starten. Bekijk de meter zonder oververhitting te veroorzaken.",
        "車両固定、駐車ブレーキ、NまたはP、十分な換気。測定中に点火状態を変更せず加速しない。運転確認では事前に通常始動。過熱させず計器を観察。");
    const auto specific=kind==3?
        tb("Contact mis, moteur arrêté. Vérifier la tension ECU et la réception complète.","Ignition on, engine stopped. Check ECU voltage and complete receipt.","Zündung ein, Motor aus. ECU-Spannung und vollständigen Empfang prüfen.","Quadro acceso, motore spento. Controllare tensione ECU e ricezione completa.","Contacto puesto, motor parado. Comprobar tensión ECU y recepción completa.","Ignição ligada, motor parado. Verificar tensão ECU e receção completa.","Contact aan, motor uit. Controleer ECU-spanning en volledige ontvangst.","点火ON、エンジン停止。ECU電圧と完全受信を確認。"):
        kind==4?tb("Moteur déjà tournant au ralenti, pédale relâchée. Observer régime, température et contact de ralenti.","Engine already idling, pedal released. Observe RPM, temperature and idle switch.","Motor läuft im Leerlauf, Pedal losgelassen. Drehzahl, Temperatur und Leerlaufschalter beobachten.","Motore già al minimo, pedale rilasciato. Osservare giri, temperatura e contatto minimo.","Motor al ralentí, pedal suelto. Observar régimen, temperatura y contacto de ralentí.","Motor ao ralenti, pedal solto. Observar rotação, temperatura e contacto de ralenti.","Motor stationair, pedaal los. Observeer toerental, temperatuur en stationairschakelaar.","アイドル運転中、ペダル解放。回転数・温度・アイドル接点を観察。"):QString();
    const auto guidanceText=instruction+(specific.isEmpty()?QString():QStringLiteral("\n\n")+specific);
    if(QMessageBox::question(parent,title,guidanceText,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel guidance(guidanceText,&dialog);guidance.setWordWrap(true);layout.addWidget(&guidance);
    QLabel live(QStringLiteral("--"),&dialog);live.setWordWrap(true);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto started=QDateTime::currentMSecsSinceEpoch();
    QElapsedTimer elapsed;elapsed.start();
    qint64 lastReceipt=0,firstQualified=0,lastQualified=0;
    unsigned completeCount=0,partialCount=0,qualified=0;
    Range rpm,temperature,voltage;
    bool interrupted=false,active=true;
    const auto abort=[&](){interrupted=true;dialog.reject();};
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=started||r.receivedAt<=lastReceipt)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        const auto now=QDateTime::currentMSecsSinceEpoch();
        if(r.receivedAt>now||now-r.receivedAt>3000)return;
        lastReceipt=r.receivedAt;
        if(complete)++completeCount;else ++partialCount;
        const auto data=complete?&r.data:nullptr;
        bool valid=false;
        if(kind==0){
            const auto v=crankReading(r.evidence,data);
            if(v.rpmKnown){rpm.add(int(v.rpm),false);valid=v.rpm>0;}
        }else if(kind==1){
            valid=complete;
        }else if(kind==2){
            const auto v=temperatureReading(r.evidence,data,true);
            if(v.received&&v.plausible&&v.faultKnown&&!v.storedFault){temperature.add(v.celsius,false);valid=true;}
        }else if(kind==3){
            unsigned raw=0;
            const auto engine=crankReading(r.evidence,data);
            const bool available=batteryRaw(r.evidence,data,raw);
            if(available)voltage.add(int(raw),false);
            if(engine.rpmKnown)rpm.add(int(engine.rpm),false);
            valid=complete&&engine.rpmKnown&&engine.rpm==0&&sample(r.evidence,data).stationary&&available&&raw>=110&&raw<=160;
        }else{
            const auto engine=crankReading(r.evidence,data);
            const auto v=temperatureReading(r.evidence,data,true);
            const auto inputs=sample(r.evidence,data);
            if(engine.rpmKnown)rpm.add(int(engine.rpm),false);
            if(v.received&&v.plausible&&v.faultKnown&&!v.storedFault)temperature.add(v.celsius,false);
            valid=engine.rpmKnown&&engine.rpm>0&&v.received&&v.plausible&&v.faultKnown&&!v.storedFault&&inputs.switchValid&&inputs.idle;
        }
        if(!valid){qualified=0;firstQualified=lastQualified=0;return;}
        if(!qualified||r.receivedAt-lastQualified>3000){qualified=0;firstQualified=r.receivedAt;}
        lastQualified=r.receivedAt;++qualified;
        if(qualified>=3&&lastQualified-firstQualified>=500){active=false;dialog.accept();}
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    const auto details=[&](){
        return QStringLiteral("RX: %1 | Partial RX: %2 | n=%3\nRPM: %4 | ECT: %5 °C | U: %6 V")
            .arg(completeCount).arg(partialCount).arg(qualified)
            .arg(rpm.count?QString::number(rpm.last):QStringLiteral("--"))
            .arg(temperature.count?QString::number(temperature.last):QStringLiteral("--"))
            .arg(voltage.count?QString::number(voltage.last/10.0,'f',1):QStringLiteral("--"));
    };
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        if(!ready()||elapsed.elapsed()>15000||(lastReceipt&&QDateTime::currentMSecsSinceEpoch()-lastReceipt>3000)){abort();return;}
        live.setText(details());
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&!interrupted&&ready()&&qualified>=3&&lastQualified>0&&QDateTime::currentMSecsSinceEpoch()-lastQualified<=3000;
    const auto observed=tb("Observation qualifiée sur trois réceptions consécutives au minimum. Ce résultat ne certifie pas la procédure TestBook complète.",
        "Observation qualified on at least three consecutive receipts. This does not certify the complete TestBook procedure.",
        "Beobachtung durch mindestens drei aufeinanderfolgende Empfänge qualifiziert. Kein Nachweis der vollständigen TestBook-Prozedur.",
        "Osservazione qualificata su almeno tre ricezioni consecutive. Non certifica la procedura TestBook completa.",
        "Observación cualificada en al menos tres recepciones consecutivas. No certifica el procedimiento TestBook completo.",
        "Observação qualificada em pelo menos três receções consecutivas. Não certifica o procedimento TestBook completo.",
        "Waarneming gekwalificeerd met minstens drie opeenvolgende ontvangsten. Geen bewijs van de volledige TestBook-procedure.",
        "3回以上連続受信で観察確認。完全なTestBook手順の合格ではない。");
    const auto gaugeNote=tb("Comparer la température ECU affichée à l'indication de la jauge. Aucun pilotage de la jauge ni seuil de concordance constructeur établi.",
        "Compare displayed ECU temperature with the gauge indication. No gauge actuation or established OEM agreement threshold.",
        "Angezeigte ECU-Temperatur mit Anzeige vergleichen. Keine Ansteuerung oder bestätigte Herstellertoleranz.",
        "Confrontare la temperatura ECU con l'indicatore. Nessun comando indicatore o soglia costruttore stabilita.",
        "Comparar temperatura ECU con el indicador. Sin accionamiento ni umbral de concordancia del fabricante establecido.",
        "Comparar temperatura ECU com o indicador. Sem acionamento nem limite de concordância do fabricante estabelecido.",
        "Vergelijk ECU-temperatuur met de meter. Geen aansturing of vastgestelde fabriekstolerantie.",
        "ECU表示温度と計器を比較。計器駆動・メーカー一致基準は未確定。");
    if(EcuCommunicationLog::currentPath()==origin)
        workshopVerdict(QStringLiteral("legacy"),22+kind,
        accepted&&(kind==0||kind==1||kind==3)?WorkshopState::Conform:WorkshopState::Incomplete,details());
    EcuCommunicationLog::note(QStringLiteral("Legacy workshop observation kind=%1 accepted=%2 ").arg(kind).arg(accepted?1:0)+details());
    if(outcome==QDialog::Accepted||interrupted)workshopInformation(parent,title,(accepted?observed:tbIncomplete())+QStringLiteral("\n\n")+details()+(kind==2?QStringLiteral("\n\n")+gaugeNote:QString()));
}
template<typename Fresh>
static void runLegacyLambda(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh,bool regulation=false)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    const auto instructions=tb("Véhicule immobilisé, ventilation suffisante, moteur chaud au ralenti. Lecture de la tension lambda, de son statut et de la boucle de richesse. Aucun actionneur commandé. Arrêter si les conditions ne sont plus sûres.",
        "Vehicle stationary, adequate ventilation, warm engine idling. Read lambda voltage, status and fuel loop. No actuator command. Stop if conditions become unsafe.",
        "Fahrzeug steht, ausreichende Belüftung, warmer Motor im Leerlauf. Lambdaspannung, Status und Regelkreis lesen. Keine Stellgliedsteuerung. Bei unsicheren Bedingungen abbrechen.",
        "Veicolo fermo, ventilazione adeguata, motore caldo al minimo. Lettura tensione lambda, stato e circuito di regolazione. Nessun comando attuatore. Interrompere se non sicuro.",
        "Vehículo inmóvil, ventilación suficiente, motor caliente al ralentí. Lectura de tensión lambda, estado y lazo de riqueza. Sin mando de actuadores. Detener si no es seguro.",
        "Veículo imobilizado, ventilação suficiente, motor quente ao ralenti. Leitura de tensão lambda, estado e malha de mistura. Sem comando de atuadores. Parar se não for seguro.",
        "Voertuig stil, voldoende ventilatie, warme motor stationair. Lambdaspanning, status en regelkring lezen. Geen actuatorcommando. Stop bij onveilige omstandigheden.",
        "車両停止、十分な換気、暖機後アイドル。ラムダ電圧、状態、燃調ループを読取。アクチュエータ指令なし。安全でなければ中止。");
    if(!ready()||QMessageBox::question(parent,title,instructions,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instruction(instructions,&dialog);instruction.setWordWrap(true);layout.addWidget(&instruction);
    QLabel live(QStringLiteral("--"),&dialog);live.setWordWrap(true);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto started=now();
    LambdaObservation observation;
    bool active=true;
    const auto abort=[&](){observation.interrupted=true;dialog.reject();};
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=started)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        observation.add(lambdaReading(r.evidence,complete?&r.data:nullptr),r.receivedAt);
        if(observation.interrupted)abort();
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    const auto details=[&](){
        const auto range=[](const Range &v){return v.count?QStringLiteral("%1–%2 mV | n=%3").arg(v.low).arg(v.high).arg(v.count):QStringLiteral("--");};
        auto report=tb("Tension lambda","Lambda voltage","Lambdaspannung","Tensione lambda","Tensión lambda","Tensão lambda","Lambdaspanning","ラムダ電圧")+QStringLiteral(": ")+range(observation.voltage)+QLatin1Char('\n')+
            tb("En boucle fermée","In closed loop","Im geschlossenen Regelkreis","In circuito chiuso","En lazo cerrado","Em malha fechada","In gesloten regelkring","閉ループ中")+QStringLiteral(": ")+range(observation.closedVoltage)+QLatin1Char('\n')+
            tb("Boucle ouverte / fermée / absente","Open / closed / missing loop","Offener / geschlossener / fehlender Regelkreis","Circuito aperto / chiuso / assente","Lazo abierto / cerrado / ausente","Malha aberta / fechada / ausente","Open / gesloten / ontbrekende regelkring","開 / 閉 / 欠落ループ")+QStringLiteral(": %1 / %2 / %3\n").arg(observation.openLoop).arg(observation.closedLoop).arg(observation.loopMissing)+
            tb("Statut défaut / normal / inconnu","Fault / normal / unknown status","Fehler / normal / unbekannter Status","Stato guasto / normale / ignoto","Estado fallo / normal / desconocido","Estado avaria / normal / desconhecido","Status fout / normaal / onbekend","故障 / 正常 / 不明状態")+QStringLiteral(": %1 / %2 / %3").arg(observation.statusFault).arg(observation.statusNormal).arg(observation.statusUnknown);
        if(regulation){
            const auto receivedRange=[](const Range &v){return v.count?QStringLiteral("%1–%2 | n=%3").arg(v.low).arg(v.high).arg(v.count):QStringLiteral("--");};
            report+=QLatin1Char('\n')+tb("Fréquence lambda reçue (valeur brute)","Received lambda frequency (raw)","Empfangene Lambda-Frequenz (Rohwert)","Frequenza lambda ricevuta (grezza)","Frecuencia lambda recibida (bruta)","Frequência lambda recebida (bruta)","Ontvangen lambdafrequentie (ruw)","受信ラムダ周波数（生値）")+QStringLiteral(": ")+receivedRange(observation.closedFrequency)+QStringLiteral(" | ")+tb("Absentes / invalides","Missing / invalid","Fehlend / ungültig","Assenti / non valide","Ausentes / inválidas","Ausentes / inválidas","Ontbrekend / ongeldig","欠落 / 無効")+QStringLiteral(": %1 / 0").arg(observation.closedFrequencyMissing);
            report+=QLatin1Char('\n')+tb("Rapport cyclique lambda reçu (%)","Received lambda duty cycle (%)","Empfangener Lambda-Tastgrad (%)","Duty cycle lambda ricevuto (%)","Ciclo de trabajo lambda recibido (%)","Ciclo de trabalho lambda recebido (%)","Ontvangen lambda-dutycycle (%)","受信ラムダデューティ比（%）")+QStringLiteral(": ")+receivedRange(observation.closedDuty)+QStringLiteral(" | ")+tb("Absentes / invalides","Missing / invalid","Fehlend / ungültig","Assenti / non valide","Ausentes / inválidas","Ausentes / inválidas","Ontbrekend / ongeldig","欠落 / 無効")+QStringLiteral(": %1 / %2").arg(observation.closedDutyMissing).arg(observation.closedDutyInvalid);
            report+=QLatin1Char('\n')+tb("Variations entre lectures consécutives en boucle fermée","Changes between consecutive closed-loop readings","Änderungen zwischen aufeinanderfolgenden Messungen im geschlossenen Regelkreis","Variazioni tra letture consecutive in circuito chiuso","Variaciones entre lecturas consecutivas en lazo cerrado","Variações entre leituras consecutivas em malha fechada","Veranderingen tussen opeenvolgende metingen in gesloten regelkring","閉ループ連続読取間の変化数")+QStringLiteral(": %1").arg(observation.closedVoltageChanges);
        }
        return report;
    };
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||t-started>15000||(observation.last&&t-observation.last>3000)){abort();return;}
        live.setText(details());
        if(observation.ready(t))dialog.accept();
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&ready()&&observation.ready(now());
    const auto verdict=accepted?tb("Mesures acquises. La variation de tension et la boucle de richesse ne certifient pas à elles seules le bon état de la sonde.",
        "Measurements acquired. Voltage variation and fuel loop alone do not certify sensor condition.",
        "Messwerte erfasst. Spannungsänderung und Regelkreis allein bestätigen den Sensorzustand nicht.",
        "Misure acquisite. Variazione di tensione e circuito di regolazione non certificano da soli lo stato della sonda.",
        "Medidas adquiridas. La variación de tensión y el lazo no certifican por sí solos el estado de la sonda.",
        "Medições adquiridas. A variação de tensão e a malha não certificam por si só o estado da sonda.",
        "Metingen verkregen. Spanningsvariatie en regelkring alleen bewijzen de sensortoestand niet.",
        "測定完了。電圧変化と燃調ループだけではセンサー正常を保証しない。"):tbIncomplete();
    const auto qualified=legacyLambdaVerdict(observation,accepted,ready(),now(),regulation);
    const auto conclusion=qualified==LegacyLambdaVerdict::ReportedFault?
        tb("Statut de défaut lambda répété et cohérent reçu du calculateur. Contrôler le circuit ; la pièce en cause n’est pas identifiée.",
           "Repeated consistent lambda fault status received from the ECU. Check the circuit; the failed part is not identified.",
           "Wiederholt konsistenter Lambda-Fehlerstatus empfangen. Stromkreis prüfen; defektes Bauteil nicht bestimmt.",
           "Stato guasto lambda ripetuto e coerente ricevuto. Controllare il circuito; componente guasto non identificato.",
           "Estado de fallo lambda repetido y coherente recibido. Revisar el circuito; componente averiado no identificado.",
           "Estado de avaria lambda repetido e coerente recebido. Verificar circuito; componente avariado não identificado.",
           "Herhaalde consistente lambdafoutstatus ontvangen. Circuit controleren; defect onderdeel niet bepaald.",
           "ECUから一貫したラムダ故障状態を反復受信。回路を点検。故障部品は未特定。"):
        qualified==LegacyLambdaVerdict::ActivityObserved?
        tb("Activité lambda observée en boucle fermée, avec statut normal cohérent. Conforme à ce contrôle de réception uniquement ; limites constructeur non validées.",
           "Lambda activity observed in closed loop with consistent normal status. Pass for this reception check only; OEM limits not validated.",
           "Lambda-Aktivität im geschlossenen Regelkreis bei konsistent normalem Status beobachtet. Nur Empfangsprüfung bestanden; Herstellergrenzen nicht bestätigt.",
           "Attività lambda osservata in circuito chiuso con stato normale coerente. Conforme solo a questo controllo di ricezione; limiti costruttore non validati.",
           "Actividad lambda observada en lazo cerrado con estado normal coherente. Conforme solo a esta recepción; límites del fabricante no validados.",
           "Atividade lambda observada em malha fechada com estado normal coerente. Conforme apenas a esta receção; limites do fabricante não validados.",
           "Lambda-activiteit in gesloten regelkring met consistente normale status. Alleen ontvangstcontrole geslaagd; fabrieksgrenzen niet bevestigd.",
           "正常状態が一貫し閉ループでラムダ活動を観察。受信確認のみ適合。メーカー限界は未検証。"):
        tbIncomplete();
    const auto state=qualified==LegacyLambdaVerdict::ReportedFault?WorkshopState::Fault:
        qualified==LegacyLambdaVerdict::ActivityObserved?WorkshopState::Conform:WorkshopState::Incomplete;
    workshopVerdict(QStringLiteral("legacy"),regulation?10:7,state,conclusion+QStringLiteral("\n")+details());
    EcuCommunicationLog::note((regulation?QStringLiteral("DDBC5405 LAMBDA REGULATION observation family=%1 accepted=%2 verdict=%3 "):QStringLiteral("LEGACY LAMBDA 7D observation family=%1 accepted=%2 verdict=%3 ")).arg(int(family)).arg(accepted?1:0).arg(int(qualified))+details());
    if(accepted||observation.interrupted)workshopInformation(parent,title,conclusion+QStringLiteral("\n\n")+verdict+QStringLiteral("\n\n")+details());
}
// DDBC/F/G/W/K4301: passive warm-up observation, not the complete SML tactic.
template<typename Fresh>
static void runLegacyWarmup(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    const auto unknown=tb("Référence non établie","Reference not established","Referenz nicht nachgewiesen","Riferimento non stabilito","Referencia no establecida","Referência não estabelecida","Referentie niet vastgesteld","基準未確定");
    const QStringList profiles{unknown,QStringLiteral("DDBC4301"),QStringLiteral("DDBF4301"),QStringLiteral("DDBG4301"),QStringLiteral("DDBW4301"),QStringLiteral("DDBK4301")};
    bool chosen=false;
    const auto profile=WorkshopInputDialog::getItem(parent,title,tb("Carte correspondant au véhicule réel","Card matching the actual vehicle","Karte des tatsächlichen Fahrzeugs","Scheda del veicolo reale","Tarjeta del vehículo real","Ficha do veículo real","Kaart van het werkelijke voertuig","実車に対応するカード"),profiles,0,false,&chosen);
    if(!chosen||!ready())return;
    const bool referenceKnown=profiles.indexOf(profile)>0;
    const auto instruction=tb("Véhicule immobilisé, frein serré, point mort ou P, local ventilé. Moteur déjà démarré, laisser chauffer au ralenti. Surveiller la température réelle et les alertes du véhicule. Arrêter en cas de surchauffe ou d'anomalie. Ne pas accélérer pour atteindre la cible.","Secure vehicle, parking brake, neutral or P, ventilated area. With engine already running, let it warm at idle. Monitor actual temperature and vehicle warnings. Stop for overheating or abnormal behaviour. Do not accelerate to reach the target.","Fahrzeug sichern, Feststellbremse, Leerlauf oder P, belüftet. Bei laufendem Motor im Leerlauf warm werden lassen. Temperatur und Fahrzeugwarnungen überwachen. Bei Überhitzung oder Auffälligkeit abstellen. Nicht zum Erreichen des Ziels beschleunigen.","Veicolo fermo, freno inserito, folle o P, area ventilata. Motore già avviato, scaldare al minimo. Controllare temperatura e avvisi del veicolo. Fermare se surriscaldamento o anomalie. Non accelerare per raggiungere il valore.","Vehículo inmóvil, freno aplicado, punto muerto o P, zona ventilada. Motor ya arrancado, calentar al ralentí. Vigilar temperatura y avisos del vehículo. Parar ante sobrecalentamiento o anomalía. No acelerar para alcanzar el objetivo.","Veículo imobilizado, travão aplicado, ponto morto ou P, zona ventilada. Motor já ligado, aquecer ao ralenti. Vigiar temperatura e avisos do veículo. Parar perante sobreaquecimento ou anomalia. Não acelerar para atingir o alvo.","Voertuig stil, parkeerrem, neutraal of P, ventilatie. Motor draait al; stationair opwarmen. Bewaak temperatuur en voertuigmeldingen. Stop bij oververhitting of afwijkingen. Niet accelereren om het doel te bereiken.","車両固定、駐車ブレーキ、NまたはP、換気。始動済みのエンジンをアイドル暖機。実温度と警告を監視。過熱や異常時は停止。目標到達のために加速しない。");
    const auto targetText=referenceKnown?tb("Cible SML 88 (°C supposés), observation indicative ; ne certifie pas le circuit ni le thermostat.","SML target 88 (°C assumed), indicative observation; does not certify circuit or thermostat.","SML-Ziel 88 (°C angenommen), orientierende Beobachtung; kein Nachweis für Stromkreis oder Thermostat.","Obiettivo SML 88 (°C presunti), osservazione indicativa; non certifica circuito o termostato.","Objetivo SML 88 (°C supuestos), observación orientativa; no certifica circuito ni termostato.","Alvo SML 88 (°C presumidos), observação indicativa; não certifica circuito nem termóstato.","SML-doel 88 (°C aangenomen), indicatieve waarneming; certificeert circuit of thermostaat niet.","SML目標88（°Cと仮定）、参考観察のみ。回路・サーモスタット合格は未確認。"):unknown;
    if(QMessageBox::question(parent,title,instruction+QStringLiteral("\n\n")+targetText,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel guidance(instruction+QStringLiteral("\n\n")+targetText,&dialog);guidance.setWordWrap(true);layout.addWidget(&guidance);
    QLabel live(QStringLiteral("--"),&dialog);live.setWordWrap(true);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    auto *finish=buttons.addButton(tb("Terminer l'observation","Finish observation","Beobachtung beenden","Terminare osservazione","Terminar observación","Terminar observação","Waarneming beëindigen","観察終了"),QDialogButtonBox::ActionRole);
    finish->setEnabled(false);
    QElapsedTimer elapsed;elapsed.start();
    const auto started=QDateTime::currentMSecsSinceEpoch();
    qint64 lastReceipt=0,lastValidMs=-1;
    Range coolant,rpm;
    LegacyWarmupTarget target;
    unsigned invalid=0;
    bool interrupted=false,active=true;
    const auto abort=[&](){interrupted=true;dialog.reject();};
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    QObject::connect(finish,&QPushButton::clicked,&dialog,[&](){
        if(!ready()||!coolant.count||lastValidMs<0||elapsed.elapsed()-lastValidMs>3000){abort();return;}
        active=false;dialog.accept();
    });
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=started||r.receivedAt<=lastReceipt)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        lastReceipt=r.receivedAt;
        const auto ms=elapsed.elapsed();
        if(ms>=600000||(lastValidMs<0?ms>15000:ms-lastValidMs>3000)){abort();return;}
        const auto data=complete?&r.data:nullptr;
        const auto engine=crankReading(r.evidence,data);
        const auto temp=temperatureReading(r.evidence,data,true);
        target.add(engine,temp,referenceKnown,r.receivedAt);
        if(target.interrupted){abort();return;}
        if(!engine.rpmKnown||!temp.received||!temp.plausible||!temp.faultKnown){
            ++invalid;finish->setEnabled(false);return;
        }
        lastValidMs=ms;coolant.add(temp.celsius,false);rpm.add(int(engine.rpm),false);
        finish->setEnabled(true);
        if(target.reached(QDateTime::currentMSecsSinceEpoch())){active=false;dialog.accept();}
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto ms=elapsed.elapsed();
        if(!ready()||ms>=600000||(lastValidMs<0?ms>15000:ms-lastValidMs>3000)){abort();return;}
        live.setText(QStringLiteral("LDR / ECT: %1 °C | RPM: %2 | n=%3 | t=%4 s").arg(coolant.count?QString::number(coolant.last):QStringLiteral("--"),rpm.count?QString::number(rpm.last):QStringLiteral("--")).arg(coolant.count).arg(ms/1000));
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&!interrupted&&ready()&&lastValidMs>=0&&elapsed.elapsed()-lastValidMs<=3000;
    const bool reached=target.qualified(accepted,ready(),referenceKnown,QDateTime::currentMSecsSinceEpoch());
    const auto verdict=reached?tb("Cible thermique indicative observée sur trois réceptions consécutives au minimum.","Indicative thermal target observed on at least three consecutive receipts.","Orientierender Temperaturwert bei mindestens drei aufeinanderfolgenden Empfängen beobachtet.","Obiettivo termico indicativo osservato in almeno tre ricezioni consecutive.","Objetivo térmico orientativo observado en al menos tres recepciones consecutivas.","Alvo térmico indicativo observado em pelo menos três receções consecutivas.","Indicatief temperatuurdoel bij minstens drie opeenvolgende ontvangsten waargenomen.","参考温度目標を3回以上連続受信。"):accepted?tb("Observation terminée sans confirmation de la cible thermique.","Observation ended without thermal target confirmation.","Beobachtung ohne Bestätigung des Temperaturziels beendet.","Osservazione conclusa senza conferma del valore termico.","Observación finalizada sin confirmar el objetivo térmico.","Observação concluída sem confirmar o alvo térmico.","Waarneming beëindigd zonder bevestiging van temperatuurdoel.","温度目標未確認で観察終了。"):tbIncomplete();
    const auto detail=profile+QStringLiteral("\nECT min/max: %1 / %2 °C | n=%3 | t=%4 s").arg(coolant.count?QString::number(coolant.low):QStringLiteral("--"),coolant.count?QString::number(coolant.high):QStringLiteral("--")).arg(coolant.count).arg(elapsed.elapsed()/1000);
    workshopVerdict(QStringLiteral("legacy"),18,reached?WorkshopState::Conform:WorkshopState::Incomplete,
        verdict+QStringLiteral("\n")+detail+QStringLiteral("\n")+targetText);
    if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("Legacy4301 warmup accepted=%1 reached=%2 invalid=%3 ").arg(accepted?1:0).arg(reached?1:0).arg(invalid)+detail);
    if(accepted||interrupted)workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+detail+QStringLiteral("\n")+targetText);
}
struct IdleRef { const char *profile; int limits[3][3]; };
static const IdleRef legacyIdleRefs[]={
    {"DDBC3902 R17LTI20",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBC3902 R17LTI20 AUTO",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBC3902 R17LTI20_T",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBC3902 R17LTI20_T200PS",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBF3902 R6TBI11_8",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBF3902 R6TBI14_8",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBF3902 R6TBI14_8CVT",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBF3902 R6TBI14_16",{{30,40,60},{20,35,55},{15,30,50}}},
    {"DDBG3902 R6MPC14_16",{{30,40,55},{20,35,55},{15,30,50}}},
    {"DDBG3902 R6MPB14_16",{{20,30,50},{15,30,45},{10,20,40}}},
    {"DDBW3902 R8GMPI1416",{{20,30,55},{15,30,50},{10,20,35}}},
    {"DDBW3902 R8GMPI1616",{{20,30,65},{15,30,60},{10,20,35}}},
    {"DDBW3902 R8GMPI1616CVT",{{20,30,65},{15,30,60},{10,20,55}}},
    {"DDBW3902 R8GMPI1816",{{20,30,65},{15,30,60},{10,20,35}}},
    {"DDBK3902 SYNCHRO_T2PS",{{30,40,60},{20,35,55},{15,30,50}}}
};
static_assert(sizeof(legacyIdleRefs)/sizeof(legacyIdleRefs[0])==15,"IAC profile count");

static const int legacyMapLow[]={0,37,34,34,37,34,33,37,33,33,37,33,33,28,28,28,28,28,28,28,28,28,28,28,28,30,30,30,30,30,30,36,34,32,36,32,31,36,34,32,34,32,27,37,33,33};
static const int legacyMapHigh[]={0,52,48,41,52,48,41,50,45,38,50,45,38,42,38,35,42,38,35,42,38,35,42,38,35,45,42,39,45,42,39,45,43,39,43,40,38,47,45,41,42,40,36,50,45,40};
static_assert(sizeof(legacyMapLow)/sizeof(legacyMapLow[0])==46,"MAP reference count");
static_assert(sizeof(legacyMapHigh)/sizeof(legacyMapHigh[0])==46,"MAP reference count");


// Read-only view of the existing legacy 3902 reference tables (lots 134–135).
template<typename Fresh>
static void runLegacyReferences(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    if(!ready())return;
    const auto unknown=tb("Référence non établie","Reference not established","Referenz nicht nachgewiesen","Riferimento non stabilito","Referencia no establecida","Referência não estabelecida","Referentie niet vastgesteld","基準未確定");
    QStringList profiles{unknown};
    for(const auto &ref:legacyIdleRefs)profiles.append(QString::fromLatin1(ref.profile));
    bool chosen=false;
    const auto profile=WorkshopInputDialog::getItem(parent,title,
        tb("Référence exacte du véhicule, si connue","Exact vehicle reference, if known","Exakte Fahrzeugreferenz, falls bekannt","Riferimento esatto del veicolo, se noto","Referencia exacta del vehículo, si se conoce","Referência exata do veículo, se conhecida","Exacte voertuigreferentie, indien bekend","実車の正確な基準（既知の場合）"),profiles,0,false,&chosen);
    if(!chosen||!ready())return;
    const int i=profiles.indexOf(profile)-1;
    if(i<0||i>=15){
        workshopInformation(parent,title,unknown);
        return;
    }
    const QStringList bands{unknown,QStringLiteral("MILE1 — < 16 km (10 mi)"),QStringLiteral("MILE2 — > 16 km (10 mi), < 850 km (500 mi)"),QStringLiteral("MILE3 — > 850 km (500 mi)")};
    const auto band=WorkshopInputDialog::getItem(parent,title,
        tb("Tranche du CD ; km et miles non équivalents. En cas de doute ou limite choisir inconnue.","CD band; km and miles not equivalent. At a boundary or if in doubt choose unknown.","CD-Bereich; km und Meilen nicht gleichwertig. Bei Grenze oder Zweifel unbekannt wählen.","Fascia CD; km e miglia non equivalenti. Al limite o in dubbio scegliere sconosciuta.","Tramo CD; km y millas no equivalentes. En límite o duda elegir desconocida.","Faixa CD; km e milhas não equivalentes. No limite ou em dúvida escolher desconhecida.","CD-klasse; km en mijlen niet equivalent. Bij grens of twijfel onbekend kiezen.","CD区分：kmとマイルは非等価。境界または不明なら未確定を選択。"),bands,0,false,&chosen);
    if(!chosen||!ready())return;
    const int b=bands.indexOf(band)-1;
    const int nominalRpm=i==14?800:875;
    const int tpsRange=(i>=10&&i<=13)?130:100;
    QString detail=profile+QStringLiteral("\nEngineWarm: 88 | HotIdleSpeed: %1 | ThrotPotRange: %2 | HalfAirBypass: 10").arg(nominalRpm).arg(tpsRange);
    if(b>=0&&b<3){
        const int mapIndex=1+3*i+b;
        const auto &iac=legacyIdleRefs[i].limits[b];
        detail+=QStringLiteral("\n%1\nMAP min/max: %2/%3\nIAC min/nom/max: %4/%5/%6").arg(band).arg(legacyMapLow[mapIndex]).arg(legacyMapHigh[mapIndex]).arg(iac[0]).arg(iac[1]).arg(iac[2]);
    }else{
        detail+=QStringLiteral("\nMAP / IAC: ")+unknown;
    }
    const auto caution=tb("Valeurs SML brutes du CD. Unités et échelles ECU non toutes confirmées. Consultation uniquement, aucun verdict ni réglage, aucune commande envoyée.","Raw CD SML values. ECU units and scales not all confirmed. Reference only, no verdict or adjustment, no command sent.","Rohe CD-SML-Werte. ECU-Einheiten und Skalen nicht alle bestätigt. Nur Referenz, kein Urteil oder Einstellen, kein Befehl gesendet.","Valori SML grezzi CD. Unità e scale ECU non tutte confermate. Solo consultazione, nessun verdetto o regolazione, nessun comando inviato.","Valores SML brutos del CD. Unidades y escalas ECU no todas confirmadas. Solo consulta, sin veredicto ni ajuste, sin enviar órdenes.","Valores SML brutos do CD. Unidades e escalas ECU não todas confirmadas. Só consulta, sem veredicto nem ajuste, nenhum comando enviado.","Ruwe CD-SML-waarden. ECU-eenheden en schalen niet allemaal bevestigd. Alleen naslag, geen oordeel of afstelling, geen opdracht verzonden.","CDのSML生値。ECU単位と尺度は全て確認されていない。参照のみ、判定・調整・指令送信なし。");
    EcuCommunicationLog::note(QStringLiteral("Legacy3902 reference only | ")+detail);
    workshopInformation(parent,title,detail+QStringLiteral("\n\n")+caution);
}
template<typename Fresh>
static void runLegacyIdle(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    // ISO0008 lots 134–135: StepLow/StepNom/StepHigh, original SML integers.
    // The relationship to ordinary 80/12 units is not established.
    const auto &refs=legacyIdleRefs;
    const auto unknown=tb("Référence non établie","Reference not established","Referenz nicht nachgewiesen","Riferimento non stabilito","Referencia no establecida","Referência não estabelecida","Referentie niet vastgesteld","基準未確定");
    const QStringList bands{QStringLiteral("MILE1 — < 16 km (10 mi)"),QStringLiteral("MILE2 — > 16 km (10 mi), < 850 km (500 mi)"),QStringLiteral("MILE3 — > 850 km (500 mi)")};
    QStringList profiles{unknown};
    for(const auto &ref:refs)profiles.append(QString::fromLatin1(ref.profile));
    bool chosen=false;
    const auto profile=WorkshopInputDialog::getItem(parent,title,
        tb("Référence IAC exacte du véhicule, si connue","Exact vehicle IAC reference, if known","Exakte IAC-Fahrzeugreferenz, falls bekannt","Riferimento IAC esatto del veicolo, se noto","Referencia IAC exacta del vehículo, si se conoce","Referência IAC exata do veículo, se conhecida","Exacte IAC-voertuigreferentie, indien bekend","車両の正確なIAC基準（既知の場合）"),
        profiles,0,false,&chosen);
    if(!chosen||!ready())return;
    const int selected=profiles.indexOf(profile)-1;
    int band=-1;
    if(selected>=0&&selected<15){
        QStringList bandChoices{unknown};bandChoices.append(bands);
        const auto bandLabel=WorkshopInputDialog::getItem(parent,title,
            tb("Tranche du CD : km et miles non équivalents ; en cas de doute ou limite choisir inconnue.","CD band: km and miles not equivalent; at a boundary or if in doubt choose unknown.","CD-Bereich: km und Meilen nicht gleichwertig; bei Grenze oder Zweifel unbekannt wählen.","Fascia CD: km e miglia non equivalenti; al limite o in dubbio scegliere sconosciuta.","Tramo CD: km y millas no equivalentes; en límite o duda elegir desconocido.","Faixa CD: km e milhas não equivalentes; no limite ou em dúvida escolher desconhecida.","CD-klasse: km en mijlen niet equivalent; bij grens of twijfel onbekend kiezen.","CD区分：kmとマイルは非等価。境界または不明なら未確定を選択。"),
            bandChoices,0,false,&chosen);
        if(!chosen||!ready())return;
        band=bands.indexOf(bandLabel);
    }
    // CHECKENGINETYPE, lots 134–135: HotIdleSpeed 875 except DDBK 800.
    const int nominalRpm=selected>=0&&selected<15?(selected==14?800:875):0;
    const auto nominalLabel=tb("Régime nominal de ralenti du CD","CD nominal idle speed","CD-Leerlauf-Solldrehzahl","Regime minimo nominale CD","Régimen nominal de ralentí del CD","Regime nominal de ralenti do CD","Nominaal stationair toerental CD","CDのアイドル基準回転数");
    QString referenceDetails;
    if(selected>=0&&selected<15&&band>=0&&band<3){
        const auto &v=refs[selected].limits[band];
        referenceDetails=QStringLiteral("\n%1 | %2 | IAC min/nom/max (SML): %3/%4/%5\n").arg(profile,bands.at(band)).arg(v[0]).arg(v[1]).arg(v[2])+
            tb("Référence brute du CD. Échelle 80/12 non confirmée : comparaison visuelle seulement, aucun verdict ni réglage automatique.","Raw CD reference. 80/12 scale unconfirmed: visual comparison only, no verdict or automatic adjustment.","Rohe CD-Referenz. 80/12-Skala unbestätigt: nur visueller Vergleich, kein Urteil oder automatische Einstellung.","Riferimento grezzo CD. Scala 80/12 non confermata: solo confronto visivo, nessun verdetto o regolazione automatica.","Referencia bruta del CD. Escala 80/12 sin confirmar: solo comparación visual, sin veredicto ni ajuste automático.","Referência bruta do CD. Escala 80/12 não confirmada: comparação visual, sem veredicto ou ajuste automático.","Ruwe CD-referentie. Schaal 80/12 onbevestigd: alleen visuele vergelijking, geen oordeel of automatische afstelling.","CDの生基準値。80/12の尺度は未確認。目視比較のみ、判定や自動調整なし。");
    }
    const auto instructions=tb("Véhicule immobilisé, ventilation suffisante, moteur chaud au ralenti, pédale relâchée. Observer les valeurs reçues pendant cinq secondes, sans commander le moteur pas-à-pas. Interrompre si les conditions changent.","Vehicle stationary, adequate ventilation, warm engine idling, pedal released. Observe received values for five seconds without commanding the stepper. Stop if conditions change.","Fahrzeug steht, ausreichende Belüftung, warmer Motor im Leerlauf, Pedal losgelassen. Empfangene Werte fünf Sekunden ohne Schrittmotorsteuerung beobachten. Bei Änderung der Bedingungen abbrechen.","Veicolo fermo, ventilazione adeguata, motore caldo al minimo, pedale rilasciato. Osservare i valori per cinque secondi senza comandare il motorino. Interrompere se cambiano le condizioni.","Vehículo inmóvil, ventilación suficiente, motor caliente al ralentí, pedal suelto. Observar los valores durante cinco segundos sin mandar el motor paso a paso. Interrumpir si cambian las condiciones.","Veículo imobilizado, ventilação suficiente, motor quente ao ralenti, pedal solto. Observar valores durante cinco segundos sem comandar o motor passo a passo. Interromper se mudarem as condições.","Voertuig stil, voldoende ventilatie, warme motor stationair, pedaal los. Observeer ontvangen waarden vijf seconden zonder de stappenmotor aan te sturen. Stop als omstandigheden veranderen.","車両停止、十分な換気、暖機後アイドル、ペダル解放。ステッパーを指令せず5秒間受信値を観察。条件が変化したら中止。");
    if(!ready()||QMessageBox::question(parent,title,instructions,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instruction(instructions,&dialog);instruction.setWordWrap(true);layout.addWidget(&instruction);
    QLabel live(QStringLiteral("--"),&dialog);live.setWordWrap(true);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto started=now();
    LegacyIdleObservation observation;
    Range idleCoolant,pairedHotGap;
    unsigned unqualifiedWarm=0,invalidPosition=0;
    bool active=true;
    const auto abort=[&](){observation.interrupted=true;dialog.reject();};
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=started)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        const auto data=complete?&r.data:nullptr;
        auto idle=legacyIdleReading(r.evidence,data);
        const auto before=observation.receipts;
        if(idle.positionKnown&&idle.position>254){idle.positionKnown=false;}
        if(idle.hotKnown&&idle.hot>254){idle.hotKnown=false;}
        observation.add(idle,r.receivedAt);
        if(observation.interrupted){abort();return;}
        if(observation.receipts==before)return;
        const auto raw=legacyIdleReading(r.evidence,data);
        if(raw.positionKnown&&!idle.positionKnown)++invalidPosition;
        if(raw.hotKnown&&!idle.hotKnown)++invalidPosition;
        const auto temp=temperatureReading(r.evidence,data,true);
        if(temp.received&&temp.plausible&&temp.faultKnown&&!temp.storedFault)idleCoolant.add(temp.celsius,false);
        const bool warm=temp.received&&temp.plausible&&temp.faultKnown&&!temp.storedFault&&temp.celsius>=88;
        if(!warm)++unqualifiedWarm;
        if(warm&&idle.contactKnown&&idle.closed&&idle.positionKnown&&idle.hotKnown)
            pairedHotGap.add(int(idle.hot)-int(idle.position),false);
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    const auto details=[&](){
        const auto range=[](const Range &v){return v.count?QStringLiteral("%1–%2 | n=%3").arg(v.low).arg(v.high).arg(v.count):QStringLiteral("--");};
        const auto missing=tb("Absentes","Missing","Fehlend","Assenti","Ausentes","Ausentes","Ontbrekend","欠落");
        return tb("Régime moteur (tr/min)","Engine speed (rpm)","Motordrehzahl (U/min)","Regime motore (giri/min)","Régimen motor (rpm)","Regime motor (rpm)","Motortoerental (t/min)","エンジン回転数（rpm）")+QStringLiteral(": ")+range(observation.rpm)+QLatin1Char('\n')+
            tb("Position pas-à-pas reçue (80/12)","Received stepper position (80/12)","Empfangene Schrittmotorposition (80/12)","Posizione motorino ricevuta (80/12)","Posición paso a paso recibida (80/12)","Posição passo a passo recebida (80/12)","Ontvangen stappenmotorpositie (80/12)","受信ステッパー位置（80/12）")+QStringLiteral(": ")+range(observation.position)+QStringLiteral(" | ")+missing+QStringLiteral(": %1\n").arg(observation.positionMissing)+
            tb("Position à chaud reçue (80/10)","Received hot position (80/10)","Empfangene Warmposition (80/10)","Posizione a caldo ricevuta (80/10)","Posición en caliente recibida (80/10)","Posição a quente recebida (80/10)","Ontvangen warme positie (80/10)","受信暖機位置（80/10）")+QStringLiteral(": ")+range(observation.hot)+QStringLiteral(" | ")+missing+QStringLiteral(": %1\n").arg(observation.hotMissing)+
            tb("Position de base reçue (7D/0F)","Received base position (7D/0F)","Empfangene Grundposition (7D/0F)","Posizione base ricevuta (7D/0F)","Posición base recibida (7D/0F)","Posição base recebida (7D/0F)","Ontvangen basispositie (7D/0F)","受信基本位置（7D/0F）")+QStringLiteral(": ")+range(observation.base)+QStringLiteral(" | ")+missing+QStringLiteral(": %1\n").arg(observation.baseMissing)+
            tb("Contact de ralenti absent / inconnu","Idle contact missing / unknown","Leerlaufkontakt fehlend / unbekannt","Contatto minimo assente / ignoto","Contacto de ralentí ausente / desconocido","Contacto de ralenti ausente / desconhecido","Stationaircontact ontbrekend / onbekend","アイドル接点 欠落／不明")+QStringLiteral(": %1").arg(observation.contactMissing);
    };
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||t-started>15000||(observation.last&&t-observation.last>3000)){abort();return;}
        live.setText(details());
        if(observation.ready(t))dialog.accept();
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&ready()&&observation.ready(now());
    const auto verdict=accepted?tb("Mesures reçues. La position et le régime ne certifient pas le déplacement mécanique ni le réglage constructeur. Une voie absente reste non contrôlée.","Measurements received. Position and speed do not certify mechanical travel or OEM adjustment. A missing channel remains unchecked.","Messwerte empfangen. Position und Drehzahl bestätigen weder mechanischen Weg noch Herstellereinstellung. Fehlender Kanal bleibt ungeprüft.","Misure ricevute. Posizione e regime non certificano la corsa meccanica né la regolazione costruttore. Un canale assente resta non controllato.","Medidas recibidas. Posición y régimen no certifican recorrido mecánico ni ajuste del fabricante. Canal ausente sin comprobar.","Medições recebidas. Posição e regime não certificam curso mecânico nem ajuste do fabricante. Canal ausente não verificado.","Metingen ontvangen. Positie en toerental bewijzen geen mechanische slag of fabrieksafstelling. Ontbrekend kanaal blijft ongecontroleerd.","測定受信。位置と回転数は機械的ストロークやメーカー調整を保証しない。欠落項目は未確認。"):tbIncomplete();
    if(selected>=0&&selected<15){
        const auto warmLabel=tb("Conditions thermiques indicatives (88 °C supposés)","Indicative thermal conditions (88 °C assumed)","Orientierende Temperaturbedingungen (88 °C angenommen)","Condizioni termiche indicative (88 °C presunti)","Condiciones térmicas orientativas (88 °C supuestos)","Condições térmicas indicativas (88 °C presumidos)","Indicatieve temperatuurvoorwaarden (88 °C aangenomen)","参考温度条件（88 °Cと仮定）");
        referenceDetails+=QStringLiteral("\n")+warmLabel+QStringLiteral("\nECT min/max: %1 / %2 °C | n=%3/%4").arg(idleCoolant.count?QString::number(idleCoolant.low):QStringLiteral("--"),idleCoolant.count?QString::number(idleCoolant.high):QStringLiteral("--")).arg(idleCoolant.count).arg(observation.receipts);
        const bool qualified=accepted&&unqualifiedWarm==0&&observation.contactMissing==0&&observation.receipts>=3;
        if(qualified&&pairedHotGap.count==observation.receipts){
            referenceDetails+=QStringLiteral("\n80/10 − 80/12 | min/max: %1 / %2 | n=%3").arg(pairedHotGap.low).arg(pairedHotGap.high).arg(pairedHotGap.count);
        }else referenceDetails+=QStringLiteral("\n")+tbIncomplete();
        referenceDetails+=QStringLiteral("\n")+tb("Paramètre HalfAirBypass du CD : 10 (échelle non établie, aucun forçage).","CD HalfAirBypass parameter: 10 (scale not established, no override).","CD-Parameter HalfAirBypass: 10 (Skala ungeklärt, kein Override).","Parametro CD HalfAirBypass: 10 (scala non stabilita, nessuna forzatura).","Parámetro CD HalfAirBypass: 10 (escala no establecida, sin forzado).","Parâmetro CD HalfAirBypass: 10 (escala não estabelecida, sem forçamento).","CD-parameter HalfAirBypass: 10 (schaal onbevestigd, geen forcering).","CDのHalfAirBypassパラメータ：10（尺度未確定、強制作動なし）。");
        if(invalidPosition)referenceDetails+=QStringLiteral("\nIAC/HOTDBPOS FF: %1").arg(invalidPosition);
    }
    if(nominalRpm){
        referenceDetails+=QStringLiteral("\n%1 | %2: %3 rpm").arg(profile,nominalLabel).arg(nominalRpm);
        if(accepted&&observation.rpm.count>=3&&observation.contactMissing==0&&unqualifiedWarm==0){
            referenceDetails+=QStringLiteral("\nΔ RPM min/max: %1 / %2").arg(observation.rpm.low-nominalRpm).arg(observation.rpm.high-nominalRpm);
        }else referenceDetails+=QStringLiteral("\n")+tbIncomplete();
        referenceDetails+=QStringLiteral("\n")+tb("Écart indicatif : aucune tolérance constructeur établie pour ce contrôle.","Indicative deviation: no OEM tolerance established for this check.","Orientierende Abweichung: keine Herstellertoleranz für diese Prüfung belegt.","Scarto indicativo: nessuna tolleranza del costruttore stabilita per questo controllo.","Desviación orientativa: tolerancia del fabricante no establecida para esta prueba.","Desvio indicativo: tolerância do fabricante não estabelecida para este teste.","Indicatieve afwijking: geen fabriekstolerantie vastgesteld voor deze test.","参考偏差：この試験のメーカー許容差は未確定。");
    }
    const auto qualified=legacyIdleVerdict(observation,accepted,ready(),now(),
        selected>=0&&selected<15,idleCoolant,unqualifiedWarm,invalidPosition,pairedHotGap);
    const bool reception=qualified==LegacyIdleVerdict::ReceptionObserved;
    const auto conclusion=reception?
        tb("Réception complète des mesures au ralenti chaud, contact fermé. Conforme à ce contrôle de réception uniquement ; course mécanique et tolérances constructeur non validées.",
           "Complete measurements received at warm idle, contact closed. Reception check passed only; mechanical travel and OEM tolerances not validated.",
           "Vollständige Messwerte im warmen Leerlauf, Kontakt geschlossen. Nur Empfangsprüfung bestanden; mechanischer Weg und Herstellertoleranzen nicht bestätigt.",
           "Misure complete ricevute al minimo caldo, contatto chiuso. Conforme solo alla ricezione; corsa meccanica e tolleranze costruttore non validate.",
           "Medidas completas recibidas al ralentí caliente, contacto cerrado. Conforme solo a la recepción; recorrido mecánico y tolerancias del fabricante no validados.",
           "Medições completas recebidas ao ralenti quente, contacto fechado. Conforme apenas à receção; curso mecânico e tolerâncias do fabricante não validados.",
           "Volledige metingen ontvangen bij warme stationairloop, contact gesloten. Alleen ontvangstcontrole geslaagd; mechanische slag en fabriekstoleranties niet bevestigd.",
           "暖機アイドル、接点閉で全測定値を受信。受信確認のみ適合。機械的ストロークとメーカー許容差は未検証。"):
        tb("Contrôle non concluant : référence, température indicative, contact ou position reçue insuffisants, ou acquisition interrompue.",
           "Inconclusive: insufficient reference, indicative temperature, contact or received position, or acquisition interrupted.",
           "Nicht schlüssig: Referenz, Richttemperatur, Kontakt oder empfangene Position unzureichend oder Erfassung unterbrochen.",
           "Non conclusivo: riferimento, temperatura indicativa, contatto o posizione ricevuta insufficienti, oppure acquisizione interrotta.",
           "No concluyente: referencia, temperatura indicativa, contacto o posición recibida insuficientes, o adquisición interrumpida.",
           "Não conclusivo: referência, temperatura indicativa, contacto ou posição recebida insuficientes, ou aquisição interrompida.",
           "Onbeslist: referentie, indicatieve temperatuur, contact of ontvangen positie onvoldoende, of meting onderbroken.",
           "判定不能：基準、参考温度、接点または受信位置が不足、または取得中断。");
    workshopVerdict(QStringLiteral("legacy"),11,reception?WorkshopState::Conform:WorkshopState::Incomplete,
        conclusion+QStringLiteral("\n")+details()+referenceDetails);
    if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBC5201 idle/stepper observation family=%1 accepted=%2 verdict=%3 ").arg(int(family)).arg(accepted?1:0).arg(int(qualified))+details()+referenceDetails);
    if(accepted||observation.interrupted)workshopInformation(parent,title,conclusion+QStringLiteral("\n\n")+verdict+QStringLiteral("\n\n")+details()+referenceDetails);
}
template<typename Fresh>
static void runLegacyHotAdjustment(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    if(!worker||!fresh()||!worker->legacySignalReadAvailable())return;
    const auto family=worker->ecuFamily();
    const auto origin=EcuCommunicationLog::currentPath();
    const auto sameSession=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin;};
    const auto ready=[&](){return sameSession()&&worker->legacySignalReadAvailable()&&fresh();};
    const auto instruction=tb("Véhicule immobilisé, frein serré, N/P, moteur chaud au ralenti, pédale relâchée, ventilation suffisante. Lecture seule, réglage manuel ou automatique avec relecture. Aucune sauvegarde automatique. Conditions hôte : 70–110 °C, 500–1500 tr/min. Ce n'est pas la procédure constructeur complète.",
        "Vehicle stationary, parking brake, N/P, warm engine idling, pedal released, adequate ventilation. Read only, manual or automatic adjustment with readback. No automatic save. Host conditions: 70–110 °C, 500–1500 rpm. Not the complete OEM procedure.",
        "Fahrzeug steht, Feststellbremse, N/P, warmer Motor im Leerlauf, Pedal los, ausreichend belüftet. Nur lesen, manuell oder automatisch einstellen mit Rücklesung. Keine automatische Speicherung. Host-Bedingungen: 70–110 °C, 500–1500 U/min. Kein vollständiger Herstellerablauf.",
        "Veicolo fermo, freno, N/P, motore caldo al minimo, pedale rilasciato, ventilazione adeguata. Sola lettura, regolazione manuale o automatica con rilettura. Nessun salvataggio automatico. Condizioni host: 70–110 °C, 500–1500 giri/min. Non è la procedura completa del costruttore.",
        "Vehículo inmóvil, freno, N/P, motor caliente al ralentí, pedal suelto, ventilación adecuada. Solo lectura, ajuste manual o automático con relectura. Sin guardado automático. Condiciones host: 70–110 °C, 500–1500 rpm. No es el procedimiento completo del fabricante.",
        "Veículo imobilizado, travão, N/P, motor quente ao ralenti, pedal solto, ventilação adequada. Só leitura, ajuste manual ou automático com releitura. Sem gravação automática. Condições host: 70–110 °C, 500–1500 rpm. Não é o procedimento completo do fabricante.",
        "Voertuig stil, handrem, N/P, warme motor stationair, pedaal los, voldoende ventilatie. Alleen lezen, handmatige of automatische afstelling met teruglezing. Geen automatische opslag. Hostvoorwaarden: 70–110 °C, 500–1500 t/min. Geen volledige fabrieksprocedure.",
        "車両固定、駐車ブレーキ、N/P、暖機後アイドル、ペダル解放、十分な換気。読取のみ、手動または自動調整と再読取。自動保存なし。ホスト条件70–110 °C、500–1500 rpm。メーカーの完全手順ではない。");
    if(QMessageBox::question(parent,title,instruction,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
    const QStringList choices={tb("Lecture et comparaison seules","Read and compare only","Nur lesen und vergleichen","Solo lettura e confronto","Solo lectura y comparación","Apenas leitura e comparação","Alleen lezen en vergelijken","読取・比較のみ"),QStringLiteral("+ (89)"),QStringLiteral("− (8A)"),tb("Réglage automatique HOTDBPOS","Automatic HOTDBPOS adjustment","Automatische HOTDBPOS-Einstellung","Regolazione automatica HOTDBPOS","Ajuste automático HOTDBPOS","Ajuste automático HOTDBPOS","Automatische HOTDBPOS-afstelling","HOTDBPOS自動調整")};
    bool ok=false;
    const auto choice=WorkshopInputDialog::getItem(parent,title,tb("Mode de lecture ou de réglage","Reading or adjustment mode","Lese- oder Einstellmodus","Modalità lettura o regolazione","Modo de lectura o ajuste","Modo de leitura ou ajuste","Lees- of afstelmodus","読取・調整モード"),choices,0,false,&ok);
    const int index=choices.indexOf(choice);
    if(!ok||index<0||!ready())return;
    const bool readOnly=index==0;
    const bool automatic=index==3;
    if(automatic&&(QMessageBox::question(parent,title,tb("Uniquement si le retour au ralenti est insatisfaisant. Réglage dans un seul sens, relecture à chaque étape, arrêt sur incohérence. Aucune sauvegarde automatique. Confirmer ?","Only if return to idle is unsatisfactory. Adjustment in one direction, readback at each step, stop on inconsistency. No automatic save. Confirm?","Nur bei unbefriedigender Leerlaufrückkehr. Einstellung in eine Richtung, Rücklesung jedes Schritts, Stopp bei Widerspruch. Keine automatische Speicherung. Bestätigen?","Solo se il ritorno al minimo è insoddisfacente. Regolazione in una direzione, rilettura a ogni passo, arresto in caso di incoerenza. Nessun salvataggio automatico. Confermare?","Solo si el retorno al ralentí es insatisfactorio. Ajuste en una dirección, relectura en cada paso, parada ante incoherencia. Sin guardado automático. ¿Confirmar?","Apenas se o retorno ao ralenti for insatisfatório. Ajuste numa direção, releitura a cada passo, paragem perante incoerência. Sem gravação automática. Confirmar?","Alleen als terugkeer naar stationair onvoldoende is. Afstelling in één richting, elke stap teruglezen, stoppen bij inconsistentie. Geen automatische opslag. Bevestigen?","アイドル復帰が不良な場合のみ。一方向に調整、各段階で再読取、不整合時は停止。自動保存なし。確認しますか？"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready()))return;
    const int output=readOnly?16:automatic?17:5+index;
    QDialog pending(parent);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel label(readOnly?tb("Lecture et comparaison…","Read and compare…","Lesen und vergleichen…","Lettura e confronto…","Lectura y comparación…","Leitura e comparação…","Lezen en vergelijken…","読取・比較中…"):tb("Lecture, réglage, relecture…","Read, adjust, read back…","Lesen, einstellen, rücklesen…","Lettura, regolazione, rilettura…","Lectura, ajuste, relectura…","Leitura, ajuste, releitura…","Lezen, afstellen, teruglezen…","読取・調整・再読取…"),&pending);layout.addWidget(&label);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    quint64 token=0;QVariantMap report;bool received=false;
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){if(token)worker->cancelLegacySignalRead(token);buttons.setEnabled(false);});
    QObject::connect(worker,&MEMSInterface::legacyOutputTestFinished,&pending,[&](quint64 t,const QString &path,QVariantMap result){
        if(!token||t!=token||path!=origin||result.value("output").toInt()!=output)return;
        received=true;report=result;pending.accept();
    },Qt::QueuedConnection);
    token=worker->requestLegacyOutputTest(output,origin);
    if(!token){workshopInformation(parent,title,tbIncomplete());return;}
    QTimer deadline;deadline.setSingleShot(true);
    QObject::connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(20000);pending.exec();deadline.stop();
    if(!received)worker->cancelLegacySignalRead(token);
    const auto value=[&](const char *key){const auto k=QString::fromLatin1(key);return report.contains(k)?QString::number(report.value(k).toInt()):QStringLiteral("--");};
    const auto relationText=[&](const char *key){
        using R=Mems222::LegacyHotRelation;
        const auto relation=static_cast<R>(report.value(QString::fromLatin1(key),int(R::Unavailable)).toInt());
        if(relation==R::Lower)return tb("Position à chaud inférieure","Hot position lower","Warmposition niedriger","Posizione a caldo inferiore","Posición caliente inferior","Posição a quente inferior","Warme positie lager","暖機位置が低い");
        if(relation==R::Higher)return tb("Position à chaud supérieure","Hot position higher","Warmposition höher","Posizione a caldo superiore","Posición caliente superior","Posição a quente superior","Warme positie hoger","暖機位置が高い");
        if(relation==R::WithinThree)return tb("Écart de trois pas ou moins","Difference of three steps or less","Abstand höchstens drei Schritte","Differenza di tre passi o meno","Diferencia de tres pasos o menos","Diferença de três passos ou menos","Verschil maximaal drie stappen","差3ステップ以内");
        return tb("Comparaison indisponible","Comparison unavailable","Vergleich nicht verfügbar","Confronto non disponibile","Comparación no disponible","Comparação indisponível","Vergelijking niet beschikbaar","比較不可");
    };
    QString details=choice+QStringLiteral("\n80/10 HOTDBPOS: %1 | 80/12 IAC: %2 | Δ=%3\n").arg(value("before"),value("before_position"),value("before_gap"))+relationText("before_relation");
    if(!readOnly){
        details+=QStringLiteral("\n80/10 HOTDBPOS: %1 → %2 | Δ=%3\n80/12 IAC: %4 → %5 | HOTDBPOS−IAC=%6\n").arg(value("before"),value("after"),value("delta"),value("before_position"),value("after_position"),value("after_gap"))+relationText("after_relation");
        details+=QStringLiteral("\nΔ IAC: %1 | |Δ₀|−|Δ₁|: %2").arg(value("stepper_delta"),value("gap_reduction"));
        details+=QStringLiteral("\n")+tb("Réponse brute ECU","Raw ECU reply","ECU-Rohantwort","Risposta grezza ECU","Respuesta bruta ECU","Resposta bruta ECU","Ruw ECU-antwoord","ECU生応答")+QStringLiteral(": ")+value("reply");
        details+=QStringLiteral("\n")+tb("Écart numérique réponse brute − IAC relu (unité non établie)","Numeric raw reply − reread IAC (unit not established)","Numerische Rohantwort − erneut gelesene IAC (Einheit ungeklärt)","Differenza numerica risposta grezza − IAC riletto (unità non stabilita)","Diferencia numérica respuesta bruta − IAC releído (unidad no establecida)","Diferença numérica resposta bruta − IAC relido (unidade não estabelecida)","Numeriek verschil ruw antwoord − herlezen IAC (eenheid onbekend)","生応答−再読取IACの数値差（単位未確定）")+QStringLiteral(": ")+(received&&!report.value("interrupted").toBool()&&sameSession()?value("reply_stepper_gap"):QStringLiteral("--"));
    }
    details+=QStringLiteral("\nRPM: %1 | °C: %2").arg(value("before_rpm"),value("before_coolant_c"));
    if(!readOnly)details+=QStringLiteral(" | RPM → %1").arg(value("after_rpm"));
    const auto uncertain=tb("Ne pas répéter ni sauvegarder sans vérifier le réglage.","Do not repeat or save without checking the adjustment.","Nicht wiederholen oder speichern, ohne die Einstellung zu prüfen.","Non ripetere o salvare senza verificare la regolazione.","No repetir ni guardar sin verificar el ajuste.","Não repetir nem guardar sem verificar o ajuste.","Niet herhalen of opslaan zonder afstelling te controleren.","調整を確認せず再送・保存しない。");
    const bool complete=received&&report.value("received").toBool()&&report.value("readback").toBool()&&!report.value("interrupted").toBool()&&report.value("conditions_after").toBool()&&report.contains("delta")&&sameSession();
    QString result=tbIncomplete();
    if(readOnly&&received&&report.value("readback").toBool()&&!report.value("interrupted").toBool()&&sameSession()){
        result=tb("Lecture seule effectuée ; aucune commande de réglage envoyée.","Read-only completed; no adjustment command sent.","Nur gelesen; kein Einstellbefehl gesendet.","Lettura completata; nessun comando di regolazione inviato.","Lectura realizada; no se envió orden de ajuste.","Leitura efetuada; nenhum comando de ajuste enviado.","Alleen gelezen; geen afstelcommando verzonden.","読取完了。調整指令なし。");
        if(!report.value("conditions_before").toBool())result+=QStringLiteral("\n")+tb("Conditions de réglage non réunies.","Adjustment conditions not met.","Einstellbedingungen nicht erfüllt.","Condizioni di regolazione non soddisfatte.","Condiciones de ajuste no cumplidas.","Condições de ajuste não cumpridas.","Afstelvoorwaarden niet vervuld.","調整条件未成立。");
    }else if(automatic){
        if(received&&!report.value("interrupted").toBool()&&sameSession()){
            if(report.value("auto_reached").toBool())
                result=tb("Cible initiale atteinte à trois pas près, relecture confirmée.","Initial target reached within three steps, readback confirmed.","Anfangsziel bis auf drei Schritte erreicht, Rücklesung bestätigt.","Bersaglio iniziale raggiunto entro tre passi, rilettura confermata.","Objetivo inicial alcanzado con margen de tres pasos, relectura confirmada.","Alvo inicial atingido dentro de três passos, releitura confirmada.","Begindoel binnen drie stappen bereikt, teruglezing bevestigd.","初期目標との差3ステップ以内、再読取確認済み。");
            else if(report.value("auto_already").toBool())
                result=tb("Aucune commande de réglage nécessaire selon les critères retenus.","No adjustment command required under the selected criteria.","Nach den gewählten Kriterien kein Einstellbefehl erforderlich.","Nessun comando di regolazione necessario secondo i criteri adottati.","No se requiere orden de ajuste según los criterios adoptados.","Nenhum comando de ajuste necessário segundo os critérios adotados.","Geen afstelopdracht nodig volgens de gekozen criteria.","採用基準では調整指令不要。");
        }
        details+=QStringLiteral("\n")+tb("Cible initiale / nombre de commandes","Initial target / command count","Anfangsziel / Befehlsanzahl","Bersaglio iniziale / numero comandi","Objetivo inicial / número de órdenes","Alvo inicial / número de comandos","Begindoel / aantal opdrachten","初期目標／指令回数")+QStringLiteral(": %1 / %2").arg(value("auto_target"),value("auto_count"));
    }else if(complete){
        result=report.value("delta").toInt()!=0?
            tb("Variation de la position à chaud reçue après commande.","Change in received hot position after command.","Änderung der empfangenen Warmposition nach Befehl.","Variazione della posizione a caldo ricevuta dopo comando.","Variación de posición en caliente recibida tras orden.","Variação da posição a quente recebida após comando.","Verandering in ontvangen warme positie na commando.","指令後の受信暖機位置の変化あり。"):
            tb("Aucune variation reçue.","No change received.","Keine Änderung empfangen.","Nessuna variazione ricevuta.","Sin variación recibida.","Sem variação recebida.","Geen verandering ontvangen.","受信値変化なし。");
    }
    if(automatic)result+=QStringLiteral("\n")+tb("Adaptation du cycle TestBook avec limites hôte ; aucune sauvegarde automatique.","Adapted TestBook cycle with host limits; no automatic save.","Angepasster TestBook-Zyklus mit Host-Grenzen; keine automatische Speicherung.","Ciclo TestBook adattato con limiti host; nessun salvataggio automatico.","Ciclo TestBook adaptado con límites host; sin guardado automático.","Ciclo TestBook adaptado com limites host; sem gravação automática.","Aangepaste TestBook-cyclus met hostlimieten; geen automatische opslag.","ホスト制限付きTestBook手順の適用。自動保存なし。");
    else result+=QStringLiteral("\n")+tb("Comparaison indicative des deux positions, sans réglage automatique ni certification du cycle TestBook.","Indicative comparison of the two positions, without automatic adjustment or certification of the TestBook cycle.","Orientierender Vergleich beider Positionen, keine automatische Einstellung oder Bestätigung des TestBook-Zyklus.","Confronto indicativo delle due posizioni, senza regolazione automatica né certificazione del ciclo TestBook.","Comparación orientativa de ambas posiciones, sin ajuste automático ni certificación del ciclo TestBook.","Comparação indicativa das duas posições, sem ajuste automático nem certificação do ciclo TestBook.","Indicatieve vergelijking van beide posities, zonder automatische afstelling of certificering van de TestBook-cyclus.","両位置の参考比較。自動調整・TestBookサイクル保証なし。");
    result+=QStringLiteral("\n")+uncertain+QStringLiteral("\n\n")+details;
    const bool targetConfirmed=automatic&&received&&!report.value("interrupted").toBool()&&sameSession()&&
        (report.value("auto_reached").toBool()||report.value("auto_already").toBool());
    workshopVerdict(QStringLiteral("legacy"),16,targetConfirmed?WorkshopState::Conform:WorkshopState::Incomplete,result);
    if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBC5921 host adjustment ")+result);
    workshopInformation(parent,title,result);
}
template<typename Fresh>
static void runLegacyOutput(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh,bool currentTest,bool lampTest=false,bool actuatorTest=false)
{
    if(!worker||!fresh()||!worker->legacySignalReadAvailable())return;
    const auto family=worker->ecuFamily();
    const auto origin=EcuCommunicationLog::currentPath();
    const auto sameSession=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin;};
    const auto ready=[&](){return sameSession()&&fresh();};
    const QStringList labels={
        tb("Ventilateur 1","Fan 1","Lüfter 1","Ventola 1","Ventilador 1","Ventilador 1","Ventilator 1","ファン1"),
        tb("Ventilateur 2","Fan 2","Lüfter 2","Ventola 2","Ventilador 2","Ventilador 2","Ventilator 2","ファン2"),
        tb("Chauffage lambda","Oxygen sensor heater","Lambdasondenheizung","Riscaldatore lambda","Calefactor lambda","Aquecimento lambda","Lambdaverwarming","O2ヒーター"),
        tb("Purge canister","Canister purge","Tankentlüftung","Spurgo canister","Purga canister","Purga canister","Tankontluchting","キャニスターパージ"),
        tb("Relais climatisation","A/C relay","Klimarelais","Relè climatizzatore","Relé climatización","Relé climatização","Aircorelais","A/Cリレー"),
        tb("Relais PTC","PTC relay","PTC-Relais","Relè PTC","Relé PTC","Relé PTC","PTC-relais","PTCリレー"),
        tb("Électrovanne wastegate","Wastegate solenoid","Wastegate-Magnetventil","Elettrovalvola wastegate","Electroválvula wastegate","Eletroválvula wastegate","Wastegate-magneetklep","ウェイストゲートソレノイド"),
        tb("Pompe à carburant","Fuel pump","Kraftstoffpumpe","Pompa carburante","Bomba de combustible","Bomba de combustível","Brandstofpomp","燃料ポンプ"),
        tb("Deux ventilateurs en parallèle — mesures relevées","Two fans in parallel — recorded readings","Zwei Lüfter parallel — Messwerte","Due ventole in parallelo — misure registrate","Dos ventiladores en paralelo — mediciones registradas","Dois ventiladores em paralelo — medições registadas","Twee ventilatoren parallel — meetwaarden","ファン2基並列 — 記録済み測定値")};
    const int currentOutputs[]={2,3,4,5,12,13,14,15};
    bool ok=false;
    int output=1;
    bool standardBatteryReference=false,seriesFans=false,parallelFans=false,xdevReference=false;
    QString name=tb("Injecteurs — commande collective F7","Injectors — collective F7 command","Injektoren — Sammelbefehl F7","Iniettori — comando collettivo F7","Inyectores — orden colectiva F7","Injetores — comando coletivo F7","Injectoren — gezamenlijk commando F7","インジェクター一括指令F7");
    if(currentTest){
        name=WorkshopInputDialog::getItem(parent,title,tb("Sortie réellement présente","Output actually fitted","Vorhandener Ausgang","Uscita presente","Salida presente","Saída presente","Aanwezige uitgang","実装出力"),labels,0,false,&ok);
        if(!ok||labels.indexOf(name)<0||!ready())return;
        if(labels.indexOf(name)==8){
            if(QMessageBox::question(parent,title,tb("Montage parallèle et référence CHECKENGINETYPE standard (hors XDEV) confirmés. Utiliser uniquement des mesures déjà relevées selon la procédure adaptée au véhicule : pince CC mise à zéro sur le câble négatif batterie, flèche vers la borne, autres consommateurs coupés, courant stabilisé avant et pendant le fonctionnement confirmé des deux ventilateurs. Retour physique à l'arrêt vérifié. Aucune commande ECU n'est envoyée par cet assistant. Confirmer les conditions ?","Parallel circuit and standard CHECKENGINETYPE reference (not XDEV) confirmed. Use only readings already recorded using the vehicle-specific procedure: zeroed DC clamp on the negative battery lead, arrow toward terminal, other loads off, stable current before and during confirmed operation of both fans. Physical stop verified. This assistant sends no ECU command. Confirm conditions?","Parallelschaltung und Standardreferenz CHECKENGINETYPE (nicht XDEV) bestätigt. Nur bereits nach fahrzeugspezifischem Verfahren erfasste Messwerte verwenden: genullte DC-Zange am Batterie-Minusleiter, Pfeil zur Klemme, andere Verbraucher aus, stabiler Strom vor und bei bestätigtem Betrieb beider Lüfter. Physischer Stillstand geprüft. Dieser Assistent sendet keinen ECU-Befehl. Bedingungen bestätigen?","Montaggio parallelo e riferimento CHECKENGINETYPE standard (non XDEV) confermati. Usare solo misure già registrate secondo la procedura del veicolo: pinza CC azzerata sul cavo negativo batteria, freccia verso morsetto, altre utenze spente, corrente stabile prima e durante il funzionamento confermato di entrambe le ventole. Arresto fisico verificato. Nessun comando ECU inviato. Confermare le condizioni?","Montaje paralelo y referencia CHECKENGINETYPE estándar (no XDEV) confirmados. Usar solo mediciones ya registradas según el procedimiento del vehículo: pinza CC a cero en el cable negativo de batería, flecha hacia borne, otras cargas apagadas, corriente estable antes y durante el funcionamiento confirmado de ambos ventiladores. Parada física verificada. Este asistente no envía órdenes ECU. ¿Confirmar condiciones?","Montagem paralela e referência CHECKENGINETYPE padrão (não XDEV) confirmadas. Usar apenas medições já registadas segundo o procedimento do veículo: pinça CC a zero no cabo negativo da bateria, seta para o borne, restantes consumidores desligados, corrente estável antes e durante funcionamento confirmado das duas ventoinhas. Paragem física verificada. Este assistente não envia comandos ECU. Confirmar condições?","Parallelle schakeling en standaardreferentie CHECKENGINETYPE (niet XDEV) bevestigd. Gebruik alleen eerder volgens de voertuigprocedure geregistreerde waarden: genulde DC-tang om de negatieve accukabel, pijl naar de pool, overige verbruikers uit, stabiele stroom vóór en tijdens bevestigde werking van beide ventilatoren. Fysieke stilstand gecontroleerd. Deze assistent stuurt geen ECU-opdracht. Voorwaarden bevestigen?","並列構成と標準CHECKENGINETYPE基準（XDEV以外）を確認。車両別手順で既に記録した測定値のみ使用：ゼロ調整済みDCクランプを負極ケーブルに装着、矢印は端子向き、他の負荷OFF、両ファンの作動確認前と作動中の安定電流。停止を実際に確認。この機能はECU指令を送信しない。条件を確認しますか？"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
            const double before=WorkshopInputDialog::getDouble(parent,title,tb("Courant stabilisé relevé avant (A)","Recorded stable current before (A)","Erfasster stabiler Strom vorher (A)","Corrente stabile registrata prima (A)","Corriente estable registrada antes (A)","Corrente estável registada antes (A)","Geregistreerde stabiele stroom vooraf (A)","作動前の記録済み安定電流 (A)"),0,-500,500,3,&ok);
            if(!ok||!ready())return;
            const double active=WorkshopInputDialog::getDouble(parent,title,tb("Courant stabilisé relevé pendant le fonctionnement des deux ventilateurs (A)","Recorded stable current with both fans operating (A)","Erfasster stabiler Strom bei Betrieb beider Lüfter (A)","Corrente stabile registrata con entrambe le ventole in funzione (A)","Corriente estable registrada con ambos ventiladores en marcha (A)","Corrente estável registada com ambas as ventoinhas em funcionamento (A)","Geregistreerde stabiele stroom met beide ventilatoren in werking (A)","両ファン作動中の記録済み安定電流 (A)"),before,-500,500,3,&ok);
            if(!ok||!ready())return;
            const auto range=Mems222::legacyParallelFanCurrentRange(true);
            const auto comparison=Mems222::legacyCurrentComparisonForRange(range,int(qRound64(before*1000.0)),int(qRound64(active*1000.0)));
            using C=Mems222::LegacyCurrentComparison;
            const QString comparisonText=comparison==C::Below?
                tb("Sous la plage","Below range","Unterhalb des Bereichs","Sotto intervallo","Por debajo del intervalo","Abaixo do intervalo","Onder bereik","範囲未満"):
                comparison==C::Above?tb("Au-dessus de la plage","Above range","Oberhalb des Bereichs","Sopra intervallo","Por encima del intervalo","Acima do intervalo","Boven bereik","範囲超過"):
                comparison==C::Within?tb("Dans la plage","Within range","Im Bereich","Nell'intervallo","Dentro del intervalo","Dentro do intervalo","Binnen bereik","範囲内"):
                tb("Comparaison indisponible : vérifier sens et stabilité du courant.","Comparison unavailable: check current direction and stability.","Vergleich nicht möglich: Stromrichtung und Stabilität prüfen.","Confronto non disponibile: verificare verso e stabilità della corrente.","Comparación no disponible: comprobar sentido y estabilidad de corriente.","Comparação indisponível: verificar sentido e estabilidade da corrente.","Vergelijking niet beschikbaar: controleer stroomrichting en stabiliteit.","比較不可：電流方向と安定性を確認。");
            QString result=QStringLiteral("I0=%1 A | I1=%2 A | ΔI=%3 A").arg(before,0,'f',3).arg(active,0,'f',3).arg(active-before,0,'f',3);
            result+=QStringLiteral("\nCHECKENGINETYPE: %1–%2 A\n").arg(range.low/1000.0).arg(range.high/1000.0)+comparisonText+QStringLiteral("\n")+tb("Comparaison indicative des mesures saisies ; aucune commande ECU envoyée, aucun verdict électrique automatique.","Indicative comparison of entered readings; no ECU command sent, no automatic electrical verdict.","Orientierender Vergleich eingegebener Messwerte; kein ECU-Befehl, kein automatisches elektrisches Urteil.","Confronto indicativo delle misure inserite; nessun comando ECU, nessun verdetto elettrico automatico.","Comparación orientativa de las mediciones introducidas; sin orden ECU ni diagnóstico eléctrico automático.","Comparação indicativa das medições introduzidas; sem comando ECU nem diagnóstico elétrico automático.","Indicatieve vergelijking van ingevoerde waarden; geen ECU-opdracht of automatisch elektrisch oordeel.","入力測定値の参考比較。ECU指令送信なし、電気的自動判定なし。");
            if(!sameSession())return;
            workshopVerdict(QStringLiteral("legacy"),15,comparison==C::Within?WorkshopState::Conform:
                (comparison==C::Below||comparison==C::Above)?WorkshopState::Fault:WorkshopState::Incomplete,result);
            EcuCommunicationLog::note(QStringLiteral("DDBC6901 parallel fans manual readings; no ECU command | ")+result);
            workshopInformation(parent,title,name+QStringLiteral("\n")+result);
            return;
        }
        output=currentOutputs[labels.indexOf(name)];
        QStringList modes={
            tb("Mesure libre / montage inconnu","Free measurement / unknown installation","Freie Messung / unbekannter Aufbau","Misura libera / impianto ignoto","Medición libre / montaje desconocido","Medição livre / montagem desconhecida","Vrije meting / onbekende montage","自由測定／構成不明"),
            tb("Référence standard — ventilateur indépendant ou autre sortie équipée","Standard reference — independent fan or other fitted output","Standardreferenz — unabhängiger Lüfter oder anderer vorhandener Ausgang","Riferimento standard — ventola indipendente o altra uscita presente","Referencia estándar — ventilador independiente u otra salida instalada","Referência padrão — ventilador independente ou outra saída presente","Standaardreferentie — onafhankelijke ventilator of andere aanwezige uitgang","標準基準 — 独立ファンまたは他の実装出力")};
        if(output==2)modes.append(tb("Référence TestBook standard — deux ventilateurs en série (DDBC5601)","Standard TestBook reference — two fans in series (DDBC5601)","Standard-TestBook-Referenz — zwei Lüfter in Reihe (DDBC5601)","Riferimento TestBook standard — due ventole in serie (DDBC5601)","Referencia TestBook estándar — dos ventiladores en serie (DDBC5601)","Referência TestBook padrão — dois ventiladores em série (DDBC5601)","Standaard TestBook-referentie — twee ventilatoren in serie (DDBC5601)","標準TestBook基準 — ファン2基直列 (DDBC5601)"));
        const auto parallelLabel=tb("Référence TestBook standard — deux ventilateurs en parallèle (DDBC5601)","Standard TestBook reference — two fans in parallel (DDBC5601)","Standard-TestBook-Referenz — zwei Lüfter parallel (DDBC5601)","Riferimento TestBook standard — due ventole in parallelo (DDBC5601)","Referencia TestBook estándar — dos ventiladores en paralelo (DDBC5601)","Referência TestBook padrão — duas ventoinhas em paralelo (DDBC5601)","Standaard TestBook-referentie — twee ventilatoren parallel (DDBC5601)","標準TestBook基準 — ファン2基並列 (DDBC5601)");
        if(output==3)modes.append(parallelLabel);
        const auto xdevLabel=tb("Référence XDEV — sortie indépendante équipée","XDEV reference — fitted independent output","XDEV-Referenz — vorhandener Einzelkreis","Riferimento XDEV — uscita indipendente presente","Referencia XDEV — salida independiente instalada","Referência XDEV — saída independente presente","XDEV-referentie — aanwezige onafhankelijke uitgang","XDEV基準 — 実装済み独立出力");
        modes.append(xdevLabel);
        const auto mode=WorkshopInputDialog::getItem(parent,title,tb("Confirmer la référence réellement applicable et le montage exact : standard CHECKENGINETYPE ou table XDEV. Série uniquement pour la référence standard documentée.","Confirm the applicable reference and exact installation: standard CHECKENGINETYPE or XDEV table. Series only for the documented standard reference.","Anwendbare Referenz und exakten Aufbau bestätigen: Standard CHECKENGINETYPE oder XDEV-Tabelle. Reihe nur für dokumentierte Standardreferenz.","Confermare riferimento applicabile e impianto esatto: standard CHECKENGINETYPE o tabella XDEV. Serie solo per il riferimento standard documentato.","Confirmar referencia aplicable y montaje exacto: estándar CHECKENGINETYPE o tabla XDEV. Serie solo para referencia estándar documentada.","Confirmar referência aplicável e montagem exata: padrão CHECKENGINETYPE ou tabela XDEV. Série apenas para referência padrão documentada.","Bevestig toepasselijke referentie en exacte montage: standaard CHECKENGINETYPE of XDEV-tabel. Serie alleen voor gedocumenteerde standaardreferentie.","適用基準と正確な構成を確認：標準CHECKENGINETYPEまたはXDEV表。直列は文書化済み標準基準のみ。"),modes,0,false,&ok);
        if(!ok||!modes.contains(mode)||!ready())return;
        xdevReference=mode==xdevLabel;
        standardBatteryReference=mode!=modes.at(0)&&!xdevReference;
        seriesFans=standardBatteryReference&&output==2&&mode==modes.at(2);
        parallelFans=standardBatteryReference&&output==3&&mode==parallelLabel;
    }else if(actuatorTest){
        // DDBC4601 is the original actuator-test entry. Reuse qualified
        // legacy commands only; no claim to duplicate the SML branch order.
        QStringList fitted=labels;fitted.removeLast();
        name=WorkshopInputDialog::getItem(parent,title,tb("Actionneur réellement équipé","Actuator actually fitted","Vorhandenes Stellglied","Attuatore presente","Actuador instalado","Atuador equipado","Aanwezige actuator","実装アクチュエータ"),fitted,0,false,&ok);
        const int index=fitted.indexOf(name);
        if(!ok||index<0||index>=8||!ready())return;
        output=currentOutputs[index];
    }else if(lampTest){
        const QStringList lamps={
            tb("Témoin moteur (MIL)","Engine warning lamp (MIL)","Motorkontrollleuchte (MIL)","Spia motore (MIL)","Testigo motor (MIL)","Luz do motor (MIL)","Motorstoringslamp (MIL)","エンジン警告灯（MIL）"),
            tb("Témoin température extérieure","Ambient temperature warning lamp","Außentemperatur-Warnleuchte","Spia temperatura esterna","Testigo temperatura exterior","Luz de temperatura exterior","Buitentemperatuurwaarschuwing","外気温警告灯")};
        name=WorkshopInputDialog::getItem(parent,title,tb("Témoin réellement équipé à observer","Fitted warning lamp to observe","Vorhandene Warnleuchte beobachten","Spia presente da osservare","Testigo instalado a observar","Luz instalada a observar","Aanwezige lamp observeren","実装警告灯を観察"),lamps,0,false,&ok);
        if(!ok||!lamps.contains(name)||!ready())return;
        output=11;
    }else{
        const QStringList injectors={name,
            tb("MPI — tous les injecteurs (EF)","MPI — all injectors (EF)","MPI — alle Injektoren (EF)","MPI — tutti gli iniettori (EF)","MPI — todos los inyectores (EF)","MPI — todos os injetores (EF)","MPI — alle injectoren (EF)","MPI — 全インジェクター (EF)"),
            tb("GMPI — groupe 1 : cylindres 1 et 4 (DA)","GMPI — bank 1: cylinders 1 and 4 (DA)","GMPI — Gruppe 1: Zylinder 1 und 4 (DA)","GMPI — gruppo 1: cilindri 1 e 4 (DA)","GMPI — grupo 1: cilindros 1 y 4 (DA)","GMPI — grupo 1: cilindros 1 e 4 (DA)","GMPI — groep 1: cilinders 1 en 4 (DA)","GMPI — グループ1：1・4気筒 (DA)"),
            tb("GMPI — groupe 2 : cylindres 2 et 3 (DB)","GMPI — bank 2: cylinders 2 and 3 (DB)","GMPI — Gruppe 2: Zylinder 2 und 3 (DB)","GMPI — gruppo 2: cilindri 2 e 3 (DB)","GMPI — grupo 2: cilindros 2 y 3 (DB)","GMPI — grupo 2: cilindros 2 e 3 (DB)","GMPI — groep 2: cilinders 2 en 3 (DB)","GMPI — グループ2：2・3気筒 (DB)")};
        name=WorkshopInputDialog::getItem(parent,title,tb("Choisir le montage d'injection réellement présent","Select actual injection layout","Tatsächliche Einspritzanordnung wählen","Selezionare impianto iniezione effettivo","Elegir montaje de inyección real","Escolher montagem de injeção real","Werkelijke injectieopstelling kiezen","実際の噴射構成を選択"),injectors,0,false,&ok);
        const int index=injectors.indexOf(name);
        if(!ok||index<0||!ready())return;
        output=index==0?1:7+index;
    }
    const auto precaution=tb("Moteur arrêté, véhicule immobilisé ou banc sécurisé, charge et câblage vérifiés, protection et coupure électrique indépendantes. Éloigner les pièces mobiles. Pour les injecteurs : alimentation carburant isolée et absence de carburant sous pression. Pour la mesure : pince CC externe sur un seul conducteur, enregistrer pendant l'impulsion. Ne pas modifier le câblage sous tension.",
        "Engine stopped, vehicle secured or safe bench, verified load and wiring, independent electrical protection and cutoff. Keep clear of moving parts. Injectors: isolate fuel supply and remove fuel pressure. Measurement: external DC clamp on one conductor, record during pulse. Do not change live wiring.",
        "Motor aus, Fahrzeug oder Prüfstand sichern, Last und Verkabelung prüfen, unabhängiger Schutz und Abschaltung. Abstand zu beweglichen Teilen. Injektoren: Kraftstoffzufuhr isoliert und drucklos. Messung: externe DC-Zange an einem Leiter, während Impuls aufzeichnen. Keine Arbeiten unter Spannung.",
        "Motore spento, veicolo o banco sicuro, carico e cablaggio verificati, protezione e sezionamento indipendenti. Lontano da parti mobili. Iniettori: alimentazione carburante isolata e senza pressione. Misura: pinza CC esterna su un conduttore, registrare durante impulso. Non modificare cavi sotto tensione.",
        "Motor parado, vehículo o banco seguro, carga y cableado verificados, protección y corte independientes. Alejarse de piezas móviles. Inyectores: combustible aislado y sin presión. Medición: pinza CC externa en un conductor, registrar durante el impulso. No modificar cableado energizado.",
        "Motor parado, veículo ou bancada seguros, carga e cablagem verificadas, proteção e corte independentes. Afastar peças móveis. Injetores: combustível isolado e sem pressão. Medição: pinça CC externa num condutor, registar durante o impulso. Não alterar cablagem sob tensão.",
        "Motor uit, voertuig of testbank veilig, belasting en bedrading gecontroleerd, onafhankelijke beveiliging en uitschakeling. Blijf weg van bewegende delen. Injectoren: brandstof geïsoleerd en drukloos. Meting: externe DC-tang om één geleider, registreer tijdens puls. Geen bedrading onder spanning wijzigen.",
        "エンジン停止、車両または試験台を固定、負荷・配線確認、独立保護・遮断。可動部から離れる。インジェクター：燃料供給遮断・残圧なし。測定：外部DCクランプを単一導線に装着しパルス中記録。通電中の配線変更禁止。");
    if(QMessageBox::question(parent,title,precaution,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
    double baseline=0;
    if(currentTest||actuatorTest){
        if(output==15&&(
            QMessageBox::question(parent,title,tb("Circuit carburant fermé et étanche, aucun raccord ouvert, ventilation et absence de source d'ignition confirmées. Confirmer avant activation de la pompe.","Fuel system closed and leak-free, no open fittings, ventilation and no ignition sources confirmed. Confirm before pump activation.","Kraftstoffsystem geschlossen und dicht, keine offenen Anschlüsse, Lüftung und keine Zündquellen bestätigt. Vor Pumpenaktivierung bestätigen.","Circuito carburante chiuso e a tenuta, nessun raccordo aperto, ventilazione e assenza di fonti di accensione confermate. Confermare prima di attivare la pompa.","Circuito de combustible cerrado y estanco, sin conexiones abiertas, ventilación y ausencia de fuentes de ignición confirmadas. Confirmar antes de activar la bomba.","Circuito de combustível fechado e estanque, sem ligações abertas, ventilação e ausência de fontes de ignição confirmadas. Confirmar antes de ativar a bomba.","Brandstofsysteem gesloten en lekvrij, geen open aansluitingen, ventilatie en geen ontstekingsbronnen bevestigd. Bevestig vóór pompactivering.","燃料系密閉・漏れなし、開放接続なし、換気・着火源なしを確認。ポンプ作動前に確認。"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready()))return;
        if(currentTest&&(standardBatteryReference||xdevReference)&&(
            QMessageBox::question(parent,title,tb("Pince CC mise à zéro sur le câble négatif batterie, flèche vers la borne, consommateurs coupés. Montage sélectionné confirmé, courant stabilisé enregistré pendant l'impulsion. Conditions réunies ?","DC clamp zeroed on negative battery lead, arrow toward terminal, other loads off. Selected installation confirmed, stable current recorded during pulse. Conditions met?","DC-Zange genullt an Batterie-Minusleitung, Pfeil zur Klemme, Verbraucher aus. Gewählter Aufbau bestätigt, stabilen Strom im Impuls aufzeichnen. Bedingungen erfüllt?","Pinza CC azzerata sul cavo negativo batteria, freccia verso morsetto, utenze spente. Impianto selezionato confermato, registrare corrente stabile durante impulso. Condizioni soddisfatte?","Pinza CC a cero en cable negativo de batería, flecha hacia borne, consumidores apagados. Montaje seleccionado confirmado, registrar corriente estable durante impulso. ¿Condiciones cumplidas?","Pinça CC a zero no cabo negativo da bateria, seta para o borne, consumidores desligados. Montagem selecionada confirmada, registar corrente estável durante impulso. Condições cumpridas?","DC-tang genuld om negatieve accukabel, pijl naar pool, verbruikers uit. Gekozen montage bevestigd, stabiele stroom tijdens puls registreren. Voorwaarden vervuld?","DCクランプをゼロ調整して負極ケーブルに装着、矢印は端子向き、他の負荷OFF。選択構成を確認しパルス中の安定電流を記録。条件を満たす？"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready()))return;
        if(currentTest){
        baseline=WorkshopInputDialog::getDouble(parent,title,tb("Courant réellement mesuré avant (A)","Measured current before (A)","Gemessener Strom vorher (A)","Corrente misurata prima (A)","Corriente medida antes (A)","Corrente medida antes (A)","Gemeten stroom vooraf (A)","作動前実測電流 (A)"),0,-500,500,3,&ok);
        if(!ok||!ready())return;
        }
    }
    QDialog pending(parent);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel label(name+QStringLiteral(" — ")+tb("Test en cours","Test running","Test läuft","Test in corso","Prueba en curso","Teste em curso","Test loopt","テスト中"),&pending);label.setWordWrap(true);layout.addWidget(&label);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    quint64 token=0;QVariantMap report;bool received=false;
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){if(token)worker->cancelLegacySignalRead(token);buttons.setEnabled(false);});
    QObject::connect(worker,&MEMSInterface::legacyOutputTestFinished,&pending,[&](quint64 t,const QString &path,QVariantMap result){
        if(!token||t!=token||path!=origin||result.value("output").toInt()!=output)return;
        received=true;report=result;pending.accept();
    },Qt::QueuedConnection);
    token=worker->requestLegacyOutputTest(output,origin);
    if(!token){workshopInformation(parent,title,tbIncomplete());return;}
    QTimer deadline;deadline.setSingleShot(true);
    QObject::connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(20000);pending.exec();deadline.stop();
    if(!received)worker->cancelLegacySignalRead(token);
    const auto safe=tb("Vérifier physiquement la sortie et la sécuriser avant de reprendre.","Physically verify and secure output before resuming.","Ausgang vor Wiederaufnahme physisch prüfen und sichern.","Verificare fisicamente e mettere in sicurezza l'uscita.","Verificar físicamente y asegurar la salida antes de continuar.","Verificar fisicamente e proteger a saída antes de retomar.","Uitgang fysiek controleren en beveiligen voor hervatten.","再開前に出力を実際に確認し安全を確保。");
    if(!received||!report.value("received").toBool()||!report.value("response_accepted").toBool()||!report.value("off_received").toBool()||!report.value("released").toBool()||report.value("interrupted").toBool()||!sameSession()){
        workshopWarning(parent,title,tbIncomplete()+QStringLiteral("\n")+safe);return;
    }
    const auto reply=tb("Réponse brute ECU","Raw ECU reply","ECU-Rohantwort","Risposta grezza ECU","Respuesta bruta ECU","Resposta bruta ECU","Ruw ECU-antwoord","ECU生応答")+QStringLiteral(": %1").arg(report.value("reply").toInt());
    if(QMessageBox::question(parent,title,safe+QStringLiteral("\n")+tb("Retour physique confirmé ?","Physical return confirmed?","Physische Rückkehr bestätigt?","Ritorno fisico confermato?","¿Retorno físico confirmado?","Retorno físico confirmado?","Fysieke terugkeer bevestigd?","実際の復帰を確認？"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!sameSession())return;
    QString result;
    if(currentTest){
        const double active=WorkshopInputDialog::getDouble(parent,title,tb("Courant réellement enregistré pendant l'impulsion (A). Annuler si absent.","Recorded current during pulse (A). Cancel if not measured.","Aufgezeichneter Strom während Impuls (A). Abbrechen falls nicht gemessen.","Corrente registrata durante impulso (A). Annullare se non misurata.","Corriente registrada durante impulso (A). Cancelar si no medida.","Corrente registada durante impulso (A). Cancelar se não medida.","Geregistreerde stroom tijdens puls (A). Annuleer indien niet gemeten.","パルス中実測電流 (A)。未測定なら取消。"),baseline,-500,500,3,&ok);
        if(!ok||!sameSession())return;
        result=QStringLiteral("I0=%1 A | I1=%2 A | ΔI=%3 A").arg(baseline,0,'f',3).arg(active,0,'f',3).arg(active-baseline,0,'f',3);
        const auto range=xdevReference?Mems222::legacyXdevCurrentRange(output):parallelFans?Mems222::legacyActiveParallelFanRange(output,standardBatteryReference):Mems222::legacyCurrentRange(output,standardBatteryReference,seriesFans);
        const auto comparison=Mems222::legacyCurrentComparisonForRange(range,int(qRound64(baseline*1000.0)),int(qRound64(active*1000.0)));
        if(range.high){
            result+=QStringLiteral("\n%1: %2–%3 A").arg(xdevReference?QStringLiteral("DDBC3902 / XDEV"):(seriesFans||parallelFans)?QStringLiteral("DDBC5601 / CHECKENGINETYPE"):QStringLiteral("CHECKENGINETYPE")).arg(range.low/1000.0).arg(range.high/1000.0);
            using C=Mems222::LegacyCurrentComparison;
            const QString comparisonText=comparison==C::Below?
                tb("Sous la plage","Below range","Unterhalb des Bereichs","Sotto intervallo","Por debajo del intervalo","Abaixo do intervalo","Onder bereik","範囲未満"):
                comparison==C::Above?tb("Au-dessus de la plage","Above range","Oberhalb des Bereichs","Sopra intervallo","Por encima del intervalo","Acima do intervalo","Boven bereik","範囲超過"):
                comparison==C::Within?tb("Dans la plage","Within range","Im Bereich","Nell'intervallo","Dentro del intervalo","Dentro do intervalo","Binnen bereik","範囲内"):
                tb("Comparaison indisponible : vérifier sens et stabilité du courant.","Comparison unavailable: check current direction and stability.","Vergleich nicht möglich: Stromrichtung und Stabilität prüfen.","Confronto non disponibile: verificare verso e stabilità della corrente.","Comparación no disponible: comprobar sentido y estabilidad de corriente.","Comparação indisponível: verificar sentido e estabilidade da corrente.","Vergelijking niet beschikbaar: controleer stroomrichting en stabiliteit.","比較不可：電流方向と安定性を確認。");
            workshopVerdict(QStringLiteral("legacy"),15,comparison==C::Within?WorkshopState::Conform:
                (comparison==C::Below||comparison==C::Above)?WorkshopState::Fault:WorkshopState::Incomplete,result+QStringLiteral("\n")+comparisonText);
            result+=QStringLiteral("\n")+comparisonText+QStringLiteral("\n")+tb("Comparaison indicative du ΔI ; tactique TestBook originale non reproduite, aucun verdict électrique automatique.","Indicative ΔI comparison; original TestBook routine not reproduced, no automatic electrical verdict.","Orientierender ΔI-Vergleich; originale TestBook-Routine nicht reproduziert, kein automatisches elektrisches Urteil.","Confronto indicativo ΔI; routine TestBook originale non riprodotta, nessun verdetto elettrico automatico.","Comparación orientativa ΔI; rutina TestBook original no reproducida, sin diagnóstico eléctrico automático.","Comparação indicativa ΔI; rotina TestBook original não reproduzida, sem diagnóstico elétrico automático.","Indicatieve ΔI-vergelijking; originele TestBook-routine niet gereproduceerd, geen automatisch elektrisch oordeel.","ΔI参考比較。元のTestBook手順は未再現、電気的自動判定なし。");
        }else result+=QStringLiteral("\n")+tb("Mesure libre ; aucune plage applicable sélectionnée.","Free measurement; no applicable range selected.","Freie Messung; kein anwendbarer Bereich gewählt.","Misura libera; nessun intervallo applicabile selezionato.","Medición libre; sin intervalo aplicable seleccionado.","Medição livre; nenhum intervalo aplicável selecionado.","Vrije meting; geen toepasselijk bereik geselecteerd.","自由測定。適用範囲未選択。");
    }else if(actuatorTest){
        const QStringList answers={
            tb("Fonctionnement non vérifié","Operation not verified","Funktion nicht geprüft","Funzionamento non verificato","Funcionamiento no verificado","Funcionamento não verificado","Werking niet gecontroleerd","作動未確認"),
            tb("Actionnement observé","Actuation observed","Betätigung beobachtet","Azionamento osservato","Accionamiento observado","Atuação observada","Bediening waargenomen","作動を観察"),
            tb("Actionnement absent ou anormal","Actuation absent or abnormal","Betätigung fehlt oder ist auffällig","Azionamento assente o anomalo","Accionamiento ausente o anormal","Atuação ausente ou anormal","Bediening afwezig of afwijkend","作動なし又は異常")};
        const auto observed=WorkshopInputDialog::getItem(parent,title,name+QStringLiteral("\n")+tb("Observation physique adaptée à la sortie, sans toucher les pièces mobiles","Physical observation appropriate to the output, without touching moving parts","Zum Ausgang passende Beobachtung ohne Berührung beweglicher Teile","Osservazione fisica adatta all'uscita senza toccare parti mobili","Observación física apropiada a la salida sin tocar piezas móviles","Observação física adequada à saída sem tocar peças móveis","Passende fysieke waarneming zonder bewegende delen aan te raken","出力に適した実作動観察、可動部には触れない"),answers,0,false,&ok);
        if(!ok||!sameSession())return;
        const int observation=answers.indexOf(observed);
        workshopVerdict(QStringLiteral("legacy"),19,observation==1?WorkshopState::Conform:observation==2?WorkshopState::Fault:WorkshopState::Incomplete,observed);
        result=observed+QStringLiteral("\n")+tb("Réponse et libération ECU reçues ; observation opérateur, pas de mesure de courant ni de verdict électrique.","ECU response and release received; operator observation, no current measurement or electrical verdict.","ECU-Antwort und Freigabe empfangen; Bedienerbeobachtung, keine Strommessung oder elektrische Bewertung.","Risposta e rilascio ECU ricevuti; osservazione operatore, nessuna misura di corrente o verdetto elettrico.","Respuesta y liberación ECU recibidas; observación del operador, sin medida de corriente ni diagnóstico eléctrico.","Resposta e libertação ECU recebidas; observação do operador, sem medição de corrente ou veredicto elétrico.","ECU-antwoord en vrijgave ontvangen; waarneming door bediener, geen stroommeting of elektrisch oordeel.","ECU応答・解除受信。作業者観察のみ、電流測定や電気的判定なし。");
    }else if(lampTest){
        const QStringList answers={
            tb("Non observé","Not observed","Nicht beobachtet","Non osservato","No observado","Não observado","Niet waargenomen","未観察"),
            tb("Allumage et extinction observés","On and off observed","Ein- und Ausschalten beobachtet","Accensione e spegnimento osservati","Encendido y apagado observados","Acender e apagar observados","In- en uitschakelen waargenomen","点灯・消灯を確認"),
            tb("Cycle incomplet ou absent","Incomplete or absent cycle","Zyklus unvollständig oder fehlt","Ciclo incompleto o assente","Ciclo incompleto o ausente","Ciclo incompleto ou ausente","Onvolledige of ontbrekende cyclus","サイクル不完全・なし")};
        result=WorkshopInputDialog::getItem(parent,title,name,answers,0,false,&ok);
        if(!ok||!sameSession())return;
        const int observation=answers.indexOf(result);
        workshopVerdict(QStringLiteral("legacy"),17,observation==1?WorkshopState::Conform:observation==2?WorkshopState::Fault:WorkshopState::Incomplete,result);
    }else{
        const QStringList answers={tb("Non observé","Not observed","Nicht beobachtet","Non osservato","No observado","Não observado","Niet waargenomen","未観察"),
            tb("Tous les injecteurs sélectionnés ont cliqué","All selected injectors clicked","Alle gewählten Injektoren klickten","Tutti gli iniettori selezionati hanno scattato","Todos los inyectores seleccionados hicieron clic","Todos os injetores selecionados clicaram","Alle gekozen injectoren klikten","選択した全インジェクターの作動音あり"),
            tb("Un ou plusieurs clics absents","One or more clicks missing","Ein oder mehrere Klicks fehlen","Uno o più scatti mancanti","Falta uno o más clics","Um ou mais cliques ausentes","Een of meer klikken ontbreken","作動音が一つ以上欠落")};
        result=WorkshopInputDialog::getItem(parent,title,tb("Observation auditive de la commande collective","Audible observation of collective command","Hörprüfung des Sammelbefehls","Osservazione acustica del comando collettivo","Observación auditiva de orden colectiva","Observação sonora do comando coletivo","Geluidswaarneming gezamenlijke opdracht","一括指令の作動音確認"),answers,0,false,&ok);
        if(!ok||!sameSession())return;
        const int observation=answers.indexOf(result);
        workshopVerdict(QStringLiteral("legacy"),14,observation==1?WorkshopState::Conform:observation==2?WorkshopState::Fault:WorkshopState::Incomplete,result);
        result+=QStringLiteral("\n")+name;
    }
    EcuCommunicationLog::note(QStringLiteral("%1 output=%2 ").arg(currentTest?QStringLiteral("DDBC6901"):actuatorTest?QStringLiteral("DDBC4601 adapted output observation"):lampTest?QStringLiteral("DDBC5922 active"):QStringLiteral("DDBC4101")).arg(output)+reply+QStringLiteral(" | ")+result);
    workshopInformation(parent,title,name+QStringLiteral("\n")+reply+QStringLiteral("\n")+result);
}
template<typename Fresh>
static void runLegacyContactCycle(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh,
                                  MemsEcuFamily family,const QByteArray &beforeId,const Mems222::LegacyContactObservation &before)
{
    using namespace Mems222;
    using Phase=LegacyContactCycle::Phase;
    const auto ready=[&](){return worker&&worker->isConnected()&&fresh()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal;};
    if(!ready())return;
    const auto request=tb("Effectuer aussi le cycle DDBC4702 ? Véhicule immobilisé, moteur arrêté. Conserver le même ECU et câble. Aucun ordre de test mémoire.",
        "Also perform the DDBC4702 cycle? Secure vehicle, engine stopped. Keep the same ECU and cable. No memory-test command.",
        "Auch DDBC4702-Zyklus durchführen? Fahrzeug sichern, Motor aus. Gleiches Steuergerät und Kabel. Kein Speichertestbefehl.",
        "Eseguire anche il ciclo DDBC4702? Veicolo fermo, motore spento. Stessa centralina e cavo. Nessun comando test memoria.",
        "¿Realizar también el ciclo DDBC4702? Vehículo inmovilizado, motor parado. Mismo ECU y cable. Sin orden de prueba de memoria.",
        "Efetuar também o ciclo DDBC4702? Veículo imobilizado, motor parado. Mesmo ECU e cabo. Sem comando de teste de memória.",
        "Ook de DDBC4702-cyclus uitvoeren? Voertuig vast, motor uit. Zelfde ECU en kabel. Geen geheugentestcommando.",
        "DDBC4702サイクルも実施しますか？車両固定、エンジン停止。同じECUとケーブル。メモリテスト指令なし。");
    if(QMessageBox::question(parent,title,request,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instruction(tb("Couper le contact. Attendre l'extinction effective du réseau/ECM selon la procédure du véhicule. Ne pas remettre le contact avant confirmation.",
        "Switch ignition off. Wait for actual network/ECM power-down according to the vehicle procedure. Do not switch on before confirmation.",
        "Zündung ausschalten. Tatsächliche Netz-/ECM-Abschaltung laut Fahrzeugverfahren abwarten. Vor Bestätigung nicht einschalten.",
        "Spegnere il quadro. Attendere lo spegnimento effettivo rete/ECM secondo procedura del veicolo. Non riaccendere prima della conferma.",
        "Quitar contacto. Esperar apagado real de red/ECM según procedimiento del vehículo. No poner contacto antes de confirmar.",
        "Desligar ignição. Aguardar desligamento efetivo da rede/ECM segundo procedimento do veículo. Não ligar antes de confirmar.",
        "Contact uit. Wacht op werkelijke uitschakeling netwerk/ECM volgens voertuigprocedure. Niet inschakelen vóór bevestiging.",
        "イグニッションOFF。車両手順に従いネットワーク／ECMの実際の停止を待つ。確認前にONにしない。"),&dialog);
    instruction.setWordWrap(true);layout.addWidget(&instruction);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    auto *off=buttons.addButton(tb("Extinction physique confirmée","Physical power-down confirmed","Physische Abschaltung bestätigt","Spegnimento fisico confermato","Apagado físico confirmado","Desligamento físico confirmado","Fysieke uitschakeling bevestigd","実際の電源停止を確認"),QDialogButtonBox::ActionRole);
    off->setEnabled(false);
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    LegacyContactCycle cycle;bool identityMatched=false;
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto abort=[&](){cycle.phase=Phase::Failed;dialog.reject();};
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,[&](){
        // Failed automatic attempts may close again before the operator switches on.
        if(cycle.phase==Phase::AwaitOff||cycle.phase==Phase::AwaitReconnect)return;
        cycle.closed();if(cycle.phase==Phase::Failed){abort();return;}off->setEnabled(true);
    },Qt::QueuedConnection);
    QObject::connect(off,&QPushButton::clicked,&dialog,[&](){
        if(worker->isConnected()||!cycle.confirmOff(now())){abort();return;}
        off->setEnabled(false);
        instruction.setText(tb("Remettre le contact II sans démarrer. Attendre la reconnexion automatique et les nouvelles mesures.",
            "Switch ignition to II without starting. Wait for automatic reconnect and new readings.",
            "Zündung auf II ohne Starten. Automatische Wiederverbindung und neue Messwerte abwarten.",
            "Quadro in posizione II senza avviare. Attendere riconnessione automatica e nuove misure.",
            "Poner contacto II sin arrancar. Esperar reconexión automática y nuevas medidas.",
            "Ligar ignição na posição II sem arrancar. Aguardar reconexão automática e novas medições.",
            "Contact in stand II zonder starten. Wacht op automatische herverbinding en nieuwe metingen.",
            "始動せずイグニッションIIへ。自動再接続と新しい測定を待つ。"));
    });
    QObject::connect(worker,&MEMSInterface::connected,&dialog,[&](){
        if(worker->ecuFamily()!=family||worker->diagnosticMode()!=MemsDiagnosticMode::Normal){abort();return;}
        cycle.connected(now());if(cycle.phase==Phase::Failed)abort();
    },Qt::QueuedConnection);
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(cycle.phase!=Phase::AwaitReceipt||r.receivedAt<=cycle.reconnectAt)return;
        if(!worker->isConnected()||r.family!=family||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        if(r.evidence.hasIdentity()&&!beforeId.isEmpty()){
            const auto &id=r.evidence.identity();
            if(QByteArray(reinterpret_cast<const char*>(id.data()),int(id.size()))!=beforeId){abort();return;}
            identityMatched=true;
        }
        cycle.receipt(legacyContactReading(r.evidence,complete?&r.data:nullptr),r.receivedAt);
        if(cycle.phase==Phase::Failed)abort();
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QTimer timer;timer.setInterval(100);QElapsedTimer elapsed;elapsed.start();
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        if(elapsed.elapsed()>=60000){abort();return;}
        if(cycle.ready(now())&&ready())dialog.accept();
    });
    EcuCommunicationLog::note(QStringLiteral("DDBC4702 ignition cycle started; same ECU/cable requested; no EEPROM test"));
    timer.start();const int outcome=dialog.exec();timer.stop();
    const bool success=outcome==QDialog::Accepted&&cycle.ready(now())&&ready();
    const auto range=[](const Range &r){return r.count?QStringLiteral("%1–%2 | n=%3").arg(r.low).arg(r.high).arg(r.count):QStringLiteral("--");};
    QString report=QStringLiteral("7D/01: ")+range(cycle.after.primary)+QStringLiteral("\n80/1B: ")+range(cycle.after.secondary)+
        QStringLiteral("\nn=%1 | D0: %2").arg(cycle.after.receipts).arg(identityMatched?QStringLiteral("MATCH"):QStringLiteral("--"));
    const auto trimState=success?legacyContactTrimComparison(before,cycle.after,identityMatched):LegacyTrimObservation::Unavailable;
    using Trim=LegacyTrimObservation;
    const auto trimText=trimState==Trim::Unchanged?tb("Inchangé","Unchanged","Unverändert","Invariato","Sin cambios","Inalterado","Ongewijzigd","変化なし"):
        trimState==Trim::Changed?tb("Modifié","Changed","Verändert","Variato","Modificado","Alterado","Gewijzigd","変化あり"):
        trimState==Trim::Variable?tb("Variable","Variable","Variabel","Variabile","Variable","Variável","Variabel","変動あり"):
        tb("Non comparable","Not comparable","Nicht vergleichbar","Non confrontabile","No comparable","Não comparável","Niet vergelijkbaar","比較不可");
    report+=QStringLiteral("\n7D/0B: ")+range(before.trim)+QStringLiteral(" -> ")+range(cycle.after.trim)+QStringLiteral(" | ")+trimText;
    workshopVerdict(QStringLiteral("legacy"),12,success&&identityMatched?WorkshopState::Conform:WorkshopState::Incomplete,report);
    EcuCommunicationLog::note(QStringLiteral("DDBC4702 ignition cycle recovery=%1 identity_match=%2 phase=%3 ").arg(success?1:0).arg(identityMatched?1:0).arg(int(cycle.phase))+report);
    const auto verdict=success?tb("Coupure du dialogue, extinction déclarée et nouvelles réponses ECM observées. Autotest mémoire interne non exécuté ni certifié.",
        "Link loss, declared power-down and new ECM responses observed. Internal memory self-test neither executed nor certified.",
        "Verbindungsverlust, bestätigte Abschaltung und neue ECM-Antworten beobachtet. Interner Speichertest weder ausgeführt noch bestätigt.",
        "Perdita collegamento, spegnimento dichiarato e nuove risposte ECM osservate. Autotest memoria interno non eseguito né certificato.",
        "Pérdida de enlace, apagado declarado y nuevas respuestas ECM observadas. Autoprueba interna de memoria no ejecutada ni certificada.",
        "Perda de ligação, desligamento declarado e novas respostas ECM observadas. Autoteste interno de memória não executado nem certificado.",
        "Verbindingsverlies, verklaarde uitschakeling en nieuwe ECM-antwoorden waargenomen. Interne geheugenzelftest niet uitgevoerd of bevestigd.",
        "通信切断、申告された電源停止、新規ECM応答を確認。内部メモリ自己診断は未実行・未証明。"):tbIncomplete();
    workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+report);
}
template<typename Fresh>
static void runLegacyTrimExercise(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh)
{
    if(!worker||!fresh()||!worker->legacySignalReadAvailable())return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto family=worker->ecuFamily();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&fresh()&&worker->legacySignalReadAvailable()&&EcuCommunicationLog::currentPath()==origin;};
    const auto prompt=tb("Contrôle actif de la correction d’injection (DAVP0002) ? Moteur arrêté. Une modification et sa commande inverse si la variation est lue. Ne pas couper le contact ni débrancher le câble. La restauration peut échouer ; aucune sauvegarde automatique.","Active fuel-trim check (DAVP0002)? Engine stopped. One change and its inverse if a change is read. Do not switch off or disconnect the cable. Restoration may fail; no automatic save.","Aktive Einspritzkorrekturprüfung (DAVP0002)? Motor aus. Eine Änderung und Gegenbefehl bei gelesener Änderung. Zündung und Kabel nicht trennen. Rückstellung kann scheitern; keine automatische Speicherung.","Controllo attivo correzione iniezione (DAVP0002)? Motore spento. Una modifica e comando inverso se letta la variazione. Non spegnere né scollegare. Ripristino non garantito; nessun salvataggio automatico.","¿Control activo de corrección de inyección (DAVP0002)? Motor parado. Un cambio y orden inversa si se lee la variación. No quitar contacto ni cable. Restauración no garantizada; sin guardado automático.","Teste ativo da correção de injeção (DAVP0002)? Motor parado. Uma alteração e ordem inversa se lida a variação. Não desligar ignição ou cabo. Restauro não garantido; sem gravação automática.","Actieve inspuitcorrectietest (DAVP0002)? Motor uit. Eén wijziging en omkeeropdracht bij gemeten wijziging. Contact en kabel niet losmaken. Herstel kan mislukken; geen automatische opslag.","噴射補正の能動確認（DAVP0002）？エンジン停止。変更を読み取れた場合のみ逆操作。電源やケーブルを切らない。復元失敗の可能性あり。自動保存なし。");
    if(QMessageBox::question(parent,title,prompt,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
    QDialog pending(parent);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel label(QStringLiteral("DAVP0002 — 7D/0B: 79 / 7A"),&pending);layout.addWidget(&label);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    quint64 token=0;QVariantMap report;bool received=false;
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){if(token)worker->cancelLegacySignalRead(token);buttons.setEnabled(false);});
    QObject::connect(worker,&MEMSInterface::legacyOutputTestFinished,&pending,[&](quint64 t,const QString &path,QVariantMap result){
        if(!token||t!=token||path!=origin||result.value("output").toInt()!=18)return;
        received=true;report=result;pending.accept();
    },Qt::QueuedConnection);
    token=worker->requestLegacyOutputTest(18,origin);
    if(!token){workshopInformation(parent,title,tbIncomplete());return;}
    QTimer deadline;deadline.setSingleShot(true);
    QObject::connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(20000);pending.exec();deadline.stop();
    if(!received)worker->cancelLegacySignalRead(token);
    const auto value=[&](const char *key){const auto k=QString::fromLatin1(key);return report.contains(k)?QString::number(report.value(k).toInt()):QStringLiteral("--");};
    const bool restored=received&&report.value("restored").toBool();
    const auto verdict=restored?tb("Variation et retour à la valeur initiale relus. Intégrité EEPROM non certifiée.","Change and return to initial value read back. EEPROM integrity not certified.","Änderung und Rückkehr zum Ausgangswert gelesen. EEPROM nicht bestätigt.","Variazione e ritorno al valore iniziale riletti. EEPROM non certificata.","Variación y retorno al valor inicial leídos. EEPROM no certificada.","Variação e retorno ao valor inicial relidos. EEPROM não certificada.","Wijziging en terugkeer naar beginwaarde gelezen. EEPROM niet bevestigd.","変化と初期値への復帰を再読取。EEPROM未証明。"):
        tb("Test incomplet : restauration non confirmée. Vérifier la correction avant de démarrer ou de répéter.","Incomplete test: restoration unconfirmed. Verify trim before starting or repeating.","Test unvollständig: Rückstellung unbestätigt. Korrektur vor Start oder Wiederholung prüfen.","Test incompleto: ripristino non confermato. Verificare la correzione prima di avviare o ripetere.","Prueba incompleta: restauración sin confirmar. Verificar corrección antes de arrancar o repetir.","Teste incompleto: restauro não confirmado. Verificar correção antes de arrancar ou repetir.","Test onvolledig: herstel onbevestigd. Controleer correctie vóór starten of herhalen.","試験未完了：復元未確認。始動や再試験前に補正値を確認。");
    const auto details=QStringLiteral("7D/0B: %1 → %2 → %3").arg(value("before"),value("after"),value("restored_value"));
    if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DAVP0002 host reversible exercise restored=%1 ").arg(restored?1:0)+details);
    workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+details);
}
template<typename Fresh>
static void runLegacyContact(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh,bool lamps)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    const auto instructions=tb("Contact mis, moteur arrêté, véhicule immobilisé. Ne pas démarrer ni couper le contact. Observation des réponses ECM sans déclencher d'autotest interne.","Ignition on, engine stopped, vehicle stationary. Do not start or switch off. Observe ECM responses without triggering internal self-test.","Zündung ein, Motor aus, Fahrzeug steht. Nicht starten oder ausschalten. ECM-Antworten ohne internen Selbsttest beobachten.","Quadro acceso, motore spento, veicolo fermo. Non avviare o spegnere. Osservare risposte ECM senza autotest interno.","Contacto puesto, motor parado, vehículo inmóvil. No arrancar ni quitar contacto. Observar respuestas ECM sin autoprueba interna.","Ignição ligada, motor parado, veículo imobilizado. Não arrancar nem desligar. Observar respostas ECM sem autoteste interno.","Contact aan, motor uit, voertuig stil. Niet starten of uitschakelen. ECM-antwoorden zonder interne zelftest observeren.","イグニッションON、エンジン停止、車両停止。始動・電源OFF禁止。内部自己診断を起動せずECM応答を観察。");
    if(!ready()||QMessageBox::question(parent,title,instructions,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instruction(instructions,&dialog);instruction.setWordWrap(true);layout.addWidget(&instruction);
    QLabel live(QStringLiteral("--"),&dialog);live.setWordWrap(true);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    auto *finish=buttons.addButton(tb("Terminer","Finish","Beenden","Termina","Finalizar","Terminar","Voltooien","終了"),QDialogButtonBox::ActionRole);
    finish->setEnabled(false);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto started=now();
    LegacyContactObservation observation;
    QByteArray beforeId;
    bool active=true;
    const auto abort=[&](){observation.interrupted=true;dialog.reject();};
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=started)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        if(r.evidence.hasIdentity()){
            const auto &id=r.evidence.identity();
            const QByteArray observedId(reinterpret_cast<const char*>(id.data()),int(id.size()));
            if(!beforeId.isEmpty()&&beforeId!=observedId){abort();return;}
            beforeId=observedId;
        }
        observation.add(legacyContactReading(r.evidence,complete?&r.data:nullptr),r.receivedAt);
        if(observation.interrupted)abort();
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    const auto missing=tb("Absentes","Missing","Fehlend","Mancanti","Ausentes","Ausentes","Ontbrekend","欠落");
    const auto details=[&](){
        const auto range=[](const Range &r){return r.count?QStringLiteral("%1–%2 | n=%3").arg(r.low).arg(r.high).arg(r.count):QStringLiteral("--");};
        return QStringLiteral("7D/01: ")+range(observation.primary)+QStringLiteral(" | ")+missing+QStringLiteral("=%1\n80/1B: ").arg(observation.primaryMissing)+range(observation.secondary)+QStringLiteral(" | ")+missing+QStringLiteral("=%1\nn=%2").arg(observation.secondaryMissing).arg(observation.receipts);
    };
    const auto lampTitle=tb("Témoin moteur (MIL), observation visuelle uniquement","Engine warning lamp (MIL), visual only","Motorkontrollleuchte (MIL), nur Sichtprüfung","Spia motore (MIL), sola osservazione visiva","Testigo motor (MIL), solo observación visual","Luz do motor (MIL), apenas observação visual","Motorstoringslamp (MIL), alleen visueel","エンジン警告灯（MIL）、目視のみ");
    const QStringList lampStates={
        tb("Non observé / non équipé","Not observed / not fitted","Nicht beobachtet / nicht vorhanden","Non osservato / non presente","No observado / no equipado","Não observado / não equipado","Niet gezien / niet aanwezig","未観察／未装備"),
        tb("Allumé","Lit","Leuchtet","Accesa","Encendido","Acesa","Brandt","点灯"),
        tb("Éteint","Unlit","Aus","Spenta","Apagado","Apagada","Uit","消灯"),
        tb("Clignotant","Flashing","Blinkt","Lampeggiante","Parpadeante","Intermitente","Knippert","点滅")};
    QComboBox *lampInput=nullptr;
    if(lamps){
        auto *label=new QLabel(lampTitle,&dialog);label->setWordWrap(true);layout.insertWidget(1,label);
        lampInput=new QComboBox(&dialog);lampInput->addItems(lampStates);layout.insertWidget(2,lampInput);
    }
    QObject::connect(finish,&QPushButton::clicked,&dialog,[&](){
        if(!ready()||!observation.ready(now())){abort();return;}dialog.accept();
    });
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||t-started>30000||(observation.last&&t-observation.last>3000)){abort();return;}
        live.setText(details());finish->setEnabled(observation.ready(t));
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&ready()&&observation.ready(now());
    const int lampState=lamps&&accepted?lampInput->currentIndex():-1;
    QString report=details();
    if(lamps)report+=QStringLiteral("\n")+lampTitle+QStringLiteral(": ")+(lampState>=0?lampStates.at(lampState):QStringLiteral("--"));
    const auto verdict=accepted?tb("Réponses ECM reçues, moteur arrêté. Aucune polarité universelle, aucun autotest interne ni bon état du témoin certifiés.","ECM responses received, engine stopped. No universal polarity, internal self-test or correct lamp operation certified.","ECM-Antworten bei stehendem Motor empfangen. Keine universelle Polarität, kein interner Selbsttest und keine Leuchtenfunktion bestätigt.","Risposte ECM ricevute a motore spento. Nessuna polarità universale, autotest interno o funzionalità spia certificati.","Respuestas ECM recibidas con motor parado. Sin certificar polaridad universal, autoprueba interna ni funcionamiento del testigo.","Respostas ECM recebidas com motor parado. Sem certificar polaridade universal, autoteste interno ou funcionamento da luz.","ECM-antwoorden ontvangen bij stilstaande motor. Geen universele polariteit, interne zelftest of lampwerking bevestigd.","停止中のECM応答を受信。共通極性、内部自己診断、警告灯の正常動作は未確認。"):tbIncomplete();
    EcuCommunicationLog::note(QStringLiteral("%1 family=%2 accepted=%3 lamp=%4 ").arg(lamps?QStringLiteral("DDBC5922 visual"):QStringLiteral("DDBC4702 contact observation")).arg(int(family)).arg(accepted?1:0).arg(lampState)+report);
    if(accepted||observation.interrupted)workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+report);
    if(accepted&&!lamps&&ready()){
        runLegacyContactCycle(parent,worker,title,fresh,family,beforeId,observation);
        if(ready())runLegacyTrimExercise(parent,worker,title,fresh);
    }
}
template<typename Fresh>
static void runLegacyPn(QWidget *parent,MEMSInterface *worker,const QString &title,Fresh fresh,bool acTest=false)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    const auto safety=acTest?tb("Véhicule équipé de climatisation uniquement. Immobiliser le véhicule, contact mis, moteur arrêté. Actionner uniquement le commutateur de climatisation. Remettre la climatisation à l'arrêt après le test ou son interruption. Aucune commande forcée au compresseur.","Air-conditioned vehicles only. Secure vehicle, ignition on, engine stopped. Operate only the A/C switch. Turn A/C off after the test or interruption. No forced compressor command.","Nur Fahrzeuge mit Klimaanlage. Fahrzeug sichern, Zündung ein, Motor aus. Nur Klimaschalter betätigen. Nach Test oder Abbruch Klimaanlage ausschalten. Keine Zwangsansteuerung des Kompressors.","Solo veicoli con climatizzatore. Immobilizzare il veicolo, quadro acceso, motore spento. Azionare solo l'interruttore A/C. Spegnere dopo prova o interruzione. Nessun comando forzato del compressore.","Solo vehículos con climatización. Inmovilizar el vehículo, contacto puesto, motor parado. Accionar solo el interruptor A/C. Apagar tras la prueba o interrupción. Sin orden forzada al compresor.","Só veículos com climatização. Imobilizar o veículo, ignição ligada, motor parado. Acionar apenas o interruptor A/C. Desligar após teste ou interrupção. Sem comando forçado do compressor.","Alleen voertuigen met airco. Zet voertuig vast, contact aan, motor uit. Bedien alleen de aircoschakelaar. Zet airco uit na test of afbreken. Geen geforceerde compressoropdracht.","エアコン装備車のみ。車両固定、イグニッションON、エンジン停止。エアコンスイッチのみ操作し、試験後・中断後はOFFに戻す。コンプレッサーの強制作動なし。"):tb("Boîte automatique uniquement. Immobiliser le véhicule, serrer le frein de stationnement et maintenir le frein de service. Contact mis, moteur arrêté. Ne jamais forcer ni contourner le verrouillage du sélecteur. Revenir en P après le test ou son interruption.",
        "Automatic transmission only. Secure vehicle, apply parking brake and hold service brake. Ignition on, engine stopped. Never force or bypass selector interlock. Return to P after test or interruption.",
        "Nur Automatikgetriebe. Fahrzeug sichern, Feststellbremse anziehen und Betriebsbremse halten. Zündung ein, Motor aus. Wählhebelsperre niemals umgehen oder erzwingen. Nach Test oder Abbruch auf P stellen.",
        "Solo cambio automatico. Immobilizzare il veicolo, inserire il freno di stazionamento e tenere premuto il freno. Quadro acceso, motore spento. Non forzare né aggirare il blocco del selettore. Tornare in P dopo la prova o l'interruzione.",
        "Solo cambio automático. Inmovilizar el vehículo, aplicar el freno de estacionamiento y mantener el freno de servicio. Contacto puesto, motor parado. No forzar ni eludir el bloqueo del selector. Volver a P tras la prueba o interrupción.",
        "Só caixa automática. Imobilizar o veículo, aplicar o travão de estacionamento e manter o travão de serviço. Ignição ligada, motor parado. Não forçar nem contornar o bloqueio do seletor. Voltar a P após o teste ou interrupção.",
        "Alleen automaat. Zet het voertuig vast, trek de parkeerrem aan en houd het rempedaal ingedrukt. Contact aan, motor uit. Forceer of omzeil de keuzehendelvergrendeling nooit. Zet na test of onderbreking terug in P.",
        "AT車のみ。車両を固定し、駐車ブレーキをかけ、ブレーキペダルを保持。イグニッションON、エンジン停止。シフトロックを無理に解除しない。試験終了・中断後はPに戻す。");
    if(!ready()||QMessageBox::question(parent,title,safety,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    const auto stageText=acTest?tb("Mettre la climatisation en position %1, puis confirmer la mesure sans changer la position.","Set A/C to %1, then confirm measurement without changing position.","Klimaanlage auf %1 stellen, dann Messung ohne Positionswechsel bestätigen.","Impostare A/C su %1, poi confermare la misura senza cambiare posizione.","Poner A/C en %1 y confirmar la medida sin cambiar la posición.","Colocar A/C em %1 e confirmar a medição sem mudar a posição.","Zet airco op %1 en bevestig de meting zonder de stand te wijzigen.","エアコンを%1にし、状態を変えずに測定を確定する。"):tb("Placer le sélecteur en %1, puis confirmer la mesure sans déplacer le sélecteur.",
        "Place selector in %1, then confirm measurement without moving the selector.",
        "Wählhebel auf %1 stellen, dann Messung bestätigen und Wählhebel nicht bewegen.",
        "Portare il selettore in %1, quindi confermare la misura senza muoverlo.",
        "Colocar el selector en %1 y confirmar la medida sin moverlo.",
        "Colocar o seletor em %1 e confirmar a medição sem o mover.",
        "Zet de keuzehendel in %1 en bevestig de meting zonder de hendel te bewegen.",
        "セレクターを%1にし、動かさずに測定を確定する。");
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instructions(safety,&dialog);instructions.setWordWrap(true);layout.addWidget(&instructions);
    const auto offLabel=acTest?tb("ARRÊT","OFF","AUS","SPENTO","APAGADO","DESLIGADO","UIT","OFF"):QStringLiteral("P");
    const auto onLabel=acTest?tb("MARCHE","ON","EIN","ACCESO","ENCENDIDO","LIGADO","AAN","ON"):QStringLiteral("D");
    QLabel stage(stageText.arg(offLabel),&dialog);stage.setWordWrap(true);layout.addWidget(&stage);
    QLabel live(QStringLiteral("--"),&dialog);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    auto *measure=buttons.addButton(tb("Mesurer","Measure","Messen","Misura","Medir","Medir","Meten","測定"),QDialogButtonBox::ActionRole);
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto started=now();
    PnObservation observation;
    bool active=true;
    const auto abort=[&](){observation.interrupted=true;dialog.reject();};
    QObject::connect(measure,&QPushButton::clicked,&dialog,[&](){
        if(!ready()){abort();return;}
        observation.begin(now());measure->setEnabled(false);live.setText(QStringLiteral("--"));
    });
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=started)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        const auto data=complete?&r.data:nullptr;
        if(!sample(r.evidence,data).stationary){abort();return;}
        unsigned raw=0;const bool available=acTest?acSwitchRaw(r.evidence,data,raw):pnRaw(r.evidence,data,raw);
        observation.add(true,available,raw,r.receivedAt);
        if(observation.interrupted)abort();
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||t-started>60000||observation.interrupted||
            (observation.measuring&&(t-observation.start>15000||(observation.last&&t-observation.last>3000)))){abort();return;}
        if(!observation.measuring)return;
        if(observation.range.count)live.setText(QStringLiteral("%1 | n=%2").arg(observation.range.last!=0?1:0).arg(observation.range.count));
        if(!observation.finish(t))return;
        if(observation.stages==3){dialog.accept();return;}
        stage.setText(stageText.arg(observation.stages==1?onLabel:offLabel));
        live.setText(QStringLiteral("--"));measure->setEnabled(true);
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const auto result=outcome==QDialog::Accepted&&ready()?observation.result():PnResult::Incomplete;
    workshopVerdict(QStringLiteral("legacy"),acTest?9:2,
        result==PnResult::ResponseObserved?WorkshopState::Conform:
        (result==PnResult::NoChange||result==PnResult::Inconsistent)?WorkshopState::Fault:WorkshopState::Incomplete,QString());
    QStringList states;
    for(unsigned i=0;i<observation.stages;++i)states<<QString::number(observation.positions[i]!=0?1:0);
    const auto details=offLabel+QStringLiteral(" / ")+onLabel+QStringLiteral(" / ")+offLabel+QStringLiteral(" : ")+states.join(QStringLiteral(" / "));
    EcuCommunicationLog::note((acTest?QStringLiteral("DDBC5702 A/C input observation family=%1 result=%2 mask=%3 "):QStringLiteral("DDBC5703 P/N input observation family=%1 result=%2 mask=%3 ")).arg(int(family)).arg(int(result)).arg(observation.mask)+details);
    QString verdict=tbIncomplete();
    switch(result){
    case PnResult::ResponseObserved:verdict=acTest?tb("Commutation aller-retour reçue. La polarité, le compresseur et le fonctionnement frigorifique ne sont pas certifiés.","Return switching received. Polarity, compressor and cooling operation are not certified.","Hin- und Rückschaltung empfangen. Polarität, Kompressor und Kühlfunktion nicht bestätigt.","Commutazione di andata e ritorno ricevuta. Polarità, compressore e funzionamento frigorifero non certificati.","Conmutación de ida y vuelta recibida. Polaridad, compresor y refrigeración no certificados.","Comutação de ida e volta recebida. Polaridade, compressor e refrigeração não certificados.","Heen- en terugschakeling ontvangen. Polariteit, compressor en koelfunctie niet bevestigd.","往復切替を受信。極性、コンプレッサー、冷房動作は未確認。"):tb("Commutation aller-retour observée. La polarité et le réglage constructeur ne sont pas certifiés.","Return switching observed. OEM polarity and adjustment not certified.","Hin- und Rückschaltung beobachtet. Herstellerpolarität und Einstellung nicht bestätigt.","Commutazione di andata e ritorno osservata. Polarità e regolazione del costruttore non certificate.","Conmutación de ida y vuelta observada. Polaridad y ajuste del fabricante no certificados.","Comutação de ida e volta observada. Polaridade e ajuste do fabricante não certificados.","Heen- en terugschakeling waargenomen. Fabriekspolariteit en afstelling niet bevestigd.","往復切替を確認。メーカー指定の極性・調整は未確認。");break;
    case PnResult::NoChange:verdict=acTest?tb("Aucune commutation reçue. Vérifier le commutateur, le circuit et les conditions de fonctionnement.","No switching received. Check switch, circuit and operating conditions.","Keine Umschaltung empfangen. Schalter, Stromkreis und Betriebsbedingungen prüfen.","Nessuna commutazione ricevuta. Verificare interruttore, circuito e condizioni operative.","No se recibió conmutación. Comprobar interruptor, circuito y condiciones de funcionamiento.","Sem comutação recebida. Verificar interruptor, circuito e condições de funcionamento.","Geen omschakeling ontvangen. Controleer schakelaar, circuit en bedrijfsomstandigheden.","切替信号なし。スイッチ、回路、運転条件を確認。"):tb("Aucune commutation reçue. Vérifier le contacteur, son réglage et le circuit sur un véhicule équipé.","No switching received. Check switch, adjustment and circuit on equipped vehicle.","Keine Umschaltung empfangen. Schalter, Einstellung und Stromkreis am ausgestatteten Fahrzeug prüfen.","Nessuna commutazione ricevuta. Verificare interruttore, regolazione e circuito sul veicolo equipaggiato.","No se recibió conmutación. Comprobar interruptor, ajuste y circuito en vehículo equipado.","Sem comutação recebida. Verificar interruptor, ajuste e circuito no veículo equipado.","Geen omschakeling ontvangen. Controleer schakelaar, afstelling en circuit bij uitgerust voertuig.","切替信号なし。装備車のスイッチ、調整、回路を確認。");break;
    case PnResult::Inconsistent:verdict=tb("Signal instable ou retour différent. Contrôler le circuit et répéter le test.","Unstable signal or different return state. Check circuit and repeat test.","Instabiles Signal oder abweichender Rückkehrzustand. Stromkreis prüfen und Test wiederholen.","Segnale instabile o ritorno diverso. Controllare il circuito e ripetere la prova.","Señal inestable o retorno distinto. Comprobar circuito y repetir la prueba.","Sinal instável ou retorno diferente. Verificar circuito e repetir o teste.","Instabiel signaal of afwijkende terugkeer. Controleer circuit en herhaal test.","信号不安定または復帰状態不一致。回路を確認し再試験。");break;
    default:break;
    }
    workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+details+QStringLiteral("\n\n")+safety);
}
template<typename Fresh>
static void runLegacySensorObservation(QWidget *parent,MEMSInterface *worker,const QString &title,bool mapTest,Fresh fresh)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||!fresh())return;
    const auto family=worker->ecuFamily();
    if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==family&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    int mapReference=-1,transientReference=-1;
    QString warmReference;
    if(!mapTest){
        const QStringList warmProfiles{
            tb("Référence non établie","Reference not established","Referenz nicht nachgewiesen","Riferimento non stabilito","Referencia no establecida","Referência não estabelecida","Referentie niet vastgesteld","基準未確定"),
            QStringLiteral("DDBC3902 — R17LTI20 / AUTO / T / T200PS"),QStringLiteral("DDBF3902 — R6TBI"),QStringLiteral("DDBG3902 — R6MPC / R6MPB"),QStringLiteral("DDBW3902 — R8GMPI"),QStringLiteral("DDBK3902 — SYNCHRO_T2PS")};
        bool chosen=false;
        const auto profile=WorkshopInputDialog::getItem(parent,title,
            tb("Référence de mise en température du véhicule réel, si connue","Actual vehicle warm-up reference, if known","Warmlaufreferenz des tatsächlichen Fahrzeugs, falls bekannt","Riferimento riscaldamento del veicolo, se noto","Referencia de calentamiento del vehículo, si se conoce","Referência de aquecimento do veículo, se conhecida","Opwarmreferentie van het voertuig, indien bekend","実車の暖機基準（既知の場合）"),warmProfiles,0,false,&chosen);
        if(!chosen||!ready())return;
        if(warmProfiles.indexOf(profile)>0)warmReference=profile;
    }
    // DDBC3902 SETMILEAGE: menu values 1/2/3 are routed to MILE1/2/3.
    // The original text gives 16 km (10 mi) and 850 km (500 mi);
    // preserve these as printed, not as an exact conversion.
    const QString mile1=QStringLiteral(" — < 16 km (10 mi)");
    const QString mile2=QStringLiteral(" — > 16 km (10 mi), < 850 km (500 mi)");
    const QString mile3=QStringLiteral(" — > 850 km (500 mi)");
    const QStringList mapReferences{
        tb("Référence non établie","Reference not established","Referenz nicht nachgewiesen","Riferimento non stabilito","Referencia no establecida","Referência não estabelecida","Referentie niet vastgesteld","基準未確定"),
        QStringLiteral("R17LTI20 MILE1")+mile1,QStringLiteral("R17LTI20 MILE2")+mile2,QStringLiteral("R17LTI20 MILE3")+mile3,
        QStringLiteral("R17LTI20 AUTO MILE1")+mile1,QStringLiteral("R17LTI20 AUTO MILE2")+mile2,QStringLiteral("R17LTI20 AUTO MILE3")+mile3,
        QStringLiteral("R17LTI20_T MILE1")+mile1,QStringLiteral("R17LTI20_T MILE2")+mile2,QStringLiteral("R17LTI20_T MILE3")+mile3,
        QStringLiteral("R17LTI20_T200PS MILE1")+mile1,QStringLiteral("R17LTI20_T200PS MILE2")+mile2,QStringLiteral("R17LTI20_T200PS MILE3")+mile3,
        QStringLiteral("DDBF3902 R6TBI11_8 MILE1")+mile1,QStringLiteral("DDBF3902 R6TBI11_8 MILE2")+mile2,QStringLiteral("DDBF3902 R6TBI11_8 MILE3")+mile3,
        QStringLiteral("DDBF3902 R6TBI14_8 MILE1")+mile1,QStringLiteral("DDBF3902 R6TBI14_8 MILE2")+mile2,QStringLiteral("DDBF3902 R6TBI14_8 MILE3")+mile3,
        QStringLiteral("DDBF3902 R6TBI14_8CVT MILE1")+mile1,QStringLiteral("DDBF3902 R6TBI14_8CVT MILE2")+mile2,QStringLiteral("DDBF3902 R6TBI14_8CVT MILE3")+mile3,
        QStringLiteral("DDBF3902 R6TBI14_16 MILE1")+mile1,QStringLiteral("DDBF3902 R6TBI14_16 MILE2")+mile2,QStringLiteral("DDBF3902 R6TBI14_16 MILE3")+mile3,
        QStringLiteral("DDBG3902 R6MPC14_16 MILE1")+mile1,QStringLiteral("DDBG3902 R6MPC14_16 MILE2")+mile2,QStringLiteral("DDBG3902 R6MPC14_16 MILE3")+mile3,
        QStringLiteral("DDBG3902 R6MPB14_16 MILE1")+mile1,QStringLiteral("DDBG3902 R6MPB14_16 MILE2")+mile2,QStringLiteral("DDBG3902 R6MPB14_16 MILE3")+mile3,
        QStringLiteral("DDBW3902 R8GMPI1416 MILE1")+mile1,QStringLiteral("DDBW3902 R8GMPI1416 MILE2")+mile2,QStringLiteral("DDBW3902 R8GMPI1416 MILE3")+mile3,
        QStringLiteral("DDBW3902 R8GMPI1616 MILE1")+mile1,QStringLiteral("DDBW3902 R8GMPI1616 MILE2")+mile2,QStringLiteral("DDBW3902 R8GMPI1616 MILE3")+mile3,
        QStringLiteral("DDBW3902 R8GMPI1616CVT MILE1")+mile1,QStringLiteral("DDBW3902 R8GMPI1616CVT MILE2")+mile2,QStringLiteral("DDBW3902 R8GMPI1616CVT MILE3")+mile3,
        QStringLiteral("DDBW3902 R8GMPI1816 MILE1")+mile1,QStringLiteral("DDBW3902 R8GMPI1816 MILE2")+mile2,QStringLiteral("DDBW3902 R8GMPI1816 MILE3")+mile3,
        QStringLiteral("DDBK3902 SYNCHRO_T2PS MILE1")+mile1,QStringLiteral("DDBK3902 SYNCHRO_T2PS MILE2")+mile2,QStringLiteral("DDBK3902 SYNCHRO_T2PS MILE3")+mile3};
    // Lots 134–136: common DAVP0014 argument positions, but the other families’ MAP units are not independently certified.
    const auto &referenceLow=legacyMapLow;
    const auto &referenceHigh=legacyMapHigh;
    if(mapReferences.size()!=46)return;
    const auto provisionalMapReference=tb("Comparaison indicative : unité kPa supposée pour cette carte homologue, non confirmée indépendamment. Aucun verdict constructeur.","Indicative comparison: kPa assumed for this related card, not independently confirmed. No OEM verdict.","Orientierender Vergleich: kPa für diese verwandte Karte angenommen, nicht unabhängig bestätigt. Kein Herstellerurteil.","Confronto indicativo: kPa presunti per questa scheda analoga, non confermati indipendentemente. Nessun verdetto del costruttore.","Comparación orientativa: kPa supuestos para esta tarjeta homóloga, sin confirmación independiente. Sin veredicto del fabricante.","Comparação indicativa: kPa presumidos para esta ficha homóloga, sem confirmação independente. Sem veredicto do fabricante.","Indicatieve vergelijking: kPa aangenomen voor deze verwante kaart, niet onafhankelijk bevestigd. Geen fabrieksoordeel.","参考比較：同系統カードの単位をkPaと仮定、独立確認なし。メーカー判定ではない。");
    if(mapTest){
        bool chosen=false;
        const auto reference=WorkshopInputDialog::getItem(parent,title,
            tb("Référence TestBook exacte du véhicule, uniquement si confirmée. Tranches recopiées du CD (km et miles non équivalents). En cas de limite ou de doute, choisir la référence non établie.","Exact vehicle TestBook reference, only if confirmed. Bands copied from the CD (km and miles not equivalent). At a boundary or if in doubt, select reference not established.","Exakte TestBook-Fahrzeugreferenz nur bei Bestätigung. Bereiche laut CD (km und Meilen nicht gleichwertig). Bei Grenzwerten oder Zweifel unbestätigte Referenz wählen.","Riferimento TestBook esatto del veicolo solo se confermato. Fasce dal CD (km e miglia non equivalenti). Al limite o in caso di dubbio scegliere riferimento non stabilito.","Referencia TestBook exacta del vehículo solo si está confirmada. Tramos del CD (km y millas no equivalentes). En un límite o en caso de duda, elegir referencia no establecida.","Referência TestBook exata do veículo apenas se confirmada. Faixas do CD (km e milhas não equivalentes). No limite ou em dúvida, escolher referência não estabelecida.","Exacte TestBook-voertuigreferentie alleen indien bevestigd. Klassen van de cd (km en mijlen niet equivalent). Bij grenswaarde of twijfel onbevestigde referentie kiezen.","車両のTestBook基準が確認済みの場合のみ選択。CD記載の区分（kmとマイルは非等価）。境界値や不明の場合は基準未確定を選択。"),
            mapReferences,0,false,&chosen);
        if(!chosen||!ready())return;
        mapReference=mapReferences.indexOf(reference);
        if(mapReference<0||mapReference>=mapReferences.size())return;
        if(mapReference>12&&(QMessageBox::question(parent,title,provisionalMapReference,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready()))return;
    }
    const QStringList transientReferences{
        tb("Référence non établie","Reference not established","Referenz nicht nachgewiesen","Riferimento non stabilito","Referencia no establecida","Referência não estabelecida","Referentie niet vastgesteld","基準未確定"),
        tb("DDBC5101 — atmosphérique","DDBC5101 — naturally aspirated","DDBC5101 — Saugmotor","DDBC5101 — aspirato","DDBC5101 — atmosférico","DDBC5101 — aspirado","DDBC5101 — atmosferisch","DDBC5101 — 自然吸気"),
        QStringLiteral("DDBC5101 — Turbo"),
        QStringLiteral("DDBF5101 — ")+tb("atmosphérique","naturally aspirated","Saugmotor","aspirato","atmosférico","aspirado","atmosferisch","自然吸気"),QStringLiteral("DDBF5101 — Turbo"),
        QStringLiteral("DDBG5101 — ")+tb("atmosphérique","naturally aspirated","Saugmotor","aspirato","atmosférico","aspirado","atmosferisch","自然吸気"),QStringLiteral("DDBG5101 — Turbo"),
        QStringLiteral("DDBW5101 — ")+tb("atmosphérique","naturally aspirated","Saugmotor","aspirato","atmosférico","aspirado","atmosferisch","自然吸気"),QStringLiteral("DDBW5101 — Turbo"),
        QStringLiteral("DDBK5101 — ")+tb("atmosphérique","naturally aspirated","Saugmotor","aspirato","atmosférico","aspirado","atmosferisch","自然吸気"),QStringLiteral("DDBK5101 — Turbo")};
    if(mapTest){
        bool chosen=false;
        const auto reference=WorkshopInputDialog::getItem(parent,title,
            tb("Branche TestBook 5101 confirmée pour le véhicule réel","Confirmed TestBook 5101 branch for the actual vehicle","Bestätigter TestBook-Zweig 5101 für das Fahrzeug","Ramo TestBook 5101 confermato per il veicolo","Rama TestBook 5101 confirmada para el vehículo","Ramo TestBook 5101 confirmado para o veículo","Bevestigde TestBook-tak 5101 voor het voertuig","実車で確認済みのTestBook 5101分岐"),
            transientReferences,0,false,&chosen);
        if(!chosen||!ready())return;
        transientReference=transientReferences.indexOf(reference);
        if(transientReference<0||transientReference>=transientReferences.size())return;
        if(transientReference>2&&(QMessageBox::question(parent,title,provisionalMapReference,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready()))return;
    }
    const auto instructions=mapTest?
        tb("Véhicule immobilisé, frein serré, point mort ou P, zone ventilée. Moteur au ralenti, pédale relâchée. Après acquisition du ralenti, démarrer la mesure transitoire puis effectuer une brève accélération adaptée au véhicule et relâcher. Ne jamais dépasser le régime autorisé. Le test relève le passage éventuel au-dessus de 3500 tr/min et les pressions reçues, sans commander le moteur.",
           "Secure vehicle, parking brake, neutral or P, ventilated area. Engine idling, pedal released. After idle acquisition, start transient measurement, briefly accelerate within vehicle limits and release. Never exceed permitted engine speed. The test records any crossing of 3500 rpm and received pressures; no engine control.",
           "Fahrzeug sichern, Feststellbremse, Leerlauf oder P, belüftet. Motor im Leerlauf, Pedal loslassen. Nach Leerlaufmessung Übergangsmessung starten, kurz im zulässigen Bereich beschleunigen und loslassen. Zulässige Drehzahl nie überschreiten. Erfasst ggf. über 3500 U/min und empfangene Drücke; keine Motorsteuerung.",
           "Veicolo fermo, freno inserito, folle o P, area ventilata. Motore al minimo, pedale rilasciato. Dopo la misura al minimo avviare il transitorio, accelerare brevemente entro i limiti e rilasciare. Non superare il regime consentito. Rileva eventuali oltre 3500 giri/min e pressioni ricevute, senza comandare il motore.",
           "Vehículo inmóvil, freno aplicado, punto muerto o P, zona ventilada. Motor al ralentí, pedal suelto. Tras medir el ralentí, iniciar transitorio, acelerar brevemente dentro de los límites y soltar. No superar el régimen permitido. Registra el eventual paso de 3500 rpm y las presiones recibidas, sin mandar el motor.",
           "Veículo imobilizado, travão aplicado, ponto morto ou P, zona ventilada. Motor ao ralenti, pedal solto. Após a medição ao ralenti, iniciar transiente, acelerar brevemente dentro dos limites e soltar. Não exceder a rotação permitida. Regista eventual passagem de 3500 rpm e pressões recebidas, sem comandar o motor.",
           "Voertuig stil, parkeerrem, neutraal of P, ventilatie. Motor stationair, pedaal los. Start na stationaire meting de overgangsmeting, accelereer kort binnen de voertuiglimieten en laat los. Overschrijd nooit het toegestane toerental. Registreert eventueel boven 3500 t/min en ontvangen drukken, zonder motorsturing.",
           "車両を固定し駐車ブレーキ、NまたはP、換気を確保。アイドル・ペダル解放。測定後、過渡測定を開始し許容範囲内で短く加速して戻す。許容回転数を超えない。3500 rpm超の有無と受信圧力を記録し、エンジンは制御しない。"):
        tb("Contact mis, véhicule immobilisé. Lecture automatique des températures de liquide, d'air, ambiante et de carburant lorsqu'elles sont reçues, ainsi que des défauts mémorisés interprétables. Une valeur plausible ne certifie pas le circuit.",
           "Ignition on, vehicle stationary. Automatic reading of received coolant, intake air, ambient and fuel temperatures and interpretable stored faults. A plausible value does not certify the circuit.",
           "Zündung ein, Fahrzeug steht. Automatische Ablesung empfangener Kühlmittel-, Ansaugluft-, Umgebungs- und Kraftstofftemperaturen sowie interpretierbarer gespeicherter Fehler. Ein plausibler Wert bestätigt den Stromkreis nicht.",
           "Quadro acceso, veicolo fermo. Lettura automatica delle temperature ricevute di liquido, aria aspirata, ambiente e carburante e dei guasti memorizzati interpretabili. Un valore plausibile non certifica il circuito.",
           "Contacto puesto, vehículo inmóvil. Lectura automática de temperaturas recibidas de refrigerante, aire de admisión, ambiente y combustible y fallos memorizados interpretables. Un valor plausible no certifica el circuito.",
           "Ignição ligada, veículo imobilizado. Leitura automática das temperaturas recebidas do líquido, ar de admissão, ambiente e combustível e falhas memorizadas interpretáveis. Um valor plausível não certifica o circuito.",
           "Contact aan, voertuig stil. Automatische uitlezing van ontvangen koelvloeistof-, inlaatlucht-, omgevings- en brandstoftemperaturen en interpreteerbare opgeslagen fouten. Een aannemelijke waarde certificeert het circuit niet.",
           "イグニッションON、車両停止。受信した冷却水・吸気・外気・燃料温度と解釈可能な記憶故障を自動測定。妥当な値でも回路を保証しない。");
    if(!ready()||QMessageBox::question(parent,title,instructions,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instruction(instructions,&dialog);instruction.setWordWrap(true);layout.addWidget(&instruction);
    QLabel live(QStringLiteral("--"),&dialog);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    QPushButton *start=nullptr,*finish=nullptr;
    TemperatureObservation temperatures;MapTransient map;
    bool active=true,interrupted=false,closedNow=false;
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto began=now();
    const auto abort=[&](){interrupted=true;dialog.reject();};
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    if(mapTest){
        start=buttons.addButton(tb("Démarrer le transitoire","Start transient","Übergang starten","Avvia transitorio","Iniciar transitorio","Iniciar transiente","Overgang starten","過渡測定開始"),QDialogButtonBox::ActionRole);
        finish=buttons.addButton(tb("Terminer","Finish","Beenden","Termina","Finalizar","Terminar","Voltooien","終了"),QDialogButtonBox::ActionRole);
        start->setEnabled(false);finish->setEnabled(false);
        QObject::connect(start,&QPushButton::clicked,&dialog,[&](){if(!ready()||!map.start(now())){abort();return;}start->setEnabled(false);});
        QObject::connect(finish,&QPushButton::clicked,&dialog,[&](){if(!ready()||!closedNow||!map.ready(now())){abort();return;}dialog.accept();});
    }
    const auto receive=[&](const OrdinaryDiagnosticReceipt &r,bool complete){
        if(!active||r.family!=family||r.receivedAt<=began)return;
        if(!ready()||r.modeAtReceipt!=MemsDiagnosticMode::Normal){abort();return;}
        const auto data=complete&&!r.evidence.incompleteReceipt()?&r.data:nullptr;
        if(mapTest){
            const auto a=Mems217::frame80(r.evidence);const auto s=sample(r.evidence,data);
            const bool rpmKnown=Mems217::present(a,2)||data;
            const int rpm=Mems217::present(a,2)?Mems16Na::word(a,1):data?data->engine_rpm:0;
            const bool faultKnown=Mems217::present(a,14)||data;
            closedNow=s.switchValid&&s.idle;
            map.add(rpmKnown&&s.mapValid&&s.switchValid,int(s.map),rpm,closedNow,faultKnown,s.mapStored,r.receivedAt);
            if(map.interrupted)abort();
        }else{
            temperatures.add(temperatureReading(r.evidence,data,true),temperatureReading(r.evidence,data,false),r.receivedAt,
                optionalTemperatureReading(r.evidence,data,false),optionalTemperatureReading(r.evidence,data,true));
            if(temperatures.interrupted)abort();
        }
    };
    QObject::connect(worker,&MEMSInterface::ordinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,true);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::partialOrdinaryDiagnosticReceipt,&dialog,[&](const OrdinaryDiagnosticReceipt &r){receive(r,false);},Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    const auto coolantName=tb("Liquide de refroidissement","Coolant","Kühlmittel","Liquido refrigerante","Refrigerante","Líquido de arrefecimento","Koelvloeistof","冷却水");
    const auto airName=tb("Air d'admission","Intake air","Ansaugluft","Aria aspirata","Aire de admisión","Ar de admissão","Inlaatlucht","吸気");
    const auto ambientName=tb("Température ambiante","Ambient temperature","Umgebungstemperatur","Temperatura ambiente","Temperatura ambiente","Temperatura ambiente","Omgevingstemperatuur","外気温");
    const auto fuelName=tb("Température carburant","Fuel temperature","Kraftstofftemperatur","Temperatura carburante","Temperatura combustible","Temperatura do combustível","Brandstoftemperatuur","燃料温度");
    const auto rangeText=[](const Range &r,const QString &unit){return r.count?QStringLiteral("%1–%2 %3 | n=%4").arg(r.low).arg(r.high).arg(unit).arg(r.count):QStringLiteral("--");};
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();const auto last=mapTest?map.last:temperatures.last;
        if(!ready()||t-began>(mapTest?60000:15000)||(last&&t-last>3000)){abort();return;}
        if(mapTest){
            start->setEnabled(!map.started&&map.idle.count>=3&&closedNow);
            finish->setEnabled(closedNow&&map.ready(t));
            live.setText(QStringLiteral("MAP: %1 | %2 | RPM: %3").arg(rangeText(map.idle,QStringLiteral("kPa")),rangeText(map.pressure,QStringLiteral("kPa")),rangeText(map.rpm,QStringLiteral("rpm"))));
        }else{
            live.setText(coolantName+QStringLiteral(": ")+rangeText(temperatures.coolant,QStringLiteral("°C"))+QStringLiteral("\n")+airName+QStringLiteral(": ")+rangeText(temperatures.air,QStringLiteral("°C"))+
                QStringLiteral("\n")+ambientName+QStringLiteral(": ")+rangeText(temperatures.ambient,QStringLiteral("°C"))+
                QStringLiteral("\n")+fuelName+QStringLiteral(": ")+rangeText(temperatures.fuel,QStringLiteral("°C")));
            if(temperatures.ready(t))dialog.accept();
        }
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&!interrupted&&ready();
    QString details,verdict=tbIncomplete();
    if(mapTest){
        details=QStringLiteral("MAP idle: %1 | transient: %2 | RPM: %3 | DTC: %4").arg(rangeText(map.idle,QStringLiteral("kPa")),rangeText(map.pressure,QStringLiteral("kPa")),rangeText(map.rpm,QStringLiteral("rpm")),map.storedFault?QStringLiteral("1"):map.faultUnknown?QStringLiteral("--"):QStringLiteral("0"));
        if(accepted&&closedNow&&map.ready(now()))verdict=tb("Mesures transitoires reçues. Les limites constructeur propres au véhicule et les pointes internes non transmises ne sont pas certifiées.","Transient readings received. Vehicle-specific OEM limits and untransmitted internal peaks are not certified.","Übergangswerte empfangen. Fahrzeugspezifische Herstellergrenzen und nicht übertragene interne Spitzen sind nicht bestätigt.","Misure transitorie ricevute. Limiti specifici del costruttore e picchi interni non trasmessi non certificati.","Medidas transitorias recibidas. Límites específicos del fabricante y picos internos no transmitidos no certificados.","Medições transientes recebidas. Limites específicos do fabricante e picos internos não transmitidos não certificados.","Overgangswaarden ontvangen. Voertuigspecifieke fabrieksgrenzen en niet-verzonden interne pieken niet gecertificeerd.","過渡値受信。車種別基準値と未送信の内部ピークは未確認。");
        if(mapReference>0){
            details+=QStringLiteral("\n%1: %2–%3 %4").arg(mapReferences.at(mapReference)).arg(referenceLow[mapReference]).arg(referenceHigh[mapReference]).arg(mapReference>12?QStringLiteral("raw"):QStringLiteral("kPa"));
            if(mapReference>12)details+=QStringLiteral("\n")+provisionalMapReference;
            if(accepted&&closedNow&&map.ready(now())&&map.idle.count>=3&&!map.storedFault&&!map.faultUnknown){
                const bool within=map.idle.low>=referenceLow[mapReference]&&map.idle.high<=referenceHigh[mapReference];
                details+=QStringLiteral("\n")+ (within?
                    tb("Toutes les mesures reçues au ralenti sont dans la plage de référence.","All received idle readings are within the reference range.","Alle empfangenen Leerlaufwerte liegen im Referenzbereich.","Tutte le misure al minimo ricevute rientrano nel riferimento.","Todas las medidas recibidas al ralentí están en el intervalo de referencia.","Todas as medições recebidas ao ralenti estão no intervalo de referência.","Alle ontvangen stationaire waarden liggen binnen het referentiebereik.","受信したアイドル値はすべて基準範囲内。"):
                    tb("Au moins une mesure reçue au ralenti est hors de la plage de référence.","At least one received idle reading is outside the reference range.","Mindestens ein empfangener Leerlaufwert liegt außerhalb des Referenzbereichs.","Almeno una misura al minimo ricevuta è fuori riferimento.","Al menos una medida recibida al ralentí está fuera del intervalo de referencia.","Pelo menos uma medição recebida ao ralenti está fora do intervalo de referência.","Minstens één ontvangen stationaire waarde ligt buiten het referentiebereik.","受信アイドル値の少なくとも一つが基準範囲外。"));
            }else{
                details+=QStringLiteral("\n")+tbIncomplete();
            }
        }
        if(transientReference>0){
            // DDBC5101.SS NATASP: 70/25, TURBO: 90/25 kPa.
            // TSG TESTFAILMX/MN require strictly above/below respectively.
            // A missed peak in ordinary polling is not an ECU fault verdict.
            const int upper=(transientReference%2)==1?70:90;
            const int lower=25;
            details+=QStringLiteral("\n%1 | max > %2 | min < %3 %4").arg(transientReferences.at(transientReference)).arg(upper).arg(lower).arg(transientReference>2?QStringLiteral("raw"):QStringLiteral("kPa"));
            if(transientReference>2)details+=QStringLiteral("\n")+provisionalMapReference;
            if(accepted&&closedNow&&map.ready(now())&&map.pressure.count>=3&&!map.storedFault&&!map.faultUnknown){
                const auto observed=tb("Franchissement observé","Crossing observed","Überschreitung beobachtet","Attraversamento osservato","Cruce observado","Cruzamento observado","Grenspassage waargenomen","通過を観測");
                const auto notObserved=tb("Franchissement non observé ; résultat non concluant","Crossing not observed; inconclusive","Grenzpassage nicht beobachtet; nicht schlüssig","Attraversamento non osservato; esito inconcludente","Cruce no observado; resultado no concluyente","Cruzamento não observado; inconclusivo","Grenspassage niet waargenomen; onbeslist","通過未観測・判定不能");
                details+=QStringLiteral("\nMAP max: %1 | min: %2").arg(map.pressure.high>upper?observed:notObserved,map.pressure.low<lower?observed:notObserved);
            }else details+=QStringLiteral("\n")+tbIncomplete();
        }
        const int low=mapReference>0?referenceLow[mapReference]:0;
        const int high=mapReference>0?referenceHigh[mapReference]:0;
        const auto qualified=legacyMapVerdict(map,accepted,closedNow,now(),mapReference,low,high,transientReference);
        if(qualified==LegacyMapVerdict::WithinObservedChecks){
            verdict=tb("Contrôles MAP reçus conformes : plage de ralenti et deux franchissements observés. Ne certifie pas le circuit complet.",
                "Received MAP checks passed: idle range and both observed crossings. Does not certify the full circuit.",
                "Empfangene MAP-Prüfungen bestanden: Leerlaufbereich und beide Grenzübertritte beobachtet. Kein Nachweis des gesamten Stromkreises.",
                "Controlli MAP ricevuti conformi: intervallo minimo e due attraversamenti osservati. Non certifica tutto il circuito.",
                "Controles MAP recibidos conformes: intervalo de ralentí y ambos cruces observados. No certifica todo el circuito.",
                "Controlos MAP recebidos conformes: intervalo de ralenti e dois cruzamentos observados. Não certifica todo o circuito.",
                "Ontvangen MAP-controles geslaagd: stationair bereik en beide grenspassages waargenomen. Geen bewijs voor het hele circuit.",
                "受信MAP点検適合：アイドル範囲と上下閾値通過を確認。回路全体の保証ではない。");
        }
        workshopVerdict(QStringLiteral("legacy"),4,
            qualified==LegacyMapVerdict::WithinObservedChecks?WorkshopState::Conform:
            qualified==LegacyMapVerdict::OutsideIdleReference?WorkshopState::Fault:WorkshopState::Incomplete,QString());
    }else{
        const auto sensorText=[&](const Range &r,unsigned missing,unsigned invalid,unsigned dtc){
            const auto fault=r.stored?tb("Défaut mémorisé reçu","Stored fault received","Gespeicherter Fehler empfangen","Guasto memorizzato ricevuto","Fallo memorizado recibido","Falha memorizada recebida","Opgeslagen fout ontvangen","記憶故障受信"):
                dtc==temperatures.receipts?tb("Aucun défaut mémorisé reçu","No stored fault received","Kein gespeicherter Fehler empfangen","Nessun guasto memorizzato ricevuto","Sin fallo memorizado recibido","Sem falha memorizada recebida","Geen opgeslagen fout ontvangen","記憶故障受信なし"):QStringLiteral("DTC --");
            return rangeText(r,QStringLiteral("°C"))+QStringLiteral(" | ")+fault+QStringLiteral(" | ")+tb("Absentes","Missing","Fehlend","Mancanti","Ausentes","Ausentes","Ontbrekend","欠落")+QStringLiteral("=%1 | ").arg(missing)+tb("Non plausibles","Implausible","Unplausibel","Non plausibili","No plausibles","Não plausíveis","Onaannemelijk","不妥当")+QStringLiteral("=%1").arg(invalid);
        };
        details=coolantName+QStringLiteral(": ")+sensorText(temperatures.coolant,temperatures.coolantMissing,temperatures.coolantInvalid,temperatures.coolantDtc)+QStringLiteral("\n")+airName+QStringLiteral(": ")+sensorText(temperatures.air,temperatures.airMissing,temperatures.airInvalid,temperatures.airDtc);
        const auto optionalText=[&](const Range &r,const Range &raw,unsigned missing,unsigned invalid,unsigned unused,unsigned dtc){
            return sensorText(r,missing,invalid,dtc)+QStringLiteral(" | ")+
                tb("Non utilisés","Not used","Nicht verwendet","Non usati","No utilizados","Não utilizados","Niet gebruikt","未使用")+QStringLiteral("=%1 | ").arg(unused)+
                rangeText(raw,QStringLiteral("raw"));
        };
        details+=QStringLiteral("\n")+ambientName+QStringLiteral(": ")+optionalText(temperatures.ambient,temperatures.ambientRaw,temperatures.ambientMissing,temperatures.ambientInvalid,temperatures.ambientUnused,temperatures.ambientDtc)+
            QStringLiteral("\n")+fuelName+QStringLiteral(": ")+optionalText(temperatures.fuel,temperatures.fuelRaw,temperatures.fuelMissing,temperatures.fuelInvalid,temperatures.fuelUnused,temperatures.fuelDtc);
        if(accepted&&temperatures.ready(now())&&(temperatures.coolant.count||temperatures.air.count||temperatures.ambient.count||temperatures.fuel.count||temperatures.coolantDtc||temperatures.airDtc||temperatures.fuelDtc))verdict=tb("Contrôle des données reçues terminé ; le résultat ne certifie pas les circuits.","Received data check complete; result does not certify circuits.","Empfangsdatenprüfung beendet; Ergebnis bestätigt die Stromkreise nicht.","Controllo dati ricevuti terminato; il risultato non certifica i circuiti.","Control de datos recibidos terminado; no certifica los circuitos.","Controlo dos dados recebidos concluído; não certifica os circuitos.","Controle van ontvangen gegevens voltooid; certificeert de circuits niet.","受信データ確認完了。回路を保証しない。");
    }
    if(!mapTest&&!warmReference.isEmpty()){
        // CHECKENGINETYPE EngineWarm = 88 in all five cards (lots 134–135).
        details+=QStringLiteral("\n%1 | EngineWarm (SML): 88").arg(warmReference);
        const auto referenceMessage=tb("Cible indicative de mise en température (88 °C supposés). Ne certifie ni la sonde ni le thermostat.","Indicative warm-up target (88 °C assumed). Does not certify the sensor or thermostat.","Orientierender Warmlaufwert (88 °C angenommen). Bestätigt weder Sensor noch Thermostat.","Obiettivo indicativo di riscaldamento (88 °C presunti). Non certifica sensore o termostato.","Objetivo orientativo de calentamiento (88 °C supuestos). No certifica sensor ni termostato.","Alvo indicativo de aquecimento (88 °C presumidos). Não certifica sensor nem termóstato.","Indicatieve opwarmwaarde (88 °C aangenomen). Bewijst sensor noch thermostaat.","参考暖機目標（88 °Cと仮定）。センサーやサーモスタットの合格は未確認。");
        details+=QStringLiteral("\n")+referenceMessage;
        if(accepted&&temperatures.coolant.count>=3&&!temperatures.coolant.stored&&temperatures.coolantMissing==0&&temperatures.coolantInvalid==0&&temperatures.coolantDtc==temperatures.receipts){
            details+=QStringLiteral("\nΔ coolant min/max: %1 / %2 °C").arg(temperatures.coolant.low-88).arg(temperatures.coolant.high-88);
        }else details+=QStringLiteral("\n")+tbIncomplete();
    }
    EcuCommunicationLog::note(QStringLiteral("%1 family=%2 accepted=%3 ").arg(mapTest?QStringLiteral("DDBC5101 observation"):QStringLiteral("DDBC5301 observation")).arg(int(family)).arg(accepted?1:0)+details);
    if(accepted||interrupted)workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+details);
}
template<typename Fresh>
static void runMems3Observation(QWidget *parent,MEMSInterface *worker,const QString &title,unsigned id,Fresh fresh)
{
    using namespace Mems222;
    if(!worker||!worker->isConnected()||worker->ecuFamily()!=MemsEcuFamily::Mems3||!fresh())return;
    const auto origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems3&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&fresh();};
    const auto instructions=tb("Contact mis, véhicule immobilisé. Lecture automatique de mesures réellement reçues. Aucun actionneur commandé. Les limites constructeur et l'état électrique des circuits ne sont pas certifiés.",
        "Ignition on, vehicle stationary. Automatic reading of actual received measurements. No actuator command. OEM limits and electrical circuit condition not certified.",
        "Zündung ein, Fahrzeug steht. Automatische Ablesung tatsächlich empfangener Messwerte. Keine Stellgliedsteuerung. Herstellergrenzen und Schaltungszustand nicht bestätigt.",
        "Quadro acceso, veicolo fermo. Lettura automatica dei valori realmente ricevuti. Nessun comando attuatore. Limiti costruttore e stato elettrico non certificati.",
        "Contacto puesto, vehículo inmóvil. Lectura automática de medidas realmente recibidas. Sin mando de actuadores. Límites del fabricante y estado eléctrico no certificados.",
        "Ignição ligada, veículo imobilizado. Leitura automática de medidas efetivamente recebidas. Sem comando de atuadores. Limites do fabricante e estado elétrico não certificados.",
        "Contact aan, voertuig stil. Automatische uitlezing van werkelijk ontvangen metingen. Geen actuatorkommando. Fabrieksgrenzen en elektrische toestand niet gecertificeerd.",
        "イグニッションON、車両停止。実受信測定値を自動取得。アクチュエータ指令なし。メーカー基準と回路状態は未確認。");
    if(!ready()||QMessageBox::question(parent,title,instructions,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    const bool mapTest=id==0x06,temperatureTest=id==0x00,lambdaTest=id==0x0a,idleDeviationTest=id==0x21;
    if(!temperatureTest&&!mapTest&&!lambdaTest&&!idleDeviationTest&&id!=0x0b)return;
    const int fieldCount=idleDeviationTest?1:(temperatureTest||mapTest)?3:2;
    const QString block=QStringLiteral("%1").arg(id,2,16,QLatin1Char('0')).toUpper();
    QString keys[3]={mapTest?QStringLiteral("map_kpa"):QStringLiteral("coolant_c"),mapTest?QStringLiteral("throttle_mv"):QStringLiteral("oil_c"),mapTest?QStringLiteral("rpm"):QStringLiteral("intake_c")};
    QString names[3]={
        mapTest?QStringLiteral("MAP"):tb("Liquide de refroidissement","Coolant","Kühlmittel","Liquido refrigerante","Refrigerante","Líquido de arrefecimento","Koelvloeistof","冷却水"),
        mapTest?tb("Papillon","Throttle","Drosselklappe","Farfalla","Mariposa","Borboleta","Gasklep","スロットル"):tb("Huile","Oil","Öl","Olio","Aceite","Óleo","Olie","油温"),
        mapTest?QStringLiteral("RPM"):tb("Air d'admission","Intake air","Ansaugluft","Aria aspirata","Aire de admisión","Ar de admissão","Inlaatlucht","吸気")};
    int offsets[3]={2,mapTest?8:6,10};
    if(lambdaTest){
        keys[0]=QStringLiteral("lambda_feedback_percent");keys[1]=QStringLiteral("lambda_mv");
        names[0]=tb("Correction lambda","Lambda feedback","Lambdakorrektur","Correzione lambda","Corrección lambda","Correção lambda","Lambdacorrectie","ラムダ補正");
        names[1]=tb("Tension lambda","Lambda voltage","Lambdaspannung","Tensione lambda","Tensión lambda","Tensão lambda","Lambdaspanning","ラムダ電圧");
        offsets[1]=4;
    }else if(id==0x0b){
        keys[0]=QStringLiteral("coil1_us");keys[1]=QStringLiteral("coil2_us");
        names[0]=tb("Bobine 1","Coil 1","Zündspule 1","Bobina 1","Bobina 1","Bobina 1","Bobine 1","コイル1");
        names[1]=tb("Bobine 2","Coil 2","Zündspule 2","Bobina 2","Bobina 2","Bobina 2","Bobine 2","コイル2");
        offsets[1]=4;
    }else if(idleDeviationTest){
        keys[0]=QStringLiteral("rpm_deviation_raw");
        names[0]=tb("Écart de régime — mot brut (signe et unité non établis)","Engine speed deviation — raw word (sign and unit not established)","Drehzahlabweichung — Rohwort (Vorzeichen und Einheit nicht nachgewiesen)","Scostamento regime — parola grezza (segno e unità non stabiliti)","Desviación de régimen — palabra bruta (signo y unidad no establecidos)","Desvio de rotação — palavra bruta (sinal e unidade não estabelecidos)","Toerentalafwijking — ruw woord (teken en eenheid niet vastgesteld)","回転数偏差 — 生ワード（符号・単位未確定）");
    }
    StructuredRange ranges[3],packets;
    const auto baseline=worker->mems2jValues().value(QStringLiteral("_measurement_packets_sequence")).toMap().value(block).toULongLong();
    packets.begin(baseline);for(auto &range:ranges)range.begin(baseline);
    QDialog dialog(parent);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instruction(instructions,&dialog);instruction.setWordWrap(true);layout.addWidget(&instruction);
    QLabel live(QStringLiteral("--"),&dialog);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const auto began=now();
    bool active=true,interrupted=false;
    const auto abort=[&](){interrupted=true;dialog.reject();};
    QObject::connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&dialog,[&](const QVariantMap &values,const QString &family,const QStringList &){
        if(!active||family!=QStringLiteral("MEMS3"))return;
        if(!ready()||values.value(QStringLiteral("_terminal_receipt")).toBool()){abort();return;}
        const auto seq=values.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(block).toULongLong();
        const auto at=values.value(QStringLiteral("_measurement_packets_at")).toMap().value(block).toLongLong();
        if(seq<=packets.sequence||at<=began)return;
        if(!values.value(QStringLiteral("_measurement_block_available")).toMap().value(block).toBool())return;
        const auto p=values.value(QStringLiteral("_measurement_packets")).toMap().value(block).toByteArray();
        if(p.size()<4||quint8(p.at(0))!=0x61u||quint8(p.at(1))!=id)return;
        packets.add(0,seq,at);if(packets.interrupted){abort();return;}
        for(int i=0;i<fieldCount;++i){
            const auto &key=keys[i];const int offset=offsets[i];
            if(p.size()<offset+2||MemsStructuredSample::fieldReceiptSequence(values,key)!=seq||
                values.value(QStringLiteral("_measurement_sources")).toMap().value(key).toUInt()!=id||
                !values.value(QStringLiteral("_measurement_available")).toMap().value(key).toBool())continue;
            const unsigned word=(unsigned(quint8(p.at(offset)))<<8)|unsigned(quint8(p.at(offset+1)));
            ranges[i].add(word,seq,at);if(ranges[i].interrupted){abort();return;}
        }
    },Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    QObject::connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    const auto details=[&](){
        QStringList result;
        for(int i=0;i<fieldCount;++i){
            const auto &range=ranges[i].raw;
            const auto value=[&](int n){return temperatureTest?mems3Temperature(unsigned(n)):(mapTest||lambdaTest)&&i==0?double(n)/100.0:double(n);};
            const auto unit=temperatureTest?QStringLiteral("°C"):mapTest?(i==0?QStringLiteral("kPa"):i==1?QStringLiteral("mV"):QStringLiteral("rpm")):lambdaTest?(i==0?QStringLiteral("%"):QStringLiteral("mV")):idleDeviationTest?QString():QStringLiteral("µs");
            const int precision=temperatureTest?1:(mapTest||lambdaTest)&&i==0?2:0;
            const auto line=range.count?QStringLiteral("%1–%2 %3 | n=%4/%5").arg(value(range.low),0,'f',precision).arg(value(range.high),0,'f',precision).arg(unit).arg(range.count).arg(packets.raw.count):QStringLiteral("--");
            result<<names[i]+QStringLiteral(": ")+line;
        }
        return result.join(QLatin1Char('\n'));
    };
    QTimer timer;timer.setInterval(100);
    QObject::connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()||t-began>15000||(packets.last&&t-packets.last>3000)){abort();return;}
        live.setText(details());
        if(packets.ready(t)&&(!idleDeviationTest||ranges[0].ready(t)))dialog.accept();
    });
    timer.start();const int outcome=dialog.exec();active=false;timer.stop();
    const bool accepted=outcome==QDialog::Accepted&&!interrupted&&ready()&&packets.ready(now())&&(!idleDeviationTest||ranges[0].ready(now()));
    const auto verdict=accepted?tb("Acquisition terminée. Les valeurs absentes ne sont pas remplacées ; aucun verdict constructeur.","Acquisition complete. Missing values are not substituted; no OEM verdict.","Erfassung beendet. Fehlende Werte werden nicht ersetzt; kein Herstellerurteil.","Acquisizione terminata. Valori mancanti non sostituiti; nessun verdetto costruttore.","Adquisición terminada. Los valores ausentes no se sustituyen; sin veredicto del fabricante.","Aquisição concluída. Valores ausentes não substituídos; sem veredito do fabricante.","Acquisitie voltooid. Ontbrekende waarden niet vervangen; geen fabrieksoordeel.","取得完了。欠落値は補完しない。メーカー判定なし。"):tbIncomplete();
    EcuCommunicationLog::note(QStringLiteral("MEMS3 61/%1 observation accepted=%2 ").arg(block).arg(accepted?1:0)+details());
    if(accepted||interrupted)workshopInformation(parent,title,verdict+QStringLiteral("\n\n")+details());
}
static bool testBookLastPost(QWidget *parent,const QString &title,const QString &origin,const QString &card);
static QString testBookPowerIsolationReminder()
{
    return tb("Couper et isoler l’alimentation avant tout rebranchement.",
        "Isolate power before reconnecting.",
        "Vor Wiederanschließen Versorgung trennen.",
        "Isolare alimentazione prima di ricollegare.",
        "Aislar alimentación antes de reconectar.",
        "Isolar alimentação antes de ligar.",
        "Isoleer voeding vóór aansluiten.",
        "再接続前に電源を遮断・分離。");
}

static void runTestBookStepperCircuit(QWidget *parent,const QString &choice,const QString &origin)
{
    // DDBR9200 LASTTEST: external measurement only. Disconnection of
    // the ECU is expected; never request a diagnostic command here.
    // Keep the initiating session even if a corrective dialogue outlives it.
    if(QMessageBox::question(parent,choice,tb("Moteur arrêté, véhicule immobilisé. Identifier les broches sur le schéma exact du véhicule. Couper et isoler l’alimentation avant de débrancher le calculateur et le moteur pas-à-pas. Ne lancer aucune commande ECU.","Engine stopped, vehicle stationary. Identify pins using the exact vehicle wiring diagram. Switch off and isolate power before unplugging the ECU and stepper. Do not send ECU commands.","Motor aus, Fahrzeug steht. Pins anhand des passenden Schaltplans bestimmen. Vor Abstecken von ECU und Schrittmotor Stromversorgung abschalten und trennen. Keine ECU-Befehle senden.","Motore spento, veicolo fermo. Identificare i pin sullo schema esatto. Isolare l’alimentazione prima di scollegare centralina e motorino. Non inviare comandi ECU.","Motor parado, vehículo inmóvil. Identificar pines según el esquema exacto. Cortar y aislar alimentación antes de desconectar ECU y motor. No enviar órdenes ECU.","Motor parado, veículo imobilizado. Identificar pinos no esquema exato. Isolar alimentação antes de desligar ECU e motor. Não enviar comandos ECU.","Motor uit, voertuig stil. Identificeer pinnen volgens het juiste schema. Isoleer voeding vóór loskoppelen van ECU en stappenmotor. Geen ECU-opdrachten sturen.","エンジン停止、車両固定。正確な配線図で端子を確認。ECUとステッパーを外す前に電源を遮断・分離。ECUコマンドは送信しない。"),QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok)return;
    QVariantMap report;
    bool ok=false,cancelled=false;
    const QStringList voltageOptions{tb("Non vérifié","Not checked","Nicht geprüft","Non verificato","No comprobado","Não verificado","Niet gecontroleerd","未確認"),tb("Saisir la tension mesurée (V)","Enter measured voltage (V)","Gemessene Spannung eingeben (V)","Inserire tensione misurata (V)","Introducir tensión medida (V)","Introduzir tensão medida (V)","Gemeten spanning invoeren (V)","実測電圧を入力（V）")};
    const auto voltageChoice=WorkshopInputDialog::getItem(parent,choice,tb("ECU et moteur pas-à-pas débranchés : uniquement si le schéma le permet, rétablir l’alimentation et mesurer au voltmètre la broche d’alimentation identifiée par rapport à la masse. Référence nominale TestBook : 12 V. Aucune tolérance documentée.","ECU and stepper unplugged: only if the diagram permits, restore power and measure the identified supply pin to ground with a voltmeter. TestBook nominal reference: 12 V. No documented tolerance.","ECU und Schrittmotor abgesteckt: nur wenn der Schaltplan es erlaubt, Versorgung wieder einschalten und Versorgungspin gegen Masse messen. TestBook-Nennwert: 12 V. Keine dokumentierte Toleranz.","ECU e motorino scollegati: solo se lo schema lo consente, ripristinare alimentazione e misurare il pin di alimentazione verso massa. Riferimento nominale: 12 V. Tolleranza non documentata.","ECU y motor desconectados: solo si el esquema lo permite, restablecer alimentación y medir el pin de alimentación respecto a masa. Referencia nominal: 12 V. Sin tolerancia documentada.","ECU e motor desligados: só se o esquema permitir, restabelecer alimentação e medir pino de alimentação à massa. Referência nominal: 12 V. Sem tolerância documentada.","ECU en stappenmotor los: herstel voeding alleen indien het schema dit toestaat en meet de voedingspin naar massa. Nominaal: 12 V. Geen gedocumenteerde tolerantie.","ECUとステッパーを外した状態で、配線図が許す場合のみ通電し、電源端子とアース間を電圧測定。公称12 V。許容差の資料なし。"),voltageOptions,0,false,&ok);
    if(!ok)cancelled=true;
    else if(voltageChoice==voltageOptions.at(1)){
        const double voltage=WorkshopInputDialog::getDouble(parent,choice,voltageOptions.at(1),0,-100,100,3,&ok);
        if(ok)report.insert(QStringLiteral("supply_measured_v"),voltage);
        else cancelled=true;
    }
    if(!cancelled){
        const QStringList options{tb("Non vérifié","Not checked","Nicht geprüft","Non verificato","No comprobado","Não verificado","Niet gecontroleerd","未確認"),tb("Tous contrôlés, conformes selon le schéma","All checked, correct according to diagram","Alle geprüft, laut Schaltplan in Ordnung","Tutti verificati, conformi allo schema","Todos comprobados, conformes al esquema","Todos verificados, conformes ao esquema","Alle gecontroleerd, volgens schema in orde","全て確認、配線図に適合"),tb("Anomalie constatée","Fault found","Fehler festgestellt","Anomalia rilevata","Anomalía detectada","Anomalia detetada","Afwijking gevonden","異常あり")};
        const auto response=WorkshopInputDialog::getItem(parent,choice,tb("Couper et isoler de nouveau l’alimentation. Vérifier l’absence de tension avant l’ohmmètre. Contrôler la continuité de tous les autres fils entre le connecteur du moteur pas-à-pas et le connecteur ECU selon le schéma.","Switch off and isolate power again. Verify absence of voltage before using an ohmmeter. Check continuity of all remaining wires between stepper and ECU connectors according to the diagram.","Versorgung erneut abschalten und trennen. Vor Ohmmessung Spannungsfreiheit prüfen. Durchgang aller übrigen Leitungen zwischen Schrittmotor- und ECU-Stecker laut Schaltplan prüfen.","Isolare di nuovo l’alimentazione. Verificare assenza di tensione prima dell’ohmmetro. Controllare continuità degli altri fili tra connettori motorino e ECU secondo schema.","Volver a cortar y aislar alimentación. Verificar ausencia de tensión antes del ohmímetro. Comprobar continuidad de todos los otros cables entre conectores del motor y ECU según esquema.","Isolar novamente alimentação. Verificar ausência de tensão antes do ohmímetro. Verificar continuidade dos restantes fios entre fichas do motor e ECU segundo esquema.","Isoleer voeding opnieuw. Controleer spanningsloosheid vóór ohmmetergebruik. Controleer continuïteit van alle overige draden tussen motor- en ECU-stekker volgens schema.","再度電源を遮断・分離。抵抗測定前に無電圧を確認。配線図に従い残りの全配線の導通をステッパーとECUのコネクター間で確認。"),options,0,false,&ok);
        if(ok&&options.contains(response)){
            const QStringList codes{QStringLiteral("unchecked"),QStringLiteral("pass_external"),QStringLiteral("fault_external")};
            report.insert(QStringLiteral("continuity"),codes.at(options.indexOf(response)));
        }else cancelled=true;
    }
    report.insert(QStringLiteral("cancelled"),cancelled);
    report.insert(QStringLiteral("nominal_supply_v"),12);
    if(!origin.isEmpty()&&EcuCommunicationLog::currentPath()==origin)
        EcuCommunicationLog::note(QStringLiteral("DDBR9200 LASTTEST external ")+
            QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
    if(cancelled){
        workshopInformation(parent,choice,testBookPowerIsolationReminder());
        return;
    }
    // ISO0008 DDBR9200 LASTTEST calls LASTPOST. The shared guide remains
    // external and cancellable; retain the initiating session for both reports.
    if(!testBookLastPost(parent,choice,origin,QStringLiteral("DDBR9200")))return;
    workshopInformation(parent,choice,tb("Couper et isoler l’alimentation avant tout rebranchement. Si le faisceau et les connecteurs sont confirmés conformes, TestBook préconise un contrôle par substitution avec des composants compatibles connus fonctionnels (moteur pas-à-pas, puis ECU). Aucun verdict automatique ni remplacement commandé par le logiciel.","Isolate power before reconnecting. If wiring and connectors are confirmed sound, TestBook suggests checking by substitution with compatible known-good components (stepper, then ECU). No automatic verdict or software-commanded replacement.","Vor Wiederanschließen Versorgung trennen. Bei bestätigtem intaktem Kabelbaum und Steckern empfiehlt TestBook den Vergleich mit passenden funktionsfähigen Teilen (Schrittmotor, dann ECU). Kein automatisches Urteil oder softwaregesteuerter Austausch.","Isolare alimentazione prima di ricollegare. Se cablaggio e connettori sono confermati integri, TestBook suggerisce confronto con componenti compatibili funzionanti (motorino, poi ECU). Nessun verdetto o sostituzione automatica.","Aislar alimentación antes de reconectar. Si cableado y conectores están confirmados correctos, TestBook propone sustitución de comprobación con componentes compatibles conocidos (motor, luego ECU). Sin veredicto ni sustitución automática.","Isolar alimentação antes de ligar. Se cablagem e fichas estiverem confirmadas em bom estado, TestBook sugere substituição de teste por componentes compatíveis funcionais (motor, depois ECU). Sem veredito ou substituição automática.","Isoleer voeding vóór aansluiten. Als bedrading en stekkers aantoonbaar goed zijn, adviseert TestBook vergelijking met passende werkende onderdelen (stappenmotor, daarna ECU). Geen automatisch oordeel of vervanging.","再接続前に電源を遮断・分離。配線とコネクターが正常と確認できた場合、TestBookは適合する正常部品（ステッパー、次にECU）での比較を推奨。自動判定・交換なし。"));
}
QString DiagnosticPanel::workshopTitle(){return tb("Tests atelier","Workshop tests","Werkstatttests","Test di officina","Pruebas de taller","Testes de oficina","Werkplaatstests","整備テスト");}
QStringList DiagnosticPanel::workshopCatalog(const QString &group)
{
    if(group==QStringLiteral("3"))return {
                tb("Test potentiomètre papillon","Throttle potentiometer test","Drosselklappenpotentiometer-Test","Test potenziometro farfalla","Prueba potenciómetro mariposa","Teste potenciómetro borboleta","Gaskleppotentiometertest","スロットルポテンショメータテスト"),
                tb("Contrôle des températures","Temperature check","Temperaturprüfung","Controllo temperature","Comprobación de temperaturas","Verificação de temperaturas","Temperatuurcontrole","温度確認")+QStringLiteral(" — 61/00"),
                tb("Contrôle de la pression MAP","MAP pressure check","MAP-Druckprüfung","Controllo pressione MAP","Comprobación presión MAP","Verificação pressão MAP","MAP-drukcontrole","MAP圧力確認")+QStringLiteral(" — 61/06"),
                tb("Contrôle des mesures lambda","Lambda measurement check","Lambdamesswerte prüfen","Controllo misure lambda","Comprobación de medidas lambda","Verificação das medições lambda","Lambdametingen controleren","ラムダ測定値確認")+QStringLiteral(" — 61/0A"),
                tb("Contrôle des durées de charge des bobines","Coil charge duration check","Zündspulenladezeit prüfen","Controllo durata carica bobine","Comprobación de duración de carga de bobinas","Verificação da duração de carga das bobinas","Bobinelaadtijden controleren","コイル充電時間確認")+QStringLiteral(" — 61/0B"),
                tb("Contrôle de l’écart de régime brut","Raw engine speed deviation check","Rohwert der Drehzahlabweichung prüfen","Controllo scostamento regime grezzo","Comprobación de desviación de régimen bruta","Verificação do desvio de rotação bruto","Ruwe toerentalafwijking controleren","回転数偏差の生値確認")+QStringLiteral(" — 61/21")};
    if(group==QStringLiteral("legacy"))return {
                tb("Test potentiomètre papillon","Throttle potentiometer test","Drosselklappenpotentiometer-Test","Test potenziometro farfalla","Prueba potenciómetro mariposa","Teste potenciómetro borboleta","Gaskleppotentiometertest","スロットルポテンショメータテスト"),
                tb("Test batterie","Battery test","Batterietest","Test batteria","Prueba batería","Teste bateria","Accutest","バッテリーテスト")+QStringLiteral(" — DDBC3907"),
                tb("Contrôle du contacteur P/N","P/N switch check","P/N-Schalterprüfung","Controllo interruttore P/N","Comprobación del interruptor P/N","Verificação do interruptor P/N","P/N-schakelaarcontrole","P/Nスイッチ点検")+QStringLiteral(" — DDBC5703"),
                tb("Test sondes de température","Temperature sensor test","Temperatursensortest","Test sensori temperatura","Prueba sensores temperatura","Teste sensores temperatura","Temperatuursensortest","温度センサー点検")+QStringLiteral(" — DDBC5301"),
                tb("Test MAP","MAP test","MAP-Test","Test MAP","Prueba MAP","Teste MAP","MAP-test","MAP テスト")+QStringLiteral(" — DDBC5101"),
                tb("Contrôle actif du pas-à-pas sans dérivation","Active non-bypass stepper check","Aktive Schrittmotorprüfung ohne Bypass","Controllo attivo motorino senza bypass","Control activo motor paso a paso sin derivación","Controlo ativo motor passo a passo sem derivação","Actieve stappenmotorcontrole zonder bypass","バイパスなしステッパー能動点検"),
                tb("Test température après effacement des défauts","Temperature test after fault clearing","Temperaturtest nach Fehlerlöschung","Test temperatura dopo cancellazione guasti","Prueba temperatura tras borrar fallos","Teste temperatura após apagar erros","Temperatuurtest na foutwissen","故障消去後温度テスト")+QStringLiteral(" — DAVP0011"),
                tb("Test sonde lambda","Oxygen sensor test","Lambdasondentest","Test sonda lambda","Prueba sonda lambda","Teste sonda lambda","Lambdasondetest","酸素センサーテスト")+QStringLiteral(" — 7D"),
                tb("Test du signal vilebrequin","Crankshaft signal test","Kurbelwellensignaltest","Test segnale albero motore","Prueba señal cigüeñal","Teste sinal cambota","Krukassignaaltest","クランク信号テスト")+QStringLiteral(" — 80"),
                tb("Test du commutateur de climatisation","A/C switch test","Klimaanlagenschalterprüfung","Test interruttore climatizzatore","Prueba del interruptor del aire acondicionado","Teste do interruptor do ar condicionado","Aircoschakelaartest","エアコンスイッチテスト")+QStringLiteral(" — DDBC5702"),
                tb("Contrôle de la régulation lambda","Lambda regulation check","Lambdaregelungsprüfung","Controllo regolazione lambda","Comprobación de regulación lambda","Verificação da regulação lambda","Lambdaregelingscontrole","ラムダ制御点検")+QStringLiteral(" — DDBC5405"),
                tb("Contrôle du ralenti et du pas-à-pas","Idle and stepper check","Leerlauf- und Schrittmotorprüfung","Controllo minimo e motorino passo-passo","Comprobación de ralentí y motor paso a paso","Verificação do ralenti e motor passo a passo","Stationair- en stappenmotorcontrole","アイドル・ステッパー点検")+QStringLiteral(" — DDBC5201"),
                tb("Contrôle du contact et de la réponse ECM","Ignition and ECM response check","Zündungs- und ECM-Antwortprüfung","Controllo quadro e risposta ECM","Control de contacto y respuesta ECM","Controlo da ignição e resposta ECM","Contact- en ECM-antwoordcontrole","点火・ECM応答点検")+QStringLiteral(" — DDBC4702"),
                tb("Observation du témoin moteur","Engine warning lamp observation","Motorkontrollleuchte beobachten","Osservazione spia motore","Observación del testigo motor","Observação da luz do motor","Motorstoringslamp observeren","エンジン警告灯観察")+QStringLiteral(" — DDBC5922"),
                tb("Test collectif des injecteurs","Collective injector test","Sammeltest Injektoren","Test collettivo iniettori","Prueba colectiva de inyectores","Teste coletivo de injetores","Gezamenlijke injectortest","インジェクター一括テスト")+QStringLiteral(" — DDBC4101"),
                tb("Courant des actionneurs (pince externe)","Actuator current (external clamp)","Stellgliedstrom (externe Zange)","Corrente attuatori (pinza esterna)","Corriente de actuadores (pinza externa)","Corrente dos atuadores (pinça externa)","Actuatorstroom (externe tang)","アクチュエータ電流（外部クランプ）")+QStringLiteral(" — DDBC6901"),
                tb("Réglage de la position à chaud","Hot idle position adjustment","Warmleerlaufposition einstellen","Regolazione posizione a caldo","Ajuste de posición en caliente","Ajuste da posição a quente","Warme stationairpositie afstellen","暖機アイドル位置調整")+QStringLiteral(" — DDBC5921"),
                tb("Test actif des témoins","Active warning lamp test","Aktiver Warnleuchtentest","Test attivo spie","Prueba activa de testigos","Teste ativo de luzes","Actieve waarschuwingslamptest","警告灯アクティブテスト")+QStringLiteral(" — DDBC5922"),
                tb("Mise en température moteur","Engine warm-up","Motorwarmlauf","Riscaldamento motore","Calentamiento del motor","Aquecimento do motor","Motor opwarmen","エンジン暖機")+QStringLiteral(" — DDBC4301"),
                tb("Test actif des actionneurs","Active actuator test","Aktiver Stellgliedtest","Test attivo attuatori","Prueba activa de actuadores","Teste ativo de atuadores","Actieve actuatortest","アクチュエータ能動テスト")+QStringLiteral(" — DDBC4601"),
                tb("Diagnostic guidé : sélection manuelle","Guided diagnostics: manual selection","Geführte Diagnose: manuelle Auswahl","Diagnosi guidata: selezione manuale","Diagnóstico guiado: selección manual","Diagnóstico guiado: seleção manual","Begeleide diagnose: handmatige selectie","ガイド診断：手動選択")+QStringLiteral(" — DDBC2906"),
                tb("Références constructeur par motorisation","Manufacturer references by engine","Herstellerreferenzen nach Motor","Riferimenti costruttore per motore","Referencias del fabricante por motor","Referências do fabricante por motor","Fabrieksreferenties per motor","エンジン別メーカー基準")+QStringLiteral(" — DDBC/F/G/W/K3902"),
                tb("Observation moteur tournant","Running engine observation","Motorlaufbeobachtung","Osservazione motore in moto","Observación motor en marcha","Observação motor em funcionamento","Motorloopwaarneming","エンジン運転観察")+QStringLiteral(" — DDBC3906"),
                tb("Contrôle des réceptions de communication","Communication receipt check","Kommunikationsempfang prüfen","Controllo ricezioni comunicazione","Comprobación de recepciones de comunicación","Verificação de receções de comunicação","Communicatieontvangst controleren","通信受信点検")+QStringLiteral(" — DDBC3904"),
                tb("Observation de la jauge de température","Temperature gauge observation","Temperaturanzeige beobachten","Osservazione indicatore temperatura","Observación indicador temperatura","Observação indicador temperatura","Temperatuurmeter observeren","温度計観察")+QStringLiteral(" — DDBC5901"),
                tb("Contrôle préalable moteur arrêté et tension","Precheck: stopped engine and voltage","Vorprüfung: Motor aus und Spannung","Precontrollo motore fermo e tensione","Control previo motor parado y tensión","Pré-verificação motor parado e tensão","Voorcontrole motor uit en spanning","事前点検：停止と電圧")+QStringLiteral(" — DDBC3903"),
                tb("Observation des conditions de ralenti","Idle condition observation","Leerlaufbedingungen beobachten","Osservazione condizioni minimo","Observación condiciones de ralentí","Observação condições de ralenti","Stationaire omstandigheden observeren","アイドル条件観察")+QStringLiteral(" — DDBC4701")};
    if(group==QStringLiteral("2J"))return {
        tb("Test MAP","MAP test","MAP-Test","Test MAP","Prueba MAP","Teste MAP","MAP-test","MAP テスト")+QStringLiteral(" — DDBR5101"),
        tb("Test potentiomètre papillon","Throttle potentiometer test","Drosselklappenpotentiometer-Test","Test potenziometro farfalla","Prueba potenciómetro mariposa","Teste potenciómetro borboleta","Gaskleppotentiometertest","スロットルポテンショメータテスト")+QStringLiteral(" — DDBR5704"),
        tb("Test circuit capteur vilebrequin","Crankshaft sensor circuit test","Kurbelwellensensor-Stromkreistest","Test circuito sensore albero motore","Prueba circuito sensor cigüeñal","Teste circuito sensor cambota","Krukassensorcircuittest","クランク角センサー回路テスト")+QStringLiteral(" — DDBR5305"),
        tb("Autotest ECM","ECM self-test","ECM-Selbsttest","Autotest ECM","Autoprueba ECM","Autoteste ECM","ECM-zelftest","ECM 自己診断")+QStringLiteral(" — DDBR4406"),
        tb("Test individuel injecteurs","Individual injector test","Einzelinjektortest","Test singolo iniettore","Prueba individual de inyectores","Teste individual de injetores","Individuele injectortest","インジェクター個別テスト")+QStringLiteral(" — DDBR4101"),
        tb("Test batterie","Battery test","Batterietest","Test batteria","Prueba batería","Teste bateria","Accutest","バッテリーテスト")+QStringLiteral(" — DDBR3907"),
        tb("Test sonde lambda","Oxygen sensor test","Lambdasondentest","Test sonda lambda","Prueba sonda lambda","Teste sonda lambda","Lambdasondetest","酸素センサーテスト")+QStringLiteral(" — DDBR5405"),
        tb("Correction du régime de ralenti","Idle speed correction","Leerlaufkorrektur","Correzione regime minimo","Corrección del ralentí","Correção do ralenti","Stationaircorrectie","アイドル回転補正")+QStringLiteral(" — DDBR5202"),
        tb("Contrôle du ralenti et du pas à pas","Idle and stepper check","Leerlauf- und Schrittmotorprüfung","Controllo minimo e motorino passo-passo","Comprobación de ralentí y motor paso a paso","Verificação do ralenti e motor passo a passo","Stationair- en stappenmotorcontrole","アイドル・ステッパー点検")+QStringLiteral(" — DDBR5201"),
        tb("Assistance au réglage de butée du papillon","Throttle stop adjustment assistance","Hilfe zur Drosselanschlageinstellung","Assistenza regolazione battuta farfalla","Asistencia ajuste tope mariposa","Assistência ajuste batente borboleta","Hulp afstellen gasklepaanslag","スロットルストップ調整支援")+QStringLiteral(" — DDBR5203"),
        tb("Test des bobines d’allumage","Ignition coil test","Zündspulentest","Test bobine di accensione","Prueba de bobinas de encendido","Teste das bobinas de ignição","Bobinetest","点火コイルテスト")+QStringLiteral(" — DDBR5913"),
        tb("Test acoustique des vannes VIS/VVC","VIS/VVC valve click test","VIS/VVC-Ventilklicktest","Test acustico valvole VIS/VVC","Prueba acústica de válvulas VIS/VVC","Teste acústico das válvulas VIS/VVC","VIS/VVC-kleppen kliktest","VIS/VVCバルブ作動音テスト")+QStringLiteral(" — DDBR5904"),
        tb("Test du contact d’allumage","Ignition switch test","Zündschalterprüfung","Test interruttore accensione","Prueba del contacto","Teste do interruptor de ignição","Contactschakelaartest","イグニッションスイッチテスト")+QStringLiteral(" — DDBR4702"),
        tb("Test du commutateur de climatisation","A/C switch test","Klimaanlagenschalterprüfung","Test interruttore climatizzatore","Prueba del interruptor del aire acondicionado","Teste do interruptor do ar condicionado","Aircoschakelaartest","エアコンスイッチテスト")+QStringLiteral(" — DDBR5702"),
        tb("Mesure de courant des actionneurs","Actuator current measurement","Strommessung der Stellglieder","Misura corrente attuatori","Medición de corriente de actuadores","Medição de corrente dos atuadores","Stroommeting actuatoren","アクチュエータ電流測定")+QStringLiteral(" — DDBR6901"),
        tb("Réglage temporaire de purge à 50 %","Temporary purge duty at 50%","Spülventil vorübergehend auf 50 %","Comando spurgo temporaneo al 50%","Purga temporal al 50%","Purga temporária a 50%","Tijdelijke spoelklepaansturing op 50%","パージ一時制御50%")+QStringLiteral(" — DDBR5502"),
        tb("Test acoustique de purge","Purge valve click test","Spülventil-Klicktest","Test acustico valvola di spurgo","Prueba acústica de purga","Teste acústico da purga","Spoelklep-kliktest","パージバルブ作動音テスト")+QStringLiteral(" — DDBR5501"),
        tb("Pompe et relais carburant : courant","Fuel pump and relay: current","Kraftstoffpumpe und Relais: Strom","Pompa e relè carburante: corrente","Bomba y relé de combustible: corriente","Bomba e relé de combustível: corrente","Brandstofpomp en relais: stroom","燃料ポンプ・リレー電流")+QStringLiteral(" — DDBR5401"),
        tb("Chauffage lambda : courant","Oxygen sensor heater: current","Lambdasondenheizung: Strom","Riscaldatore lambda: corrente","Calefactor lambda: corriente","Aquecedor lambda: corrente","Lambdaverwarming: stroom","O2ヒーター電流")+QStringLiteral(" — DDBR5402"),
        tb("Ventilateur 1 : courant","Fan 1: current","Lüfter 1: Strom","Ventola 1: corrente","Ventilador 1: corriente","Ventilador 1: corrente","Ventilator 1: stroom","ファン1電流")+QStringLiteral(" — DDBR5601"),
        tb("Ventilateur 2 : courant","Fan 2: current","Lüfter 2: Strom","Ventola 2: corrente","Ventilador 2: corriente","Ventilador 2: corrente","Ventilator 2: stroom","ファン2電流")+QStringLiteral(" — DDBR5601"),
        tb("Embrayage climatisation : courant","A/C clutch: current","Klimakupplung: Strom","Frizione climatizzatore: corrente","Embrague del aire acondicionado: corriente","Embraiagem do ar condicionado: corrente","Aircokoppeling: stroom","エアコンクラッチ電流")+QStringLiteral(" — DDBR5602"),
        tb("Relais régulateur : mesure externe","Cruise relay: external measurement","Tempomatrelais: externe Messung","Relè cruise control: misura esterna","Relé del control de crucero: medida externa","Relé do controlo de cruzeiro: medição externa","Cruiserelais: externe meting","クルーズリレー：外部測定")+QStringLiteral(" — DDBR5604"),
        tb("Test du capteur d’arbre à cames","Camshaft sensor test","Nockenwellensensortest","Test sensore albero a camme","Prueba sensor árbol de levas","Teste sensor árvore de cames","Nokkenassensortest","カムシャフトセンサーテスト")+QStringLiteral(" — DDBR5300"),
        tb("Moteur pas-à-pas : circuit électrique","Stepper motor: electrical circuit","Schrittmotor: Stromkreis","Motorino passo-passo: circuito elettrico","Motor paso a paso: circuito eléctrico","Motor passo a passo: circuito elétrico","Stappenmotor: elektrisch circuit","ステッパーモーター：電気回路")+QStringLiteral(" — DDBR9200"),
        tb("Mise en température moteur","Engine warm-up","Motorwarmlauf","Riscaldamento motore","Calentamiento del motor","Aquecimento do motor","Motor opwarmen","エンジン暖機")+QStringLiteral(" — DDBR4301"),
        tb("Cycle contact OFF 10 secondes","Ignition OFF cycle 10 seconds","Zündung AUS 10 Sekunden","Quadro OFF 10 secondi","Contacto OFF 10 segundos","Ignição OFF 10 segundos","Contact UIT 10 seconden","イグニッションOFF 10秒")+QStringLiteral(" — DDBR3908"),
        tb("Orientation des défauts de capteurs","Sensor fault guidance","Sensorfehler-Hilfe","Guida guasti sensori","Orientación de fallos de sensores","Orientação de falhas de sensores","Sensorstoringsadvies","センサー故障案内")+QStringLiteral(" — DDBR3600"),
        tb("Diagnostic guidé : sélection manuelle","Guided diagnostics: manual selection","Geführte Diagnose: manuelle Auswahl","Diagnosi guidata: selezione manuale","Diagnóstico guiado: selección manual","Diagnóstico guiado: seleção manual","Geleide diagnose: handmatige selectie","ガイド診断：手動選択")+QStringLiteral(" — DDBR8002"),
        tb("Références constructeur par motorisation","Manufacturer references by engine","Herstellerreferenzen nach Motor","Riferimenti costruttore per motore","Referencias del fabricante por motor","Referências do fabricante por motor","Fabrieksreferenties per motor","エンジン別メーカー基準")+QStringLiteral(" — DDBR3902"),
        tb("Contrôle moteur tournant et synchronisation","Running engine and synchronization check","Motorlauf und Synchronisation prüfen","Controllo motore in moto e sincronizzazione","Control de motor en marcha y sincronización","Controlo motor em funcionamento e sincronização","Motorloop en synchronisatie controleren","エンジン運転・同期点検")+QStringLiteral(" — DDBR3906"),
        tb("Diagnostic des sous-systèmes","Subsystem diagnostics","Teilsystemdiagnose","Diagnostica sottosistemi","Diagnóstico de subsistemas","Diagnóstico de subsistemas","Deelsysteemdiagnose","サブシステム診断")+QStringLiteral(" — DDBR2907"),
        tb("Parcours guidé moteur chaud","Guided warm-engine sequence","Geführter Warmlauf-Prüfablauf","Percorso guidato motore caldo","Secuencia guiada motor caliente","Sequência guiada motor quente","Begeleide warmmotorprocedure","暖機ガイド手順")+QStringLiteral(" — DDBR2907 / 3906 / 4301"),
        tb("Contrôle moteur arrêté","Engine stopped check","Motorstillstand prüfen","Controllo motore fermo","Control de motor parado","Controlo motor parado","Motorstilstand controleren","エンジン停止点検")+QStringLiteral(" — DDBR3905"),
        tb("Synthèse des défauts reçus","Received fault summary","Übersicht empfangener Fehler","Riepilogo guasti ricevuti","Resumen de fallos recibidos","Resumo de falhas recebidas","Overzicht ontvangen storingen","受信故障一覧")+QStringLiteral(" — DDBR3900"),
        tb("Test cyclique du compte-tours","Tachometer cycle test","Drehzahlmesser-Zyklustest","Test ciclico contagiri","Prueba cíclica del cuentarrevoluciones","Teste cíclico do conta-rotações","Toerenteller-cyclustest","タコメーター周期テスト")+QStringLiteral(" — B7 / 2 s"),
        tb("Test cyclique de la jauge de température","Temperature gauge cycle test","Temperaturanzeige-Zyklustest","Test ciclico indicatore temperatura","Prueba cíclica del indicador de temperatura","Teste cíclico do indicador de temperatura","Temperatuurmeter-cyclustest","水温計周期テスト")+QStringLiteral(" — DDBR3915 / 2 s"),
        tb("Test long de la jauge de température","Long temperature gauge test","Langer Temperaturanzeigetest","Test lungo indicatore temperatura","Prueba larga del indicador de temperatura","Teste longo do indicador de temperatura","Lange temperatuurmetertest","水温計長時間テスト")+QStringLiteral(" — DDBR3901 / 45 s"),
        tb("Parcours de contrôle des consommations électriques","Guided current consumption checks","Geführte Stromaufnahmeprüfung","Controlli guidati assorbimento","Comprobación guiada de consumo","Verificação guiada de consumo","Begeleide stroomverbruikscontrole","電流消費ガイド試験")+QStringLiteral(" — DDBR3913"),
        tb("Bilan initial du véhicule","Initial vehicle health check","Erste Fahrzeugzustandsprüfung","Controllo iniziale del veicolo","Comprobación inicial del vehículo","Verificação inicial do veículo","Initiële voertuigcontrole","車両初期点検")+QStringLiteral(" — DDBR3901"),
        tb("Réinitialisation de la liaison de diagnostic","Diagnostic link reinitialization","Diagnoseverbindung neu initialisieren","Reinizializzazione collegamento diagnostico","Reinicialización del enlace de diagnóstico","Reinicialização da ligação de diagnóstico","Diagnoseverbinding opnieuw initialiseren","診断通信再初期化")+QStringLiteral(" — DDBR3904 / 2905"),
        tb("Relais principal : observation de la demande ECU","Main relay: ECU request observation","Hauptrelais: ECU-Anforderung beobachten","Relè principale: osservazione richiesta ECU","Relé principal: observación de solicitud ECU","Relé principal: observação do pedido ECU","Hoofdrelais: ECU-aanvraag observeren","メインリレー：ECU要求の観察")+QStringLiteral(" — DDBR7910 (21/15)"),
        tb("Contrôle du ralenti sans actionnement","Idle check without actuation","Leerlaufprüfung ohne Ansteuerung","Controllo minimo senza azionamento","Comprobación de ralentí sin actuación","Verificação do ralenti sem atuação","Stationaircontrole zonder aansturing","作動指令なしのアイドル点検")+QStringLiteral(" — DDBR5201"),
        tb("Contacteur de transmission : variation du signal","Transmission switch: signal change","Getriebeschalter: Signalwechsel","Interruttore cambio: variazione segnale","Interruptor de transmisión: cambio de señal","Interruptor da transmissão: mudança de sinal","Transmissieschakelaar: signaalwisseling","トランスミッションスイッチ：信号変化")+QStringLiteral(" — DRIVESW6 (21/0F)"),
        tb("Demande de grande vitesse du ventilateur","High-speed fan request","Anforderung hohe Lüfterstufe","Richiesta alta velocità ventola","Solicitud de alta velocidad del ventilador","Pedido de alta velocidade do ventilador","Aanvraag hoge ventilatorsnelheid","ファン高速要求")+QStringLiteral(" — FANSWI6 (21/0F)")};
    return {};
}
QString DiagnosticPanel::workshopEvidenceNote(const QString &group,int selected)
{
    // Stable per-catalogue evidence policy. These are limits, never synthetic verdicts.
    enum Evidence { Measured, Physical, Observation, Reference, Guided, Stored, External };
    static constexpr Evidence legacy[]={Measured,Measured,Measured,Observation,Measured,Measured,Observation,Observation,Measured,Measured,Observation,Observation,Measured,Observation,Physical,External,Measured,Physical,Observation,Physical,Guided,Reference,Measured,Measured,Observation,Measured,Observation};
    static constexpr Evidence twoJ[]={Measured,Measured,Measured,Stored,Physical,Measured,Measured,Measured,Measured,Measured,Stored,Physical,Measured,Measured,External,Observation,Physical,External,External,External,External,External,External,Measured,External,Measured,Measured,Observation,Guided,Reference,Measured,Guided,Guided,Measured,Observation,Physical,Physical,Physical,Guided,Guided,Measured,Observation,Measured,Measured,Observation};
    static constexpr Evidence three[]={Measured,Observation,Observation,Observation,Observation,Observation};
    static_assert(sizeof(legacy)/sizeof(*legacy)==27,"legacy evidence coverage");
    static_assert(sizeof(twoJ)/sizeof(*twoJ)==45,"2J evidence coverage");
    static_assert(sizeof(three)/sizeof(*three)==6,"MEMS 3 evidence coverage");
    if(selected<0)return QString();
    Evidence evidence;
    if(group==QStringLiteral("legacy")&&selected<27)evidence=legacy[selected];
    else if(group==QStringLiteral("2J")&&selected<45)evidence=twoJ[selected];
    else if(group==QStringLiteral("3")&&selected<6)evidence=three[selected];
    else return QString();
    switch(evidence){
    case Measured:return tb("Conclusion uniquement sur les mesures et critères établis pour cette procédure ; données manquantes, interruption ou conditions non réunies : non concluant.","Conclusion only from measurements and established criteria for this procedure; missing data, interruption or unmet conditions: inconclusive.","Ergebnis nur aus Messwerten und belegten Kriterien; fehlende Daten, Abbruch oder fehlende Bedingungen: nicht schlüssig.","Conclusione solo da misure e criteri accertati; dati mancanti, interruzione o condizioni non soddisfatte: inconcludente.","Conclusión solo con medidas y criterios establecidos; datos ausentes, interrupción o condiciones incumplidas: no concluyente.","Conclusão apenas com medições e critérios estabelecidos; dados ausentes, interrupção ou condições não cumpridas: inconclusivo.","Conclusie alleen uit metingen en vastgestelde criteria; ontbrekende gegevens, afbreken of ontbrekende voorwaarden: onbeslist.","確認済み測定値と基準のみで判定。欠落・中断・条件不足は判定不能。");
    case Physical:return tb("Le logiciel utilise la réponse ECU et l'observation physique demandée ; un clic ou mouvement ne certifie pas tout le circuit.","The software uses the ECU response and requested physical observation; a click or movement does not certify the entire circuit.","ECU-Antwort und angeforderte Beobachtung werden ausgewertet; ein Klick oder eine Bewegung bestätigt nicht den gesamten Stromkreis.","Si usano risposta ECU e osservazione fisica richiesta; uno scatto o movimento non certifica tutto il circuito.","Se usan respuesta ECU y observación física solicitada; un clic o movimiento no certifica todo el circuito.","Usam-se resposta ECU e observação física pedida; um clique ou movimento não certifica todo o circuito.","ECU-antwoord en gevraagde fysieke waarneming worden gebruikt; een klik of beweging bewijst niet de hele kring.","ECU応答と実作動観察を使用。音や動作だけで回路全体は保証されない。");
    case Observation:return tb("Contrôle d'observation : valeurs ou défauts reçus à consigner. Sans critère validé, pas de certification de fonctionnement.","Observation check: record received values or faults. No functional certification without a validated criterion.","Beobachtung: Messwerte oder Fehler dokumentieren. Ohne belegtes Kriterium kein Funktionsnachweis.","Osservazione: registrare valori o guasti ricevuti. Senza criterio validato nessuna certificazione funzionale.","Observación: registrar valores o fallos recibidos. Sin criterio validado no se certifica el funcionamiento.","Observação: registar valores ou falhas recebidos. Sem critério validado não há certificação funcional.","Observatie: ontvangen waarden of fouten vastleggen. Zonder geldig criterium geen functionele certificering.","観察：受信値や故障を記録。妥当な基準なしに機能を保証しない。");
    case Reference:return tb("Consultation des références du véhicule, sans mesure ni verdict de conformité.","Vehicle reference lookup, without measurement or pass verdict.","Fahrzeugreferenzen, ohne Messung oder Gut-Bewertung.","Consultazione riferimenti veicolo, senza misura o verdetto.","Consulta de referencias del vehículo, sin medición ni veredicto.","Consulta de referências do veículo, sem medição nem veredito.","Voertuigreferenties raadplegen, zonder meting of goedkeuring.","車両基準の参照のみ。測定・合否判定なし。");
    case Guided:return tb("Parcours guidé : les résultats concernent les branches réellement exécutées, pas l'ensemble du système.","Guided sequence: results apply to the branches actually executed, not the whole system.","Geführter Ablauf: Ergebnisse gelten für ausgeführte Zweige, nicht das Gesamtsystem.","Percorso guidato: risultati dei rami eseguiti, non dell'intero sistema.","Ruta guiada: resultados de las ramas ejecutadas, no de todo el sistema.","Percurso guiado: resultados dos ramos executados, não do sistema inteiro.","Begeleid traject: resultaten gelden voor uitgevoerde takken, niet het hele systeem.","ガイド手順：実行した分岐の結果のみ。全システムの判定ではない。");
    case Stored:return tb("Résultat mémorisé par le calculateur : fraîcheur de l'essai non garantie ; absence de défaut mémorisé ne prouve pas un essai réussi.","ECU stored result: test freshness not guaranteed; no stored fault does not prove a successful test.","Gespeichertes ECU-Ergebnis: Aktualität nicht garantiert; kein gespeicherter Fehler beweist keine bestandene Prüfung.","Risultato memorizzato ECU: attualità non garantita; assenza di guasti non prova il superamento.","Resultado almacenado ECU: actualidad no garantizada; ausencia de fallos no demuestra éxito.","Resultado armazenado ECU: atualidade não garantida; ausência de falhas não prova sucesso.","Opgeslagen ECU-resultaat: actualiteit niet gegarandeerd; geen opgeslagen fout bewijst geen geslaagde test.","ECU記録結果：試験時期は未保証。記録故障なしは合格の証明ではない。");
    case External:return tb("Mesure externe ou contrôle de câblage nécessaire. La comparaison ne vaut que pour la référence et les conditions réellement vérifiées.","External measurement or wiring check required. Comparison applies only to the reference and conditions actually verified.","Externe Messung oder Leitungsprüfung nötig. Vergleich gilt nur für tatsächlich geprüfte Referenz und Bedingungen.","Necessaria misura esterna o verifica cablaggio. Confronto valido solo per riferimento e condizioni verificati.","Se requiere medida externa o revisión de cableado. Comparación solo para referencia y condiciones verificadas.","Necessária medição externa ou verificação de cablagem. Comparação apenas para referência e condições verificadas.","Externe meting of bedradingcontrole nodig. Vergelijking geldt alleen voor gecontroleerde referentie en voorwaarden.","外部測定・配線確認が必要。実際に確認した基準と条件のみ比較する。");
    }
    return QString();
}
QString DiagnosticPanel::workshopLiveGroup() const
{
    if(!m_testBookWorker||!m_testBookWorker->isConnected())return {};
    switch(m_testBookWorker->ecuFamily()){
    case MemsEcuFamily::Rosco13_16:case MemsEcuFamily::Mems19:return QStringLiteral("legacy");
    case MemsEcuFamily::Mems2J:return QStringLiteral("2J");
    case MemsEcuFamily::Mems3:return QStringLiteral("3");
    default:return {};
    }
}
bool DiagnosticPanel::workshopReady(const QString &group) const
{
    if(group.isEmpty()||workshopLiveGroup()!=group||!diagnosticFresh()||m_testBookWorker->diagnosticMode()!=MemsDiagnosticMode::Normal)return false;
    if(group==QStringLiteral("2J"))return m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J");
    if(group==QStringLiteral("3"))return m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 3");
    // Partial ordinary 80/7D receipts also use the structured display path.
    // Preserve the established guided-test access for those legacy ECUs.
    return !m_showing2J||m_structuredEcuName.endsWith(QStringLiteral("80/7D"));
}
DiagnosticPanel::WorkshopResult DiagnosticPanel::runWorkshopTest(const QString &group,int selected)
{
    WorkshopCapture capture(group,selected);
    const QString origin=EcuCommunicationLog::currentPath();
    const auto evidence=workshopEvidenceNote(group,selected);
    if(workshopCapture||origin.isEmpty()||selected<0||selected>=workshopCatalog(group).size()||!workshopReady(group)){
        capture.result.details.append(tbIncomplete());
        if(!evidence.isEmpty())capture.result.details.append(evidence);
        return capture.result;
    }
    bool interrupted=false;
    QObject observer;
    auto *const owner=m_testBookWorker;
    const auto family=owner->ecuFamily();
    QObject::connect(owner,&MEMSInterface::readError,&observer,[&](){interrupted=true;},Qt::QueuedConnection);
    QObject::connect(owner,&MEMSInterface::disconnected,&observer,[&](){interrupted=true;},Qt::QueuedConnection);
    {
        WorkshopCaptureScope scope(&capture);
        dispatchWorkshopTest(selected,group);
    }
    const bool same=owner==m_testBookWorker&&workshopLiveGroup()==group&&
        EcuCommunicationLog::currentPath()==origin&&owner->ecuFamily()==family;
    capture.result.state=finalizeWorkshopState(capture.result.state,same,interrupted);
    if(!same||interrupted){
        capture.result.details.append(tb("Session ECU interrompue ou changée : résultat non validé.","ECU session interrupted or changed: result not validated.","ECU-Sitzung unterbrochen oder geändert: Ergebnis nicht bestätigt.","Sessione ECU interrotta o cambiata: risultato non validato.","Sesión ECU interrumpida o cambiada: resultado no validado.","Sessão ECU interrompida ou alterada: resultado não validado.","ECU-sessie onderbroken of gewijzigd: resultaat niet gevalideerd.","ECUセッション中断・変更：結果未確認。"));
    }
    if(capture.result.details.isEmpty())capture.result.details.append(tbIncomplete());
    if(!evidence.isEmpty())capture.result.details.append(evidence);
    if(same)EcuCommunicationLog::note(QStringLiteral("Workshop automatic result group=%1 index=%2 state=%3").arg(group).arg(selected).arg(int(capture.result.state)));
    return capture.result;
}
void DiagnosticPanel::runTestBookSensor(){if(!workshopCapture)dispatchWorkshopTest(-1,QString());}
void DiagnosticPanel::dispatchWorkshopTest(int selected,const QString &expected)
{
    const auto origin=EcuCommunicationLog::currentPath();
    const auto *const owner=m_testBookWorker;
    const auto originalFamily=m_testBookWorker?m_testBookWorker->ecuFamily():MemsEcuFamily::Unknown;
    const auto group=workshopLiveGroup();
    if(selected>=0&&(expected!=group||!workshopReady(group)))return;
    const auto sameSession=[&](){return owner&&owner==m_testBookWorker&&m_testBookWorker->ecuFamily()==originalFamily&&workshopLiveGroup()==group&&workshopReady(group)&&EcuCommunicationLog::currentPath()==origin;};
    if(m_testBookWorker){
        const auto family=m_testBookWorker->ecuFamily();
        if(family==MemsEcuFamily::Mems3){
            const QStringList choices=workshopCatalog(QStringLiteral("3"));
            bool chosen=selected>=0&&selected<choices.size();
            const auto choice=chosen?choices.at(selected):WorkshopInputDialog::getItem(this,tbTitle(),tb("Choisir le test","Select test","Test wählen","Selezionare il test","Elegir prueba","Selecionar teste","Kies test","テストを選択"),choices,0,false,&chosen);
            if(chosen&&sameSession()){
                const int index=choices.indexOf(choice);
                if(index==0)runTestBookThrottleSweep();
                else if(index>=1&&index<=5){const unsigned ids[]={0x00,0x06,0x0a,0x0b,0x21};runMems3Observation(this,m_testBookWorker,choice,ids[index-1],[this](){return diagnosticFresh();});}
            }
            return;
        }
        if(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19){
            const QStringList choices=workshopCatalog(QStringLiteral("legacy"));
            bool chosen=selected>=0&&selected<choices.size();
            auto choice=chosen?choices.at(selected):WorkshopInputDialog::getItem(this,tbTitle(),tb("Choisir le test","Select test","Test wählen","Selezionare il test","Elegir prueba","Selecionar teste","Kies test","テストを選択"),choices,0,false,&chosen);
            if(chosen&&!sameSession())return;
            if(chosen&&choices.indexOf(choice)==20){
                // Directly identified DDBC2906 card calls; no automatic sequence.
                const auto session=EcuCommunicationLog::currentPath();
                const int mapped[]={11,19,14,3,18,4,10,12,21,22,23,24,25,26};
                QStringList available;for(int index:mapped)available.append(choices.at(index));
                choice=WorkshopInputDialog::getItem(this,tbTitle(),tb("Sélection manuelle des sous-tests identifiés ; ordre constructeur non reproduit.","Manual selection of identified subtests; OEM order not reproduced.","Manuelle Auswahl identifizierter Teilprüfungen; Herstellerreihenfolge nicht reproduziert.","Selezione manuale dei sottotest identificati; ordine costruttore non riprodotto.","Selección manual de subpruebas identificadas; orden del fabricante no reproducido.","Seleção manual dos subtestes identificados; ordem do fabricante não reproduzida.","Handmatige selectie van geïdentificeerde deeltests; fabrieksvolgorde niet gereproduceerd.","確認済みサブテストを手動選択。メーカー順序は未再現。"),available,0,false,&chosen);
                if(!chosen||!available.contains(choice)||!m_testBookWorker||!m_testBookWorker->isConnected()||m_testBookWorker->ecuFamily()!=family||m_testBookWorker->diagnosticMode()!=MemsDiagnosticMode::Normal||!diagnosticFresh()||EcuCommunicationLog::currentPath()!=session)return;
                EcuCommunicationLog::note(QStringLiteral("DDBC2906 manual dispatch selected=")+choice);
            }
            if(chosen&&sameSession()){
                if(choices.indexOf(choice)==0)runTestBookThrottleSweep();
                else if(choices.indexOf(choice)==1)runTestBookLegacyBattery(choice);
                else if(choices.indexOf(choice)==2)runLegacyPn(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==3||choices.indexOf(choice)==4)runLegacySensorObservation(this,m_testBookWorker,choice,choices.indexOf(choice)==4,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==5)runLegacyStepper(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==6)runLegacyTemperatureCycle(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==7)runLegacyLambda(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==8)runLegacyCrank(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==9)runLegacyPn(this,m_testBookWorker,choice,[this](){return diagnosticFresh();},true);
                else if(choices.indexOf(choice)==10)runLegacyLambda(this,m_testBookWorker,choice,[this](){return diagnosticFresh();},true);
                else if(choices.indexOf(choice)==11)runLegacyIdle(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==12||choices.indexOf(choice)==13)runLegacyContact(this,m_testBookWorker,choice,[this](){return diagnosticFresh();},choices.indexOf(choice)==13);
                else if(choices.indexOf(choice)==14||choices.indexOf(choice)==15)runLegacyOutput(this,m_testBookWorker,choice,[this](){return diagnosticFresh();},choices.indexOf(choice)==15);
                else if(choices.indexOf(choice)==16)runLegacyHotAdjustment(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==17)runLegacyOutput(this,m_testBookWorker,choice,[this](){return diagnosticFresh();},false,true);
                else if(choices.indexOf(choice)==18)runLegacyWarmup(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)==19)runLegacyOutput(this,m_testBookWorker,choice,[this](){return diagnosticFresh();},false,false,true);
                else if(choices.indexOf(choice)==21)runLegacyReferences(this,m_testBookWorker,choice,[this](){return diagnosticFresh();});
                else if(choices.indexOf(choice)>=22&&choices.indexOf(choice)<=26)runLegacyWorkshopObservation(this,m_testBookWorker,choice,[this](){return diagnosticFresh();},choices.indexOf(choice)-22);
            }
            return;
        }
    }
    using namespace TestBook2JSensors;
    if(!m_showing2J||m_structuredEcuName!=QStringLiteral("MEMS 2J")||!diagnosticFresh())return;
    const QStringList choices=workshopCatalog(QStringLiteral("2J"));
    bool chosen=selected>=0&&selected<choices.size();
    auto choice=chosen?choices.at(selected):WorkshopInputDialog::getItem(this,tbTitle(),tb("Choisir le test","Select test","Test wählen","Selezionare il test","Elegir prueba","Selecionar teste","Kies test","テストを選択"),choices,0,false,&chosen);
    if(!chosen||!sameSession())return;
    int kind=choices.indexOf(choice);
    if(kind<0)return;
    if(kind>=35&&kind<=37){
        auto *worker=m_testBookWorker;
        const quint8 id=kind==35?0xb7:0xba;
        const int intervalMs=kind==37?45000:2000;
        if(QMessageBox::question(this,choice,tb("Véhicule immobilisé, frein serré, point mort ou P, moteur arrêté, contact mis. Ne pas démarrer. Vérifier la compatibilité de l’instrument et prévoir une coupure d’alimentation sûre. Observer l’aiguille pendant le cycle et son retour normal.","Vehicle stationary, parking brake applied, neutral or P, engine stopped, ignition on. Do not start. Check instrument compatibility and prepare safe power isolation. Observe the needle during the cycle and its normal return.","Fahrzeug steht, Feststellbremse, N oder P, Motor aus, Zündung an. Nicht starten. Instrumentenverträglichkeit prüfen und sichere Stromabschaltung vorbereiten. Zeiger während des Zyklus und bei der Rückkehr beobachten.","Veicolo fermo, freno inserito, folle o P, motore spento, quadro acceso. Non avviare. Verificare compatibilità dello strumento e predisporre un isolamento sicuro. Osservare la lancetta durante il ciclo e il ritorno normale.","Vehículo inmóvil, freno aplicado, punto muerto o P, motor parado, contacto puesto. No arrancar. Comprobar compatibilidad del instrumento y preparar un corte seguro. Observar la aguja durante el ciclo y su retorno normal.","Veículo parado, travão acionado, ponto morto ou P, motor parado, ignição ligada. Não arrancar. Verificar compatibilidade do instrumento e preparar corte seguro. Observar o ponteiro durante o ciclo e o retorno normal.","Voertuig stil, handrem, neutraal of P, motor uit, contact aan. Niet starten. Controleer instrumentcompatibiliteit en bereid veilige stroomonderbreking voor. Observeer de wijzer tijdens de cyclus en normale terugkeer.","車両固定、駐車ブレーキ、NまたはP、エンジン停止、イグニッションON。始動禁止。計器の適合性を確認し安全な電源遮断を準備。周期中と通常復帰時の針を観察してください。"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!sameSession())return;
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);
        QLabel message(tb("Cycle en cours — intervalle %1 s. Observer l’aiguille.","Cycle in progress — interval %1 s. Observe the needle.","Zyklus läuft — Intervall %1 s. Zeiger beobachten.","Ciclo in corso — intervallo %1 s. Osservare la lancetta.","Ciclo en curso — intervalo %1 s. Observar la aguja.","Ciclo em curso — intervalo %1 s. Observar o ponteiro.","Cyclus bezig — interval %1 s. Observeer de wijzer.","周期実行中 — 間隔 %1 秒。針を観察してください。").arg(intervalMs/1000),&pending);
        message.setWordWrap(true);layout.addWidget(&message);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
        buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
        quint64 token=0;QVariantMap report;bool received=false,cancelRequested=false;
        const auto cancel=[&](){
            cancelRequested=true;
            if(token)worker->cancel2JDiscreteTest(token);
            buttons.setEnabled(false);
        };
        connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int output,QVariantMap result){
            if(!token||t!=token||output!=id)return;
            received=true;report=result;pending.accept();
        },Qt::QueuedConnection);
        connect(&buttons,&QDialogButtonBox::rejected,&pending,cancel);
        connect(&pending,&QDialog::rejected,&pending,cancel);
        token=worker->request2JInstrumentCycle(id,intervalMs,true);
        if(!token){workshopInformation(this,choice,tbIncomplete());return;}
        QTimer deadline;deadline.setSingleShot(true);
        connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
        deadline.start(3*intervalMs+20000);pending.exec();deadline.stop();
        if(!received)cancel();
        if(cancelRequested)report.insert(QStringLiteral("interrupted"),true);
        if(EcuCommunicationLog::currentPath()==origin)
            EcuCommunicationLog::note(QStringLiteral("TestBook instrument cycle index=%1 id=%2 interval_ms=%3 ").arg(kind).arg(int(id)).arg(intervalMs)+
                QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
        const bool same=worker==m_testBookWorker&&worker->isConnected()&&worker->ecuFamily()==originalFamily&&
            worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin;
        const bool released=received&&report.value("release_accepted").toBool()&&!report.value("recovery_required").toBool()&&
            report.value("release").toMap().value("observed_state",-1).toInt()==int(Mems2JProtocol::DiscreteOutputState::Normal);
        const bool confirmed=same&&received&&!cancelRequested&&!report.value("interrupted").toBool()&&released&&
            report.value("cycle_logically_confirmed").toBool();
        const auto result=confirmed?tb("Cycle et retour normal confirmés logiquement par l’ECU. Déplacement physique de l’aiguille non mesuré : contrôle de l’instrument non concluant.","Cycle and normal return logically confirmed by ECU. Physical needle movement not measured: instrument check inconclusive.","Zyklus und Normalrückkehr logisch durch ECU bestätigt. Zeigerbewegung nicht gemessen: Instrumentenprüfung nicht schlüssig.","Ciclo e ritorno normale confermati logicamente dalla ECU. Movimento fisico non misurato: controllo strumento inconcludente.","Ciclo y retorno normal confirmados lógicamente por ECU. Movimiento físico no medido: prueba del instrumento no concluyente.","Ciclo e retorno normal confirmados logicamente pela ECU. Movimento físico não medido: teste do instrumento inconclusivo.","Cyclus en normale terugkeer logisch bevestigd door ECU. Fysieke wijzerbeweging niet gemeten: instrumenttest onbeslist.","周期と通常復帰をECUの論理状態で確認。針の実際の動作は未測定：計器判定不能。"):tbIncomplete();
        workshopVerdict(QStringLiteral("2J"),kind,WorkshopState::Incomplete,result);
        if(!released&&(!received||report.value("start").toMap().value("may_have_sent").toBool()))
            workshopWarning(this,choice,result+QStringLiteral("\n")+tb("Retour normal non confirmé : vérifier et sécuriser la sortie.","Normal return unconfirmed: verify and secure output.","Normalbetrieb unbestätigt: Ausgang prüfen und sichern.","Ritorno normale non confermato: verificare e mettere in sicurezza l’uscita.","Retorno normal no confirmado: comprobar y asegurar salida.","Retorno normal não confirmado: verificar e proteger saída.","Normale regeling onbevestigd: uitgang controleren en beveiligen.","通常復帰未確認：出力を点検し安全を確保してください。"));
        else workshopInformation(this,choice,result);
        return;
    }
    GuidedWorkshopCapture guidedCapture;
    // DDBR8002 DEPENDK -> ENGOFF -> DDBR3905. Passive host adaptation:
    // require new, source-qualified receipts for stopped state and zero RPM.
    const auto stoppedCheck=[&](const QString &title)->bool{
        auto *worker=m_testBookWorker;
        const auto origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
            worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&
            diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return false;
        const auto instruction=tb("Véhicule immobilisé, frein serré, point mort ou P. Arrêter le moteur, laisser le contact mis et ne pas démarrer pendant le contrôle.","Vehicle stationary, parking brake, neutral or P. Stop the engine, leave ignition on and do not start during the check.","Fahrzeug steht, Feststellbremse, N oder P. Motor abstellen, Zündung eingeschaltet lassen und während der Prüfung nicht starten.","Veicolo fermo, freno inserito, folle o P. Spegnere il motore, lasciare il quadro acceso e non avviare durante il controllo.","Vehículo inmóvil, freno aplicado, punto muerto o P. Parar el motor, dejar el contacto puesto y no arrancar durante la comprobación.","Veículo imobilizado, travão acionado, ponto morto ou P. Parar o motor, deixar a ignição ligada e não arrancar durante a verificação.","Voertuig stil, handrem, neutraal of P. Stop de motor, laat contact aan en start niet tijdens de controle.","車両固定、駐車ブレーキ、NまたはP。エンジン停止、イグニッションONを維持し点検中は始動しない。");
        if(QMessageBox::question(this,title,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return false;
        const auto baseline=worker->mems2jValues().value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto startedAt=QDateTime::currentMSecsSinceEpoch();
        const int scope=Mems2JAcquisition::WorkshopCrank,prior=worker->acquisitionNeeds2J();
        QDialog pending(this);pending.setWindowTitle(title);
        QVBoxLayout layout(&pending);
        QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        bool active=true,qualified=false;
        qulonglong lastSequence=baseline;
        qint64 firstAt=0,lastAt=0;
        int samples=0;
        const auto abort=[&](){if(active){active=false;pending.reject();}};
        connect(worker,&MEMSInterface::readError,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::disconnected,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,[&](const QVariantMap &values,const QString &name,const QStringList &){
            if(!active||name!=QStringLiteral("MEMS2J")||!ready()||worker->acquisitionNeeds2J()!=scope)return;
            const auto now=QDateTime::currentMSecsSinceEpoch();
            Reading state,rpm;
            if(!reading(values,QStringLiteral("engine_started"),now,state)||state.sequence<=baseline||state.at<startedAt||
               values.value(QStringLiteral("_measurement_sources")).toMap().value(QStringLiteral("engine_started")).toUInt()!=0x14u||
               !warmupWord(values,now,QStringLiteral("rpm"),0x09,baseline,startedAt,rpm)||rpm.sequence!=state.sequence+1||rpm.sequence<=lastSequence)return;
            const auto packet=values.value(QStringLiteral("_measurement_packets")).toMap().value(QStringLiteral("14")).toByteArray();
            const auto packetAt=values.value(QStringLiteral("_measurement_packets_at")).toMap().value(QStringLiteral("14")).toLongLong();
            if(!values.value(QStringLiteral("_measurement_block_available")).toMap().value(QStringLiteral("14")).toBool()||
               packet.size()<3||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=0x14||
               values.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(QStringLiteral("14")).toULongLong()!=state.sequence||
               packetAt<startedAt||packetAt>state.at||!MemsStructuredSample::fresh(packetAt,now))return;
            lastSequence=rpm.sequence;
            if(state.value!=0||rpm.value!=0||(quint8(packet.at(2))&0x10u)){samples=0;firstAt=lastAt=0;return;}
            if(lastAt&&rpm.at-lastAt>3000){samples=0;firstAt=0;}
            if(!samples)firstAt=rpm.at;
            lastAt=rpm.at;++samples;
            label.setText(instruction+QStringLiteral("\nRPM: 0 | n=%1").arg(samples));
            if(samples>=2&&lastAt-firstAt>=500){qualified=true;active=false;pending.accept();}
        },Qt::QueuedConnection);
        QElapsedTimer elapsed;elapsed.start();QTimer timer;timer.setInterval(100);
        connect(&timer,&QTimer::timeout,&pending,[&](){if(!ready()||worker->acquisitionNeeds2J()!=scope||elapsed.elapsed()>15000)abort();});
        worker->set2JAcquisitionScope(scope,false);
        timer.start();const int outcome=pending.exec();timer.stop();active=false;
        const bool sameScope=worker->acquisitionNeeds2J()==scope;
        const bool complete=outcome==QDialog::Accepted&&qualified&&sameScope&&ready()&&MemsStructuredSample::fresh(lastAt,QDateTime::currentMSecsSinceEpoch());
        if(sameScope)worker->set2JAcquisitionScope(prior,false);
        if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBR3905 stopped observation qualified=%1 n=%2").arg(complete?1:0).arg(samples));
        workshopInformation(this,title,complete?tb("Moteur arrêté confirmé par les réceptions ECU (régime zéro).","Engine stopped confirmed by ECU receipts (zero RPM).","Motorstillstand durch ECU-Empfänge bestätigt (Drehzahl null).","Motore fermo confermato dalle ricezioni ECU (giri zero).","Motor parado confirmado por recepciones ECU (cero rpm).","Motor parado confirmado por receções ECU (zero rpm).","Motorstilstand bevestigd door ECU-ontvangsten (nul rpm).","ECU受信でエンジン停止確認（回転数ゼロ）。"):tbIncomplete());
        return complete&&ready();
    };
    if(kind==38){
        // DDBR3913: battery, external clamp, stopped engine, fitted output.
        // Host adaptation: reuse existing current tests; no TestBook clamp cable
        // detection is claimed and no output is activated by selecting the menu.
        auto *const worker=m_testBookWorker;
        const auto origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&
            worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&
            diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        bool batteryPassed=false;
        runTestBookElectrical(5,choices.at(5),&batteryPassed);
        if(!batteryPassed||!ready())return;
        const auto clamp=tb("Confirmer une pince CC externe 500 A adaptée, orientée et mise à zéro. Pour une mesure différentielle sur la batterie : conducteur négatif seul, près de la borne, flèche vers la borne, consommateurs coupés sauf contact II et éclairage intérieur. Le logiciel ne contrôle pas automatiquement la pince.",
            "Confirm a suitable external 500 A DC clamp, oriented and zeroed. For battery differential measurement: negative cable alone, near the terminal, arrow towards terminal, consumers off except ignition II and interior lights. Clamp detection is not automatic.",
            "Geeignete externe 500-A-DC-Zange ausgerichtet und genullt bestätigen. Für Batteriedifferenzmessung: nur Minuskabel, nahe Pol, Pfeil zum Pol, Verbraucher aus außer Zündung II und Innenlicht. Keine automatische Zangenerkennung.",
            "Confermare pinza CC esterna 500 A adatta, orientata e azzerata. Per misura differenziale batteria: solo cavo negativo vicino al polo, freccia verso il polo, utenze spente salvo quadro II e luci interne. Pinza non rilevata automaticamente.",
            "Confirmar pinza CC externa 500 A adecuada, orientada y puesta a cero. Para medida diferencial de batería: solo cable negativo cerca del borne, flecha hacia el borne, consumidores apagados salvo contacto II y luces interiores. Sin detección automática de pinza.",
            "Confirmar pinça CC externa 500 A adequada, orientada e a zero. Para medição diferencial da bateria: só cabo negativo junto ao borne, seta para o borne, consumidores desligados salvo ignição II e luzes interiores. Sem deteção automática da pinça.",
            "Bevestig geschikte externe 500 A DC-tang, gericht en genuld. Voor differentiële accumeting: alleen minkabel bij pool, pijl naar pool, verbruikers uit behalve contact II en binnenlicht. Geen automatische tangdetectie.",
            "適切な外部500A DCクランプの方向とゼロ調整を確認。バッテリー差分測定は負極ケーブルのみ、端子近くで矢印を端子へ、イグニッションIIと室内灯以外の負荷を切る。クランプ自動検出なし。");
        if(QMessageBox::question(this,choice,clamp,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
        if(!stoppedCheck(choices.at(33))||!ready())return;
        const QStringList available{choices.at(17),choices.at(21),choices.at(19),choices.at(20),choices.at(18),
            tb("Ventilateur compartiment moteur : courant","Engine bay fan: current","Motorraumlüfter: Strom","Ventilatore vano motore: corrente","Ventilador vano motor: corriente","Ventoinha compartimento motor: corrente","Motorruimteventilator: stroom","エンジン室ファン：電流"),choices.at(22)};
        bool selected=false;
        const auto output=WorkshopInputDialog::getItem(this,choice,tb("Sortie réellement présente","Output actually fitted","Tatsächlich vorhandener Ausgang","Uscita realmente presente","Salida realmente instalada","Saída realmente presente","Werkelijk aanwezige uitgang","実装出力"),available,0,false,&selected);
        if(!selected||!ready())return;
        const int index=available.indexOf(output);
        if(index<0||index>=available.size())return;
        EcuCommunicationLog::note(QStringLiteral("DDBR3913 host current menu; battery and stopped prechecks passed; external clamp confirmed; output=%1").arg(index));
        // Use the full existing standalone procedures, including A/C cleanup
        // and the isolated-bench option for the cruise relay.
        if(index==5){runTestBookCurrent(output,5);return;}
        const int mapped[]={17,21,19,20,18,-1,22};
        kind=mapped[index];
        choice=choices.at(kind);
        // Keep the guided overall result inconclusive; the selected test
        // records its own evidence but is not a global current-drain verdict.
    }
    if(kind==44){
        // FANSWI6: passive high-speed fan request observation, not an output test.
        auto *const worker=m_testBookWorker;
        const auto origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&
            worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&
            m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const auto instruction=tb("Véhicule immobilisé, frein serré, point mort ou P, contact mis. Rester éloigné des ventilateurs. Observer uniquement la demande électrique du pressostat trinaire ; ne pas shunter ni modifier le circuit frigorifique.","Vehicle stationary, parking brake applied, neutral or P, ignition on. Stay clear of fans. Observe only the trinary pressure switch request; do not bridge or modify the refrigerant circuit.","Fahrzeug steht, Feststellbremse, N oder P, Zündung an. Abstand zu Lüftern halten. Nur Anforderung des Trinärdruckschalters beobachten; Kältemittelkreis nicht überbrücken oder verändern.","Veicolo fermo, freno inserito, N o P, quadro acceso. Stare lontani dalle ventole. Osservare solo la richiesta del pressostato trinary; non ponticellare né modificare il circuito frigorifero.","Vehículo inmóvil, freno aplicado, N o P, contacto puesto. Mantenerse lejos de ventiladores. Observar solo la solicitud del presostato trinario; no puentear ni modificar el circuito frigorífico.","Veículo parado, travão acionado, N ou P, ignição ligada. Afastar-se dos ventiladores. Observar apenas o pedido do pressóstato trinário; não ligar em ponte nem alterar o circuito frigorífico.","Voertuig stil, handrem, N of P, contact aan. Blijf uit de buurt van ventilatoren. Observeer alleen de aanvraag van de trinaire drukschakelaar; overbrug of wijzig het koelmiddelcircuit niet.","車両固定、駐車ブレーキ、NまたはP、イグニッションON。ファンから離れる。三段圧力スイッチの要求のみ観測。冷媒回路の短絡や改造は禁止。");
        if(QMessageBox::question(this,choice,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
        const int scope=Mems2JAcquisition::WorkshopSwitch,prior=worker->acquisitionNeeds2J();
        const auto sameScope=[&](){return worker==m_testBookWorker&&EcuCommunicationLog::currentPath()==origin&&worker->acquisitionNeeds2J()==scope;};
        const auto baseline=worker->mems2jValues().value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto started=QDateTime::currentMSecsSinceEpoch();
        Reading sample;bool received=false;
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        bool active=true;
        const auto abort=[&](){active=false;pending.reject();};
        connect(worker,&MEMSInterface::readError,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::disconnected,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,[&](const QVariantMap &values,const QString &family,const QStringList &){
            if(!active)return;
            if(!ready()||!sameScope()){abort();return;}
            if(family!=QStringLiteral("MEMS2J"))return;
            if(!fanRequestReading(values,QDateTime::currentMSecsSinceEpoch(),baseline,started,sample))return;
            received=true;active=false;pending.accept();
        },Qt::QueuedConnection);
        QElapsedTimer elapsed;elapsed.start();QTimer timer;timer.setInterval(100);
        connect(&timer,&QTimer::timeout,&pending,[&](){if(!ready()||!sameScope()||elapsed.elapsed()>15000)abort();});
        worker->set2JAcquisitionScope(scope,false);timer.start();
        const int outcome=pending.exec();active=false;timer.stop();
        const bool owned=sameScope();if(owned)worker->set2JAcquisitionScope(prior,false);
        const bool observed=owned&&ready()&&outcome==QDialog::Accepted&&received&&MemsStructuredSample::fresh(sample.at,QDateTime::currentMSecsSinceEpoch());
        const auto state=observed?tb("État électrique reçu : %1. Ne confirme ni la vitesse réelle ni le fonctionnement du ventilateur ou du pressostat.","Received electrical state: %1. Does not confirm actual fan speed or fan/pressure switch operation.","Elektrischer Zustand empfangen: %1. Keine Bestätigung der tatsächlichen Lüfterdrehzahl oder Funktion von Lüfter/Druckschalter.","Stato elettrico ricevuto: %1. Non conferma velocità reale né funzionamento di ventola/pressostato.","Estado eléctrico recibido: %1. No confirma velocidad real ni funcionamiento del ventilador/presostato.","Estado elétrico recebido: %1. Não confirma velocidade real nem funcionamento do ventilador/pressóstato.","Elektrische toestand ontvangen: %1. Bevestigt geen werkelijke ventilatorsnelheid of werking van ventilator/drukschakelaar.","電気状態を受信：%1。ファン実速度やファン・圧力スイッチの作動は未確認。").arg(sample.value==1?QStringLiteral("1"):QStringLiteral("0")):tbIncomplete();
        if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("FANSWI6 passive valid=%1 electrical_state=%2; physical operation unverified").arg(observed?1:0).arg(observed?int(sample.value):-1));
        workshopVerdict(QStringLiteral("2J"),44,WorkshopState::Incomplete,state);
        if(ready())workshopInformation(this,choice,state);
        return;
    }
    if(kind==43){
        // DRIVESW6 is a passive signal transition check, not DDBR6001/6002.
        auto *const worker=m_testBookWorker;
        const auto origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&
            worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&
            m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const QStringList types{tb("Automatique","Automatic","Automatik","Automatico","Automático","Automática","Automaat","AT"),
            tb("Manuelle","Manual","Schaltgetriebe","Manuale","Manual","Manual","Handbak","MT"),
            tb("Inconnu","Unknown","Unbekannt","Sconosciuto","Desconocido","Desconhecido","Onbekend","不明")};
        bool confirmed=false;
        const auto type=WorkshopInputDialog::getItem(this,choice,tb("Type de transmission réel","Actual transmission type","Tatsächlicher Getriebetyp","Tipo di cambio effettivo","Tipo real de transmisión","Tipo real de caixa","Werkelijk transmissietype","実車の変速機形式"),types,2,false,&confirmed);
        if(!confirmed||!ready())return;
        if(type!=types.at(0)){
            const auto note=tb("Boîte manuelle ou type inconnu : contrôle non applicable ou non concluant.","Manual transmission or unknown type: not applicable or inconclusive.","Schaltgetriebe oder unbekannter Typ: nicht anwendbar oder nicht schlüssig.","Cambio manuale o tipo sconosciuto: non applicabile o inconcludente.","Cambio manual o tipo desconocido: no aplicable o no concluyente.","Caixa manual ou tipo desconhecido: não aplicável ou inconclusivo.","Handbak of onbekend type: niet van toepassing of onbeslist.","MT車または不明：対象外または判定不能。");
            workshopVerdict(QStringLiteral("2J"),43,WorkshopState::Incomplete,note);
            workshopInformation(this,choice,note);return;
        }
        const auto instruction=tb("Boîte automatique uniquement. Véhicule immobilisé sur sol plat, frein de stationnement serré, pied sur le frein, moteur arrêté, contact mis. Ne déplacer le sélecteur que si le constructeur l'autorise moteur arrêté, sans forcer le verrouillage. Revenir en P. Lecture seule, 15 s maximum.","Automatic transmission only. Level ground, parking brake applied, foot on brake, engine off, ignition on. Move selector only if permitted by the manufacturer with engine stopped; never force interlock. Return to P. Read only, max 15 s.","Nur Automatik. Ebene Fläche, Feststellbremse, Fußbremse, Motor aus, Zündung an. Wählhebel nur nach Herstellervorgabe bei Motor aus bewegen; Sperre nicht erzwingen. Zurück nach P. Nur Lesen, max. 15 s.","Solo cambio automatico. Piano, freno di stazionamento e pedale freno, motore spento, quadro acceso. Muovere il selettore solo se consentito dal costruttore a motore spento; non forzare il blocco. Tornare in P. Sola lettura, max 15 s.","Solo cambio automático. Suelo plano, freno de estacionamiento y pedal de freno, motor parado, contacto puesto. Mover selector solo si el fabricante lo permite con motor parado; no forzar bloqueo. Volver a P. Solo lectura, máx. 15 s.","Só caixa automática. Piso plano, travão de estacionamento e pedal do travão, motor parado, ignição ligada. Mover seletor só se permitido pelo fabricante com motor parado; não forçar bloqueio. Voltar a P. Só leitura, máx. 15 s.","Alleen automaat. Vlakke grond, handrem, voetrem, motor uit, contact aan. Keuzehendel alleen volgens fabrikant bij stilstaande motor bewegen; vergrendeling niet forceren. Terug naar P. Alleen uitlezen, max. 15 s.","AT車のみ。平坦地、駐車ブレーキ、ブレーキペダル、エンジン停止、イグニッションON。メーカーが停止中の操作を許可する場合のみセレクター操作。ロックを無理に解除しない。Pに戻す。読取りのみ、最大15秒。");
        if(QMessageBox::question(this,choice,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
        const int scope=Mems2JAcquisition::WorkshopSwitch,prior=worker->acquisitionNeeds2J();
        const auto sameScope=[&](){return worker==m_testBookWorker&&EcuCommunicationLog::currentPath()==origin&&worker->acquisitionNeeds2J()==scope;};
        const auto baseline=worker->mems2jValues().value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto started=QDateTime::currentMSecsSinceEpoch();
        Series series;series.begin(baseline);
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        bool active=true;
        const auto abort=[&](){active=false;pending.reject();};
        connect(worker,&MEMSInterface::readError,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::disconnected,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,[&](const QVariantMap &values,const QString &family,const QStringList &){
            if(!active)return;
            if(!ready()||!sameScope()){abort();return;}
            if(family!=QStringLiteral("MEMS2J"))return;
            Reading sample;
            if(!driveSwitchReading(values,QDateTime::currentMSecsSinceEpoch(),baseline,started,sample))return;
            series.add(sample);
            if(series.interrupted){abort();return;}
            if(driveSwitchChanged(series,QDateTime::currentMSecsSinceEpoch())){active=false;pending.accept();}
        },Qt::QueuedConnection);
        QElapsedTimer elapsed;elapsed.start();QTimer timer;timer.setInterval(100);
        connect(&timer,&QTimer::timeout,&pending,[&](){if(!ready()||!sameScope()||elapsed.elapsed()>15000)abort();});
        worker->set2JAcquisitionScope(scope,false);timer.start();
        const int outcome=pending.exec();active=false;timer.stop();
        const bool owned=sameScope();if(owned)worker->set2JAcquisitionScope(prior,false);
        const bool changed=owned&&ready()&&outcome==QDialog::Accepted&&driveSwitchChanged(series,QDateTime::currentMSecsSinceEpoch());
        const auto state=changed?tb("Les deux états électriques ont été reçus. Cela confirme uniquement la variation du signal ECU, pas la position mécanique ni l'intégralité du circuit.","Both electrical states received. This confirms only ECU signal variation, not mechanical position or the entire circuit.","Beide elektrischen Zustände empfangen. Nur ECU-Signalwechsel bestätigt, nicht mechanische Stellung oder gesamter Stromkreis.","Ricevuti entrambi gli stati elettrici. Conferma solo la variazione del segnale ECU, non la posizione meccanica o l'intero circuito.","Recibidos ambos estados eléctricos. Solo confirma cambio de señal ECU, no posición mecánica ni todo el circuito.","Recebidos ambos os estados elétricos. Confirma só variação do sinal ECU, não a posição mecânica nem todo o circuito.","Beide elektrische toestanden ontvangen. Alleen ECU-signaalwisseling bevestigd, niet mechanische stand of de hele kring.","両方の電気状態を受信。ECU信号変化のみ確認。機械位置や回路全体は未確認。"):tb("Deux états électriques distincts non observés ; ne pas condamner le contacteur.","Two distinct electrical states not observed; do not condemn the switch.","Zwei verschiedene elektrische Zustände nicht beobachtet; Schalter nicht als defekt einstufen.","Due stati elettrici distinti non osservati; non dichiarare guasto l'interruttore.","No se observaron dos estados eléctricos distintos; no declarar averiado el interruptor.","Dois estados elétricos distintos não observados; não condenar o interruptor.","Geen twee verschillende elektrische toestanden waargenomen; schakelaar niet afkeuren.","異なる電気状態を2つ観測できず。スイッチの故障とは断定しない。");
        if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DRIVESW6 passive count=%1 changed=%2; mechanical polarity unknown").arg(series.count).arg(changed?1:0));
        workshopVerdict(QStringLiteral("2J"),43,changed?WorkshopState::Conform:WorkshopState::Incomplete,state);
        if(ready())workshopInformation(this,choice,state);
        return;
    }
    if(kind==42){
        // Expose the existing read-only worker path separately from active B2.
        auto *const worker=m_testBookWorker;
        const auto origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&
            worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&
            m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const QStringList profiles{QStringLiteral("Mini"),QStringLiteral("PR3 / R3R8"),QStringLiteral("R17 KV6"),
            tb("Autre / inconnu","Other / unknown","Andere / unbekannt","Altro / sconosciuto","Otro / desconocido","Outro / desconhecido","Anders / onbekend","その他 / 不明")};
        bool confirmed=false;
        const auto profile=WorkshopInputDialog::getItem(this,choice,tb("Véhicule réel","Actual vehicle","Tatsächliches Fahrzeug","Veicolo effettivo","Vehículo real","Veículo real","Werkelijk voertuig","実車"),profiles,0,false,&confirmed);
        const int profileIndex=profiles.indexOf(profile);
        if(!confirmed||profileIndex<0||!ready())return;
        const auto instruction=tb("Véhicule immobilisé, frein serré, point mort ou P, local ventilé. Moteur chaud au ralenti, pédale relâchée, consommateurs et climatisation coupés. Lecture seule ; aucun forçage du pas à pas.","Vehicle stationary, parking brake applied, neutral or P, ventilated area. Warm engine idling, pedal released, loads and A/C off. Read only; no stepper override.","Fahrzeug steht, Feststellbremse, N oder P, gut belüftet. Warmer Motor im Leerlauf, Pedal frei, Verbraucher und Klimaanlage aus. Nur Lesen; keine Schrittmotoransteuerung.","Veicolo fermo, freno inserito, N o P, area ventilata. Motore caldo al minimo, pedale rilasciato, utenze e clima spenti. Sola lettura; nessuna forzatura del motorino.","Vehículo inmóvil, freno aplicado, N o P, zona ventilada. Motor caliente al ralentí, pedal suelto, consumidores y climatización apagados. Solo lectura; sin forzado del motor paso a paso.","Veículo parado, travão acionado, N ou P, local ventilado. Motor quente ao ralenti, pedal solto, consumidores e ar condicionado desligados. Só leitura; sem forçamento do motor passo a passo.","Voertuig stil, handrem, N of P, ventilatie. Warme motor stationair, pedaal los, verbruikers en airco uit. Alleen uitlezen; geen stappenmotorsturing.","車両固定、駐車ブレーキ、NまたはP、換気。暖機後アイドル、ペダル解放、負荷・エアコン停止。読取りのみ、ステッパー強制なし。");
        if(QMessageBox::question(this,choice,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        quint64 token=0;bool received=false;QVariantMap report;
        connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int id,QVariantMap result){
            if(t!=token||id!=Mems2JProtocol::idleWorkshopObservationId())return;
            received=true;report=result;pending.accept();
        },Qt::QueuedConnection);
        token=worker->request2JIdleWorkshop(false,true,0);
        if(!token){workshopInformation(this,choice,tbIncomplete());return;}
        QTimer deadline;deadline.setSingleShot(true);
        connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
        deadline.start(15000);const int outcome=pending.exec();deadline.stop();
        if(!received)worker->cancel2JDiscreteTest(token);
        if(!ready())return;
        if(!received||outcome!=QDialog::Accepted){
            EcuCommunicationLog::note(QStringLiteral("DDBR5201 passive observation incomplete/cancelled"));
            workshopInformation(this,choice,tbIncomplete());return;
        }
        const auto verdict=warmIdleErrorObservation(report,profileIndex);
        int coolantTarget=0,oilTarget=0;
        const bool knownTargets=warmupTargets(profileIndex,coolantTarget,oilTarget);
        const auto temp=[&](const QString &key){
            bool ok=false;const double value=report.value(key).toDouble(&ok);
            return ok&&std::isfinite(value)?QString::number(value,'f',1):QStringLiteral("--");
        };
        const QString thermal=QStringLiteral("\n%1 | ECT: %2 / %3 °C | OIL: %4 / %5 °C").arg(profile,temp("coolant_c"),
            knownTargets?QString::number(coolantTarget):QStringLiteral("--"),temp("oil_c"),
            knownTargets?QString::number(oilTarget):QStringLiteral("--"));
        QString state=tbIncomplete();
        if(verdict==IdleErrorObservation::Within)state=tb("Écart de ralenti dans la plage ±50 tr/min.","Idle error within ±50 rpm.","Leerlaufabweichung innerhalb ±50 U/min.","Errore minimo entro ±50 giri/min.","Desviación del ralentí dentro de ±50 rpm.","Desvio do ralenti dentro de ±50 rpm.","Stationairafwijking binnen ±50 t/min.","アイドル偏差±50rpm以内。");
        else if(verdict==IdleErrorObservation::Below||verdict==IdleErrorObservation::Above)state=tb("Écart de ralenti hors plage ±50 tr/min.","Idle error outside ±50 rpm.","Leerlaufabweichung außerhalb ±50 U/min.","Errore minimo fuori ±50 giri/min.","Desviación del ralentí fuera de ±50 rpm.","Desvio do ralenti fora de ±50 rpm.","Stationairafwijking buiten ±50 t/min.","アイドル偏差±50rpm範囲外。");
        const auto note=tb("Observation seule : le test actif du moteur pas à pas reste distinct.","Observation only: the active stepper test remains separate.","Nur Beobachtung: aktiver Schrittmotortest bleibt getrennt.","Solo osservazione: il test attivo del motorino resta separato.","Solo observación: la prueba activa del motor paso a paso es independiente.","Só observação: o teste ativo do motor passo a passo permanece separado.","Alleen observatie: actieve stappenmotortest blijft afzonderlijk.","観測のみ。ステッパー能動試験は別。");
        const auto detail=verdict==IdleErrorObservation::Incomplete?QString():QStringLiteral("\nRPM: %1 | ΔRPM: %2 | IAC: %3").arg(report.value("rpm").toDouble()).arg(report.value("rpm_error").toDouble()).arg(report.value("idle_steps").toDouble());
        report.insert(QStringLiteral("thermal_profile"),profile);
        report.insert(QStringLiteral("thermal_targets_known"),knownTargets);
        report.insert(QStringLiteral("thermal_qualified"),passiveIdleTemperatureQualified(report,profileIndex));
        if(knownTargets){report.insert(QStringLiteral("coolant_target_c"),coolantTarget);report.insert(QStringLiteral("oil_target_c"),oilTarget);}
        EcuCommunicationLog::note(QStringLiteral("DDBR5201 passive idle observation verdict=%1 | ").arg(int(verdict))+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
        workshopVerdict(QStringLiteral("2J"),42,verdict==IdleErrorObservation::Within?WorkshopState::Conform:verdict==IdleErrorObservation::Incomplete?WorkshopState::Incomplete:WorkshopState::Fault,state+detail+thermal+QStringLiteral("\n\n")+note);
        workshopInformation(this,choice,state+detail+thermal+QStringLiteral("\n\n")+note);
        return;
    }
    if(kind==41){
        // POWERDOWN calls DDBR7910. Until the active tactic is verified,
        // report only a new request flag; never infer actual relay position.
        const auto origin=EcuCommunicationLog::currentPath();
        auto *const worker=m_testBookWorker;
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&
            worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&
            m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const auto scope=Mems2JAcquisition::WorkshopPowerdownRead;
        const int prior=worker->acquisitionNeeds2J();
        const auto sameScope=[&](){return worker==m_testBookWorker&&EcuCommunicationLog::currentPath()==origin&&worker->acquisitionNeeds2J()==scope;};
        const auto baseline=worker->mems2jValues().value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto started=QDateTime::currentMSecsSinceEpoch();
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);
        QLabel label(tb("Lecture passive de la demande ECU. Ne pas modifier le contact pendant la lecture.","Passive reading of ECU request. Do not change ignition during the read.","Passive Abfrage der ECU-Anforderung. Zündung währenddessen nicht ändern.","Lettura passiva della richiesta ECU. Non cambiare il quadro durante la lettura.","Lectura pasiva de solicitud ECU. No cambiar el contacto durante la lectura.","Leitura passiva do pedido ECU. Não alterar a ignição durante a leitura.","Passieve lezing ECU-aanvraag. Contact tijdens lezing niet wijzigen.","ECU要求の受動読取り。読取り中はイグニッションを変更しない。"),&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        Reading captured;bool received=false,active=true;
        const auto abort=[&](){active=false;pending.reject();};
        connect(worker,&MEMSInterface::readError,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::disconnected,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,[&](const QVariantMap &values,const QString &family,const QStringList &){
            if(!active)return;
            if(!ready()||!sameScope()){abort();return;}
            if(family!=QStringLiteral("MEMS2J")||!powerdownRequestReading(values,QDateTime::currentMSecsSinceEpoch(),baseline,started,captured))return;
            received=true;active=false;pending.accept();
        },Qt::QueuedConnection);
        QElapsedTimer elapsed;elapsed.start();QTimer timer;timer.setInterval(100);
        connect(&timer,&QTimer::timeout,&pending,[&](){if(!ready()||!sameScope()||elapsed.elapsed()>15000)abort();});
        worker->set2JAcquisitionScope(scope,false);timer.start();
        const int outcome=pending.exec();active=false;timer.stop();
        const bool owned=sameScope();if(owned)worker->set2JAcquisitionScope(prior,false);
        if(!received||outcome!=QDialog::Accepted||!owned||!ready()||
           !MemsStructuredSample::fresh(captured.at,QDateTime::currentMSecsSinceEpoch())){
            if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBR7910 passive request observation incomplete"));
            if(ready())workshopInformation(this,choice,tbIncomplete());
            return;
        }
        const auto state=captured.value==1?
            tb("Demande de prolongation de l'alimentation : active","Extended powerdown request: active","Anforderung Nachlauf: aktiv","Richiesta prolungamento alimentazione: attiva","Solicitud prolongación alimentación: activa","Pedido prolongamento alimentação: ativo","Aanvraag verlengde voeding: actief","電源保持要求：有効"):
            tb("Demande de prolongation de l'alimentation : inactive","Extended powerdown request: inactive","Anforderung Nachlauf: inaktiv","Richiesta prolungamento alimentazione: inattiva","Solicitud prolongación alimentación: inactiva","Pedido prolongamento alimentação: inativo","Aanvraag verlengde voeding: inactief","電源保持要求：無効");
        const auto caution=tb("Information ECU uniquement. Le bit de demande ne confirme ni la tension réelle ni la coupure du relais. Aucune commande d’actionneur envoyée ; test actif DDBR7910 non reproduit.","ECU information only. Request bit proves neither actual voltage nor relay cutoff. No actuator command sent; active DDBR7910 not reproduced.","Nur ECU-Information. Anforderungsbit bestätigt weder Spannung noch Relaisabschaltung. Kein Stellbefehl; aktiver DDBR7910 nicht nachgebildet.","Solo informazione ECU. Il bit non conferma tensione o disattivazione relè. Nessun comando attuatore; DDBR7910 attivo non riprodotto.","Solo información ECU. El bit no confirma tensión ni corte del relé. Sin orden de actuador; DDBR7910 activo no reproducido.","Apenas informação ECU. O bit não confirma tensão nem corte do relé. Sem comando de atuador; DDBR7910 ativo não reproduzido.","Alleen ECU-informatie. Bit bevestigt geen spanning of relaisuitschakeling. Geen actuatorcommando; actieve DDBR7910 niet nagebootst.","ECU情報のみ。要求ビットは実電圧やリレー遮断を証明しない。作動指令なし。DDBR7910能動試験は未再現。");
        EcuCommunicationLog::note(QStringLiteral("DDBR7910 passive 21/15 request=%1; relay physical state unknown").arg(captured.value==1?1:0));
        workshopVerdict(QStringLiteral("2J"),41,WorkshopState::Incomplete,state+QStringLiteral("\n\n")+caution);
        workshopInformation(this,choice,state+QStringLiteral("\n\n")+caution);
        return;
    }
    if(kind==40){
        // Controlled restart using the existing single serial owner. Original
        // DDBR3904 calls shutdown then DDBR2905; no SML return code is fabricated.
        auto *const worker=m_testBookWorker;
        const auto origin=EcuCommunicationLog::currentPath();
        const auto sameSession=[&](){return worker&&worker==m_testBookWorker&&EcuCommunicationLog::currentPath()==origin&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal;};
        if(!sameSession()||!worker->isConnected()||!diagnosticFresh()||!stoppedCheck(choices.at(33))||!sameSession()||!worker->isConnected())return;
        const auto instruction=tb("Contact mis, moteur arrêté. La liaison va être fermée puis réinitialisée. Aucun test précédent ne sera relancé automatiquement.","Ignition on, engine stopped. The link will be closed and reinitialized. No previous test will restart automatically.","Zündung ein, Motor aus. Verbindung wird geschlossen und neu initialisiert. Kein vorheriger Test wird automatisch wiederholt.","Quadro acceso, motore spento. Il collegamento sarà chiuso e reinizializzato. Nessun test precedente sarà ripetuto automaticamente.","Contacto puesto, motor parado. Se cerrará y reinicializará el enlace. No se repetirá automáticamente ninguna prueba anterior.","Ignição ligada, motor parado. A ligação será fechada e reinicializada. Nenhum teste anterior será repetido automaticamente.","Contact aan, motor uit. De verbinding wordt gesloten en opnieuw geïnitialiseerd. Geen eerdere test wordt automatisch herhaald.","イグニッションON、エンジン停止。通信を閉じて再初期化します。以前の試験は自動再開しません。");
        if(QMessageBox::question(this,choice,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!sameSession()||!worker->isConnected()||!diagnosticFresh())return;
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
        auto *confirm=buttons.button(QDialogButtonBox::Ok);confirm->setEnabled(false);
        quint64 token=0;bool received=false;QVariantMap report;
        connect(worker,&MEMSInterface::workshopSwitch2JLinkClosed,&pending,[&](quint64 t){
            if(t==token&&sameSession())confirm->setEnabled(true);
        },Qt::QueuedConnection);
        connect(&buttons,&QDialogButtonBox::accepted,&pending,[&](){
            if(!sameSession()){pending.reject();return;}confirm->setEnabled(false);worker->confirm2JWorkshopSwitchRestart(token);
        });
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int id,QVariantMap result){
            if(t!=token||id!=Mems2JProtocol::switchWorkshopRestartId())return;
            received=true;report=result;pending.accept();
        },Qt::QueuedConnection);
        token=worker->request2JWorkshopSwitchRestart(false,true);
        if(!token){workshopInformation(this,choice,tbIncomplete());return;}
        QTimer deadline;deadline.setSingleShot(true);connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
        deadline.start(60000);const int outcome=pending.exec();deadline.stop();
        if(!received)worker->cancel2JDiscreteTest(token);
        const bool complete=received&&outcome==QDialog::Accepted&&sameSession()&&worker->isConnected()&&linkRestartConfirmed(report);
        if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBR3904/2905 controlled link restart qualified=%1 | ").arg(complete?1:0)+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
        const auto conclusion=complete?tb("Liaison de diagnostic réinitialisée.","Diagnostic link reinitialized.","Diagnoseverbindung neu initialisiert.","Collegamento diagnostico reinizializzato.","Enlace de diagnóstico reinicializado.","Ligação de diagnóstico reinicializada.","Diagnoseverbinding opnieuw geïnitialiseerd.","診断通信再初期化完了。"):tbIncomplete();
        workshopVerdict(QStringLiteral("2J"),40,complete?WorkshopState::Conform:WorkshopState::Incomplete,conclusion);
        workshopInformation(this,choice,conclusion);
        return;
    }
    if(kind==33){
        const bool complete=stoppedCheck(choice);
        workshopVerdict(QStringLiteral("2J"),33,complete?WorkshopState::Conform:WorkshopState::Incomplete,QString());
        return;
    }
    const auto freshWorkshopFaults=[&](const QString &title,QVariantMap &captured)->bool{
        const auto origin=EcuCommunicationLog::currentPath();
        auto *const worker=m_testBookWorker;
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return false;
        // DDBR3900 calls DDBR3601. Wait for a new complete DTC receipt
        // from the existing acquisition, not an already displayed snapshot.
        const auto baseline=worker->mems2jValues().value(QStringLiteral("_faults_receipt_sequence")).toULongLong();
        const auto started=QDateTime::currentMSecsSinceEpoch();
        captured.clear();
        QDialog pending(this);pending.setWindowTitle(title);
        QVBoxLayout layout(&pending);
        QLabel waiting(tb("Attente d'une nouvelle lecture complète des défauts ECU.","Waiting for a new complete ECU fault read.","Warte auf neue vollständige ECU-Fehlerlesung.","Attesa nuova lettura completa guasti ECU.","Esperando nueva lectura completa de fallos ECU.","A aguardar nova leitura completa de falhas ECU.","Wacht op nieuwe volledige ECU-storingslezing.","新しい完全なECU故障読取りを待機。"),&pending);waiting.setWordWrap(true);layout.addWidget(&waiting);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        bool active=true;
        const auto abort=[&](){active=false;pending.reject();};
        connect(worker,&MEMSInterface::readError,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::disconnected,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,[&](const QVariantMap &values,const QString &family,const QStringList &){
            if(!active)return;
            if(!ready()){abort();return;}
            if(family!=QStringLiteral("MEMS2J")||values.value(QStringLiteral("_terminal_receipt")).toBool()||
               values.value(QStringLiteral("_faults_receipt_sequence")).toULongLong()<=baseline||
               MemsStructuredSample::receivedAt(values,QStringLiteral("faults_raw"))<started)return;
            const auto current=Mems2JProtocol::faultReportReceipt(values,QDateTime::currentMSecsSinceEpoch());
            if(!current.current||!current.complete)return;
            captured=values;active=false;pending.accept();
        },Qt::QueuedConnection);
        QElapsedTimer elapsed;elapsed.start();QTimer timer;timer.setInterval(100);
        connect(&timer,&QTimer::timeout,&pending,[&](){if(!ready()||elapsed.elapsed()>15000)abort();});
        timer.start();const int outcome=pending.exec();active=false;timer.stop();
        if(outcome!=QDialog::Accepted||!ready()){
            if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBR3601 host fresh fault read incomplete/cancelled"));
            return false;
        }
        return true;
    };
    if(kind==39){
        // DDBR3901 initial sequence: DDBR3907 -> DDBR4406 -> DDBR3900.
        // Confirm stopped state before the existing ROM test; host adaptation.
        auto *const worker=m_testBookWorker;
        const auto origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&
            worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&
            m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const auto explanation=tb("Bilan initial : batterie, moteur arrêté, résultat ROM/ADC mémorisé, nouvelle lecture des défauts. Un test complémentaire peut ensuite être choisi. Séquence constructeur partielle ; aucun verdict global.",
            "Initial check: battery, stopped engine, stored ROM/ADC result, fresh fault read. One follow-up test may then be selected. Partial manufacturer sequence; no overall verdict.",
            "Erstprüfung: Batterie, Motorstillstand, gespeichertes ROM/ADC-Ergebnis, neue Fehlerlesung. Danach kann ein weiterer Test gewählt werden. Herstellerablauf teilweise; kein Gesamturteil.",
            "Controllo iniziale: batteria, motore fermo, risultato ROM/ADC memorizzato, nuova lettura guasti. Poi si può scegliere un test aggiuntivo. Sequenza costruttore parziale; nessun esito globale.",
            "Comprobación inicial: batería, motor parado, resultado ROM/ADC memorizado, nueva lectura de fallos. Después se puede elegir una prueba adicional. Secuencia parcial; sin veredicto global.",
            "Verificação inicial: bateria, motor parado, resultado ROM/ADC memorizado, nova leitura de falhas. Depois pode escolher um teste adicional. Sequência parcial; sem resultado global.",
            "Initiële controle: accu, motor uit, opgeslagen ROM/ADC-resultaat, nieuwe foutlezing. Daarna kan één vervolgtest worden gekozen. Gedeeltelijk fabrikanttraject; geen totaaloordeel.",
            "初期点検：バッテリー、エンジン停止、記録ROM/ADC結果、新規故障読取り。その後追加試験を一つ選択可能。メーカー手順は部分的、総合判定なし。");
        if(QMessageBox::question(this,choice,explanation,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
        const auto incomplete=[&](const QString &stage){
            if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBR3901 initial check incomplete at ")+stage);
            if(ready())workshopInformation(this,choice,tbIncomplete()+QStringLiteral(" — ")+stage);
        };
        bool batteryPassed=false;
        runTestBookElectrical(5,choices.at(5),&batteryPassed);
        if(!batteryPassed||!ready()){incomplete(QStringLiteral("DDBR3907"));return;}
        if(!stoppedCheck(choices.at(33))||!ready()){incomplete(QStringLiteral("DDBR3905"));return;}
        QString selfTestCode;
        runTestBookActive(3,choices.at(3),&selfTestCode);
        if(!ready()||selfTestCode.isEmpty()){incomplete(QStringLiteral("DDBR4406"));return;}
        QVariantMap captured;
        if(!freshWorkshopFaults(choices.at(34),captured)||!ready()){incomplete(QStringLiteral("DDBR3900"));return;}
        const auto receipt=Mems2JProtocol::faultReportReceipt(captured,QDateTime::currentMSecsSinceEpoch());
        if(!receipt.current||!receipt.complete){incomplete(QStringLiteral("DDBR3900"));return;}
        QStringList faults;
        for(const auto &fault:receipt.faults)faults.append(fault);
        const auto detail=choices.at(5)+QStringLiteral(": ")+
            tb("dans la plage","within range","im Bereich","nell’intervallo","dentro del intervalo","dentro do intervalo","binnen bereik","範囲内")+
            QStringLiteral("\nDDBR3905: 0 RPM\nDDBR4406 (stored): ")+selfTestCode+
            QStringLiteral("\nDDBR3900: ")+tb("lecture reçue","read received","Lesung empfangen","lettura ricevuta","lectura recibida","leitura recebida","lezing ontvangen","読取り受信")+
            QStringLiteral("\n")+faults.join(QStringLiteral("\n"));
        EcuCommunicationLog::note(QStringLiteral("DDBR3901 initial sequence only | ")+detail);
        workshopInformation(this,choice,detail+QStringLiteral("\n\n")+explanation);
        if(!ready())return;
        // Exact card calls in DDBR3901; this is a manual host continuation,
        // not an emulation of the original conditional branch predicates.
        const QList<int> mapped{10,4,18,21,22,17,19,20,2,12,16,1,13,35,37};
        QStringList available;
        for(int index:mapped)available.append(choices.at(index));
        bool selected=false;
        const auto next=WorkshopInputDialog::getItem(this,choice,tb(
            "Choisir un test complémentaire réellement applicable ; annuler pour terminer. Chaque test conserve ses propres conditions et précautions.",
            "Select one actually applicable follow-up test; cancel to finish. Each test retains its own conditions and precautions.",
            "Einen tatsächlich zutreffenden Folgetest auswählen; Abbrechen beendet. Jeder Test behält seine eigenen Bedingungen und Vorsichtsmaßnahmen.",
            "Scegliere una prova aggiuntiva effettivamente applicabile; annullare per terminare. Ogni prova conserva condizioni e precauzioni proprie.",
            "Elegir una prueba adicional realmente aplicable; cancelar para finalizar. Cada prueba conserva sus condiciones y precauciones.",
            "Escolher um teste adicional realmente aplicável; cancelar para terminar. Cada teste mantém as suas condições e precauções.",
            "Kies één daadwerkelijk toepasselijke vervolgtest; annuleer om te stoppen. Elke test behoudt eigen voorwaarden en voorzorgsmaatregelen.",
            "実車に適用可能な追加試験を一つ選択。取消で終了。各試験固有の条件と注意事項は維持。"),available,0,false,&selected);
        const int index=available.indexOf(next);
        if(!selected||index<0||!ready())return;
        const int target=mapped.at(index);
        // Current and active output paths must re-check the stopped state
        // after the initial summary and the selection dialog.
        if(target==10||target==4||target==18||target==21||target==22||
           target==17||target==19||target==20||target==16||target==1||target==35||target==37){
            if(!stoppedCheck(choices.at(33))||!ready())return;
        }
        EcuCommunicationLog::note(QStringLiteral("DDBR3901 manual follow-up selected | ")+next);
        dispatchWorkshopTest(target,QStringLiteral("2J"));
        return;
    }
    if(kind==34){
        QVariantMap captured;
        if(!freshWorkshopFaults(choice,captured)||!sameSession())return;
        const auto receipt=Mems2JProtocol::faultReportReceipt(captured,QDateTime::currentMSecsSinceEpoch());
        const auto status=QStringLiteral("DTC RX: %1 | complete: %2 | interpreted: %3").arg(receipt.current?1:0).arg(receipt.complete?1:0).arg(receipt.interpreted()?1:0);
        const auto caution=tb("Synthèse des défauts disponibles dans la lecture normale. Aucun effacement ni verdict d'absence de panne. Les groupes et branches originaux du CD ne sont pas intégralement reproduits.",
            "Summary of faults available in normal acquisition. No clearing or no-fault verdict. Original CD groups and branches are not fully reproduced.",
            "Übersicht der Fehler aus normaler Abfrage. Keine Löschung oder Fehlerfreiheitsbewertung. Originalgruppen und Zweige der CD nicht vollständig nachgebildet.",
            "Riepilogo guasti disponibili nella lettura normale. Nessuna cancellazione né verdetto di assenza guasti. Gruppi e rami CD non riprodotti integralmente.",
            "Resumen de fallos disponibles en lectura normal. Sin borrado ni veredicto de ausencia de avería. Grupos y ramas originales del CD no reproducidos íntegramente.",
            "Resumo de falhas disponíveis na leitura normal. Sem apagar nem declarar ausência de avaria. Grupos e ramos originais do CD não reproduzidos integralmente.",
            "Overzicht storingen uit normale uitlezing. Geen wissen of oordeel storingsvrij. Oorspronkelijke cd-groepen en vertakkingen niet volledig nagebootst.",
            "通常読取りの故障一覧。消去・故障なし判定は行わない。CDの元のグループと分岐は未完全再現。");
        if(!receipt.current||!receipt.complete){
            EcuCommunicationLog::note(QStringLiteral("DDBR3900 incomplete | ")+status);
            workshopInformation(this,choice,tbIncomplete()+QStringLiteral("\n")+status);
            return;
        }
        QStringList faults;
        for(const auto &fault:receipt.faults)faults.append(fault);
        const auto detail=status+QStringLiteral("\n")+faults.join(QStringLiteral("\n"));
        workshopVerdict(QStringLiteral("2J"),34,faults.isEmpty()?WorkshopState::Incomplete:WorkshopState::Fault,detail);
        EcuCommunicationLog::note(QStringLiteral("DDBR3900 host fault summary | ")+detail);
        if(QMessageBox::question(this,choice,detail+QStringLiteral("\n\n")+caution+QStringLiteral("\n\n")+
            tb("Ouvrir l'orientation des défauts de capteurs DDBR3600 ?","Open DDBR3600 sensor fault guidance?","DDBR3600 Sensorfehler-Hilfe öffnen?","Aprire guida guasti sensori DDBR3600?","¿Abrir orientación de fallos de sensores DDBR3600?","Abrir orientação de falhas de sensores DDBR3600?","DDBR3600 sensorstoringsadvies openen?","DDBR3600センサー故障案内を開きますか？"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!sameSession())return;
        kind=27;choice=choices.at(kind);
    }
    if(kind==29){
        // Reference view of the existing DDBR3902 parameters; no programming.
        const auto origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return m_testBookWorker&&m_testBookWorker->isConnected()&&m_testBookWorker->ecuFamily()==MemsEcuFamily::Mems2J&&m_testBookWorker->diagnosticMode()==MemsDiagnosticMode::Normal&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const QStringList profiles{QStringLiteral("Mini MPI"),QStringLiteral("PR3 / MGF"),QStringLiteral("R17KV6 / Rover 800")};
        bool confirmed=false;
        const auto profile=WorkshopInputDialog::getItem(this,choice,tb("Sélectionner le véhicule réel, sans modifier le calculateur","Select actual vehicle without changing the ECM","Tatsächliches Fahrzeug wählen, ohne ECU zu ändern","Selezionare il veicolo reale senza modificare ECM","Seleccionar vehículo real sin modificar ECM","Selecionar veículo real sem alterar ECM","Werkelijk voertuig kiezen zonder ECM te wijzigen","ECMを変更せず実車を選択"),profiles,0,false,&confirmed);
        const int index=profiles.indexOf(profile);
        if(!confirmed||index<0||!ready())return;
        const QStringList bands{QStringLiteral("MILE3 >500 mi (~850 km)"),QStringLiteral("MILE2 100–500 mi (~160–850 km)"),QStringLiteral("MILE1 <100 mi (~160 km)")};
        const auto band=WorkshopInputDialog::getItem(this,choice,tb("Tranche du CD correspondant au kilométrage réel ; annuler si incertaine.","CD band matching actual mileage; cancel if uncertain.","CD-Bereich der tatsächlichen Laufleistung; bei Zweifel abbrechen.","Fascia CD del chilometraggio reale; annullare se incerta.","Tramo CD del kilometraje real; cancelar si incierto.","Faixa CD da quilometragem real; cancelar se incerta.","CD-klasse bij werkelijke kilometerstand; annuleer bij twijfel.","実走行距離に対応するCD区分。不明なら取消。"),bands,0,false,&confirmed);
        const int bandIndex=bands.indexOf(band);
        if(!confirmed||bandIndex<0||!ready())return;
        const auto vehicle=index==0?Vehicle::Mini:index==1?Vehicle::PR3:Vehicle::R17KV6;
        const auto mileage=mileageFromDescendingChoice(bandIndex);
        double mapLow=0,mapHigh=0;mapLimits(vehicle,mapLow,mapHigh,mileage);
        const auto stepper=stepperReference(vehicle,mileage);
        int coolant=0,oil=0;if(!warmupTargets(index,coolant,oil))return;
        const auto detail=profile+QStringLiteral(" | ")+band+
            QStringLiteral("\nECT / OIL: %1 / %2 °C\nMAP: %3–%4 kPa\nIAC min/nom/max: %5/%6/%7\nIS_TESTSTEPS: %8 | FTHROTPOTRANGE: 80").arg(coolant).arg(oil).arg(mapLow).arg(mapHigh).arg(stepper.low).arg(stepper.nominal).arg(stepper.high).arg(index==0?50:index==1?25:13);
        const auto note=tb("Références du CD uniquement. Les paramètres SML bruts ne sont pas des commandes. Le critère TPS de DDBR5704 reste une ouverture de 85 degrés ; le paramètre 80 ne le remplace pas. Aucun réglage ni écriture de calibration.","CD references only. Raw SML parameters are not commands. DDBR5704 TPS criterion remains 85 degrees opening; parameter 80 does not replace it. No adjustment or calibration write.","Nur CD-Referenzen. SML-Rohparameter sind keine Befehle. DDBR5704 verlangt weiterhin 85 Grad Öffnung; Parameter 80 ersetzt dies nicht. Keine Einstellung oder Kalibrierungsschreibung.","Solo riferimenti CD. Parametri SML grezzi non sono comandi. DDBR5704 richiede 85 gradi di apertura; il parametro 80 non lo sostituisce. Nessuna regolazione o scrittura calibrazione.","Solo referencias CD. Parámetros SML brutos no son órdenes. DDBR5704 requiere apertura de 85 grados; el parámetro 80 no lo sustituye. Sin ajuste ni escritura de calibración.","Apenas referências CD. Parâmetros SML brutos não são comandos. DDBR5704 mantém abertura de 85 graus; parâmetro 80 não substitui. Sem ajuste nem escrita de calibração.","Alleen CD-referenties. Ruwe SML-parameters zijn geen opdrachten. DDBR5704 vereist 85 graden opening; parameter 80 vervangt dit niet. Geen afstelling of kalibratieschrijving.","CD基準のみ。SML生パラメータは指令ではない。DDBR5704の開度85度基準を80で置換しない。調整・校正書込なし。");
        EcuCommunicationLog::note(QStringLiteral("DDBR3902 reference only | ")+detail);
        workshopInformation(this,choice,detail+QStringLiteral("\n\n")+note);
        return;
    }
    bool subsystemWarmTarget=false;
    if(kind==28||kind==31){
        // DDBR8002 scheduler and DDBR2907 direct calls are separate cards.
        const bool subsystem=kind==31;
        // Proven direct calls and single-test dependencies; no full scheduler emulation.
        const QString origin=EcuCommunicationLog::currentPath();
        auto *const dispatchWorker=m_testBookWorker;
        const auto ready=[&](){return dispatchWorker&&m_testBookWorker==dispatchWorker&&m_testBookWorker->isConnected()&&
            m_testBookWorker->ecuFamily()==MemsEcuFamily::Mems2J&&
            m_testBookWorker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
            m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&
            EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const QList<int> mapped=subsystem?QList<int>{4,13,1,0,8,6,12,10,2,23,3,9}:QList<int>{4,13,17,0,1,8,9,6,12,10};
        QStringList available;
        for(int index:mapped)available.append(choices.at(index));
        bool accepted=false;
        const QString selected=WorkshopInputDialog::getItem(this,choice,
            tb("Sélection manuelle. Les prérequis connus sont exécutés avant le test choisi ; chaque étape est annulable. Ordre complet du constructeur non reproduit.",
               "Manual selection. Known prerequisites run before the selected test; each step is cancellable. Full manufacturer order not reproduced.",
               "Manuelle Auswahl. Bekannte Voraussetzungen werden vor dem gewählten Test geprüft; jeder Schritt ist abbrechbar. Vollständige Herstellerreihenfolge nicht nachgebildet.",
               "Selezione manuale. I prerequisiti noti precedono il test scelto; ogni fase è annullabile. Sequenza completa del costruttore non riprodotta.",
               "Selección manual. Los requisitos conocidos preceden a la prueba elegida; cada etapa se puede cancelar. Orden completo del fabricante no reproducido.",
               "Seleção manual. Os pré-requisitos conhecidos precedem o teste escolhido; cada etapa pode ser cancelada. Ordem completa do fabricante não reproduzida.",
               "Handmatige selectie. Bekende voorwaarden worden vóór de gekozen test gecontroleerd; elke stap kan worden geannuleerd. Volledige fabrieksvolgorde niet nagebootst.",
               "手動選択。選択した試験の前に既知の前提条件を確認します。各段階は中止可能。メーカーの全順序は未再現。"),
            available,0,false,&accepted);
        const int selectedIndex=available.indexOf(selected);
        if(!accepted||selectedIndex<0||!ready())return;
        kind=mapped[selectedIndex];
        choice=choices.at(kind);
        subsystemWarmTarget=subsystem&&(kind==0||kind==8||kind==9);
        if(!origin.isEmpty())
            EcuCommunicationLog::note((subsystem?QStringLiteral("DDBR2907 manual dispatch selected="):QStringLiteral("DDBR8002 manual dispatch selected="))+choice);
        // DDBR2907 ACSWTEST -> NOTFITTED before DOTESTS.
        // Operator confirmation is a host adaptation, not the original SML operand.
        if(kind==13){
            const auto response=QMessageBox::question(this,choice,tb("Climatisation réellement équipée ?","A/C actually fitted?","Klimaanlage tatsächlich vorhanden?","Climatizzatore effettivamente presente?","¿Climatización realmente instalada?","Ar condicionado realmente equipado?","Airco daadwerkelijk aanwezig?","エアコン装備あり？"),QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::Cancel);
            if(!ready())return;
            if(response!=QMessageBox::Yes){
                EcuCommunicationLog::note(response==QMessageBox::No?QStringLiteral("DDBR2907 ACSWTEST host NOTFITTED"):QStringLiteral("DDBR2907 ACSWTEST cancelled"));
                return;
            }
        }
        // DDBR2907 O2STEST only calls O2STESTA for its positive branch.
        // The exact SML predicate is unknown; ask whether the sensor is fitted.
        // The standalone DDBR5405 assistant remains available independently.
        if(subsystem&&kind==6){
            const auto response=QMessageBox::question(this,choice,
                tb("Confirmer que le véhicule possède une sonde lambda et poursuivre vers DDBR5405 ?",
                   "Confirm that the vehicle has an oxygen sensor and continue to DDBR5405?",
                   "Bestätigen, dass das Fahrzeug eine Lambdasonde hat, und mit DDBR5405 fortfahren?",
                   "Confermare che il veicolo ha una sonda lambda e proseguire con DDBR5405?",
                   "¿Confirmar que el vehículo dispone de sonda lambda y continuar con DDBR5405?",
                   "Confirmar que o veículo tem uma sonda lambda e continuar para DDBR5405?",
                   "Bevestigen dat het voertuig een lambdasonde heeft en doorgaan naar DDBR5405?",
                   "車両に酸素センサーがあることを確認し、DDBR5405に進みますか？"),
                QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::Cancel);
            if(!ready())return;
            EcuCommunicationLog::note(response==QMessageBox::Yes?QStringLiteral("DDBR2907 O2STEST host confirmation; DDBR5405 offered"):response==QMessageBox::No?QStringLiteral("DDBR2907 O2STEST host not fitted"):QStringLiteral("DDBR2907 O2STEST cancelled"));
            if(response!=QMessageBox::Yes)return;
        }
        if(!ready())return;
        // The five one-letter orders are proven in DDBR2907 (lot 129).
        // Their positions in the DDBR8002 mask all select dependency K.
        const int originalId=guidedKOrderId(kind);
        bool prerequisitesQualified=false;
        if(originalId){
            // Single-test scheduler path: DDBR3907 then ENGOFF. Do not treat
            // these internal IDs or the mask as ECU commands.
            const QString order=guidedKOrder(kind);
            if(order.isEmpty())return;
            EcuCommunicationLog::note(QStringLiteral("DDBR8002 single order=%1 id=%2 dependency=K").arg(order).arg(originalId));
            bool batteryPassed=false;
            runTestBookElectrical(5,choices.at(5),&batteryPassed);
            if(!batteryPassed||!ready()){
                if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBR8002 prerequisite DDBR3907 not met"));return;
            }
            if(!ready()||!stoppedCheck(choices.at(33))||!ready()){
                if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("DDBR8002 prerequisite DDBR3905 not met"));return;
            }
            EcuCommunicationLog::note(QStringLiteral("DDBR8002 prerequisite K observed; selected test offered id=%1").arg(originalId));
            prerequisitesQualified=true;
        }
        // Continue through the existing test handler with its own prerequisites.
        // Transfer only its actual conclusion, not the battery/ENGOFF verdict.
        if(!ready())return;
        // Warm paths must keep prerequisite evidence on the parent and only
        // open the child capture once both warm-engine checks have succeeded.
        // DDBR2907 CRANKTEST, CAMTEST and ECUCHECK call their cards
        // directly (lot 130), without the DDBR8002 dependency scheduler.
        // Preserve the verdict produced by each existing handler, including
        // incomplete stored ECM self-test results. O2STEST is conditional
        // and its original predicate is not yet established.
        const bool directTarget=subsystem&&(kind==2||kind==23||kind==3);
        if(!subsystemWarmTarget)guidedCapture.start(kind,choice,prerequisitesQualified||directTarget,false,directTarget);
    }
    if(kind==27){
        // DDBR3600 ACTFAULT/INTFAULT/CORRSERV. Use independently established
        // 61/19 bit roles; the original TestBook branch predicates are not decoded.
        const QString origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return m_testBookWorker&&m_testBookWorker->isConnected()&&
            m_testBookWorker->ecuFamily()==MemsEcuFamily::Mems2J&&m_showing2J&&
            m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&
            EcuCommunicationLog::currentPath()==origin;};
        if(!ready())return;
        const QStringList names{
            tb("MAP","MAP","MAP","MAP","MAP","MAP","MAP","MAP"),
            tb("Air admission","Intake air","Ansaugluft","Aria aspirata","Aire admisión","Ar de admissão","Inlaatlucht","吸気温"),
            tb("Papillon","Throttle","Drosselklappe","Farfalla","Mariposa","Borboleta","Gasklep","スロットル"),
            tb("Liquide de refroidissement","Coolant","Kühlmittel","Refrigerante","Refrigerante","Líquido de arrefecimento","Koelvloeistof","冷却水"),
            tb("Lambda banc 1","Oxygen bank 1","Lambda Bank 1","Lambda bancata 1","Lambda banco 1","Lambda banco 1","Lambda bank 1","O2バンク1"),
            tb("Lambda banc 2","Oxygen bank 2","Lambda Bank 2","Lambda bancata 2","Lambda banco 2","Lambda banco 2","Lambda bank 2","O2バンク2"),
            tb("Température carburant","Fuel temperature","Kraftstofftemperatur","Temperatura carburante","Temperatura combustible","Temperatura combustível","Brandstoftemperatuur","燃料温"),
            tb("Température huile","Oil temperature","Öltemperatur","Temperatura olio","Temperatura aceite","Temperatura óleo","Olietemperatuur","油温"),
            tb("Température extérieure","Ambient air temperature","Außentemperatur","Temperatura esterna","Temperatura exterior","Temperatura exterior","Buitentemperatuur","外気温")};
        const int low[]={5,5,5,4,5,5,4,4,4};
        const unsigned masks[]={1,2,4,4,16,32,8,16,64};
        bool confirmed=false;
        const QString selected=WorkshopInputDialog::getItem(this,choice,
            tb("Choisir le circuit du défaut","Select fault circuit","Fehlerstromkreis wählen","Selezionare circuito guasto","Elegir circuito del fallo","Selecionar circuito da falha","Kies storingscircuit","故障回路を選択"),names,0,false,&confirmed);
        const int i=names.indexOf(selected);
        if(!confirmed||i<0||!ready())return;
        const auto values=m_mems2jValues;
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto receipt=Mems2JProtocol::faultReportReceipt(values,now);
        const auto packet=MemsStructuredSample::diagnosticPayload(values.value(QStringLiteral("faults_raw")));
        const auto bits=Mems2JProtocol::faultComponents(packet).value(Mems2JProtocol::analogFaultComponent(low[i],masks[i]));
        bool present=false,historical=false,detected=false,missing=bits.isEmpty();
        for(const auto &bit:bits){
            using Role=Mems2JProtocol::FaultBitRole;
            using State=Mems2JProtocol::FaultBitState;
            if(bit.state==State::Unavailable){missing=true;continue;}
            if(bit.state!=State::Set)continue;
            if(bit.role==Role::Present)present=true;
            else if(bit.role==Role::Historical)historical=true;
            else if(bit.role==Role::Detected)detected=true;
        }
        const bool current=receipt.current&&receipt.complete&&!missing;
        workshopVerdict(QStringLiteral("2J"),27,current&&present?WorkshopState::Fault:WorkshopState::Incomplete,selected);
        const QString state=!current?QStringLiteral("incomplete"):
            present?QStringLiteral("present"):detected?QStringLiteral("detected_only"):
            historical?QStringLiteral("historical_only"):QStringLiteral("no_documented_fault");
        if(!origin.isEmpty()&&EcuCommunicationLog::currentPath()==origin)
            EcuCommunicationLog::note(QStringLiteral("DDBR3600 host guidance component=%1 state=%2 history=%3 detected=%4")
                .arg(Mems2JProtocol::analogFaultComponent(low[i],masks[i]),state)
                .arg(historical?1:0).arg(detected?1:0));
        if(!current||(!present&&detected)||(!present&&!historical)){
            workshopInformation(this,choice,selected+QStringLiteral("\n\n")+
                (!current?tb("Lecture DTC actuelle complète requise. Aucun diagnostic conclu.","A current complete DTC read is required. No diagnosis concluded.","Aktuelle vollständige DTC-Lesung erforderlich. Keine Diagnose.","Serve lettura DTC attuale completa. Nessuna diagnosi.","Se requiere lectura DTC actual completa. Sin diagnóstico.","É necessária leitura DTC atual completa. Sem diagnóstico.","Actuele volledige DTC-uitlezing vereist. Geen diagnose.","現在の完全なDTC読取りが必要。診断未確定。"):
                 detected?tb("Détection mémorisée : état actif ou intermittent non établi.","Latched detection: active or intermittent state not established.","Gespeicherte Erkennung: aktiv oder sporadisch nicht geklärt.","Rilevazione memorizzata: stato attivo o intermittente non accertato.","Detección registrada: estado activo o intermitente no establecido.","Deteção registada: estado ativo ou intermitente não estabelecido.","Opgeslagen detectie: actief of intermitterend niet vastgesteld.","記録済み検出：現在故障か間欠故障か未確定。"):
                 tb("Aucun défaut documenté reçu pour ce circuit. Cela ne prouve pas son bon fonctionnement.","No documented fault received for this circuit. This does not prove correct operation.","Kein dokumentierter Fehler für diesen Stromkreis empfangen. Kein Funktionsnachweis.","Nessun guasto documentato ricevuto. Non prova il funzionamento.","No se recibió fallo documentado. No demuestra el funcionamiento.","Nenhuma falha documentada recebida. Não comprova funcionamento.","Geen gedocumenteerde storing ontvangen. Geen bewijs van werking.","該当の記録済み故障なし。正常動作の証明ではない。")));
            return;
        }
        if(!present){
            workshopInformation(this,choice,selected+QStringLiteral("\n\n")+
                tb("Historique seul (orientation INTFAULT) : moteur arrêté, alimentation isolée avant débranchement. Contrôler verrouillage, engagement des contacts, corrosion, saleté, courts-circuits et dommages des connecteurs et du faisceau. L'intermittence n'est pas prouvée par une seule lecture.","History only (INTFAULT guidance): engine stopped, isolate power before unplugging. Inspect connector locking, pin seating, corrosion, dirt, shorts and harness damage. One read does not prove intermittency.","Nur Historie (INTFAULT-Hilfe): Motor aus, Versorgung vor Abstecken trennen. Verriegelung, Kontaktsitz, Korrosion, Schmutz, Kurzschlüsse und Kabelschäden prüfen. Eine Lesung beweist keinen sporadischen Fehler.","Solo storico (guida INTFAULT): motore spento, isolare alimentazione prima di scollegare. Controllare blocchi, contatti, corrosione, sporco, corti e cablaggio. Una lettura non prova intermittenza.","Solo histórico (orientación INTFAULT): motor parado, aislar alimentación antes de desconectar. Revisar cierres, terminales, corrosión, suciedad, cortos y cableado. Una lectura no prueba intermitencia.","Só histórico (orientação INTFAULT): motor parado, isolar alimentação antes de desligar. Verificar travas, contactos, corrosão, sujidade, curtos e cablagem. Uma leitura não prova intermitência.","Alleen historie (INTFAULT-advies): motor uit, voeding isoleren vóór losnemen. Controleer sluiting, contacten, corrosie, vuil, kortsluiting en kabelschade. Eén uitlezing bewijst geen intermitterende storing.","履歴のみ（INTFAULT案内）：エンジン停止、電源を遮断してから外す。ロック、端子、腐食、汚れ、短絡、配線損傷を点検。一度の読取りでは間欠故障を証明しない。"));
            return;
        }
        if(i>=4){
            workshopInformation(this,choice,selected+QStringLiteral("\n\n")+
                tb("Défaut présent. DDBR7999 : contrôle détaillé non disponible dans ce TestBook.","Present fault. DDBR7999: detailed check unavailable in this TestBook.","Aktiver Fehler. DDBR7999: Detailprüfung in diesem TestBook nicht verfügbar.","Guasto presente. DDBR7999: controllo dettagliato non disponibile in questo TestBook.","Fallo presente. DDBR7999: comprobación detallada no disponible en este TestBook.","Falha presente. DDBR7999: verificação detalhada indisponível neste TestBook.","Actieve storing. DDBR7999: detailcontrole niet beschikbaar in dit TestBook.","現在故障。DDBR7999：このTestBookでは詳細点検不可。"));
            return;
        }
        if(QMessageBox::question(this,choice,selected+QStringLiteral("\n\n")+
            tb("Défaut présent. Moteur arrêté, véhicule immobilisé. Ouvrir les contrôles électriques manuels LASTPOST pour ce circuit ?","Present fault. Engine stopped, vehicle stationary. Open manual LASTPOST electrical checks for this circuit?","Aktiver Fehler. Motor aus, Fahrzeug steht. Manuelle LASTPOST-Elektrikprüfung für diesen Stromkreis öffnen?","Guasto presente. Motore spento, veicolo fermo. Aprire controlli elettrici manuali LASTPOST per questo circuito?","Fallo presente. Motor parado, vehículo inmóvil. ¿Abrir controles eléctricos manuales LASTPOST para este circuito?","Falha presente. Motor parado, veículo imobilizado. Abrir verificações elétricas manuais LASTPOST deste circuito?","Actieve storing. Motor uit, voertuig stil. Handmatige LASTPOST-elektrische controles voor dit circuit openen?","現在故障。エンジン停止、車両固定。この回路のLASTPOST手動電気点検を開く？"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes&&ready())
            testBookLastPost(this,selected,origin,QStringLiteral("DDBR3600 ")+Mems2JProtocol::analogFaultComponent(low[i],masks[i]));
        return;
    }
    if(kind==26){runTestBookSwitch(true,choice,true);return;}
    if(kind==24){runTestBookStepperCircuit(this,choice,EcuCommunicationLog::currentPath());return;}
    const auto warmup=[&](const QString &choice,int profileIndex)->bool{
        auto *worker=m_testBookWorker;
        const QString origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
            worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
            m_structuredEcuName==QStringLiteral("MEMS 2J")&&EcuCommunicationLog::currentPath()==origin&&diagnosticFresh();};
        if(!ready())return false;
        const QStringList profiles{QStringLiteral("Mini"),QStringLiteral("PR3 / R3R8"),QStringLiteral("R17 KV6")};
        bool confirmed=false;
        if(profileIndex>=profiles.size())return false;
        const auto vehicle=profileIndex>=0?(confirmed=true,profiles.at(profileIndex)):WorkshopInputDialog::getItem(this,choice,tb("Véhicule réel","Actual vehicle","Tatsächliches Fahrzeug","Veicolo effettivo","Vehículo real","Veículo real","Werkelijk voertuig","実車"),profiles,0,false,&confirmed);
        int coolantTarget=0,oilTarget=0;
        if(!confirmed||!ready()||!warmupTargets(profiles.indexOf(vehicle),coolantTarget,oilTarget))return false;
        const QString instruction=tb(
            "Véhicule immobilisé, frein serré, point mort ou P, local ventilé. Laisser tourner au ralenti, surveiller la température réelle et arrêter en cas d’anomalie. Aucun forçage ECU. Annuler à tout moment.",
            "Vehicle stationary, parking brake, neutral or P, ventilated area. Let the engine idle, monitor actual temperature and stop if abnormal. No ECU override. Cancel at any time.",
            "Fahrzeug steht, Feststellbremse, N oder P, belüftet. Im Leerlauf laufen lassen, tatsächliche Temperatur überwachen und bei Auffälligkeit abstellen. Keine ECU-Zwangssteuerung. Jederzeit abbrechbar.",
            "Veicolo fermo, freno, N o P, area ventilata. Lasciare al minimo, sorvegliare la temperatura reale e fermare in caso di anomalia. Nessun forzamento ECU. Annullabile.",
            "Vehículo inmóvil, freno, N o P, zona ventilada. Dejar al ralentí, vigilar temperatura real y parar si hay anomalía. Sin forzado ECU. Cancelable.",
            "Veículo parado, travão, N ou P, zona ventilada. Deixar ao ralenti, vigiar temperatura real e parar se houver anomalia. Sem forçamento ECU. Cancelável.",
            "Voertuig stil, handrem, N of P, ventilatie. Stationair laten draaien, werkelijke temperatuur bewaken en stoppen bij afwijking. Geen ECU-forcering. Annuleerbaar.",
            "車両固定、駐車ブレーキ、NまたはP、換気。アイドル運転し実温度を監視、異常時停止。ECU強制作動なし。いつでも中止可能。");
        if(QMessageBox::question(this,choice,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return false;
        const auto baseline=worker->mems2jValues().value("_receipt_sequence").toULongLong();
        const auto startedAt=QDateTime::currentMSecsSinceEpoch();
        const int scope=Mems2JAcquisition::WorkshopWarmup,prior=worker->acquisitionNeeds2J();
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);
        QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        WarmupObservation sample;WarmupProgress progress;bool active=true,reached=false,haveCycle=false;
        QElapsedTimer elapsed;elapsed.start();qint64 lastCoolantMs=0,lastOilMs=0;
        const QString coolantLabel=tb("Liquide de refroidissement","Coolant","Kühlmittel","Refrigerante","Refrigerante","Líquido de arrefecimento","Koelvloeistof","冷却水");
        const QString oilLabel=tb("Huile","Oil","Öl","Olio","Aceite","Óleo","Olie","油温");
        const auto details=[&](){return QStringLiteral("%1: %2 / %3 °C | %4: %5 / %6 °C")
            .arg(coolantLabel,sample.coolantReceived?QString::number(sample.coolant.value,'f',1):QStringLiteral("--"))
            .arg(coolantTarget).arg(oilLabel,sample.oilReceived?QString::number(sample.oil.value,'f',1):QStringLiteral("--")).arg(oilTarget);};
        const QString waitLabel=tb("Attente huile","Oil wait","Ölwartezeit","Attesa olio","Espera aceite","Espera óleo","Wachttijd olie","油温待機");
        QString stopReason=QStringLiteral("operator_cancelled");
        const auto abort=[&](const char *reason){if(active){stopReason=QString::fromLatin1(reason);pending.reject();}};
        connect(worker,&MEMSInterface::readError,&pending,[&](){abort("read_error");},Qt::QueuedConnection);
        connect(worker,&MEMSInterface::disconnected,&pending,[&](){abort("disconnected");},Qt::QueuedConnection);
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,
            [&](const QVariantMap &values,const QString &family,const QStringList &){
                if(!active||family!=QStringLiteral("MEMS2J")||!ready()||worker->acquisitionNeeds2J()!=scope)return;
                WarmupObservation next;
                const auto nowWall=QDateTime::currentMSecsSinceEpoch();
                if(!warmupCycle(values,nowWall,baseline,startedAt,next))return;
                if(haveCycle&&next.rpm.sequence<=sample.rpm.sequence)return;
                sample=next;haveCycle=true;
                const auto ms=elapsed.elapsed();
                if(sample.coolantReceived)lastCoolantMs=ms;
                const bool wasCoolantReady=progress.coolantReached;
                if(sample.oilReceived)lastOilMs=ms;
                reached=progress.observe(sample,coolantTarget,oilTarget,ms,nowWall);
                if(!wasCoolantReady&&progress.coolantReached)lastOilMs=ms;
                QString status=instruction+QStringLiteral("\n\n")+details();
                if(progress.oilReadAfterMs>ms)
                    status+=QStringLiteral("\n%1 : %2 s").arg(waitLabel).arg((progress.oilReadAfterMs-ms+999)/1000);
                label.setText(status);
                if(reached){stopReason=QStringLiteral("targets_reached");pending.accept();}
            },Qt::QueuedConnection);
        QTimer timer;timer.setInterval(100);
        connect(&timer,&QTimer::timeout,&pending,[&](){
            const auto ms=elapsed.elapsed();
            // No global warm-up deadline; 15 s is a host missing-data guard,
            // not a constructor engine-warm-up time.
            if(!ready())abort("diagnostic_unavailable");
            else if(worker->acquisitionNeeds2J()!=scope)abort("scope_changed");
            else if(const auto *reason=warmupMissingData(ms,lastCoolantMs,lastOilMs,progress.coolantReached))abort(reason);
            else if(haveCycle&&!MemsStructuredSample::fresh(sample.rpm.at,QDateTime::currentMSecsSinceEpoch()))abort("rpm_receipt_stale");
        });
        worker->set2JAcquisitionScope(scope,false);
        timer.start();const int outcome=pending.exec();timer.stop();active=false;
        const bool sameScope=worker->acquisitionNeeds2J()==scope;
        const bool complete=outcome==QDialog::Accepted&&reached&&ready()&&sameScope&&
            MemsStructuredSample::fresh(sample.rpm.at,QDateTime::currentMSecsSinceEpoch())&&
            MemsStructuredSample::fresh(sample.coolant.at,QDateTime::currentMSecsSinceEpoch())&&
            MemsStructuredSample::fresh(sample.oil.at,QDateTime::currentMSecsSinceEpoch());
        if(sameScope)worker->set2JAcquisitionScope(prior,false);
        if(!complete&&stopReason==QStringLiteral("targets_reached"))stopReason=QStringLiteral("final_receipt_unqualified");
        QVariantMap report{{"vehicle",vehicle},{"coolant_target_c",coolantTarget},{"oil_target_c",oilTarget},
            {"targets_reached",complete},{"last_cycle_received",haveCycle},{"observation_only",true},
            {"coolant_stage_reached",progress.coolantReached},{"oil_wait_required",progress.oilReadAfterMs>=0},
            {"oil_wait_elapsed",progress.oilReadAfterMs>=0&&elapsed.elapsed()>=progress.oilReadAfterMs},
            {"elapsed_ms",elapsed.elapsed()},{"stop_reason",stopReason}};
        if(haveCycle)report.insert("rpm",sample.rpm.value);
        if(sample.coolantReceived)report.insert("coolant_c",sample.coolant.value);
        if(sample.oilReceived)report.insert("oil_c",sample.oil.value);
        if(!origin.isEmpty()&&EcuCommunicationLog::currentPath()==origin)
            EcuCommunicationLog::note(QStringLiteral("DDBR4301 warmup ")+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
        const auto result=complete?tb("Cibles ECU atteintes. Observation uniquement, pas de diagnostic des sondes.","ECU targets reached. Observation only, not a sensor diagnosis.","ECU-Zielwerte erreicht. Nur Beobachtung, keine Sensordiagnose.","Obiettivi ECU raggiunti. Solo osservazione, non diagnosi sensori.","Objetivos ECU alcanzados. Solo observación, sin diagnóstico de sensores.","Alvos ECU atingidos. Só observação, sem diagnóstico de sensores.","ECU-doelen bereikt. Alleen observatie, geen sensordiagnose.","ECU目標温度に到達。観察のみ、センサー診断ではありません。"):tbIncomplete();
        workshopInformation(this,choice,result+QStringLiteral("\n")+details());
        return complete&&ready();
    };
    const auto running=[&](const QString &choice,bool runningCheck)->bool{
        // DDBR3906 checks running engine and 4050 synchronization.
        auto *worker=m_testBookWorker;
        const QString origin=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
            worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
            m_structuredEcuName==QStringLiteral("MEMS 2J")&&EcuCommunicationLog::currentPath()==origin&&diagnosticFresh();};
        if(!ready())return false;
        const QString instruction=tb(
            "Véhicule immobilisé, frein serré, point mort ou P, zone ventilée. Faire tourner le moteur au ralenti, sans conduire. Confirmer pour lire le signal du capteur d’arbre à cames.",
            "Vehicle stationary, parking brake, neutral or P, ventilated area. Run the engine at idle; do not drive. Confirm to read the camshaft sensor signal.",
            "Fahrzeug steht, Feststellbremse, Leerlauf oder P, belüftet. Motor im Leerlauf laufen lassen, nicht fahren. Zum Lesen des Nockenwellensignals bestätigen.",
            "Veicolo fermo, freno, folle o P, zona ventilata. Motore al minimo, non guidare. Confermare per leggere il segnale del sensore albero a camme.",
            "Vehículo inmóvil, freno, punto muerto o P, zona ventilada. Motor al ralentí, no conducir. Confirmar para leer la señal del árbol de levas.",
            "Veículo parado, travão, ponto morto ou P, zona ventilada. Motor ao ralenti, não conduzir. Confirmar para ler o sinal da árvore de cames.",
            "Voertuig stil, handrem, neutraal of P, ventilatie. Motor stationair, niet rijden. Bevestig om het nokkenassignaal te lezen.",
            "車両停止、駐車ブレーキ、NまたはP、換気。アイドル運転、走行禁止。カムシャフト信号を読むには確認。");
        if(QMessageBox::question(this,choice,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return false;
        const auto baseline=worker->mems2jValues().value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto startedAt=QDateTime::currentMSecsSinceEpoch();
        const int scope=Mems2JAcquisition::WorkshopCrank;
        const int prior=worker->acquisitionNeeds2J();
        QDialog pending(this);pending.setWindowTitle(choice);
        QVBoxLayout layout(&pending);
        QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        int value=-1;double rpm=0;bool captureActive=true;
        const auto abort=[&](){if(captureActive)pending.reject();};
        connect(worker,&MEMSInterface::readError,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::disconnected,&pending,abort,Qt::QueuedConnection);
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,
            [&](const QVariantMap &values,const QString &family,const QStringList &){
                if(!captureActive||value>=0||family!=QStringLiteral("MEMS2J")||!ready()||worker->acquisitionNeeds2J()!=scope)return;
                const auto t=values.value(QStringLiteral("_cycle_received_at")).toLongLong();
                if(t<startedAt)return;
                if(constructorCamCycle(values,QDateTime::currentMSecsSinceEpoch(),baseline,startedAt,value,rpm))pending.accept();
            },Qt::QueuedConnection);
        QTimer timer;timer.setInterval(100);QElapsedTimer elapsed;elapsed.start();
        connect(&timer,&QTimer::timeout,&pending,[&](){
            if(!ready()||worker->acquisitionNeeds2J()!=scope||elapsed.elapsed()>15000)pending.reject();
        });
        worker->set2JAcquisitionScope(scope,false);
        timer.start();const int outcome=pending.exec();timer.stop();captureActive=false;
        const bool sameScope=worker->acquisitionNeeds2J()==scope;
        const bool complete=outcome==QDialog::Accepted&&value>=0&&ready()&&sameScope;
        if(sameScope)worker->set2JAcquisitionScope(prior,false);
        if(!complete){workshopInformation(this,choice,tbIncomplete());return false;}
        const QString state=value==0?
            tb("Synchronisation indiquée par l’ECU.","Synchronization indicated by ECU.","Synchronisation vom ECU gemeldet.","Sincronizzazione indicata dalla ECU.","Sincronización indicada por la ECU.","Sincronização indicada pela ECU.","Synchronisatie gemeld door ECU.","ECUは同期を示しています。"):
            tb("Absence de synchronisation indiquée par l’ECU : contrôler le signal et le circuit.","ECU indicates no synchronization: check signal and circuit.","ECU meldet fehlende Synchronisation: Signal und Stromkreis prüfen.","ECU indica assenza di sincronizzazione: controllare segnale e circuito.","ECU indica falta de sincronización: comprobar señal y circuito.","ECU indica ausência de sincronização: verificar sinal e circuito.","ECU meldt geen synchronisatie: controleer signaal en circuit.","ECUは同期なしを示しています。信号と回路を点検。");
        const QString limit=tb("Observation du signal uniquement, pas de verdict physique sur le capteur.","Signal observation only, no physical sensor verdict.","Nur Signalbeobachtung, kein physisches Sensorurteil.","Solo osservazione del segnale, nessun verdetto fisico sul sensore.","Solo observación de señal, sin veredicto físico del sensor.","Apenas observação do sinal, sem veredicto físico do sensor.","Alleen signaalobservatie, geen fysiek sensoroordeel.","信号観察のみ。センサー自体の判定ではありません。");
        const QString details=(runningCheck?QStringLiteral("DDBR3906 | 4050=%1 | RPM=%2"):QStringLiteral("DDBR5300 / DDBR3906 | 4050=%1 | RPM=%2")).arg(value).arg(rpm);
        workshopVerdict(QStringLiteral("2J"),runningCheck?30:23,value==0?WorkshopState::Conform:WorkshopState::Fault,state+QStringLiteral("\n")+limit+QStringLiteral("\n")+details);
        EcuCommunicationLog::note(details+QStringLiteral(" observation_only"));
        workshopInformation(this,choice,state+QStringLiteral("\n")+limit+QStringLiteral("\n")+details);
        return value==0&&ready();
    };
    int chainProfile=-1;
    QString chainOrigin;
    if(kind==32||subsystemWarmTarget){
        chainOrigin=EcuCommunicationLog::currentPath();
        auto *worker=m_testBookWorker;
        const auto ready=[&](){return worker&&worker==m_testBookWorker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==chainOrigin;};
        if(!ready())return;
        const int requestedTarget=subsystemWarmTarget?kind:-1;
        const QString chainTitle=choice;
        const QStringList profiles{QStringLiteral("Mini MPI"),QStringLiteral("PR3 / MGF"),QStringLiteral("R17KV6 / Rover 800")};
        bool confirmed=false;
        const auto profile=WorkshopInputDialog::getItem(this,chainTitle,tb("Véhicule réel pour les trois étapes","Actual vehicle for all three stages","Tatsächliches Fahrzeug für alle drei Schritte","Veicolo reale per le tre fasi","Vehículo real para las tres etapas","Veículo real para as três etapas","Werkelijk voertuig voor alle drie fasen","3段階共通の実車"),profiles,0,false,&confirmed);
        chainProfile=profiles.indexOf(profile);
        if(!confirmed||chainProfile<0||!ready())return;
        QList<int> targets{0,8};if(chainProfile!=2)targets.append(9);
        int target=requestedTarget;
        QString selected;
        if(requestedTarget>=0){
            if(!targets.contains(requestedTarget)){
                workshopInformation(this,chainTitle,tb("Butée réglable non prévue pour ce profil dans ce parcours.","Adjustable stop not provided for this profile in this sequence.","Einstellbarer Anschlag für dieses Profil in diesem Ablauf nicht vorgesehen.","Battuta regolabile non prevista per questo profilo nel percorso.","Tope ajustable no previsto para este perfil en esta secuencia.","Batente ajustável não previsto para este perfil nesta sequência.","Verstelbare aanslag niet voorzien voor dit profiel in deze procedure.","このプロファイルの手順では調整式ストップは対象外です。"));
                return;
            }
            selected=choices.at(target);
        }else{
            QStringList available;for(int id:targets)available.append(choices.at(id));
            selected=WorkshopInputDialog::getItem(this,chainTitle,tb("Test final : contrôle moteur et mise en température exécutés auparavant. Chaque étape reste annulable.","Final test: engine check and warm-up run beforehand. Each stage remains cancellable.","Abschlusstest: Motorprüfung und Warmlauf vorher. Jeder Schritt abbrechbar.","Test finale: controllo motore e riscaldamento prima. Ogni fase annullabile.","Prueba final: control motor y calentamiento previos. Cada etapa cancelable.","Teste final: controlo motor e aquecimento prévios. Cada etapa cancelável.","Eindtest: eerst motorcontrole en opwarming. Elke stap annuleerbaar.","最終試験：先にエンジン確認と暖機。各段階中止可能。"),available,0,false,&confirmed);
            const int selectedIndex=available.indexOf(selected);
            if(!confirmed||selectedIndex<0||!ready())return;
            target=targets.at(selectedIndex);
        }
        if(!ready())return;
        EcuCommunicationLog::note(QStringLiteral("DDBR2907 guided start | ")+profile+QStringLiteral(" | ")+selected);
        if(!running(choices.at(30),true)||!ready()){
            if(EcuCommunicationLog::currentPath()==chainOrigin)EcuCommunicationLog::note(QStringLiteral("DDBR2907 guided stopped at DDBR3906"));
            return;
        }
        if(!warmup(choices.at(25),chainProfile)||!ready()){
            if(EcuCommunicationLog::currentPath()==chainOrigin)EcuCommunicationLog::note(QStringLiteral("DDBR2907 guided stopped at DDBR4301"));
            return;
        }
        EcuCommunicationLog::note(QStringLiteral("DDBR2907 guided prerequisites observed; final test offered | ")+selected);
        kind=target;choice=choices.at(kind);
        guidedCapture.start(kind,choice,true,true);
    }
    if(kind==25){const bool reached=warmup(choice,-1);workshopVerdict(QStringLiteral("2J"),25,reached?WorkshopState::Conform:WorkshopState::Incomplete,QString());return;}
    if(kind==23||kind==30){running(choice,kind==30);return;}
    if(kind==22){
        // DDBR5604: retain the independent external comparison, or use the proven
        // AA bounded transaction on an isolated bench. Never a road test.
        const auto activeChoice=QMessageBox::question(this,choice,tb(
            "Sur banc isolé et protégé uniquement : commander le relais AA par l’ECU, avec mesure externe pendant l’impulsion ? Oui : test actif. Non : comparaison de mesures déjà réalisées. Annuler : quitter.",
            "Isolated, protected bench only: command relay AA through the ECU, with external measurement during the pulse? Yes: active test. No: compare existing measurements. Cancel: exit.",
            "Nur am isolierten, geschützten Prüfstand: Relais AA per ECU ansteuern und während des Impulses extern messen? Ja: aktiver Test. Nein: vorhandene Messwerte vergleichen. Abbrechen: Ende.",
            "Solo su banco isolato e protetto: comandare il relè AA tramite ECU e misurare durante l’impulso? Sì: prova attiva. No: confronto delle misure già effettuate. Annulla: esci.",
            "Solo en banco aislado y protegido: activar relé AA mediante ECU y medir durante el impulso? Sí: prueba activa. No: comparar mediciones existentes. Cancelar: salir.",
            "Apenas em bancada isolada e protegida: comandar relé AA pela ECU e medir durante o impulso? Sim: teste ativo. Não: comparar medições existentes. Cancelar: sair.",
            "Alleen op een geïsoleerde, beveiligde proefbank: relais AA via de ECU aansturen en tijdens de puls extern meten? Ja: actieve test. Nee: bestaande metingen vergelijken. Annuleren: afsluiten.",
            "保護された独立試験台のみ：ECUでAAリレーを作動しパルス中に外部測定しますか？はい：能動試験。いいえ：既存の測定値を比較。キャンセル：終了。"),
            QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::Cancel);
        if(activeChoice==QMessageBox::Cancel)return;
        if(activeChoice==QMessageBox::Yes){runTestBookCurrent(choice,6);return;}
        auto *worker=m_testBookWorker;
        const QString session=EcuCommunicationLog::currentPath();
        const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
            worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
            m_structuredEcuName==QStringLiteral("MEMS 2J")&&EcuCommunicationLog::currentPath()==session&&diagnosticFresh();};
        if(!ready())return;
        const QString instruction=tb(
            "Comparaison de mesures externes uniquement. Aucun forçage ECM AA. Ne pas effectuer ce contrôle en roulant. Utiliser uniquement des valeurs réellement mesurées sur un banc isolé, avec le relais identifié et un montage protégé conforme à la documentation du véhicule. Annuler si les mesures ne sont pas disponibles.",
            "External measurements only. No ECM AA override. Do not perform this check while driving. Use only actual measurements from an isolated bench with the identified relay and a protected setup following the vehicle documentation. Cancel if measurements are unavailable.",
            "Nur externe Messwerte. Keine ECM-AA-Ansteuerung. Nicht während der Fahrt prüfen. Nur tatsächliche Messwerte eines isolierten Prüfstands mit identifiziertem Relais und geschütztem Aufbau gemäß Fahrzeugdokumentation verwenden. Ohne Messwerte abbrechen.",
            "Solo misure esterne. Nessun comando ECM AA. Non effettuare la prova durante la guida. Usare solo misure reali su banco isolato con relè identificato e montaggio protetto conforme alla documentazione del veicolo. Annullare se non disponibili.",
            "Solo medidas externas. Sin activación ECM AA. No comprobar durante la conducción. Usar solo mediciones reales en un banco aislado con relé identificado y montaje protegido conforme a la documentación del vehículo. Cancelar si no hay mediciones.",
            "Apenas medições externas. Sem comando ECM AA. Não verificar em andamento. Usar apenas medições reais num banco isolado com relé identificado e montagem protegida conforme a documentação do veículo. Cancelar se indisponíveis.",
            "Alleen externe metingen. Geen ECM-AA-aansturing. Niet tijdens het rijden testen. Gebruik alleen werkelijke metingen op een geïsoleerde proefbank met geïdentificeerd relais en beveiligde opstelling volgens voertuigspecificaties. Annuleer zonder metingen.",
            "外部実測値のみ。ECM AA強制作動なし。走行中は点検禁止。車両資料に従い、特定したリレーを保護された独立試験台で測定した値のみ使用。測定値がなければ中止。");
        if(QMessageBox::question(this,choice,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
        const QStringList profiles{QStringLiteral("Mini"),QStringLiteral("PR3"),QStringLiteral("R17KV6"),
            tb("Autre / inconnu","Other / unknown","Andere / unbekannt","Altro / sconosciuto","Otro / desconocido","Outro / desconhecido","Anders / onbekend","その他 / 不明")};
        bool ok=false;
        const QString profile=WorkshopInputDialog::getItem(this,choice,tb("Véhicule réel du relais identifié","Actual vehicle of identified relay","Fahrzeug des identifizierten Relais","Veicolo del relè identificato","Vehículo del relé identificado","Veículo do relé identificado","Voertuig van geïdentificeerd relais","特定したリレーの実車"),profiles,0,false,&ok);
        if(!ok||!ready())return;
        const double baseline=WorkshopInputDialog::getDouble(this,choice,tb("Courant réellement mesuré avant activation (A)","Actual current before activation (A)","Gemessener Strom vor Aktivierung (A)","Corrente misurata prima dell'attivazione (A)","Corriente medida antes de activación (A)","Corrente medida antes da ativação (A)","Gemeten stroom voor activering (A)","作動前の実測電流 (A)"),0,0,500,3,&ok);
        if(!ok||!ready())return;
        const double active=WorkshopInputDialog::getDouble(this,choice,tb("Courant stable réellement mesuré pendant activation (A)","Actual stable current during activation (A)","Gemessener stabiler Strom während Aktivierung (A)","Corrente stabile misurata durante l'attivazione (A)","Corriente estable medida durante activación (A)","Corrente estável medida durante ativação (A)","Gemeten stabiele stroom tijdens activering (A)","作動中の安定実測電流 (A)"),0,0,500,3,&ok);
        if(!ok||!ready())return;
        if(QMessageBox::question(this,choice,tb("Confirmer les deux valeurs réellement mesurées et le retour du montage à son état hors tension.","Confirm both actual measurements and that the setup is de-energized again.","Beide Messwerte und den wieder spannungsfreien Aufbau bestätigen.","Confermare le due misure reali e il ritorno del banco senza tensione.","Confirmar las dos medidas reales y el retorno del montaje sin tensión.","Confirmar ambas as medições reais e a montagem novamente sem tensão.","Bevestig beide werkelijke metingen en de spanningsloze opstelling.","両実測値と試験台の無通電復帰を確認。"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
        double low=0,high=0;
        const bool ref=currentReference(profiles.indexOf(profile),0xaa,low,high);
        const auto verdict=ref?measuredCurrentVerdict(baseline,active,low,high):Verdict::Incomplete;
        const QString details=QStringLiteral("%1 | I0=%2 A | I1=%3 A | ΔI=%4 A").arg(profile).arg(baseline,0,'f',3).arg(active,0,'f',3).arg(active-baseline,0,'f',3)+(ref?QStringLiteral("\n%1–%2 A").arg(low).arg(high):QString());
        const QString result=verdict==Verdict::Within?
            tb("Variation dans la plage de référence. Fonctionnement du régulateur non vérifié.","Change within reference range. Cruise function not verified.","Änderung im Referenzbereich. Tempomatfunktion nicht geprüft.","Variazione nel campo di riferimento. Funzione cruise non verificata.","Variación dentro del intervalo de referencia. Función del control de crucero no verificada.","Variação dentro da referência. Função do controlo de cruzeiro não verificada.","Verandering binnen referentie. Cruisefunctie niet geverifieerd.","変化量は基準範囲内。クルーズ機能は未確認。"):
            verdict==Verdict::Outside?
            tb("Variation hors référence. Contrôler le relais selon la documentation. DDBR7999 : option constructeur non disponible.","Change outside reference. Check relay using documentation. DDBR7999: manufacturer option unavailable.","Änderung außerhalb der Referenz. Relais laut Dokumentation prüfen. DDBR7999: Herstelleroption nicht verfügbar.","Variazione fuori riferimento. Controllare il relè secondo la documentazione. DDBR7999: opzione costruttore non disponibile.","Variación fuera de referencia. Comprobar relé según documentación. DDBR7999: opción del fabricante no disponible.","Variação fora da referência. Verificar relé conforme documentação. DDBR7999: opção do fabricante indisponível.","Verandering buiten referentie. Controleer relais volgens documentatie. DDBR7999: fabrikantoptie niet beschikbaar.","基準外。資料に従いリレーを点検。DDBR7999：メーカーオプション利用不可。"):tbIncomplete();
        workshopComparison(QStringLiteral("2J"),22,verdict,result+QStringLiteral("\n")+details);
        EcuCommunicationLog::note(QStringLiteral("DDBR5604 external_bench_only no_ECM_override comparison=%1 ").arg(int(verdict))+details);
        workshopInformation(this,choice,result+QStringLiteral("\n")+details);
        return;
    }
    if(kind==19||kind==20){runTestBookCurrent(choice,kind==19?2:3);return;}
    if(kind==21){
        const QString session=EcuCommunicationLog::currentPath();
        const auto start=QMessageBox::question(this,choice,tb(
            "Véhicule immobilisé, moteur arrêté. Climatisation réellement présente : allumer la climatisation et régler la soufflerie sur 1. Ne pas approcher les pièces mobiles. Confirmer pour continuer.",
            "Vehicle stationary, engine stopped. If A/C is actually fitted, switch it on and set blower to 1. Keep clear of moving parts. Confirm to continue.",
            "Fahrzeug steht, Motor aus. Bei vorhandener Klimaanlage einschalten und Gebläse auf 1 stellen. Abstand zu beweglichen Teilen halten. Bestätigen.",
            "Veicolo fermo, motore spento. Se presente, accendere il climatizzatore e impostare la ventola su 1. Stare lontani dalle parti mobili. Confermare.",
            "Vehículo inmóvil, motor parado. Si tiene aire acondicionado, encenderlo y poner ventilador en 1. Alejarse de piezas móviles. Confirmar.",
            "Veículo parado, motor parado. Se equipado, ligar ar condicionado e ventilador na posição 1. Afastar-se de peças móveis. Confirmar.",
            "Voertuig stil, motor uit. Indien airco aanwezig, inschakelen en aanjager op 1 zetten. Blijf weg van bewegende delen. Bevestig.",
            "車両停止、エンジン停止。エアコン装備車はON、送風1。可動部から離れる。確認して続行。"),
            QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel);
        if(start==QMessageBox::Ok&&EcuCommunicationLog::currentPath()==session)runTestBookCurrent(choice,1);
        workshopInformation(this,choice,tb(
            "Couper la climatisation et remettre la soufflerie sur arrêt, même si le test a été annulé.",
            "Switch A/C and blower off, even if the test was cancelled.",
            "Klimaanlage und Gebläse ausschalten, auch bei abgebrochener Prüfung.",
            "Spegnere climatizzatore e ventola, anche se il test è stato annullato.",
            "Apagar el aire acondicionado y el ventilador, incluso si se canceló la prueba.",
            "Desligar ar condicionado e ventilador, mesmo após cancelamento.",
            "Airco en aanjager uitschakelen, ook bij afgebroken test.",
            "中止した場合もエアコンと送風をOFFにする。"));
        return;
    }
    if(kind==17||kind==18){runTestBookCurrent(choice,kind==17?0:4);return;}
    if(kind==16){runTestBookValveClicks(choice,true,true);return;}
    if(kind==15){runTestBookValveClicks(choice,true);return;}
    if(kind==14){runTestBookCurrent(choice);return;}
    if(kind==12||kind==13){runTestBookSwitch(kind==12,choice);return;}
    if(kind==11){runTestBookValveClicks(choice);return;}
    if(kind==10){runTestBookActive(kind,choice);return;}
    if(kind==7){runTestBookIdleCorrection(choice);return;}
    if(kind==8||kind==9){runTestBookIdleWorkshop(kind==9,choice,chainProfile);return;}
    if(kind>=5){runTestBookElectrical(kind,choice);return;}
    if(kind>=3){runTestBookActive(kind,choice);return;}
    Vehicle vehicle=Vehicle::Mini;
    MileageBand mapMileage=MileageBand::Under100;
    QString mapProfile;
    if(kind==0){
        const QStringList profiles={
            QStringLiteral("Mini (≤500 mi; 32–48 kPa)"),
            QStringLiteral("Mini (>500 mi; 29–44 kPa)"),
            QStringLiteral("R3R8 (34–44 kPa)"),
            QStringLiteral("R17KV6 (30–50 kPa)"),
            QStringLiteral("PR3 / MGF (<100 mi; 34–44 kPa)"),
            QStringLiteral("PR3 / MGF (100–500 mi; 32–42 kPa)"),
            QStringLiteral("PR3 / MGF (>500 mi; 30–40 kPa)")};
        mapProfile=WorkshopInputDialog::getItem(this,choice,tb("Sélectionner le véhicule réel et le kilométrage applicable","Select actual vehicle and applicable mileage","Tatsächliches Fahrzeug und Laufleistung wählen","Selezionare veicolo effettivo e percorrenza","Seleccionar vehículo real y kilometraje aplicable","Selecionar veículo real e quilometragem aplicável","Kies werkelijk voertuig en kilometerstand","実車と該当走行距離を選択"),profiles,0,false,&chosen);
        if(!chosen)return;
        const int mapIndex=profiles.indexOf(mapProfile);
        if(chainProfile>=0&&(!(chainProfile==0?(mapIndex==0||mapIndex==1):chainProfile==1?(mapIndex>=4&&mapIndex<=6):mapIndex==3)||EcuCommunicationLog::currentPath()!=chainOrigin)){
            workshopInformation(this,choice,tb("Profil ou session différent : parcours interrompu.","Profile or session differs: sequence stopped.","Profil oder Sitzung abweichend: Ablauf beendet.","Profilo o sessione diversi: percorso interrotto.","Perfil o sesión distintos: secuencia interrumpida.","Perfil ou sessão diferentes: sequência interrompida.","Profiel of sessie wijkt af: procedure gestopt.","プロファイルまたはセッション不一致：手順中止。"));return;
        }
        switch(mapIndex){
        case 0:break;
        case 1:mapMileage=MileageBand::Over500;break;
        case 2:vehicle=Vehicle::R3R8;break;
        case 3:vehicle=Vehicle::R17KV6;break;
        case 4:vehicle=Vehicle::PR3;break;
        case 5:vehicle=Vehicle::PR3;mapMileage=MileageBand::From100To500;break;
        case 6:vehicle=Vehicle::PR3;mapMileage=MileageBand::Over500;break;
        default:return;
        }
    }
    const QString safety=tb("Véhicule immobilisé, frein de stationnement serré, point mort ou P, zone ventilée. Ne pas conduire pendant le test.","Vehicle stationary, parking brake applied, neutral or P, ventilated area. Do not drive during test.","Fahrzeug steht, Feststellbremse angezogen, Leerlauf oder P, belüfteter Bereich. Nicht fahren.","Veicolo fermo, freno di stazionamento inserito, folle o P, area ventilata. Non guidare.","Vehículo inmóvil, freno de estacionamiento aplicado, punto muerto o P, zona ventilada. No conducir.","Veículo parado, travão de estacionamento acionado, ponto morto ou P, área ventilada. Não conduzir.","Voertuig stil, parkeerrem aangetrokken, neutraal of P, geventileerde ruimte. Niet rijden.","車両を停止し、駐車ブレーキをかけ、N または P、換気を確保。走行しないでください。");
    const QString instruction=kind==0?
        tb("Moteur au ralenti, papillon fermé, climatisation et consommateurs coupés. Maintenir ces conditions pendant 10 secondes.","Engine idling, throttle closed, A/C and electrical loads off. Maintain for 10 seconds.","Motor im Leerlauf, Drosselklappe geschlossen, Klimaanlage und Verbraucher aus. 10 Sekunden halten.","Motore al minimo, farfalla chiusa, climatizzatore e utenze spenti. Mantenere 10 secondi.","Motor al ralentí, mariposa cerrada, climatización y consumidores apagados. Mantener 10 segundos.","Motor ao ralenti, borboleta fechada, ar condicionado e consumidores desligados. Manter 10 segundos.","Motor stationair, gasklep gesloten, airco en verbruikers uit. Houd 10 seconden aan.","アイドル、スロットル閉、エアコンと電装負荷オフ。10 秒維持。"):
        kind==1?
        tb("Contact mis, moteur arrêté. Après démarrage du test, enfoncer lentement la pédale à fond puis la relâcher. Terminer après le cycle complet.","Ignition on, engine stopped. After starting test, slowly press pedal fully and release. Finish after complete cycle.","Zündung an, Motor aus. Nach Testbeginn Pedal langsam ganz drücken und loslassen. Nach vollem Zyklus beenden.","Quadro acceso, motore fermo. Dopo avvio test premere lentamente a fondo il pedale e rilasciarlo. Terminare dopo il ciclo completo.","Contacto puesto, motor parado. Tras iniciar, pisar lentamente a fondo y soltar. Terminar tras el ciclo completo.","Ignição ligada, motor parado. Após iniciar, pressionar lentamente o pedal a fundo e soltar. Terminar após o ciclo completo.","Contact aan, motor uit. Na starten test pedaal langzaam volledig indrukken en loslaten. Beëindig na volledige cyclus.","イグニッション ON、エンジン停止。開始後ペダルをゆっくり全開にし、戻す。完了後終了。"):
        tb("Effectuer un démarrage normal. Si le moteur ne part pas, ne pas maintenir le démarreur plus de 3 secondes. Les valeurs constructeur 4051 et 4052 sont lues dans 61/11. Terminer après l'essai.","Perform a normal start. If the engine does not start, do not crank for more than 3 seconds. Manufacturer values 4051 and 4052 are read from 61/11. Finish after the attempt.","Normal starten. Bei Nichtstart höchstens 3 Sekunden anlassen. Herstellerwerte 4051/4052 werden aus 61/11 gelesen. Nach dem Versuch beenden.","Avviare normalmente. Se non parte, non azionare oltre 3 secondi. Valori costruttore 4051/4052 letti da 61/11. Terminare dopo la prova.","Arrancar normalmente. Si no arranca, no accionar más de 3 segundos. Valores del fabricante 4051/4052 leídos de 61/11. Finalizar tras el intento.","Arrancar normalmente. Se não arrancar, não acionar mais de 3 segundos. Valores do fabricante 4051/4052 lidos de 61/11. Terminar após o ensaio.","Normaal starten. Indien motor niet start, maximaal 3 seconden starten. Fabriekswaarden 4051/4052 uit 61/11 gelezen. Na de poging beëindigen.","通常始動。始動しない場合は3秒以内。メーカー値4051/4052を61/11から読取。試験後終了。");
    if(QMessageBox::question(this,choice,safety+QStringLiteral("\n\n")+instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok)return;
    if(!m_showing2J||m_structuredEcuName!=QStringLiteral("MEMS 2J")||!diagnosticFresh()||(chainProfile>=0&&EcuCommunicationLog::currentPath()!=chainOrigin))return;
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    const QString key=kind==0?QStringLiteral("map_kpa"):kind==1?QStringLiteral("throttle_deg"):QStringLiteral("rpm");
    const auto mapInhibited=[&](){
        workshopInformation(this,choice,tb("Test MAP inhibé : défaut MAP ou état des défauts non confirmé.","MAP test inhibited: MAP fault or fault status unconfirmed.","MAP-Test gesperrt: MAP-Fehler oder Fehlerstatus unbestätigt.","Test MAP inibito: guasto MAP o stato non confermato.","Prueba MAP inhibida: fallo MAP o estado no confirmado.","Teste MAP inibido: avaria MAP ou estado não confirmado.","MAP-test geblokkeerd: MAP-storing of status onbevestigd.","MAP テスト禁止：MAP 故障または故障状態未確認。"));
    };
    Reading rpm;
    if(kind!=2&&(!reading(m_mems2jValues,QStringLiteral("rpm"),now(),rpm)||(kind==0?rpm.value<=0:rpm.value!=0))){
        workshopInformation(this,choice,tbIncomplete());return;
    }
    QDialog dialog(this);dialog.setWindowTitle(choice);
    QVBoxLayout layout(&dialog);
    QLabel instructions(instruction,&dialog);instructions.setWordWrap(true);layout.addWidget(&instructions);
    QLabel live(QStringLiteral("--"),&dialog);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    auto *finish=buttons.addButton(tb("Terminer","Finish","Beenden","Termina","Finalizar","Terminar","Voltooien","終了"),QDialogButtonBox::AcceptRole);
    finish->setEnabled(false);
    connect(finish,&QPushButton::clicked,&dialog,&QDialog::accept);
    connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    ThrottleSweep series;Series primary,secondary,loss;
    auto *crankWorker=kind==2?m_testBookWorker:nullptr;
    auto *sensorWorker=kind!=2?m_testBookWorker:nullptr;
    const int sensorScope=kind==0?Mems2JAcquisition::WorkshopMap:Mems2JAcquisition::WorkshopThrottle;
    if(kind!=2&&(!sensorWorker||!sensorWorker->isConnected()||sensorWorker->ecuFamily()!=MemsEcuFamily::Mems2J||
                 sensorWorker->diagnosticMode()!=MemsDiagnosticMode::Normal)){
        workshopInformation(this,choice,tbIncomplete());return;
    }
    if(kind==2&&(!crankWorker||!crankWorker->isConnected()||crankWorker->ecuFamily()!=MemsEcuFamily::Mems2J||
                 crankWorker->diagnosticMode()!=MemsDiagnosticMode::Normal)){
        workshopInformation(this,choice,tbIncomplete());return;
    }
    const QString crankOrigin=EcuCommunicationLog::currentPath();
    CrankObservation crankTest;crankTest.begin((crankWorker?crankWorker->mems2jValues():m_mems2jValues).value(QStringLiteral("_receipt_sequence")).toULongLong());
    auto baseline=[&](Series &s,const QString &k){s.begin(MemsStructuredSample::fieldReceiptSequence(m_mems2jValues,k));};
    series.begin(MemsStructuredSample::fieldReceiptSequence(m_mems2jValues,key));baseline(primary,QStringLiteral("primary_sync"));baseline(secondary,QStringLiteral("secondary_sync"));baseline(loss,QStringLiteral("sync_loss_logged"));
    const auto sensorStarted=now();
    const auto sensorBaseline=sensorWorker?sensorWorker->mems2jValues().value(QStringLiteral("_receipt_sequence")).toULongLong():0;
    QVariantMap mapLast;
    bool mapRejected=false;
    const auto sensorReady=[&](){return sensorWorker&&sensorWorker->isConnected()&&
        sensorWorker->ecuFamily()==MemsEcuFamily::Mems2J&&sensorWorker->diagnosticMode()==MemsDiagnosticMode::Normal&&
        EcuCommunicationLog::currentPath()==crankOrigin;};
    if(sensorWorker)series.begin(sensorBaseline);
    QElapsedTimer elapsed;elapsed.start();QTimer timer;timer.setInterval(100);
    bool interrupted=false,automatic=false,captureActive=true;
    if(sensorWorker){
        const auto abortMap=[&](){interrupted=true;dialog.reject();};
        connect(sensorWorker,&MEMSInterface::readError,&dialog,abortMap,Qt::QueuedConnection);
        connect(sensorWorker,&MEMSInterface::disconnected,&dialog,abortMap,Qt::QueuedConnection);
        connect(sensorWorker,&MEMSInterface::structuredDiagnosticReceipt,&dialog,
            [&](const QVariantMap &values,const QString &family,const QStringList &){
                if(!captureActive||interrupted||family!=QStringLiteral("MEMS2J")||!sensorReady()||
                   sensorWorker->acquisitionNeeds2J()!=sensorScope)return;
                const auto t=values.value(QStringLiteral("_cycle_received_at")).toLongLong();
                if(t<sensorStarted||values.value(QStringLiteral("_terminal_receipt")).toBool())return;
                const auto faultSeq=values.value(QStringLiteral("_faults_receipt_sequence")).toULongLong();
                if(faultSeq<=sensorBaseline||MemsStructuredSample::receivedAt(values,QStringLiteral("faults_raw"))<sensorStarted)return;
                const auto fault=kind==0?mapFault(values,t):constructorThrottleFault(values,t);
                if(fault==MapFault::Present){
                    if(kind==1)EcuCommunicationLog::note(QStringLiteral("DDBR5704 FLTFLGSET: consult fault display; throttle sweep not qualified"));
                    mapRejected=kind==0;interrupted=true;dialog.reject();return;
                }
                Reading value;
                const bool qualified=kind==0?constructorMapCycle(values,t,sensorBaseline,sensorStarted,value):
                    constructorThrottleCycle(values,t,sensorBaseline,sensorStarted,value);
                if(fault!=MapFault::Clear||!qualified){
                    if(series.count){interrupted=true;dialog.reject();}
                    return;
                }
                series.add(value);if(kind==0)mapLast=values;
                if(series.interrupted){interrupted=true;dialog.reject();}
            },Qt::QueuedConnection);
    }
    const auto crankReady=[&](){return crankWorker&&crankWorker->isConnected()&&
        crankWorker->ecuFamily()==MemsEcuFamily::Mems2J&&crankWorker->diagnosticMode()==MemsDiagnosticMode::Normal&&
        EcuCommunicationLog::currentPath()==crankOrigin;};
    if(crankWorker){
        // Consume immutable cycle receipts, not only the latest GUI snapshot:
        // a short crank can produce several complete cycles between timer ticks.
        connect(crankWorker,&MEMSInterface::structuredDiagnosticReceipt,&dialog,
            [&](const QVariantMap &values,const QString &family,const QStringList &){
                if(!captureActive||interrupted||family!=QStringLiteral("MEMS2J")||!crankReady())return;
                const auto receivedAt=values.value(QStringLiteral("_cycle_received_at")).toLongLong();
                if(receivedAt<=0||values.value(QStringLiteral("_terminal_receipt")).toBool())return;
                crankTest.observe(values,receivedAt);
                const auto collect=[&](Series &s,const char *k){Reading v;if(reading(values,QString::fromLatin1(k),receivedAt,v))s.add(v);};
                collect(series,"rpm");collect(primary,"primary_sync");collect(secondary,"secondary_sync");collect(loss,"sync_loss_logged");
            },Qt::QueuedConnection);
        const auto abort=[&](){interrupted=true;dialog.reject();};
        connect(crankWorker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
        connect(crankWorker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    }
    connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!m_showing2J||m_structuredEcuName!=QStringLiteral("MEMS 2J")||!diagnosticFresh()){
            interrupted=true;dialog.reject();return;
        }
        if(kind!=2&&(!sensorReady()||sensorWorker->acquisitionNeeds2J()!=sensorScope)){
            interrupted=true;dialog.reject();return;
        }
        Reading engine;
        if(kind==1&&reading(m_mems2jValues,QStringLiteral("rpm"),t,engine)&&engine.value!=0){
            interrupted=true;dialog.reject();return;
        }
        if(kind==2&&!crankReady()){interrupted=true;dialog.reject();return;}
        const QString unit=kind==0?QStringLiteral(" kPa"):kind==1?QStringLiteral(" °"):QStringLiteral(" rpm");
        live.setText(QStringLiteral("%1 ms | n=%2 | min=%3 | max=%4%5").arg(elapsed.elapsed()).arg(series.count)
            .arg(series.count?QString::number(series.minimum,'f',2):QStringLiteral("--"))
            .arg(series.count?QString::number(series.maximum,'f',2):QStringLiteral("--")).arg(unit));
        if(kind!=2&&series.interrupted){interrupted=true;dialog.reject();return;}
        finish->setEnabled(kind==2?crankTest.samples>0:kind!=0&&series.current(t));
        if(kind==0&&series.last-series.start>=10000&&series.current(t)){automatic=true;dialog.accept();return;}
        if(elapsed.elapsed()>30000){interrupted=true;dialog.reject();}
    });
    const int priorScope=crankWorker?crankWorker->acquisitionNeeds2J():sensorWorker?sensorWorker->acquisitionNeeds2J():0;
    if(crankWorker)crankWorker->set2JAcquisitionScope(Mems2JAcquisition::WorkshopCrank,false);
    if(sensorWorker)sensorWorker->set2JAcquisitionScope(sensorScope,false);
    timer.start();const int outcome=dialog.exec();timer.stop();captureActive=false;
    if(crankWorker){
        if(!crankReady())interrupted=true;
        if(crankWorker->acquisitionNeeds2J()==Mems2JAcquisition::WorkshopCrank)
            crankWorker->set2JAcquisitionScope(priorScope,false);
    }
    if(sensorWorker){
        // Recheck the acquisition owner and scope at acceptance, not only on timer ticks.
        const bool sameScope=sensorWorker->acquisitionNeeds2J()==sensorScope;
        if(!sensorReady()||!sameScope||!diagnosticFresh())interrupted=true;
        if(sameScope)
            sensorWorker->set2JAcquisitionScope(priorScope,false);
    }
    if(mapRejected){mapInhibited();return;}
    if(interrupted){workshopInformation(this,choice,tbIncomplete());return;}
    if(outcome!=QDialog::Accepted)return;
    const auto t=now();
    if(kind==2){
        const auto observed=[](const Series &s){return s.count&&!s.interrupted?QStringLiteral("%1 / %2").arg(s.minimum).arg(s.maximum):QStringLiteral("--");};
        const bool confirmed=QMessageBox::question(this,choice,
            tb("Le moteur a-t-il réellement tourné pendant cet essai ?","Did the engine actually rotate during this attempt?","Hat sich der Motor während des Versuchs tatsächlich gedreht?","Il motore ha realmente girato durante la prova?","¿Giró realmente el motor durante la prueba?","O motor rodou realmente durante o ensaio?","Heeft de motor tijdens deze poging daadwerkelijk gedraaid?","試験中にエンジンは実際に回転しましたか？"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes;
        const bool sameAttempt=confirmed&&!interrupted&&crankReady()&&diagnosticFresh();
        const auto verdict=crankTest.verdict(sameAttempt);
        const auto original=sameAttempt?constructorCrankVerdict(crankTest.engineStartedObserved,
            crankTest.constructorSamples,crankTest.constructorMinimum,crankTest.constructorReceived4052,
            crankTest.constructorLast4052):ConstructorCrankVerdict::Incomplete;
        const QString branch=original==ConstructorCrankVerdict::CrankPassed?QStringLiteral("CRANKPASSED"):
            original==ConstructorCrankVerdict::CrankFailed?QStringLiteral("CRANKFAILED"):
            original==ConstructorCrankVerdict::IntermittentFault?QStringLiteral("INTFAULT"):QStringLiteral("--");
        const QString originalDetails=QStringLiteral("\nDDBR5305: %1 | 4051 min=%2 (n=%3/4) | 4052=%4")
            .arg(branch,crankTest.constructorSamples?QString::number(crankTest.constructorMinimum):QStringLiteral("--"))
            .arg(crankTest.constructorSamples).arg(crankTest.constructorReceived4052?QString::number(crankTest.constructorLast4052):QStringLiteral("--"));
        QString diagnosis=tbIncomplete();
        switch(verdict){
        case CrankVerdict::NoSpeed:diagnosis=tb("Rotation confirmée, régime nul répété : vérifier capteur vilebrequin, câblage et cible.","Rotation confirmed, repeated zero RPM: check crank sensor, wiring and target.","Drehung bestätigt, wiederholt Drehzahl null: Kurbelwellensensor, Kabel und Geberrad prüfen.","Rotazione confermata, giri ripetutamente nulli: controllare sensore, cablaggio e ruota fonica.","Giro confirmado, RPM cero repetidas: comprobar sensor, cableado y rueda fónica.","Rotação confirmada, RPM zero repetidas: verificar sensor, cablagem e roda fónica.","Rotatie bevestigd, herhaald nul toeren: controleer krukassensor, bedrading en triggerwiel.","回転確認、回転数ゼロを繰り返し受信：センサー、配線、ターゲットを点検。");break;
        case CrankVerdict::NoPrimarySync:diagnosis=tb("Régime détecté, absence répétée de synchronisation primaire : contrôler signal et cible.","RPM detected, repeated absence of primary sync: check signal and target.","Drehzahl erkannt, Primärsynchronisation fehlt wiederholt: Signal und Geberrad prüfen.","Giri rilevati, sincronizzazione primaria ripetutamente assente: controllare segnale e ruota fonica.","RPM detectadas, ausencia repetida de sincronización primaria: comprobar señal y rueda fónica.","RPM detetadas, ausência repetida de sincronização primária: verificar sinal e roda fónica.","Toerental gedetecteerd, herhaald geen primaire sync: controleer signaal en triggerwiel.","回転数検出、一次同期が繰り返し欠落：信号とターゲットを点検。");break;
        case CrankVerdict::SyncLossObserved:diagnosis=tb("Perte de synchronisation observée ou nouveau signalement mémorisé : rechercher une coupure intermittente.","Observed sync loss or newly logged flag: investigate intermittent signal loss.","Synchronisationsverlust beobachtet oder neu gespeichert: zeitweiligen Signalausfall suchen.","Perdita di sincronizzazione osservata o appena registrata: cercare interruzioni intermittenti.","Pérdida de sincronización observada o recién registrada: buscar interrupciones intermitentes.","Perda de sincronização observada ou recém registada: procurar falha intermitente.","Synchronisatieverlies waargenomen of nieuw opgeslagen: zoek onderbroken signaal.","同期喪失を観察または新規記録：断続的な信号喪失を点検。");break;
        case CrankVerdict::SyncObserved:diagnosis=tb("Régime et synchronisation primaire observés ; ne garantit pas l'absence de panne intermittente.","RPM and primary sync observed; intermittent faults are not excluded.","Drehzahl und Primärsynchronisation beobachtet; sporadische Fehler nicht ausgeschlossen.","Giri e sincronizzazione primaria osservati; guasti intermittenti non esclusi.","RPM y sincronización primaria observadas; no se excluyen fallos intermitentes.","RPM e sincronização primária observadas; falhas intermitentes não excluídas.","Toerental en primaire sync waargenomen; intermitterende storingen niet uitgesloten.","回転数と一次同期を観察。断続故障は否定できません。");break;
        case CrankVerdict::SpeedOnly:diagnosis=tb("Régime détecté ; synchronisation insuffisamment observée.","RPM detected; insufficient synchronization observations.","Drehzahl erkannt; Synchronisation unzureichend beobachtet.","Giri rilevati; osservazioni di sincronizzazione insufficienti.","RPM detectadas; observación de sincronización insuficiente.","RPM detetadas; observação de sincronização insuficiente.","Toerental gedetecteerd; onvoldoende synchronisatiewaarnemingen.","回転数検出、同期観察不足。");break;
        default:break;
        }
        const QString details=QStringLiteral("\n\nn=%1 | RPM max=%2 | Sync+ %3 | Sync- %4 | 0 RPM=%5 | 61/11 log=%6")
            .arg(crankTest.samples).arg(crankTest.maxRpm).arg(crankTest.synchronized).arg(crankTest.unsynchronized)
            .arg(crankTest.zeroCranking).arg(crankTest.logged?1:0);
        EcuCommunicationLog::note(QStringLiteral("DDBR5305 observation verdict=%1 confirmed=%2").arg(int(verdict)).arg(confirmed)+details+originalDetails);
        const QString constructorLabel=original==ConstructorCrankVerdict::CrankPassed?
            tb("Branche constructeur : contrôle conforme","Manufacturer branch: check passed","Herstellerzweig: Prüfung bestanden","Ramo costruttore: controllo superato","Rama fabricante: control conforme","Ramo fabricante: verificação conforme","Fabriekstak: controle geslaagd","メーカー分岐：適合"):
            original==ConstructorCrankVerdict::CrankFailed?
            tb("Branche constructeur : contrôle non conforme","Manufacturer branch: check failed","Herstellerzweig: Prüfung nicht bestanden","Ramo costruttore: controllo non superato","Rama fabricante: control no conforme","Ramo fabricante: verificação não conforme","Fabriekstak: controle mislukt","メーカー分岐：不適合"):
            original==ConstructorCrankVerdict::IntermittentFault?
            tb("Branche constructeur : défaut intermittent","Manufacturer branch: intermittent fault","Herstellerzweig: sporadischer Fehler","Ramo costruttore: guasto intermittente","Rama fabricante: fallo intermitente","Ramo fabricante: falha intermitente","Fabriekstak: intermitterende fout","メーカー分岐：断続故障"):
            tb("Échantillons constructeur insuffisants","Insufficient manufacturer samples","Nicht genügend Herstellermessungen","Campioni costruttore insufficienti","Muestras del fabricante insuficientes","Amostras do fabricante insuficientes","Onvoldoende fabrieksmetingen","メーカー試験サンプル不足");
        workshopVerdict(QStringLiteral("2J"),2,original==ConstructorCrankVerdict::CrankPassed?WorkshopState::Conform:
            (original==ConstructorCrankVerdict::CrankFailed||original==ConstructorCrankVerdict::IntermittentFault)?WorkshopState::Fault:WorkshopState::Incomplete,
            diagnosis+details+QStringLiteral("\n")+constructorLabel+originalDetails);
        workshopInformation(this,choice,diagnosis+details+QStringLiteral("\n")+constructorLabel+originalDetails+QStringLiteral("\n61/11 secondary sync (min/max): %1").arg(observed(secondary)));return;
    }
    const auto verdict=kind==0?(automatic?mapVerdict(series,vehicle,mapFault(mapLast,t),t,mapMileage):Verdict::Incomplete):throttleVerdict(series,true,t);
    if(kind==0)EcuCommunicationLog::note(QStringLiteral("DDBR5101 global=4010 61/07 mean=%1 kPa n=%2 duration=%3 verdict=%4 profile=%5")
        .arg(series.mean(),0,'f',2).arg(series.count).arg(series.last-series.start).arg(int(verdict)).arg(mapProfile));
    bool offerLastPost=false;
    if(kind==1){
        const auto observed=throttleObservation(series,true,t);
        offerLastPost=observed==ThrottleObservation::NoMovement&&sensorReady()&&diagnosticFresh();
        if(offerLastPost)
            EcuCommunicationLog::note(QStringLiteral("DDBR5704 NOMOVEMENT: LASTPOST general circuit checks; manual verification required"));
        const char *observation=observed==ThrottleObservation::NoMovement?"NOMOVEMENT":
            observed==ThrottleObservation::NotFullyOpened?"NOTFULLYOPENED":
            observed==ThrottleObservation::Within?"REFERENCE_WITHIN":"INCOMPLETE";
        EcuCommunicationLog::note(QStringLiteral("DDBR5704 global=4012 61/08 max=%1 deg n=%2 verdict=%3 min=%4 deg observation=%5 observed_opening_max=%6 deg")
            .arg(series.maximum,0,'f',2).arg(series.count).arg(int(verdict)).arg(series.minimum,0,'f',2).arg(QString::fromLatin1(observation)).arg(series.openingMaximum,0,'f',2));
    }
    const QString result=verdict==Verdict::Within?
        tb("Mesure dans la référence constructeur.","Measurement within manufacturer reference.","Messwert im Herstellerreferenzbereich.","Misura nel riferimento del costruttore.","Medida dentro de referencia del fabricante.","Medição dentro da referência do fabricante.","Meting binnen fabrieksreferentie.","測定値はメーカー基準内。"):
        verdict==Verdict::Outside?
        tb("Mesure hors référence : contrôler le circuit et la mécanique.","Measurement outside reference: check circuit and mechanics.","Messwert außerhalb der Referenz: Stromkreis und Mechanik prüfen.","Misura fuori riferimento: controllare circuito e meccanica.","Medida fuera de referencia: comprobar circuito y mecánica.","Medição fora da referência: verificar circuito e mecânica.","Meting buiten referentie: controleer circuit en mechaniek.","基準外：回路と機械系を点検。"):tbIncomplete();
    workshopComparison(QStringLiteral("2J"),kind,verdict,result+QStringLiteral("\nn=%1 | min=%2 | max=%3").arg(series.count).arg(series.minimum).arg(series.maximum));
    workshopInformation(this,choice,result+QStringLiteral("\n%1 %2").arg(kind==0?series.mean():series.maximum,0,'f',2).arg(kind==0?QStringLiteral("kPa"):QStringLiteral("°"))+
        (kind==0?QStringLiteral("\n")+mapProfile:QString()));
    if(offerLastPost&&sensorReady()&&diagnosticFresh()&&QMessageBox::question(this,choice,
        tb("Ouvrir les contrôles électriques manuels LASTPOST ?","Open manual LASTPOST electrical checks?","Manuelle LASTPOST-Elektrikprüfungen öffnen?","Aprire i controlli elettrici manuali LASTPOST?","¿Abrir las comprobaciones eléctricas manuales LASTPOST?","Abrir os controlos elétricos manuais LASTPOST?","Handmatige elektrische LASTPOST-controles openen?","LASTPOST手動電気点検を開きますか？"),
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes){
        if(!sensorReady()||!diagnosticFresh()){workshopInformation(this,choice,tbIncomplete());return;}
        testBookLastPost(this,choice,crankOrigin,QStringLiteral("DDBR5704"));
    }
}

void DiagnosticPanel::runTestBookActive(int kind,const QString &title,QString *selfTestCode)
{
    if(selfTestCode)selfTestCode->clear();
    auto *worker=m_testBookWorker;
    const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
        worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
        m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh();};
    if(!ready())return;
    const bool injector=kind==4,coil=kind==10;
    if(!injector&&!coil&&kind!=3)return;
    const bool actuator=injector||coil;
    const QString origin=EcuCommunicationLog::currentPath();
    const auto sameSession=[&](){return ready()&&EcuCommunicationLog::currentPath()==origin;};
    int topology=0,channel=0;
    QList<int> channels{0};
    if(actuator){
        bool ok=false;
        const QStringList choices{QStringLiteral("4"),QStringLiteral("6")};
        const auto count=WorkshopInputDialog::getItem(this,title,
            coil?tb("Topologie vérifiée : 4 ou 6 cylindres (2 ou 3 bobines)","Verified topology: 4 or 6 cylinders (2 or 3 coils)","Geprüfte Topologie: 4 oder 6 Zylinder (2 oder 3 Spulen)","Topologia verificata: 4 o 6 cilindri (2 o 3 bobine)","Topología verificada: 4 o 6 cilindros (2 o 3 bobinas)","Topologia verificada: 4 ou 6 cilindros (2 ou 3 bobinas)","Gecontroleerde topologie: 4 of 6 cilinders (2 of 3 bobines)","確認済み構成：4または6気筒（2または3コイル）"):
            tb("Nombre de voies logiques d'injection vérifié","Verified logical injection channels","Geprüfte logische Einspritzkanäle","Canali logici di iniezione verificati","Canales lógicos de inyección verificados","Canais lógicos de injeção verificados","Gecontroleerde logische injectiekanalen","確認済み論理噴射チャンネル数"),choices,0,false,&ok);
        if(!ok||!sameSession())return;
        topology=count.toInt();
        channels.clear();
        if(coil)channels=TestBook2JSensors::coilOrder(topology);
        else{
            channel=WorkshopInputDialog::getInt(this,title,
                tb("Voie logique vérifiée (0 = toutes, pas numéro de cylindre)","Verified logical channel (0 = all, not cylinder number)","Geprüfter logischer Kanal (0 = alle, keine Zylindernummer)","Canale logico verificato (0 = tutti, non numero cilindro)","Canal lógico verificado (0 = todos, no número de cilindro)","Canal lógico verificado (0 = todos, não número de cilindro)","Gecontroleerd logisch kanaal (0 = alle, geen cilindernummer)","確認済み論理チャンネル（0=全て、気筒番号ではない）"),1,0,topology,1,&ok);
            if(!ok||!sameSession())return;
            if(channel)channels<<channel;
            else for(int n=1;n<=topology;++n)channels<<n;
        }
    }
    if(channels.isEmpty())return;
    const auto precautions=actuator?
        tb("Moteur arrêté, véhicule immobilisé, montage et voie vérifiés. Charge de test adaptée, alimentation carburant neutralisée, protection indépendante contre une activation prolongée et coupure électrique sûre. Confirmer avant chaque impulsion.",
           "Engine stopped, vehicle secured, circuit and channel verified. Suitable test load, fuel supply disabled, independent protection against prolonged activation and safe power isolation. Confirm before each pulse.",
           "Motor aus, Fahrzeug gesichert, Schaltung und Kanal geprüft. Geeignete Prüflast, Kraftstoffzufuhr aus, unabhängiger Dauerschutz und sichere Abschaltung. Vor jedem Impuls bestätigen.",
           "Motore spento, veicolo fermo, circuito e canale verificati. Carico adeguato, carburante disattivato, protezione indipendente da attivazione prolungata e isolamento sicuro. Confermare ogni impulso.",
           "Motor parado, vehículo inmovilizado, circuito y canal verificados. Carga adecuada, combustible desactivado, protección independiente contra activación prolongada y corte seguro. Confirmar cada pulso.",
           "Motor parado, veículo imobilizado, circuito e canal verificados. Carga adequada, combustível desativado, proteção independente contra ativação prolongada e corte seguro. Confirmar cada pulso.",
           "Motor uit, voertuig vastgezet, circuit en kanaal gecontroleerd. Geschikte testbelasting, brandstoftoevoer uit, onafhankelijke bescherming tegen langdurige activering en veilige uitschakeling. Bevestig elke puls.",
           "エンジン停止、車両固定、回路とチャンネル確認済み。適切な負荷、燃料供給停止、長時間作動への独立保護、安全な電源遮断。各パルス前に確認。"):
        tb("Moteur arrêté, véhicule immobilisé, alimentation stable. Lancer le contrôle ROM puis lire les indicateurs mémorisés ?","Engine stopped, vehicle secured, stable supply. Start ROM check and read stored flags?","Motor aus, Fahrzeug gesichert, stabile Versorgung. ROM-Prüfung starten und gespeicherte Flags lesen?","Motore spento, veicolo fermo, alimentazione stabile. Avviare controllo ROM e leggere flag memorizzati?","Motor parado, vehículo inmovilizado, alimentación estable. ¿Iniciar comprobación ROM y leer indicadores guardados?","Motor parado, veículo imobilizado, alimentação estável. Iniciar verificação ROM e ler indicadores guardados?","Motor uit, voertuig vastgezet, stabiele voeding. ROM-controle starten en opgeslagen vlaggen lezen?","エンジン停止、車両固定、安定電源。ROM検査と記録フラグ読取を開始しますか？");
    const QString coilLimits=QStringLiteral("1300–8400 µs");
    const auto coilWarning=coil?tb("Attention : haute tension d’allumage. Frein serré, point mort ou P. Neutraliser tout démarrage et toute alimentation en carburant ; ne pas toucher les circuits haute tension.","Warning: high ignition voltage. Parking brake on, neutral or P. Prevent starting and disable fuel supply; do not touch high-voltage circuits.","Achtung: Hochspannung. Feststellbremse, Leerlauf oder P. Start und Kraftstoffzufuhr verhindern; Hochspannungskreise nicht berühren.","Attenzione: alta tensione. Freno inserito, folle o P. Impedire avviamento e alimentazione carburante; non toccare circuiti ad alta tensione.","Atención: alta tensión. Freno aplicado, punto muerto o P. Impida el arranque y el suministro de combustible; no toque circuitos de alta tensión.","Atenção: alta tensão. Travão acionado, ponto morto ou P. Impedir arranque e alimentação de combustível; não tocar nos circuitos de alta tensão.","Waarschuwing: hoogspanning. Handrem, neutraal of P. Starten en brandstoftoevoer voorkomen; hoogspanningscircuits niet aanraken.","警告：点火高電圧。駐車ブレーキ、ニュートラルまたはP。始動と燃料供給を防止し、高電圧回路に触れないでください。")+QStringLiteral("\n\n"):QString();
    const auto retryText=tb("Répéter le test ?","Repeat the test?","Prüfung wiederholen?","Ripetere la prova?","¿Repetir la prueba?","Repetir o teste?","Test herhalen?","再試験しますか？");
    do{
    QMap<int,QString> coilResults,injectorResults;
    QMap<int,bool> injectorAudible;
    workshopVerdict(QStringLiteral("2J"),kind,WorkshopState::Incomplete,QString());
    for(int selected:channels){
    channel=selected;
    for(;;){
        const QString channelText=actuator?QStringLiteral("\n\n")+tb("Voie : ","Channel: ","Kanal: ","Canale: ","Canal: ","Canal: ","Kanaal: ","チャンネル：")+QString::number(channel):QString();
        if(!sameSession()||QMessageBox::question(this,title,coilWarning+precautions+channelText,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!sameSession())return;
        quint64 token=0;
        QDialog pending(this);pending.setWindowTitle(title);
        QVBoxLayout layout(&pending);
        QLabel label(tb("Commande en cours…","Request in progress…","Anfrage läuft…","Richiesta in corso…","Solicitud en curso…","Pedido em curso…","Aanvraag bezig…","要求処理中…"),&pending);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
        connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){
            if(token)worker->cancel2JDiscreteTest(token);
            buttons.setEnabled(false);
        });
        QVariantMap result;bool received=false;
        connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int id,QVariantMap report){
            if(!token||t!=token||id!=(coil?0xc1:injector?0xc2:0xc8))return;
            received=true;result=report;pending.accept();
        },Qt::QueuedConnection);
        // Subscribe before dispatch so an immediate refusal cannot be lost.
        token=actuator?worker->request2JMaintenanceActuator(coil?0xc1:0xc2,channel,topology,true):worker->request2JRomChecksum(true);
        if(!token){workshopInformation(this,title,tbIncomplete());return;}
        QTimer deadline;deadline.setSingleShot(true);
        connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
        deadline.start(20000);pending.exec();deadline.stop();
        if(!received){worker->cancel2JDiscreteTest(token);workshopInformation(this,title,tbIncomplete());return;}
        const auto card=coil?QStringLiteral("DDBR5913"):injector?QStringLiteral("DDBR4101"):QStringLiteral("DDBR4406");
        if(EcuCommunicationLog::currentPath()!=origin){workshopInformation(this,title,tbIncomplete());return;}
        EcuCommunicationLog::note(QStringLiteral("TestBook ")+card+QStringLiteral(" channel=%1 ").arg(channel)+
            QString::fromUtf8(QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)));
        if(result.value("interrupted").toBool()||result.value("recovery_required").toBool()){
            workshopInformation(this,title,tbIncomplete());return;
        }
        if(coil){
            int charge=0;
            const auto verdict=TestBook2JSensors::coilChargeVerdict(result,&charge);
            if(verdict==TestBook2JSensors::Verdict::Incomplete){
                workshopInformation(this,title,tbIncomplete());return;
            }
            const auto classification=verdict==TestBook2JSensors::Verdict::Within?
                tb("Valeur reçue dans la plage","Received value within range","Empfangener Wert im Bereich","Valore ricevuto nell’intervallo","Valor recibido dentro del intervalo","Valor recebido dentro do intervalo","Ontvangen waarde binnen bereik","受信値は範囲内"):
                tb("Valeur reçue hors plage : contrôler le circuit","Received value outside range: check circuit","Empfangener Wert außerhalb: Schaltung prüfen","Valore ricevuto fuori intervallo: controllare circuito","Valor recibido fuera de rango: comprobar circuito","Valor recebido fora do intervalo: verificar circuito","Ontvangen waarde buiten bereik: controleer circuit","受信値は範囲外：回路を点検");
            // The ECU value has no proven freshness; preserve the comparison without green.
            workshopVerdict(QStringLiteral("2J"),10,WorkshopState::Incomplete,QString::number(channel)+QStringLiteral(" : %1 µs — ").arg(charge)+classification);
            coilResults.insert(channel,tb("Bobine ","Coil ","Spule ","Bobina ","Bobina ","Bobina ","Bobine ","コイル")+QString::number(channel)+QStringLiteral(" : %1 µs — ").arg(charge)+classification);
            break;
        }
        if(!actuator){
            if(!result.value("ecu_self_test_start_acknowledged").toBool()||
               result.value("ecu_self_test_read_state").toString()!=QStringLiteral("received")){
                workshopInformation(this,title,tbIncomplete());return;
            }
            const auto state=[&](const char *key){
                return result.value(QString::fromLatin1(key)).toBool()?
                    tb("signalé","flagged","gemeldet","segnalato","detectado","assinalado","gemeld","検出"):
                    tb("non signalé","not flagged","nicht gemeldet","non segnalato","no detectado","não assinalado","niet gemeld","未検出");};
            const QString message=tb("Indicateurs mémorisés, âge inconnu. Ne prouvent pas la réussite de l'autotest complet.",
                "Stored flags, age unknown. Do not prove full self-test success.","Gespeicherte Flags, Alter unbekannt. Kein Nachweis eines vollständigen Selbsttests.",
                "Flag memorizzati, età ignota. Non provano il successo dell'autotest completo.","Indicadores guardados, antigüedad desconocida. No prueban el éxito de la autoprueba completa.",
                "Indicadores guardados, idade desconhecida. Não provam sucesso do autoteste completo.","Opgeslagen vlaggen, ouderdom onbekend. Geen bewijs van volledige zelftest.","記録フラグ、時期不明。自己診断全体の合格を証明しません。");
            const auto code=result.value(QStringLiteral("ecu_self_test_testbook_result")).toString();
            QString classification;
            if(code==QStringLiteral("TESTPASSED"))classification=tb("Aucun défaut signalé par le résultat reçu","No fault flagged in the received result","Kein Fehler im empfangenen Ergebnis","Nessun guasto nel risultato ricevuto","Sin fallo en el resultado recibido","Sem falha no resultado recebido","Geen fout in ontvangen resultaat","受信結果に故障表示なし");
            else if(code==QStringLiteral("ROMFAULT"))classification=tb("Défaut ROM signalé","ROM fault flagged","ROM-Fehler gemeldet","Guasto ROM segnalato","Fallo ROM indicado","Falha ROM assinalada","ROM-fout gemeld","ROM故障表示");
            else if(code==QStringLiteral("ADCFAULT"))classification=tb("Défaut analogique signalé","Analogue fault flagged","Analogfehler gemeldet","Guasto analogico segnalato","Fallo analógico indicado","Falha analógica assinalada","Analoge fout gemeld","アナログ故障表示");
            else if(code==QStringLiteral("BOTHFAULTS"))classification=tb("Défauts ROM et analogique signalés","ROM and analogue faults flagged","ROM- und Analogfehler gemeldet","Guasti ROM e analogico segnalati","Fallos ROM y analógico indicados","Falhas ROM e analógica assinaladas","ROM- en analoge fout gemeld","ROM・アナログ故障表示");
            else classification=tb("Autre résultat constructeur : code non attribué","Other manufacturer result: unassigned code","Anderes Herstellerergebnis: nicht zugeordnet","Altro risultato costruttore: codice non attribuito","Otro resultado del fabricante: código no asignado","Outro resultado do fabricante: código não atribuído","Ander fabrieksresultaat: code niet toegewezen","その他のメーカー結果：未割当コード");
            auto details=classification+QStringLiteral(" (DDBR4406: %1)\n").arg(code)+message+QStringLiteral("\nROM: %1\nADC: %2\nRaw: 0x%3")
                .arg(state("ecu_self_test_rom_failure_flag"),state("ecu_self_test_analog_failure_flag"))
                .arg(result.value("ecu_self_test_raw").toInt(),2,16,QLatin1Char('0'));
            const auto startup=result.value(QStringLiteral("ecu_self_test_startup_observations")).toMap();
            const auto observedFlag=[&](const char *name){
                const auto key=QString::fromLatin1(name);
                return startup.contains(key)?QString::number(startup.value(key).toBool()?1:0):QStringLiteral("--");
            };
            details+=QStringLiteral("\n")+tb("Indicateurs de démarrage relus (pas un nouvel autotest) :",
                "Startup flags reread (not a new self-test):","Startflags erneut gelesen (kein neuer Selbsttest):",
                "Indicatori di avvio riletti (non un nuovo autotest):","Indicadores de arranque releídos (no una nueva autoprueba):",
                "Indicadores de arranque relidos (não um novo autoteste):","Opstartflags opnieuw gelezen (geen nieuwe zelftest):","起動時フラグ再読取（新規自己診断ではない）：")+
                QStringLiteral("\nRAM: %1 | C8 guard: %2").arg(observedFlag("ecu_self_test_ram_positive_flag"),
                    observedFlag("ecu_self_test_read_guard"));
            const auto comparison=result.value(QStringLiteral("ecu_self_test_startup_comparison")).toString();
            if(comparison==QStringLiteral("changed")||comparison==QStringLiteral("unchanged")){
                const auto before=result.value(QStringLiteral("ecu_self_test_startup_before")).toMap();
                details+=QStringLiteral("\n")+tb("Avant C8","Before C8","Vor C8","Prima di C8","Antes de C8","Antes de C8","Vóór C8","C8 前")+
                    QStringLiteral(": RAM %1 | C8 guard %2").arg(before.value(QStringLiteral("ecu_self_test_ram_positive_flag")).toInt()).arg(before.value(QStringLiteral("ecu_self_test_read_guard")).toInt())+
                    QStringLiteral("\n")+(comparison==QStringLiteral("changed")?
                    tb("Variation observée ; nouvel autotest non prouvé.","Change observed; new self-test not proven.","Änderung beobachtet; neuer Selbsttest nicht bewiesen.","Variazione osservata; nuovo autotest non provato.","Cambio observado; nueva autoprueba no demostrada.","Variação observada; novo autoteste não provado.","Verandering waargenomen; nieuwe zelftest niet bewezen.","変化を観察、新規自己診断は未証明。"):
                    tb("Indicateurs inchangés ; nouvel autotest non prouvé.","Flags unchanged; new self-test not proven.","Flags unverändert; neuer Selbsttest nicht bewiesen.","Indicatori invariati; nuovo autotest non provato.","Indicadores sin cambios; nueva autoprueba no demostrada.","Indicadores inalterados; novo autoteste não provado.","Vlaggen ongewijzigd; nieuwe zelftest niet bewezen.","フラグ不変、新規自己診断は未証明。"));
            }
            workshopVerdict(QStringLiteral("2J"),3,
                (code==QStringLiteral("ROMFAULT")||code==QStringLiteral("ADCFAULT")||code==QStringLiteral("BOTHFAULTS"))?WorkshopState::Fault:WorkshopState::Incomplete,details);
            if(code!=QStringLiteral("TESTPASSED")&&sameSession()){
                if(QMessageBox::question(this,title,details+QStringLiteral("\n\n")+retryText,
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes)continue;
            }else workshopInformation(this,title,details);
            if(selfTestCode&&sameSession()&&(code==QStringLiteral("TESTPASSED")||code==QStringLiteral("ROMFAULT")||code==QStringLiteral("ADCFAULT")||code==QStringLiteral("BOTHFAULTS")))*selfTestCode=code;
            return;
        }
        if(!result.value("start").toMap().value("acknowledged").toBool()){
            workshopInformation(this,title,tbIncomplete());return;
        }
        const auto heard=QMessageBox::question(this,title,
            tb("Commande acceptée. As-tu entendu l'injecteur sélectionné ?","Command accepted. Did you hear the selected injector?","Befehl angenommen. War der gewählte Injektor hörbar?","Comando accettato. Hai sentito l'iniettore selezionato?","Orden aceptada. ¿Se oyó el inyector seleccionado?","Comando aceite. Ouviu o injetor selecionado?","Opdracht aanvaard. Heb je de geselecteerde injector gehoord?","要求受理。選択したインジェクターの音を確認しましたか？"),
            QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::Cancel);
        if(EcuCommunicationLog::currentPath()!=origin){workshopInformation(this,title,tbIncomplete());return;}
        EcuCommunicationLog::note(QStringLiteral("DDBR4101 channel=%1 operator_audible=%2").arg(channel).arg(heard==QMessageBox::Yes?"yes":heard==QMessageBox::No?"no":"unknown"));
        if(heard==QMessageBox::Cancel)return;
        injectorAudible.insert(channel,heard==QMessageBox::Yes);
        injectorResults.insert(channel,tb("Voie ","Channel ","Kanal ","Canale ","Canal ","Canal ","Kanaal ","チャンネル")+
            QString::number(channel)+QStringLiteral(" : ")+(heard==QMessageBox::Yes?
                tb("Clic confirmé","Click confirmed","Klicken bestätigt","Clic confermato","Clic confirmado","Clique confirmado","Klik bevestigd","作動音確認"):
                tb("Clic non confirmé","Click not confirmed","Klicken nicht bestätigt","Clic non confermato","Clic no confirmado","Clique não confirmado","Klik niet bevestigd","作動音未確認")));
        if(heard==QMessageBox::No)workshopInformation(this,title,
            tb("Aucun bruit confirmé : contrôler le circuit et l'injecteur. La commande seule ne prouve pas l'action physique.","No sound confirmed: check circuit and injector. Command alone does not prove physical action.","Kein Geräusch bestätigt: Schaltung und Injektor prüfen. Befehl allein beweist keine Wirkung.","Nessun rumore confermato: controllare circuito e iniettore. Il comando non prova l'azione fisica.","Sin ruido confirmado: comprobar circuito e inyector. La orden no prueba acción física.","Sem ruído confirmado: verificar circuito e injetor. O comando não prova ação física.","Geen geluid bevestigd: controleer circuit en injector. Opdracht bewijst geen werking.","作動音未確認：回路とインジェクターを点検。要求だけでは実作動を証明しません。"));
        if(!sameSession())return;
        if(QMessageBox::question(this,title,
            tb("Répéter sur la même voie ?","Repeat on the same channel?","Auf demselben Kanal wiederholen?","Ripetere sullo stesso canale?","¿Repetir en el mismo canal?","Repetir no mesmo canal?","Herhalen op hetzelfde kanaal?","同じチャンネルで繰り返しますか？"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)break;
    }
    }
    if(!coil){
        QStringList results;
        for(auto it=injectorResults.cbegin();it!=injectorResults.cend();++it)results<<it.value();
        bool allAudible=injectorAudible.size()==channels.size();
        bool silent=false;
        for(auto it=injectorAudible.cbegin();it!=injectorAudible.cend();++it){allAudible=allAudible&&it.value();silent=silent||!it.value();}
        workshopVerdict(QStringLiteral("2J"),4,silent?WorkshopState::Fault:allAudible?WorkshopState::Conform:WorkshopState::Incomplete,results.join(QLatin1Char('\n')));
        if(!results.isEmpty())workshopInformation(this,title,results.join(QLatin1Char('\n')));
        return;
    }
    QStringList summary;
    for(auto it=coilResults.cbegin();it!=coilResults.cend();++it)summary<<it.value();
    const QString details=summary.join(QLatin1Char('\n'))+QStringLiteral("\n\n")+coilLimits+QStringLiteral("\n")+
        tb("Résultats mémorisés : âge inconnu. Ne certifient ni l’étincelle ni la réussite physique du test.","Stored results: age unknown. They certify neither spark nor physical test success.","Gespeicherte Ergebnisse: Alter unbekannt. Kein Nachweis von Funken oder physischem Testerfolg.","Risultati memorizzati: età ignota. Non certificano scintilla o esito fisico.","Resultados guardados: antigüedad desconocida. No certifican chispa ni éxito físico.","Resultados memorizados: idade desconhecida. Não certificam faísca nem sucesso físico.","Opgeslagen resultaten: ouderdom onbekend. Geen bewijs van vonk of fysieke werking.","保存結果：時期不明。火花や実作動の成功は保証しません。");
    workshopVerdict(QStringLiteral("2J"),10,WorkshopState::Incomplete,details);
    if(!sameSession()){workshopInformation(this,title,details);return;}
    if(QMessageBox::question(this,title,details+QStringLiteral("\n\n")+retryText,
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
    }while(sameSession());
}

// ISO0008 LASTPOST.TSG GENERALCHECKS: external checks, never ECU readings.
// The operator may need to disconnect power; no active test is sent here.
static bool testBookLastPost(QWidget *parent,const QString &title,const QString &origin,const QString &card)
{
    const QString heading=title+QStringLiteral(" — LASTPOST");
    const QStringList steps{
        tb("Fusibles : vérifier les fusibles du circuit selon le schéma du véhicule.",
           "Fuses: check circuit fuses using the vehicle wiring diagram.",
           "Sicherungen: Stromkreissicherungen anhand des Fahrzeugschaltplans prüfen.",
           "Fusibili: controllare i fusibili del circuito secondo lo schema del veicolo.",
           "Fusibles: comprobar los fusibles según el esquema del vehículo.",
           "Fusíveis: verificar os fusíveis segundo o esquema do veículo.",
           "Zekeringen: controleer de zekeringen volgens het voertuigschema.",
           "ヒューズ：車両配線図に従い回路のヒューズを点検。"),
        tb("Alimentations : mesurer au voltmètre les alimentations batterie indiquées par le schéma. Référence LASTPOST : au moins 11,7 V.",
           "Supplies: use a voltmeter on the battery supplies specified by the wiring diagram. LASTPOST reference: at least 11.7 V.",
           "Versorgung: Batteriespeisungen laut Schaltplan mit Voltmeter messen. LASTPOST: mindestens 11,7 V.",
           "Alimentazioni: misurare con voltmetro le alimentazioni batteria indicate nello schema. LASTPOST: almeno 11,7 V.",
           "Alimentaciones: medir con voltímetro las alimentaciones de batería indicadas en el esquema. LASTPOST: al menos 11,7 V.",
           "Alimentações: medir com voltímetro as alimentações da bateria indicadas no esquema. LASTPOST: pelo menos 11,7 V.",
           "Voedingen: meet met een voltmeter de accuvoedingen volgens het schema. LASTPOST: minimaal 11,7 V.",
           "電源：配線図指定のバッテリー電源を電圧計で測定。LASTPOST基準：11.7 V以上。"),
        tb("Couper et isoler l'alimentation, vérifier l'absence de tension. Contrôler ensuite la continuité des masses vers le négatif batterie et des fils selon le schéma.",
           "Switch off and isolate power; verify absence of voltage. Then check continuity of grounds to battery negative and wires according to the diagram.",
           "Versorgung abschalten und trennen; Spannungsfreiheit prüfen. Dann Masseverbindungen zum Batterieminus und Leitungen laut Schaltplan auf Durchgang prüfen.",
           "Spegnere e isolare l'alimentazione; verificare l'assenza di tensione. Controllare continuità delle masse al negativo batteria e dei fili secondo lo schema.",
           "Cortar y aislar la alimentación; verificar ausencia de tensión. Comprobar continuidad de masas al negativo de batería y de cables según el esquema.",
           "Desligar e isolar a alimentação; verificar ausência de tensão. Verificar continuidade das massas ao negativo da bateria e dos fios segundo o esquema.",
           "Schakel de voeding uit en isoleer deze; controleer spanningsloosheid. Controleer daarna massa naar accumin en draadcontinuïteit volgens schema.",
           "電源を遮断・分離し無電圧を確認。配線図に従いバッテリーマイナスへのアースと配線の導通を点検。"),
        tb("Toujours hors tension, isoler les composants selon le schéma avant l'ohmmètre. Contrôler l'isolation des lignes de signal concernées vers la masse : au moins 10 kΩ.",
           "With power still isolated, isolate components as specified by the wiring diagram before using the ohmmeter. Check applicable signal lines to ground: at least 10 kΩ.",
           "Weiterhin spannungsfrei, Bauteile laut Schaltplan vor Ohmmessung trennen. Betroffene Signalleitungen gegen Masse prüfen: mindestens 10 kΩ.",
           "Sempre senza tensione, isolare i componenti secondo lo schema prima dell'ohmmetro. Isolamento dei segnali interessati verso massa: almeno 10 kΩ.",
           "Sin tensión, aislar los componentes según el esquema antes del ohmímetro. Aislamiento de líneas de señal pertinentes a masa: al menos 10 kΩ.",
           "Sem tensão, isolar componentes segundo o esquema antes do ohmímetro. Isolamento das linhas de sinal aplicáveis à massa: pelo menos 10 kΩ.",
           "Nog spanningsloos, isoleer componenten volgens het schema vóór gebruik van de ohmmeter. Relevante signaallijnen naar massa: minimaal 10 kΩ.",
           "無電圧のまま配線図に従い部品を分離してから抵抗測定。該当信号線の対地絶縁：10 kΩ以上。")};
    const QStringList keys{QStringLiteral("fuses"),QStringLiteral("supply"),QStringLiteral("continuity"),QStringLiteral("isolation")};
    const QStringList choices{
        tb("Non vérifié","Not checked","Nicht geprüft","Non verificato","No comprobado","Não verificado","Niet gecontroleerd","未確認"),
        tb("Conforme (mesure externe)","Pass (external check)","In Ordnung (extern)","Conforme (esterno)","Conforme (externo)","Conforme (externo)","In orde (extern)","正常（外部測定）"),
        tb("Anomalie constatée","Fault found","Fehler festgestellt","Anomalia rilevata","Anomalía detectada","Anomalia detetada","Afwijking gevonden","異常あり")};
    const QStringList codes{QStringLiteral("unchecked"),QStringLiteral("pass"),QStringLiteral("fault")};
    QStringList summary;
    QVariantMap report;
    bool cancelled=false;
    for(int i=0;i<steps.size();++i){
        bool ok=false;
        const bool numeric=i==1||i==3;
        QStringList options=choices;
        if(numeric)options<<tb("Saisir la valeur minimale mesurée (tous les points concernés)","Enter lowest measured value (all applicable points)","Kleinsten Messwert eingeben (alle relevanten Punkte)","Inserire valore minimo misurato (tutti i punti pertinenti)","Introducir valor mínimo medido (todos los puntos pertinentes)","Introduzir valor mínimo medido (todos os pontos aplicáveis)","Laagste meetwaarde invoeren (alle relevante punten)","最小実測値を入力（該当する全測定点）");
        const QString choice=WorkshopInputDialog::getItem(parent,heading,steps.at(i),options,0,false,&ok);
        if(!ok){cancelled=true;break;}
        const int index=options.indexOf(choice);
        if(index<0){cancelled=true;break;}
        if(numeric&&index==choices.size()){
            const QString unit=i==1?QStringLiteral("V"):QStringLiteral("kΩ");
            const double value=WorkshopInputDialog::getDouble(parent,heading,options.last()+QStringLiteral(" (%1)").arg(unit),
                0.0,i==1?-1000.0:0.0,i==1?1000.0:1000000000.0,3,&ok);
            if(!ok){cancelled=true;break;}
            const auto verdict=TestBook2JSensors::lastPostMeasurementVerdict(i==1,value);
            if(verdict==TestBook2JSensors::Verdict::Incomplete){cancelled=true;break;}
            const bool pass=verdict==TestBook2JSensors::Verdict::Within;
            report.insert(keys.at(i),codes.at(pass?1:2));
            report.insert(keys.at(i)+QStringLiteral("_minimum"),value);
            report.insert(keys.at(i)+QStringLiteral("_unit"),unit);
            summary<<steps.at(i)+QStringLiteral("\n%1 %2 — ").arg(value,0,'f',3).arg(unit)+choices.at(pass?1:2);
        }else{
            report.insert(keys.at(i),codes.at(index));
            summary<<steps.at(i)+QStringLiteral("\n")+choice;
        }
    }
    int answered=0;
    for(const auto &key:keys)if(report.contains(key))++answered;
    report.insert(QStringLiteral("steps_answered"),answered);
    report.insert(QStringLiteral("steps_total"),int(keys.size()));
    report.insert(QStringLiteral("cancelled"),cancelled);
    // Do not attribute external work to a subsequently opened ECU session.
    if(!origin.isEmpty()&&EcuCommunicationLog::currentPath()==origin)
        EcuCommunicationLog::note(card+QStringLiteral(" LASTPOST external ")+
            QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
    const QString notice=tb("Contrôles externes : les valeurs saisies sont comparées aux seuils, sans mesure ECU ni verdict automatique sur le composant ou le calculateur.",
        "External checks: entered values are compared with limits, without ECU measurement or automatic component or ECU diagnosis.",
        "Externe Prüfungen: Eingabewerte werden mit Grenzwerten verglichen, ohne ECU-Messung oder automatische Bauteil- oder ECU-Diagnose.",
        "Controlli esterni: valori inseriti confrontati con le soglie, senza misure ECU o diagnosi automatica del componente o della centralina.",
        "Comprobaciones externas: valores introducidos comparados con límites, sin medición ECU ni diagnóstico automático del componente o de la centralita.",
        "Controlos externos: valores introduzidos comparados com limites, sem medição ECU nem diagnóstico automático do componente ou da centralina.",
        "Externe controles: ingevoerde waarden vergeleken met grenzen, zonder ECU-meting of automatische diagnose van onderdeel of ECU.",
        "外部点検：入力値を基準と比較。ECUによる測定や部品・ECUの自動診断はありません。");
    if(cancelled)summary<<tb("Procédure interrompue.","Procedure interrupted.","Prüfung abgebrochen.","Procedura interrotta.","Procedimiento interrumpido.","Procedimento interrompido.","Procedure afgebroken.","手順中断。");
    workshopInformation(parent,heading,summary.join(QStringLiteral("\n\n"))+QStringLiteral("\n\n")+notice+
        QStringLiteral("\n\n")+testBookPowerIsolationReminder());
    return !cancelled;
}

// DDBR5904 v1.12: VIS1CLICK/PASSORFAIL1 followed by VIS2CLICK/
// PASSORFAIL2. Reuse the qualified timed output test and its cleanup;
// never infer a mechanical response from an acknowledgement.
void DiagnosticPanel::runTestBookValveClicks(const QString &title,bool purge,bool acoustic)
{
    auto *worker=m_testBookWorker;
    const QString origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
        worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
        m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh()&&EcuCommunicationLog::currentPath()==origin;};
    if(!ready())return;
    const QString precautions=purge?tb(
        "Vanne de purge présente et montage vérifié. Véhicule immobilisé, moteur arrêté, frein serré, point mort ou P, zone ventilée, aucune fuite de carburant. Prévoir une coupure électrique sûre. Commander 50 % pendant le test temporisé existant, puis demander le retour normal.",
        "Purge valve fitted and installation verified. Vehicle stationary, engine stopped, parking brake on, neutral or P, ventilated area, no fuel leaks. Have safe power isolation ready. Request 50% during the existing timed test, then request normal control.",
        "Spülventil vorhanden und Einbau geprüft. Fahrzeug steht, Motor aus, Feststellbremse, Leerlauf oder P, belüfteter Bereich, kein Kraftstoffleck. Sichere Abschaltung bereithalten. 50 % im bestehenden Zeit-Test anfordern, danach Normalbetrieb anfordern.",
        "Valvola di spurgo presente e impianto verificato. Veicolo fermo, motore spento, freno inserito, folle o P, area ventilata, nessuna perdita di carburante. Predisporre isolamento sicuro. Comandare 50% nel test temporizzato esistente, poi richiedere il controllo normale.",
        "Válvula de purga presente y montaje verificado. Vehículo inmóvil, motor parado, freno aplicado, punto muerto o P, zona ventilada, sin fugas de combustible. Preparar un corte seguro. Solicitar 50% en la prueba temporizada existente y después control normal.",
        "Válvula de purga presente e montagem verificada. Veículo parado, motor parado, travão acionado, ponto morto ou P, zona ventilada, sem fugas de combustível. Preparar corte seguro. Solicitar 50% no teste temporizado existente e depois controlo normal.",
        "Spoelklep aanwezig en installatie gecontroleerd. Voertuig stil, motor uit, handrem, neutraal of P, ventilatie, geen brandstoflekkage. Veilige stroomonderbreking beschikbaar. Vraag 50% tijdens de bestaande tijdtest en daarna normale regeling.",
        "パージバルブ装備と取り付け確認済み。車両停止、エンジン停止、駐車ブレーキ、NまたはP、換気、燃料漏れなし。安全な電源遮断を用意。既存の時間制限テストで50%を要求し、通常制御への復帰を要求します。"):tb(
        "Uniquement si le véhicule possède réellement les deux sorties VIS/VVC. Moteur arrêté, frein serré, point mort ou P. Montage et voies vérifiés, pièces mobiles dégagées, charge adaptée, protection et coupure électrique indépendantes. Écouter le clic, qui peut être faible. Confirmer chaque activation.",
        "Only if the vehicle actually has both VIS/VVC outputs. Engine stopped, parking brake on, neutral or P. Verify installation and channels, keep clear of moving parts, suitable load, independent protection and safe isolation. Listen for a possibly quiet click. Confirm each activation.",
        "Nur bei tatsächlich vorhandenen beiden VIS/VVC-Ausgängen. Motor aus, Feststellbremse, Leerlauf oder P. Aufbau und Kanäle prüfen, bewegliche Teile freihalten, geeignete Last, unabhängiger Schutz und Abschaltung. Auf das eventuell leise Klicken achten. Jede Aktivierung bestätigen.",
        "Solo se il veicolo ha entrambe le uscite VIS/VVC. Motore spento, freno inserito, folle o P. Verificare impianto e canali, parti mobili libere, carico adeguato, protezione e isolamento indipendenti. Ascoltare il clic, anche debole. Confermare ogni attivazione.",
        "Solo si el vehículo tiene ambas salidas VIS/VVC. Motor parado, freno aplicado, punto muerto o P. Verificar instalación y canales, alejarse de piezas móviles, carga adecuada, protección y corte independientes. Escuchar el clic, que puede ser leve. Confirmar cada activación.",
        "Apenas se o veículo tiver ambas as saídas VIS/VVC. Motor parado, travão acionado, ponto morto ou P. Verificar montagem e canais, afastar-se de peças móveis, carga adequada, proteção e corte independentes. Ouvir o clique, que pode ser fraco. Confirmar cada ativação.",
        "Alleen als het voertuig beide VIS/VVC-uitgangen heeft. Motor uit, handrem, neutraal of P. Controleer installatie en kanalen, blijf uit de buurt van bewegende delen, geschikte belasting, onafhankelijke bescherming en uitschakeling. Luister naar de mogelijk zachte klik. Bevestig elke activering.",
        "実際に両方のVIS/VVC出力を備えた車両のみ。エンジン停止、駐車ブレーキ、ニュートラルまたはP。取り付けとチャンネル確認、可動部から離れ、適切な負荷、独立保護と遮断手段。小さな作動音に注意。各作動を確認。");
    QStringList summary;
    QMap<int,bool> valveAudible;
    const QString acousticLabel=QStringLiteral("DDBR5501 — ")+tb("5 cycles","5 cycles","5 Zyklen","5 cicli","5 ciclos","5 ciclos","5 cycli","5サイクル");
    const QString card=acoustic?QStringLiteral("DDBR5501"):purge?QStringLiteral("DDBR5502"):QStringLiteral("DDBR5904");
    for(int valve=1;valve<=(acoustic?5:purge?1:2);++valve){
        const quint8 id=purge?0xb1:valve==1?0xa7:0xa8;
        const QString label=acoustic?QStringLiteral("DDBR5501 — %1/5").arg(valve):purge?QStringLiteral("DDBR5502 — 50 %"):QStringLiteral("VIS/VVC %1").arg(valve);
        for(;;){
            if(!ready()){if(acoustic)workshopInformation(this,title,tbIncomplete());return;}
            if((!acoustic||valve==1)&&QMessageBox::question(this,title,label+QStringLiteral("\n\n")+precautions+
                (acoustic?QStringLiteral("\n\n")+tb("Écouter la vanne pendant les cinq activations successives. La carte indique environ cinq clics par demi-seconde et dix secondes au total ; la durée réelle du programme dépend des échanges.","Listen during five successive activations. The card specifies about five clicks per half-second and ten seconds overall; actual software duration depends on exchanges.","Bei fünf aufeinanderfolgenden Aktivierungen zuhören. Die Karte nennt etwa fünf Klicks pro halber Sekunde und zehn Sekunden insgesamt; die tatsächliche Dauer hängt vom Datenaustausch ab.","Ascoltare durante cinque attivazioni successive. La scheda indica circa cinque clic ogni mezzo secondo e dieci secondi totali; la durata reale dipende dagli scambi.","Escuchar durante cinco activaciones sucesivas. La tarjeta indica unos cinco clics por medio segundo y diez segundos en total; la duración real depende de los intercambios.","Ouvir durante cinco ativações sucessivas. A ficha indica cerca de cinco cliques por meio segundo e dez segundos no total; a duração real depende das trocas.","Luister tijdens vijf opeenvolgende activeringen. De kaart vermeldt circa vijf klikken per halve seconde en tien seconden totaal; de werkelijke duur hangt af van de uitwisseling.","5回の連続作動中に音を確認。カードは約0.5秒に5回の作動音、全体約10秒を示します。実際の時間は通信に依存します。"):QString()),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(!ready()){if(acoustic)workshopInformation(this,title,tbIncomplete());return;}
            QDialog pending(this);pending.setWindowTitle(title);
            QVBoxLayout layout(&pending);
            QLabel message(label+QStringLiteral(" — ")+tb("Commande en cours…","Request in progress…","Anfrage läuft…","Richiesta in corso…","Solicitud en curso…","Pedido em curso…","Aanvraag bezig…","要求処理中…"),&pending);layout.addWidget(&message);
            QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
            quint64 token=0;QVariantMap report;bool received=false;bool cancelRequested=false;
            connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int output,QVariantMap result){
                if(!token||t!=token||output!=id)return;
                received=true;report=result;pending.accept();
            },Qt::QueuedConnection);
            connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){
                cancelRequested=true;
                if(token)worker->cancel2JDiscreteTest(token);
                buttons.setEnabled(false);
            });
            token=purge?worker->request2JPurgeTest(5000,true):worker->request2JDiscreteTest(id,true,true);
            if(!token){workshopInformation(this,title,tbIncomplete());return;}
            QTimer deadline;deadline.setSingleShot(true);
            connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
            deadline.start(20000);pending.exec();deadline.stop();
            if(!received){
                worker->cancel2JDiscreteTest(token);
                workshopWarning(this,title,tb("Retour normal non confirmé : vérifier et sécuriser la sortie.","Normal return unconfirmed: verify and secure output.","Normalbetrieb unbestätigt: Ausgang prüfen und sichern.","Ritorno normale non confermato: verificare e mettere in sicurezza l’uscita.","Retorno normal no confirmado: comprobar y asegurar salida.","Retorno normal não confirmado: verificar e proteger saída.","Normale regeling onbevestigd: uitgang controleren en beveiligen.","通常復帰未確認：出力を点検し安全を確保してください。"));
                return;
            }
            if(EcuCommunicationLog::currentPath()!=origin){workshopInformation(this,title,tbIncomplete());return;}
            if(cancelRequested)report.insert(QStringLiteral("interrupted"),true);
            EcuCommunicationLog::note(QStringLiteral("TestBook ")+card+(acoustic?QStringLiteral(" cycle=%1 duty_requested=50% ").arg(valve):purge?QStringLiteral(" duty_requested=50% "):QStringLiteral(" valve=%1 ").arg(valve))+
                QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
            if(cancelRequested||report.value("interrupted").toBool()||report.value("recovery_required").toBool()||
               !report.value("start").toMap().value("acknowledged").toBool()||!report.value("release_accepted").toBool()){
                workshopWarning(this,title,tbIncomplete());return;
            }
            const auto release=report.value("release").toMap();
            if(release.value("observed_state",-1).toInt()!=int(Mems2JProtocol::DiscreteOutputState::Normal)){
                if(QMessageBox::question(this,title,tb(
                    "Retour normal accepté, non confirmé par relecture. Vérifier physiquement que la sortie est libérée avant de poursuivre.",
                    "Normal return accepted, not confirmed by readback. Physically verify release before continuing.",
                    "Normalbetrieb angenommen, nicht durch Rücklesen bestätigt. Freigabe vor Fortsetzung physisch prüfen.",
                    "Ritorno normale accettato, non confermato dalla rilettura. Verificare fisicamente prima di proseguire.",
                    "Retorno normal aceptado, no confirmado por lectura. Verificar físicamente la liberación antes de seguir.",
                    "Retorno normal aceite, não confirmado por releitura. Verificar fisicamente a libertação antes de continuar.",
                    "Normale regeling aanvaard, niet bevestigd door uitlezing. Controleer fysiek de vrijgave vóór doorgaan.",
                    "通常復帰は受理済み、再読取未確認。続行前に実際の解除を確認してください。"),
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            }
            if(acoustic){
                if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
                if(valve<5)break;
            }
            if(purge&&!acoustic){
                if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
                workshopInformation(this,title,label+QStringLiteral("\n")+tb(
                    "Commande 50 % acceptée. Retour normal contrôlé ; effet physique et rapport cyclique réel non mesurés.",
                    "50% request accepted. Normal return checked; physical effect and actual duty cycle not measured.",
                    "50-%-Anforderung angenommen. Normalbetrieb geprüft; physische Wirkung und tatsächliches Tastverhältnis nicht gemessen.",
                    "Comando 50% accettato. Ritorno normale controllato; effetto fisico e duty cycle reale non misurati.",
                    "Solicitud 50% aceptada. Retorno normal comprobado; efecto físico y ciclo real no medidos.",
                    "Pedido 50% aceite. Retorno normal verificado; efeito físico e ciclo real não medidos.",
                    "50%-aanvraag aanvaard. Normale regeling gecontroleerd; fysiek effect en werkelijke dutycycle niet gemeten.",
                    "50%要求受理。通常復帰を確認。物理的作動と実デューティ比は未測定。"));
                return;
            }
            const QString resultLabel=acoustic?acousticLabel:label;
            if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
            const auto answer=QMessageBox::question(this,title,resultLabel+QStringLiteral(" — ")+(acoustic?tb(
                "As-tu entendu les clics pendant les cinq cycles ?","Did you hear the clicks during the five cycles?","Waren die Klicks während der fünf Zyklen hörbar?","Hai sentito i clic durante i cinque cicli?","¿Oíste los clics durante los cinco ciclos?","Ouviste os cliques durante os cinco ciclos?","Heb je de klikken tijdens de vijf cycli gehoord?","5サイクル中に作動音を確認しましたか？"):tb(
                "As-tu entendu le clic de la vanne ?","Did you hear the valve click?","War das Ventilklicken hörbar?","Hai sentito il clic della valvola?","¿Se oyó el clic de la válvula?","Ouviu o clique da válvula?","Heb je de klep horen klikken?","バルブの作動音を確認しましたか？")),
                QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::Cancel);
            if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
            const QString audible=answer==QMessageBox::Yes?QStringLiteral("yes"):answer==QMessageBox::No?QStringLiteral("no"):QStringLiteral("unknown");
            EcuCommunicationLog::note(acoustic?card+QStringLiteral(" cycles_completed=5 operator_audible=")+audible:
                (card+QStringLiteral(" valve=%1 operator_audible=%2")).arg(valve).arg(audible));
            if(answer==QMessageBox::Cancel)return;
            const auto outcome=answer==QMessageBox::Yes?
                tb("Clic confirmé par l’opérateur.","Click confirmed by operator.","Klicken vom Bediener bestätigt.","Clic confermato dall’operatore.","Clic confirmado por el operador.","Clique confirmado pelo operador.","Klik door gebruiker bevestigd.","操作者が作動音を確認。"):
                tb("Clic non confirmé : contrôler le circuit et la vanne.","Click not confirmed: check circuit and valve.","Klicken nicht bestätigt: Schaltung und Ventil prüfen.","Clic non confermato: verificare circuito e valvola.","Clic no confirmado: comprobar circuito y válvula.","Clique não confirmado: verificar circuito e válvula.","Klik niet bevestigd: controleer circuit en klep.","作動音未確認：回路とバルブを点検。");
            const QString repeatPrompt=acoustic?tb("Répéter les cinq cycles ?","Repeat all five cycles?","Alle fünf Zyklen wiederholen?","Ripetere tutti e cinque i cicli?","¿Repetir los cinco ciclos?","Repetir os cinco ciclos?","Alle vijf cycli herhalen?","5サイクルすべてを再実行しますか？"):
                tb("Répéter cette voie ?","Repeat this channel?","Diesen Kanal wiederholen?","Ripetere questo canale?","¿Repetir este canal?","Repetir este canal?","Dit kanaal herhalen?","このチャンネルを再試験しますか？");
            if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
            const auto repeat=QMessageBox::question(this,title,resultLabel+QStringLiteral(" — ")+outcome+QStringLiteral("\n\n")+repeatPrompt,
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No);
            if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
            if(repeat==QMessageBox::Yes){if(acoustic){valve=0;break;}continue;}
            summary<<resultLabel+QStringLiteral(" — ")+outcome;
            valveAudible.insert(valve,answer==QMessageBox::Yes);
            if(acoustic&&answer==QMessageBox::No){
                workshopVerdict(QStringLiteral("2J"),16,WorkshopState::Fault,summary.join(QLatin1Char('\n')));
                if(QMessageBox::question(this,title,tb("Ouvrir les contrôles électriques manuels LASTPOST ?","Open manual LASTPOST electrical checks?","Manuelle LASTPOST-Elektrikprüfungen öffnen?","Aprire i controlli elettrici manuali LASTPOST?","¿Abrir las comprobaciones eléctricas manuales LASTPOST?","Abrir os controlos elétricos manuais LASTPOST?","Handmatige elektrische LASTPOST-controles openen?","LASTPOST手動電気点検を開きますか？"),
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes){
                    if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
                    testBookLastPost(this,title,origin,card);
                    return;
                }
            }
            break;
        }
    }
    bool silent=false,allAudible=valveAudible.size()==(acoustic?1:2);
    for(auto it=valveAudible.cbegin();it!=valveAudible.cend();++it){silent=silent||!it.value();allAudible=allAudible&&it.value();}
    workshopVerdict(QStringLiteral("2J"),acoustic?16:11,silent?WorkshopState::Fault:allAudible?WorkshopState::Conform:WorkshopState::Incomplete,summary.join(QLatin1Char('\n')));
    workshopInformation(this,title,summary.join(QLatin1Char('\n')));
}

// Read-only adaptation of DDBR4702/5702. No security change.
void DiagnosticPanel::runTestBookSwitch(bool ignition,const QString &title,bool timedIgnitionCycle)
{
    using namespace TestBook2JSensors;
    auto *worker=m_testBookWorker;
    const QString origin=EcuCommunicationLog::currentPath();
    bool interrupted=false;
    QObject receiptGuard;
    const auto ready=[&](){return !interrupted&&worker&&worker==m_testBookWorker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
        worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
        m_structuredEcuName==QStringLiteral("MEMS 2J")&&EcuCommunicationLog::currentPath()==origin;};
    if(!ready()||!diagnosticFresh())return;
    if(!ignition){
        // DDBR5702 applies only to vehicles actually fitted with A/C.
        const QStringList equipment{
            tb("Climatisation présente","A/C fitted","Klimaanlage vorhanden","Climatizzatore presente","Aire acondicionado instalado","Ar condicionado instalado","Airco aanwezig","エアコン装備"),
            tb("Climatisation absente","A/C not fitted","Keine Klimaanlage","Climatizzatore assente","Sin aire acondicionado","Sem ar condicionado","Geen airco","エアコン非装備"),
            tb("Inconnu","Unknown","Unbekannt","Sconosciuto","Desconocido","Desconhecido","Onbekend","不明")};
        bool confirmed=false;
        const auto fitted=WorkshopInputDialog::getItem(this,title,
            tb("Équipement réel du véhicule","Actual vehicle equipment","Tatsächliche Fahrzeugausstattung","Equipaggiamento effettivo","Equipamiento real del vehículo","Equipamento real do veículo","Werkelijke voertuiguitrusting","実車の装備"),
            equipment,2,false,&confirmed);
        if(!confirmed||!ready()||!diagnosticFresh())return;
        if(fitted!=equipment.at(0)){
            const auto note=tb("Climatisation absente ou équipement inconnu : contrôle non applicable ou non concluant.","A/C not fitted or equipment unknown: test not applicable or inconclusive.","Keine Klimaanlage oder Ausstattung unbekannt: Prüfung nicht anwendbar oder nicht schlüssig.","Climatizzatore assente o equipaggiamento ignoto: prova non applicabile o inconcludente.","Sin aire acondicionado o equipamiento desconocido: prueba no aplicable o no concluyente.","Sem ar condicionado ou equipamento desconhecido: teste não aplicável ou inconclusivo.","Geen airco of uitrusting onbekend: test niet van toepassing of onbeslist.","エアコン非装備または不明：対象外または判定不能。");
            workshopVerdict(QStringLiteral("2J"),13,WorkshopState::Incomplete,note);
            workshopInformation(this,title,note);
            return;
        }
    }
    if(ignition){Reading speed;if(!reading(worker->mems2jValues(),QStringLiteral("rpm"),QDateTime::currentMSecsSinceEpoch(),speed)||speed.value!=0){workshopInformation(this,title,tbIncomplete());return;}}
    const auto interrupt=[&](){interrupted=true;};
    connect(worker,&MEMSInterface::readError,&receiptGuard,interrupt,Qt::QueuedConnection);
    connect(worker,&MEMSInterface::disconnected,&receiptGuard,interrupt,Qt::QueuedConnection);
    const QString key=ignition?QStringLiteral("ignition_on"):QStringLiteral("ac_requested");
    const QString first=timedIgnitionCycle?
        tb("Véhicule immobilisé, moteur arrêté. Couper le contact, confirmer immédiatement et le laisser coupé jusqu’à la consigne de remise du contact.","Vehicle stationary, engine stopped. Turn ignition off, confirm immediately and leave it off until instructed to switch on.","Fahrzeug steht, Motor aus. Zündung ausschalten, sofort bestätigen und bis zur Aufforderung ausgeschaltet lassen.","Veicolo fermo, motore spento. Spegnere il quadro, confermare subito e lasciarlo spento fino alla richiesta di riaccensione.","Vehículo inmóvil, motor parado. Quitar el contacto, confirmar de inmediato y mantenerlo quitado hasta la indicación de volver a ponerlo.","Veículo parado, motor parado. Desligar a ignição, confirmar imediatamente e manter desligada até à instrução de ligar.","Voertuig stil, motor uit. Contact uitzetten, onmiddellijk bevestigen en uit laten tot de instructie om in te schakelen.","車両停止、エンジン停止。イグニッションOFFにして直ちに確認し、ONの指示までOFFを維持。"):
        ignition?tb("Véhicule immobilisé, moteur arrêté. Couper le contact puis confirmer dans les 5 secondes.","Vehicle stationary, engine stopped. Turn ignition off and confirm within 5 seconds.","Fahrzeug steht, Motor aus. Zündung ausschalten und innerhalb von 5 Sekunden bestätigen.","Veicolo fermo, motore spento. Spegnere il quadro e confermare entro 5 secondi.","Vehículo inmóvil, motor parado. Quitar el contacto y confirmar en 5 segundos.","Veículo parado, motor parado. Desligar a ignição e confirmar em 5 segundos.","Voertuig stil, motor uit. Contact uitzetten en binnen 5 seconden bevestigen.","車両停止、エンジン停止。イグニッションOFF後5秒以内に確認。"):
        tb("Véhicule immobilisé. Si la climatisation est présente, l'allumer, soufflerie sur 1. Rover 800 KV6 : température sur LO. Confirmer.","Vehicle stationary. If A/C is fitted, switch it on, blower at 1. Rover 800 KV6: temperature at LO. Confirm.","Fahrzeug steht. Falls Klimaanlage vorhanden, einschalten, Gebläse auf 1. Rover 800 KV6: Temperatur auf LO. Bestätigen.","Veicolo fermo. Se presente, accendere il climatizzatore, ventola su 1. Rover 800 KV6: temperatura LO. Confermare.","Vehículo inmóvil. Si tiene aire acondicionado, encenderlo, ventilador en 1. Rover 800 KV6: temperatura LO. Confirmar.","Veículo parado. Se equipado, ligar ar condicionado, ventilador em 1. Rover 800 KV6: temperatura LO. Confirmar.","Voertuig stil. Indien aanwezig, airco aan, aanjager op 1. Rover 800 KV6: temperatuur LO. Bevestig.","車両停止。装備車はエアコンON、送風1。Rover 800 KV6は温度LO。確認。");
    const QString second=ignition?
        tb("Remettre le contact en position II sans démarrer, puis confirmer.","Turn ignition to position II without starting, then confirm.","Zündung auf Stellung II, nicht starten, dann bestätigen.","Portare il quadro in posizione II senza avviare, poi confermare.","Poner contacto en posición II sin arrancar y confirmar.","Ligar ignição na posição II sem arrancar e confirmar.","Contact in stand II zonder starten, bevestig.","始動せずイグニッションIIにして確認。"):
        tb("Couper la climatisation et la soufflerie, puis confirmer.","Switch A/C and blower off, then confirm.","Klimaanlage und Gebläse ausschalten und bestätigen.","Spegnere climatizzatore e ventola, poi confermare.","Apagar aire acondicionado y ventilador y confirmar.","Desligar ar condicionado e ventilador e confirmar.","Airco en aanjager uitzetten en bevestigen.","エアコンと送風をOFFにして確認。");
    const int prior=worker->acquisitionNeeds2J();
    worker->set2JAcquisitionScope(Mems2JAcquisition::WorkshopSwitch,false);
    Series phases[2];bool completed[2]={false,false};
    const auto collect=[&](int phase,const QString &instruction,int duration){
        if(!ready()||QMessageBox::question(this,title,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return false;
        auto &series=phases[phase];
        series.begin(MemsStructuredSample::fieldReceiptSequence(worker->mems2jValues(),key));
        const auto start=QDateTime::currentMSecsSinceEpoch();
        QElapsedTimer elapsed;elapsed.start();
        QDialog pending(this);pending.setWindowTitle(title);
        QVBoxLayout layout(&pending);
        QLabel label(instruction,&pending);label.setWordWrap(true);layout.addWidget(&label);
        QLabel live(QStringLiteral("--"),&pending);layout.addWidget(&live);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        // Consume immutable worker receipts; the timer is only for the dialog.
        connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&pending,
            [&](const QVariantMap &values,const QString &family,const QStringList &){
                if(!ready()||family!=QStringLiteral("MEMS2J"))return;
                const auto receivedAt=values.value(QStringLiteral("_cycle_received_at")).toLongLong();
                Reading readingNow;
                if(receivedAt<=0||!switchReading(values,ignition,receivedAt,readingNow)||
                   readingNow.at>receivedAt||!switchWindowContains(readingNow,start,ignition?duration:3000))return;
                series.add(readingNow);
            },Qt::QueuedConnection);
        QTimer timer;timer.setInterval(40);
        connect(&timer,&QTimer::timeout,&pending,[&](){
            if(!ready()){pending.reject();return;}
            if(series.count)live.setText(QStringLiteral("61/0F | n=%1 | min=%2 | max=%3").arg(series.count).arg(series.minimum).arg(series.maximum));
            if(series.interrupted){pending.reject();return;}
            if(!ignition&&series.count){pending.accept();return;}
            if(ignition&&elapsed.elapsed()>=duration+100){
                if(switchWindowComplete(series,start,duration))pending.accept();else pending.reject();
                return;
            }
            if(!ignition&&elapsed.elapsed()>=3000)pending.reject();
        });
        timer.start();const int outcome=pending.exec();timer.stop();
        return outcome==QDialog::Accepted&&ready();
    };
    QVariantMap restartReport;
    const auto restartAndCollect=[&](){
        if(!ready())return false;
        QDialog pending(this);pending.setWindowTitle(title);
        QVBoxLayout layout(&pending);
        QLabel label(timedIgnitionCycle?first:QStringLiteral("--"),&pending);label.setWordWrap(true);layout.addWidget(&label);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
        auto *confirm=buttons.button(QDialogButtonBox::Ok);confirm->setEnabled(false);
        quint64 token=0;bool received=false;
        connect(worker,&MEMSInterface::workshopSwitch2JLinkClosed,&pending,[&](quint64 t){
            if(t==token&&!interrupted&&EcuCommunicationLog::currentPath()==origin){label.setText(second);confirm->setEnabled(true);}
        },Qt::QueuedConnection);
        connect(&buttons,&QDialogButtonBox::accepted,&pending,[&](){
            confirm->setEnabled(false);
            label.setText(tb("Lecture en cours…","Reading…","Lesen…","Lettura…","Lectura…","Leitura…","Uitlezen…","読取中…"));
            worker->confirm2JWorkshopSwitchRestart(token);
        });
        connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
        connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int id,QVariantMap result){
            if(t!=token||id!=Mems2JProtocol::switchWorkshopRestartId())return;
            received=true;restartReport=result;pending.accept();
        },Qt::QueuedConnection);
        token=worker->request2JWorkshopSwitchRestart(timedIgnitionCycle);
        if(!token)return false;
        QTimer deadline;deadline.setSingleShot(true);
        connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
        deadline.start(timedIgnitionCycle?75000:60000);const int outcome=pending.exec();deadline.stop();
        if(!received)worker->cancel2JDiscreteTest(token);
        return received&&outcome==QDialog::Accepted&&ready()&&switchRestartSeries(restartReport,phases[1],timedIgnitionCycle);
    };
    completed[0]=collect(0,first,1000);
    if(completed[0]&&(!timedIgnitionCycle||switchVerdict(phases[0],false,2)==Verdict::Within))
        completed[1]=ignition?restartAndCollect():collect(1,second,3000);
    else workshopInformation(this,title,second);
    if(ignition&&EcuCommunicationLog::currentPath()==origin)
        EcuCommunicationLog::note((timedIgnitionCycle?QStringLiteral("DDBR3908 link restart "):QStringLiteral("DDBR4702 link restart "))+QString::fromUtf8(QJsonDocument::fromVariant(restartReport).toJson(QJsonDocument::Compact)));
    if(worker->acquisitionNeeds2J()==Mems2JAcquisition::WorkshopSwitch)worker->set2JAcquisitionScope(prior,false);
    const auto a=completed[0]&&!interrupted?switchVerdict(phases[0],!ignition,ignition?2:1):Verdict::Incomplete;
    const auto b=completed[1]&&!interrupted?switchVerdict(phases[1],ignition,ignition?2:1):Verdict::Incomplete;
    const bool complete=a!=Verdict::Incomplete&&b!=Verdict::Incomplete;
    const bool passed=a==Verdict::Within&&b==Verdict::Within;
    const QString result=!complete?tbIncomplete():passed?
        tb("Les deux états demandés sont reçus correctement.","Both requested states received correctly.","Beide angeforderten Zustände korrekt empfangen.","Entrambi gli stati richiesti ricevuti correttamente.","Los dos estados solicitados se reciben correctamente.","Ambos os estados pedidos recebidos corretamente.","Beide gevraagde toestanden correct ontvangen.","要求した両状態を正常受信。"):
        tb("État incorrect ou intermittent : contrôler le commutateur, le câblage et l’entrée ECM.","Incorrect or intermittent state: check switch, wiring and ECM input.","Falscher oder sporadischer Zustand: Schalter, Verkabelung und ECM-Eingang prüfen.","Stato errato o intermittente: controllare interruttore, cablaggio e ingresso ECM.","Estado incorrecto o intermitente: comprobar interruptor, cableado y entrada ECM.","Estado incorreto ou intermitente: verificar interruptor, cablagem e entrada ECM.","Onjuiste of wisselende toestand: controleer schakelaar, bedrading en ECM-ingang.","状態異常または断続：スイッチ、配線、ECM入力を点検。");
    const QString details=QStringLiteral("\n%1 | n=%2 | min=%3 | max=%4\n%5 | n=%6 | min=%7 | max=%8")
        .arg(ignition?QStringLiteral("OFF"):QStringLiteral("ON")).arg(phases[0].count)
        .arg(phases[0].count?QString::number(phases[0].minimum):QStringLiteral("--")).arg(phases[0].count?QString::number(phases[0].maximum):QStringLiteral("--"))
        .arg(ignition?QStringLiteral("ON"):QStringLiteral("OFF")).arg(phases[1].count)
        .arg(phases[1].count?QString::number(phases[1].minimum):QStringLiteral("--")).arg(phases[1].count?QString::number(phases[1].maximum):QStringLiteral("--"));
    if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(QStringLiteral("%1 phase1=%2 phase2=%3 ").arg(timedIgnitionCycle?QStringLiteral("DDBR3908"):ignition?QStringLiteral("DDBR4702"):QStringLiteral("DDBR5702")).arg(int(a)).arg(int(b))+details);
    workshopVerdict(QStringLiteral("2J"),timedIgnitionCycle?26:ignition?12:13,
        !complete?WorkshopState::Incomplete:passed?WorkshopState::Conform:WorkshopState::Fault,result+details);
    workshopInformation(this,title,result+details);
}
// DDBR6901: external clamp measurement and existing one-second timed test.
// This is an indicative comparison, not TestBook's original 2 s acquisition.
void DiagnosticPanel::runTestBookCurrent(const QString &title,int fixedOutput,int inheritedProfile)
{
    using namespace TestBook2JSensors;
    auto *worker=m_testBookWorker;
    const QString origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
        worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&
        EcuCommunicationLog::currentPath()==origin;};
    if(!ready()||!diagnosticFresh())return;
    const QStringList profiles{QStringLiteral("Mini"),QStringLiteral("PR3"),QStringLiteral("R17KV6"),
        tb("Autre / inconnu","Other / unknown","Andere / unbekannt","Altro / sconosciuto","Otro / desconocido","Outro / desconhecido","Anders / onbekend","その他 / 不明")};
    const QStringList labels{
        tb("Pompe à carburant","Fuel pump","Kraftstoffpumpe","Pompa carburante","Bomba de combustible","Bomba de combustível","Brandstofpomp","燃料ポンプ"),
        tb("Embrayage climatisation","A/C clutch","Klimakupplung","Frizione climatizzatore","Embrague del aire acondicionado","Embraiagem do ar condicionado","Aircokoppeling","エアコンクラッチ"),
        tb("Ventilateur 1","Fan 1","Lüfter 1","Ventola 1","Ventilador 1","Ventilador 1","Ventilator 1","ファン1"),
        tb("Ventilateur 2","Fan 2","Lüfter 2","Ventola 2","Ventilador 2","Ventilador 2","Ventilator 2","ファン2"),
        tb("Chauffage lambda","Oxygen sensor heater","Lambdasondenheizung","Riscaldatore lambda","Calefactor lambda","Aquecedor lambda","Lambdaverwarming","O2ヒーター"),
        tb("Ventilateur compartiment moteur","Engine bay fan","Motorraumlüfter","Ventola vano motore","Ventilador compartimento motor","Ventilador compartimento motor","Motorruimteventilator","エンジン室ファン"),
        tb("Relais de désactivation du régulateur","Cruise-disable relay","Tempomatsperrrelais","Relè disattivazione cruise control","Relé de desactivación del control de crucero","Relé de desativação do controlo de cruzeiro","Cruise-uitschakelrelais","クルーズ解除リレー")};
    const quint8 ids[]={0xa1,0xa3,0xa4,0xa5,0xa6,0xa9,0xaa};
    // The second fan in DDBR5601 belongs to the same vehicle as the first.
    if(inheritedProfile<-1||inheritedProfile>=profiles.size()||(inheritedProfile>=0&&fixedOutput!=3))return;
    bool ok=inheritedProfile>=0;
    const QString profile=inheritedProfile>=0?profiles.at(inheritedProfile):WorkshopInputDialog::getItem(this,title,tb("Véhicule réel","Actual vehicle","Tatsächliches Fahrzeug","Veicolo effettivo","Vehículo real","Veículo real","Werkelijk voertuig","実車"),profiles,0,false,&ok);
    if(!ok||!ready())return;
    if(fixedOutput<-1||fixedOutput>=labels.size())return;
    const QString fitted=tb("Sortie réellement présente","Output actually fitted","Tatsächlich vorhandener Ausgang","Uscita realmente presente","Salida realmente instalada","Saída realmente presente","Werkelijk aanwezige uitgang","実装出力");
    const QString output=fixedOutput<0?WorkshopInputDialog::getItem(this,title,fitted,labels.mid(0,6),0,false,&ok):labels.at(fixedOutput);
    const int index=labels.indexOf(output);
    if(!ok||index<0||!ready())return;
    if(fixedOutput>=0&&(QMessageBox::question(this,title,fitted+QStringLiteral(" : ")+output,
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready()))return;
    const QString source=fixedOutput==6?QStringLiteral("DDBR5604 "):fixedOutput==0?QStringLiteral("DDBR5401 "):fixedOutput==4?QStringLiteral("DDBR5402 "):fixedOutput==1?QStringLiteral("DDBR5602 "):(fixedOutput==2||fixedOutput==3)?QStringLiteral("DDBR5601 "):QString();
    const quint8 id=ids[index];
    if(id==0xaa&&(QMessageBox::question(this,title,tb(
        "Confirmer le banc isolé et protégé, le relais identifié, la coupure électrique indépendante et l’absence de liaison à un système de régulation de vitesse en service.",
        "Confirm isolated protected bench, identified relay, independent electrical cut-off and no connection to an operational cruise-control system.",
        "Isolierten, geschützten Prüfstand, identifiziertes Relais, unabhängige Abschaltung und keine Verbindung zu einem betriebsbereiten Tempomat bestätigen.",
        "Confermare banco isolato e protetto, relè identificato, interruzione indipendente e nessun collegamento a un cruise control in servizio.",
        "Confirmar banco aislado y protegido, relé identificado, corte independiente y sin conexión a un sistema de control de crucero operativo.",
        "Confirmar bancada isolada e protegida, relé identificado, corte independente e sem ligação a um controlo de cruzeiro operacional.",
        "Bevestig geïsoleerde, beveiligde proefbank, geïdentificeerd relais, onafhankelijke uitschakeling en geen verbinding met een werkend cruisesysteem.",
        "保護された独立試験台、特定したリレー、独立遮断、作動可能なクルーズ制御装置との非接続を確認。"),
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready()))return;
    const QString precaution=tb(
        "Moteur arrêté, véhicule immobilisé, frein serré, point mort ou P. Montage et voie vérifiés, charge adaptée, pièces mobiles dégagées, circuit carburant étanche, aucune source d'ignition, protection et coupure électrique indépendantes. Pince CC externe 500 A orientée, mise à zéro, sur un seul conducteur. Ne pas modifier le câblage sous tension. Préparer l'enregistrement durant l'impulsion d'environ une seconde.",
        "Engine stopped, vehicle stationary, parking brake, neutral or P. Verify installation and channel, suitable load, clear of moving parts, fuel circuit leak-free, no ignition sources, independent protection and electrical isolation. External 500 A DC clamp oriented and zeroed on one conductor. Do not alter live wiring. Prepare recording during the approximately one-second pulse.",
        "Motor aus, Fahrzeug steht, Feststellbremse, Leerlauf oder P. Aufbau und Kanal prüfen, geeignete Last, bewegliche Teile frei, Kraftstoffsystem dicht, keine Zündquellen, unabhängiger Schutz und Abschaltung. Externe 500-A-DC-Zange ausrichten, nullen, an einem Leiter. Keine Arbeiten an spannungsführender Verkabelung. Messung während des etwa einsekündigen Impulses vorbereiten.",
        "Motore spento, veicolo fermo, freno, folle o P. Verificare impianto e canale, carico adatto, parti mobili libere, circuito carburante a tenuta, nessuna fonte di accensione, protezione e isolamento indipendenti. Pinza CC esterna 500 A orientata e azzerata su un conduttore. Non modificare cavi sotto tensione. Preparare registrazione durante l'impulso di circa un secondo.",
        "Motor parado, vehículo inmóvil, freno, punto muerto o P. Verificar instalación y canal, carga adecuada, piezas móviles libres, circuito de combustible estanco, sin fuentes de ignición, protección y corte independientes. Pinza CC externa 500 A orientada y puesta a cero en un conductor. No modificar cableado energizado. Preparar registro durante el impulso de aproximadamente un segundo.",
        "Motor parado, veículo parado, travão, ponto morto ou P. Verificar montagem e canal, carga adequada, partes móveis livres, circuito de combustível estanque, sem fontes de ignição, proteção e corte independentes. Pinça CC externa 500 A orientada e a zero num condutor. Não alterar cablagem sob tensão. Preparar registo durante impulso de cerca de um segundo.",
        "Motor uit, voertuig stil, handrem, neutraal of P. Montage en kanaal controleren, geschikte belasting, vrij van bewegende delen, brandstofcircuit lekvrij, geen ontstekingsbronnen, onafhankelijke bescherming en uitschakeling. Externe 500 A DC-stroomtang gericht en genuld om één geleider. Geen bedrading onder spanning wijzigen. Registratie voorbereiden tijdens de puls van circa één seconde.",
        "エンジン停止、車両停止、駐車ブレーキ、NまたはP。取付と出力確認、適切な負荷、可動部から離れ、燃料漏れと着火源なし、独立保護と遮断。外部500A DCクランプをゼロ調整し単一導線に正しい向きで装着。通電中の配線変更禁止。約1秒のパルス中の記録を準備。");
    const QString relayInstruction=fixedOutput==0?QStringLiteral("\n\n")+tb(
        "Repérer le relais de pompe sans toucher au câblage sous tension. Écouter son clic pendant la commande.",
        "Locate the pump relay without touching live wiring. Listen for its click during activation.",
        "Pumpenrelais lokalisieren, ohne spannungsführende Leitungen zu berühren. Beim Ansteuern auf das Klicken achten.",
        "Individuare il relè pompa senza toccare cablaggi sotto tensione. Ascoltare il clic durante il comando.",
        "Localizar el relé de la bomba sin tocar cables energizados. Escuchar el clic durante la activación.",
        "Localizar o relé da bomba sem tocar cablagem sob tensão. Ouvir o clique durante a ativação.",
        "Lokaliseer het pomprelais zonder bedrading onder spanning aan te raken. Luister tijdens aansturing naar de klik.",
        "通電配線に触れずポンプリレーを確認。作動中のクリック音を聞く。"):QString();
    if(QMessageBox::question(this,title,precaution+relayInstruction,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
    const double baseline=WorkshopInputDialog::getDouble(this,title,tb("Courant avant activation (A)","Current before activation (A)","Strom vor Aktivierung (A)","Corrente prima dell'attivazione (A)","Corriente antes de activación (A)","Corrente antes da ativação (A)","Stroom vóór activering (A)","作動前電流 (A)"),0,0,500,3,&ok);
    if(!ok||!ready()||!diagnosticFresh())return;
    QDialog pending(this);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel label(output+QStringLiteral(" — ")+tb("Enregistrer le courant pendant l’impulsion.","Record current during the pulse.","Strom während des Impulses aufzeichnen.","Registrare la corrente durante l'impulso.","Registrar la corriente durante el impulso.","Registar corrente durante o impulso.","Registreer stroom tijdens de puls.","パルス中の電流を記録。"),&pending);label.setWordWrap(true);layout.addWidget(&label);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    quint64 token=0;QVariantMap report;bool received=false;bool cancelRequested=false;
    connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int idReceived,QVariantMap result){
        if(!token||t!=token||idReceived!=id)return;
        received=true;report=result;pending.accept();
    },Qt::QueuedConnection);
    connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){
        cancelRequested=true;
        if(token)worker->cancel2JDiscreteTest(token);
        buttons.setEnabled(false);
    });
    token=worker->request2JDiscreteTest(id,true,true);
    if(!token){workshopInformation(this,title,tbIncomplete());return;}
    QTimer deadline;deadline.setSingleShot(true);
    connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(20000);pending.exec();deadline.stop();
    if(!received){
        cancelRequested=true;
        worker->cancel2JDiscreteTest(token);
    }
    if(cancelRequested)report.insert(QStringLiteral("interrupted"),true);
    const bool released=received&&report.value("release_accepted").toBool()&&!report.value("recovery_required").toBool();
    const bool acknowledged=received&&!cancelRequested&&report.value("start").toMap().value("acknowledged").toBool()&&!report.value("interrupted").toBool();
    if(EcuCommunicationLog::currentPath()==origin)EcuCommunicationLog::note(source+QStringLiteral("DDBR6901 output=%1 ").arg(int(id))+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
    if(!released||!acknowledged||!ready()){
        workshopWarning(this,title,tbIncomplete()+QStringLiteral("\n")+tb("Vérifier et sécuriser physiquement la sortie.","Physically verify and secure output.","Ausgang physisch prüfen und sichern.","Verificare fisicamente e mettere in sicurezza l'uscita.","Verificar físicamente y asegurar la salida.","Verificar fisicamente e proteger a saída.","Controleer en beveilig de uitgang fysiek.","出力を実際に確認し安全を確保。"));return;
    }
    const auto release=report.value("release").toMap();
    if(release.value("observed_state",-1).toInt()!=int(Mems2JProtocol::DiscreteOutputState::Normal)&&
        QMessageBox::question(this,title,tb("Vérifier physiquement que la sortie est revenue à l'état normal. Retour confirmé ?","Physically verify output returned to normal. Confirmed?","Normale Ausgangsstellung physisch prüfen. Bestätigt?","Verificare fisicamente il ritorno normale. Confermato?","Verificar físicamente el retorno normal. ¿Confirmado?","Verificar fisicamente o retorno normal. Confirmado?","Controleer fysiek normale uitgangstoestand. Bevestigd?","通常状態への復帰を実際に確認しましたか？"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
    if(!ready()||!diagnosticFresh()){workshopInformation(this,title,tbIncomplete());return;}
    const double active=WorkshopInputDialog::getDouble(this,title,tb("Courant stable réellement enregistré pendant l’activation (A). Annuler si non mesuré.","Stable current actually recorded during activation (A). Cancel if not measured.","Tatsächlich aufgezeichneter stabiler Strom während Aktivierung (A). Abbrechen, falls nicht gemessen.","Corrente stabile realmente registrata durante l'attivazione (A). Annullare se non misurata.","Corriente estable realmente registrada durante activación (A). Cancelar si no se midió.","Corrente estável realmente registada durante ativação (A). Cancelar se não medida.","Werkelijk geregistreerde stabiele stroom tijdens activering (A). Annuleer indien niet gemeten.","作動中に実測した安定電流 (A)。未測定ならキャンセル。"),baseline,0,500,3,&ok);
    if(!ok)return;
    if(!ready()||!diagnosticFresh()){workshopInformation(this,title,tbIncomplete());return;}
    double low=0,high=0;const bool hasReference=currentReference(profiles.indexOf(profile),id,low,high);
    const auto verdict=hasReference?measuredCurrentVerdict(baseline,active,low,high):Verdict::Incomplete;
    const QString details=QStringLiteral("%1 | %2\nI0=%3 A | I1=%4 A | ΔI=%5 A").arg(profile,output).arg(baseline,0,'f',3).arg(active,0,'f',3).arg(active-baseline,0,'f',3)+
        (hasReference?QStringLiteral("\n%1–%2 A").arg(low).arg(high):QString());
    const QString result=verdict==Verdict::Within?
        tb("Variation dans la plage constructeur, comparaison indicative.","Change within manufacturer range, indicative comparison.","Änderung im Herstellerbereich, orientierender Vergleich.","Variazione nel campo costruttore, confronto indicativo.","Variación dentro del intervalo del fabricante, comparación orientativa.","Variação no intervalo do fabricante, comparação indicativa.","Verandering binnen fabrieksbereik, indicatieve vergelijking.","変化量はメーカー範囲内、参考比較。"):
        verdict==Verdict::Outside?
        tb("Variation hors plage : contrôler le circuit. Comparaison indicative.","Change outside range: check circuit. Indicative comparison.","Änderung außerhalb des Bereichs: Stromkreis prüfen. Orientierender Vergleich.","Variazione fuori campo: controllare circuito. Confronto indicativo.","Variación fuera de intervalo: comprobar circuito. Comparación orientativa.","Variação fora do intervalo: verificar circuito. Comparação indicativa.","Verandering buiten bereik: controleer circuit. Indicatieve vergelijking.","範囲外：回路を点検。参考比較。"):
        tb("Mesure consignée, référence ou conditions insuffisantes pour conclure.","Measurement recorded, reference or conditions insufficient to conclude.","Messung protokolliert, Referenz oder Bedingungen unzureichend.","Misura registrata, riferimento o condizioni insufficienti.","Medición registrada, referencia o condiciones insuficientes.","Medição registada, referência ou condições insuficientes.","Meting geregistreerd, referentie of voorwaarden onvoldoende.","測定を記録、基準または条件不足。");
    if(workshopCapture&&workshopCapture->group==QStringLiteral("2J")){
        const int index=workshopCapture->index;
        if(index==19&&(fixedOutput==2||fixedOutput==3)){
            // A second fan may be required: a partial successful comparison is not a full pass.
            if(fixedOutput==2)workshopCapture->primaryFan=verdict;
            const auto primary=workshopCapture->primaryFan;
            const auto aggregate=primary==Verdict::Outside||verdict==Verdict::Outside?WorkshopState::Fault:
                (fixedOutput==3&&primary==Verdict::Within&&verdict==Verdict::Within)?WorkshopState::Conform:WorkshopState::Incomplete;
            workshopVerdict(QStringLiteral("2J"),19,aggregate,result+QStringLiteral("\n")+details);
        }
        if((index==14&&fixedOutput<0)||(index==17&&fixedOutput==0)||(index==18&&fixedOutput==4)||
           (index==20&&fixedOutput==3)||(index==21&&fixedOutput==1)||(index==22&&fixedOutput==6))
            workshopComparison(QStringLiteral("2J"),index,verdict,result+QStringLiteral("\n")+details);
    }
    EcuCommunicationLog::note(source+QStringLiteral("DDBR6901 manual_clamp_1s output=%1 comparison=%2 ").arg(int(id)).arg(int(verdict))+details);
    workshopInformation(this,title,result+QStringLiteral("\n")+details);
    const QString unavailable=tb("Option constructeur actuellement non disponible (DDBR7999).","Manufacturer option currently unavailable (DDBR7999).","Herstelleroption derzeit nicht verfügbar (DDBR7999).","Opzione del costruttore attualmente non disponibile (DDBR7999).","Opción del fabricante no disponible actualmente (DDBR7999).","Opção do fabricante atualmente indisponível (DDBR7999).","Fabrikantoptie momenteel niet beschikbaar (DDBR7999).","メーカーのオプションは現在利用不可（DDBR7999）。");
    // DDBR5601 TESTAC / TESTAC1FAILED: continue only when A/C fan is fitted.
    // Host adaptation: a separate confirmed manual measurement, not a simultaneous output test.
    if(fixedOutput==2&&verdict!=Verdict::Incomplete&&ready()&&diagnosticFresh()){
        const auto ac=QMessageBox::question(this,title,tb(
            "Le véhicule possède-t-il réellement un ventilateur de climatisation distinct ? Oui : poursuivre son contrôle sur le même véhicule. Non : terminer. Annuler : équipement inconnu ou suite non souhaitée.",
            "Does the vehicle actually have a separate A/C fan? Yes: continue its test on the same vehicle. No: finish. Cancel: equipment unknown or continuation not wanted.",
            "Hat das Fahrzeug tatsächlich einen separaten Klimaanlagenlüfter? Ja: Prüfung am selben Fahrzeug fortsetzen. Nein: beenden. Abbrechen: Ausstattung unbekannt oder keine Fortsetzung.",
            "Il veicolo ha effettivamente una ventola separata del climatizzatore? Sì: proseguire sullo stesso veicolo. No: terminare. Annulla: dotazione ignota o non proseguire.",
            "¿Tiene el vehículo un ventilador de aire acondicionado independiente? Sí: continuar en el mismo vehículo. No: terminar. Cancelar: equipamiento desconocido o no continuar.",
            "O veículo tem um ventilador de ar condicionado separado? Sim: continuar no mesmo veículo. Não: terminar. Cancelar: equipamento desconhecido ou não continuar.",
            "Heeft het voertuig werkelijk een aparte aircoventilator? Ja: controle op hetzelfde voertuig vervolgen. Nee: beëindigen. Annuleren: uitrusting onbekend of niet verdergaan.",
            "独立したエアコンファンが実装されていますか？はい：同じ車両で点検を続行。いいえ：終了。キャンセル：装備不明または続行不要。"),
            QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::Cancel);
        if(!ready()||!diagnosticFresh())return;
        EcuCommunicationLog::note(QStringLiteral("DDBR5601 %1 operator_ac_fan=%2").arg(verdict==Verdict::Outside?QStringLiteral("TESTAC1FAILED"):QStringLiteral("TESTAC")).arg(ac==QMessageBox::Yes?QStringLiteral("fitted"):ac==QMessageBox::No?QStringLiteral("absent"):QStringLiteral("unknown_or_cancelled")));
        if(ac==QMessageBox::No)workshopComparison(QStringLiteral("2J"),19,verdict,result+QStringLiteral("\n")+details);
        if(ac==QMessageBox::Yes)runTestBookCurrent(labels.at(3)+QStringLiteral(" — DDBR5601"),3,profiles.indexOf(profile));
        return;
    }
    // DDBR7999 v1.5 is only the original "option unavailable" screen.
    if((fixedOutput==1||fixedOutput==4||fixedOutput==6)&&verdict==Verdict::Outside&&ready()&&diagnosticFresh()){
        EcuCommunicationLog::note(source+QStringLiteral("DDBR7999 original_option_unavailable"));
        workshopInformation(this,title,unavailable);
    }
    if(fixedOutput!=0||verdict!=Verdict::Outside||!ready()||!diagnosticFresh())return;
    const auto heard=QMessageBox::question(this,title,tb(
        "As-tu entendu le clic du relais de pompe pendant le test ?",
        "Did you hear the fuel pump relay click during the test?",
        "War das Klicken des Kraftstoffpumpenrelais während der Prüfung hörbar?",
        "Hai sentito il clic del relè pompa durante il test?",
        "¿Oíste el clic del relé de la bomba durante la prueba?",
        "Ouviste o clique do relé da bomba durante o teste?",
        "Heb je het brandstofpomprelais tijdens de test horen klikken?",
        "試験中に燃料ポンプリレーのクリック音を確認しましたか？"),
        QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::Cancel);
    if(!ready()||!diagnosticFresh()){workshopInformation(this,title,tbIncomplete());return;}
    const QString branch=heard==QMessageBox::Yes?QStringLiteral("CSPUMP"):heard==QMessageBox::No?QStringLiteral("CSRELAY"):QStringLiteral("unknown");
    EcuCommunicationLog::note(QStringLiteral("DDBR5401 operator_relay_observation=")+branch);
    if(heard==QMessageBox::Cancel)return;
    const QString guidance=heard==QMessageBox::Yes?tb(
        "Clic entendu : contrôler le circuit de puissance de la pompe, son alimentation et sa masse selon le schéma. Le clic ne prouve pas la fermeture des contacts.",
        "Click heard: check the pump power circuit, supply and ground using the wiring diagram. A click does not prove contact closure.",
        "Klicken hörbar: Pumpenlastkreis, Versorgung und Masse laut Schaltplan prüfen. Klicken beweist keinen Kontaktschluss.",
        "Clic udito: controllare circuito di potenza, alimentazione e massa della pompa secondo lo schema. Il clic non prova la chiusura dei contatti.",
        "Clic oído: comprobar circuito de potencia, alimentación y masa de la bomba según el esquema. El clic no demuestra el cierre de contactos.",
        "Clique ouvido: verificar circuito de potência, alimentação e massa da bomba segundo o esquema. O clique não prova fecho dos contactos.",
        "Klik gehoord: controleer vermogenscircuit, voeding en massa van de pomp volgens schema. Een klik bewijst geen gesloten contacten.",
        "クリック音あり：配線図に従いポンプ電力回路、電源、アースを点検。音だけでは接点閉鎖を証明できない。"):
        tb("Clic non entendu : contrôler le circuit de commande du relais. L’absence de bruit ne prouve pas que le relais est défectueux.",
        "No click heard: check the relay control circuit. No sound does not prove a defective relay.",
        "Kein Klicken hörbar: Relaissteuerkreis prüfen. Fehlendes Geräusch beweist keinen Relaisdefekt.",
        "Clic non udito: controllare circuito di comando del relè. L'assenza di rumore non prova un relè guasto.",
        "Clic no oído: comprobar circuito de mando del relé. La ausencia de ruido no demuestra un relé averiado.",
        "Clique não ouvido: verificar circuito de comando do relé. A ausência de ruído não prova avaria do relé.",
        "Geen klik gehoord: controleer relaisstuurcircuit. Geen geluid bewijst geen defect relais.",
        "クリック音なし：リレー制御回路を点検。無音だけではリレー故障を証明できない。");
    if(heard==QMessageBox::Yes){EcuCommunicationLog::note(QStringLiteral("DDBR5401 CSPUMP DDBR7999 original_option_unavailable"));workshopInformation(this,title,guidance+QStringLiteral("\n\n")+unavailable);return;}
    if(QMessageBox::question(this,title,guidance+QStringLiteral("\n\n")+tb(
        "Ouvrir les contrôles électriques manuels LASTPOST ?","Open manual LASTPOST electrical checks?","Manuelle LASTPOST-Elektrikprüfungen öffnen?","Aprire i controlli elettrici manuali LASTPOST?","¿Abrir las comprobaciones eléctricas manuales LASTPOST?","Abrir os controlos elétricos manuais LASTPOST?","Handmatige elektrische LASTPOST-controles openen?","LASTPOST手動電気点検を開きますか？"),
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes){
        if(!ready()||!diagnosticFresh()){workshopInformation(this,title,tbIncomplete());return;}
        testBookLastPost(this,title,origin,QStringLiteral("DDBR5401 CSRELAY"));
    }
}
void DiagnosticPanel::runTestBookElectrical(int kind,const QString &title,bool *batteryPassed)
{
    if(batteryPassed)*batteryPassed=false;
    using namespace TestBook2JSensors;
    const bool battery=kind==5;
    const auto now=[](){return QDateTime::currentMSecsSinceEpoch();};
    auto *worker=m_testBookWorker;
    const auto origin=EcuCommunicationLog::currentPath();
    bool interrupted=false;
    const auto ready=[&](){return !interrupted&&worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
        worker->diagnosticMode()==MemsDiagnosticMode::Normal&&EcuCommunicationLog::currentPath()==origin&&
        m_showing2J&&m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh();};
    if(!ready())return;
    bool six=false;
    if(!battery){
        bool ok=false;
        const QStringList choices{QStringLiteral("4"),QStringLiteral("6")};
        const auto count=WorkshopInputDialog::getItem(this,title,
            tb("Nombre de cylindres du moteur","Engine cylinder count","Zylinderzahl","Numero cilindri","Número de cilindros","Número de cilindros","Aantal cilinders","エンジン気筒数"),choices,0,false,&ok);
        if(!ok||!ready())return;
        six=count==QStringLiteral("6");
    }
    const auto instruction=battery?
        tb("Contact mis, véhicule immobilisé. Lecture de la tension reçue par le calculateur. Minimum constructeur : 11 V.",
           "Ignition on, vehicle stationary. Read ECU-reported voltage. Manufacturer minimum: 11 V.",
           "Zündung ein, Fahrzeug steht. Vom Steuergerät gemeldete Spannung lesen. Herstellerminimum: 11 V.",
           "Quadro acceso, veicolo fermo. Lettura tensione ricevuta dalla centralina. Minimo costruttore: 11 V.",
           "Contacto puesto, vehículo inmóvil. Leer tensión recibida por ECU. Mínimo fabricante: 11 V.",
           "Ignição ligada, veículo parado. Ler tensão recebida pela ECU. Mínimo fabricante: 11 V.",
           "Contact aan, voertuig stil. Lees ECU-spanning. Fabrieksminimum: 11 V.","イグニッション ON、車両停止。ECU 受信電圧を測定。メーカー下限 11 V。"):
        tb("Véhicule immobilisé, frein de stationnement serré, point mort ou P, local ventilé. Moteur en marche. La régulation lambda doit être active, liquide de refroidissement >20 °C. Terminer après observation des variations. Tension interne ECM, pas la tension estimée aux bornes de la sonde.",
           "Vehicle stationary, parking brake applied, neutral or P, ventilated area. Engine running. Lambda feedback must be active, coolant >20 °C. Finish after observing fluctuations. Internal ECM voltage, not estimated sensor-terminal voltage.",
           "Fahrzeug steht, Feststellbremse an, Leerlauf oder P, belüftet. Motor läuft. Lambda-Regelung aktiv, Kühlmittel >20 °C. Nach Schwankungsbeobachtung beenden. Interne ECM-Spannung, keine geschätzte Sondenspannung.",
           "Veicolo fermo, freno inserito, folle o P, area ventilata. Motore acceso. Regolazione lambda attiva, liquido >20 °C. Terminare dopo le variazioni. Tensione interna ECM, non tensione stimata della sonda.",
           "Vehículo inmóvil, freno aplicado, punto muerto o P, lugar ventilado. Motor en marcha. Regulación lambda activa, refrigerante >20 °C. Finalizar tras observar variaciones. Tensión interna ECM, no tensión estimada de sonda.",
           "Veículo parado, travão acionado, ponto morto ou P, local ventilado. Motor em funcionamento. Regulação lambda ativa, líquido >20 °C. Terminar após observar variações. Tensão interna ECM, não tensão estimada da sonda.",
           "Voertuig stil, parkeerrem aan, neutraal of P, ventilatie. Motor draait. Lambdaregeling actief, koelmiddel >20 °C. Afronden na waarnemen schommelingen. Interne ECM-spanning, geen geschatte sondespanning.",
           "車両停止、駐車ブレーキ、N または P、換気。エンジン運転中。ラムダ制御有効、冷却水 >20 °C。変動を観察後終了。ECM 内部電圧でありセンサー端子推定電圧ではありません。");
    if(QMessageBox::question(this,title,instruction,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog dialog(this);dialog.setWindowTitle(title);
    QVBoxLayout layout(&dialog);
    QLabel instructions(instruction,&dialog);instructions.setWordWrap(true);layout.addWidget(&instructions);
    QLabel live(QStringLiteral("--"),&dialog);live.setWordWrap(true);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&dialog);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    auto *finish=buttons.addButton(tb("Terminer","Finish","Beenden","Termina","Finalizar","Terminar","Voltooien","終了"),QDialogButtonBox::AcceptRole);
    finish->setEnabled(false);
    connect(finish,&QPushButton::clicked,&dialog,&QDialog::accept);
    connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    Reading batt;
    const auto initial=worker->mems2jValues();
    const auto baseline=initial.value(QStringLiteral("_receipt_sequence")).toULongLong();
    const auto startedAt=now();
    LambdaObservation banks[2];banks[0].begin(baseline);banks[1].begin(baseline);
    auto lambdaPreflight=LambdaPreflight::Unavailable;
    qulonglong lambdaBaseline=baseline;
    bool validBanks[2]={false,false};
    Reading feedback[2];
    bool feedbackLogged[2]={false,false};
    const int priorScope=worker->acquisitionNeeds2J();
    const int scope=battery?Mems2JAcquisition::WorkshopBattery:Mems2JAcquisition::WorkshopLambda;
    worker->set2JAcquisitionScope(scope,false);
    QElapsedTimer elapsed;elapsed.start();QTimer timer;timer.setInterval(100);
    const QString inactive=tb("Régulation non confirmée ou conditions non réunies.","Feedback unconfirmed or conditions unmet.","Regelung unbestätigt oder Bedingungen fehlen.","Regolazione non confermata o condizioni mancanti.","Regulación no confirmada o condiciones no cumplidas.","Regulação não confirmada ou condições não cumpridas.","Regeling onbevestigd of voorwaarden niet vervuld.","制御未確認または条件未成立。");
    const auto collect=[&](const QVariantMap &values,int bank,qint64 t){
        Reading value;
        const bool valid=constructorLambdaQualified(values,bank,six,t,lambdaBaseline,startedAt,value);
        if(!valid){
            // Do not join extremes across an inactive or unqualified interval.
            const auto packetSeq=values.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(QStringLiteral("0A")).toULongLong();
            banks[bank].begin(qMax(banks[bank].samples.sequence,packetSeq));return false;
        }
        banks[bank].add(value,six);
        return !banks[bank].samples.interrupted&&banks[bank].samples.count>0;
    };
    const auto line=[&](int i){
        const auto &s=banks[i].samples;
        return QStringLiteral("B%1: %2 — %3 V | n=%4 | ↔ %5").arg(i+1)
            .arg(s.count?QString::number(s.minimum,'f',3):QStringLiteral("--"))
            .arg(s.count?QString::number(s.maximum,'f',3):QStringLiteral("--")).arg(s.count).arg(banks[i].transitions);
    };
    const auto abort=[&](){interrupted=true;dialog.reject();};
    connect(worker,&MEMSInterface::readError,&dialog,abort,Qt::QueuedConnection);
    connect(worker,&MEMSInterface::disconnected,&dialog,abort,Qt::QueuedConnection);
    connect(worker,&MEMSInterface::structuredDiagnosticReceipt,&dialog,
        [&](const QVariantMap &values,const QString &family,const QStringList &){
            if(!ready()||family!=QStringLiteral("MEMS2J"))return;
            const auto t=values.value(QStringLiteral("_cycle_received_at")).toLongLong();
            if(t<startedAt||values.value(QStringLiteral("_terminal_receipt")).toBool())return;
            if(battery){
                Reading r;if(constructorBatteryReading(values,t,r)&&r.sequence>baseline&&r.at>=startedAt){batt=r;dialog.accept();}
            }else{
                if(lambdaPreflight==LambdaPreflight::Unavailable){
                    lambdaPreflight=constructorLambdaPreflight(values,t,baseline,startedAt);
                    if(lambdaPreflight==LambdaPreflight::Unavailable)return;
                    lambdaBaseline=values.value(QStringLiteral("_faults_receipt_sequence")).toULongLong();
                    EcuCommunicationLog::note(QStringLiteral("DDBR5405 READFAULTS EVALFC1/EVALFC2 61/19 byte26 sequence=%1 result=%2")
                        .arg(lambdaBaseline).arg(int(lambdaPreflight)));
                    if(lambdaPreflight!=LambdaPreflight::Clear){dialog.accept();return;}
                    banks[0].begin(lambdaBaseline);banks[1].begin(lambdaBaseline);
                    return;
                }
                for(int i=0;i<(six?2:1);++i){
                    if(freshLambdaFeedback(values,i,six,t,lambdaBaseline,startedAt,feedback[i])&&!feedbackLogged[i]){
                        feedbackLogged[i]=true;
                        EcuCommunicationLog::note(QStringLiteral("DDBR5405 READFBKSTATUS bank=%1 global=%2 value=%3 sequence=%4")
                            .arg(i+1).arg(i?4057:4056).arg(int(feedback[i].value)).arg(feedback[i].sequence));
                    }
                    validBanks[i]=collect(values,i,t);
                }
            }
        },Qt::QueuedConnection);
    connect(&timer,&QTimer::timeout,&dialog,[&](){
        const auto t=now();
        if(!ready()){abort();return;}
        if(!battery){
            const bool valid1=validBanks[0],valid2=!six||validBanks[1];
            live.setText((!valid1||!valid2?inactive+QStringLiteral("\n"):QString())+line(0)+(six?QStringLiteral("\n")+line(1):QString())+
                (six?QStringLiteral("\n< 1.575 V / > 2.025 V"):QStringLiteral("\n< 1.4 V / > 2.2 V")));
            const auto finishBank=[&](int i){
                const auto state=lambdaFeedbackState(feedback[i],t);
                return state==LambdaFeedbackState::Inactive||
                    (state==LambdaFeedbackState::Active&&validBanks[i]&&banks[i].samples.current(t));
            };
            finish->setEnabled(lambdaPreflight==LambdaPreflight::Clear&&finishBank(0)&&(!six||finishBank(1)));
        }
        if(elapsed.elapsed()>=30000){abort();}
    });
    timer.start();const int outcome=dialog.exec();timer.stop();
    if(worker->acquisitionNeeds2J()==scope)worker->set2JAcquisitionScope(priorScope,false);
    if(interrupted){workshopInformation(this,title,tbIncomplete());return;}
    if(outcome!=QDialog::Accepted)return;
    const auto t=now();
    if(!ready()){workshopInformation(this,title,tbIncomplete());return;}
    if(battery){
        const auto verdict=batteryVerdict(batt,t);
        if(verdict==Verdict::Incomplete){workshopInformation(this,title,tbIncomplete());return;}
        const QString result=verdict==Verdict::Within?
            tb("Tension conforme au minimum TestBook.","Voltage meets TestBook minimum.","Spannung erfüllt TestBook-Mindestwert.","Tensione conforme al minimo TestBook.","Tensión conforme al mínimo TestBook.","Tensão conforme ao mínimo TestBook.","Spanning voldoet aan TestBook-minimum.","TestBook 最低電圧を満たします。"):
            tb("Tension insuffisante : contrôler batterie, alimentation et masses, puis refaire le test.","Voltage too low: check battery, supply and grounds, then repeat test.","Spannung zu niedrig: Batterie, Versorgung und Masse prüfen, dann erneut testen.","Tensione bassa: controllare batteria, alimentazione e masse, poi ripetere.","Tensión insuficiente: revisar batería, alimentación y masas, repetir prueba.","Tensão insuficiente: verificar bateria, alimentação e massas, repetir teste.","Spanning te laag: controleer accu, voeding en massa, herhaal test.","電圧不足：バッテリー、電源、アースを確認し再試験。");
        workshopComparison(QStringLiteral("2J"),5,verdict,QStringLiteral("%1 V / 11 V").arg(batt.value,0,'f',3)+QStringLiteral("\n")+result);
        EcuCommunicationLog::note(QStringLiteral("DDBR3907 global=4048 61/10 data_offset=2 V=%1 minimum=11 verdict=%2").arg(batt.value,0,'f',3).arg(verdict==Verdict::Within?"within":"below"));
        workshopInformation(this,title,QStringLiteral("%1 V / 11 V\n").arg(batt.value,0,'f',3)+result);
        if(batteryPassed)*batteryPassed=verdict==Verdict::Within&&ready();
        return;
    }
    if(lambdaPreflight==LambdaPreflight::Bank1Clamped||lambdaPreflight==LambdaPreflight::Bank2Clamped){
        const int bank=lambdaPreflight==LambdaPreflight::Bank1Clamped?1:2;
        workshopInformation(this,title,tb(
            "Banc %1 : régulation de richesse bloquée en butée, défaut actuel signalé par le calculateur. Diagnostiquer ce défaut avant le test lambda.",
            "Bank %1: fuel feedback clamped, current fault reported by the ECU. Diagnose this fault before the oxygen sensor test.",
            "Bank %1: Gemischregelung am Anschlag, aktueller Fehler vom Steuergerät gemeldet. Fehler vor dem Lambdasondentest diagnostizieren.",
            "Banco %1: regolazione miscela al limite, guasto attuale segnalato dalla centralina. Diagnosticare il guasto prima del test lambda.",
            "Banco %1: regulación de mezcla en el límite, fallo actual indicado por la ECU. Diagnosticar el fallo antes de probar la sonda lambda.",
            "Banco %1: regulação da mistura no limite, falha atual indicada pela ECU. Diagnosticar a falha antes do teste lambda.",
            "Bank %1: mengselregeling op de grens, actuele storing gemeld door ECU. Diagnoseer de storing vóór de lambdasondetest.",
            "バンク %1：燃料補正が限界に達し、ECU が現在の故障を報告。ラムダセンサー試験前に故障を診断してください。").arg(bank));
        return;
    }
    if(lambdaPreflight!=LambdaPreflight::Clear){workshopInformation(this,title,tbIncomplete());return;}
    QStringList report;
    bool allSwitching=true;
    for(int i=0;i<(six?2:1);++i){
        const auto state=lambdaFeedbackState(feedback[i],t);
        if(state==LambdaFeedbackState::Inactive){
            allSwitching=false;
            report<<QStringLiteral("B%1: ").arg(i+1)+tb(
                "Régulation inactive signalée par le calculateur. Liquide de refroidissement >20 °C requis, entre autres conditions. Aucun verdict sur la sonde.",
                "Inactive feedback reported by the ECU. Coolant >20 °C required, among other conditions. No sensor verdict.",
                "Steuergerät meldet inaktive Regelung. Unter anderem Kühlmittel >20 °C erforderlich. Keine Beurteilung der Sonde.",
                "Regolazione inattiva segnalata dalla centralina. Tra le condizioni, liquido >20 °C. Nessun giudizio sulla sonda.",
                "Regulación inactiva indicada por la ECU. Entre otras condiciones, refrigerante >20 °C. Sin veredicto sobre la sonda.",
                "Regulação inativa indicada pela ECU. Entre outras condições, líquido >20 °C. Sem conclusão sobre a sonda.",
                "ECU meldt inactieve regeling. Onder meer koelmiddel >20 °C vereist. Geen oordeel over de sonde.",
                "ECU が制御無効を報告。条件の一つは冷却水 >20 °C。センサーの判定は行いません。");
            EcuCommunicationLog::note(QStringLiteral("DDBR5405 %1 bank=%2 sequence=%3 no_sensor_verdict")
                .arg(six?QStringLiteral("FBK6INACTIVE"):QStringLiteral("FBKINACTIVE")).arg(i+1).arg(feedback[i].sequence));
            continue;
        }
        if(state!=LambdaFeedbackState::Active||!validBanks[i]||!banks[i].samples.current(t)){allSwitching=false;report<<tbIncomplete();continue;}
        const auto &b=banks[i];report<<line(i);allSwitching=allSwitching&&b.switching(t);
        if(b.switching(t))report<<tb("Commutation observée dans la plage constructeur.","Switching observed across manufacturer thresholds.","Umschaltung über Herstellerschwellen beobachtet.","Commutazione osservata oltre le soglie del costruttore.","Conmutación observada entre umbrales del fabricante.","Comutação observada entre limites do fabricante.","Omschakeling over fabrieksdrempels waargenomen.","メーカーしきい値をまたぐ切替を確認。");
        else if(b.stationaryInOpenCircuitBand(t))report<<tb("Échantillons constants entre 1,8 et 2,2 V : suspicion de circuit ouvert, à confirmer au multimètre ou à l'oscilloscope.","Constant samples between 1.8 and 2.2 V: suspected open circuit; verify with meter or oscilloscope.","Konstante Stichproben zwischen 1,8 und 2,2 V: Unterbrechung vermutet; mit Messgerät oder Oszilloskop prüfen.","Campioni costanti tra 1,8 e 2,2 V: sospetto circuito aperto; verificare con multimetro o oscilloscopio.","Muestras constantes entre 1,8 y 2,2 V: posible circuito abierto; verificar con multímetro u osciloscopio.","Amostras constantes entre 1,8 e 2,2 V: suspeita de circuito aberto; verificar com multímetro ou osciloscópio.","Constante monsters tussen 1,8 en 2,2 V: mogelijk open circuit; controleer met meter of oscilloscoop.","1.8〜2.2 V で一定：断線の疑い。計測器またはオシロスコープで確認。");
        else report<<tb("Commutation complète non observée : vérifier le circuit et la cadence de lecture. Pas de panne certaine.","Full switching not observed: check circuit and sampling rate. No definite fault.","Vollständige Umschaltung nicht beobachtet: Schaltung und Abtastrate prüfen. Kein sicherer Fehler.","Commutazione completa non osservata: verificare circuito e campionamento. Guasto non certo.","Conmutación completa no observada: comprobar circuito y muestreo. Fallo no confirmado.","Comutação completa não observada: verificar circuito e amostragem. Avaria não confirmada.","Volledige omschakeling niet waargenomen: controleer circuit en bemonstering. Geen zekere storing.","完全な切替未観測：回路とサンプリングを確認。故障確定ではありません。");
        EcuCommunicationLog::note(QStringLiteral("DDBR5405 internal ECM voltage cylinders=%1 bank=%2 min=%3 max=%4 n=%5 transitions=%6 global=4016/4019 active=4056/4057")
            .arg(six?6:4).arg(i+1).arg(b.samples.minimum,0,'f',3).arg(b.samples.maximum,0,'f',3).arg(b.samples.count).arg(b.transitions));
    }
    workshopVerdict(QStringLiteral("2J"),6,allSwitching?WorkshopState::Conform:WorkshopState::Incomplete,report.join(QLatin1Char('\n')));
    workshopInformation(this,title,report.join(QLatin1Char('\n')));
}

void DiagnosticPanel::runTestBookIdleCorrection(const QString &title)
{
    auto *worker=m_testBookWorker;
    const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
        worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
        m_structuredEcuName==QStringLiteral("MEMS 2J")&&diagnosticFresh();};
    if(!ready())return;
    const auto instruction=tb(
        "Véhicule immobilisé, frein serré, point mort ou P, zone ventilée. Ne pas conduire. Un décalage non nul est réservé à la correction de résonances ou de charges électriques supplémentaires. Sélectionner la boîte réelle du véhicule.",
        "Vehicle secured, parking brake applied, neutral or P, ventilated area. Do not drive. A nonzero offset is reserved for resonance or additional electrical loads. Select the actual gearbox.",
        "Fahrzeug sichern, Feststellbremse, N oder P, belüften. Nicht fahren. Offset ungleich null nur bei Resonanzen oder zusätzlichen elektrischen Lasten. Tatsächliches Getriebe wählen.",
        "Veicolo fermo, freno inserito, N o P, area ventilata. Non guidare. Offset non nullo solo per risonanze o carichi elettrici aggiuntivi. Selezionare il cambio reale.",
        "Vehículo inmóvil, freno aplicado, N o P, zona ventilada. No conducir. Desfase no nulo solo para resonancias o cargas eléctricas adicionales. Seleccionar caja real.",
        "Veículo imobilizado, travão acionado, N ou P, zona ventilada. Não conduzir. Offset não nulo apenas para ressonâncias ou cargas elétricas adicionais. Selecionar caixa real.",
        "Voertuig vastzetten, parkeerrem, N of P, ventilatie. Niet rijden. Niet-nul offset alleen bij resonanties of extra elektrische belasting. Kies de werkelijke versnellingsbak.",
        "車両固定、駐車ブレーキ、N または P、換気。走行禁止。ゼロ以外の補正は共振や追加電装負荷対策用。実車の変速機を選択。");
    bool chosen=false;
    const QStringList gearboxes{
        tb("Boîte manuelle","Manual gearbox","Schaltgetriebe","Cambio manuale","Caja manual","Caixa manual","Handbak","手動変速機"),
        tb("Boîte automatique","Automatic gearbox","Automatikgetriebe","Cambio automatico","Caja automática","Caixa automática","Automaat","自動変速機")};
    const auto gearbox=WorkshopInputDialog::getItem(this,title,instruction,gearboxes,0,false,&chosen);
    if(!chosen||!ready()||!gearboxes.contains(gearbox))return;
    const bool automatic=gearboxes.indexOf(gearbox)==1;
    QStringList choices;
    for(int rpm=0;rpm<=(automatic?50:200);rpm+=25)choices.append(QString::number(rpm)+QStringLiteral(" rpm"));
    const auto choice=WorkshopInputDialog::getItem(this,title,
        tb("Choisir la correction absolue (0 = remise à zéro)","Select absolute offset (0 = reset)","Absoluten Offset wählen (0 = Rückstellung)","Scegliere offset assoluto (0 = ripristino)","Elegir desfase absoluto (0 = reinicio)","Selecionar offset absoluto (0 = reposição)","Kies absolute offset (0 = reset)","絶対補正値を選択（0＝リセット）"),choices,0,false,&chosen);
    if(!chosen||!ready()||!choices.contains(choice))return;
    const int target=choices.indexOf(choice)*25;
    if(QMessageBox::question(this,title,tb("Confirmer cette modification unique ?","Confirm this single change?","Diese einzelne Änderung bestätigen?","Confermare questa singola modifica?","¿Confirmar este único cambio?","Confirmar esta alteração única?","Deze eenmalige wijziging bevestigen?","この1回の変更を確認しますか？")+QStringLiteral("\n")+choice,
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes||!ready())return;
    const auto token=worker->request2JIdleCorrection(target,automatic,true);
    if(!token){workshopInformation(this,title,tbIncomplete());return;}
    QDialog pending(this);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel label(tb("Commande en cours…","Request in progress…","Anfrage läuft…","Richiesta in corso…","Solicitud en curso…","Pedido em curso…","Aanvraag bezig…","要求処理中…"),&pending);layout.addWidget(&label);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    connect(&buttons,&QDialogButtonBox::rejected,&pending,&QDialog::reject);
    QVariantMap report;bool received=false;
    connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int id,QVariantMap result){
        if(t!=token||id!=0xc6)return;
        received=true;report=result;pending.accept();
    },Qt::QueuedConnection);
    QTimer deadline;deadline.setSingleShot(true);
    connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(20000);pending.exec();deadline.stop();
    if(!received){
        worker->cancel2JDiscreteTest(token);
        workshopInformation(this,title,tb("Modification non confirmée. Ne pas répéter sans contrôler la valeur relue.","Change unconfirmed. Do not repeat without checking readback.","Änderung unbestätigt. Nicht ohne Rücklesen wiederholen.","Modifica non confermata. Non ripetere senza rilettura.","Cambio no confirmado. No repetir sin relectura.","Alteração não confirmada. Não repetir sem releitura.","Wijziging onbevestigd. Niet herhalen zonder uitlezing.","変更未確認。再読取前に繰り返さないでください。"));return;
    }
    EcuCommunicationLog::note(QStringLiteral("TestBook DDBR5202 absolute C6 ")+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
    using O=Mems2JProtocol::LearnedSettingOutcome;
    const auto outcome=static_cast<O>(report.value(QStringLiteral("outcome")).toInt());
    const bool confirmed=!report.value(QStringLiteral("interrupted")).toBool()&&!report.value(QStringLiteral("recovery_required")).toBool()&&outcome==O::Confirmed;
    QString message;
    if(confirmed)message=tb("Correction confirmée par relecture ECU. Sauvegarde non volatile non vérifiée.","Correction confirmed by ECU readback. Nonvolatile storage not verified.","Korrektur durch Rücklesen bestätigt. Nichtflüchtige Speicherung ungeprüft.","Correzione confermata da rilettura ECU. Memoria non volatile non verificata.","Corrección confirmada por relectura ECU. Memoria no volátil no verificada.","Correção confirmada por releitura ECU. Memória não volátil não verificada.","Correctie bevestigd door ECU-uitlezing. Niet-vluchtige opslag niet geverifieerd.","ECU 再読取で補正を確認。不揮発性保存は未確認。")+QStringLiteral("\n%1 rpm").arg(report.value(QStringLiteral("target_rpm")).toInt());
    else if(outcome==O::Limit)message=tb("Hors plage de cette procédure : aucune modification envoyée.","Outside this procedure's range: no change sent.","Außerhalb des Verfahrensbereichs: keine Änderung gesendet.","Fuori intervallo della procedura: nessuna modifica inviata.","Fuera del rango del procedimiento: no se envió cambio.","Fora do intervalo do procedimento: nenhuma alteração enviada.","Buiten procedurebereik: geen wijziging verzonden.","手順の範囲外：変更未送信。");
    else if(outcome==O::Refused)message=tb("Modification refusée par le calculateur.","Change refused by ECU.","Änderung vom Steuergerät abgelehnt.","Modifica rifiutata dalla centralina.","Cambio rechazado por la ECU.","Alteração recusada pela ECU.","Wijziging geweigerd door ECU.","ECU が変更を拒否しました。");
    else message=tb("Modification non confirmée. Contrôler la relecture avant tout nouvel essai.","Change unconfirmed. Check readback before another attempt.","Änderung unbestätigt. Vor erneutem Versuch Rücklesen prüfen.","Modifica non confermata. Controllare la rilettura prima di riprovare.","Cambio no confirmado. Comprobar relectura antes de repetir.","Alteração não confirmada. Verificar releitura antes de repetir.","Wijziging onbevestigd. Controleer uitlezing voor nieuwe poging.","変更未確認。再試行前に再読取を確認。");
    workshopVerdict(QStringLiteral("2J"),7,confirmed?WorkshopState::Conform:WorkshopState::Incomplete,message);
    workshopInformation(this,title,message);
}

void DiagnosticPanel::runTestBookIdleWorkshop(bool adjustment,const QString &title,int chainProfile)
{
    auto *worker=m_testBookWorker;
    const QString origin=EcuCommunicationLog::currentPath();
    const auto ready=[&](){return worker&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J&&
        worker->diagnosticMode()==MemsDiagnosticMode::Normal&&m_showing2J&&
        m_structuredEcuName==QStringLiteral("MEMS 2J")&&EcuCommunicationLog::currentPath()==origin&&diagnosticFresh();};
    if(!ready())return;
    const auto common=tb(
        "Véhicule immobilisé, frein serré, point mort ou P, local ventilé. Moteur chaud au ralenti, pédale relâchée, consommateurs et climatisation coupés. Ne pas conduire.",
        "Vehicle stationary, parking brake applied, neutral or P, ventilated area. Warm engine idling, pedal released, electrical loads and A/C off. Do not drive.",
        "Fahrzeug steht, Feststellbremse, N oder P, belüften. Warmer Motor im Leerlauf, Pedal frei, Verbraucher und Klimaanlage aus. Nicht fahren.",
        "Veicolo fermo, freno inserito, N o P, area ventilata. Motore caldo al minimo, pedale rilasciato, utenze e clima spenti. Non guidare.",
        "Vehículo inmóvil, freno aplicado, N o P, zona ventilada. Motor caliente al ralentí, pedal suelto, consumidores y climatización apagados. No conducir.",
        "Veículo parado, travão acionado, N ou P, local ventilado. Motor quente ao ralenti, pedal solto, consumidores e ar condicionado desligados. Não conduzir.",
        "Voertuig stil, parkeerrem, N of P, ventilatie. Warme motor stationair, pedaal los, verbruikers en airco uit. Niet rijden.",
        "車両固定、駐車ブレーキ、N または P、換気。暖機後アイドル、ペダル解放、電装負荷とエアコン停止。走行禁止。");
    using namespace TestBook2JSensors;
    int testSteps=0,nominal=-1;
    StepperReference idleReference;
    QString profileLabel,mileageLabel;
    const QStringList bands{QStringLiteral(">500 mi (~850 km)"),QStringLiteral("100–500 mi (~160–850 km)"),QStringLiteral("<100 mi (~160 km)")};
    const auto mileagePrompt=tb("Kilométrage réel du véhicule","Actual vehicle mileage","Tatsächliche Fahrzeuglaufleistung","Chilometraggio effettivo","Kilometraje real","Quilometragem real","Werkelijke kilometerstand","実走行距離");
    if(adjustment){
        bool chosen=false;
        const QStringList profiles{QStringLiteral("Mini MPI"),QStringLiteral("PR3 / MGF"),QStringLiteral("Rover 800 KV6"),
            tb("Autre véhicule à butée réglable","Other vehicle with adjustable stop","Anderes Fahrzeug mit verstellbarem Anschlag","Altro veicolo con battuta regolabile","Otro vehículo con tope ajustable","Outro veículo com batente ajustável","Ander voertuig met verstelbare aanslag","その他の調整可能車両")};
        profileLabel=WorkshopInputDialog::getItem(this,title,
            tb("Véhicule réel","Actual vehicle","Tatsächliches Fahrzeug","Veicolo effettivo","Vehículo real","Veículo real","Werkelijk voertuig","実車"),profiles,0,false,&chosen);
        if(!chosen||!ready())return;
        const int profile=profiles.indexOf(profileLabel);
        if(chainProfile>=0&&profile!=chainProfile){workshopInformation(this,title,tbIncomplete());return;}
        if(profile==2){
            workshopInformation(this,title,tb("Le Rover 800 KV6 n'a pas de butée réglable. Utiliser le test du pas à pas.","The Rover 800 KV6 has no adjustable stop. Use the stepper test.","Der Rover 800 KV6 hat keinen verstellbaren Anschlag. Schrittmotortest verwenden.","Il Rover 800 KV6 non ha battuta regolabile. Usare il test motorino.","El Rover 800 KV6 no tiene tope ajustable. Usar la prueba del motor paso a paso.","O Rover 800 KV6 não tem batente ajustável. Usar teste do motor passo a passo.","De Rover 800 KV6 heeft geen verstelbare aanslag. Gebruik de stappenmotortest.","Rover 800 KV6には調整式ストップなし。ステッパーテストを使用。"));return;
        }
        if(profile==0||profile==1){
            mileageLabel=WorkshopInputDialog::getItem(this,title,mileagePrompt,bands,0,false,&chosen);
            if(!chosen||!ready())return;
            nominal=throttleStopNominal(profile,bands.indexOf(mileageLabel));
        }
    }
    if(!adjustment){
        bool chosen=false;
        const QStringList profiles{QStringLiteral("Mini — 50"),QStringLiteral("PR3 — 25"),QStringLiteral("KV6 — 13")};
        const auto profile=WorkshopInputDialog::getItem(this,title,
            tb("Véhicule réel : limite constructeur en pas","Actual vehicle: manufacturer step limit","Tatsächliches Fahrzeug: Herstellerschrittgrenze","Veicolo reale: limite passi costruttore","Vehículo real: límite de pasos del fabricante","Veículo real: limite de passos do fabricante","Werkelijk voertuig: fabriekslimiet stappen","実車：メーカーのステップ上限"),
            profiles,0,false,&chosen);
        if(!chosen||!ready())return;
        const int index=profiles.indexOf(profile);if(index<0||(chainProfile>=0&&index!=chainProfile)){workshopInformation(this,title,tbIncomplete());return;}
        testSteps=index==0?50:index==1?25:13;
        profileLabel=profile;
        mileageLabel=WorkshopInputDialog::getItem(this,title,mileagePrompt,bands,0,false,&chosen);
        if(!chosen||!ready())return;
        idleReference=stepperReference(index==0?Vehicle::Mini:index==1?Vehicle::PR3:Vehicle::R17KV6,
                                      mileageFromDescendingChoice(bands.indexOf(mileageLabel)));
    }
    const auto detail=adjustment?tb(
        "Réservé aux véhicules avec butée réglable (pas KV6). Confirmer la procédure et les limites mécaniques du véhicule. Correction de régime à zéro. Assistance B5 limitée à 15 s, arrêt possible à tout moment. Prévoir une coupure moteur indépendante; si la régulation n'est pas libérée, arrêter le moteur. Aucun réglage automatique ni cible de position universelle.",
        "For vehicles with an adjustable stop only (not KV6). Confirm the vehicle's procedure and mechanical limits. Idle offset zero. B5 assistance limited to 15 s, stop at any time. Ensure independent engine shutdown; if release is unconfirmed, stop the engine. No automatic adjustment or universal position target.",
        "Nur Fahrzeuge mit verstellbarem Anschlag (nicht KV6). Fahrzeugverfahren und mechanische Grenzen prüfen. Offset null. B5 maximal 15 s, jederzeit abbrechen. Motor unabhängig abschalten können; bei unbestätigter Freigabe Motor stoppen. Keine Automatik oder universelle Sollposition.",
        "Solo veicoli con battuta regolabile (non KV6). Verificare procedura e limiti meccanici. Offset zero. B5 massimo 15 s, arrestabile. Predisporre spegnimento indipendente; se rilascio non confermato, spegnere il motore. Nessuna regolazione automatica o posizione universale.",
        "Solo vehículos con tope ajustable (no KV6). Confirmar procedimiento y límites mecánicos. Offset cero. B5 hasta 15 s, parar en cualquier momento. Prever parada independiente; si no se confirma liberación, apagar motor. Sin ajuste automático ni posición universal.",
        "Só veículos com batente ajustável (não KV6). Confirmar procedimento e limites mecânicos. Offset zero. B5 até 15 s, interrompível. Prever corte independente; se a libertação não for confirmada, desligar o motor. Sem ajuste automático ou posição universal.",
        "Alleen voertuigen met verstelbare aanslag (niet KV6). Controleer voertuigprocedure en mechanische grenzen. Offset nul. B5 maximaal 15 s, steeds stopbaar. Zorg voor onafhankelijke motorstop; bij onbevestigde vrijgave motor stoppen. Geen automatische afstelling of universele doelpositie.",
        "調整可能な車種のみ（KV6除外）。車種別手順と機械的限界を確認。補正ゼロ。B5 は最大15秒、随時停止可。独立したエンジン停止手段を確保し、解除未確認なら停止。自動調整・共通目標位置なし。"):
        tb("Test actif B2 : augmentation progressive de la position, recherche d'une hausse de 200 tr/min, puis contrôle de libération et du retour au ralenti. Correction de régime à zéro. Arrêt à tout moment. Prévoir une coupure indépendante du moteur ; arrêter si la libération n'est pas confirmée.",
           "Active B2 test: progressively increase position, check for a 200 rpm rise, then verify release and return to idle. Idle offset zero. Stop at any time. Ensure independent engine shutdown; stop if release is unconfirmed.",
           "Aktiver B2-Test: Position schrittweise erhöhen, Anstieg um 200 U/min prüfen, Freigabe und Rückkehr zum Leerlauf kontrollieren. Offset null. Jederzeit abbrechbar. Motor unabhängig abschalten; bei unbestätigter Freigabe stoppen.",
           "Test attivo B2: aumentare gradualmente la posizione, verificare aumento di 200 giri/min, rilascio e ritorno al minimo. Offset zero. Arrestabile. Predisporre spegnimento indipendente; fermare il motore se rilascio non confermato.",
           "Prueba activa B2: aumentar gradualmente la posición, comprobar subida de 200 rpm, liberación y retorno al ralentí. Offset cero. Parar en cualquier momento. Prever parada independiente; apagar si liberación no confirmada.",
           "Teste ativo B2: aumentar progressivamente a posição, verificar subida de 200 rpm, libertação e retorno ao ralenti. Offset zero. Parar a qualquer momento. Prever corte independente; parar se libertação não confirmada.",
           "Actieve B2-test: positie stapsgewijs verhogen, stijging 200 rpm controleren, vrijgave en terugkeer naar stationair. Offset nul. Steeds stopbaar. Zorg voor onafhankelijke motorstop; stop bij onbevestigde vrijgave.",
           "B2作動試験：位置を段階的に増やし、200rpm上昇、解除とアイドル復帰を確認。補正ゼロ。随時停止可。独立停止手段を確保し、解除未確認ならエンジン停止。");
    if(QMessageBox::question(this,title,common+QStringLiteral("\n\n")+detail,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Ok||!ready())return;
    QDialog pending(this);pending.setWindowTitle(title);
    QVBoxLayout layout(&pending);
    QLabel live(tb("Lecture en cours…","Reading…","Lesen…","Lettura…","Lectura…","Leitura…","Uitlezen…","読取中…"),&pending);live.setWordWrap(true);layout.addWidget(&live);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel,&pending);layout.addWidget(&buttons);
    buttons.button(QDialogButtonBox::Cancel)->setText(tb("Annuler / arrêter le test","Cancel / stop test","Test abbrechen","Annulla / arresta test","Cancelar / detener prueba","Cancelar / parar teste","Test annuleren / stoppen","テスト中止"));
    quint64 token=0;QVariantMap report;bool received=false,finishRequested=false;
    int stableSamples=0;
    QPushButton *finish=nullptr;
    if(adjustment&&nominal>=0){
        finish=buttons.addButton(tb("Terminer le réglage","Finish adjustment","Einstellung beenden","Terminare regolazione","Finalizar ajuste","Terminar ajuste","Afstelling voltooien","調整終了"),QDialogButtonBox::ActionRole);
        finish->setEnabled(false);
        connect(finish,&QPushButton::clicked,&pending,[&](){
            if(!token||received||stableSamples<2)return;
            finishRequested=true;buttons.setEnabled(false);worker->cancel2JDiscreteTest(token);
        });
    }
    const auto targetText=[&](const QVariantMap &s){
        if(!adjustment||nominal<0)return QString();
        QString advice;
        switch(throttleStopPosition(s,nominal)){
        case StopPosition::Low:advice=tb("Position trop basse : vis dans le sens antihoraire.","Position too low: turn screw anticlockwise.","Position zu niedrig: Schraube gegen Uhrzeigersinn.","Posizione troppo bassa: vite in senso antiorario.","Posición demasiado baja: tornillo en sentido antihorario.","Posição demasiado baixa: parafuso no sentido anti-horário.","Positie te laag: schroef linksom.","位置が低すぎる：ねじを反時計回り。");break;
        case StopPosition::High:advice=tb("Position trop haute : vis dans le sens horaire.","Position too high: turn screw clockwise.","Position zu hoch: Schraube im Uhrzeigersinn.","Posizione troppo alta: vite in senso orario.","Posición demasiado alta: tornillo en sentido horario.","Posição demasiado alta: parafuso no sentido horário.","Positie te hoog: schroef rechtsom.","位置が高すぎる：ねじを時計回り。");break;
        case StopPosition::InRange:advice=tb("Position dans la plage constructeur.","Position within manufacturer range.","Position im Herstellerbereich.","Posizione nell'intervallo costruttore.","Posición en intervalo del fabricante.","Posição na faixa do fabricante.","Positie binnen fabrieksbereik.","位置はメーカー範囲内。");break;
        default:advice=tbIncomplete();break;
        }
        return QStringLiteral("\n%1 | %2 | %3–%4 %5\n").arg(profileLabel,mileageLabel).arg(nominal-5).arg(nominal+5)
            .arg(tb("pas","steps","Schritte","passi","pasos","passos","stappen","ステップ"))+advice;
    };
    const auto format=[&](const QVariantMap &s){
        const auto value=[&](const char *key){const auto k=QString::fromLatin1(key);return s.contains(k)?QString::number(s.value(k).toDouble(),'f',1):QStringLiteral("--");};
        return tb("Régime","Engine speed","Drehzahl","Giri","Régimen","Rotação","Toerental","回転数")+QStringLiteral(": %1 rpm\n").arg(value("rpm"))+
            tb("Position pas à pas","Stepper position","Schrittmotorposition","Posizione passo-passo","Posición paso a paso","Posição passo a passo","Stappenmotorpositie","ステッパー位置")+QStringLiteral(": %1\n").arg(value("idle_steps"))+
            tb("Écart de ralenti","Idle error","Leerlauffehler","Errore minimo","Error de ralentí","Erro de ralenti","Stationairfout","アイドル偏差")+QStringLiteral(": %1 rpm\n").arg(value("rpm_error"))+
            tb("Correction du régime","Idle offset","Leerlaufoffset","Offset minimo","Desfase ralentí","Offset ralenti","Stationairoffset","回転補正")+QStringLiteral(": %1 rpm").arg(value("idle_target_correction_rpm"));
    };
    connect(worker,&MEMSInterface::idleWorkshop2JObserved,&pending,[&](quint64 t,QVariantMap sample){
        if(t!=token||received||finishRequested)return;
        if(adjustment&&nominal>=0){
            stableSamples=throttleStopPosition(sample,nominal)==StopPosition::InRange?stableSamples+1:0;
            if(finish)finish->setEnabled(stableSamples>=2);
        }
        live.setText(format(sample)+QStringLiteral("\n")+(adjustment?QStringLiteral("B5: "):QStringLiteral("B2: "))+tb("forçage observé","override observed","Override beobachtet","Forzatura osservata","Forzado observado","Forçamento observado","Override waargenomen","強制作動を観測")+targetText(sample));
    },Qt::QueuedConnection);
    connect(worker,&MEMSInterface::discrete2JTestFinished,&pending,[&](quint64 t,int id,QVariantMap result){
        if(t!=token||id!=(adjustment?Mems2JProtocol::throttleStopWorkshopId():Mems2JProtocol::idleWorkshopObservationId()))return;
        received=true;report=result;pending.accept();
    },Qt::QueuedConnection);
    connect(&buttons,&QDialogButtonBox::rejected,&pending,[&](){
        if(token)worker->cancel2JDiscreteTest(token);buttons.setEnabled(false);
        live.setText(tb("Arrêt demandé, contrôle de libération…","Stop requested, checking release…","Stopp angefordert, Freigabe wird geprüft…","Arresto richiesto, verifica rilascio…","Parada solicitada, verificando liberación…","Paragem solicitada, a verificar libertação…","Stop gevraagd, vrijgave controleren…","停止要求、解除確認中…"));
    });
    token=worker->request2JIdleWorkshop(adjustment,true,testSteps);
    if(!token){workshopInformation(this,title,tbIncomplete());return;}
    QTimer deadline;deadline.setSingleShot(true);
    connect(&deadline,&QTimer::timeout,&pending,&QDialog::reject);
    deadline.start(adjustment?30000:45000);pending.exec();deadline.stop();
    const auto warning=tb("Libération non confirmée : arrêter le moteur avant toute nouvelle intervention.","Release unconfirmed: stop the engine before any further work.","Freigabe unbestätigt: Motor vor weiteren Arbeiten stoppen.","Rilascio non confermato: spegnere il motore prima di altri interventi.","Liberación no confirmada: apagar el motor antes de otra intervención.","Libertação não confirmada: desligar o motor antes de nova intervenção.","Vrijgave onbevestigd: motor stoppen voor verdere werkzaamheden.","解除未確認：次の作業前にエンジンを停止してください。");
    if(!received){worker->cancel2JDiscreteTest(token);workshopInformation(this,title,warning);return;}
    if(adjustment){
        report.insert(QStringLiteral("target_vehicle"),profileLabel);
        report.insert(QStringLiteral("target_mileage"),mileageLabel);
        if(nominal>=0){report.insert(QStringLiteral("target_min_steps"),nominal-5);report.insert(QStringLiteral("target_max_steps"),nominal+5);}
        report.insert(QStringLiteral("operator_finished_in_range"),finishRequested&&stableSamples>=2);
        EcuCommunicationLog::note(QStringLiteral("TestBook idle workshop ")+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
    }
    if(adjustment){
        if(report.value(QStringLiteral("recovery_required")).toBool()||
           (report.value(QStringLiteral("force_submitted")).toBool()&&!report.value(QStringLiteral("release_verified")).toBool())){
            workshopInformation(this,title,warning);return;
        }
        if(throttleStopCorrectiveProcedureNeeded(report)){
            const auto corrective=tb(
                "Le calculateur ne reconnaît plus la fermeture du papillon. Si cela résulte du réglage de la vis, appliquer la procédure constructeur DDBR5203, véhicule immobilisé : régler la vis pour obtenir environ 1200 tr/min, arrêter le moteur, remettre le contact en II sans démarrer, enfoncer puis relâcher complètement la pédale cinq fois en dix secondes au maximum. Redémarrer et relancer ce test. Tourner ensuite la vis uniquement vers la fermeture jusqu'à la position cible. Si le test s'interrompt de nouveau, recommencer le cycle de pédale sans toucher à la vis. Si le défaut persiste, contrôler le ralenti et le pas à pas avant tout autre réglage.",
                "The ECM no longer recognises closed throttle. If caused by screw adjustment, follow DDBR5203 with the vehicle stationary: adjust the screw to about 1200 rpm, stop the engine, turn ignition to II without starting, fully depress and release the pedal five times within ten seconds. Restart and repeat this test. Then turn the screw only towards closing until the target is reached. If the test stops again, repeat the pedal cycle without moving the screw. If the fault persists, check idle and stepper before further adjustment.",
                "Das ECM erkennt die geschlossene Drosselklappe nicht mehr. Bei Ursache durch die Schraubeneinstellung DDBR5203 bei stehendem Fahrzeug befolgen: Schraube auf etwa 1200 U/min einstellen, Motor abstellen, Zündung auf II ohne Starten. Gaspedal fünfmal in höchstens zehn Sekunden ganz durchtreten und loslassen. Motor starten und Prüfung wiederholen. Schraube dann nur in Schließrichtung bis zum Sollwert drehen. Bei erneutem Abbruch Pedalzyklus ohne Schraubenverstellung wiederholen. Bei anhaltendem Fehler Leerlauf und Schrittmotor prüfen.",
                "La centralina non riconosce più la farfalla chiusa. Se dovuto alla vite, seguire DDBR5203 a veicolo fermo: regolare a circa 1200 giri/min, spegnere il motore, portare il quadro su II senza avviare, premere a fondo e rilasciare il pedale cinque volte entro dieci secondi. Riavviare e ripetere il test. Ruotare poi la vite solo verso la chiusura fino al valore previsto. Se il test si interrompe ancora, ripetere il ciclo pedale senza toccare la vite. Se persiste, controllare minimo e motorino.",
                "La centralita ya no reconoce la mariposa cerrada. Si se debe al ajuste del tornillo, aplicar DDBR5203 con el vehículo inmóvil: ajustar a unas 1200 rpm, parar el motor, poner contacto en II sin arrancar, pisar a fondo y soltar el pedal cinco veces en diez segundos como máximo. Arrancar y repetir la prueba. Girar después el tornillo solo hacia el cierre hasta el valor objetivo. Si se interrumpe otra vez, repetir el ciclo del pedal sin tocar el tornillo. Si persiste, comprobar ralentí y motor paso a paso.",
                "A centralina deixou de reconhecer a borboleta fechada. Se resultar do ajuste do parafuso, seguir DDBR5203 com o veículo parado: ajustar a cerca de 1200 rpm, desligar o motor, ligar a ignição em II sem arrancar, pressionar e libertar totalmente o pedal cinco vezes em dez segundos no máximo. Arrancar e repetir o teste. Rodar depois o parafuso apenas no sentido de fecho até ao alvo. Se voltar a interromper, repetir o ciclo do pedal sem mexer no parafuso. Se persistir, verificar ralenti e motor passo a passo.",
                "Het ECM herkent de gesloten gasklep niet meer. Indien veroorzaakt door schroefafstelling, volg DDBR5203 met stilstaand voertuig: stel af op ongeveer 1200 t/min, stop de motor, zet contact op II zonder te starten, trap het pedaal vijfmaal binnen tien seconden volledig in en laat het los. Start en herhaal de test. Draai de schroef daarna alleen in sluitrichting tot de doelwaarde. Bij hernieuwde onderbreking pedaalcyclus herhalen zonder de schroef te verstellen. Controleer bij aanhoudende storing stationair en stappenmotor.",
                "ECMがスロットル全閉を認識していません。ねじ調整が原因の場合は車両を停止しDDBR5203に従います。約1200rpmに調整しエンジンを停止、始動せずキーをIIにし、10秒以内にペダルを5回全踏みして完全に戻します。再始動してテストを再実行し、目標位置まで閉方向にのみねじを回します。再中断時はねじを動かさずペダル操作を繰り返します。改善しない場合はアイドルとステッパーを点検してください。");
            EcuCommunicationLog::note(QStringLiteral("DDBR5203 MEMSREJECT3 corrective procedure offered after verified release"));
            workshopInformation(this,title,tbIncomplete()+QStringLiteral("\n\n")+corrective);
            return;
        }
        if(!report.value(QStringLiteral("force_submitted")).toBool()||report.value(QStringLiteral("active_samples")).toInt()==0){
            workshopInformation(this,title,tbIncomplete()+QStringLiteral("\n")+format(report.value(QStringLiteral("initial")).toMap())+QStringLiteral("\n")+report.value(QStringLiteral("reason")).toString());return;
        }
        const auto confirmed=report.value(QStringLiteral("last_confirmed")).toMap();
        const bool finished=finishRequested&&stableSamples>=2&&throttleStopFinished(report,nominal);
        const QString result=finished?
            tb("Position constructeur atteinte pendant le forçage, libération B5 confirmée. Vérifier le réglage mécanique après retour au ralenti. TestBook conseille ensuite la réinitialisation des adaptations.","Manufacturer target reached during override, B5 release confirmed. Verify mechanical adjustment after return to idle. TestBook then recommends resetting adaptations.","Herstellersollposition beim Override erreicht, B5-Freigabe bestätigt. Mechanische Einstellung nach Rückkehr zum Leerlauf prüfen. TestBook empfiehlt danach Adaptionsreset.","Posizione costruttore raggiunta durante forzatura, rilascio B5 confermato. Verificare regolazione meccanica al ritorno al minimo. TestBook consiglia poi azzeramento adattamenti.","Posición del fabricante alcanzada durante forzado, liberación B5 confirmada. Verificar ajuste mecánico al volver al ralentí. TestBook recomienda después reiniciar adaptaciones.","Posição do fabricante alcançada durante forçamento, libertação B5 confirmada. Verificar ajuste mecânico após retorno ao ralenti. TestBook recomenda depois repor adaptações.","Fabriekspositie bereikt tijdens override, B5-vrijgave bevestigd. Controleer mechanische afstelling na terugkeer naar stationair. TestBook adviseert daarna adaptaties te resetten.","強制中にメーカー目標到達、B5解除確認。アイドル復帰後に機械調整確認。その後TestBookは学習値リセットを推奨。"):
            tb("B5 libéré par relecture du masque. Réglage mécanique non certifié.","B5 released by mask readback. Mechanical adjustment not certified.","B5 durch Maskenrücklesen freigegeben. Mechanische Einstellung nicht bestätigt.","B5 rilasciato da rilettura maschera. Regolazione meccanica non certificata.","B5 liberado por relectura de máscara. Ajuste mecánico no certificado.","B5 libertado por releitura da máscara. Ajuste mecânico não certificado.","B5 vrijgegeven volgens maskeruitlezing. Mechanische afstelling niet bevestigd.","マスク再読取でB5解除確認。機械調整の合格は未確認。");
        workshopVerdict(QStringLiteral("2J"),9,finished?WorkshopState::Conform:WorkshopState::Incomplete,result+QStringLiteral("\n")+format(confirmed)+targetText(confirmed));
        workshopInformation(this,title,result+QStringLiteral("\n")+format(confirmed)+targetText(confirmed));
        return;
    }
    if(report.value(QStringLiteral("recovery_required")).toBool()||
       (report.value(QStringLiteral("force_submitted")).toBool()&&!report.value(QStringLiteral("release_verified")).toBool())){
        workshopInformation(this,title,warning);return;
    }
    QString result=tbIncomplete();
    if(report.value(QStringLiteral("complete")).toBool()&&!report.value(QStringLiteral("interrupted")).toBool()){
        result=report.value(QStringLiteral("rpm_rise_reached")).toBool()?
            tb("Hausse de 200 tr/min observée, libération et retour au ralenti confirmés.","200 rpm rise observed, release and idle return confirmed.","Anstieg um 200 U/min beobachtet, Freigabe und Leerlaufrückkehr bestätigt.","Aumento di 200 giri/min osservato, rilascio e ritorno al minimo confermati.","Subida de 200 rpm observada, liberación y retorno al ralentí confirmados.","Subida de 200 rpm observada, libertação e retorno ao ralenti confirmados.","Stijging van 200 rpm waargenomen, vrijgave en stationair bevestigd.","200rpm上昇、解除、アイドル復帰を確認。"):
            tb("Hausse de 200 tr/min non atteinte à la limite constructeur : contrôler le pas à pas et l'admission.","200 rpm rise not reached at manufacturer step limit: check stepper and intake.","200 U/min Anstieg an Herstellerschrittgrenze nicht erreicht: Schrittmotor und Ansaugung prüfen.","Aumento di 200 giri/min non raggiunto al limite passi: controllare motorino e aspirazione.","Subida de 200 rpm no alcanzada en límite de pasos: comprobar motor y admisión.","Subida de 200 rpm não atingida no limite de passos: verificar motor e admissão.","200 rpm stijging niet bereikt bij fabriekslimiet: controleer stappenmotor en inlaat.","メーカー上限で200rpm未達：ステッパーと吸気を点検。");
    }
    const QString numbers=QStringLiteral("\nRPM initial=%1 | max=%2 | Δ=%3 | n=%4")
        .arg(report.value(QStringLiteral("baseline_rpm"),QStringLiteral("--")).toString())
        .arg(report.value(QStringLiteral("peak_rpm"),QStringLiteral("--")).toString())
        .arg(report.value(QStringLiteral("rpm_rise"),QStringLiteral("--")).toString())
        .arg(report.value(QStringLiteral("active_samples")).toInt());
    const auto referenceVerdict=initialStepperReferenceVerdict(report,idleReference);
    const bool completeCycle=report.value(QStringLiteral("complete")).toBool()&&!report.value(QStringLiteral("interrupted")).toBool();
    workshopVerdict(QStringLiteral("2J"),8,!completeCycle||referenceVerdict==Verdict::Incomplete?WorkshopState::Incomplete:
        (!report.value(QStringLiteral("rpm_rise_reached")).toBool()||referenceVerdict==Verdict::Outside)?WorkshopState::Fault:WorkshopState::Conform,result+numbers);
    const auto initial=report.value(QStringLiteral("initial")).toMap();
    const QString position=referenceVerdict==Verdict::Incomplete?QStringLiteral("--"):QString::number(initial.value(QStringLiteral("idle_steps")).toDouble(),'f',1);
    const QString referenceStatus=referenceVerdict==Verdict::Within?
        tb("Position initiale dans la plage","Initial position within range","Anfangsposition im Bereich","Posizione iniziale nel campo","Posición inicial dentro del rango","Posição inicial na faixa","Beginpositie binnen bereik","初期位置は範囲内"):
        referenceVerdict==Verdict::Outside?
        tb("Position initiale hors plage","Initial position outside range","Anfangsposition außerhalb","Posizione iniziale fuori campo","Posición inicial fuera del rango","Posição inicial fora da faixa","Beginpositie buiten bereik","初期位置は範囲外"):tbIncomplete();
    const QString referenceDetails=QStringLiteral("\n%1 | %2 | IAC: %3 [%4–%5] — %6").arg(profileLabel,mileageLabel,position)
        .arg(idleReference.low).arg(idleReference.high).arg(referenceStatus);
    if(EcuCommunicationLog::currentPath()==origin)
        EcuCommunicationLog::note(QStringLiteral("DDBR5201 initial position reference (independent observation) ")+referenceDetails);
    workshopInformation(this,title,result+numbers+QStringLiteral("\n")+format(report.value(QStringLiteral("final")).toMap())+
        QStringLiteral("\n")+report.value(QStringLiteral("reason")).toString()+referenceDetails);
    // DDBR5201 CORRECTIVESERV -> DDBR9200. Only an observed failure after
    // confirmed release may offer the external circuit check.
    if(EcuCommunicationLog::currentPath()==origin&&
       report.value(QStringLiteral("complete")).toBool()&&
       !report.value(QStringLiteral("interrupted")).toBool()&&
       report.value(QStringLiteral("force_submitted")).toBool()&&
       report.value(QStringLiteral("release_verified")).toBool()&&
       report.contains(QStringLiteral("rpm_rise_reached"))&&
       !report.value(QStringLiteral("rpm_rise_reached")).toBool()){
        const auto circuitTitle=tb("Moteur pas-à-pas : circuit électrique","Stepper motor: electrical circuit","Schrittmotor: Stromkreis","Motorino passo-passo: circuito elettrico","Motor paso a paso: circuito eléctrico","Motor passo a passo: circuito elétrico","Stappenmotor: elektrisch circuit","ステッパーモーター：電気回路")+QStringLiteral(" — DDBR9200");
        const auto prompt=tb("Ouvrir le contrôle électrique DDBR9200 au multimètre ? Arrêter le moteur avant de poursuivre.","Open DDBR9200 electrical multimeter check? Stop the engine before continuing.","Elektrische Multimeterprüfung DDBR9200 öffnen? Vor dem Fortfahren Motor abstellen.","Aprire il controllo elettrico DDBR9200 con multimetro? Spegnere il motore prima di proseguire.","¿Abrir la comprobación eléctrica DDBR9200 con multímetro? Parar el motor antes de continuar.","Abrir a verificação elétrica DDBR9200 com multímetro? Desligar o motor antes de continuar.","Elektrische multimetercontrole DDBR9200 openen? Zet de motor uit voordat u doorgaat.","DDBR9200の電気回路点検を開きますか？続行前にエンジンを停止してください。");
        if(QMessageBox::question(this,circuitTitle,prompt,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes)
            runTestBookStepperCircuit(this,circuitTitle,origin);
    }
}
