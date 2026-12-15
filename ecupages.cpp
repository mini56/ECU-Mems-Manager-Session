#include <QApplication>
#include "applicationvisualstyle.h"
#include "settingspage.h"
#include <QCoreApplication>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QClipboard>
#include <QSettings>
#include <QLabel>
#include <QLCDNumber>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QInputDialog>
#include <QJsonDocument>
#include "ecucommunicationlog.h"
#include <QSizePolicy>
#include <QFontMetrics>
#include <QPainterPath>
#include <QPainter>
#include <QtMath>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QProgressBar>
#include <QSlider>
#include <QTabWidget>
#include <QTimer>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWidget>
#include "i18n.h"
#include "mainwindow.h"
#include "memsinterface.h"
#include <QScrollArea>
#include "ecupages.h"
#include "mems218_tests.h"
#include "memsextendeddtc_presentation.h"
#include "mems16na_presentation.h"
#include "mems16na_received.h"
#include "mems_partial_state.h"
#include "mems_structured_sample_qt.h"
#include "mems2jprotocol.h"
#include "mems2jfaultpresentation.h"
#include "mems2jerrorhelp.h"
#include "tooltipbubblemanager.h"
#include "mems3protocol.h"
#include "mems220_presentation.h"
#include <QDateTime>
#include <qledindicator/qledindicator.h>

namespace {

static QFrame *card(QWidget *parent,const QString &name,const QString &title)
{
    QFrame *c=new QFrame(parent);
    c->setObjectName(name);
    c->setAttribute(Qt::WA_StyledBackground,true);
    c->setStyleSheet(QStringLiteral("#%1{background:#10161c;border:1px solid #29343e;border-radius:5px;}").arg(name));
    QVBoxLayout *v=new QVBoxLayout(c);
    v->setContentsMargins(14,12,14,14);
    v->setSpacing(8);
    QLabel *t=new QLabel(title,c);
    QFont f=t->font();f.setBold(true);f.setPointSizeF(9.5);t->setFont(f);
    t->setStyleSheet(QStringLiteral("color:#ff9828;background:transparent;border:0;"));
    v->addWidget(t);
    QFrame *line=new QFrame(c);line->setFrameShape(QFrame::HLine);line->setStyleSheet(QStringLiteral("background:#29343e;border:0;max-height:1px;"));v->addWidget(line);
    return c;
}

static QFrame *existingHeader(QWidget *page)
{
    if(!page)return nullptr;
    for(QFrame *f:page->findChildren<QFrame*>(QString(),Qt::FindDirectChildrenOnly))
        if(f->objectName().startsWith(QStringLiteral("uiRebuildHero_"))) return f;
    return nullptr;
}

static void clearLayout(QLayout *layout)
{
    if(!layout)return;
    while(QLayoutItem *it=layout->takeAt(0)){
        if(it->layout()) clearLayout(it->layout());
        delete it;
    }
}

static void beginPage(QWidget *page,QVBoxLayout *&root)
{
    QFrame *header=existingHeader(page);
    QLayout *old=page->layout();
    if(old){clearLayout(old);delete old;}
    root=new QVBoxLayout(page);
    root->setContentsMargins(15,12,15,12);
    root->setSpacing(10);
    if(header){header->show();root->addWidget(header);}
    for(QWidget *w:page->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)){
        if(w!=header)w->hide();
    }
}

static QWidget *pageFor(QWidget *window,const QString &name)
{
    return window?window->findChild<QWidget*>(name):nullptr;
}

static void prepWidget(QWidget *w)
{
    if(!w)return;
    w->setMinimumSize(0,0);
    w->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
    w->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
    w->show();
}

static void removeFromCurrentLayout(QWidget *w)
{
    if(!w) return;
    QWidget *p=w->parentWidget();
    if(p && p->layout()) p->layout()->removeWidget(w);
}

static void moveWidget(QWidget *w,QWidget *parent)
{
    if(!w || !parent) return;
    removeFromCurrentLayout(w);
    w->setParent(parent);
    w->show();
}

static QLabel *cardTitle(QFrame *card)
{
    if(!card) return nullptr;
    const QList<QLabel*> labels=card->findChildren<QLabel*>(QString(),Qt::FindDirectChildrenOnly);
    for(QLabel *l:labels)
        if(l && l->styleSheet().contains(QStringLiteral("#ff9828")))
            return l;
    return labels.isEmpty()?nullptr:labels.first();
}

static void putButtonInTitleBar(QFrame *card,QPushButton *button)
{
    if(!card || !button) return;
    QVBoxLayout *v=qobject_cast<QVBoxLayout*>(card->layout());
    QLabel *title=cardTitle(card);
    if(!v || !title) return;

    v->removeWidget(title);
    removeFromCurrentLayout(button);
    button->setParent(card);
    // Both existing clear buttons only: avoid clipping after the BUILD132
    // readability font increase, and use the program's orange on black.
    QFont buttonFont=button->font();
    if(buttonFont.pointSizeF()>0 && buttonFont.pointSizeF()<9.8)
        buttonFont.setPointSizeF(9.8);
    buttonFont.setBold(true);
    button->setFont(buttonFont);
    const int fullTextWidth=QFontMetrics(buttonFont).horizontalAdvance(button->text())+34;
    button->setMinimumWidth(qBound(220,fullTextWidth,400));
    button->setMaximumWidth(qBound(220,fullTextWidth,400));
    button->setMinimumHeight(36);
    button->setMaximumHeight(36);
    button->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    button->setStyleSheet(QStringLiteral(
        "QPushButton{background:#090e13;color:#ff9828;"
        "border:1px solid #ff9828;border-radius:4px;"
        "padding:4px 10px;font-weight:700;}"
        "QPushButton:disabled{background:#090e13;color:#ff9828;"
        "border:1px solid #ff9828;}"
        "QPushButton:hover:enabled{background:#19130a;}"));
    button->show();

    QGridLayout *head=new QGridLayout;
    head->setContentsMargins(0,0,0,0);
    head->setHorizontalSpacing(8);
    head->setColumnStretch(0,1);
    head->setColumnStretch(1,0);
    head->setColumnStretch(2,1);
    head->addWidget(title,0,0,Qt::AlignLeft|Qt::AlignVCenter);
    head->addWidget(button,0,1,Qt::AlignCenter);
    v->insertLayout(0,head);
}

class SystemStatePreview : public QWidget
{
public:
    explicit SystemStatePreview(MainWindow *window,QObject *source,QWidget *parent=nullptr)
        : QWidget(parent),m_window(window),m_source(source)
    {
        setMinimumWidth(150);
        setMaximumWidth(210);
        setMinimumHeight(135);
        setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Expanding);
        setAttribute(Qt::WA_TransparentForMouseEvents,true);

        QTimer *refresh=new QTimer(this);
        refresh->setInterval(500);
        QObject::connect(refresh,&QTimer::timeout,this,[this](){update();});
        refresh->start();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing,true);
        p.setRenderHint(QPainter::TextAntialiasing,true);
        const bool darkTheme=qApp && qApp->property("ecuDarkTheme").toBool();

        const QRectF outer=QRectF(rect()).adjusted(.5,.5,-.5,-.5);
        p.setPen(QPen(darkTheme?QColor("#34414a"):QColor("#c4cdd5"),1.0));
        p.setBrush(darkTheme?QColor("#0c1217"):QColor("#ffffff"));
        p.drawRoundedRect(outer,5,5);

        QFont f=p.font();
        f.setBold(true);
        f.setPointSizeF(8.2);
        p.setFont(f);
        p.setPen(darkTheme?QColor("#edf2f4"):QColor("#101820"));
        p.drawText(QRectF(6,5,qMax(0,width()-12),18),Qt::AlignCenter,I18n::text(7149));

        p.setPen(QPen(darkTheme?QColor("#27333b"):QColor("#cbd5de"),1.0));
        p.drawLine(QPointF(8,25),QPointF(qMax(8,width()-8),25));

        // Same source, rule, colours and translated states as the Overview card.
        const bool fault=m_source?m_source->property("checked").toBool():false;
        const bool disconnected=m_window&&m_window->isEcuDisconnected();
        const bool unavailable=m_source&&m_source->property("session261Unavailable").toBool();
        const QColor state=(disconnected||unavailable)?QColor("#ff9828"):(fault?QColor("#ff4b3b"):QColor("#6bdd45"));

        const bool compact=objectName()==QStringLiteral("actuatorSystemState")||
                           objectName()==QStringLiteral("errors2JSystemState");
        const QPointF c(compact?width()*0.22:width()/2.0,compact?height()*0.64:height()*0.48);
        const qreal rr=compact?qMin(27.0,height()*0.26):qMin(width()*0.19,height()*0.16);
        QPainterPath shield;
        shield.moveTo(c.x(),c.y()-rr);
        shield.lineTo(c.x()+rr*.75,c.y()-rr*.65);
        shield.lineTo(c.x()+rr*.62,c.y()+rr*.28);
        shield.quadTo(c.x(),c.y()+rr,c.x()-rr*.62,c.y()+rr*.28);
        shield.lineTo(c.x()-rr*.75,c.y()-rr*.65);
        shield.closeSubpath();
        p.setPen(QPen(state,2.4));
        p.setBrush(Qt::NoBrush);
        p.drawPath(shield);

        if(!unavailable&&(!fault||disconnected)) {
            p.setPen(QPen(state,2.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            p.drawLine(QPointF(c.x()-rr*.40,c.y()+rr*.04),
                       QPointF(c.x()-rr*.12,c.y()+rr*.32));
            p.drawLine(QPointF(c.x()-rr*.12,c.y()+rr*.32),
                       QPointF(c.x()+rr*.50,c.y()-rr*.40));
        }

        QFont stateFont=p.font();
        stateFont.setBold(true);
        stateFont.setPointSizeF(compact?10.0:7.8);
        p.setFont(stateFont);
        p.setPen(state);
        p.drawText(compact?QRectF(width()*0.39,27,width()*0.59-8,19):QRectF(8,height()*0.67,qMax(0,width()-16),24),
                   Qt::AlignCenter,disconnected?I18n::disconnectedStatus():unavailable?I18n::text(29048):(fault?I18n::text(7144):I18n::text(7143)));

        QFont sub=p.font();
        sub.setBold(false);
        sub.setPointSizeF(compact?9.0:6.2);
        p.setFont(sub);
        p.setPen(darkTheme?QColor("#8d99a3"):QColor("#485767"));
        p.drawText(compact?QRectF(width()*0.39,46,width()*0.59-8,qMax(0,height()-48)):QRectF(8,qMax(30,height()-38),qMax(0,width()-16),30),
                   Qt::AlignCenter|Qt::TextWordWrap,I18n::text(7145));
    }

private:
    MainWindow *m_window=nullptr;
    QObject *m_source=nullptr;
};

static constexpr int kErrorLedSize=22;

static QLedIndicator *additionalLed(QWidget *parent,const QString &name,bool state=false)
{
    auto *led=new QLedIndicator(parent);
    led->setObjectName(name);led->setCheckable(true);led->setChecked(false);
    led->setAttribute(Qt::WA_TransparentForMouseEvents,true);led->setFocusPolicy(Qt::NoFocus);
    led->setFixedSize(kErrorLedSize,kErrorLedSize);
    led->setOnColor1(state?QColor("#6bdd45"):QColor(255,0,0));
    led->setOnColor2(state?QColor("#348a22"):QColor(176,0,2));
    led->setOffColor1(QColor(20,0,0));
    led->setOffColor2(QColor(90,0,2));
    return led;
}
// Group only the explicitly authorized MEMS 2J DTC rows. Keep the
// existing cards, LED style, register panel and independent live signals.
// The presenter must not use the changing diagnostic label as a help heading.
static void set2JErrorHelp(QLabel *label,const QString &title,const QString &help)
{
    if(label->property("session2JErrorHelpTitle").toString()!=title)
        label->setProperty("session2JErrorHelpTitle",title);
    if(label->toolTip()!=help)label->setToolTip(help);
}
static QString fault2JComponentTitle(const QList<Mems2JProtocol::FaultBitObservation> &bits)
{
    return bits.isEmpty()?QString():Mems2JFaultPresentation::label(QString::fromUtf8(bits.first().bit.text)).section(QStringLiteral(" : "),0,0);
}
static QWidget *build2JFaultPanel(QWidget *parent)
{
    auto *panel=new QWidget(parent);
    panel->setObjectName(QStringLiteral("errors2JStored"));
    auto *grid=new QGridLayout(panel);
    grid->setContentsMargins(0,0,0,0);
    grid->setHorizontalSpacing(8);grid->setVerticalSpacing(3);
    const auto components=Mems2JProtocol::faultComponents(QByteArray());
    QStringList order;
    for(const auto &bit:Mems2JProtocol::faultBitLabels()){
        const QString id=Mems2JProtocol::faultComponentId(bit);
        if(!order.contains(id))order<<id;
    }
    const int columns=3;
    const int rows=(order.size()+columns-1)/columns;
    for(int i=0;i<order.size();++i){
        const auto id=order.at(i);
        const auto bits=components.value(id);
        auto *led=additionalLed(panel,QStringLiteral("errors2JComponentLed_")+id);
        led->setProperty("session261Unavailable",true);
        auto *label=new QLabel(fault2JComponentTitle(bits)+QStringLiteral(" : --"),panel);
        label->setObjectName(QStringLiteral("errors2JComponentLabel_")+id);
        label->setWordWrap(true);label->setMinimumWidth(0);
        label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        label->setProperty("helpBubbleLeft",true);
        set2JErrorHelp(label,fault2JComponentTitle(bits),Mems2JErrorHelp::component(id));
        const int row=i%rows,col=2*(i/rows);
        grid->addWidget(led,row,col,Qt::AlignCenter);
        grid->addWidget(label,row,col+1);
        grid->setColumnStretch(col+1,1);
        grid->setRowMinimumHeight(row,kErrorLedSize);
    }
    // Keep the 2J card inside its viewport even with lengthy live fault labels.
    grid->setSizeConstraint(QLayout::SetMinimumSize);
    auto *scroll=new QScrollArea(parent);
    scroll->setObjectName(QStringLiteral("errors2JStoredScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumSize(100,72);
    scroll->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    scroll->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    scroll->setWidget(panel);
    TooltipBubbleManager::refreshSubtree(panel);
    panel->hide();
    scroll->hide();
    return scroll;
}
struct Error2JGroup {int offset,length;const char *key;};
static const Error2JGroup kError2JGroups[]={
    {2,4,"analog_low_log"},{6,4,"analog_high_log"},{10,4,"analog_current"},
    {14,4,""},{18,4,"drive_log"},{22,2,""},{24,2,"sensor_log"},
    {26,1,"deduced_current"},{27,1,"deduced_log"}
};
// The existing 23/63 diagnostic observations are a fixed catalogue, not DTCs.
struct Error2JSupplementGroup { const char *title; };
static const Error2JSupplementGroup kError2JSupplementGroups[]={
    {"Lambda — 23/63"},{"Secours capteurs — 23/63"},
    {"Démarrage et synchronisation — 23/63"},
    {"Communication interne ECU — 23/63"},{"Avertissements de sauvegarde — 23/63"}
};
static QList<MemsStructuredSample::ComplementaryLambda2JFault> error2JSupplementRows(
    int group,const QVariantMap &values,qint64 now,bool offline)
{
    switch(group){
    case 0:return MemsStructuredSample::complementaryLambda2JFaults(values,now,offline);
    case 1:return MemsStructuredSample::complementaryBackup2JStates(values,now,offline);
    case 2:return MemsStructuredSample::complementaryEngine2JStates(values,now,offline);
    case 3:return MemsStructuredSample::complementaryCommunication2JStates(values,now,offline);
    case 4:return MemsStructuredSample::complementaryStorage2JStates(values,now,offline);
    default:return {};
    }
}
static QWidget *build2JSupplementPanel(QWidget *parent)
{
    auto *scroll=new QScrollArea(parent);
    scroll->setObjectName(QStringLiteral("errors2JSupplementScroll"));
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumSize(120,72);
    scroll->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    scroll->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    auto *body=new QWidget;
    auto *layout=new QVBoxLayout(body);
    layout->setContentsMargins(8,4,8,4);layout->setSpacing(3);
    for(int group=0;group<5;++group){
        auto *heading=new QLabel(body);
        heading->setObjectName(QStringLiteral("errors2JSupplementHeading%1").arg(group));
        heading->setText(I18n::mems2JAdditionalText(QString::fromUtf8(kError2JSupplementGroups[group].title)));
        heading->setStyleSheet(QStringLiteral("font-weight:600;"));
        heading->setFixedHeight(24);
        layout->addWidget(heading);
        for(const auto &row:error2JSupplementRows(group,QVariantMap{},0,true)){
            auto *line=new QWidget(body);
            auto *lineLayout=new QHBoxLayout(line);
            lineLayout->setContentsMargins(0,0,0,0);lineLayout->setSpacing(8);
            line->setFixedHeight(28);
            // All indicators in the 2J error lists are red or unlit.
            auto *led=additionalLed(line,QStringLiteral("errors2JSupplementLed_")+row.key);
            led->setProperty("session261Unavailable",true);
            auto *label=new QLabel(line);
            label->setObjectName(QStringLiteral("errors2JSupplementLabel_")+row.key);
            label->setMinimumWidth(0);
            label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
            label->setProperty("helpBubbleLeft",true);
            auto *status=new QLabel(QStringLiteral("--"),line);
            status->setObjectName(QStringLiteral("errors2JSupplementValue_")+row.key);
            status->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
            status->setFixedWidth(64);
            const QString title=I18n::mems2JAdditionalLabel(row.key,row.label);
            label->setText(title);
            set2JErrorHelp(label,title,Mems2JRowHelp::text(row.key));
            lineLayout->addWidget(led);lineLayout->addWidget(label,1);lineLayout->addWidget(status);
            layout->addWidget(line);
        }
    }
    layout->addStretch(1);
    layout->setSizeConstraint(QLayout::SetMinimumSize);
    scroll->setWidget(body);
    TooltipBubbleManager::refreshSubtree(body);
    return scroll;
}
static void update2JSupplementPanel(QMainWindow *window,const QVariantMap *values,bool offline)
{
    const QVariantMap empty;
    const auto &sample=values?*values:empty;
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    // Build the catalogue with the existing offline path; look up the live
    // observations separately. Absent, invalid or stale values remain --.
    for(int group=0;group<5;++group){
        if(auto *heading=window->findChild<QLabel*>(QStringLiteral("errors2JSupplementHeading%1").arg(group))){
            const auto title=I18n::mems2JAdditionalText(QString::fromUtf8(kError2JSupplementGroups[group].title));
            if(heading->text()!=title)heading->setText(title);
        }
        const auto live=error2JSupplementRows(group,sample,now,offline);
        for(const auto &row:error2JSupplementRows(group,empty,0,true)){
            bool known=false,asserted=false;
            for(const auto &observation:live)if(observation.key==row.key){
                known=observation.current;asserted=known&&observation.asserted;break;
            }
            if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("errors2JSupplementLed_")+row.key)){
                if(led->property("session261Unavailable").toBool()!=!known){
                    led->setProperty("session261Unavailable",!known);led->update();
                }
                // The text still reports the actual observed boolean. Normal
                // states (including fitment, valid cam signal and idle suspension)
                // never light an error lamp. Active fallback is an anomaly,
                // without promoting it to an inferred ECU DTC.
                const bool anomaly=Mems2JRowHelp::explicitFaultFlag(row.key)||
                    row.key==QStringLiteral("map_backup_active")||row.key==QStringLiteral("intake_air_backup_active");
                const bool lit=known&&asserted&&anomaly;
                if(led->isChecked()!=lit)led->setChecked(lit);
            }
            if(auto *label=window->findChild<QLabel*>(QStringLiteral("errors2JSupplementLabel_")+row.key)){
                const auto title=I18n::mems2JAdditionalLabel(row.key,row.label);
                if(label->text()!=title)label->setText(title);
                set2JErrorHelp(label,title,Mems2JRowHelp::text(row.key));
            }
            if(auto *status=window->findChild<QLabel*>(QStringLiteral("errors2JSupplementValue_")+row.key)){
                const auto shown=known?I18n::text(asserted?29038:29039):QStringLiteral("--");
                if(status->text()!=shown)status->setText(shown);
            }
        }
    }
}
static QWidget *build2JGroups(QWidget *parent)
{
    auto *scroll=new QScrollArea(parent);
    scroll->setObjectName(QStringLiteral("errors2JGroups"));
    scroll->setFrameShape(QFrame::StyledPanel);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumSize(120,72);
    scroll->setMaximumWidth(QWIDGETSIZE_MAX);
    scroll->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    scroll->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    auto *panel=new QWidget;
    auto *grid=new QGridLayout(panel);
    grid->setContentsMargins(10,4,10,4);grid->setHorizontalSpacing(8);grid->setVerticalSpacing(3);
    for(int i=0;i<9;++i){
        auto *led=additionalLed(panel,QStringLiteral("errors2JGroupLed%1").arg(i));
        led->setProperty("session261Unavailable",true);
        const QString title=Mems2JErrorHelp::groupTitle(i);
        auto *label=new QLabel(title+QStringLiteral(" : --"),panel);
        label->setMinimumWidth(0);
        label->setMinimumHeight(24);
        label->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        QSizePolicy policy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        label->setSizePolicy(policy);
        label->setObjectName(QStringLiteral("errors2JGroupLabel%1").arg(i));
        label->setWordWrap(true);label->setProperty("helpBubbleLeft",true);
        set2JErrorHelp(label,title,
            Mems2JErrorHelp::group(i,kError2JGroups[i].offset,kError2JGroups[i].length));
        grid->addWidget(led,i,0,Qt::AlignCenter);grid->addWidget(label,i,1);
        grid->setRowMinimumHeight(i,24);
        grid->setRowStretch(i,1);
    }
    auto *unassigned=new QLabel(panel);
    unassigned->setObjectName(QStringLiteral("errors2JUnassigned"));
    unassigned->setFixedHeight(24);
    grid->addWidget(unassigned,9,0,1,2);
    grid->setColumnStretch(1,1);
    grid->setSizeConstraint(QLayout::SetMinimumSize);
    scroll->setWidget(panel);
    TooltipBubbleManager::refreshSubtree(panel);
    scroll->hide();
    return scroll;
}
static void compactStoredPanel(QMainWindow *w,QFrame *top)
{
    if(!w || !top) return;
    QPushButton *clear=w->findChild<QPushButton*>(QStringLiteral("m_clearFaultsButton"));
    putButtonInTitleBar(top,clear);

    if(QLabel *duplicate=w->findChild<QLabel*>(QStringLiteral("m_faultCodesLabel")))
        duplicate->hide();

    QWidget *stored=w->findChild<QWidget*>(QStringLiteral("layoutWidget_3"));
    if(!stored)return;
    auto *g=qobject_cast<QGridLayout*>(stored->layout());
    if(!g)return;
    // Retain the original 24 widgets and all their ECU signal connections.
    // Every stored fault is a row of ONE grid, not a second compact panel.
    QWidget *leds[30]={};
    QLabel *labels[30]={};
    for(int i=0;i<24;++i){
        const int row=1+i%8,col=1+3*(i/8);
        auto *ledItem=g->itemAtPosition(row,col);
        auto *labelItem=g->itemAtPosition(row,col+1);
        leds[i]=ledItem?ledItem->widget():nullptr;
        labels[i]=labelItem?qobject_cast<QLabel*>(labelItem->widget()):nullptr;
        if(!leds[i]||!labels[i])return;
    }
    for(int i=0;i<6;++i){
        const unsigned bit=2u<<i;
        leds[24+i]=additionalLed(stored,QStringLiteral("extraDtc5Led%1").arg(bit));
        labels[24+i]=new QLabel(QStringLiteral("%1 - ").arg(25+i)+I18n::text(29245+i),stored);
        labels[24+i]->setObjectName(QStringLiteral("extraDtc5Label%1").arg(bit));
        labels[24+i]->setFont(labels[0]->font());
    }
    while(auto *item=g->takeAt(0))delete item;
    for(int row=0;row<g->rowCount();++row){g->setRowStretch(row,0);g->setRowMinimumHeight(row,0);}
    for(int col=0;col<g->columnCount();++col){g->setColumnStretch(col,0);g->setColumnMinimumWidth(col,0);}
    g->setContentsMargins(0,0,0,0);
    g->setHorizontalSpacing(8);g->setVerticalSpacing(3);
    for(int i=0;i<30;++i){
        const int row=i%10,col=2*(i/10);
        leds[i]->setFixedSize(kErrorLedSize,kErrorLedSize);
        leds[i]->setAttribute(Qt::WA_TransparentForMouseEvents,true);
        labels[i]->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        labels[i]->setWordWrap(true);
        labels[i]->setMinimumWidth(0);
        labels[i]->setMaximumWidth(QWIDGETSIZE_MAX);
        labels[i]->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        g->addWidget(leds[i],row,col,Qt::AlignCenter);
        g->addWidget(labels[i],row,col+1);
        g->setRowStretch(row,1);g->setRowMinimumHeight(row,kErrorLedSize);
        g->setColumnStretch(col+1,1);
        leds[i]->show();labels[i]->show();
    }

}

static void addLed(QGridLayout *grid,QWidget *led,QWidget *parent,int row,int col)
{
    if(!grid || !led || !parent) return;
    moveWidget(led,parent);
    led->setFixedSize(kErrorLedSize,kErrorLedSize);
    grid->addWidget(led,row,col,Qt::AlignHCenter|Qt::AlignVCenter);
}

static void addLeftHelpLabel(QGridLayout *grid,QLabel *label,QWidget *parent,int row,int col)
{
    if(!grid || !label || !parent) return;
    moveWidget(label,parent);
    label->setMinimumWidth(0);
    label->setMaximumWidth(QWIDGETSIZE_MAX);
    label->setMinimumHeight(24);
    label->setMaximumHeight(QWIDGETSIZE_MAX);
    label->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
    label->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
    label->setProperty("helpBubbleLeft",true);
    grid->setRowMinimumHeight(row,24);
    grid->addWidget(label,row,col);
}

// Six permanent group indicators: received byte and existing fault interpretation.
static QString dtcGroupHelp(unsigned group)
{
    return Mems16Na::dtcDocumentation(static_cast<Mems16Na::Group>(group));
}

static void addDtcGroupBlock(QWidget *signalPanel,QGridLayout *grid)
{
    auto *block=new QFrame(signalPanel);
    block->setObjectName(QStringLiteral("errorsDtcGroups"));
    block->setFrameShape(QFrame::StyledPanel);
    block->setMinimumWidth(180);
    block->setMaximumWidth(340);
    block->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Expanding);
    auto *rows=new QGridLayout(block);
    rows->setContentsMargins(10,4,10,4);
    rows->setHorizontalSpacing(8);rows->setVerticalSpacing(3);
    const int keys[]={5161,5165,5022,5056,5067,5082};
    for(unsigned group=0;group<=5;++group){
        auto *led=additionalLed(block,QStringLiteral("errorsDtcGroupLed%1").arg(group));
        led->setProperty("session261Unavailable",true);
        auto *label=new QLabel(I18n::text(keys[group])+QStringLiteral(" : --"),block);
        label->setObjectName(QStringLiteral("errorsDtcGroupLabel%1").arg(group));
        label->setToolTip(dtcGroupHelp(group)+QStringLiteral("\n")+I18n::text(29048));
        addLed(rows,led,block,int(group),0);
        addLeftHelpLabel(rows,label,block,int(group),1);
        rows->setRowStretch(int(group),1);
    }
    rows->setColumnStretch(1,1);
    grid->addWidget(block,0,3,8,1);
    grid->setColumnStretch(3,1);
}

// Additional observations, leaving the original live and stored grids intact.
static const int kErrorDetailKeys[]={5063,29241,29244,29242,29243,5149,5040,29023,29022,29028,2972901,2972903};
static void addErrorDetails(QFrame *bottom,QVBoxLayout *layout)
{
    auto *panel=new QFrame(bottom);
    panel->setObjectName(QStringLiteral("errorsReceivedDetails"));
    auto *g=new QGridLayout(panel);
    g->setContentsMargins(0,2,0,2);g->setHorizontalSpacing(8);g->setVerticalSpacing(2);
    for(int i=0;i<12;++i){
        auto *cell=new QWidget(panel);
        auto *row=new QHBoxLayout(cell);row->setContentsMargins(0,0,0,0);row->setSpacing(4);
        if(i==3||i==4){
            auto *led=additionalLed(cell,QStringLiteral("errorsDetailLed%1").arg(i));
            led->setProperty("session261Unavailable",true);row->addWidget(led);
        }
        if(i==1||i==2||i==5||i==6||i==7||i==9){
            auto *led=additionalLed(cell,QStringLiteral("errors2JStateLed%1").arg(i));
            led->setProperty("session261Unavailable",true);
            row->addWidget(led);led->hide();
        }
        auto *label=new QLabel(I18n::text(kErrorDetailKeys[i])+QStringLiteral(" : --"),cell);
        label->setObjectName(QStringLiteral("errorsDetail%1").arg(i));
        label->setWordWrap(true);label->setProperty("helpBubbleLeft",true);
        label->setToolTip(I18n::text(kErrorDetailKeys[i])+QStringLiteral("\n")+I18n::text(29048));
        row->addWidget(label,1);
        g->addWidget(cell,i/3,i%3);
    }
    for(int c=0;c<3;++c)g->setColumnStretch(c,1);
    layout->addWidget(panel);
    auto *faultList=new QPlainTextEdit(bottom);
    faultList->setObjectName(QStringLiteral("errorsStructuredFaultList"));
    faultList->setReadOnly(true);faultList->setMinimumHeight(60);faultList->setMaximumHeight(100);
    layout->addWidget(faultList);faultList->hide();
}

static void rebuildLivePanel(QMainWindow *w,QFrame *bottom)
{
    if(!w || !bottom) return;

    QPushButton *clear=w->findChild<QPushButton*>(QStringLiteral("m_clearRecordedAnomalies"));
    putButtonInTitleBar(bottom,clear);

    QWidget *oldLive=w->findChild<QWidget*>(QStringLiteral("layoutWidget_9"));
    QVBoxLayout *bv=qobject_cast<QVBoxLayout*>(bottom->layout());
    if(!bv) return;
    if(oldLive) {
        bv->removeWidget(oldLive);
        oldLive->hide();
    }

    QFrame *signalPanel=new QFrame(bottom);
    signalPanel->setObjectName(QStringLiteral("errorsCompactSignals"));
    signalPanel->setAttribute(Qt::WA_StyledBackground,true);
    signalPanel->setStyleSheet(QStringLiteral("#errorsCompactSignals{background:#0b1116;border:1px solid #27323b;border-radius:4px;}"));
    signalPanel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    QVBoxLayout *sv=new QVBoxLayout(signalPanel);
    sv->setContentsMargins(10,7,10,8);
    sv->setSpacing(2);

    QGridLayout *grid=new QGridLayout;
    grid->setContentsMargins(0,0,0,0);
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(3);
    grid->setColumnMinimumWidth(0,82);
    grid->setColumnMinimumWidth(1,96);
    grid->setColumnStretch(0,0);
    grid->setColumnStretch(1,0);
    grid->setColumnStretch(2,1);

    // Row 0: RPM/crankshaft signal.  It deliberately shares the exact same
    // columns as the anomaly rows so its HELP bubble aligns with all others.
    addLed(grid,w->findChild<QWidget*>(QStringLiteral("m_RPMSensor")),signalPanel,0,0);
    addLeftHelpLabel(grid,w->findChild<QLabel*>(QStringLiteral("m_RPMSensorLabel")),signalPanel,0,2);

    // Row 1: column headings.
    QLabel *liveHead=w->findChild<QLabel*>(QStringLiteral("m_faultCodesLabel2"));
    QLabel *recordedHead=w->findChild<QLabel*>(QStringLiteral("m_faultCodesLabel3"));
    QLabel *anomHead=w->findChild<QLabel*>(QStringLiteral("m_faultCodesLabel4"));
    if(liveHead) {
        moveWidget(liveHead,signalPanel);
        liveHead->setAlignment(Qt::AlignCenter);
        grid->addWidget(liveHead,1,0,Qt::AlignCenter);
    }
    if(recordedHead) {
        moveWidget(recordedHead,signalPanel);
        recordedHead->setText(I18n::text(1015));
        recordedHead->setAlignment(Qt::AlignCenter);
        grid->addWidget(recordedHead,1,1,Qt::AlignCenter);
    }
    addLeftHelpLabel(grid,anomHead,signalPanel,1,2);

    struct LiveRow { const char *live; const char *recorded; const char *label; };
    const LiveRow rows[]={
        {"m_LambdaSensor",nullptr,"m_LambdaSensorLabel"},
        {"m_LambdaMax","m_LambdaMaxOnce","m_LambdaMaxLabel"},
        {"m_LambdaMin","m_LambdaMinOnce","m_LambdaMinLabel"},
        {"m_IACMin","m_IACMinOnce","m_IACMinLabel"},
        {"m_JackCount",nullptr,"m_JackCountLabel"}
    };

    for(int i=0;i<5;i++) {
        const int row=i+2;
        addLed(grid,w->findChild<QWidget*>(QString::fromLatin1(rows[i].live)),signalPanel,row,0);
        if(rows[i].recorded)
            addLed(grid,w->findChild<QWidget*>(QString::fromLatin1(rows[i].recorded)),signalPanel,row,1);
        addLeftHelpLabel(grid,w->findChild<QLabel*>(QString::fromLatin1(rows[i].label)),signalPanel,row,2);
    }
    auto *syncLed=additionalLed(signalPanel,QStringLiteral("extraDtc3TeethLed"),true);
    auto *syncLabel=new QLabel(I18n::text(29240),signalPanel);
    syncLabel->setObjectName(QStringLiteral("extraDtc3TeethLabel"));
    syncLabel->setWordWrap(true);
    if(auto *reference=w->findChild<QLabel*>(QStringLiteral("m_RPMSensorLabel")))
        syncLabel->setFont(reference->font());
    // Same grid, same dimensions, same reserved help column as the existing
    // live indicators. No extra offset when the help icon is absent.
    syncLabel->setContentsMargins(30,0,0,0);
    addLed(grid,syncLed,signalPanel,7,0);
    addLeftHelpLabel(grid,syncLabel,signalPanel,7,2);
    // Preserve the original counter indicator and its position. A confirmed
    // alert condition is required before activating it.
    addDtcGroupBlock(signalPanel,grid);
    sv->addLayout(grid,1);

    // The lower signal panel must not contain a separator below the RPM row.
    // The title-bar separator belongs to errorsLive (the parent card), so it
    // is not affected here.
    const QList<QFrame*> panelFrames=signalPanel->findChildren<QFrame*>(QString(),Qt::FindDirectChildrenOnly);
    for(QFrame *line:panelFrames)
        if(line && line!=signalPanel && line->frameShape()==QFrame::HLine)
            line->hide();

    QObject *sys=w->findChild<QObject*>(QStringLiteral("m_engine_error"));
    SystemStatePreview *preview=new SystemStatePreview(qobject_cast<MainWindow*>(w),sys,bottom);
    preview->setObjectName(QStringLiteral("errorsLegacySystemState"));
    preview->setMinimumWidth(190);preview->setMaximumWidth(220);

    QHBoxLayout *body=new QHBoxLayout;
    body->setContentsMargins(0,0,0,0);
    body->setSpacing(8);
    body->setObjectName(QStringLiteral("errorsLiveBody"));
    body->addWidget(signalPanel,1);
    // 2J only: complementary fixed rows at left, named DTCs at right.
    // No repeated plain-text DTC list or changing row order.
    auto *details2J=new QFrame(bottom);
    details2J->setObjectName(QStringLiteral("errors2JDetailedFaults"));
    details2J->setFrameShape(QFrame::StyledPanel);
    details2J->setMinimumSize(120,72);
    details2J->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    auto *detailLayout=new QVBoxLayout(details2J);
    detailLayout->setContentsMargins(0,0,0,0);
    detailLayout->setSpacing(0);
    detailLayout->addWidget(build2JSupplementPanel(details2J),1);
    body->addWidget(details2J,1);
    details2J->hide();
    body->addWidget(build2JGroups(bottom),0);
    body->addWidget(preview,0);
    bv->addLayout(body,1);
    addErrorDetails(bottom,bv);
    // A separate compact preview uses the same lamp, with no change to legacy geometry.
    auto *compact=new SystemStatePreview(qobject_cast<MainWindow*>(w),sys,bottom);
    compact->setObjectName(QStringLiteral("errors2JSystemState"));
    compact->setMinimumSize(200,64);
    compact->setMaximumSize(QWIDGETSIZE_MAX,64);
    compact->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    bv->addWidget(compact);
    compact->hide();
}

static void rebalanceErrorsHeight(QFrame *top,QFrame *bottom)
{
    if(!top || !bottom) return;
    QWidget *page=top->parentWidget();
    QVBoxLayout *root=page?qobject_cast<QVBoxLayout*>(page->layout()):nullptr;
    if(!root) return;
    const int topIndex=root->indexOf(top);
    const int bottomIndex=root->indexOf(bottom);
    if(topIndex>=0) root->setStretch(topIndex,7);
    if(bottomIndex>=0) root->setStretch(bottomIndex,5);
}

static void applyErrorsVisualPhaseOne(QMainWindow *w)
{
    if(!w || w->property("errorsVisualPhaseOne").toBool()) return;
    QFrame *top=w->findChild<QFrame*>(QStringLiteral("errorsStored"));
    QFrame *bottom=w->findChild<QFrame*>(QStringLiteral("errorsLive"));
    if(!top || !bottom) return;

    w->setProperty("errorsVisualPhaseOne",true);
    compactStoredPanel(w,top);
    if(auto *layout=qobject_cast<QVBoxLayout*>(top->layout()))
        layout->addWidget(build2JFaultPanel(top),1);
    rebuildLivePanel(w,bottom);
    rebalanceErrorsHeight(top,bottom);
}

static void composeErrors(QMainWindow *window)
{
    QWidget *page=pageFor(window,QStringLiteral("errors"));if(!page||page->property("majorPageRebuilt").toBool())return;page->setProperty("majorPageRebuilt",true);
    QWidget *stored=window->findChild<QWidget*>(QStringLiteral("layoutWidget_3"));
    QWidget *live=window->findChild<QWidget*>(QStringLiteral("layoutWidget_9"));
    if(stored)stored->setParent(page);if(live)live->setParent(page);
    QVBoxLayout *root=nullptr;beginPage(page,root);
    QFrame *top=card(page,QStringLiteral("errorsStored"),I18n::text(7136));
    if(stored){prepWidget(stored);stored->setParent(top);static_cast<QVBoxLayout*>(top->layout())->addWidget(stored,1);}root->addWidget(top,3);
    QFrame *bottom=card(page,QStringLiteral("errorsLive"),I18n::text(7137));
    if(live){prepWidget(live);live->setParent(bottom);static_cast<QVBoxLayout*>(bottom->layout())->addWidget(live,1);}root->addWidget(bottom,2);
}

// MEMS 2J has a different command protocol and different release semantics.
// Its controls are isolated inside the existing actuator card; the ROSCO
// controls retain their original labels, wiring and behaviour.
static QString discrete2JText(const char *fr,const char *en,const char *de,
    const char *it,const char *es,const char *pt,const char *nl,const char *ja)
{
    const QString lang=I18n::language();
    return QString::fromUtf8(lang=="fr"?fr:lang=="de"?de:lang=="it"?it:
        lang=="es"?es:lang=="pt"?pt:lang=="nl"?nl:lang=="ja"?ja:en);
}
static void refreshDiscrete2JButtons(QWidget *panel,MEMSInterface *worker)
{
    if(!panel||!worker)return;
    const auto token=panel->property("discreteToken").toULongLong();
    const int activeId=panel->property("discreteId").toInt();
    const bool live=panel->property("discreteConnected").toBool()&&worker->isConnected()&&
        worker->ecuFamily()==MemsEcuFamily::Mems2J;
    const bool ready=live&&worker->diagnosticMode()==MemsDiagnosticMode::Normal&&
        !token&&!panel->property("discreteRecovery").toBool();
    // Use the existing stepper controls; the central button is Stop only
    // while this panel owns a B2 token. Restore the original text afterwards.
    if(auto *window=panel->window()){
        const bool shown=panel->property("discreteShown").toBool();
        const bool active=live&&token&&activeId==0xb2;
        if(auto *move=window->findChild<QPushButton*>(QStringLiteral("m_moveIACButton"))){
            if(shown){
                move->setText(I18n::text(active?2971804:2972417));
                move->setProperty("iac2JStopPresentation",active);
                move->setEnabled(active||ready);
            }else if(move->property("iac2JStopPresentation").toBool()){
                move->setText(I18n::text(2972417));
                move->setProperty("iac2JStopPresentation",false);
            }
        }
        if(shown){
            for(const auto *name:{"m_IACMinusButton","m_IACPlusButton"})
                if(auto *button=window->findChild<QPushButton*>(QString::fromLatin1(name)))button->setEnabled(ready);
            if(auto *slider=window->findChild<QSlider*>(QStringLiteral("m_iacPositionSlider")))slider->setEnabled(ready);
        }
    }
    if(auto *duty=panel->findChild<QDoubleSpinBox*>(QStringLiteral("actuator2JPurgeDuty")))duty->setEnabled(ready);
    for(auto *button:panel->findChildren<QPushButton*>()){
        // Only controls with an assigned action can enter the live command path.
        if(!button->property("discreteAction").isValid()){
            button->setEnabled(false);
            continue;
        }
        const bool stop=button->property("discreteAction").toInt()==2;
        button->setEnabled(stop?(live&&token&&button->property("discreteId").toInt()==activeId):ready);
    }
}
static void buildDiscrete2JControls(QMainWindow *window,QWidget *page,QFrame *left)
{
    auto *main=qobject_cast<MainWindow*>(window);
    auto *worker=main?main->memsInterface():nullptr;
    if(!worker)return;
    auto *panel=new QWidget(left);
    panel->setObjectName(QStringLiteral("actuatorDiscrete2JControls"));
    auto *layout=new QVBoxLayout(panel);
    layout->setContentsMargins(6,4,6,4);
    layout->setSpacing(4);
    auto *grid=new QGridLayout;
    grid->setHorizontalSpacing(9);grid->setVerticalSpacing(2);
    panel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    auto *title=new QLabel(I18n::text(4002),panel);
    title->setAlignment(Qt::AlignCenter);
    title->setFixedHeight(title->fontMetrics().height()+10);
    layout->addWidget(title);
    auto *status=new QLabel(panel);
    status->setObjectName(QStringLiteral("actuatorDiscrete2JResult"));
    status->setWordWrap(true);
    struct Row { quint8 id; QString label; };
    const QList<Row> rows={
        {0xa1,discrete2JText("Pompe à carburant","Fuel pump","Kraftstoffpumpe","Pompa carburante","Bomba de combustible","Bomba de combustível","Brandstofpomp","燃料ポンプ")},
        {0xa3,discrete2JText("Relais de climatisation","A/C relay","Klimaanlagenrelais","Relè climatizzatore","Relé de climatización","Relé do ar condicionado","Aircorelais","エアコンリレー")},
        {0xa4,discrete2JText("Ventilateur radiateur","Radiator fan","Kühlerlüfter","Ventola radiatore","Ventilador del radiador","Ventoinha do radiador","Radiatorventilator","ラジエーターファン")},
        {0xa5,discrete2JText("Ventilateur auxiliaire","Auxiliary fan","Zusatzlüfter","Ventola ausiliaria","Ventilador auxiliar","Ventoinha auxiliar","Hulpventilator","補助ファン")},
        {0xa6,discrete2JText("Chauffage lambda","Lambda heater","Lambdasondenheizung","Riscaldatore lambda","Calefactor lambda","Aquecedor lambda","Lambdaverwarming","ラムダセンサーヒーター")},
        {0xa7,QStringLiteral("VIS / VVT 1")},
        {0xa8,QStringLiteral("VIS / VVT 2")},
        {0xa9,discrete2JText("Ventilateur compartiment moteur","Engine bay fan","Motorraumlüfter","Ventola vano motore","Ventilador del vano motor","Ventoinha do compartimento do motor","Motorruimteventilator","エンジンルームファン")},
        {0xb1,discrete2JText("Purge canister","Canister purge","Aktivkohlebehälter-Spülung","Spurgo canister","Purga del cánister","Purga do canister","Koolstoffilterspoeling","キャニスターパージ")}
    };
    int row=0;
    for(const auto &entry:rows){
        auto *label=new QLabel(entry.label,panel);
        label->setWordWrap(true);
        label->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        label->setMinimumHeight(26);
        grid->addWidget(label,row,0);
        const bool purge=entry.id==0xb1;
        QDoubleSpinBox *duty=nullptr;
        if(purge){
            duty=new QDoubleSpinBox(panel);
            duty->setObjectName(QStringLiteral("actuator2JPurgeDuty"));
            duty->setRange(0.0,100.0);duty->setDecimals(2);duty->setSingleStep(1.0);
            duty->setSuffix(QStringLiteral(" %"));duty->setValue(0.0);duty->setEnabled(false);
            grid->addWidget(duty,row,1);
        }
        for(int action=0;action<3;++action){
            if(purge&&action==1)continue;
            // Reuse the legacy vocabulary, keeping release distinct from forced OFF.
            const auto title=I18n::text(action==2?2971804:purge?4012:action==0?4009:4010);
            auto *button=new QPushButton(title,panel);
            button->setObjectName(QStringLiteral("discrete2J_%1_%2").arg(entry.id,2,16,QChar('0')).arg(action));
            button->setProperty("discreteId",int(entry.id));
            button->setProperty("discreteAction",action);
            button->setMinimumHeight(26);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
            button->setEnabled(false);
            grid->addWidget(button,row,purge&&action==0?2:action+1);
            QObject::connect(button,&QPushButton::clicked,panel,[panel,worker,status,window,entry,action,duty](){
                const auto token=panel->property("discreteToken").toULongLong();
                if(action==2){
                    if(token&&panel->property("discreteId").toInt()==entry.id)worker->cancel2JDiscreteTest(token);
                    return;
                }
                if(token||!panel->property("discreteConnected").toBool()||
                   panel->property("discreteRecovery").toBool()||!worker->isConnected()||
                   worker->ecuFamily()!=MemsEcuFamily::Mems2J)return;
                const auto epoch=panel->property("discreteEpoch").toULongLong();
                const int requestedDuty=duty?qRound(duty->value()*100.0):0;
                const auto precautions=discrete2JText(
                    "Véhicule immobilisé, moteur arrêté. Vérifiez le montage, l’absence de fuite, la sécurité des pièces mobiles et des circuits électriques. Prévoyez une coupure d’alimentation sûre en cas de perte de communication. Confirmez uniquement si ces précautions sont satisfaites. Le test est temporisé (1 s côté PC), puis demande le retour à la gestion normale. Vérifiez la sortie physiquement.",
                    "Immobilize the vehicle and stop the engine. Check the installation, leaks, moving parts and electrical safety. Have a safe power isolation method ready if communication is lost. Confirm only if these precautions are met. The test is timed (1 s on the PC), then requests return to normal control. Check the output physically.",
                    "Fahrzeug sichern, Motor abstellen. Einbau, Dichtheit, bewegliche Teile und elektrische Sicherheit prüfen. Bei Verbindungsverlust eine sichere Stromabschaltung bereithalten. Nur bei erfüllten Schutzmaßnahmen bestätigen. Testzeit am PC: 1 s, danach wird der Normalbetrieb angefordert. Ausgang physisch prüfen.",
                    "Immobilizzare il veicolo e spegnere il motore. Controllare montaggio, perdite, parti mobili e sicurezza elettrica. Predisporre un isolamento sicuro dell’alimentazione se si perde la comunicazione. Confermare solo se le precauzioni sono rispettate. Test temporizzato (1 s sul PC), poi viene richiesto il ritorno al controllo normale. Verificare fisicamente l’uscita.",
                    "Inmovilice el vehículo y pare el motor. Compruebe el montaje, fugas, piezas móviles y seguridad eléctrica. Prepare una desconexión segura de la alimentación si se pierde la comunicación. Confirme solo si cumple estas precauciones. Prueba temporizada (1 s en el PC), después se solicita el retorno al control normal. Compruebe físicamente la salida.",
                    "Imobilize o veículo e desligue o motor. Verifique a montagem, fugas, peças móveis e segurança elétrica. Prepare um corte seguro da alimentação se perder a comunicação. Confirme apenas se cumprir estas precauções. Teste temporizado (1 s no PC), depois é pedido o retorno ao controlo normal. Verifique fisicamente a saída.",
                    "Zet het voertuig vast en stop de motor. Controleer montage, lekkage, bewegende onderdelen en elektrische veiligheid. Zorg voor een veilige stroomonderbreking bij communicatieverlies. Bevestig alleen als aan deze voorwaarden is voldaan. Testtijd op de pc: 1 s, daarna wordt terugkeer naar normale regeling gevraagd. Controleer de uitgang fysiek.","車両を固定し、エンジンを停止してください。取り付け状態、漏れがないこと、可動部と電気回路の安全を確認してください。通信が失われた場合に安全に電源を遮断できるようにしてください。これらの条件を満たす場合のみ確認してください。テストはPC側で1秒間実行し、その後通常制御への復帰を要求します。出力を実際に確認してください。");
                if(QMessageBox::question(window,entry.label,precautions,QMessageBox::Yes|QMessageBox::No,
                    QMessageBox::No)!=QMessageBox::Yes)return;
                // The modal dialog can outlive a connection. Recheck admission.
                if(epoch!=panel->property("discreteEpoch").toULongLong()||
                    !panel->property("discreteConnected").toBool()||panel->property("discreteToken").toULongLong()||
                    panel->property("discreteRecovery").toBool())return;
                const auto accepted=duty?worker->request2JPurgeTest(requestedDuty,true):
                    worker->request2JDiscreteTest(entry.id,action==0,true);
                if(accepted){
                    panel->setProperty("discreteToken",QVariant::fromValue<qulonglong>(accepted));
                    panel->setProperty("discreteId",int(entry.id));
                    panel->setProperty("discreteLogPath",EcuCommunicationLog::currentPath());
                    status->setText(entry.label+(duty?QStringLiteral(" %1 %").arg(requestedDuty/100.0,0,'f',2):QString())+
                        QStringLiteral(" — ")+I18n::text(2972420));
                }else status->setText(I18n::text(2972423));
                refreshDiscrete2JButtons(panel,worker);
            });
        }
        ++row;
    }
    // Keep the existing three controls and geometry; connect each to the
    // same exclusive worker/token path used by other 2J action tests.
    const auto maintenance=[&](int labelKey,int buttonKey,const char *name,int span,quint8 id){
        auto *label=new QLabel(I18n::text(labelKey),panel);
        label->setWordWrap(true);
        label->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        auto *button=new QPushButton(I18n::text(buttonKey),panel);
        button->setObjectName(QString::fromLatin1(name));
        button->setMinimumHeight(26);
        button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        button->setEnabled(false);
        grid->addWidget(label,row,0);
        button->setProperty("discreteId",int(id));
        button->setProperty("discreteAction",3);
        grid->addWidget(button,row,1,1,span);
        QObject::connect(button,&QPushButton::clicked,panel,[panel,worker,status,window,button,id](){
            const auto ready=[&](){return panel->property("discreteConnected").toBool()&&
                !panel->property("discreteToken").toULongLong()&&!panel->property("discreteRecovery").toBool()&&
                worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J;};
            if(!ready())return;
            const auto epoch=panel->property("discreteEpoch").toULongLong();
            const bool global=id==Mems2JProtocol::globalActuatorReleaseId();
            int topology=0,channel=0;
            if(!global){
                bool ok=false;
                const auto prompt=discrete2JText("Montage vérifié : nombre de voies logiques d'injection","Verified installation: number of logical injection channels","Geprüfter Aufbau: Anzahl logischer Einspritzkanäle","Impianto verificato: numero di canali logici di iniezione","Montaje verificado: número de canales lógicos de inyección","Montagem verificada: número de canais lógicos de injeção","Gecontroleerde opstelling: aantal logische injectiekanalen","取り付け確認済み：論理噴射チャンネル数");
                const QStringList choices{QStringLiteral("4"),QStringLiteral("6")};
                const auto selected=QInputDialog::getItem(window,button->text(),prompt,choices,0,false,&ok);
                if(!ok||!ready()||epoch!=panel->property("discreteEpoch").toULongLong())return;
                topology=selected.toInt();
                const auto label=discrete2JText("Voie logique vérifiée (pas un numéro de cylindre)","Verified logical channel (not a cylinder number)","Geprüfter logischer Kanal (keine Zylindernummer)","Canale logico verificato (non numero cilindro)","Canal lógico verificado (no número de cilindro)","Canal lógico verificado (não número de cilindro)","Gecontroleerd logisch kanaal (geen cilindernummer)","確認済みの論理チャンネル（気筒番号ではありません）");
                channel=QInputDialog::getInt(window,button->text(),label,1,1,id==0xc1?topology/2:topology,1,&ok);
                if(!ok||!ready()||epoch!=panel->property("discreteEpoch").toULongLong())return;
            }
            const auto precautions=global?discrete2JText(
                "Demander le retour global à la gestion normale et fermer la session de diagnostic ? Ce n'est pas une coupure électrique.",
                "Request global return to normal control and close the diagnostic session? This is not electrical isolation.",
                "Globalen Normalbetrieb anfordern und Diagnosesitzung beenden? Keine elektrische Abschaltung.",
                "Richiedere il ritorno globale al controllo normale e chiudere la sessione diagnostica? Non è un isolamento elettrico.",
                "¿Solicitar el retorno global al control normal y cerrar la sesión de diagnóstico? No es aislamiento eléctrico.",
                "Solicitar o retorno global ao controlo normal e fechar a sessão de diagnóstico? Não é isolamento elétrico.",
                "Globale normale regeling aanvragen en diagnosesessie sluiten? Dit is geen elektrische uitschakeling.","全体を通常制御に戻し、診断セッションを終了しますか？ 電源の遮断ではありません。"):
                discrete2JText(
                "Moteur arrêté, véhicule immobilisé, montage et voie vérifiés. Utiliser une charge de test adaptée, alimentation carburant neutralisée, protection indépendante contre une activation prolongée et coupure électrique sûre. Un clic = une demande, sans répétition automatique. Confirmer ces conditions.",
                "Engine stopped, vehicle immobilised, verified circuit and channel. Use a suitable test load, disable fuel supply, use independent protection against prolonged activation and safe power isolation. One click = one request, no automatic retry. Confirm these conditions.",
                "Motor aus, Fahrzeug gesichert, Schaltung und Kanal geprüft. Geeignete Prüflast, Kraftstoffzufuhr deaktiviert, unabhängiger Schutz gegen Daueransteuerung und sichere Stromabschaltung. Ein Klick = eine Anfrage, keine Wiederholung. Bedingungen bestätigen.",
                "Motore spento, veicolo immobilizzato, circuito e canale verificati. Carico di prova adeguato, alimentazione carburante disattivata, protezione indipendente contro attivazione prolungata e isolamento sicuro. Una richiesta per clic, nessuna ripetizione. Confermare.",
                "Motor parado, vehículo inmovilizado, circuito y canal verificados. Carga de prueba adecuada, alimentación de combustible desactivada, protección independiente contra activación prolongada y corte eléctrico seguro. Una solicitud por clic, sin repetición. Confirmar.",
                "Motor parado, veículo imobilizado, circuito e canal verificados. Carga de teste adequada, alimentação de combustível desativada, proteção independente contra ativação prolongada e corte elétrico seguro. Um pedido por clique, sem repetição. Confirmar.",
                "Motor uit, voertuig vastgezet, circuit en kanaal gecontroleerd. Geschikte testbelasting, brandstoftoevoer uitgeschakeld, onafhankelijke bescherming tegen langdurige activering en veilige stroomonderbreking. Eén aanvraag per klik, geen herhaling. Bevestig.","エンジン停止、車両固定、取り付けとチャンネル確認済み。適切な試験負荷を使用し、燃料供給を停止し、長時間の作動に対する独立した保護と安全な電源遮断手段を用意してください。1クリックにつき1回の要求で、自動再送はありません。これらの条件を確認してください。");
            if(QMessageBox::question(window,button->text(),precautions,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(!ready()||epoch!=panel->property("discreteEpoch").toULongLong())return;
            const auto accepted=worker->request2JMaintenanceActuator(id,channel,topology,true);
            if(accepted){
                panel->setProperty("discreteToken",QVariant::fromValue<qulonglong>(accepted));
                panel->setProperty("discreteId",int(id));
                panel->setProperty("discreteLogPath",EcuCommunicationLog::currentPath());
                status->setText(button->text()+QStringLiteral(" — ")+I18n::text(2972420));
            }else status->setText(I18n::text(2972423));
            refreshDiscrete2JButtons(panel,worker);
        });
        ++row;
    };
    maintenance(4040,4041,"actuator2JInjectorPlaceholder",1,0xc2);
    maintenance(4042,4043,"actuator2JCoilPlaceholder",1,0xc1);
    maintenance(4044,2972418,"actuator2JResetPlaceholder",3,Mems2JProtocol::globalActuatorReleaseId());
    grid->setColumnStretch(0,2);
    for(int col=1;col<=3;++col)grid->setColumnStretch(col,1);
    // A single height for all 2J actuator controls, including the purge
    // spin box. Row stretching and wrapped labels must not shrink one button.
    panel->ensurePolished();
    const auto buttons=panel->findChildren<QPushButton*>();
    auto *purgeDuty=panel->findChild<QDoubleSpinBox*>(QStringLiteral("actuator2JPurgeDuty"));
    int controlHeight=qMax(28,2*panel->fontMetrics().lineSpacing()+4);
    for(auto *button:buttons){
        button->ensurePolished();
        controlHeight=qMax(controlHeight,button->sizeHint().height());
    }
    if(purgeDuty){
        purgeDuty->ensurePolished();
        controlHeight=qMax(controlHeight,purgeDuty->sizeHint().height());
    }
    for(auto *button:buttons)button->setFixedHeight(controlHeight);
    if(purgeDuty)purgeDuty->setFixedHeight(controlHeight);
    for(int i=0;i<row;++i){
        grid->setRowMinimumHeight(i,controlHeight);
        grid->setRowStretch(i,1);
    }
    layout->addLayout(grid,1);
    layout->addWidget(status);
    static_cast<QVBoxLayout*>(left->layout())->addWidget(panel,1);
    panel->hide();
    // Existing buttons only. The legacy MainWindow slots return immediately
    // on MEMS 2J; no ROSCO signal is emitted in parallel.
    const auto requestIac=[panel,worker,status,window](bool relative,int direction){
        if(!panel->property("discreteShown").toBool()||
           worker->ecuFamily()!=MemsEcuFamily::Mems2J||!worker->isConnected())return;
        const auto token=panel->property("discreteToken").toULongLong();
        if(token){
            if(!relative&&panel->property("discreteId").toInt()==0xb2)
                worker->cancel2JDiscreteTest(token);
            return;
        }
        if(!panel->property("discreteConnected").toBool()||
           panel->property("discreteRecovery").toBool()||
           worker->diagnosticMode()!=MemsDiagnosticMode::Normal)return;
        auto *slider=window->findChild<QSlider*>(QStringLiteral("m_iacPositionSlider"));
        if(!relative&&!slider)return;
        const int requested=relative?direction:slider->value();
        const auto epoch=panel->property("discreteEpoch").toULongLong();
        const auto precautions=discrete2JText(
            "Contact mis, véhicule immobilisé ou banc sécurisé, moteur arrêté. Vérifiez que le moteur pas à pas est correctement monté, que sa course est libre et que vous pouvez couper son alimentation en sécurité. Le test demande ensuite le retour à la gestion normale. Vérifiez le mouvement physiquement.",
            "Ignition on, vehicle immobilized or bench secured, engine stopped. Check that the stepper is correctly mounted, its travel is clear and power can be safely isolated. The test then requests normal control. Check movement physically.",
            "Zündung ein, Fahrzeug oder Prüfstand sichern, Motor aus. Korrekten Einbau, freie Bewegung und sichere Stromabschaltung prüfen. Danach wird der Normalbetrieb angefordert. Bewegung physisch prüfen.",
            "Quadro acceso, veicolo o banco in sicurezza, motore spento. Controllare montaggio, corsa libera e interruzione sicura dell'alimentazione. Il test richiede poi il controllo normale. Verificare fisicamente il movimento.",
            "Contacto puesto, vehículo o banco asegurado, motor parado. Compruebe montaje, recorrido libre y desconexión segura. Después se solicita control normal. Verifique físicamente el movimiento.",
            "Ignição ligada, veículo ou bancada seguros, motor parado. Verifique montagem, curso livre e corte seguro da alimentação. Depois é pedido o controlo normal. Verifique fisicamente o movimento.",
            "Contact aan, voertuig of testbank beveiligd, motor uit. Controleer montage, vrije slag en veilige stroomonderbreking. Daarna wordt normale regeling gevraagd. Controleer de beweging fysiek.","イグニッションON、車両固定または安全な試験台、エンジン停止。ステッピングモーターが正しく取り付けられ、自由に動き、安全に電源を遮断できることを確認してください。テスト後は通常制御への復帰を要求します。実際の動きを確認してください。");
        // One explicit physical-safety confirmation per live connection.
        // Do not persist it across an epoch change or a recovery warning.
        if(!panel->property("iac2JPrecautionsConfirmed").toBool()&&
           QMessageBox::question(window,QStringLiteral("IAC — MEMS 2J"),precautions,
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        auto *tabs=window->findChild<QTabWidget*>(QStringLiteral("Tab_main"));
        if(!tabs)return;
        QWidget *visible=tabs->currentWidget();
        if(auto *scroll=qobject_cast<QScrollArea*>(visible))visible=scroll->widget();
        auto *actuatorPage=pageFor(window,QStringLiteral("actuators"));
        if(visible!=actuatorPage||epoch!=panel->property("discreteEpoch").toULongLong()||
           !panel->property("discreteConnected").toBool()||
           panel->property("discreteToken").toULongLong()||panel->property("discreteRecovery").toBool())return;
        const auto accepted=worker->request2JIacMove(relative,requested,true,EcuCommunicationLog::currentPath());
        if(accepted){
            panel->setProperty("iac2JPrecautionsConfirmed",true);
            panel->setProperty("discreteToken",QVariant::fromValue<qulonglong>(accepted));
            panel->setProperty("discreteId",0xb2);
            panel->setProperty("iac2JPositionEpoch",QVariant::fromValue<qulonglong>(epoch));
            status->setText(QStringLiteral("IAC — ")+I18n::text(2972420));
        }else status->setText(I18n::text(2972423));
        refreshDiscrete2JButtons(panel,worker);
    };
    if(auto *button=window->findChild<QPushButton*>(QStringLiteral("m_IACMinusButton")))
        QObject::connect(button,&QPushButton::clicked,panel,[requestIac]{requestIac(true,-2);});
    if(auto *button=window->findChild<QPushButton*>(QStringLiteral("m_IACPlusButton")))
        QObject::connect(button,&QPushButton::clicked,panel,[requestIac]{requestIac(true,2);});
    if(auto *button=window->findChild<QPushButton*>(QStringLiteral("m_moveIACButton")))
        QObject::connect(button,&QPushButton::clicked,panel,[requestIac]{requestIac(false,0);});
    QObject::connect(worker,&MEMSInterface::discrete2JTestFinished,panel,
        [panel,worker,status,window](quint64 token,int id,QVariantMap result){
            if(token!=panel->property("discreteToken").toULongLong()||
               id!=panel->property("discreteId").toInt())return;
            panel->setProperty("discreteToken",QVariant::fromValue<qulonglong>(0));
            const auto logPath=panel->property("discreteLogPath").toString();
            panel->setProperty("discreteLogPath",QVariant());
            if(id!=0xb2&&!logPath.isEmpty()&&logPath==EcuCommunicationLog::currentPath())
                EcuCommunicationLog::note(QStringLiteral("MEMS2J actuator %1: ").arg(id,2,16,QLatin1Char('0'))+
                    QString::fromUtf8(QJsonDocument::fromVariant(result).toJson(QJsonDocument::Compact)));
            panel->setProperty("discreteRecovery",result.value("recovery_required").toBool());
            if(result.value("recovery_required").toBool())panel->setProperty("iac2JPrecautionsConfirmed",false);
            const auto start=result.value("start").toMap();
            const auto release=result.value("release").toMap();
            if(result.value("recovery_required").toBool()){
                status->setText(discrete2JText(
                    "Retour normal non garanti : sécurisez le véhicule et vérifiez physiquement la sortie avant toute nouvelle connexion.",
                    "Normal control not guaranteed: secure the vehicle and physically check the output before reconnecting.",
                    "Normalbetrieb nicht garantiert: Fahrzeug sichern und Ausgang vor erneutem Verbinden prüfen.",
                    "Controllo normale non garantito: mettere in sicurezza il veicolo e verificare fisicamente l’uscita prima di ricollegarsi.",
                    "Control normal no garantizado: asegure el vehículo y compruebe físicamente la salida antes de reconectar.",
                    "Controlo normal não garantido: proteja o veículo e verifique fisicamente a saída antes de voltar a ligar.",
                    "Normale regeling niet gegarandeerd: beveilig het voertuig en controleer de uitgang vóór opnieuw verbinden.","通常制御への復帰は保証されません。再接続する前に車両を安全な状態にし、出力を実際に確認してください。"));
                // The result may arrive after the disconnect handler hid the panel.
                // Keep the safety warning visible even when another page is selected.
                if(window->isVisible()){
                    auto *warning=new QMessageBox(QMessageBox::Warning,QStringLiteral("MEMS 2J"),
                        status->text(),QMessageBox::Ok,window);
                    warning->setAttribute(Qt::WA_DeleteOnClose);
                    warning->open();
                }
            }else if(id==Mems2JProtocol::globalActuatorReleaseId()&&result.value("release_verified").toBool()){
                status->setText(discrete2JText("Libération globale confirmée logiquement. Session fermée.","Global release logically confirmed. Session closed.","Globale Freigabe logisch bestätigt. Sitzung beendet.","Rilascio globale confermato logicamente. Sessione chiusa.","Liberación global confirmada lógicamente. Sesión cerrada.","Libertação global confirmada logicamente. Sessão fechada.","Globale vrijgave logisch bevestigd. Sessie gesloten.","全体の解除を論理的に確認しました。セッションを終了しました。"));
                if(window->isVisible()){
                    auto *notice=new QMessageBox(QMessageBox::Information,QStringLiteral("MEMS 2J"),status->text(),QMessageBox::Ok,window);
                    notice->setAttribute(Qt::WA_DeleteOnClose);notice->open();
                }
            }else if((id==0xc1||id==0xc2)&&start.value("acknowledged").toBool()){
                status->setText(id==0xc1?discrete2JText("Routine bobine terminée. Effet électrique non vérifié.","Coil routine returned. Electrical effect not verified.","Spulenroutine beendet. Elektrische Wirkung nicht geprüft.","Routine bobina terminata. Effetto elettrico non verificato.","Rutina de bobina terminada. Efecto eléctrico no verificado.","Rotina da bobina concluída. Efeito elétrico não verificado.","Bobineroutine beëindigd. Elektrisch effect niet gecontroleerd.","点火コイルのルーチンが終了しました。電気的な作動は未確認です。"):
                    discrete2JText("Demande injecteur acquittée. Fin de l'impulsion non vérifiée.","Injector request acknowledged. End of pulse not verified.","Einspritzanforderung quittiert. Impulsende nicht geprüft.","Richiesta iniettore accettata. Fine impulso non verificata.","Solicitud de inyector aceptada. Fin del impulso no verificado.","Pedido de injetor aceite. Fim do impulso não verificado.","Injectoraanvraag bevestigd. Einde puls niet gecontroleerd.","インジェクター要求は受理されました。パルスの終了は未確認です。"));
                if(id==0xc1){
                    const auto read=result.value("coil_testbook_result").toMap();
                    const bool received=!result.value("interrupted").toBool()&&
                        read.value("read_state").toString()==QStringLiteral("received")&&
                        read.contains("charge_testbook_us");
                    if(received){
                        status->setText(status->text()+QStringLiteral(" C1: ")+
                            QString::number(read.value("charge_testbook_us").toInt())+QStringLiteral(" µs ")+
                            discrete2JText("(résultat mémorisé, âge inconnu).","(stored result, age unknown).",
                                "(gespeichertes Ergebnis, Alter unbekannt).","(risultato memorizzato, età sconosciuta).",
                                "(resultado almacenado, antigüedad desconocida).","(resultado armazenado, idade desconhecida).",
                                "(opgeslagen resultaat, ouderdom onbekend).","（保存結果、記録時期不明）。"));
                    }else{
                        status->setText(status->text()+QStringLiteral(" ")+
                            discrete2JText("Temps de charge : indisponible.","Charge time: unavailable.",
                                "Ladezeit: nicht verfügbar.","Tempo di carica: non disponibile.",
                                "Tiempo de carga: no disponible.","Tempo de carga: indisponível.",
                                "Laadtijd: niet beschikbaar.","充電時間：取得不可。"));
                        if(result.contains("coil_charge_raw"))
                            status->setText(status->text()+QStringLiteral(" C1 (")+
                                discrete2JText("brut","raw","roh","grezzo","bruto","bruto","ruw","生値")+
                                QStringLiteral("): ")+QString::number(result.value("coil_charge_raw").toInt()));
                    }
                }
            }else if(id==0xb2&&result.value("release_verified").toBool()){
                status->setText(discrete2JText(
                    "Retour normal IAC confirmé logiquement. Déplacement physique à vérifier.",
                    "Normal IAC control confirmed logically. Physical movement must be checked.",
                    "IAC-Normalbetrieb logisch bestätigt. Bewegung physisch prüfen.",
                    "Controllo normale IAC confermato logicamente. Verificare il movimento fisico.",
                    "Control normal IAC confirmado lógicamente. Verificar el movimiento físico.",
                    "Controlo normal IAC confirmado logicamente. Verificar o movimento físico.",
                    "Normale IAC-regeling logisch bevestigd. Fysieke beweging controleren.","IACの通常制御への復帰を論理的に確認しました。実際の移動は要確認です。"));
            }else if(result.value("release_accepted").toBool()){
                const bool normal=release.value("observed_state").toInt()==int(Mems2JProtocol::DiscreteOutputState::Normal);
                status->setText(normal?discrete2JText(
                    "Retour normal confirmé logiquement. État électrique non vérifié.",
                    "Normal control confirmed logically. Electrical state not verified.",
                    "Normalbetrieb logisch bestätigt. Elektrischer Zustand nicht geprüft.",
                    "Controllo normale confermato logicamente. Stato elettrico non verificato.",
                    "Control normal confirmado lógicamente. Estado eléctrico no verificado.",
                    "Controlo normal confirmado logicamente. Estado elétrico não verificado.",
                    "Normale regeling logisch bevestigd. Elektrische toestand niet gecontroleerd.","通常制御への復帰を論理的に確認しました。電気的な状態は未確認です。"):
                    discrete2JText(
                    "Retour normal acquitté. État logique et électrique non vérifiés.",
                    "Return to normal acknowledged. Logical and electrical state not verified.",
                    "Rückkehr zum Normalbetrieb quittiert. Logischer und elektrischer Zustand nicht geprüft.",
                    "Ritorno al normale controllo accettato. Stato logico ed elettrico non verificato.",
                    "Retorno al control normal aceptado. Estado lógico y eléctrico no verificado.",
                    "Retorno ao controlo normal aceite. Estado lógico e elétrico não verificado.",
                    "Terugkeer naar normale regeling bevestigd. Logische en elektrische toestand niet gecontroleerd.","通常制御への復帰要求は受理されました。論理状態と電気状態は未確認です。"));
            }else if(!start.value("may_have_sent").toBool()||start.value("refused").toBool()){
                status->setText(result.value("interrupted").toBool()?
                    discrete2JText("Test annulé avant activation.","Test cancelled before activation.","Test vor Aktivierung abgebrochen.","Test annullato prima dell’attivazione.","Prueba cancelada antes de la activación.","Teste cancelado antes da ativação.","Test geannuleerd vóór activering.","作動前にテストが中止されました。"):
                    I18n::text(2972423));
            }else status->setText(I18n::text(2972424));
            refreshDiscrete2JButtons(panel,worker);
        });
    // This queued signal is a copy of an already accepted 61/12 sample,
    // never a new ECU read. Do not feed a partial sample into other pages,
    // the logger, the general acquisition cache or the requested slider.
    QObject::connect(worker,&MEMSInterface::iac2JPositionObserved,panel,
        [panel,worker,window,page](quint64 token,int halfSteps){
            if(!token||token!=panel->property("discreteToken").toULongLong()||
               panel->property("discreteId").toInt()!=0xb2||
               panel->property("iac2JPositionEpoch").toULongLong()!=panel->property("discreteEpoch").toULongLong()||
               !panel->property("discreteShown").toBool()||!panel->property("discreteConnected").toBool()||
               !worker->isConnected()||worker->ecuFamily()!=MemsEcuFamily::Mems2J)return;
            auto *tabs=window->findChild<QTabWidget*>(QStringLiteral("Tab_main"));
            if(!tabs)return;
            QWidget *visible=tabs->currentWidget();
            if(auto *scroll=qobject_cast<QScrollArea*>(visible))visible=scroll->widget();
            if(visible!=page)return;
            auto *bar=window->findChild<QProgressBar*>(QStringLiteral("m_idleBypassPosBar_2"));
            if(!bar)return;
            // Keep the existing renderer's scale, precision and restoration
            // metadata; do not make a calibrated target into a measurement.
            if(!bar->property("session2JPosition").toBool()){
                bar->setProperty("session2JPosition",true);
                bar->setProperty("session2JPositionMin",bar->minimum());
                bar->setProperty("session2JPositionMax",bar->maximum());
                bar->setProperty("session2JPositionFormat",bar->format());
                bar->setRange(0,200);
            }
            const double steps=halfSteps*0.5;
            bar->setRange(int(MemsStructuredSample::expandedDisplayMin2J(0,bar->minimum(),steps,200,true)),
                          int(MemsStructuredSample::expandedDisplayMax2J(200,bar->maximum(),steps,200,true)));
            bar->setValue(qRound(steps));
            bar->setFormat(QString::number(steps,'f',1)+QStringLiteral(" ")+I18n::text(29065));
        },Qt::QueuedConnection);
    if(auto *tabs=window->findChild<QTabWidget*>(QStringLiteral("Tab_main")))
        QObject::connect(tabs,&QTabWidget::currentChanged,panel,[tabs,page,panel,worker](int index){
            QWidget *visible=tabs->widget(index);
            if(auto *scroll=qobject_cast<QScrollArea*>(visible))visible=scroll->widget();
            if(visible!=page){
                const auto token=panel->property("discreteToken").toULongLong();
                if(token)worker->cancel2JDiscreteTest(token);
            }
        });
}

struct IdleMonitor2JRow {
    const char *key;
    int type; // 0 boolean, 1 code, 2 signed rpm, 3 half steps
    const char *fr,*en,*de,*it,*es,*pt,*nl,*ja;
};
static const IdleMonitor2JRow kIdleMonitor2JRows[]={
    {"idle_test_conditions_met",0,"Conditions du test réunies","Test conditions met","Testbedingungen erfüllt","Condizioni del test soddisfatte","Condiciones de prueba cumplidas","Condições do teste cumpridas","Testvoorwaarden vervuld","テスト条件成立"},
    {"idle_test_phase",1,"Phase du test automatique (code ECU)","Automatic test phase (ECU code)","Automatische Testphase (ECU-Code)","Fase test automatico (codice ECU)","Fase de prueba automática (código ECU)","Fase de teste automático (código ECU)","Automatische testfase (ECU-code)","自動テストの段階（ECUコード）"},
    {"idle_test_pass_signal",0,"Signal de réussite du test","Test pass signal","Testerfolgssignal","Segnale di riuscita test","Señal de éxito de prueba","Sinal de sucesso do teste","Signaal geslaagde test","テスト成功信号"},
    {"idle_test_speed_difference_in_range",0,"Écart maximal dans la plage","Maximum difference in range","Maximale Abweichung im Bereich","Scarto massimo nell'intervallo","Diferencia máxima dentro del rango","Diferença máxima no intervalo","Maximale afwijking binnen bereik","最大差が許容範囲内"},
    {"idle_test_speed_difference_rpm",2,"Écart de régime du test","Test speed difference","Test-Drehzahlabweichung","Scarto regime del test","Diferencia de régimen de prueba","Diferença de rotação do teste","Toerentalverschil test","テスト回転数差"},
    {"idle_test_max_difference_rpm",2,"Écart maximal de régime","Maximum speed difference","Maximale Drehzahlabweichung","Scarto massimo di regime","Diferencia máxima de régimen","Diferença máxima de rotação","Maximaal toerentalverschil","最大回転数差"},
    {"idle_test_error_reference_rpm",2,"Référence interne du test","Internal test reference","Interne Testreferenz","Riferimento interno test","Referencia interna de prueba","Referência interna do teste","Interne testreferentie","テスト内部基準値"},
    {"iac_monitor_phase",1,"Phase de surveillance IAC (code ECU)","IAC monitor phase (ECU code)","IAC-Überwachungsphase (ECU-Code)","Fase monitor IAC (codice ECU)","Fase de supervisión IAC (código ECU)","Fase de monitorização IAC (código ECU)","IAC-bewakingsfase (ECU-code)","IAC監視段階（ECUコード）"},
    {"iac_monitor_pass_signal",0,"Surveillance IAC : signal de réussite","IAC monitor: pass signal","IAC-Überwachung: Erfolgssignal","Monitor IAC: segnale riuscita","Monitor IAC: señal de éxito","Monitor IAC: sinal de sucesso","IAC-bewaking: geslaagd-signaal","IAC監視：成功信号"},
    {"iac_monitor_abort_signal",0,"Surveillance IAC : abandon","IAC monitor: abort","IAC-Überwachung: Abbruch","Monitor IAC: interruzione","Monitor IAC: abandono","Monitor IAC: interrupção","IAC-bewaking: afgebroken","IAC監視：中止"},
    {"idle_learning_authorized",0,"Conditions d'apprentissage réunies","Learning conditions met","Lernbedingungen erfüllt","Condizioni apprendimento soddisfatte","Condiciones de aprendizaje cumplidas","Condições de aprendizagem cumpridas","Leervoorwaarden vervuld","学習条件成立"},
    {"idle_learning_phase",1,"Phase d'apprentissage (code ECU)","Learning phase (ECU code)","Lernphase (ECU-Code)","Fase apprendimento (codice ECU)","Fase de aprendizaje (código ECU)","Fase de aprendizagem (código ECU)","Leerfase (ECU-code)","学習段階（ECUコード）"},
    {"idle_learned_base_steps",3,"Position de base apprise","Learned base position","Gelernte Grundposition","Posizione base appresa","Posición base aprendida","Posição base aprendida","Aangeleerde basispositie","学習済み基本位置"}
};
static QString idleMonitor2JTitle(const IdleMonitor2JRow &row){
    return discrete2JText(row.fr,row.en,row.de,row.it,row.es,row.pt,row.nl,row.ja);
}
static QString idleMonitor2JHelp(const QString &key){
    if(key==QStringLiteral("iac_monitor_phase"))return discrete2JText(
        "0 inactif ; 1 sans contrôle de réponse ; 2 recherche hausse régime ; 3 recherche baisse régime ; 4 ralenti stabilisé. Autre code conservé sans interprétation.",
        "0 inactive; 1 without response check; 2 seeking speed increase; 3 seeking speed decrease; 4 idle stabilized. Other codes retained without interpretation.",
        "0 inaktiv; 1 ohne Antwortprüfung; 2 Drehzahlerhöhung gesucht; 3 Drehzahlsenkung gesucht; 4 Leerlauf stabilisiert. Andere Codes ohne Interpretation.",
        "0 inattivo; 1 senza controllo risposta; 2 ricerca aumento giri; 3 ricerca riduzione giri; 4 minimo stabilizzato. Altri codici non interpretati.",
        "0 inactivo; 1 sin control de respuesta; 2 busca aumento de régimen; 3 busca descenso de régimen; 4 ralentí estabilizado. Otros códigos sin interpretar.",
        "0 inativo; 1 sem controlo de resposta; 2 procura aumento de rotação; 3 procura redução de rotação; 4 ralenti estabilizado. Outros códigos sem interpretação.",
        "0 inactief; 1 zonder responscontrole; 2 zoekt toerentalstijging; 3 zoekt toerentaldaling; 4 stationair gestabiliseerd. Andere codes zonder interpretatie.","0：非作動、1：応答監視なし、2：回転数上昇を探索、3：回転数低下を探索、4：アイドル安定。その他のコードは解釈せず保持します。");
    if(key==QStringLiteral("idle_learned_base_steps"))return discrete2JText(
        "Position de base mémorisée par l’apprentissage du ralenti, en pas. Distincte de la position instantanée ; ne mesure pas la course mécanique.",
        "Base position stored by idle learning, in steps. Separate from current position; not a measurement of mechanical travel.",
        "Beim Leerlauflernen gespeicherte Grundposition in Schritten. Nicht die aktuelle Position oder der gemessene mechanische Weg.",
        "Posizione base memorizzata dall’apprendimento minimo, in passi. Distinta dalla posizione attuale; non misura la corsa meccanica.",
        "Posición base memorizada por el aprendizaje del ralentí, en pasos. Distinta de la posición actual; no mide el recorrido mecánico.",
        "Posição base memorizada pela aprendizagem do ralenti, em passos. Distinta da posição atual; não mede o curso mecânico.",
        "Door stationair leren opgeslagen basispositie, in stappen. Niet de actuele positie of een meting van de mechanische slag.","アイドル学習で記憶された基準位置（ステップ）。現在位置とは異なり、機械的なストロークを測定するものではありません。");
    if(key==QStringLiteral("idle_learning_authorized"))return discrete2JText(
        "Autorisation interne d'apprendre la position de base du ralenti. Non ne signifie pas un échec.",
        "Internal permission to learn the base idle position. No does not mean failure.",
        "Interne Freigabe zum Lernen der Leerlauf-Grundposition. Nein bedeutet keinen Fehler.",
        "Autorizzazione interna ad apprendere la posizione base del minimo. No non indica un guasto.",
        "Autorización interna para aprender la posición base del ralentí. No no indica fallo.",
        "Autorização interna para aprender a posição base do ralenti. Não não indica falha.",
        "Interne toestemming om de basisstationairpositie te leren. Nee betekent geen storing.","アイドル基準位置の学習に対する内部許可。「いいえ」は学習失敗を意味しません。");
    if(key==QStringLiteral("idle_learning_phase"))return discrete2JText(
        "Code de l'automate d'apprentissage (0 à 5 documentés). Un code seul ne prouve pas une position apprise.",
        "Learning state-machine code (0 to 5 documented). A code alone does not prove a learned position.",
        "Code des Lernautomaten (0 bis 5 dokumentiert). Ein Code allein beweist keine gelernte Position.",
        "Codice automa apprendimento (0–5 documentati). Il codice non prova una posizione appresa.",
        "Código del autómata de aprendizaje (0 a 5 documentados). No demuestra una posición aprendida.",
        "Código do autómato de aprendizagem (0 a 5 documentados). Não prova uma posição aprendida.",
        "Code van leerautomaat (0–5 gedocumenteerd). De code bewijst geen aangeleerde positie.","学習ステートマシンのコード（0～5は確認済み）。コードだけでは位置の学習完了を証明できません。");
    if(key==QStringLiteral("iac_monitor_pass_signal")||key==QStringLiteral("iac_monitor_abort_signal"))
        return discrete2JText(
        "Signal du moniteur interne de réponse du moteur pas à pas. Distinct du déplacement forcé B2 et du test de régulation. Ni mesure mécanique ni DTC autonome.",
        "Internal stepper response monitor signal. Separate from B2 forced movement and idle-control test. Neither mechanical feedback nor a standalone DTC.",
        "Signal des internen Schrittmotor-Monitors. Getrennt von B2-Zwangsbewegung und Leerlauftest. Keine mechanische Rückmeldung und kein eigener DTC.",
        "Segnale del monitor interno del passo-passo. Distinto da forzatura B2 e test minimo. Non è misura meccanica né DTC autonomo.",
        "Señal del monitor interno del motor paso a paso. Distinta del forzado B2 y la prueba de ralentí. No es medida mecánica ni DTC independiente.",
        "Sinal do monitor interno do motor passo a passo. Distinto do forçamento B2 e teste de ralenti. Não é medida mecânica nem DTC independente.",
        "Signaal van interne stappenmotorbewaking. Los van B2-forcering en stationairtest. Geen mechanische meting of zelfstandige DTC.","ステッピングモーター応答の内部監視信号。B2の強制作動や制御テストとは異なります。機械的測定でも独立したDTCでもありません。");
    return Mems2JRowHelp::text(key);
}
static QString idleMonitor2JSection(bool learning){
    return learning?discrete2JText("APPRENTISSAGE DU RALENTI","IDLE LEARNING","LEERLAUFLERNEN","APPRENDIMENTO MINIMO","APRENDIZAJE DEL RALENTÍ","APRENDIZAGEM DO RALENTI","STATIONAIR LEREN","アイドル学習"):
        discrete2JText("SURVEILLANCE DU RALENTI","IDLE MONITORING","LEERLAUFÜBERWACHUNG","MONITORAGGIO MINIMO","SUPERVISIÓN DEL RALENTÍ","MONITORIZAÇÃO DO RALENTI","STATIONAIRBEWAKING","アイドル監視");
}
static QWidget *build2JIdleMonitor(QWidget *parent){
    auto *panel=new QScrollArea(parent);
    panel->setObjectName(QStringLiteral("actuator2JIdleMonitor"));
    panel->setWidgetResizable(true);
    panel->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    panel->setMinimumHeight(100);
    panel->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    panel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Ignored);
    auto *body=new QWidget;
    auto *grid=new QGridLayout(body);
    grid->setContentsMargins(8,3,8,3);grid->setHorizontalSpacing(8);grid->setVerticalSpacing(2);
    int line=0;
    for(const auto &row:kIdleMonitor2JRows){
        const QString key=QString::fromLatin1(row.key);
        const bool learning=key==QStringLiteral("idle_learning_authorized");
        if(line==0||learning){
            auto *heading=new QLabel(idleMonitor2JSection(learning),body);
            heading->setObjectName(learning?QStringLiteral("idle2JLearningHeading"):QStringLiteral("idle2JMonitorHeading"));
            heading->setStyleSheet(QStringLiteral("font-weight:600;"));
            grid->addWidget(heading,line++,0,1,3);
        }
        auto *led=additionalLed(body,QStringLiteral("idle2JLed_")+key,true);
        led->setProperty("session261Unavailable",true);
        led->setVisible(row.type==0);
        auto *label=new QLabel(idleMonitor2JTitle(row),body);
        label->setObjectName(QStringLiteral("idle2JLabel_")+key);
        label->setWordWrap(true);
        label->setMinimumWidth(0);
        label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        label->setProperty("helpBubbleLeft",true);
        set2JErrorHelp(label,label->text(),idleMonitor2JHelp(key));
        auto *value=new QLabel(QStringLiteral("--"),body);
        value->setObjectName(QStringLiteral("idle2JValue_")+key);
        value->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        value->setMinimumWidth(82);
        grid->addWidget(led,line,0,Qt::AlignCenter);
        grid->addWidget(label,line,1);
        grid->addWidget(value,line,2);
        grid->setRowMinimumHeight(line,qMax(22,body->fontMetrics().height()+4));
        grid->setRowStretch(line++,1);
    }
    grid->setColumnStretch(1,1);
    grid->setRowStretch(line,0);
    grid->setSizeConstraint(QLayout::SetMinimumSize);
    panel->setWidget(body);
    TooltipBubbleManager::refreshSubtree(body);
    panel->hide();
    return panel;
}
static void composeActuators(QMainWindow *window)
{
    QWidget *page=pageFor(window,QStringLiteral("actuators"));
    if(!page || page->property("majorPageRebuilt").toBool())return;
    page->setProperty("majorPageRebuilt",true);

    QWidget *list=window->findChild<QWidget*>(QStringLiteral("layoutWidget_4"));
    QWidget *pos=window->findChild<QWidget*>(QStringLiteral("layoutWidget_5"));
    QWidget *slider=window->findChild<QWidget*>(QStringLiteral("layoutWidget_6"));
    QLabel *info=page->findChild<QLabel*>(QStringLiteral("label"));
    QLabel *o2Label=page->findChild<QLabel*>(QStringLiteral("m_O2Heater"));
    QPushButton *o2On=page->findChild<QPushButton*>(QStringLiteral("m_O2Heater_OnButton"));
    QPushButton *move=page->findChild<QPushButton*>(QStringLiteral("m_moveIACButton"));
    QPushButton *minus=page->findChild<QPushButton*>(QStringLiteral("m_IACMinusButton"));
    QPushButton *plus=page->findChild<QPushButton*>(QStringLiteral("m_IACPlusButton"));

    const QList<QWidget*> controls={list,pos,slider,info,move,minus,plus};
    for(QWidget *widget:controls)
        if(widget)widget->setParent(page);

    QVBoxLayout *root=nullptr;
    beginPage(page,root);
    root->setContentsMargins(6,5,6,5);
    root->setSpacing(4);
    QHBoxLayout *body=new QHBoxLayout;
    body->setSpacing(8);

    QFrame *left=card(page,QStringLiteral("actuatorListCard"),I18n::text(4001).toUpper());
    left->setMinimumWidth(410);
    left->layout()->setContentsMargins(8,6,8,6);
    left->layout()->setSpacing(4);
    if(list){
        prepWidget(list);
        list->setParent(left);
        // Centre the complete existing grid, keeping all actuator signals
        // and button sizes intact.  On narrower windows it can still shrink.
        list->setMinimumWidth(0);
        list->setMaximumWidth(740);
        list->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);

        if(QGridLayout *grid=qobject_cast<QGridLayout*>(list->layout())){
            grid->setContentsMargins(6,4,6,4);
            grid->setHorizontalSpacing(9);
            grid->setVerticalSpacing(2);
            if(auto *title=list->findChild<QLabel*>(QStringLiteral("m_testActuatorLabel"))){
                title->setFixedHeight(title->fontMetrics().height()+10);
                title->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
            }
            for(int row=0;row<grid->rowCount();++row)grid->setRowStretch(row,0);
            for(int row=2;row<=10;++row)grid->setRowStretch(row,1);
            for(int row:{12,13,15})grid->setRowStretch(row,1);

            // The functional names belong to the left edge of their column,
            // not flush against the first button. Keep the group title centred.
            int longestLabel=0;
            for(int row:{2,3,4,5,6,7,8,9,10,12,13,15}){
                QLayoutItem *cell=grid->itemAtPosition(row,0);
                QLabel *label=cell?qobject_cast<QLabel*>(cell->widget()):nullptr;
                if(!label)continue;
                label->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
                label->setMinimumHeight(24);
                label->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);
                longestLabel=qMax(longestLabel,
                    QFontMetrics(label->font()).horizontalAdvance(label->text()));
            }
            grid->setColumnStretch(0,0);
            grid->setColumnMinimumWidth(0,qMin(longestLabel+32,240));
            for(int col=1;col<=3;++col)grid->setColumnStretch(col,1);

            for(QPushButton *button:list->findChildren<QPushButton*>()){
                button->setMinimumHeight(26);
                button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
            }

            // Transfer the lambda warning to the label's RIGHT help bubble.
            // A left-side property reserved 30px before the text, reversing
            // the requested reading order.
            if(o2Label && o2On){
                const QString tip=o2On->toolTip();
                o2Label->setProperty("helpBubbleLeft",false);
                if(!tip.isEmpty()){
                    o2On->setToolTip(QString());
                    o2Label->setToolTip(tip);
                }
                // Reserve the help column in addition to the entire text,
                // not inside its width. Wrap the translated label if necessary.
                o2Label->setWordWrap(true);
                const QMargins margins=o2Label->contentsMargins();
                o2Label->setContentsMargins(0,margins.top(),30,margins.bottom());
                const int completeWidth=QFontMetrics(o2Label->font()).horizontalAdvance(o2Label->text())+30+8;
                o2Label->setMinimumWidth(qMin(completeWidth,180));
                o2Label->setMaximumWidth(QWIDGETSIZE_MAX);
                QSizePolicy labelPolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);labelPolicy.setHeightForWidth(true);
                o2Label->setSizePolicy(labelPolicy);
                grid->setColumnMinimumWidth(0,qMin(180,qMax(grid->columnMinimumWidth(0),completeWidth)));
                grid->setAlignment(o2Label,Qt::AlignLeft|Qt::AlignVCenter);
            }
            // Show the actual received result next to each existing test button.
            for(int row:{12,13}){
                auto *result=new QLabel(QString(),list);
                result->setObjectName(row==12?QStringLiteral("injectorTestReply"):QStringLiteral("coilTestReply"));
                result->setWordWrap(true);result->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
                grid->addWidget(result,row,2,1,2);
            }
        }

        QHBoxLayout *centered=new QHBoxLayout;
        centered->setContentsMargins(0,0,0,0);
        centered->setSpacing(0);
        if(auto *reset=list->findChild<QPushButton*>(QStringLiteral("m_AllActuatorsOffButton")))reset->setText(I18n::text(2972418));
        for(const char *name:{"m_empty1","m_empty2"})if(auto *empty=list->findChild<QLabel*>(QString::fromLatin1(name)))empty->hide();
        centered->addStretch(1);
        centered->addWidget(list,14);
        centered->addStretch(1);
        static_cast<QVBoxLayout*>(left->layout())->addLayout(centered,1);
    }
    buildDiscrete2JControls(window,page,left);
    body->addWidget(left,3);

    QFrame *right=card(page,QStringLiteral("actuatorIacCard"),I18n::text(7138));
    right->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    right->setMinimumWidth(490);
    QVBoxLayout *rv=static_cast<QVBoxLayout*>(right->layout());
    // Recover vertical space from layout gaps, not the dial or safety text.
    rv->setContentsMargins(8,3,8,3);
    rv->setSpacing(2);
    if(auto *title=cardTitle(right)){
        title->setObjectName(QStringLiteral("actuatorStepperTitle"));
        title->setFixedHeight(22);title->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    }
    // A single owned section allows the instrument test to exclude the existing
    // stepper controls without changing their individual enabled states.
    auto *iacSection=new QWidget(right);
    iacSection->setObjectName(QStringLiteral("actuatorStepperControls"));
    iacSection->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
    auto *iacLayout=new QVBoxLayout(iacSection);
    iacLayout->setContentsMargins(0,0,0,0);iacLayout->setSpacing(2);
    if(info){
        info->setParent(iacSection);
        info->setWordWrap(true);
        info->setTextFormat(Qt::PlainText);
        info->setText(I18n::text(2972415));
        info->setMinimumSize(0,0);
        QSizePolicy infoPolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        infoPolicy.setHeightForWidth(true);
        info->setSizePolicy(infoPolicy);
        info->show();
        iacLayout->addWidget(info);
    }
    if(pos){
        prepWidget(pos);
        pos->setParent(iacSection);
        pos->setMinimumHeight(30);
        pos->setMaximumHeight(40);
        pos->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        if(auto *caption=pos->findChild<QLabel*>(QStringLiteral("m_idleBypassLabel_2"))){
            caption->setText(I18n::text(2972416));
            caption->setWordWrap(false);
            caption->setSizePolicy(QSizePolicy::Minimum,QSizePolicy::Preferred);
            caption->setMinimumWidth(caption->fontMetrics().horizontalAdvance(caption->text())+8);
            caption->show();
        }
        if(pos->layout())pos->layout()->setContentsMargins(0,0,0,0);
        pos->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        iacLayout->addWidget(pos);
    }
    if(slider){
        prepWidget(slider);
        slider->setParent(iacSection);
        slider->setMinimumHeight(32);
        slider->setMaximumHeight(40);
        slider->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        iacLayout->addWidget(slider);
    }

    QHBoxLayout *buttons=new QHBoxLayout;
    buttons->setSpacing(8);
    for(QPushButton *button:{minus,move,plus}){
        if(!button)continue;
        button->setParent(iacSection);
        button->setMinimumHeight(30);
        button->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
        if(button==move)button->setText(I18n::text(2972417));
        else button->setMinimumWidth(36);
        button->show();
        buttons->addWidget(button,button==move?1:0);
    }
    iacLayout->addLayout(buttons);
    rv->addWidget(iacSection);

    auto *main=qobject_cast<MainWindow*>(window);
    auto *worker=main?main->memsInterface():nullptr;
    auto *instruments=new QHBoxLayout;
    instruments->setObjectName(QStringLiteral("actuatorInstrumentLayout"));
    instruments->setSpacing(6);
    auto makeInstrument=[&](bool tachometer){
        QFrame *panel=card(right,tachometer?QStringLiteral("actuatorRevCounterTestCard"):
            QStringLiteral("actuatorGaugeTestCard"),I18n::text(tachometer?2972404:2972409));
        auto *v=static_cast<QVBoxLayout*>(panel->layout());
        v->setContentsMargins(6,2,6,2);v->setSpacing(1);
        panel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        if(auto *title=cardTitle(panel)){
            title->setWordWrap(true);
            title->setFixedHeight(2*QFontMetrics(title->font()).lineSpacing()+2);
            title->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        }
        QWidget *dial=tachometer?createActuatorRevCounterGauge(panel):createActuatorTemperatureGauge(panel);
        v->addWidget(dial,1);
        auto *starts=new QHBoxLayout;
        starts->setContentsMargins(0,0,0,0);
        starts->setSpacing(4);
        auto addButton=[&](int key,const char *name,QLayout *destination){
            auto *button=new QPushButton(I18n::text(key),panel);
            button->setObjectName(QString::fromLatin1(name));
            button->setProperty("actuatorCompactButton",true);
            button->setFixedHeight(28);button->setMinimumWidth(0);
            button->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            button->setProperty("helpBubbleNoIcon",true);
            button->setEnabled(false);
            if(worker){
                const int action=key==2971802?1:key==2971803?2:key==2972406?3:0;
                QObject::connect(button,&QPushButton::clicked,window,[window,worker,action](){
                    if(action==0)worker->cancelInstrumentTest();
                    else {
                        const bool reset=worker->instrumentOtherForced();
                        if(reset&&QMessageBox::question(window,I18n::text(4044).trimmed(),
                            I18n::text(2972427),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)
                            return;
                        const bool accepted=worker->requestInstrumentTest(action,reset);
                        if(auto *result=window->findChild<QLabel*>(QStringLiteral("instrumentTestResult")))
                            result->setText(I18n::text(accepted?2972420:2972423));
                    }
                    Mems16Na::SessionEvidence snapshot;
                    const auto *received=worker->getData(&snapshot);
                    updateGaugeTestAvailability(window,worker->isConnected(),&snapshot,received);
                });
            }
            destination->addWidget(button);
        };
        if(tachometer){
            addButton(2972406,"revCounterTestStart",starts);
        }else{
            addButton(2971802,"gaugeTestMinimum",starts);
            addButton(2971803,"gaugeTestMaximum",starts);
        }
        v->addLayout(starts);
        addButton(2971804,tachometer?"revCounterTestStop":"gaugeTestStop",v);
        auto addNote=[&](int key,const char *name,bool orange){
            auto *label=new QLabel(I18n::text(key),panel);
            label->setObjectName(QString::fromLatin1(name));
            label->setWordWrap(true);
            label->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
            // Size wrapped text from its width and font, not a fixed box.
            QSizePolicy notePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
            notePolicy.setHeightForWidth(true);
            label->setSizePolicy(notePolicy);
            label->setMinimumHeight(label->fontMetrics().lineSpacing());
            if(orange){
                const bool dark=qApp&&qApp->property("ecuDarkTheme").toBool();
                label->setStyleSheet(dark?QStringLiteral("color:#ff9828;background:transparent;border:0;"):
                    QStringLiteral("color:#a04a00;background:transparent;border:0;"));
            }
            v->addWidget(label);
        };
        addNote(2972405,tachometer?"revCounterTestSafety":"gaugeTestSafety",true);
        addNote(2972428,tachometer?"revCounterTestReason":"gaugeTestReason",true);
        // The full observation guidance remains accessible without consuming
        // two duplicate permanent text blocks. Safety and availability stay visible.
        panel->setToolTip(I18n::text(tachometer?2972408:2971811));
        panel->setProperty("helpBubbleNoIcon",true);
        instruments->addWidget(panel,1);
    };
    makeInstrument(false);
    makeInstrument(true);
    rv->addLayout(instruments,1);
    // Both instruments share the same visible observation instruction.
    auto *observe=new QLabel(I18n::text(2972414),right);
    observe->setObjectName(QStringLiteral("instrumentTestResult"));
    observe->setWordWrap(true);
    observe->setAlignment(Qt::AlignCenter);
    QSizePolicy observePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    observePolicy.setHeightForWidth(true);
    observe->setSizePolicy(observePolicy);
    rv->addWidget(observe);
    rv->addWidget(build2JIdleMonitor(right),1);
    if(worker){
        QObject::connect(worker,&MEMSInterface::instrumentTestResult,window,[window,worker](int,int result){
            if(auto *label=window->findChild<QLabel*>(QStringLiteral("instrumentTestResult"))){
                const int key=result==1?2972421:result==2?2972422:result==3?2972423:result==4?2972424:2972425;
                label->setText(I18n::text(key));
                label->setToolTip(label->text());
            }
            Mems16Na::SessionEvidence snapshot;
            const auto *received=worker->getData(&snapshot);
            updateGaugeTestAvailability(window,worker->isConnected(),&snapshot,received);
        });
        if(auto *tabs=window->findChild<QTabWidget*>(QStringLiteral("Tab_main")))
            QObject::connect(tabs,&QTabWidget::currentChanged,window,[tabs,page,worker](int index){
                QWidget *visible=tabs->widget(index);
                if(auto *scroll=qobject_cast<QScrollArea*>(visible))visible=scroll->widget();
                if(visible!=page)worker->cancelInstrumentTest();
            });
    }
    // Reuse the actual system status, with a shorter horizontal arrangement.
    QObject *systemSource=window->findChild<QObject*>(QStringLiteral("m_engine_error"));
    SystemStatePreview *state=new SystemStatePreview(
        qobject_cast<MainWindow*>(window),systemSource,right);
    state->setObjectName(QStringLiteral("actuatorSystemState"));
    state->setMinimumSize(200,64);
    state->setMaximumSize(QWIDGETSIZE_MAX,76);
    state->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    rv->addWidget(state);

    body->addWidget(right,3);
    root->addLayout(body,1);
    page->setMinimumSize(0,0);
    page->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
}

} // namespace

// Native interactive ECU page: legacy .ui uses absolute coordinates,
 // which clipped the command and warning labels.  Own one responsive
 // layout here, preserving the existing widgets and their ECU signals.
static void composeInteractive(QMainWindow *window)
{
    QWidget *page=pageFor(window,QStringLiteral("ECU"));
    if(!page || page->property("interactivePageLayoutBuilt").toBool())return;
    page->setProperty("interactivePageLayoutBuilt",true);
    page->setMinimumSize(0,0);
    page->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
    page->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);

    if(QWidget *empty=page->findChild<QWidget*>(QStringLiteral("label_9")))
        empty->hide();

    QVBoxLayout *layout=qobject_cast<QVBoxLayout*>(page->layout());
    if(!layout){
        layout=new QVBoxLayout(page);
        layout->setContentsMargins(32,22,32,20);
        layout->setSpacing(12);
    }

    QList<QWidget*> legacyWidgets;
    const char *texts[]={
        "label_23", // Readmems prerequisite
        "label_24", // Open a command prompt
        "label_48", // Dir command
        "label_49", // Interactive command
        "label_50", // Serial port
        "ecuResetSettingsWarningLabel", // 0xFA warning
    };
    for(const char *name:texts){
        QLabel *label=page->findChild<QLabel*>(QString::fromLatin1(name));
        if(!label)continue;
        // Translate and display the source wording, with long lines wrapped.
        // The old HTML markup is not needed for these instructional labels.
        if(Qt::mightBeRichText(label->text())){
            QTextDocument document;
            document.setHtml(label->text());
            label->setTextFormat(Qt::PlainText);
            label->setText(document.toPlainText().trimmed());
        }
        label->setFont(DataPageTypography::body(label->font()));
        label->setStyleSheet(QStringLiteral(
            "color:#ffffff;background:transparent;border:0;font-weight:400;"));
        label->setWordWrap(true);
        label->setMinimumSize(0,0);
        label->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        label->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        label->show();
        layout->addWidget(label);
        legacyWidgets.append(label);
    }

    // Preserve the original text and purpose of the 0x0F field.
    if(QLineEdit *note=page->findChild<QLineEdit*>(QStringLiteral("lineEdit_2"))){
        note->setFont(DataPageTypography::body(note->font()));
        note->setStyleSheet(QStringLiteral(
            "QLineEdit{font-weight:400;color:#ffffff;background:transparent;"
            "border:0;padding:0 2px;}"));
        note->setMinimumWidth(0);
        note->setMaximumWidth(QWIDGETSIZE_MAX);
        note->setMinimumHeight(30);
        note->setMaximumHeight(32);
        note->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        note->show();
        layout->addWidget(note);
        legacyWidgets.append(note);
    }

    if(QLabel *warning=page->findChild<QLabel*>(QStringLiteral("label_22"))){
        // Inline legacy HTML forces 12pt red text.  Use the shared 10pt
        // body typeface while retaining red as a meaningful safety warning.
        if(Qt::mightBeRichText(warning->text())){
            QTextDocument document;
            document.setHtml(warning->text());
            warning->setTextFormat(Qt::PlainText);
            warning->setText(document.toPlainText().trimmed());
        }
        warning->setFont(DataPageTypography::body(warning->font()));
        warning->setStyleSheet(QStringLiteral(
            "color:#ff3535;background:transparent;border:0;font-weight:400;"));
        warning->setWordWrap(true);
        warning->setMinimumSize(0,0);
        warning->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        warning->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        warning->show();
        layout->addWidget(warning);
        legacyWidgets.append(warning);
    }

    if(QPushButton *button=page->findChild<QPushButton*>(QStringLiteral("interactive_push_button"))){
        button->setFont(DataPageTypography::body(button->font()));
        button->setMinimumWidth(160);
        button->setMinimumHeight(34);
        button->setMaximumWidth(QWIDGETSIZE_MAX);
        button->setMaximumHeight(38);
        button->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
        button->show();
        layout->addWidget(button,0,Qt::AlignLeft);
        legacyWidgets.append(button);
    }

    // The 2J form is independent of the legacy ROSCO controls.
    auto *main=qobject_cast<MainWindow*>(window);
    auto *worker=main?main->memsInterface():nullptr;
    auto *panel=new QGroupBox(I18n::text(297760001),page);
    panel->setObjectName(QStringLiteral("interactive2JPanel"));
    auto *form=new QVBoxLayout(panel);
    auto *send=new QPushButton(panel);
    send->setObjectName(QStringLiteral("interactive2JSend"));
    send->setMinimumSize(220,34);
    send->setText(QString());
    form->addWidget(send,0,Qt::AlignLeft);
    auto *name=new QLineEdit(panel);
    name->setObjectName(QStringLiteral("interactive2JButtonTitle"));
    form->addWidget(new QLabel(I18n::text(297760002),panel));
    form->addWidget(name);
    form->addWidget(new QLabel(I18n::text(297760003),panel));
    auto *choices=new QHBoxLayout;
    auto *simple=new QRadioButton(I18n::text(297760004),panel);
    simple->setObjectName(QStringLiteral("interactive2JSimple"));
    auto *secure=new QRadioButton(I18n::text(297760005),panel);
    secure->setObjectName(QStringLiteral("interactive2JSecure"));
    simple->setChecked(true);
    choices->addWidget(simple);
    choices->addWidget(secure);
    choices->addStretch();
    form->addLayout(choices);
    auto *command=new QLineEdit(panel);
    command->setObjectName(QStringLiteral("interactive2JCommand"));
    command->setPlaceholderText(I18n::text(297760007));
    form->addWidget(new QLabel(I18n::text(297760006),panel));
    form->addWidget(command);
    auto *responseRow=new QHBoxLayout;
    responseRow->addWidget(new QLabel(I18n::text(297760008),panel));
    responseRow->addStretch();
    auto *copy=new QPushButton(I18n::text(297760009),panel);
    copy->setObjectName(QStringLiteral("interactive2JCopy"));
    responseRow->addWidget(copy);
    form->addLayout(responseRow);
    auto *response=new QPlainTextEdit(panel);
    response->setObjectName(QStringLiteral("interactive2JResponse"));
    response->setReadOnly(true);
    response->setMinimumHeight(100);
    form->addWidget(response,1);
    auto *hint=new QLabel(I18n::text(297760010),panel);
    hint->setWordWrap(true);
    form->addWidget(hint);
    layout->addWidget(panel,2);
    QObject::connect(name,&QLineEdit::textChanged,send,&QPushButton::setText);
    QObject::connect(copy,&QPushButton::clicked,panel,[response](){
        QApplication::clipboard()->setText(response->toPlainText());
    });
    QObject::connect(response,&QPlainTextEdit::textChanged,panel,[copy,response](){
        copy->setEnabled(!response->toPlainText().isEmpty());
    });
    copy->setEnabled(false);
    const auto updateSend=[send,command,worker](){
        send->setEnabled(worker&&!send->property("interactive2JPending").toBool()&&
            !Mems2JProtocol::parseInteractiveRequest(command->text()).isEmpty());
    };
    QObject::connect(command,&QLineEdit::textChanged,panel,updateSend);
    QObject::connect(send,&QPushButton::clicked,panel,[=](){
        const auto request=Mems2JProtocol::parseInteractiveRequest(command->text());
        if(request.isEmpty()||!main)return;
        int confirmedTopology=0;
        const bool authenticated=secure->isChecked();
        // A raw experiment is deliberately submitted by the send button.
        // Do not display actuator-specific precautions for an unknown service.
        // Preserve the dedicated confirmation of already implemented tests.
        if(authenticated&&Mems2JProtocol::interactiveRequiresConfirmation(request)){
            if(Mems2JProtocol::interactiveIgnitionRequest(request)){
                bool ok=false;
                const auto prompt=discrete2JText("Montage vérifié : nombre de voies logiques d'injection","Verified installation: number of logical injection channels","Geprüfter Aufbau: Anzahl logischer Einspritzkanäle","Impianto verificato: numero di canali logici di iniezione","Montaje verificado: número de canales lógicos de inyección","Montagem verificada: número de canais lógicos de injeção","Gecontroleerde opstelling: aantal logische injectiekanalen","取り付け確認済み：論理噴射チャンネル数");
                const auto selected=QInputDialog::getItem(window,QStringLiteral("MEMS 2J"),prompt,
                    QStringList{QStringLiteral("4"),QStringLiteral("6")},0,false,&ok);
                if(!ok)return;
                confirmedTopology=selected.toInt();
            }else confirmedTopology=1;
            const auto precautions=discrete2JText(
                "Moteur arrêté, véhicule immobilisé ou banc sécurisé. Montage, voie et course vérifiés. Charge de test adaptée, alimentation carburant neutralisée, protection indépendante contre une activation prolongée et coupure électrique sûre. Les opérations d’entretien peuvent effacer les défauts ou adaptations. Confirmer ces conditions et la commande saisie.",
                "Engine stopped, vehicle immobilised or bench secured. Circuit, channel and travel verified. Suitable test load, fuel supply disabled, independent protection against prolonged activation and safe power isolation. Maintenance may clear faults or adaptations. Confirm these conditions and the entered command.",
                "Motor aus, Fahrzeug oder Prüfstand gesichert. Schaltung, Kanal und Weg geprüft. Geeignete Prüflast, Kraftstoffzufuhr deaktiviert, unabhängiger Schutz gegen Daueransteuerung und sichere Stromabschaltung. Wartung kann Fehler oder Anpassungen löschen. Bedingungen und Befehl bestätigen.",
                "Motore spento, veicolo o banco in sicurezza. Circuito, canale e corsa verificati. Carico adeguato, carburante disattivato, protezione indipendente contro attivazione prolungata e isolamento sicuro. La manutenzione può cancellare errori o adattamenti. Confermare condizioni e comando.",
                "Motor parado, vehículo o banco asegurado. Circuito, canal y recorrido verificados. Carga adecuada, combustible desactivado, protección independiente contra activación prolongada y corte eléctrico seguro. El mantenimiento puede borrar fallos o adaptaciones. Confirme condiciones y comando.",
                "Motor parado, veículo ou bancada seguros. Circuito, canal e curso verificados. Carga adequada, combustível desativado, proteção independente contra ativação prolongada e corte seguro. A manutenção pode apagar falhas ou adaptações. Confirme condições e comando.",
                "Motor uit, voertuig of testbank beveiligd. Circuit, kanaal en slag gecontroleerd. Geschikte testbelasting, brandstoftoevoer uitgeschakeld, onafhankelijke bescherming tegen langdurige activering en veilige stroomonderbreking. Onderhoud kan fouten of aanpassingen wissen. Bevestig voorwaarden en opdracht.","エンジン停止、車両固定または安全な試験台。取り付け、チャンネル、ストロークを確認済み。適切な試験負荷、燃料供給停止、長時間の作動に対する独立した保護、安全な電源遮断手段を用意してください。整備操作によって故障履歴や学習値が消去される場合があります。これらの条件と入力したコマンドを確認してください。");
            if(QMessageBox::question(window,QString::fromLatin1(request.toHex(' ').toUpper()),
                precautions,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        }
        response->setPlainText(I18n::text(297760011));
        if(!main->requestInteractive2J(request,authenticated,confirmedTopology)){
            response->setPlainText(I18n::text(297760012));return;
        }
        send->setProperty("interactive2JPending",true);
        updateSend();
    });
    if(worker){
        QObject::connect(worker,&MEMSInterface::interactive2JFinished,panel,
            [=](int status,const QByteArray &request,const QByteArray &reply,const QByteArray &cleanup){
                if(!send->property("interactive2JPending").toBool())return;
                const int key=status>=0&&status<=11?297760013+status:297760013;
                // Display actual validated response bytes only; REQ is the
                // requested payload, not proof it reached the serial link.
                QString result=I18n::text(key);
                result+=QStringLiteral("\nREQ: ")+QString::fromLatin1(request.toHex(' ').toUpper());
                if(!reply.isEmpty())result+=QStringLiteral("\nRX: ")+QString::fromLatin1(reply.toHex(' ').toUpper());
                if(!cleanup.isEmpty())result+=QStringLiteral("\nRX (stop): ")+QString::fromLatin1(cleanup.toHex(' ').toUpper());
                response->setPlainText(result);
                send->setProperty("interactive2JPending",false);
                updateSend();
            },Qt::QueuedConnection);
        const auto refresh=[=](){
            const bool connected=worker->isConnected();
            const bool show=!connected||worker->ecuFamily()==MemsEcuFamily::Mems2J;
            const QString offline=window->property("offlineEcuPresentation").toString();
            panel->setVisible(show);
            const bool legacy=!show||(!connected&&!offline.isEmpty()&&offline!=QStringLiteral("2J"));
            for(auto *w:legacyWidgets)w->setVisible(legacy);
        };
        QObject::connect(worker,&MEMSInterface::connected,panel,refresh,Qt::QueuedConnection);
        QObject::connect(worker,&MEMSInterface::disconnected,panel,refresh,Qt::QueuedConnection);
        QObject::connect(main,&MainWindow::offlineEcuPresentationChanged,panel,refresh);
        refresh();
    }
    updateSend();
    // Keep the original interactive command instructions and button intact.
    // Add the editable report-style notepad below them, in their own page.
    QGroupBox *notesBox = new QGroupBox(I18n::text(18120), page);
    notesBox->setObjectName(QStringLiteral("interactiveNotesBox"));
    notesBox->setMinimumHeight(170);
    notesBox->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    QVBoxLayout *notesLayout = new QVBoxLayout(notesBox);
    QPlainTextEdit *notesEditor = new QPlainTextEdit(notesBox);
    notesEditor->setObjectName(QStringLiteral("interactiveNotesEditor"));
    notesEditor->setReadOnly(false);
    // Preserve any text entered in the misplaced 195 notepad, without
    // changing or deleting its previous storage key.
    QSettings notesSettings(QSettings::IniFormat,QSettings::UserScope,PROJECTNAME);
    const QString currentNotesKey = QStringLiteral("Interactive/Notes");
    const QString previousNotesKey = QStringLiteral("Rosco/Notes");
    notesEditor->setPlainText(notesSettings.value(
        notesSettings.contains(currentNotesKey) ? currentNotesKey : previousNotesKey).toString());
    notesLayout->addWidget(notesEditor);
    QObject::connect(notesEditor,&QPlainTextEdit::textChanged,page,[notesEditor]() {
        QSettings settings(QSettings::IniFormat,QSettings::UserScope,PROJECTNAME);
        settings.setValue(QStringLiteral("Interactive/Notes"),notesEditor->toPlainText());
    });
    layout->addStretch(1);
    layout->addWidget(notesBox,2);
}

void updateDtcGroupErrors(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *evidence,int legacy0,int legacy1,int legacy2,int raw0,int raw1,int raw2,int raw3,int raw4,int raw5)
{
    if(!window)return;
    const int legacy[]={legacy0,legacy1,legacy2};
    const int rawLegacy[]={raw0,raw1,raw2,raw3,raw4,raw5};
    const int keys[]={5161,5165,5022,5056,5067,5082};
    for(unsigned group=0;group<=5;++group){
        bool fault=false,known=false;
        int raw=-1;
        QString detail=I18n::text(29048);
        if(connected&&evidence){
            const auto &packet=group<2?evidence->extended80():evidence->extended7d();
            const unsigned offset=group<2?13+group:MemsExtendedDtc::offset(int(group));
            if(MemsPartial::present(packet,offset))raw=packet[offset];
            else if(!evidence->incompleteReceipt()&&rawLegacy[group]>=0&&rawLegacy[group]<=255)raw=rawLegacy[group];
            const auto g=static_cast<Mems16Na::Group>(group);
            if(evidence->identifiedProfile()){
                auto d=evidence->dtc(g);
                // Only complete-sample callers supply rawLegacy values.
                // Keep the same known DTC interpretation without a trace.
                if(d.availability==Mems16Na::Availability::Missing&&!evidence->incompleteReceipt()
                   &&rawLegacy[group]>=0&&rawLegacy[group]<=255)
                    d=Mems16Na::decodeDtcByte(evidence->identifiedProfile(),g,
                         static_cast<std::uint8_t>(rawLegacy[group]));
                fault=d.availability==Mems16Na::Availability::Available&&d.faultBits!=0;
                known=fault||d.noFault()||d.availability==Mems16Na::Availability::NotUsed;
                detail=Mems16Na::dtcText(evidence->identifiedProfile(),g,d);
                if(d.availability!=Mems16Na::Availability::Missing)raw=d.raw;
            }else if(group>=2){
                const auto d=evidence->extendedDtc(int(group),rawLegacy[group]);
                fault=d.faults!=0;
                known=fault||(d.status==MemsExtendedDtc::Status::Decoded&&!d.indicators)||d.status==MemsExtendedDtc::Status::NotUsed;
                detail=MemsExtendedDtc::text(evidence,int(group),rawLegacy[group]);
            }else if(raw>=0){
                const auto d=Mems16Na::decodeDtcByte(nullptr,g,static_cast<std::uint8_t>(raw));
                detail=Mems16Na::dtcText(nullptr,g,d);
                fault=d.faultBits!=0;known=fault||d.noFault();
            }
            // Reuse the complete legacy path's existing individual fault masks.
            if(!evidence->identifiedProfile()&&!evidence->incompleteReceipt()&&group<3&&legacy[group]>=0){
                fault=legacy[group]!=0;known=true;
            }
            // Every complete DLL field stays visible, irrespective of D1 or decoder coverage.
            if(raw<0&&!evidence->incompleteReceipt()&&rawLegacy[group]>=0&&rawLegacy[group]<=255){raw=rawLegacy[group];detail=I18n::text(29063).arg(raw);}
        }
        if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("errorsDtcGroupLed%1").arg(group))){
            led->setProperty("session261Unavailable",!known);
            led->setChecked(fault);led->update();
        }
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("errorsDtcGroupLabel%1").arg(group))){
            const QString value=raw<0?QStringLiteral("--"):MemsExtendedDtc::mask(unsigned(raw));
            const QString title=I18n::text(keys[group])+QStringLiteral(" : ")+value;
            if(label->text()!=title)label->setText(title);
            const QString help=dtcGroupHelp(group)+QStringLiteral("\n")+detail;
            if(label->toolTip()!=help)label->setToolTip(help);
        }
    }
}

// Reuse the existing headers, clear buttons and system shield.
// Switch protocol-specific LED grids inside the same two cards.
// Restore the identical original widgets when leaving the 2J family.
// Preserve the legacy scroll policy except on the two MEMS 2J pages.
static void set2JScroll(QScrollArea *scroll,bool active,bool outer=false)
{
    if(!scroll)return;
    const char *key=outer?"session2JControlScroll":"session2JInnerScroll";
    if(scroll->property(key).toBool()==active)return;
    scroll->setProperty(key,active);
    scroll->setVerticalScrollBarPolicy(active?Qt::ScrollBarAsNeeded:Qt::ScrollBarAlwaysOff);
    if(outer)scroll->setHorizontalScrollBarPolicy(active?Qt::ScrollBarAsNeeded:Qt::ScrollBarAlwaysOff);
}
static void set2JPageScroll(QMainWindow *window,const char *name,bool active)
{
    auto *page=pageFor(window,QString::fromLatin1(name));
    if(!page)return;
    for(QWidget *parent=page->parentWidget();parent;parent=parent->parentWidget()){
        auto *scroll=qobject_cast<QScrollArea*>(parent);
        if(scroll&&scroll->widget()==page){set2JScroll(scroll,active,true);break;}
    }
}
static void setMems2JErrorLayout(QMainWindow *window,bool active,bool detailed2J=false){
    const bool wasActive=window->property("mems2jErrorsLayout").toBool();
    // MEMS 3 also uses active=true but retains its original geometry.
    if(window->property("session2JCompactErrors").toBool()!=detailed2J){
        auto *top=window->findChild<QFrame*>(QStringLiteral("errorsStored"));
        auto *bottom=window->findChild<QFrame*>(QStringLiteral("errorsLive"));
        if(top&&bottom){
            // Preserve each original policy/minimum; do not carry a 2J constraint into another ECU.
            for(auto *card:{top,bottom}){
                if(detailed2J){
                    card->setProperty("before2JSizePolicy",QVariant::fromValue(card->sizePolicy()));
                    card->setProperty("before2JMinimum",card->minimumSize());
                    card->setMinimumSize(0,0);
                    card->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
                }else if(card->property("before2JSizePolicy").isValid()){
                    card->setSizePolicy(card->property("before2JSizePolicy").value<QSizePolicy>());
                    card->setMinimumSize(card->property("before2JMinimum").toSize());
                    card->setProperty("before2JSizePolicy",QVariant());
                    card->setProperty("before2JMinimum",QVariant());
                }
            }
            if(auto *root=qobject_cast<QVBoxLayout*>(top->parentWidget()->layout())){
                root->setStretch(root->indexOf(top),detailed2J?2:7);
                root->setStretch(root->indexOf(bottom),detailed2J?3:5);
                root->setContentsMargins(detailed2J?6:15,detailed2J?5:12,detailed2J?6:15,detailed2J?5:12);
                root->setSpacing(detailed2J?4:10);
            }
            for(auto *card:{top,bottom}){
                if(auto *v=card->layout()){
                    v->setContentsMargins(detailed2J?8:14,detailed2J?6:12,detailed2J?8:14,detailed2J?6:14);
                    v->setSpacing(detailed2J?4:8);
                }
            }
            if(auto *body=window->findChild<QHBoxLayout*>(QStringLiteral("errorsLiveBody"))){
                if(auto *groups=window->findChild<QWidget*>(QStringLiteral("errors2JGroups"))){
                    const int index=body->indexOf(groups);
                    if(index>=0)body->setStretch(index,detailed2J?1:0);
                }
            }
            // Pack the six existing 2J state cells into two rows; restore all 12
            // original grid positions for the other families.
            if(auto *details=window->findChild<QFrame*>(QStringLiteral("errorsReceivedDetails"))){
                if(auto *grid=qobject_cast<QGridLayout*>(details->layout())){
                    const int order[]={1,2,5,6,7,9,0,3,4,8,10,11};
                    for(int i=0;i<12;++i)
                        if(auto *label=details->findChild<QLabel*>(QStringLiteral("errorsDetail%1").arg(i)))
                            grid->removeWidget(label->parentWidget());
                    for(int i=0;i<12;++i){
                        const int key=detailed2J?order[i]:i;
                        if(auto *label=details->findChild<QLabel*>(QStringLiteral("errorsDetail%1").arg(key)))
                            grid->addWidget(label->parentWidget(),i/3,i%3);
                    }
                }
            }
        }
        window->setProperty("session2JCompactErrors",detailed2J);
    }
    // The title bars and footer are fixed in the viewport. Only content lists scroll.
    set2JPageScroll(window,"errors",false);
    for(const char *name:{"errors2JStoredScroll","errors2JSupplementScroll","errors2JGroups"})
        set2JScroll(window->findChild<QScrollArea*>(QString::fromLatin1(name)),detailed2J);
    if(auto *scroll=window->findChild<QWidget*>(QStringLiteral("errors2JStoredScroll")))
        scroll->setVisible(detailed2J);
    if(auto *legacy=window->findChild<QWidget*>(QStringLiteral("errorsLegacySystemState")))
        legacy->setVisible(!detailed2J);
    if(auto *compact=window->findChild<QWidget*>(QStringLiteral("errors2JSystemState")))
        compact->setVisible(detailed2J);
    if(!active&&!wasActive)return;
    if(!active)if(auto *title=cardTitle(window->findChild<QFrame*>(QStringLiteral("errorsStored"))))
        title->setText(I18n::text(7136));
    auto *bottom=window->findChild<QFrame*>(QStringLiteral("errorsLive"));
    auto *stored=window->findChild<QWidget*>(QStringLiteral("layoutWidget_3"));
    auto *legacySignals=window->findChild<QFrame*>(QStringLiteral("errorsCompactSignals"));
    auto *list=window->findChild<QPlainTextEdit*>(QStringLiteral("errorsStructuredFaultList"));
    auto *details2J=window->findChild<QFrame*>(QStringLiteral("errors2JDetailedFaults"));
    QWidget *destination=bottom;
    auto *layout=destination?qobject_cast<QVBoxLayout*>(destination->layout()):nullptr;
    if(!layout)return;
    // The existing structured DTC widget must not depend on either legacy grid.
    if(!list&&active){
        list=new QPlainTextEdit(destination);
        list->setObjectName(QStringLiteral("errorsStructuredFaultList"));
        list->setReadOnly(true);list->setMinimumHeight(60);
    }
    if(!list)return;
    if(list->parentWidget()!=destination){
        if(auto *old=list->parentWidget())if(old->layout())old->layout()->removeWidget(list);
        list->setParent(destination);
    }
    if(layout->indexOf(list)<0)layout->addWidget(list,0);
    list->setMaximumHeight(100);
    if(details2J)details2J->setVisible(detailed2J);
    if(stored)stored->setVisible(!active);
    if(legacySignals)legacySignals->setVisible(!active);
    for(const char *name:{"errors2JStored","errors2JGroups"})
        if(auto *panel=window->findChild<QWidget*>(QString::fromLatin1(name)))panel->setVisible(active);
    list->setVisible(active&&!detailed2J);
    window->setProperty("mems2jErrorsLayout",active);
    for(int i=0;i<12;++i){
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("errorsDetail%1").arg(i)))
            label->parentWidget()->setVisible(!active||i==1||i==2||i==5||i==6||i==7||i==9);
        if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("errors2JStateLed%1").arg(i)))
            led->setVisible(active);
    }
}
void updateErrorDetails(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *s,const mems_data *received)
{
    if(!window)return;
    if(!connected||s)setMems2JErrorLayout(window,false);
    if(auto *list=window->findChild<QPlainTextEdit*>(QStringLiteral("errorsStructuredFaultList"))){
        if(!connected||s){list->clear();list->hide();}
    }
    const QString missing=QStringLiteral("--");
    QString values[12],helps[12];int titles[12]={};
    bool lampKnown[2]={},lampFault[2]={};
    for(auto &value:values)value=missing;
    auto set=[&](int i,const QString &value,const QString &help=QString(),int key=0){
        values[i]=value;helps[i]=help;titles[i]=key;
    };
    auto lamp=[&](int i,bool known,bool fault){
        lampKnown[i-3]=known;lampFault[i-3]=fault;
    };
    if(connected&&s){
        const auto &a=s->extended80(),&b=s->extended7d();
        const auto f=s->firmwareName().c_str();
        auto raw=[&](const std::vector<std::uint8_t> &p,unsigned offset,int fallback){
            if(MemsPartial::present(p,offset))return QString::number(p[offset]);
            return received&&!s->incompleteReceipt()&&fallback>=0?QString::number(fallback):missing;
        };
        const QString indirect=raw(b,16,received?received->uk7:-1);
        set(0,indirect,MemsExtendedDtc::text(s,6,received?received->uk7:-1));
        const auto d3=s->extendedDtc(3,received?received->dtc3:-1),
                   d4=s->extendedDtc(4,received?received->dtc4:-1);
        if(MemsExtendedDtc::turbo(f)&&d3.status!=MemsExtendedDtc::Status::Missing&&d3.raw!=255)
            set(1,QString::number(int(bool(d3.raw&2))),MemsExtendedDtc::text(s,3,received?received->dtc3:-1));
        if(MemsExtendedDtc::da19(f)&&d4.status!=MemsExtendedDtc::Status::Missing&&d4.raw!=255)
            set(2,QString::number(int(bool(d4.raw&0x40))),MemsExtendedDtc::text(s,4,received?received->dtc4:-1));
        if(MemsExtendedDtc::turbo(f)&&d4.status!=MemsExtendedDtc::Status::Missing&&d4.raw!=255){
            for(int i=3;i<=4;++i){
                const bool fault=(d4.faults&(1u<<(i-3)))!=0;
                const bool known=fault||d4.status==MemsExtendedDtc::Status::Decoded;
                lamp(i,known,fault);
                set(i,known?QString::number(int(fault)):missing,MemsExtendedDtc::text(s,4,received?received->dtc4:-1));
            }
        }
        set(5,raw(a,10,received?received->idle_switch:-1),I18n::text(5149)+QStringLiteral(" (80/0A)"));
        set(6,raw(b,10,received?received->closed_loop:-1),I18n::text(5040)+QStringLiteral(" (7D/0A)"));
        set(7,raw(a,12,received?received->park_neutral_switch:-1),I18n::text(29045));
        set(8,raw(a,11,received?received->uk1:-1),I18n::text(29045));
        set(9,raw(a,27,received?received->uk5:-1),I18n::text(29045));
        if(s->identifiedProfile()){
            const auto m=Mems16Na::receivedMeasurements(*s,received);
            using namespace Mems16Na;
            if(m.ac.availability==Availability::Available)set(7,state(m.ac,29036,29037),I18n::text(29045));
            if(m.pn.availability==Availability::Available)set(8,m.pn.calculated?QStringLiteral("P/N"):I18n::text(29035),I18n::text(29045));
            if(m.ignitionOff.availability==Availability::Available)set(9,state(m.ignitionOff,29038,29039),I18n::text(29045));
        }else{
            // The raw values above remain available for every firmware.
            // A qualified field can be decoded without requiring its entire pair.
            const auto m=Mems220::decode(*s,received);
            if(m.ac.availability==Mems16Na::Availability::Available)set(7,Mems220::inputState(m.ac),I18n::text(2972307),2972302);
            if(m.dn.availability==Mems16Na::Availability::Available)set(8,Mems220::inputState(m.dn),I18n::text(2972307),2972301);
            if(m.ignition80.availability==Mems16Na::Availability::Available)set(9,Mems220::inputState(m.ignition80),I18n::text(2972307),2972303);
        }
        const bool q=s->coolantFaultMappingQualified();
        const bool history=s->coolantFaultObserved();
        set(10,s->coolantFaultSeenAt()?QDateTime::fromMSecsSinceEpoch(s->coolantFaultSeenAt()).toString(QStringLiteral("hh:mm:ss")):
            history?QStringLiteral("0"):missing,I18n::text(q?2972902:2974103),q?2972901:2974101);
        set(11,s->coolantFaultAtFirstSample()?I18n::text(2972904):history?QStringLiteral("0"):missing,
            I18n::text(q?2972905:2974103),q?2972903:2974102);
    }
    for(int i=0;i<12;++i){
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("errorsDetail%1").arg(i))){
            // Shared state labels revert to their original help for non-2J.
            if(label->property("session2JErrorHelpTitle").isValid())
                label->setProperty("session2JErrorHelpTitle",QVariant());
            const QString title=i==0?QStringLiteral("7D/10 — ")+I18n::text(kErrorDetailKeys[i]):I18n::text(titles[i]?titles[i]:kErrorDetailKeys[i]);
            const QString shown=title+QStringLiteral(" : ")+values[i];
            if(label->text()!=shown)label->setText(shown);
            const QString tip=title+QStringLiteral("\n")+(helps[i].isEmpty()?I18n::text(29048):helps[i]);
            if(label->toolTip()!=tip)label->setToolTip(tip);
        }
    }
    for(int i=3;i<=4;++i){
        if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("errorsDetailLed%1").arg(i))){
            const bool known=lampKnown[i-3],fault=known&&lampFault[i-3];
            if(led->property("session261Unavailable").toBool()!=!known){led->setProperty("session261Unavailable",!known);led->update();}
            if(led->isChecked()!=fault)led->setChecked(fault);
        }
    }
}

// Keep observed set, clear and missing bits separate, including short replies.
static void update2JFaultIndicators(QMainWindow *window,bool received,const QVariantMap *values)
{
    QByteArray packet;
    if(received&&values)
        packet=MemsStructuredSample::diagnosticPayload(values->value(QStringLiteral("faults_raw")));
    if(packet.size()<2||Mems2JProtocol::byte(packet,0)!=0x61||Mems2JProtocol::byte(packet,1)!=0x19)
        packet.clear();
    auto updateLamp=[&](const QString &name,bool known,bool fault){
        if(auto *led=window->findChild<QLedIndicator*>(name)){
            if(led->property("session261Unavailable").toBool()!=!known){
                led->setProperty("session261Unavailable",!known);led->update();
            }
            if(led->isChecked()!=(known&&fault))led->setChecked(known&&fault);
        }
    };
    using State=Mems2JProtocol::FaultBitState;
    using Role=Mems2JProtocol::FaultBitRole;
    const auto components=Mems2JProtocol::faultComponents(packet);
    for(auto it=components.cbegin();it!=components.cend();++it){
        const auto state=Mems2JProtocol::faultComponentState(it.value());
        updateLamp(QStringLiteral("errors2JComponentLed_")+it.key(),state!=State::Unavailable,state==State::Set);
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("errors2JComponentLabel_")+it.key())){
            const QString title=fault2JComponentTitle(it.value());
            QStringList active;
            bool missing=false;
            for(const auto &obs:it.value()){
                const auto &bit=obs.bit;
                const QString description=Mems2JFaultPresentation::label(QString::fromUtf8(bit.text));
                const bool known=obs.state!=State::Unavailable;
                const bool historical=obs.role==Role::Historical||obs.role==Role::VariantHistorical;
                if(obs.state==State::Set){
                    QString nature=description.section(QStringLiteral(" : "),1);
                    if(nature.isEmpty())nature=description;
                    // The low/high voltage bits are memorized, not live.
                    // Short translated historical marker; the DTC groups retain
                    // the full descriptions and the help retains the exact masks.
                    if(historical&&bit.index<10)nature+=QStringLiteral(" (")+I18n::text(297419741)+QLatin1Char(')');
                    active<<nature;
                }
                if(!known&&obs.role!=Role::VariantHistorical)missing=true;
            }
            if(missing||state==State::Unavailable)active<<QStringLiteral("--");
            const QString shown=active.isEmpty()?title:title+QStringLiteral(" : ")+active.join(QStringLiteral(" ; "));
            if(label->text()!=shown)label->setText(shown);
            set2JErrorHelp(label,title,Mems2JErrorHelp::component(it.key()));
        }
    }
    for(int i=0;i<9;++i){
        const auto &g=kError2JGroups[i];
        // Byte 28 is an optional additional historical register, not a
        // prerequisite for the ordinary 28-byte reply.
        const int length=g.length+(i==8&&packet.size()>28?1:0);
        const QByteArray raw=packet.size()>g.offset?packet.mid(g.offset,length):QByteArray();
        QStringList namedFaults;
        bool unknown=false,hasMapped=false;
        for(int j=0;j<raw.size();++j){
            const int index=g.offset+j;
            unsigned mapped=0;
            const unsigned data=Mems2JProtocol::byte(raw,j);
            for(const auto &bit:Mems2JProtocol::faultBitLabels())if(bit.index==index){
                mapped|=bit.mask;hasMapped=true;
                if(data&bit.mask)namedFaults<<Mems2JFaultPresentation::label(QString::fromUtf8(bit.text));
            }
            if(data&~mapped)unknown=true;
        }
        const bool full=raw.size()==length;
        const bool fault=!namedFaults.isEmpty();
        const QString title=Mems2JErrorHelp::groupTitle(i);
        updateLamp(QStringLiteral("errors2JGroupLed%1").arg(i),fault||(full&&hasMapped&&!unknown),fault);
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("errors2JGroupLabel%1").arg(i))){
            const QString shown=title+QStringLiteral(" : ")+Mems2JErrorHelp::groupStatus(namedFaults,full,hasMapped,unknown);
            if(label->text()!=shown)label->setText(shown);
            set2JErrorHelp(label,title,Mems2JErrorHelp::group(i,g.offset,g.length));
        }
    }
    if(auto *label=window->findChild<QLabel*>(QStringLiteral("errors2JUnassigned"))){
        // Preserve notice of any uninterpreted bits, including extra bytes
        // outside the displayed group ranges. Raw evidence stays in the log.
        const QString shown=Mems2JProtocol::unassignedFaultBits(packet).isEmpty()?QString():
            Mems2JErrorHelp::groupStatus({},true,false,true);
        if(label->text()!=shown)label->setText(shown);
    }
}
void updateErrorStructuredFaults(QMainWindow *window,const QString &family,const QStringList &faults,bool received,bool complete,const QVariantMap *values,bool offline)
{
    if(!window)return;
    const bool is2J=family==QStringLiteral("MEMS 2J");
    const bool catalogue3=offline&&family==QStringLiteral("MEMS 3");
    // All existing 2J DTC consumers in this page must use the same receipt.
    // A cached description list is not proof of a set bit in this packet.
    const auto receipt=is2J&&values?Mems2JProtocol::faultReportReceipt(*values,QDateTime::currentMSecsSinceEpoch()):
        Mems2JProtocol::FaultReportReceipt{};
    const QStringList displayedFaults=is2J?Mems2JFaultPresentation::labels(receipt.faults):faults;
    if(is2J){
        received=received&&receipt.current&&!offline;
        complete=received&&complete&&receipt.complete;
        // One qualification for the three system previews (they share
        // m_engine_error), component lamps and fault list. Do not clear
        // and reapply a lamp on cached, unchanged observations.
        const auto state=MemsPartial::structuredFaultLamp(received,
            complete&&receipt.interpreted(),!receipt.faults.isEmpty());
        if(auto *system=window->findChild<QLedIndicator*>(QStringLiteral("m_engine_error"))){
            const bool unknown=state==MemsPartial::Lamp::Unknown;
            const bool on=state==MemsPartial::Lamp::On;
            if(system->property("session261Unavailable").toBool()!=unknown){
                system->setProperty("session261Unavailable",unknown);system->update();
            }
            if(system->isChecked()!=on)system->setChecked(on);
        }
    }
    // Reuse the same structured DTC widget, without showing 2J bit panels
    // for the MEMS 3 documentary view.
    setMems2JErrorLayout(window,is2J||catalogue3,is2J);
    if(is2J||catalogue3)if(auto *title=cardTitle(window->findChild<QFrame*>(QStringLiteral("errorsStored"))))
        title->setText(is2J?QStringLiteral("DTC MEMS 2J"):I18n::text(7136));
    if(catalogue3){
        for(const char *name:{"errors2JStored","errors2JGroups"})
            if(auto *panel=window->findChild<QWidget*>(QString::fromLatin1(name)))panel->hide();
    }
    if(is2J){
        update2JFaultIndicators(window,received,values);
        update2JSupplementPanel(window,values,offline);
        struct State {int row,key;const char *field;};
        const State states[]={{1,29144,"primary_sync"},{2,29145,"secondary_sync"},
                             {5,29142,"throttle_closed"},{6,29146,"closed_loop"},
                             {7,29143,"ac_requested"},{9,29141,"ignition_on"}};
        for(const auto &s:states){
            if(auto *label=window->findChild<QLabel*>(QStringLiteral("errorsDetail%1").arg(s.row))){
                const auto key=QString::fromLatin1(s.field);
                const bool valid=values&&MemsStructuredSample::fieldAvailableForDisplay(*values,key,QDateTime::currentMSecsSinceEpoch());
                const QString title=I18n::text(s.key);
                const QString shown=title+QStringLiteral(" : ")+(valid?I18n::text(values->value(key).toBool()?29038:29039):QStringLiteral("--"));
                if(label->text()!=shown)label->setText(shown);
                set2JErrorHelp(label,title,Mems2JRowHelp::text(key));
                if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("errors2JStateLed%1").arg(s.row))){
                    if(led->property("session261Unavailable").toBool()!=!valid){
                        led->setProperty("session261Unavailable",!valid);led->update();
                    }
                    // These six observations are operating states, not
                    // independently established faults. Retain the unlit lamp
                    // and the decoded state text, regardless of its boolean.
                    if(led->isChecked())led->setChecked(false);
                }
            }
        }
    }
    // The 2J panel updates labels in place; no text document reset.
    if(is2J)return;
    if(auto *list=window->findChild<QPlainTextEdit*>(QStringLiteral("errorsStructuredFaultList"))){
        QStringList lines{family+QStringLiteral(" — DTC")};
        if(received)lines<<displayedFaults;
        if(!received||!complete)lines<<I18n::text(29048);
        else if(displayedFaults.isEmpty())lines<<I18n::text(29003);
        if(catalogue3){
            // Exact IDs already implemented by Mems3Protocol::faultDescription.
            // These are descriptions, never present/stored fault observations.
            for(quint16 code:{quint16(0x1232),quint16(0x0650),quint16(0x0481),quint16(0x1508),quint16(0x1186),quint16(0x1185),quint16(0x1192),quint16(0x0445),quint16(0x0480),quint16(0x1610),quint16(0x0113),quint16(0x0118),quint16(0x0122),quint16(0x0562),quint16(0x0197),quint16(0x0462),quint16(0x0340),quint16(0x0106),quint16(0x1316),quint16(0x0170),quint16(0x0655)})
                lines<<QStringLiteral("%1 : %2 — --").arg(QStringLiteral("%1").arg(code,4,16,QChar('0')).toUpper(),Mems3Protocol::faultDescription(code));
        }
        const QString content=lines.join(QLatin1Char('\n'));
        if(list->toPlainText()!=content)list->setPlainText(content);
        list->show();
    }
}

unsigned updateAdditionalErrors(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *evidence,int legacy0,int legacy1,int legacy2,int raw0,int raw1,int raw2,int raw3,int raw4,int raw5,const mems_data *received)
{
    if(!window)return 0;
    updateDtcGroupErrors(window,connected,evidence,legacy0,legacy1,legacy2,raw0,raw1,raw2,raw3,raw4,raw5);
    updateErrorDetails(window,connected,evidence,received);
    const char *f=evidence?evidence->firmwareName().c_str():"";
    const auto d5=evidence?evidence->extendedDtc(5,raw5):MemsExtendedDtc::Result{MemsExtendedDtc::Status::Missing,0,0,0,0};
    const auto d3=evidence?evidence->extendedDtc(3,raw3):MemsExtendedDtc::Result{MemsExtendedDtc::Status::Missing,0,0,0,0};
    const unsigned supported=MemsExtendedDtc::extraFaultMask(f);
    for(int i=0;i<6;++i){
        const unsigned bit=2u<<i;
        const bool available=connected&&(supported&bit)&&d5.status!=MemsExtendedDtc::Status::Missing&&d5.raw!=255;
        if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("extraDtc5Led%1").arg(bit)))led->setChecked(available&&(d5.faults&bit));
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("extraDtc5Label%1").arg(bit))){
            const QString name=I18n::text(29245+i);
            const QString display=QStringLiteral("%1 - ").arg(25+i)+name;
            if(label->text()!=display)label->setText(display);
            const QString detail=!connected?QString():(supported&bit)?(available?I18n::text(29021):I18n::text(29048)):name;
            if(label->toolTip()!=detail)label->setToolTip(detail);
        }
    }
    const bool stateSupported=MemsExtendedDtc::sync19(f);
    const bool stateAvailable=connected&&stateSupported&&d3.status==MemsExtendedDtc::Status::Decoded;
    if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("extraDtc3TeethLed"))){
        const bool detected=stateAvailable&&(d3.states&4);
        led->setOnColor1(detected?QColor("#6bdd45"):QColor(255,0,0));
        led->setOnColor2(detected?QColor("#348a22"):QColor(176,0,2));
        // Off (dark red) means no valid state; illuminated red means no recent teeth.
        led->setChecked(stateAvailable);
        led->update();
    }
    if(auto *label=window->findChild<QLabel*>(QStringLiteral("extraDtc3TeethLabel"))){
        label->setText(I18n::text(29240));
        label->setToolTip(connected&&stateSupported&&!stateAvailable?I18n::text(29048):QString());
    }
    return connected?d5.faults&supported:0u;
}

void updateGaugeTestAvailability(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *evidence,const mems_data *received)
{
    if(!window)return;
    auto *main=qobject_cast<MainWindow*>(window);
    auto *worker=main?main->memsInterface():nullptr;
    const int request=connected&&worker?worker->instrumentRequest():0;
    const bool normal=connected&&worker&&worker->instrumentNormalMode();
    const bool dirty=connected&&worker&&worker->instrumentOtherForced();
    for(const char *name:{"actuatorListCard","actuatorStepperControls"})
        if(auto *section=window->findChild<QWidget*>(QString::fromLatin1(name)))section->setEnabled(request==0);
    const bool dark=qApp&&qApp->property("ecuDarkTheme").toBool();
    const QString style=dark?QStringLiteral("color:#ff9828;background:transparent;border:0;"):
                             QStringLiteral("color:#a04a00;background:transparent;border:0;");
    auto update=[&](bool tach){
        const auto action=tach?Mems218::InstrumentAction::Tachometer:Mems218::InstrumentAction::GaugeMin;
        const bool ownRequest=tach?request==3:request==1||request==2;
        int key=2971805;
        bool ready=false;
        if(connected){
            if(!evidence)key=2971808;
            else if(!worker||!Mems218::instrumentSupported(action,worker->ecuFamily()))key=tach?2972407:2971807;
            else if(ownRequest)key=2972420;
            else if(request!=0||!normal)key=2972426;
            else if(!Mems218::instrumentSafetyFieldsAvailable(action,*evidence,worker->ecuFamily(),received))key=2971808;
            else if(!Mems218::instrumentSafeSample(action,*evidence,worker->ecuFamily(),received))key=2971809;
            else{ready=true;key=dirty?2972427:2972419;}
        }
        const QString message=I18n::text(key);
        int shortKey=key;
        switch(key){
        case 2971805:shortKey=2972428;break;
        case 2971806:case 2971807:case 2972407:shortKey=2972429;break;
        case 2971808:shortKey=2972430;break;
        case 2971809:shortKey=2972431;break;
        case 2972419:shortKey=2972432;break;
        case 2972426:shortKey=2972433;break;
        case 2972427:shortKey=2972434;break;
        default:break;
        }
        const QString shortMessage=I18n::text(shortKey);
        if(auto *reason=window->findChild<QLabel*>(tach?QStringLiteral("revCounterTestReason"):QStringLiteral("gaugeTestReason"))){
            if(reason->text()!=shortMessage)reason->setText(shortMessage);
            reason->setToolTip(message);
            reason->setProperty("helpBubbleNoIcon",true);
            if(reason->styleSheet()!=style)reason->setStyleSheet(style);
        }
        if(auto *safety=window->findChild<QLabel*>(tach?QStringLiteral("revCounterTestSafety"):QStringLiteral("gaugeTestSafety")))
            if(safety->styleSheet()!=style)safety->setStyleSheet(style);
        const QList<const char*> starts=tach?QList<const char*>{"revCounterTestStart"}:QList<const char*>{"gaugeTestMinimum","gaugeTestMaximum"};
        for(const char *name:starts)if(auto *button=window->findChild<QPushButton*>(QString::fromLatin1(name))){
            button->setEnabled(ready);button->setToolTip(message);
        }
        if(auto *stop=window->findChild<QPushButton*>(tach?QStringLiteral("revCounterTestStop"):QStringLiteral("gaugeTestStop"))){
            stop->setEnabled(connected&&ownRequest);stop->setToolTip(message);
        }
    };
    update(false);update(true);
}

void update2JIdleMonitoring(QMainWindow *window,const QVariantMap &values,bool offline){
    if(!window)return;
    const auto now=QDateTime::currentMSecsSinceEpoch();
    for(bool learning:{false,true})
        if(auto *heading=window->findChild<QLabel*>(learning?QStringLiteral("idle2JLearningHeading"):QStringLiteral("idle2JMonitorHeading")))
            heading->setText(idleMonitor2JSection(learning));
    for(const auto &row:kIdleMonitor2JRows){
        const QString key=QString::fromLatin1(row.key);
        const bool known=!offline&&MemsStructuredSample::currentComplementaryDiagnostic2J(values,key,now);
        const bool asserted=known&&values.value(key).toBool();
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("idle2JLabel_")+key)){
            const auto title=idleMonitor2JTitle(row);
            if(label->text()!=title)label->setText(title);
            set2JErrorHelp(label,title,idleMonitor2JHelp(key));
        }
        if(auto *led=window->findChild<QLedIndicator*>(QStringLiteral("idle2JLed_")+key)){
            if(led->property("session261Unavailable").toBool()!=!known){
                led->setProperty("session261Unavailable",!known);led->update();
            }
            if(led->isChecked()!=(row.type==0&&asserted))led->setChecked(row.type==0&&asserted);
        }
        if(auto *label=window->findChild<QLabel*>(QStringLiteral("idle2JValue_")+key)){
            QString shown=QStringLiteral("--");
            if(known)shown=row.type==0?I18n::text(asserted?29038:29039):
                QString::number(values.value(key).toInt());
            if(known&&row.type==2)shown+=QStringLiteral(" ")+discrete2JText("tr/min","rpm","U/min","giri/min","rpm","rpm","t/min","rpm");
            if(known&&row.type==3)shown=QString::number(values.value(key).toDouble(),'f',1)+QStringLiteral(" ")+
                discrete2JText("pas","steps","Schritte","passi","pasos","passos","stappen","ステップ");
            if(label->text()!=shown)label->setText(shown);
        }
    }
}
void update2JActuatorControls(QMainWindow *window,bool show2J,bool connected)
{
    if(!window)return;
    auto *panel=window->findChild<QWidget*>(QStringLiteral("actuatorDiscrete2JControls"));
    auto *main=qobject_cast<MainWindow*>(window);
    auto *worker=main?main->memsInterface():nullptr;
    if(!panel||!worker)return;
    connected=show2J&&connected&&worker->isConnected()&&worker->ecuFamily()==MemsEcuFamily::Mems2J;
    const bool wasConnected=panel->property("discreteConnected").toBool();
    const auto token=panel->property("discreteToken").toULongLong();
    if(!connected&&token)worker->cancel2JDiscreteTest(token);
    if(connected!=wasConnected){
        const auto epoch=panel->property("discreteEpoch").toULongLong();
        panel->setProperty("discreteEpoch",QVariant::fromValue<qulonglong>(epoch+1));
        panel->setProperty("iac2JPrecautionsConfirmed",false);
    }
    if(connected&&!wasConnected&&!token){
        // A new session resets protocol recovery; retain the warning until
        // the next explicitly confirmed test, rather than implying physical release.
        const bool previousRecovery=panel->property("discreteRecovery").toBool();
        panel->setProperty("discreteRecovery",false);
        if(!previousRecovery)if(auto *status=panel->findChild<QLabel*>(QStringLiteral("actuatorDiscrete2JResult")))status->clear();
    }
    panel->setProperty("discreteConnected",connected);
    // Only the 2J presentation changes. The original widgets and their
    // wiring stay installed for all other generations.
    for(const char *name:{"actuatorGaugeTestCard","actuatorRevCounterTestCard","instrumentTestResult"})
        if(auto *widget=window->findChild<QWidget*>(QString::fromLatin1(name)))widget->setVisible(!show2J);
    if(auto *monitor=window->findChild<QScrollArea*>(QStringLiteral("actuator2JIdleMonitor"))){
        monitor->setVisible(show2J);
        set2JScroll(monitor,show2J);
    }
    set2JPageScroll(window,"actuators",show2J);
    // Hidden instruments must not reserve vertical space in the 2J card.
    // Restore the original stretch and size policy for every other ECU.
    if(auto *right=window->findChild<QFrame*>(QStringLiteral("actuatorIacCard"))){
        if(auto *rv=qobject_cast<QVBoxLayout*>(right->layout())){
            if(auto *instruments=right->findChild<QLayout*>(QStringLiteral("actuatorInstrumentLayout"))){
                const int index=rv->indexOf(instruments);
                if(index>=0&&rv->stretch(index)!=(show2J?0:1))rv->setStretch(index,show2J?0:1);
            }
            if(auto *stepper=right->findChild<QWidget*>(QStringLiteral("actuatorStepperControls"))){
                const auto vertical=show2J?QSizePolicy::Fixed:QSizePolicy::Preferred;
                if(stepper->sizePolicy().verticalPolicy()!=vertical){
                    stepper->setSizePolicy(QSizePolicy::Expanding,vertical);
                    stepper->updateGeometry();
                }
            }
        }
    }
    if(!connected)update2JIdleMonitoring(window,QVariantMap{},true);
    // C1/C2 remain unchanged; B2 uses the separate 2J transaction token.
    // Other generations retain their original enable/disable lifecycle.
    if(show2J)for(const auto *name:{"m_testIgnitionCoilButton","m_testFuelInjectorButton"})
        if(auto *button=window->findChild<QPushButton*>(QString::fromLatin1(name)))button->setEnabled(false);
    const bool previouslyShown=panel->property("discreteShown").toBool();
    if(show2J!=previouslyShown){
        if(auto *legacy=window->findChild<QWidget*>(QStringLiteral("layoutWidget_4")))legacy->setVisible(!show2J);
        // The hidden legacy grid sits inside a stretched horizontal layout.
        // Remove its vertical stretch only in the 2J presentation.
        if(auto *leftLayout=qobject_cast<QVBoxLayout*>(panel->parentWidget()->layout())){
            const int index=leftLayout->indexOf(panel);
            if(index>0&&leftLayout->itemAt(index-1)->layout())
                leftLayout->setStretch(index-1,show2J?0:1);
        }
        if(auto *slider=window->findChild<QSlider*>(QStringLiteral("m_iacPositionSlider")))
            slider->setEnabled(!show2J);
        panel->setVisible(show2J);
        panel->setProperty("discreteShown",show2J);
    }
    refreshDiscrete2JButtons(panel,worker);
}

void buildEcuControlPages(QMainWindow *window)
{
    if (!window)
        return;
    // Create both original control pages in their actual owner module.
    // No late global event filter or repeated 240/900 ms corrective passes.
    composeErrors(window);
    composeActuators(window);
    update2JActuatorControls(window,window->property("offlineEcuPresentation").toString()==QStringLiteral("2J"),false);
    updateGaugeTestAvailability(window,false,nullptr);
    composeInteractive(window);
    applyErrorsVisualPhaseOne(window);
}
