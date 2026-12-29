#include <QStackedWidget>
#include "uishell.h"
#include "uishellsmoketest.h"

#include "mainwindow.h"
#include "ecupages.h"
#include "helpviewer.h"
#include "optionsdialog.h"
#include "styles.h"
#include "applicationvisualstyle.h"
#include "sessioninformationmessage.h"
#include "summarytab.h"
#include "analysistab.h"
#include "tooltipbubblemanager.h"
#include "expert/IaMemsService.h"
#include "diagnosticpanel.h"
#include "workshoptestpage.h"
#include "faulttextpresentation.h"
#include "rawpage.h"
#include <QTextEdit>
#include <QTextCursor>
#include <QPainter>
#include <QAbstractItemDelegate>
#include <QStyleOptionViewItem>
#include "mems_raw_decode.h"
#include "mems16na_received.h"
#include "mems16na_presentation.h"
#include "mems_structured_sample_qt.h"
#include "mems2jprotocol.h"
#include "testbook2jsensors.h"
#include "mems2jfaultpresentation.h"
#include "mems2jrowhelp.h"
#include "mems2jerrorhelp.h"
#include <qledindicator/qledindicator.h>
#include "memscorrection_presentation.h"
#include <algorithm>
#include "mems_partial_values.h"
#include <QHelpEvent>
#include <QRegularExpression>
#include <QToolTip>
#include <QVBoxLayout>
#include "i18n.h"
#include "database/DatabaseManager.h"
#include "database/MemsReferenceDatabase.h"
#include "database/MemsReferencePackageRefresh.h"
#include "database/MemsReferenceLanguageSync.h"
#include "database/MemsGlobalSearchIndex.h"

#include <QApplication>
#include <QAction>
#include <QMenu>
#include <QDialog>
#include "workshopinputdialog.h"
#include <QSlider>
#include <QUrl>
#include <QCoreApplication>
#include <QEvent>
#include <QEventLoop>
#include <QFrame>
#include <QGroupBox>
#include <QListWidget>
#include <QLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QToolButton>
#include <QLabel>
#include <QLCDNumber>
#include <QLineEdit>
#include <QRadioButton>
#include <QCheckBox>
#include <QComboBox>
#include <QImage>
#include <QPixmap>
#include <QTextBrowser>
#include <QTextEdit>
#include <QPlainTextEdit>
#include <QHeaderView>
#include <QTableWidget>
#include <QTableView>
#include <QtMath>
#include <QScrollArea>
#include <QScrollBar>
#include <QPointer>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTabBar>
#include <QTimer>
#include <QWidget>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QTemporaryFile>
#include <QTemporaryDir>

namespace {

void logSmoke(const QString &message)
{
    QFile file(QDir::current().filePath(QStringLiteral("session_ui_smoke_trace.log")));
    if (file.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text)){
        file.write((QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)+
                    QStringLiteral(" ")+message+QStringLiteral("\n")).toUtf8());
    }
}

QWidget *actualPage(QWidget *tab)
{
    if (QScrollArea *scroll=qobject_cast<QScrollArea*>(tab))
        return scroll->widget();
    return tab;
}


bool verifyDiagnosticFaultText(MainWindow &window)
{
    const bool oldDark=qApp->property("ecuDarkTheme").toBool();
    bool ok=true;
    DiagnosticPanel panel(&window);
    auto *table=panel.findChild<QTableWidget*>();
    auto *report=panel.findChild<QPlainTextEdit*>();
    if(!table||!report)return false;
    for(bool dark:{true,false}){
        qApp->setProperty("ecuDarkTheme",dark);
        applyApplicationVisualStyle(&window);
        mems_data sample{};sample.battery_voltage=125;sample.coolant_temp=75;sample.dtc1=128;
        panel.updateData(&sample);
        int row=-1;
        for(int i=0;i<table->rowCount();++i)
            if(table->item(i,0)&&table->item(i,0)->text()==QStringLiteral("DTC 1")){row=i;break;}
        if(row<0){ok=false;continue;}
        auto *item=table->item(row,2);
        const auto font=item->font();const auto text=item->text();const auto tip=item->toolTip();
        const auto plain=report->toPlainText();
        panel.refreshFaultTextColors();
        const QColor orange=FaultTextPresentation::orange(dark);
        ok=ok&&item->data(FaultTextPresentation::FaultRole).toBool()&&item->foreground().color()==orange
            &&font==item->font()&&text==item->text()&&tip==item->toolTip()&&plain==report->toPlainText();
        bool coloredReport=false;
        for(const auto &selection:report->extraSelections())
            if(selection.cursor.selectedText().startsWith(QStringLiteral("DTC 1 |"))&&
               selection.format.foreground().color()==orange)coloredReport=true;
        ok=ok&&coloredReport;
        // Render the actual Qt delegate, not merely the stored foreground role.
        QImage image(340,48,QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QStyleOptionViewItem option;option.initFrom(table);
        option.rect=image.rect();option.widget=table;option.font=table->font();
        option.state=QStyle::State_Enabled|QStyle::State_Active;
        QPainter painter(&image);
        const auto index=table->model()->index(row,2);
        table->itemDelegate()->paint(&painter,option,index);
        painter.end();
        int orangePixels=0;
        for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x){
            const QColor pixel=image.pixelColor(x,y);
            if(qAbs(pixel.red()-orange.red())<18&&qAbs(pixel.green()-orange.green())<18&&
               qAbs(pixel.blue()-orange.blue())<18&&pixel.alpha()>200)++orangePixels;
        }
        ok=ok&&orangePixels>0;
        sample.dtc1=0;panel.updateData(&sample);
        for(int i=0;i<table->rowCount();++i)if(table->item(i,0)->text()==QStringLiteral("DTC 1"))
            ok=ok&&!table->item(i,2)->data(FaultTextPresentation::FaultRole).toBool()
                 &&table->item(i,2)->foreground().color()!=orange;

        // Both existing data pages use the same presentation-only flag.
        auto *summary=window.findChild<SummaryTab*>();
        auto *raw=window.findChild<QWidget*>(QStringLiteral("raw"));
        auto *received=raw?raw->findChild<QLabel*>(QStringLiteral("m_80_0E")):nullptr;
        auto *result=raw?raw->findChild<QLabel*>(QStringLiteral("r_80_0E")):nullptr;
        if(!summary||!received||!result){ok=false;continue;}
        summary->showNaDocumentation();
        summary->setOrdinaryFaultText(2u,true);
        int highlighted=0;
        for(auto *t:summary->findChildren<QTableWidget*>())
            for(int i=0;i<t->rowCount();++i)for(int col=0;col<t->columnCount();++col)
                if(auto *v=t->item(i,col))
                    if(v->data(FaultTextPresentation::FaultRole).toBool()){
                        ++highlighted;ok=ok&&col!=1&&v->foreground().color()==orange;
                    }
        ok=ok&&highlighted==6;
        summary->setOrdinaryFaultText(0,false);
        for(auto *t:summary->findChildren<QTableWidget*>())
            for(int i=0;i<t->rowCount();++i)for(int col=0;col<t->columnCount();++col)
                if(auto *v=t->item(i,col))ok=ok&&!v->data(FaultTextPresentation::FaultRole).toBool();
        const QString original=result->styleSheet(),rawText=result->text(),rawTip=result->toolTip();
        const QFont rawFont=result->font();
        setRawFaultText(raw,{QStringLiteral("m_80_0E")});
        ok=ok&&received->property("ecuConfirmedFaultText").toBool()&&
            result->property("ecuConfirmedFaultText").toBool()&&
            result->styleSheet().contains(QStringLiteral("color:")+orange.name()+QLatin1Char(';'))&&
            result->text()==rawText&&result->toolTip()==rawTip&&result->font()==rawFont;
        setRawFaultText(raw,{});
        ok=ok&&!result->property("ecuConfirmedFaultText").toBool()&&result->styleSheet()==original;
    }
    panel.endNaSession();
    qApp->setProperty("ecuDarkTheme",oldDark);
    applyApplicationVisualStyle(&window);
    logSmoke(ok?QStringLiteral("DIAGNOSTIC_FAULT_TEXT_COLOR_PASS"):QStringLiteral("DIAGNOSTIC_FAULT_TEXT_COLOR_FAIL"));
    return ok;
}

bool verifySettingsLayout(MainWindow &window)
{
    auto *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
    if(!tabs)return false;
    bool ok=true;
    auto require=[&](bool value,const QString &description){
        if(!value){ok=false;logSmoke(QStringLiteral("SESSION_224 FAIL ")+description);}
    };
    QDir().mkpath(QStringLiteral("session224-visual"));
    // Verify the actual Settings page, without modifying any existing ECU button.
    auto *settings=window.findChild<QWidget*>(QStringLiteral("emission_tab"));
    int settingsIndex=-1;
    for(int i=0;i<tabs->count();++i)if(actualPage(tabs->widget(i))==settings){settingsIndex=i;break;}
    require(settings&&settingsIndex>=0,QStringLiteral("Settings page missing"));
    if(settings&&settingsIndex>=0){
        tabs->setCurrentIndex(settingsIndex);
        for(const QSize size:{QSize(1200,768),QSize(1366,768),QSize(1920,1080)}){
            window.resize(size);
            QCoreApplication::processEvents();
            if(settings->layout())settings->layout()->activate();
            QCoreApplication::processEvents();
            auto *left=settings->findChild<QWidget*>(QStringLiteral("settingsStates"));
            auto *middle=settings->findChild<QWidget*>(QStringLiteral("settingsAdjust"));
            auto *right=settings->findChild<QWidget*>(QStringLiteral("settingsSystemState"));
            auto *rpm=settings->findChild<QWidget*>(QStringLiteral("darkTuneGaugeRpm"));
            require(left&&middle&&right&&rpm,QStringLiteral("Settings three blocks missing"));
            if(left&&middle&&right&&rpm){
                auto rect=[&](QWidget *w){return QRect(w->mapTo(settings,QPoint(0,0)),w->size());};
                const QRect a=rect(left),b=rect(middle),c=rect(right),d=rect(rpm);
                logSmoke(QStringLiteral("Settings center=%1x%2 minHint=%3x%4").arg(middle->width()).arg(middle->height()).arg(middle->minimumSizeHint().width()).arg(middle->minimumSizeHint().height()));
                logSmoke(QStringLiteral("SESSION_226 Settings %1: side widths %2/%3 center delta %4")
                    .arg(size.width()).arg(a.width()).arg(c.width()).arg(b.center().x()-d.center().x()));
                require(a.right()<b.left()&&b.right()<c.left()&&qAbs(a.width()-c.width())<=2&&
                        qAbs(a.height()-c.height())<=1&&qAbs(b.center().x()-d.center().x())<=3,
                        QStringLiteral("Settings blocks not centered/symmetric"));
                require(settings->rect().contains(a)&&settings->rect().contains(b)&&settings->rect().contains(c),
                        QStringLiteral("Settings block clipped"));
                auto verifyHelpBubble=[&](QLabel *label,const QString &name){
                    auto *bubble=label?label->findChild<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly):nullptr;
                    require(label&&!label->toolTip().trimmed().isEmpty()&&bubble&&bubble->isVisibleTo(&window)&&label->rect().contains(bubble->geometry())&&bubble->geometry().left()>=label->contentsRect().right(),
                            QStringLiteral("Settings help bubble missing or overlapping text: ")+name);
                };
                for(const char *name:{"settingsIdleContactLabel","settingsClosedLoopLabel"}){
                    auto *label=left->findChild<QLabel*>(QString::fromLatin1(name));
                    verifyHelpBubble(label,QString::fromLatin1(name));
                }
                for(const char *name:{"emi_shorttermftrim","emi_idledecay","emi_rpm","emi_ignadvance"}){
                    auto *label=middle->findChild<QLabel*>(QString::fromLatin1(name));
                    require(label&&label->isVisibleTo(&window)&&!label->wordWrap()&&!label->text().contains(QLatin1Char('\n'))&&b.contains(rect(label)),QStringLiteral("Settings adjustment label not on one line: ")+QString::fromLatin1(name));
                    if(label)require(label->fontMetrics().horizontalAdvance(label->text())+2*label->margin()<=label->contentsRect().width(),QStringLiteral("Settings adjustment label clipped: ")+QString::fromLatin1(name));
                    verifyHelpBubble(label,QString::fromLatin1(name));
                }
                for(const char *name:{"m_fuel_trim_plusButton","m_fuel_trim_minusButton",
                                      "m_idle_decay_plusButton","m_idle_decay_minusButton",
                                      "m_idle_speed_plusButton","m_idle_speed_minusButton",
                                      "m_ignition_advance_plusButton","m_ignition_advance_minusButton"}){
                    auto *button=middle->findChild<QPushButton*>(QString::fromLatin1(name));
                    require(button&&button->isVisibleTo(&window)&&!button->isEnabled()&&b.contains(rect(button)),QStringLiteral("Settings adjustment control missing or clipped: ")+QString::fromLatin1(name));
                    if(button){
                        logSmoke(QStringLiteral("Settings adjustment %1 width=%2 text=%3").arg(QString::fromLatin1(name)).arg(button->width()).arg(button->fontMetrics().horizontalAdvance(button->text())));
                        require(!button->text().trimmed().isEmpty()&&!button->text().contains(QLatin1Char('\n'))&&button->fontMetrics().horizontalAdvance(button->text())+8<=button->contentsRect().width(),QStringLiteral("Settings adjustment button label clipped: ")+QString::fromLatin1(name));
                    }
                }
                for(const char *name:{"m_saveAdjustmentsButton","m_resetAdjustmentsButton","m_resetECUButton"}){
                    auto *button=middle->findChild<QPushButton*>(QString::fromLatin1(name));
                    require(button&&button->isVisibleTo(&window)&&!button->isEnabled()&&button->width()>0&&button->height()>0&&b.contains(rect(button)),QStringLiteral("Settings reset/save control missing or clipped: ")+QString::fromLatin1(name));
                    if(button){
                        logSmoke(QStringLiteral("Settings button %1 actual=%2 minimum=%3 hint=%4 text=%5").arg(QString::fromLatin1(name)).arg(button->width()).arg(button->minimumWidth()).arg(button->sizeHint().width()).arg(button->fontMetrics().horizontalAdvance(button->text())));
                        require(button->fontMetrics().horizontalAdvance(button->text())+8<=button->contentsRect().width(),QStringLiteral("Settings button label clipped: ")+QString::fromLatin1(name));
                    }
                }
                int lastBottom=-1;
                for(const char *name:{"idleswitch_led","closedloop_led","settingsIacMinimumLed","settingsLambdaValidLed"}){
                    auto *led=left->findChild<QWidget*>(QString::fromLatin1(name));
                    require(led&&led->isVisibleTo(&window),QStringLiteral("Settings state missing: ")+QString::fromLatin1(name));
                    if(led)
                        require(led->property("session261Unavailable").toBool(),QStringLiteral("Unmeasured offline state marked available: ")+QString::fromLatin1(name));
                    if(led){const QRect lr=rect(led);require(a.contains(lr)&&lr.top()>lastBottom,QStringLiteral("Settings state clipped or overlapping: ")+QString::fromLatin1(name));lastBottom=lr.bottom();}
                }
            }
            if(auto *scroll=qobject_cast<QScrollArea*>(tabs->widget(settingsIndex))){
                logSmoke(QStringLiteral("Settings geometry page=%1x%2 viewport=%3x%4 minHint=%5x%6 scroll=%7/%8").arg(settings->width()).arg(settings->height()).arg(scroll->viewport()->width()).arg(scroll->viewport()->height()).arg(settings->minimumSizeHint().width()).arg(settings->minimumSizeHint().height()).arg(scroll->horizontalScrollBar()->maximum()).arg(scroll->verticalScrollBar()->maximum()));
                require(scroll->verticalScrollBar()->maximum()==0&&scroll->horizontalScrollBar()->maximum()==0&&
                        settings->height()<=scroll->viewport()->height()&&settings->width()<=scroll->viewport()->width(),
                        QStringLiteral("Settings overflow"));
            }
            require(settings->grab().save(QStringLiteral("session224-visual/reglages-%1.png").arg(size.width())),
                    QStringLiteral("Settings capture failed"));
        }
    }
    return ok;
}

// SESSION 224: targeted, real Qt rendering of the instrument cards, no ECU.
bool verifyInstrumentLayout224(MainWindow &window)
{
    auto *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
    auto *page=window.findChild<QWidget*>(QStringLiteral("actuators"));
    if(!tabs||!page)return false;
    int index=-1;
    for(int i=0;i<tabs->count();++i)if(actualPage(tabs->widget(i))==page){index=i;break;}
    if(index<0)return false;
    tabs->setCurrentIndex(index);
    bool ok=true;
    auto require=[&](bool value,const QString &description){
        if(!value){ok=false;logSmoke(QStringLiteral("SESSION_224 FAIL ")+description);}
    };
    QDir().mkpath(QStringLiteral("session224-visual"));
    for(const QSize size:{QSize(1200,768),QSize(1366,768),QSize(1920,1080)}){
        window.resize(size);
        QCoreApplication::processEvents();
        if(page->layout())page->layout()->activate();
        QCoreApplication::processEvents();
        auto find=[&](const char *name){return page->findChild<QWidget*>(QString::fromLatin1(name));};
        auto *g=find("actuatorGaugeTestCard"),*t=find("actuatorRevCounterTestCard");
        auto *gd=find("actuatorTemperatureDial"),*td=find("actuatorRevCounterDial");
        auto *gs=find("gaugeTestSafety"),*ts=find("revCounterTestSafety");
        auto *gb=find("gaugeTestStop"),*tb=find("revCounterTestStop");
        auto *state=find("actuatorSystemState");
        require(g&&t&&gd&&td&&gs&&ts&&gb&&tb&&state,QStringLiteral("missing instrument controls"));
        if(!g||!t||!gd||!td||!gs||!ts||!gb||!tb||!state)continue;
        auto rect=[&](QWidget *w){return QRect(w->mapTo(page,QPoint(0,0)),w->size());};
        const QRect gr=rect(g),tr=rect(t);
        require(gr.right()<tr.left()&&qAbs(gr.top()-tr.top())<=1&&qAbs(gr.height()-tr.height())<=1,
                QStringLiteral("cards not aligned"));
        require(page->rect().contains(gr)&&page->rect().contains(tr)&&page->rect().contains(rect(state)),
                QStringLiteral("cards clipped"));
        require(gr.bottom()<rect(state).top()&&tr.bottom()<rect(state).top(),QStringLiteral("overlapping state card"));
        require(qAbs(rect(gb).top()-rect(tb).top())<=1,QStringLiteral("stop buttons not aligned"));
        for(QWidget *safety:{gs,ts}){
            auto *label=qobject_cast<QLabel*>(safety);
            require(label&&safety->isVisibleTo(&window)&&label->text()==I18n::text(2972405),
                    QStringLiteral("missing permanent safety instruction"));
            if(label){
                const QRect needed=label->fontMetrics().boundingRect(QRect(0,0,label->contentsRect().width(),1000),Qt::TextWordWrap,label->text());
                require(needed.height()<=label->contentsRect().height(),QStringLiteral("safety text clipped"));
            }
        }
        for(const char *name:{"gaugeTestMinimum","gaugeTestMaximum","gaugeTestStop","revCounterTestStart","revCounterTestStop"}){
            auto *b=find(name);require(b&&b->isVisibleTo(&window)&&!b->isEnabled(),QStringLiteral("unqualified test button enabled or hidden"));
        }
        if(auto *scroll=qobject_cast<QScrollArea*>(tabs->widget(index))){
            logSmoke(QStringLiteral("SESSION_224 geometry page=%1x%2 viewport=%3x%4 minHint=%5x%6 scroll=%7")
                .arg(page->width()).arg(page->height()).arg(scroll->viewport()->width()).arg(scroll->viewport()->height())
                .arg(page->minimumSizeHint().width()).arg(page->minimumSizeHint().height())
                .arg(scroll->verticalScrollBar()->maximum()));
            require(scroll->verticalScrollBar()->maximum()==0,QStringLiteral("vertical scrolling"));
            require(page->height()<=scroll->viewport()->height(),QStringLiteral("actuator content exceeds viewport"));
            require(scroll->horizontalScrollBar()->maximum()==0&&page->width()<=scroll->viewport()->width(),
                    QStringLiteral("horizontal overflow"));
        }
        for(const char *name:{"actuatorListCard","actuatorIacCard","layoutWidget_4","layoutWidget_5","layoutWidget_6","m_O2Heater","m_moveIACButton","m_AllActuatorsOffButton"}){
            if(auto *w=find(name)){
                logSmoke(QStringLiteral("SESSION_226 widget %1 actual=%2x%3 minimum=%4x%5 hint=%6x%7")
                    .arg(w->objectName()).arg(w->width()).arg(w->height())
                    .arg(w->minimumWidth()).arg(w->minimumHeight())
                    .arg(w->minimumSizeHint().width()).arg(w->minimumSizeHint().height()));
                require(w->isVisibleTo(&window)&&page->rect().contains(rect(w)),QStringLiteral("control clipped: ")+w->objectName());
            }
        }
        const QPixmap shot=page->grab();
        const qreal diameter=gd->property("session224DialDiameter").toDouble();
        const qreal other=td->property("session224DialDiameter").toDouble();
        require(diameter>=75&&qAbs(diameter-other)<=0.5,QStringLiteral("dial diameter mismatch or too small"));
        require(shot.save(QStringLiteral("session224-visual/actionneurs-%1.png").arg(size.width())),QStringLiteral("capture failed"));
        logSmoke(QStringLiteral("SESSION_224 layout %1: actual=%2x%3 dials=%4/%5")
                 .arg(size.width()).arg(window.width()).arg(window.height()).arg(diameter).arg(other));
    }
    if(!verifySettingsLayout(window))ok=false;
    for(const char *name:{"HF_table","HF_table_2"}){
        auto *grid=window.findChild<QGridLayout*>(QString::fromLatin1(name));
        require(grid!=nullptr,QStringLiteral("Raw grid missing: ")+QString::fromLatin1(name));
        if(!grid)continue;
        for(int row=1;row<grid->rowCount();++row){
            auto *raw=grid->itemAtPosition(row,2);
            if(!raw||!qobject_cast<QLabel*>(raw->widget()))continue;
            auto *item=grid->itemAtPosition(row,3);
            auto *value=item?qobject_cast<QLabel*>(item->widget()):nullptr;
            require(value&&!value->isHidden()&&value->text()==QStringLiteral("--"),QStringLiteral("Offline raw interpretation must be --: ")+QString::fromLatin1(name)+QStringLiteral(" row ")+QString::number(row));
        }
    }
    // Offline-only: disconnect just the outgoing ECU command signals while
    // preserving the shutdown/connection signals needed by window.close().
    if(!window.isEcuDisconnected()||!window.memsInterface()){
        require(false,QStringLiteral("Actuator signal count requires disconnected ECU"));
        return false;
    }
    struct ClickCase { const char *name; void (MainWindow::*signal)(); };
    const ClickCase clicks[]={
        {"m_Purge_Valve_TestButton", &MainWindow::Purge_Valve_Test},
        {"m_Purge_Valve_OnButton", &MainWindow::Purge_Valve_On},
        {"m_Purge_Valve_OffButton", &MainWindow::Purge_Valve_Off},
        {"m_O2Heater_TestButton", &MainWindow::O2Heater_Test},
        {"m_O2Heater_OnButton", &MainWindow::O2Heater_On},
        {"m_O2Heater_OffButton", &MainWindow::O2Heater_Off},
        {"m_Boost_Valve_TestButton", &MainWindow::Boost_Valve_Test},
        {"m_Boost_Valve_OnButton", &MainWindow::Boost_Valve_On},
        {"m_Boost_Valve_OffButton", &MainWindow::Boost_Valve_Off},
        {"m_Fan1_TestButton", &MainWindow::Fan1_Test},
        {"m_Fan2_TestButton", &MainWindow::Fan2_Test},
        {"m_Fan3_TestButton", &MainWindow::Fan3_Test},
        {"m_Fan1_OnButton", &MainWindow::Fan1_On},
        {"m_Fan2_OnButton", &MainWindow::Fan2_On},
        {"m_Fan3_OnButton", &MainWindow::Fan3_On},
        {"m_Fan1_OffButton", &MainWindow::Fan1_Off},
        {"m_Fan2_OffButton", &MainWindow::Fan2_Off},
        {"m_Fan3_OffButton", &MainWindow::Fan3_Off},
        {"m_IACMinusButton", &MainWindow::CloseIAC},
        {"m_IACPlusButton", &MainWindow::OpenIAC},
        {"m_AllActuatorsOffButton", &MainWindow::AllActuators_Off},
    };
    for(const auto &test:clicks){
        auto *button=window.findChild<QPushButton*>(QString::fromLatin1(test.name));
        require(button!=nullptr,QStringLiteral("Missing actuator button: ")+QString::fromLatin1(test.name));
        if(!button)continue;
        // Remove ONLY the actual hardware receiver for this test signal.
        QObject::disconnect(&window,test.signal,window.memsInterface(),nullptr);
        int count=0;
        const auto observer=QObject::connect(&window,test.signal,&window,[&count](){++count;},Qt::DirectConnection);
        // The O2 continuous ON button has a modal safety confirmation.
        // Leave it uninvoked rather than approving that dialog in a smoke test.
        if(QByteArray(test.name)!="m_O2Heater_OnButton"){
            const bool invoked=QMetaObject::invokeMethod(button,"clicked",Qt::DirectConnection,Q_ARG(bool,false));
            require(invoked&&count==1,QStringLiteral("Actuator click signal count: ")+QString::fromLatin1(test.name)+QStringLiteral(" = ")+QString::number(count));
        }
        QObject::disconnect(observer);
    }
    return ok;
}

bool verifyApprovedVisualRules(MainWindow &window)
{
    auto check=[](bool correct,const char *description){
        if(!correct){
            qCritical().noquote() << "SESSION_UI_STYLE_REGRESSION" << description;
            logSmoke(QStringLiteral("STYLE FAIL ")+QString::fromLatin1(description));
        }
        return correct;
    };
    auto tenPointSegoe=[](const QFont &font){
        return font.family()==QStringLiteral("Segoe UI") &&
               qAbs(font.pointSizeF()-10.0)<0.2;
    };
    bool ok=true;

    // The raw 7D/80 pages share Segoe UI 10 pt, with regular data rows
    // and bold column headings.
    QWidget *raw=window.findChild<QWidget*>(QStringLiteral("raw"));
    ok=check(raw!=nullptr,"Raw data page absent") && ok;
    if(raw){
        QWidget *a=raw->findChild<QWidget*>(QStringLiteral("raw_1"));
        QWidget *b=raw->findChild<QWidget*>(QStringLiteral("raw_2"));
        ok=check(a && b,"Both raw data tables required") && ok;
        for(QWidget *block:{a,b}){
            if(!block)continue;
            int rows=0;
            for(QLabel *label:block->findChildren<QLabel*>()){
                if(label->objectName().isEmpty())continue;
                const bool header=label->objectName().startsWith(QStringLiteral("header_"))||
                                  label->objectName().startsWith(QStringLiteral("Aheader_"));
                ok=check(tenPointSegoe(label->font()),"Raw data font changed") && ok;
                ok=check(label->font().bold()==header,"Raw data font weight changed") && ok;
                ++rows;
            }
            ok=check(rows>=10,"Raw table labels unexpectedly missing") && ok;
        }
    }

    // Regression SESSION 207: even before connecting an ECU, the two
    // data pages must contain the documented NA reference names and help.
    // No firmware or received value may be fabricated.
    struct NaLabel { const char *name; int key; };
    const NaLabel naLabels[]={
        {"label_80x0B",29022},{"label_80x0C",29023},{"label_80x0F",29024},
        {"label_80x10",29025},{"label_80x11",29026},{"label_80x09",29027},
        {"label_80x1B",29028},{"label_0x0B",29029},{"label_0x0F",29030},
        {"label_0x15",29031},{"label_0x1F",29033},
        {"label_80x1A",29079},{"label_0x03",29080},{"label_0x10",29081}};
    for(const auto &entry:naLabels) {
        auto *label=window.findChild<QLabel*>(QString::fromLatin1(entry.name));
        ok=check(label&&label->text()==I18n::text(entry.key)&&!label->toolTip().isEmpty(),
                 entry.name)&&ok;
    }
    const char *refNames[]={"label_0x17","label_0x19","label_0x1B","label_0x1D"};
    for(int i=0;i<4;++i){
        auto *label=window.findChild<QLabel*>(QString::fromLatin1(refNames[i]));
        ok=check(label&&label->text()==I18n::text(29032).arg(i+1)&&!label->toolTip().isEmpty(),
                 refNames[i])&&ok;
    }
    for(const char *name:{"label_80x0D","label_80x0E","label_0x05",
                         "label_0x0E","label_0x11","label_0x16","label_0x10"}){
        auto *label=window.findChild<QLabel*>(QString::fromLatin1(name));
        auto *bubble=label?label->findChild<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly):nullptr;
        ok=check(label&&label->toolTip().contains(I18n::text(29074))&&bubble&&!bubble->isHidden()
            &&bubble->size()==QSize(18,18),name)&&ok;
    }
    auto *dtc1=window.findChild<QLabel*>(QStringLiteral("label_80x0E"));
    ok=check(dtc1&&dtc1->toolTip().contains(I18n::text(29012))&&
        dtc1->toolTip().contains(I18n::text(29013))&&dtc1->toolTip().contains(I18n::text(29015)),
        "DTC1 offline variant help")&&ok;
    for(const char *name:{"m_80_0D","m_80_0E","m_7D_05","m_7D_17","m_80_11","r_7D_05"}){
        auto *label=window.findChild<QLabel*>(QString::fromLatin1(name));
        ok=check(label&&label->text()==QStringLiteral("--"),name)&&ok;
    }
    for(const char *name:{"r_7D_0E","r_7D_10","r_7D_11","r_7D_16"}){
        auto *label=window.findChild<QLabel*>(QString::fromLatin1(name));
        ok=check(label&&label->text()==QStringLiteral("--"),name)&&ok;
    }
    if(ok)logSmoke(QStringLiteral("MEMS16NA_RAW_OFFLINE_HELP_AND_LABELS_PASS"));

    // The three measurement tables must preserve typography and a
    // sufficiently wide Interpreted column.
    SummaryTab *summary=window.findChild<SummaryTab*>();
    ok=check(summary!=nullptr,"Measurement page absent") && ok;
    if(summary){
        const QList<QTableWidget*> tables=summary->findChildren<QTableWidget*>();
        ok=check(tables.size()==3,"Three measurement tables required") && ok;
        for(QTableWidget *table:tables){
            ok=check(tenPointSegoe(table->font()) && !table->font().bold(),
                     "Measurement body typography changed") && ok;
            // Check the actual approved 10pt bold font, not a dark-only
            // inline stylesheet that the light theme intentionally clears.
            QHeaderView *header=table->horizontalHeader();
            const bool validHeader=header && tenPointSegoe(header->font()) &&
                     header->font().bold() && table->horizontalHeaderItem(0)!=nullptr;
            if(!validHeader && header)
                logSmoke(QStringLiteral("Measurement header: family=%1 pointSize=%2 weight=%3 bold=%4")
                    .arg(header->font().family()).arg(header->font().pointSizeF())
                    .arg(header->font().weight()).arg(header->font().bold()));
            ok=check(validHeader,"Measurement header typography changed") && ok;
            ok=check(table->columnCount()==4,"Measurement column count changed") && ok;
            for(int row=0;row<table->rowCount();++row){
                if(table->isRowHidden(row)||!table->item(row,0)||table->item(row,0)->text().isEmpty())continue;
                for(int col:{2,3}){
                    const auto *value=table->item(row,col);
                    ok=check(value&&value->text()==QStringLiteral("--"),"Offline measurement must be --")&&ok;
                }
            }
        }
    }

    // Approved Actuators arrangement: names at left, lambda help after
    // its title, stepper commands grouped, gauge test, and compact live indicator.
    QLabel *lambda=window.findChild<QLabel*>(QStringLiteral("m_O2Heater"));
    QLabel *function=window.findChild<QLabel*>(QStringLiteral("m_PTCRelay"));
    ok=check(lambda && function,"Actuator labels missing") && ok;
    for(QLabel *label:{lambda,function}){
        if(label)ok=check((label->alignment() & Qt::AlignHorizontal_Mask)==Qt::AlignLeft,
                          "Actuator function labels must be left-aligned") && ok;
    }
    if(lambda){
        ok=check(!lambda->property("helpBubbleLeft").toBool() && !lambda->toolTip().isEmpty(),
                 "Lambda help must appear after text") && ok;
    }
    QWidget *state=window.findChild<QWidget*>(QStringLiteral("actuatorSystemState"));
    ok=check(state!=nullptr,"Actuator state indicator absent") && ok;
    QWidget *gauge=window.findChild<QWidget*>(QStringLiteral("actuatorGaugeTestCard"));
    QWidget *move=window.findChild<QWidget*>(QStringLiteral("m_moveIACButton"));
    QLabel *reason=window.findChild<QLabel*>(QStringLiteral("gaugeTestReason"));
    ok=check(state && gauge && move && reason,"Actuator instrument test sections absent") && ok;
    if(state && gauge && move){
        QWidget *right=state->parentWidget();
        ok=check(state->minimumWidth()>=200 && state->minimumHeight()>=96 &&
                 state->maximumHeight()<=126 && state->maximumWidth()==QWIDGETSIZE_MAX &&
                 gauge->parentWidget()==right && move->parentWidget()==right &&
                 right->layout() && right->layout()->indexOf(gauge)>=0 &&
                 right->layout()->indexOf(gauge)<right->layout()->indexOf(state),
                 "Actuator compact state indicator must follow the gauge test") && ok;
    }
    ok=check(reason && gauge && reason->parentWidget()==gauge && reason->wordWrap() &&
             reason->text()==I18n::text(2971805),
             "Disconnected gauge test must display its translated explanation") && ok;
    for(const char *name:{"gaugeTestMinimum","gaugeTestMaximum","gaugeTestStop"}){
        auto *button=window.findChild<QPushButton*>(QString::fromLatin1(name));
        ok=check(button && gauge && button->parentWidget()==gauge && !button->isEnabled() &&
                 button->toolTip()==I18n::text(2971805),
                 "Disconnected gauge commands must be locked with an explanation") && ok;
    }

    auto *unit=window.findChild<QLabel*>(QStringLiteral("session217InjectionUnit"));
    ok=check(unit&&unit->text()==QStringLiteral("µs")&&unit->toolTip().isEmpty(),
             "Injection unit visible at rest; no second help bubble")&&ok;
    for(const char *name:{"e_FuelTrim_lcd","e_IdleDecay_lcd","e_IdleSpeed_lcd","e_IgnitionAdvance_lcd"}){
        auto *lcd=window.findChild<QLCDNumber*>(QString::fromLatin1(name));
        ok=check(lcd&&lcd->value()==0.0,"All four ECU adjustment displays start at zero")&&ok;
    }
    // Verify the real actuator stepper slider, not a decorative or duplicate
    // element. Preserve the original movement range and ECU signal wiring.
    QSlider *stepperSlider=window.findChild<QSlider*>(
        QStringLiteral("m_iacPositionSlider"));
    ok=check(stepperSlider &&
             stepperSlider->styleSheet().contains(QStringLiteral(
                 "QSlider::handle:horizontal{background:#ff8a1c")) &&
             stepperSlider->minimum()==0 && stepperSlider->maximum()==4,
             "Actuator stepper slider has the orange handle and original range") && ok;

    // The interactive ECU labels must wrap rather than clip.
    QWidget *interactive=window.findChild<QWidget*>(QStringLiteral("ECU"));
    ok=check(interactive && interactive->layout(),"Interactive page layout missing") && ok;
    if(interactive){
        for(const char *id:{"label_23","label_24","label_48","label_49",
                            "label_50","ecuResetSettingsWarningLabel","label_22"}){
            QLabel *label=interactive->findChild<QLabel*>(QString::fromLatin1(id));
            ok=check(label && label->wordWrap() && tenPointSegoe(label->font()),
                     "Interactive ECU text styling regressed") && ok;
        }
        auto *send=interactive->findChild<QPushButton*>(QStringLiteral("interactive2JSend"));
        auto *name=interactive->findChild<QLineEdit*>(QStringLiteral("interactive2JButtonTitle"));
        auto *command=interactive->findChild<QLineEdit*>(QStringLiteral("interactive2JCommand"));
        auto *simple=interactive->findChild<QRadioButton*>(QStringLiteral("interactive2JSimple"));
        auto *secure=interactive->findChild<QRadioButton*>(QStringLiteral("interactive2JSecure"));
        auto *answer=interactive->findChild<QPlainTextEdit*>(QStringLiteral("interactive2JResponse"));
        auto *copy=interactive->findChild<QPushButton*>(QStringLiteral("interactive2JCopy"));
        ok=check(send&&name&&command&&simple&&secure&&answer&&copy&&
                 send->text().isEmpty()&&!send->isEnabled()&&simple->isChecked()&&
                 answer->isReadOnly()&&!copy->isEnabled(),
                 "interactive 2J real form and empty initial button")&&ok;
        if(send&&name&&command&&simple&&secure){
            name->setText(QStringLiteral("Read"));
            command->setText(QStringLiteral("21 06"));
            secure->setChecked(true);
            ok=check(send->text()==QStringLiteral("Read")&&send->isEnabled()&&!simple->isChecked(),
                     "interactive title, command and mutually exclusive mode are wired")&&ok;
            command->clear();name->clear();simple->setChecked(true);
        }
        QGroupBox *notesBox=interactive->findChild<QGroupBox*>(
            QStringLiteral("interactiveNotesBox"));
        QPlainTextEdit *notesEditor=interactive->findChild<QPlainTextEdit*>(
            QStringLiteral("interactiveNotesEditor"));
        ok=check(notesBox && notesEditor &&
                 notesBox->parentWidget()==interactive &&
                 notesEditor->parentWidget()==notesBox &&
                 !notesEditor->isReadOnly() &&
                 notesBox->title()==I18n::text(18120),
                 "Interactive notepad must be editable, translated and owned by Mode interactif") && ok;
    }
    return ok;
}

static bool verifyWorkshopDialogThemes(MainWindow &window)
{
    const auto check=[](bool correct,const char *description){
        if(!correct){
            qCritical().noquote()<<"SESSION_UI_SMOKE_FAIL"<<description;
            logSmoke(QStringLiteral("FAIL ")+QString::fromLatin1(description));
        }
        return correct;
    };
    bool ok=true;
    const bool previous=qApp->property("ecuDarkTheme").toBool();
        QWidget owner(&window);
        owner.setProperty("sessionWorkshopDialogOwner",true);
        for(bool dark:{true,false}){
            qApp->setProperty("ecuDarkTheme",dark);
            WorkshopInputDialog selection(&owner);
            selection.setWindowTitle(QStringLiteral("Workshop vehicle selection"));
            selection.setLabelText(QStringLiteral("Vehicle"));
            selection.setComboBoxItems(QStringList{QStringLiteral("Mini"),QStringLiteral("Other")});
            selection.show();QCoreApplication::processEvents();
            const bool width=selection.minimumWidth()>=480&&selection.width()>=480;
            const bool palette=selection.styleSheet().contains(dark?QStringLiteral("#090e13"):QStringLiteral("#ffffff"));
            const bool arrow=selection.styleSheet().contains(QStringLiteral("options_combo_chevron.png"));
            const bool chrome=!selection.windowFlags().testFlag(Qt::WindowContextHelpButtonHint);
            logSmoke(QStringLiteral("SESSION_398_DIALOG theme=%1 width=%2 min=%3 palette=%4 arrow=%5 chrome=%6")
                .arg(dark?QStringLiteral("dark"):QStringLiteral("light")).arg(selection.width()).arg(selection.minimumWidth()).arg(palette).arg(arrow).arg(chrome));
            ok=check(width,"Workshop input width")&&ok;
            ok=check(palette,"Workshop input selected palette")&&ok;
            ok=check(arrow,"Workshop input chevron")&&ok;
            ok=check(chrome,"Workshop input native chrome")&&ok;
            const bool dialogFolder=QDir().mkpath(QStringLiteral("session398-workshop-visual"));
            const bool captured=dialogFolder&&selection.grab().save(QStringLiteral("session398-workshop-visual/dialog-%1.png").arg(dark?QStringLiteral("sombre"):QStringLiteral("clair")),"PNG");
            ok=check(captured,"Workshop themed dialog screenshot")&&ok;
            selection.hide();
            QDialog generic(&owner);
            generic.show();QCoreApplication::processEvents();
            ok=check(generic.styleSheet().contains(dark?QStringLiteral("#090e13"):QStringLiteral("#ffffff")),
                     "Late generic dialog follows the selected theme")&&ok;
            generic.hide();
            QDialog custom(&owner);
            const QString customStyle=QStringLiteral("QDialog{border:2px solid #ff9828;}");
            custom.setStyleSheet(customStyle);custom.show();QCoreApplication::processEvents();
            ok=check(custom.styleSheet()==customStyle,"Existing dedicated dialog styles remain intact")&&ok;
            custom.hide();
        }
        qApp->setProperty("ecuDarkTheme",previous);
    return ok;
}

bool verifyUi(MainWindow &window)
{
    auto check=[](bool ok,const char *description){
        if (!ok) {
            qCritical().noquote() << "SESSION_UI_SMOKE_FAIL" << description;
            logSmoke(QStringLiteral("FAIL ")+QString::fromLatin1(description));
        }
        return ok;
    };

    bool ok=true;
    QTabWidget *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
    QListWidget *navigation=window.findChild<QListWidget*>(QStringLiteral("uiRebuildNav"));
    ok=check(window.property("uiShellReady").toBool(),"Native shell not constructed") && ok;
    ok=check(tabs && tabs->count()==16,"Official 16 pages are not present") && ok;
    ok=check(navigation && navigation->count()==16,"Sidebar does not contain the 16 official entries") && ok;
    if (!tabs || !navigation || tabs->count()!=16 || navigation->count()!=16)
        return false;

    ok=check(window.findChild<QWidget*>(QStringLiteral("mems2j_test_tab"))!=nullptr &&
             window.findChild<QPushButton*>(QStringLiteral("mems2jTestStart"))!=nullptr &&
             window.findChild<QPushButton*>(QStringLiteral("mems2jTestStop"))!=nullptr,
             "Dedicated MEMS 2J test controls missing")&&ok;
    auto *connectionTabs=window.findChild<QTabWidget*>(QStringLiteral("connection_tests_tab"));
    ok=check(connectionTabs&&actualPage(tabs->widget(15))==connectionTabs&&connectionTabs->count()==2&&
             connectionTabs->widget(0)->objectName()==QStringLiteral("mems19_test_tab")&&
             connectionTabs->widget(1)->objectName()==QStringLiteral("mems2j_test_tab"),
             "Both original connection benches share the last sidebar entry")&&ok;
    ok=check(connectionTabs&&!connectionTabs->property("uiRebuiltPage").toBool()&&
             connectionTabs->tabBar()&&!connectionTabs->tabBar()->isHidden()&&
             connectionTabs->tabText(0)==QStringLiteral("MEMS 1.9")&&
             connectionTabs->tabText(1)==QStringLiteral("MEMS 2J"),
             "Connection benches retain native nested tabs and visible selectors")&&ok;
    // The existing 2J tab owns experimental controls; none may be armed offline.
    if(auto *page=window.findChild<QWidget*>(QStringLiteral("mems2j_test_tab"))){
        auto *observe=page->findChild<QPushButton*>(QStringLiteral("mems2jObserveIac"));
        auto *stop=page->findChild<QPushButton*>(QStringLiteral("mems2jCancelObservation"));
        auto *instrument=page->findChild<QPushButton*>(QStringLiteral("mems2jInstrumentRun"));
        ok=check(observe&&stop&&instrument&&!observe->text().isEmpty()&&!stop->text().isEmpty()&&
                 !instrument->text().isEmpty()&&!observe->isEnabled()&&!stop->isEnabled()&&!instrument->isEnabled(),
                 "MEMS 2J experiment controls missing or armed without ECU")&&ok;
    }
    // Verify actual painted Qt tooltip borders, not only stylesheet strings.
    auto renderedTooltip=[&](bool dark){
        for(QWidget *tip:QApplication::topLevelWidgets()){
            if(tip->windowType()!=Qt::ToolTip||!tip->inherits("QTipLabel")||!tip->isVisible())continue;
            const QImage pixels=tip->grab().toImage();
            if(pixels.isNull())continue;
            int orange=0,background=0;
            for(int y=0;y<pixels.height();++y)for(int x=0;x<pixels.width();++x){
                const QColor c=pixels.pixelColor(x,y);
                if(c.red()>190&&c.green()>80&&c.green()<190&&c.blue()<95&&
                   (x<4||y<4||x>=pixels.width()-4||y>=pixels.height()-4))++orange;
                if(dark?(c.red()<40&&c.green()<40&&c.blue()<40):
                    (c.red()>235&&c.green()>235&&c.blue()>235))++background;
            }
            return orange>8&&background>pixels.width()&&tip->styleSheet()==helpTooltipStyle(dark);
        }
        return false;
    };
    auto verifyScrollbars=[&](QWidget *root,bool dark){
        bool valid=true;
        for(QScrollBar *bar:root->findChildren<QScrollBar*>()){
            if(!bar->isVisibleTo(root))continue;
            const int extent=bar->orientation()==Qt::Vertical?bar->width():bar->height();
            if(extent!=kSessionScrollBarExtent||bar->styleSheet()!=sessionScrollBarStyle(dark)){
                logSmoke(QStringLiteral("Scrollbar mismatch: %1 extent=%2").arg(bar->objectName()).arg(extent));
                valid=false;
            }
        }
        return valid;
    };
    if(SummaryTab *summary=window.findChild<SummaryTab*>()){
        auto visibleRows=[summary](){
            int rows=0;
            for(QTableWidget *table:summary->findChildren<QTableWidget*>())
                for(int r=0;r<table->rowCount();++r)if(!table->isRowHidden(r))++rows;
            return rows;
        };
        ok=check(visibleRows()==56,"All 56 classic measurement rows must be visible offline")&&ok;
        QVariantMap received;received.insert(QStringLiteral("battery_v"),12345);
        QVariantMap sample;sample.insert(QStringLiteral("_received"),received);
        sample.insert(QStringLiteral("battery_v"),12.345);
        sample.insert(QStringLiteral("DATA_00_RAW"),QStringLiteral("61 00 AA BB"));
        sample.insert(QStringLiteral("DATA_06_RAW"),QStringLiteral("61 06 01 02"));
        sample.insert(QStringLiteral("ignition_on"),1);
        sample.insert(QStringLiteral("injector3_raw"),0);
        sample.insert(QStringLiteral("injector4_raw"),0);
        sample.insert(QStringLiteral("_read_refusals"),QVariantMap{{QStringLiteral("2125"),QStringLiteral("7F2110")}});
        sample.insert(QStringLiteral("_read_refusals_sequence"),QVariantMap{{QStringLiteral("2125"),1}});
        // The former fixture expected a 0C byte without a 0C packet, and
        // asserted [4] instead of the renderer's two-digit [04].
        const auto receiptAt=QDateTime::currentMSecsSinceEpoch();
        QVariantMap stamps,status;
        for(const char *key:{"battery_v","DATA_00_RAW","DATA_06_RAW","ignition_on"}){
            stamps.insert(QString::fromLatin1(key),receiptAt);
            status.insert(QString::fromLatin1(key),true);
        }
        sample.insert(QStringLiteral("_received_at"),stamps);
        sample.insert(QStringLiteral("_measurement_available"),status);
        sample.insert(QStringLiteral("_measurement_packets"),QVariantMap{{QStringLiteral("0C"),QByteArray::fromHex("610c00000000")}});
        sample.insert(QStringLiteral("_measurement_packets_at"),QVariantMap{{QStringLiteral("0C"),receiptAt}});
        QVector<QVector<int>> ordinaryHeights;
        QVector<int> ordinaryModes,ordinaryPolicies;
        for(auto *table:summary->findChildren<QTableWidget*>()){
            QVector<int> heights;
            for(int row=0;row<table->rowCount();++row)heights.append(table->rowHeight(row));
            ordinaryHeights.append(heights);
            ordinaryModes.append(int(table->verticalScrollMode()));
            ordinaryPolicies.append(int(table->verticalScrollBarPolicy()));
        }
        summary->update2JData(sample,QStringLiteral("MEMS 2J"));
        const int mechanicBase=MemsStructuredSample::mechanic2JBaseFields().size();
        ok=check(visibleRows()==mechanicBase,"232 only the interpreted 2J base fields occupy mechanic rows")&&ok;
        bool raw1=false,raw2=false,rawBattery=false,yes=false,extraByte=false,refused=false;
        for(QTableWidget *table:summary->findChildren<QTableWidget*>())
            for(int r=0;r<table->rowCount();++r)if(!table->isRowHidden(r)){
                const QString raw=table->item(r,2)->text();
                raw1|=raw==QStringLiteral("61 00 AA BB");
                raw2|=raw==QStringLiteral("61 06 01 02");
                rawBattery|=raw==QStringLiteral("12345");
                const QString title=table->item(r,0)->text();
                yes|=title==I18n::text(29141)&&table->item(r,3)->text()==I18n::text(29038);
                extraByte|=title==QStringLiteral("61/0C [04]")&&raw==QStringLiteral("0");
                refused|=title==I18n::text(29147)&&raw==QStringLiteral("7F2110");
            }
        ok=check(!raw1&&!raw2&&rawBattery&&yes&&!extraByte&&!refused,"232 raw packets and standalone refusals no longer clutter mechanic rows; decoded battery and boolean remain")&&ok;
        ok=check(MemsStructuredSample::received2JRows(sample,receiptAt).size()==5&&sample.value("DATA_00_RAW").toString()==QStringLiteral("61 00 AA BB"),"232 complete original packet and refusal evidence remains accessible")&&ok;
        auto *stored=window.findChild<QWidget*>(QStringLiteral("layoutWidget_3"));
        auto *legacy=window.findChild<QFrame*>(QStringLiteral("errorsCompactSignals"));
        auto *list=window.findChild<QPlainTextEdit*>(QStringLiteral("errorsStructuredFaultList"));
        auto *stored2J=window.findChild<QWidget*>(QStringLiteral("errors2JStored"));
        auto *groups2J=window.findChild<QWidget*>(QStringLiteral("errors2JGroups"));
        auto *detail2J=window.findChild<QWidget*>(QStringLiteral("errors2JDetailedFaults"));
        auto *liveBody=window.findChild<QLayout*>(QStringLiteral("errorsLiveBody"));
        auto *low=window.findChild<QLedIndicator*>(QStringLiteral("errors2JComponentLed_analog_4_64"));
        auto *clearBit=window.findChild<QLedIndicator*>(QStringLiteral("errors2JComponentLed_analog_4_4"));
        auto *current=window.findChild<QLedIndicator*>(QStringLiteral("errors2JComponentLed_analog_4_16"));
        auto *group=window.findChild<QLedIndicator*>(QStringLiteral("errors2JGroupLed0"));
        auto *help=window.findChild<QLabel*>(QStringLiteral("errors2JComponentLabel_analog_4_64"));
        QVariantMap dtcSample;
        const QByteArray packet=QByteArray::fromHex("6119000042800000180000005a000000000000000000000000000000");
        Mems2JProtocol::noteFaultReadSuccess(&dtcSample,packet,true);
        const auto dtcs=Mems2JProtocol::decodeFaults(packet);
        auto *systemLamp=window.findChild<QLedIndicator*>(QStringLiteral("m_engine_error"));
        const auto systemState=[&](bool on,bool unavailable){return systemLamp&&systemLamp->isChecked()==on&&
            systemLamp->property("session261Unavailable").toBool()==unavailable;};
        Mems2JProtocol::decodeMeasurement(0x0f,QByteArray::fromHex("610f22"),&dtcSample);
        auto *throttleLed=window.findChild<QLedIndicator*>(QStringLiteral("errors2JStateLed5"));
        updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),dtcs,true,true,&dtcSample);
        ok=check(stored&&stored->isHidden()&&legacy&&legacy->isHidden()&&
                 stored2J&&!stored2J->isHidden()&&groups2J&&!groups2J->isHidden()&&
                 detail2J&&!detail2J->isHidden()&&list&&list->isHidden()&&
                 detail2J->findChild<QScrollArea*>(QStringLiteral("errors2JSupplementScroll"))&&
                 liveBody&&liveBody->indexOf(detail2J)>=0&&liveBody->indexOf(groups2J)>liveBody->indexOf(detail2J),
                 "2J fixed supplementary rows at left, DTC groups at right, duplicate text hidden")&&ok;
        ok=check(low&&low->isChecked()&&!low->property("session261Unavailable").toBool()&&
                 clearBit&&!clearBit->isChecked()&&!clearBit->property("session261Unavailable").toBool()&&
                 stored2J&&stored2J->findChildren<QLedIndicator*>().size()==Mems2JProtocol::faultComponents(packet).size()&&
                 current&&current->isChecked()&&group&&group->isChecked()&&
                 help&&!help->toolTip().isEmpty()&&help->property("helpBubbleLeft").toBool()&&
                 throttleLed&&!throttleLed->isHidden()&&!throttleLed->isChecked()&&
                 !throttleLed->property("session261Unavailable").toBool()&&
                 window.findChild<QLabel*>(QStringLiteral("errorsDetail5"))&&
                 window.findChild<QLabel*>(QStringLiteral("errorsDetail5"))->text().endsWith(I18n::text(29038)),
                 "2J received active and inactive fault lamps, normal throttle state unlit with live text, group indicator and help")&&ok;
        ok=check(systemState(true,false),"236 global state uses the same positive DTC receipt")&&ok;
        {
            // Synthetic receipt only: exercise the existing qualification,
            // not a new RAM address or a command sent to an ECU.
            auto *scroll=detail2J?detail2J->findChild<QScrollArea*>(QStringLiteral("errors2JSupplementScroll")):nullptr;
            const QString presentKey=QStringLiteral("lambda_fault1_present");
            const QString loggedKey=QStringLiteral("lambda_fault1_logged");
            const QString camKey=QStringLiteral("cam_signal_ok");
            const QString suspendKey=QStringLiteral("idle_control_abort_flag");
            const QString mapKey=QStringLiteral("map_backup_active");
            const QString airKey=QStringLiteral("intake_air_backup_active");
            auto lampFor=[&](const QString &key){return window.findChild<QLedIndicator*>(QStringLiteral("errors2JSupplementLed_")+key);};
            auto valueFor=[&](const QString &key){return window.findChild<QLabel*>(QStringLiteral("errors2JSupplementValue_")+key);};
            auto *present=lampFor(presentKey);
            auto *logged=lampFor(loggedKey);
            auto *cam=lampFor(camKey);
            auto *suspend=lampFor(suspendKey);
            auto *title=window.findChild<QLabel*>(QStringLiteral("errors2JSupplementLabel_")+presentKey);
            const QString permanentHelp=title?title->toolTip():QString();
            const auto stableRows=scroll&&scroll->widget()?scroll->widget()->findChildren<QLedIndicator*>():QList<QLedIndicator*>{};
            ok=check(scroll&&stableRows.size()==24&&present&&logged&&cam&&suspend&&title&&
                !permanentHelp.isEmpty()&&present->property("session261Unavailable").toBool(),
                "2J complementary catalogue built once, 24 independent signals, missing is unknown")&&ok;
            QVariantMap sample2J=dtcSample;
            auto packets=sample2J.value(QStringLiteral("_measurement_packets")).toMap();
            packets.insert(QStringLiteral("32"),QByteArray::fromHex("6132")+QByteArray("KSJ3P010"));
            sample2J.insert(QStringLiteral("_measurement_packets"),packets);
            QVariantMap addresses,raw,available;
            for(const auto &key:QStringList{presentKey,loggedKey,camKey,suspendKey,mapKey,airKey}){
                const bool on=key!=loggedKey;
                sample2J.insert(key,on);
                Mems2JProtocol::noteReceivedAt(&sample2J,key);
                addresses.insert(key,1); // synthetic availability metadata
                raw.insert(key,on?1:0);
                available.insert(key,true);
            }
            sample2J.insert(QStringLiteral("_ram_field_addresses"),addresses);
            sample2J.insert(QStringLiteral("_received"),raw);
            sample2J.insert(QStringLiteral("_measurement_available"),available);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&sample2J);
            ok=check(present&&present->isChecked()&&!present->property("session261Unavailable").toBool()&&
                logged&&!logged->isChecked()&&!logged->property("session261Unavailable").toBool()&&
                cam&&!cam->isChecked()&&!cam->property("session261Unavailable").toBool()&&
                suspend&&!suspend->isChecked()&&!suspend->property("session261Unavailable").toBool()&&
                valueFor(camKey)&&valueFor(camKey)->text()==I18n::text(29038)&&
                valueFor(suspendKey)&&valueFor(suspendKey)->text()==I18n::text(29038)&&
                lampFor(mapKey)&&lampFor(mapKey)->isChecked()&&!lampFor(mapKey)->property("session261Unavailable").toBool()&&
                lampFor(airKey)&&lampFor(airKey)->isChecked()&&!lampFor(airKey)->property("session261Unavailable").toBool()&&
                valueFor(presentKey)&&valueFor(presentKey)->text()==I18n::text(29038)&&
                valueFor(loggedKey)&&valueFor(loggedKey)->text()==I18n::text(29039)&&
                systemState(true,false),
                "2J present and logged faults remain distinct from normal ECU states")&&ok;
            bool redOnly=true;
            for(auto *led:stableRows)
                redOnly=redOnly&&led->getOnColor1()==QColor(255,0,0)&&led->getOnColor2()==QColor(176,0,2);
            for(const auto &name:{"errors2JStored","errors2JGroups","errorsReceivedDetails"}){
                auto *panel=window.findChild<QWidget*>(QString::fromLatin1(name));
                redOnly=redOnly&&panel;
                if(panel)for(auto *led:panel->findChildren<QLedIndicator*>()){
                    if(led->objectName().startsWith(QStringLiteral("errors2J")))
                        redOnly=redOnly&&led->getOnColor1()==QColor(255,0,0)&&led->getOnColor2()==QColor(176,0,2);
                    if(led->objectName().startsWith(QStringLiteral("errors2JStateLed")))
                        redOnly=redOnly&&!led->isChecked();
                }
            }
            ok=check(redOnly,"2J error lists red lenses only; normal states stay unlit")&&ok;
            // A fallback going inactive or unavailable must extinguish its lamp.
            sample2J.insert(mapKey,false);
            raw.insert(mapKey,0);
            available.insert(airKey,false);
            sample2J.insert(QStringLiteral("_received"),raw);
            sample2J.insert(QStringLiteral("_measurement_available"),available);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&sample2J);
            ok=check(lampFor(mapKey)&&!lampFor(mapKey)->isChecked()&&
                !lampFor(mapKey)->property("session261Unavailable").toBool()&&
                valueFor(mapKey)&&valueFor(mapKey)->text()==I18n::text(29039)&&
                lampFor(airKey)&&!lampFor(airKey)->isChecked()&&
                lampFor(airKey)->property("session261Unavailable").toBool()&&
                valueFor(airKey)&&valueFor(airKey)->text()==QStringLiteral("--"),
                "2J fallback inactive and unavailable lamps unlit, different text")&&ok;
            int scrollBefore=0;
            if(scroll){
                scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum()/2);
                scrollBefore=scroll->verticalScrollBar()->value();
            }
            available.insert(presentKey,false);
            sample2J.insert(QStringLiteral("_measurement_available"),available);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&sample2J);
            ok=check(scroll&&scroll->verticalScrollBar()->value()==scrollBefore&&
                scroll->widget()->findChildren<QLedIndicator*>()==stableRows&&
                present==lampFor(presentKey)&&present&&!present->isChecked()&&
                present->property("session261Unavailable").toBool()&&valueFor(presentKey)&&
                valueFor(presentKey)->text()==QStringLiteral("--")&&title&&title->toolTip()==permanentHelp,
                "2J complementary refresh preserves widgets, scroll and static help; unavailable is not clear")&&ok;
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),dtcs,true,true,&dtcSample);
        }
        const auto faultStamp=MemsStructuredSample::receivedAt(dtcSample,QStringLiteral("faults_raw"));
        int toggles=0;
        const auto watch=QObject::connect(systemLamp,&QLedIndicator::toggled,systemLamp,[&](bool){++toggles;});
        for(int i=0;i<8;++i){
            Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&dtcSample);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&dtcSample);
            ok=check(systemState(true,false),"236 ordinary updates cannot reset a known fault")&&ok;
        }
        QObject::disconnect(watch);
        ok=check(toggles==0&&MemsStructuredSample::receivedAt(dtcSample,QStringLiteral("faults_raw"))==faultStamp,
            "236 no false lamp transitions or new DTC receipt on ordinary measurements")&&ok;
        // All three analog natures and both coherence positions share ONE
        // coolant indicator. Verify actual displayed values and raw help.
        QByteArray mixed(28,char(0));mixed[0]=char(0x61);mixed[1]=char(0x19);
        mixed[4]=char(4);mixed[8]=char(4);mixed[12]=char(4);
        Mems2JProtocol::noteFaultReadSuccess(&dtcSample,mixed,true);
        updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&dtcSample);
        auto *coolant=window.findChild<QLabel*>(QStringLiteral("errors2JComponentLabel_analog_4_4"));
        ok=check(clearBit&&clearBit->isChecked()&&coolant&&
                 coolant->text().contains(QStringLiteral("tension basse"))&&coolant->text().contains(QStringLiteral("tension haute"))&&
                 coolant->text().contains(QStringLiteral("présent"))&&
                 coolant->toolTip().contains(QStringLiteral("[4] / 0x04"))&&
                 coolant->toolTip().contains(QStringLiteral("[8] / 0x04"))&&
                 coolant->toolTip().contains(QStringLiteral("[12] / 0x04"))&&
                 coolant->toolTip().contains(QStringLiteral("[23] / 0x01"))&&
                 coolant->toolTip().contains(QStringLiteral("[25] / 0x01"))&&
                 coolant->toolTip().contains(I18n::text(2983530)),
                 "2J one coolant lamp retains every asserted nature and all raw mask positions")&&ok;
        Mems2JProtocol::noteFaultReadSuccess(&dtcSample,packet.left(5),false);
        updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),Mems2JProtocol::decodeFaults(packet.left(5)),true,false,&dtcSample);
        ok=check(low&&low->isChecked()&&current&&!current->isChecked()&&current->property("session261Unavailable").toBool(),
                 "2J truncated reply retains present bits without inventing absent bits")&&ok;
        updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),dtcs,false,false,&dtcSample);
        ok=check(low&&!low->isChecked()&&low->property("session261Unavailable").toBool(),
                 "2J failed read must not light stale faults")&&ok;
        ok=check(systemState(false,true),"236 unavailable read is not a healthy system or a current fault")&&ok;
        // Acknowledgement and readback use the same packet in the report
        // and the component indicators, even if an old label list is passed.
        DiagnosticPanel dtcReport;
        Mems2JProtocol::noteFaultReadSuccess(&dtcSample,mixed,true);
        const auto ack=MemsStructuredSample::clearAcknowledgementEvidence(dtcSample,QByteArray::fromHex("71cb"),QDateTime::currentMSecsSinceEpoch());
        updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),dtcs,true,true,&ack);
        dtcReport.update2JData(ack,dtcs,QStringLiteral("MEMS 2J"));
        ok=check(clearBit&&!clearBit->isChecked()&&clearBit->property("session261Unavailable").toBool()&&
                 dtcReport.structuredDiagnosticReport().contains(I18n::text(2974001)),
                 "2J ACK cannot reactivate pre-clear DTCs even with stale caller flags")&&ok;
        ok=check(systemState(false,true),"236 clear ACK alone leaves general state unknown")&&ok;
        Mems2JProtocol::archiveFaultReadBeforeClear(&dtcSample);
        QByteArray readback(28,char(0));readback[0]=char(0x61);readback[1]=char(0x19);readback[12]=char(4);
        Mems2JProtocol::noteFaultReadSuccess(&dtcSample,readback,true);
        updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),dtcs,true,true,&dtcSample);
        dtcReport.update2JData(dtcSample,dtcs,QStringLiteral("MEMS 2J"));
        const QString report=dtcReport.structuredDiagnosticReport();
        ok=check(clearBit&&clearBit->isChecked()&&coolant&&coolant->text().contains(QStringLiteral("présent"))&&
                 !coolant->text().contains(QStringLiteral("tension basse"))&&
                 report.contains(QStringLiteral("Température liquide : présent"))&&
                 !report.contains(QStringLiteral("Température liquide : tension basse"))&&
                 window.findChild<QLabel*>(QStringLiteral("errors2JGroupLabel2"))->text().contains(QStringLiteral("Température liquide : présent"))&&
                 !window.findChild<QLabel*>(QStringLiteral("errors2JGroupLabel0"))->text().contains(QStringLiteral("Température liquide : tension basse")),
                 "2J post-clear readback preserves the present fault without resurrecting historical labels")&&ok;
        ok=check(systemState(true,false),"236 persistent present fault keeps general state red")&&ok;
        QByteArray healthy(28,char(0));healthy[0]=char(0x61);healthy[1]=char(0x19);
        Mems2JProtocol::noteFaultReadSuccess(&dtcSample,healthy,true);
        updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),dtcs,true,true,&dtcSample);
        ok=check(systemState(false,false),"236 only a complete interpreted zero DTC reply establishes healthy state")&&ok;
        updateErrorDetails(&window,false,nullptr);
        ok=check(stored&&!stored->isHidden()&&legacy&&!legacy->isHidden()&&
                 stored2J&&stored2J->isHidden()&&groups2J&&groups2J->isHidden()&&
                 detail2J&&detail2J->isHidden()&&list&&list->isHidden()&&list->parentWidget()->objectName()==QStringLiteral("errorsLive")&&
                 throttleLed&&throttleLed->isHidden(),
                 "legacy errors restored after 2J disconnect")&&ok;
        QVariantMap completeReceipt=sample;
        auto packets=completeReceipt.value(QStringLiteral("_measurement_packets")).toMap();
        auto packetTimes=completeReceipt.value(QStringLiteral("_measurement_packets_at")).toMap();
        packets.insert(QStringLiteral("00"),QByteArray::fromHex("6100aabb0001"));
        packetTimes.insert(QStringLiteral("00"),receiptAt);
        completeReceipt.insert(QStringLiteral("_measurement_packets"),packets);
        completeReceipt.insert(QStringLiteral("_measurement_packets_at"),packetTimes);
        summary->update2JData(completeReceipt,QStringLiteral("MEMS 2J"));
        ok=check(visibleRows()==mechanicBase,"232 new raw bytes do not append mechanic rows")&&ok;
        bool zeroByte=false;
        for(auto *table:summary->findChildren<QTableWidget*>())for(int row=0;row<table->rowCount();++row)
            if(!table->isRowHidden(row)&&table->item(row,0)->text()==QStringLiteral("61/00 [04]"))
                zeroByte=table->item(row,2)->text()==QStringLiteral("0")&&table->item(row,3)->text().startsWith(QStringLiteral("0x00"));
        bool zeroEvidence=false;
        for(const auto &row:MemsStructuredSample::received2JRows(completeReceipt,receiptAt))
            if(row.address==QStringLiteral("61/00 [04]"))zeroEvidence=row.received==QStringLiteral("0")&&row.hex.startsWith(QStringLiteral("0x00"));
        ok=check(!zeroByte&&zeroEvidence,"232 zero byte remains in technical evidence, not a standalone mechanic row")&&ok;
        if(auto *raw=window.findChild<QWidget*>(QStringLiteral("raw"))){
            updateRawData2JBytes(raw,completeReceipt);
            int rawRows=0;
            for(auto *panel:raw->findChildren<QWidget*>(QStringLiteral("structured2JBytes")))
                rawRows+=panel->layout()->count()/4;
            ok=check(rawRows==0&&raw->property("session2JRawRows").toBool(),"232 raw-only evidence creates no extra mechanic rows")&&ok;
            // P05: use a real decoded temperature block with identical row
            // identities across failure and recovery, not artificial fields.
            QVariantMap temperatures=completeReceipt;
            Mems2JProtocol::decodeMeasurement(0x00,QByteArray::fromHex("61000b100b100b1008b80b140b140251108800fc08b8"),&temperatures);
            updateRawData2JBytes(raw,temperatures);
            auto *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
            const int previous=tabs?tabs->currentIndex():-1;
            int rawIndex=-1;
            if(tabs)for(int index=0;index<tabs->count();++index)
                if(actualPage(tabs->widget(index))==raw){rawIndex=index;break;}
            auto *scroll=rawIndex>=0?qobject_cast<QScrollArea*>(tabs->widget(rawIndex)):nullptr;
            const int oldMaximum=scroll?scroll->maximumHeight():QWIDGETSIZE_MAX;
            if(scroll){tabs->setCurrentIndex(rawIndex);scroll->setMaximumHeight(120);}
            QCoreApplication::processEvents();fitRawDataPage(raw);QCoreApplication::processEvents();
            QPointer<QLabel> readRow;int readOffset=0;
            if(scroll){
                auto *bar=scroll->verticalScrollBar();
                // With byte rows removed, scroll to the first actual
                // additional measurement instead of assuming half-page.
                bar->setValue(0);
                int firstExtra=-1;
                for(auto *panel:raw->findChildren<QWidget*>(QStringLiteral("structured2JBytes"))){
                    auto *grid=qobject_cast<QGridLayout*>(panel->layout());
                    if(!grid||!grid->count())continue;
                    auto *label=grid->itemAtPosition(0,1)->widget();
                    if(label){const int y=label->mapTo(scroll->viewport(),QPoint()).y();if(firstExtra<0||y<firstExtra)firstExtra=y;}
                }
                if(firstExtra>=0)bar->setValue(firstExtra+2);
                for(auto *panel:raw->findChildren<QWidget*>(QStringLiteral("structured2JBytes"))){
                    auto *grid=qobject_cast<QGridLayout*>(panel->layout());
                    for(int row=0;grid&&row<grid->count()/4;++row){
                        auto *label=qobject_cast<QLabel*>(grid->itemAtPosition(row,1)->widget());
                        if(!label||!label->isVisible())continue;
                        const int y=label->mapTo(scroll->viewport(),QPoint()).y();
                        if(y<=0&&(!readRow||y>readOffset)){readRow=label;readOffset=y;}
                    }
                }
            }
            const auto rawAnchored=[&](){
                return scroll&&readRow&&readRow->isVisible()&&scroll->verticalScrollBar()->value()>0&&
                    qAbs(readRow->mapTo(scroll->viewport(),QPoint()).y()-readOffset)<=1;
            };
            const bool initiallyAnchored=rawAnchored();
            Mems2JProtocol::beginMeasurementAttempt(&temperatures,0x00);
            updateRawData2JBytes(raw,temperatures);QCoreApplication::processEvents();
            const bool afterFailure=rawAnchored();
            QVector<QLabel*> labels;QVector<int> minima;
            for(auto *panel:raw->findChildren<QWidget*>(QStringLiteral("structured2JBytes"))){
                auto *grid=qobject_cast<QGridLayout*>(panel->layout());
                for(int row=0;grid&&row<grid->count()/4;++row){
                    labels.append(qobject_cast<QLabel*>(grid->itemAtPosition(row,1)->widget()));
                    minima.append(grid->rowMinimumHeight(row));
                }
            }
            Mems2JProtocol::decodeMeasurement(0x00,QByteArray::fromHex("61000b100b100b1008b80b140b140251108800fc08b8"),&temperatures);
            updateRawData2JBytes(raw,temperatures);
            int i=0;bool stable=true;
            for(auto *panel:raw->findChildren<QWidget*>(QStringLiteral("structured2JBytes"))){
                auto *grid=qobject_cast<QGridLayout*>(panel->layout());
                for(int row=0;grid&&row<grid->count()/4;++row,++i)
                    stable=stable&&i<labels.size()&&grid->itemAtPosition(row,1)->widget()==labels.at(i)&&
                        grid->rowMinimumHeight(row)==minima.at(i);
            }
            ok=check(stable&&i==labels.size(),"233 raw row identity and identical height after read recovery")&&ok;
            QCoreApplication::processEvents();
            ok=check(initiallyAnchored&&afterFailure&&rawAnchored(),"P05 raw viewport keeps the same description and pixel offset on failure and recovery")&&ok;
            if(scroll)scroll->setMaximumHeight(oldMaximum);
            if(previous>=0)tabs->setCurrentIndex(previous);
            QCoreApplication::processEvents();
            clearRawData2JBytes(raw);
            ok=check(!raw->property("session2JRawRows").toBool(),"legacy raw data layout restored")&&ok;
        }
        // P05: even a very long received value must not grow a row.
        // Original full text remains available in the cell and hover help.
        QTableWidget *batteryTable=nullptr;int batteryRow=-1;
        for(auto *table:summary->findChildren<QTableWidget*>())
            for(int row=0;row<table->rowCount();++row)
                if(!table->isRowHidden(row)&&table->item(row,2)->text()==QStringLiteral("12345")){
                    batteryTable=table;batteryRow=row;
                }
        if(batteryTable){
            auto *identity=batteryTable->item(batteryRow,0);
            // Put a real viewport below the row under test. Restrict
            // only the test viewport; restore the normal UI afterwards.
            auto *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
            const int previous=tabs?tabs->currentIndex():-1;
            int summaryIndex=-1;
            if(tabs)for(int index=0;index<tabs->count();++index)
                if(tabs->widget(index)==summary||tabs->widget(index)->isAncestorOf(summary)){summaryIndex=index;break;}
            const int oldMaximum=batteryTable->maximumHeight();
            if(summaryIndex>=0)tabs->setCurrentIndex(summaryIndex);
            batteryTable->setMaximumHeight(120);
            QCoreApplication::processEvents();
            const int width=batteryTable->columnWidth(0);
            int target=batteryRow+1;
            while(target<batteryTable->rowCount()&&batteryTable->isRowHidden(target))++target;
            if(target<batteryTable->rowCount())
                batteryTable->scrollToItem(batteryTable->item(target,0),QAbstractItemView::PositionAtTop);
            auto *bar=batteryTable->verticalScrollBar();
            bar->setValue(bar->value()+2);
            const int first=batteryTable->rowAt(0);
            const int offset=first>=0?batteryTable->rowViewportPosition(first):0;
            auto *firstItem=first>=0?batteryTable->item(first,0):nullptr;
            const int originalHeight=batteryTable->rowHeight(batteryRow);
            const bool scrolled=summaryIndex>=0&&batteryTable->isVisible()&&bar->value()>0&&first>batteryRow&&firstItem;
            QVariantMap longer=completeReceipt;
            longer.insert("battery_v",12345.678);
            auto words=longer.value("_received").toMap();words.insert("battery_v",QString(120,QLatin1Char('A')));
            longer.insert("_received",words);
            summary->update2JData(longer,QStringLiteral("MEMS 2J"));
            QCoreApplication::processEvents();
            const int duringLong=batteryTable->rowHeight(batteryRow);
            const bool fullTextRetained=batteryTable->item(batteryRow,2)->text()==QString(120,QLatin1Char('A'));
            bool uniform=true;
            for(int row=0;row<batteryTable->rowCount();++row)
                if(!batteryTable->isRowHidden(row))uniform=uniform&&batteryTable->rowHeight(row)==originalHeight;
            // Scroll the long cell into view and verify actual hover text;
            // restore the captured position before checking the next sample.
            const int savedScroll=bar->value();
            batteryTable->scrollToItem(batteryTable->item(batteryRow,2),QAbstractItemView::PositionAtTop);
            const QPoint hover=batteryTable->visualItemRect(batteryTable->item(batteryRow,2)).center();
            QHelpEvent longHelp(QEvent::ToolTip,hover,batteryTable->viewport()->mapToGlobal(hover));
            QApplication::sendEvent(batteryTable->viewport(),&longHelp);
            const bool fullHelp=QToolTip::text().contains(QString(120,QLatin1Char('A')));
            QToolTip::hideText();bar->setValue(savedScroll);
            const auto stillAnchored=[&](){
                return scrolled&&batteryTable->rowAt(0)==first&&batteryTable->item(first,0)==firstItem&&
                    qAbs(batteryTable->rowViewportPosition(first)-offset)<=1;
            };
            const bool afterGrowth=stillAnchored();
            summary->update2JData(completeReceipt,QStringLiteral("MEMS 2J"));
            QCoreApplication::processEvents();
            ok=check(batteryTable->item(batteryRow,0)==identity&&batteryTable->columnWidth(0)==width&&
                     duringLong==originalHeight&&batteryTable->rowHeight(batteryRow)==originalHeight&&
                     uniform&&fullTextRetained&&fullHelp&&!batteryTable->wordWrap()&&
                     batteryTable->verticalScrollMode()==QAbstractItemView::ScrollPerPixel,
                     "233 fixed summary row heights and full overflow help after long/short received text")&&ok;
            ok=check(afterGrowth&&stillAnchored(),"233 summary preserves visible row and pixel offset despite long/short received text")&&ok;
            batteryTable->setMaximumHeight(oldMaximum);
            if(previous>=0)tabs->setCurrentIndex(previous);
            QCoreApplication::processEvents();
        }else ok=check(false,"P05 battery row available")&&ok;
        summary->update2JData(QVariantMap(),QStringLiteral("MEMS 2J"),false,true);
        summary->update2JData(completeReceipt,QStringLiteral("MEMS 2J"));
        summary->update2JData(QVariantMap(),QStringLiteral("MEMS 3"));
        for(auto *table:summary->findChildren<QTableWidget*>())
            ok=check(!table->property("session2JStableGeometry").toBool(),"P05 legacy geometry restored")&&ok;
        ok=check(visibleRows()==12,"Every acquired MEMS 3 field must have a row")&&ok;
        summary->showNaDocumentation();
        ok=check(visibleRows()==56,"All 56 rows restored after family change")&&ok;
        int tableIndex=0;
        for(auto *table:summary->findChildren<QTableWidget*>()){
            bool same=tableIndex<ordinaryHeights.size()&&table->rowCount()==ordinaryHeights.at(tableIndex).size()&&
                int(table->verticalScrollMode())==ordinaryModes.at(tableIndex)&&
                int(table->verticalScrollBarPolicy())==ordinaryPolicies.at(tableIndex);
            for(int row=0;same&&row<table->rowCount();++row)
                same=table->rowHeight(row)==ordinaryHeights.at(tableIndex).at(row);
            ok=check(same,"P05 ordinary row heights and scrolling restored after offline/live 2J")&&ok;
            ++tableIndex;
        }
    }


    // Phase 1: the former ROSCO rank contains the new presentation and the
    // original technical controls. No second diagnostic panel or worker.
    QWidget *workshopPage=actualPage(tabs->widget(9));
    auto *sections=workshopPage?workshopPage->findChild<QTabWidget*>(QStringLiteral("workshopSections")):nullptr;
    auto *repair=sections?dynamic_cast<WorkshopTestPage*>(sections->widget(0)):nullptr;
    QWidget *roscoPage=workshopPage?workshopPage->findChild<QWidget*>(QStringLiteral("workshopRoscoProtocol")):nullptr;
    QTextEdit *roscoOutput=roscoPage?roscoPage->findChild<QTextEdit*>():nullptr;
    ok=check(sections&&sections->count()==2&&repair&&roscoPage&&roscoOutput&&roscoOutput->isReadOnly()&&
             !roscoPage->findChild<QGroupBox*>(QStringLiteral("ecuRoscoNotesBox"))&&
             window.findChildren<DiagnosticPanel*>().size()==1,
             "Workshop and original ROSCO controls share stable navigation and one panel")&&ok;
    {
        using namespace Mems222;
        MapTransient map;
        map.add(true,40,850,true,true,false,1000);
        map.add(true,41,850,true,true,false,1300);
        map.add(true,42,850,true,true,false,1600);
        const bool started=map.start(1700);
        map.add(true,71,3600,false,true,false,1800);
        map.add(true,24,1500,false,true,false,2100);
        map.add(true,40,850,true,true,false,2400);
        using V=LegacyMapVerdict;
        ok=check(started&&legacyMapVerdict(map,true,true,2400,1,37,52,1)==V::WithinObservedChecks&&
            legacyMapVerdict(map,true,true,2400,1,43,52,1)==V::OutsideIdleReference&&
            legacyMapVerdict(map,true,true,2400,1,37,52,2)==V::Incomplete&&
            legacyMapVerdict(map,true,true,2400,13,37,52,1)==V::Incomplete&&
            legacyMapVerdict(map,true,true,2400,1,37,52,3)==V::Incomplete&&
            legacyMapVerdict(map,false,true,2400,1,37,52,1)==V::Incomplete&&
            legacyMapVerdict(map,true,true,5500,1,37,52,1)==V::Incomplete,
            "Legacy TestBook MAP verdict only uses established and fresh measured thresholds")&&ok;
        map.faultUnknown=true;
        ok=check(legacyMapVerdict(map,true,true,2400,1,37,52,1)==V::Incomplete,
            "Unknown MAP fault status prevents a conform verdict")&&ok;
    }
    {
        using namespace Mems222;
        LambdaReading reading;reading.rpmKnown=reading.voltageKnown=reading.statusKnown=reading.loopKnown=reading.frequencyKnown=reading.dutyKnown=true;
        reading.rpm=800;reading.statusRaw=1;reading.loopRaw=1;reading.frequencyRaw=3;reading.dutyRaw=42;reading.voltageRaw=100;
        LambdaObservation normal;
        normal.add(reading,1000);reading.voltageRaw=20;normal.add(reading,3500);reading.voltageRaw=100;normal.add(reading,6000);
        using LV=LegacyLambdaVerdict;
        ok=check(legacyLambdaVerdict(normal,true,true,6000,true)==LV::ActivityObserved&&
            legacyLambdaVerdict(normal,true,false,6000,true)==LV::Incomplete&&
            legacyLambdaVerdict(normal,true,true,9001,true)==LV::Incomplete,
            "Legacy lambda verdict requires current complete evidence")&&ok;
        reading.statusRaw=0;LambdaObservation fault;
        fault.add(reading,1000);fault.add(reading,3500);fault.add(reading,6000);
        ok=check(legacyLambdaVerdict(fault,true,true,6000,false)==LV::ReportedFault,
            "Repeated ECU lambda fault is reported without a component diagnosis")&&ok;
    }
    {
        using namespace Mems222;
        LegacyIdleReading reading;
        reading.rpmKnown=reading.contactKnown=reading.closed=reading.positionKnown=reading.hotKnown=reading.baseKnown=true;
        reading.rpm=875;reading.position=0;reading.hot=35;reading.base=45;
        LegacyIdleObservation idle;Range temperature,gap;
        for(int i=0;i<3;++i){idle.add(reading,1000+i*2500);temperature.add(90,false);gap.add(35,false);}
        using IV=LegacyIdleVerdict;
        ok=check(legacyIdleVerdict(idle,true,true,6000,true,temperature,0,0,gap)==IV::ReceptionObserved&&
                 legacyIdleVerdict(idle,true,true,6000,false,temperature,0,0,gap)==IV::Incomplete&&
                 legacyIdleVerdict(idle,true,true,9001,true,temperature,0,0,gap)==IV::Incomplete&&
                 legacyIdleVerdict(idle,true,true,6000,true,temperature,0,1,gap)==IV::Incomplete,
                 "DDBC5201 requires qualified warm-idle reception without an OEM mechanical verdict")&&ok;
    }
    {
        using namespace Mems222;
        CrankReading engine;engine.rpmKnown=true;engine.rpm=875;
        TemperatureReading temp;temp.received=temp.plausible=temp.faultKnown=true;temp.celsius=88;
        LegacyWarmupTarget target;
        target.add(engine,temp,true,1000);target.add(engine,temp,true,1250);target.add(engine,temp,true,1500);
        ok=check(target.qualified(true,true,true,1500)&&!target.qualified(false,true,true,1500)&&
            !target.qualified(true,false,true,1500)&&!target.qualified(true,true,false,1500)&&
            !target.reached(4501),"Legacy warmup requires fresh consecutive qualified receipts")&&ok;
        temp.celsius=111;target.add(engine,temp,true,1750);
        ok=check(target.interrupted&&!target.reached(1750),"Warmup observation stops above host thermal bound")&&ok;
    }
    using WorkshopState=DiagnosticPanel::WorkshopState;
    for(const auto state:{WorkshopState::NotTested,WorkshopState::Running,WorkshopState::Conform,WorkshopState::Incomplete,WorkshopState::Fault}){
        ok=check(DiagnosticPanel::finalizeWorkshopState(state,false,false)==WorkshopState::Incomplete&&
                 DiagnosticPanel::finalizeWorkshopState(state,true,true)==WorkshopState::Incomplete,
                 "Interrupted or changed workshop session never retains a terminal verdict")&&ok;
    }
    ok=check(DiagnosticPanel::finalizeWorkshopState(WorkshopState::Running,true,false)==WorkshopState::Incomplete&&
             DiagnosticPanel::finalizeWorkshopState(WorkshopState::Conform,true,false)==WorkshopState::Conform&&
             DiagnosticPanel::finalizeWorkshopState(WorkshopState::Fault,true,false)==WorkshopState::Fault,
             "Only completed workshop verdicts remain final")&&ok;
    {
        using namespace TestBook2JSensors;
        Series drive;drive.begin(10);
        drive.add({0,1000,11});
        drive.add({1,1100,11}); // duplicate is ignored
        bool qualified=!driveSwitchChanged(drive,1100);
        drive.add({0,1200,12});qualified=qualified&&!driveSwitchChanged(drive,1200);
        drive.add({1,1300,13});qualified=qualified&&driveSwitchChanged(drive,1300);
        qualified=qualified&&!driveSwitchChanged(drive,100000);
        drive.add({0,5000,14});qualified=qualified&&!driveSwitchChanged(drive,5000);
        ok=check(qualified,"DRIVESW6 requires distinct fresh receipt states; duplicate, stale and interrupted series cannot pass")&&ok;
    }
    {
        using namespace TestBook2JSensors;
        const QString key=QStringLiteral("fan_request_input"),block=QStringLiteral("0F");
        const auto packet=[&](int bits,int value,qulonglong seq,qint64 at){
            QByteArray raw;raw.append(char(0x61));raw.append(char(0x0f));raw.append(char(bits));
            return QVariantMap{{key,value},{"_measurement_available",QVariantMap{{key,true}}},
                {"_received_at",QVariantMap{{key,at}}},{"_measurement_field_sequence",QVariantMap{{key,seq}}},
                {"_measurement_sources",QVariantMap{{key,15}}},{"_measurement_block_available",QVariantMap{{block,true}}},
                {"_measurement_packets",QVariantMap{{block,raw}}},{"_measurement_packets_sequence",QVariantMap{{block,seq}}},
                {"_measurement_packets_at",QVariantMap{{block,at}}}};
        };
        Reading sample;
        bool qualified=fanRequestReading(packet(0x06,1,11,1000),1100,10,900,sample)&&sample.value==1;
        qualified=qualified&&fanRequestReading(packet(0x12,0,12,1000),1100,10,900,sample)&&sample.value==0;
        qualified=qualified&&!fanRequestReading(packet(0x02,1,11,1000),1100,10,900,sample);
        qualified=qualified&&!fanRequestReading(packet(0x04,1,11,1000),1100,10,900,sample);
        qualified=qualified&&!fanRequestReading(packet(0x06,1,10,1000),1100,10,900,sample);
        qualified=qualified&&!fanRequestReading(packet(0x06,1,11,800),1100,10,900,sample);
        qualified=qualified&&!fanRequestReading(packet(0x06,1,11,1000),100000,10,900,sample);
        ok=check(qualified,"FANSWI6 requires fresh contact-on receipt with matching 0F mask 04")&&ok;
    }
    for(const auto &group:{QStringLiteral("legacy"),QStringLiteral("2J"),QStringLiteral("3")}){
        const auto catalogue=DiagnosticPanel::workshopCatalog(group);
        const int expected=group==QStringLiteral("legacy")?27:group==QStringLiteral("2J")?45:6;
        bool valid=catalogue.size()==expected;
        for(int i=0;i<catalogue.size();++i)valid=valid&&!catalogue.at(i).isEmpty()&&WorkshopTestPage::category(group,i)>0;
        ok=check(valid,"Workshop catalogue retains every test and a stable category")&&ok;
        if(auto *panel=window.findChild<DiagnosticPanel*>()){
            for(int i=0;i<catalogue.size();++i){
                const auto outcome=panel->runWorkshopTest(group,i);
                ok=check(outcome.state==DiagnosticPanel::WorkshopState::Incomplete&&!outcome.details.isEmpty()&&
                         !DiagnosticPanel::workshopEvidenceNote(group,i).isEmpty(),
                         "Every offline workshop entry must be inconclusive with evidence limits")&&ok;
            }
        }
    }
    auto *workshopScroll=repair?repair->findChild<QScrollArea*>(QStringLiteral("workshopCardsScroll")):nullptr;
    auto *workshopReport=repair?repair->findChild<QPushButton*>(QStringLiteral("workshopReport")):nullptr;
    ok=check(workshopScroll&&workshopReport&&!workshopReport->isEnabled(),"Workshop cards and empty report exist offline")&&ok;

    QWidget *otherPage=window.findChild<QWidget*>(QStringLiteral("other_ecus_tab"));
    QFrame *rc5Panel=window.findChild<QFrame*>(QStringLiteral("otherEcusAirbagRc5"));
    QFrame *immobiliserPanel=window.findChild<QFrame*>(QStringLiteral("otherEcusImmobiliser"));
    QFrame *keysPanel=window.findChild<QFrame*>(QStringLiteral("otherEcusKeys"));
    ok=check(otherPage && rc5Panel && immobiliserPanel && keysPanel,
             "Other ECUs must have three independent columns") && ok;
    if(otherPage){
        // PLIP monitoring shares the 5AS worker, with no second ECU connection.
        const QList<QPushButton*> actions=otherPage->findChildren<QPushButton*>();
        ok=check(actions.size()==30,
                 "Six RC5, seventeen 5AS and immobiliser, four PLIP and three cable-help buttons required") && ok;
        const char *const ids[]={
            "rc5ConnectButton","rc5DisconnectButton",
            "rc5ReadFaultsButton","rc5ClearFaultsButton","rc5SaveLogButton","rc5IdentificationButton"
        };
        for(const char *id:ids)
            ok=check(rc5Panel && rc5Panel->findChild<QPushButton*>(QString::fromLatin1(id))
                     !=nullptr,"Required RC5 action missing") && ok;
        QPushButton *connectAction=otherPage->findChild<QPushButton*>(
            QStringLiteral("rc5ConnectButton"));
        QPushButton *disconnectAction=otherPage->findChild<QPushButton*>(
            QStringLiteral("rc5DisconnectButton"));
        QPushButton *readAction=otherPage->findChild<QPushButton*>(
            QStringLiteral("rc5ReadFaultsButton"));
        QPushButton *clearAction=otherPage->findChild<QPushButton*>(
            QStringLiteral("rc5ClearFaultsButton"));
        QPushButton *saveAction=otherPage->findChild<QPushButton*>(
            QStringLiteral("rc5SaveLogButton"));
        QPushButton *identifyAction=otherPage->findChild<QPushButton*>(QStringLiteral("rc5IdentificationButton"));
        ok=check(identifyAction && !identifyAction->isEnabled(),"RC5 identification starts disconnected") && ok;
        ok=check(connectAction && connectAction->isEnabled() &&
                 disconnectAction && !disconnectAction->isEnabled() &&
                 readAction && !readAction->isEnabled() &&
                 clearAction && !clearAction->isEnabled() &&
                 saveAction && !saveAction->isEnabled(),
                 "RC5 must start disconnected with no automatic ECU command or trace") && ok;
        QTableWidget *faultGrid=otherPage->findChild<QTableWidget*>(
            QStringLiteral("rc5FaultsTable"));
        ok=check(faultGrid && faultGrid->columnCount()==3 &&
                 faultGrid->rowCount()==0,
                 "RC5 DTC table must start empty with three columns") && ok;
        for(QFrame *panel:{rc5Panel,immobiliserPanel,keysPanel}){
            if(panel)
                ok=check(panel->parentWidget()==otherPage &&
                         panel->sizePolicy().horizontalPolicy()==QSizePolicy::Expanding,
                         "Module must occupy a flexible column") && ok;
        }
        const char *const helpIds[]={
            "rc5CableInfoButton","immobiliserCableInfoButton","keysCableInfoButton"
        };
        const QFrame *const helpPanels[]={rc5Panel,immobiliserPanel,keysPanel};
        for(int i=0;i<3;++i){
            const QFrame *panel=helpPanels[i];
            QPushButton *help=otherPage->findChild<QPushButton*>(
                QString::fromLatin1(helpIds[i]));
            ok=check(help && help->isEnabled() && panel &&
                     help->parentWidget()==panel &&
                     panel->layout() &&
                     panel->layout()->itemAt(panel->layout()->count()-1)->widget()==help,
                     "Cable information button must be active at bottom of its own module") && ok;
        }
        if(keysPanel){
            QPushButton *plipControl=otherPage->findChild<QPushButton*>(
                QStringLiteral("lucas5asPlipControlButton"));
            QPushButton *plipReset=otherPage->findChild<QPushButton*>(
                QStringLiteral("lucas5asPlipResetButton"));
            QTableWidget *plipTable=otherPage->findChild<QTableWidget*>(
                QStringLiteral("lucas5asPlipTable"));
            QPushButton *learnStart=otherPage->findChild<QPushButton*>(
                QStringLiteral("lucas5asPlipLearnStartButton"));
            QPushButton *learnStop=otherPage->findChild<QPushButton*>(
                QStringLiteral("lucas5asPlipLearnStopButton"));
            QLabel *learningStatus=otherPage->findChild<QLabel*>(
                QStringLiteral("lucas5asPlipLearningStatus"));
            ok=check(keysPanel->findChildren<QPushButton*>().size()==5 &&
                     learnStart && !learnStart->isEnabled() &&
                     learnStop && !learnStop->isEnabled() &&
                     learningStatus && learningStatus->text()==I18n::text(16962) &&
                     plipControl && plipControl->isEnabled() &&
                     plipReset && plipReset->isEnabled() &&
                     plipTable && plipTable->rowCount()==4 &&
                     plipTable->columnCount()==3 &&
                     plipTable->verticalScrollBarPolicy()==Qt::ScrollBarAlwaysOn,
                     "PLIP monitor starts idle with four raw slots and no ECU command") && ok;
        }
        QPushButton *fiveConnect=otherPage->findChild<QPushButton*>(
            QStringLiteral("lucas5asConnectButton"));
        QPushButton *fiveDisconnect=otherPage->findChild<QPushButton*>(
            QStringLiteral("lucas5asDisconnectButton"));
        QPushButton *fiveRead=otherPage->findChild<QPushButton*>(
            QStringLiteral("lucas5asReadStatusButton"));
        QTableWidget *fiveTable=otherPage->findChild<QTableWidget*>(
            QStringLiteral("lucas5asStatusTable"));
        QPlainTextEdit *fiveLog=otherPage->findChild<QPlainTextEdit*>(
            QStringLiteral("lucas5asDiagnosticLog"));
        ok=check(fiveConnect && fiveConnect->isEnabled() &&
                 fiveDisconnect && !fiveDisconnect->isEnabled() &&
                 fiveRead && !fiveRead->isEnabled() &&
                 fiveTable && fiveTable->columnCount()==2 &&
                 fiveTable->rowCount()==0 &&
                 fiveTable->verticalScrollBarPolicy()==Qt::ScrollBarAlwaysOn &&
                 fiveLog && fiveLog->isReadOnly(),
                 "Lucas 5AS starts disconnected, no automatic command, with a read-only log") && ok;
        if(immobiliserPanel){
            ok=check(immobiliserPanel->findChildren<QPushButton*>().size()==15,
                     "Lucas 5AS retains existing controls and adds ECU association") && ok;
            auto *engineAssociate=immobiliserPanel->findChild<QPushButton*>(QStringLiteral("mems2jImmobiliserAssociateButton"));
            ok=check(engineAssociate&&!engineAssociate->isEnabled()&&!engineAssociate->text().isEmpty(),
                "MEMS 2J association button is visible and labelled, disabled without engine connection") && ok;
            auto *engineTest=immobiliserPanel->findChild<QPushButton*>(QStringLiteral("mems2jImmobiliserStatusButton"));
            ok=check(engineTest&&!engineTest->isEnabled()&&!engineTest->text().isEmpty(),
                "MEMS 2J security read button exists and starts disabled without engine connection") && ok;
            auto *engineEnable=immobiliserPanel->findChild<QPushButton*>(QStringLiteral("mems2jImmobiliserEnableButton"));
            auto *engineDisable=immobiliserPanel->findChild<QPushButton*>(QStringLiteral("mems2jImmobiliserDisableButton"));
            auto *armed=immobiliserPanel->findChild<QPushButton*>(QStringLiteral("memsRemoteArmedTestButton"));
            auto *disarmed=immobiliserPanel->findChild<QPushButton*>(QStringLiteral("memsRemoteDisarmedTestButton"));
            ok=check(engineEnable&&!engineEnable->isEnabled()&&
                     engineEnable->text()==QStringLiteral("Activer l’antidémarrage")&&
                     engineDisable&&!engineDisable->isEnabled()&&
                     engineDisable->text()==QStringLiteral("Désactiver l’antidémarrage"),
                     "Original immobiliser controls retained without engine connection")&&ok;
            ok=check(armed&&!armed->isEnabled()&&armed->text()==QStringLiteral("Tester après armement")&&
                     disarmed&&!disarmed->isEnabled()&&disarmed->text()==QStringLiteral("Tester après désarmement")&&
                     !armed->toolTip().isEmpty()&&armed->toolTip()==disarmed->toolTip(),
                     "Separate remote-operation diagnostic checks are present")&&ok;
        }
        const char *const extraIds[]={
            "lucas5asLiveStatusButton","lucas5asTestHornButton",
            "lucas5asTestLedButton","lucas5asTestHazardsButton",
            "lucas5asSaveLogButton"
        };
        for(const char *id:extraIds){
            QPushButton *button=otherPage->findChild<QPushButton*>(
                QString::fromLatin1(id));
            ok=check(button && !button->isEnabled(),
                     "Live/test/save commands must start disabled without ECU") && ok;
        }
        QTimer *liveTimer=otherPage->findChild<QTimer*>(
            QStringLiteral("lucas5asLiveTimer"));
        ok=check(liveTimer && !liveTimer->isActive() &&
                 liveTimer->interval()==1000,
                 "Lucas 5AS live monitoring must begin stopped") && ok;

        // Exercise the actual offline help in each module, not only its
        // translation string or existence. Auto-close the modal from the
        // local event loop; never open a COM port or talk to an ECU.
        for(int i=0;i<3;++i){
            QPushButton *help=otherPage->findChild<QPushButton*>(
                QString::fromLatin1(helpIds[i]));
            if(!help)continue;
            bool opened=false;
            QTimer::singleShot(0,&window,[&window,&opened,i](){
                QDialog *dialog=window.findChild<QDialog*>(
                    QStringLiteral("otherEcusCableHelpDialog"));
                QTextBrowser *text=dialog
                    ? dialog->findChild<QTextBrowser*>(
                        QStringLiteral("otherEcusCableHelpContents")) : nullptr;
                opened=dialog && dialog->isVisible() && text &&
                    text->isReadOnly() &&
                    dialog->windowTitle()==I18n::text(16891+2*i) &&
                    text->toPlainText().size()>150 &&
                    text->verticalScrollBar()!=nullptr;
                if(dialog)dialog->accept();
                else if(QWidget *modal=qApp->activeModalWidget())modal->close();
            });
            help->click();
            ok=check(opened,
                     "Cable help must open a scrollable translated offline dialog") && ok;
        }
    }

    // The update action is a footer control, immediately after the footer
    // label. There must be only one button and no header duplicate.
    QFrame *databaseFooter=window.findChild<QFrame*>(
        QStringLiteral("memsDatabaseFooter"));
    QLabel *updateTitle=window.findChild<QLabel*>(
        QStringLiteral("memsDatabaseUpdateTitle"));
    QPushButton *databaseUpdate=window.findChild<QPushButton*>(
        QStringLiteral("documentaryUpdateButton"));
    ok=check(databaseFooter && updateTitle && databaseUpdate,
             "Database update action must be present in footer") && ok;
    if(databaseFooter && updateTitle && databaseUpdate){
        QLayout *footerLayout=databaseFooter->layout();
        ok=check(databaseUpdate->parentWidget()==databaseFooter &&
                 footerLayout &&
                 footerLayout->indexOf(databaseUpdate)==
                    footerLayout->indexOf(updateTitle)+1,
                 "Update button must follow database footer title") && ok;
        ok=check(databaseUpdate->text()==QStringLiteral(
                     "Rechercher une mise à jour"),
                 "French update button label is incorrect") && ok;
    }
    ok=check(window.findChildren<QPushButton*>(
                QStringLiteral("documentaryUpdateButton")).size()==1,
             "Duplicate database update action detected") && ok;

    // The database page now belongs to the actual document workspace:
    // no redundant six statistics cards or obsolete "disabled" message.
    for(int key : {7168,7169,7170,7171,7172,7173}){
        bool found=false;
        for(QLabel *item : window.findChildren<QLabel*>())
            found |= item->property("i18nKey").toInt()==key &&
                     item->property("i18nKey").isValid();
        ok=check(!found,
                 "Redundant database metric cards are still constructed") && ok;
    }
    ok=check(window.findChild<QLabel*>(
                 QStringLiteral("memsDatabaseUpdateState"))==nullptr,
             "Obsolete disabled database update status remains") && ok;
    QLabel *headerScope=window.findChild<QLabel*>(
        QStringLiteral("memsDatabaseScopeSummary"));
    ok=check(headerScope && headerScope->wordWrap() &&
             headerScope->text().contains(QStringLiteral("MEMS 1.9")),
             "Database heading must show full system list without clipping") && ok;

    QTableWidget *resultTable=window.findChild<QTableWidget*>(
        QStringLiteral("memsDatabaseResults"));
    ok=check(resultTable && resultTable->horizontalHeader(),
             "Database result columns not present") && ok;
    if(resultTable && resultTable->horizontalHeader()){
        QHeaderView *header=resultTable->horizontalHeader();
        ok=check(!header->stretchLastSection() &&
                 header->sectionResizeMode(0)==QHeaderView::Fixed &&
                 header->sectionResizeMode(1)==QHeaderView::Fixed &&
                 header->sectionResizeMode(2)==QHeaderView::Fixed &&
                 resultTable->columnCount()==3 &&
                 resultTable->columnWidth(1)==114 &&
                 resultTable->columnWidth(2)==120,
                 "Database layout: Result grows, Generation 114, Type 120") && ok;
    }

    // The revised help loads real bundled HTML into an offline dark Qt dialog.
    // It must contain the update instructions and a navigable section index.
    HelpViewer manual(QStringLiteral("SESSION UI TEST"),&window);
    QListWidget *chapters=manual.findChild<QListWidget*>(
        QStringLiteral("memsHelpNavigation"));
    QTextBrowser *helpBody=manual.findChild<QTextBrowser*>(
        QStringLiteral("memsHelpContent"));
    ok=check(chapters && chapters->count()>=29,
             "Help must provide an offline chapter navigation") && ok;
    ok=check(helpBody &&
             helpBody->toPlainText().contains(QStringLiteral(
                 "Rechercher une mise à jour")) &&
             helpBody->toPlainText().contains(QStringLiteral(
                 "Masquer automatiquement la barre des tâches")),
             "Help must document database updates and optional taskbar behaviour") && ok;
    ok=check(helpBody && helpBody->toPlainText().contains(QStringLiteral("point d’interrogation orange"))
             &&helpBody->toHtml().contains(QStringLiteral(":/icons/helpbubble.png")),
             "Offline Help must explain and display the actual new question mark")&&ok;
    ok=check(helpBody &&
             helpBody->toPlainText().contains(QStringLiteral("MEMS 2J")) &&
             helpBody->toHtml().contains(QStringLiteral("qrc:/help/images/")),
             "Help must document MEMS 2J and link bundled images for zoom") && ok;
    // Exercise the real bundled screenshot viewer, including interactive zoom.
    const QUrl screenshot(QStringLiteral(
        "qrc:/help/images/Capture%20d%E2%80%99%C3%A9cran%20(905).png"));
    const bool invoked=QMetaObject::invokeMethod(
        &manual,"onAnchorClicked",Qt::DirectConnection,Q_ARG(QUrl,screenshot));
    QDialog *imageDialog=manual.findChild<QDialog*>(
        QStringLiteral("memsHelpImageZoom"));
    QSlider *imageZoom=imageDialog?imageDialog->findChild<QSlider*>(
        QStringLiteral("memsHelpImageZoomSlider")):nullptr;
    QLabel *expanded=imageDialog?imageDialog->findChild<QLabel*>(
        QStringLiteral("memsHelpZoomedImage")):nullptr;
    const bool imageOpened=invoked && imageDialog && imageZoom &&
                           expanded && expanded->pixmap() &&
                           !expanded->pixmap()->isNull();
    int startingWidth=imageOpened?expanded->pixmap()->width():0;
    if(imageZoom) imageZoom->setValue(200);
    const bool zoomWorked=imageOpened && expanded->pixmap() &&
        expanded->pixmap()->width()>=startingWidth &&
        expanded->pixmap()->width()>550;
    ok=check(imageOpened && zoomWorked,
             "Help screenshot click must open a scalable offline image") && ok;
    if(imageDialog)imageDialog->close();
    ok=check(window.findChild<QPushButton*>(
                 QStringLiteral("uiProgramUpdateButton")) &&
             window.findChild<QAction*>(
                 QStringLiteral("programUpdateCheckAction")),
             "Program update badge and manual Help menu action missing") && ok;
    QAction *manualUpdateAction=window.findChild<QAction*>(
        QStringLiteral("programUpdateCheckAction"));
    ok=check(manualUpdateAction && !manualUpdateAction->icon().isNull(),
             "Manual update menu action must have a SESSION-orange icon") && ok;
    if(manualUpdateAction && !manualUpdateAction->icon().isNull()){
        const QImage icon=manualUpdateAction->icon().pixmap(24,24).toImage()
            .convertToFormat(QImage::Format_ARGB32);
        int orange=0;
        for(int y=0;y<icon.height();++y)
            for(int x=0;x<icon.width();++x){
                const QColor pixel=icon.pixelColor(x,y);
                if(pixel.alpha()>160 && pixel.red()>220 &&
                   pixel.green()>90 && pixel.green()<190 &&
                   pixel.blue()<100) ++orange;
            }
        ok=check(orange>24,
                 "Manual program update icon must use the orange SESSION outline style") && ok;
    }
    ok=check(manual.minimumWidth()>=850 &&
             manual.styleSheet().contains(
                qApp->property("ecuDarkTheme").toBool()
                    ?QStringLiteral("#090e13"):QStringLiteral("#ffffff")),
             "Help dialog must be larger and follow the selected theme") && ok;

    // Both actual information-dialog entry points share one Qt visual style.
    // Check both dark and light palettes without opening a modal window or
    // triggering an update or language restart.
    const bool priorInformationDialogTheme=qApp->property("ecuDarkTheme").toBool();
    for(bool darkInformationDialog : {true,false}){
        qApp->setProperty("ecuDarkTheme",darkInformationDialog);
        QMessageBox dialog(QMessageBox::Information,QStringLiteral("Test"),
                           QStringLiteral("Message"),QMessageBox::Ok,&window);
        SessionInformationMessage::configure(dialog);
        const QPixmap iconPixmap=dialog.iconPixmap();
        int orange=0;
        if(!iconPixmap.isNull()){
            const QImage pixels=iconPixmap.toImage().convertToFormat(QImage::Format_ARGB32);
            for(int y=0;y<pixels.height();++y)
                for(int x=0;x<pixels.width();++x){
                    const QColor pixel=pixels.pixelColor(x,y);
                    if(pixel.alpha()>160 && pixel.red()>220 &&
                       pixel.green()>90 && pixel.green()<190 &&
                       pixel.blue()<100) ++orange;
                }
        }
        const QColor interior=iconPixmap.isNull()
            ?QColor(255,255,255,255)
            :iconPixmap.toImage().pixelColor(10,16);
        const QColor letter=iconPixmap.isNull()
            ?QColor(0,0,0,0)
            :iconPixmap.toImage().pixelColor(16,19);
        ok=check(dialog.objectName()==QStringLiteral("sessionInformationMessageBox") &&
                 interior.alpha()<64 && letter.alpha()>160 &&
                 dialog.standardButtons()==QMessageBox::Ok &&
                 dialog.styleSheet().contains(darkInformationDialog
                     ?QStringLiteral("background:#090e13")
                     :QStringLiteral("background:#ffffff")) &&
                 dialog.styleSheet().contains(QStringLiteral("QMessageBox QPushButton{background:#ff")) &&
                 orange>24,
                 "Language restart and program update dialogs must display a visible orange information letter, button and themed title") && ok;
    }
    qApp->setProperty("ecuDarkTheme",priorInformationDialogTheme);

    // The actual Help-menu actions must use the native SESSION orange
    // outline icons in both themes, not blue/grey platform QStyle art.
    QAction *contentsAction=window.findChild<QAction*>(
        QStringLiteral("m_helpContentsAction"));
    QAction *aboutAction=window.findChild<QAction*>(
        QStringLiteral("m_helpAboutAction"));
    ok=check(contentsAction && aboutAction &&
             !contentsAction->icon().isNull() && !aboutAction->icon().isNull(),
             "Help and About actions must retain their actual menu icons") && ok;
    if(contentsAction && aboutAction &&
       !contentsAction->icon().isNull() && !aboutAction->icon().isNull()){
        const QImage helpMenu=contentsAction->icon().pixmap(24,24).toImage().convertToFormat(QImage::Format_ARGB32);
        const QImage aboutMenu=aboutAction->icon().pixmap(24,24).toImage().convertToFormat(QImage::Format_ARGB32);
        auto orangePixels=[](const QImage &icon){
            int orange=0;
            for(int y=0;y<icon.height();++y)
                for(int x=0;x<icon.width();++x){
                    const QColor pixel=icon.pixelColor(x,y);
                    if(pixel.alpha()>160 && pixel.red()>220 &&
                       pixel.green()>90 && pixel.green()<190 &&
                       pixel.blue()<100) ++orange;
                }
            return orange;
        };
        int changed=0;
        if(helpMenu.size()==aboutMenu.size()){
            for(int y=0;y<helpMenu.height();++y)
                for(int x=0;x<helpMenu.width();++x)
                    if(helpMenu.pixel(x,y)!=aboutMenu.pixel(x,y))++changed;
        }
        ok=check(orangePixels(helpMenu)>24 && orangePixels(aboutMenu)>24 &&
                 changed>5,
                 "Help / About menu icons must be distinct orange outline drawings") && ok;
    }

    // Both Options commands must have distinct SESSION-orange pictograms.
    // This checks their actual QAction icons without triggering or modifying
    // the existing parameter dialog and Always-on-top toggle.
    QAction *settingsMenuAction=window.findChild<QAction*>(
        QStringLiteral("m_editSettingsAction"));
    QAction *alwaysOnTopMenuAction=window.findChild<QAction*>(
        QStringLiteral("sessionAlwaysOnTopAction"));
    ok=check(settingsMenuAction && alwaysOnTopMenuAction &&
             !settingsMenuAction->icon().isNull() &&
             !alwaysOnTopMenuAction->icon().isNull() &&
             alwaysOnTopMenuAction->isCheckable(),
             "Options settings and Always-on-top must have orange icons with original toggle") && ok;
    if(settingsMenuAction && alwaysOnTopMenuAction &&
       !settingsMenuAction->icon().isNull() && !alwaysOnTopMenuAction->icon().isNull()){
        const QImage settingsIcon=settingsMenuAction->icon().pixmap(24,24).toImage()
            .convertToFormat(QImage::Format_ARGB32);
        const QImage pinIcon=alwaysOnTopMenuAction->icon().pixmap(24,24).toImage()
            .convertToFormat(QImage::Format_ARGB32);
        auto countAccent=[](const QImage &picture){
            int count=0;
            for(int y=0;y<picture.height();++y)
                for(int x=0;x<picture.width();++x){
                    const QColor pixel=picture.pixelColor(x,y);
                    if(pixel.alpha()>160 && pixel.red()>220 &&
                       pixel.green()>90 && pixel.green()<190 &&
                       pixel.blue()<100) ++count;
                }
            return count;
        };
        int different=0;
        if(settingsIcon.size()==pinIcon.size()){
            for(int y=0;y<settingsIcon.height();++y)
                for(int x=0;x<settingsIcon.width();++x)
                    if(settingsIcon.pixel(x,y)!=pinIcon.pixel(x,y))++different;
        }
        ok=check(countAccent(settingsIcon)>24 && countAccent(pinIcon)>24 &&
                 different>5,
                 "Options settings and pin icons must be distinct orange drawings") && ok;
    }

    // Firmware backup is the only new File submenu; no fake write action.
    auto *firmwareMenu=window.findChild<QMenu*>(QStringLiteral("mems2jFirmwareMenu"));
    auto *firmwareSave=window.findChild<QAction*>(QStringLiteral("mems2jFirmwareBackupAction"));
    auto *firmwareVerify=window.findChild<QAction*>(QStringLiteral("mems2jFirmwareVerifyAction"));
    auto *fileMenu=window.findChild<QMenu*>(QStringLiteral("m_fileMenu"));
    ok=check(fileMenu&&firmwareMenu&&firmwareSave&&firmwareVerify&&
        fileMenu->actions().contains(firmwareMenu->menuAction())&&
        firmwareMenu->actions().size()==2&&firmwareMenu->actions().contains(firmwareSave)&&
        firmwareMenu->actions().contains(firmwareVerify)&&
        !firmwareSave->text().isEmpty()&&!firmwareVerify->text().isEmpty(),
        "File firmware submenu provides explicit backup and verification")&&ok;
    // The same QAction handles Quit in every translated language.
    // Recolor its actual Qt icon instead of changing the close behavior.
    QAction *quitMenuAction=window.findChild<QAction*>(
        QStringLiteral("m_exitAction"));
    ok=check(quitMenuAction && !quitMenuAction->icon().isNull(),
             "File Quit action must retain its Qt icon in every language") && ok;
    if(quitMenuAction && !quitMenuAction->icon().isNull()){
        const QImage quitImage=quitMenuAction->icon().pixmap(24,24).toImage()
            .convertToFormat(QImage::Format_ARGB32);
        int orange=0,wrongColor=0;
        for(int y=0;y<quitImage.height();++y)
            for(int x=0;x<quitImage.width();++x){
                const QColor pixel=quitImage.pixelColor(x,y);
                if(pixel.alpha()<180)continue;
                if(pixel.red()>220 && pixel.green()>90 && pixel.green()<190 &&
                   pixel.blue()<100)++orange;
                else ++wrongColor;
            }
        ok=check(orange>24 && wrongColor==0,
                 "File Quit Qt icon must be orange with no black or blue pixels") && ok;
    }

    // Header regression: the old help-bubble icon covered the last
    // digits of the advertised version. Preserve the ordinary tooltip
    // but do not overlay its text or remove space for the version.
    QPushButton *updateBadge=window.findChild<QPushButton*>(
        QStringLiteral("uiProgramUpdateButton"));
    ok=check(updateBadge!=nullptr,
             "Missing visible-header program update button") && ok;
    if(updateBadge){
        updateBadge->setText(QStringLiteral("Nouvelle version 1.1.181"));
        updateBadge->setMinimumWidth(
            updateBadge->fontMetrics().horizontalAdvance(updateBadge->text())+30);
        updateBadge->show();
        QCoreApplication::processEvents();
        QLabel *bubble=updateBadge->findChild<QLabel*>(
            QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly);
        ok=check((!bubble || !bubble->isVisible()) &&
                 !updateBadge->toolTip().isEmpty() &&
                 updateBadge->width()>=
                    updateBadge->fontMetrics().horizontalAdvance(updateBadge->text())+30,
                 "Update button version obscured by tooltip bubble or clipped") && ok;
        updateBadge->hide();
    }
    // Same 14px transparent orange question mark, in both themes.
    const QPixmap lightHelp=TooltipBubbleManager::helpBubblePixmap(false);
    const QPixmap darkHelp=TooltipBubbleManager::helpBubblePixmap(true);
    const QImage helpPixels=lightHelp.toImage().convertToFormat(QImage::Format_ARGB32);
    int orange=0,transparent=0,other=0;
    for(int y=0;y<helpPixels.height();++y)
        for(int x=0;x<helpPixels.width();++x){
            const QColor pixel=helpPixels.pixelColor(x,y);
            if(pixel.alpha()<10){++transparent;continue;}
            if(pixel.alpha()<180)continue;
            if(pixel.red()>190 && pixel.green()>75 && pixel.green()<135 && pixel.blue()<25)++orange;
            else ++other;
        }
    ok=check(!lightHelp.isNull()&&!darkHelp.isNull() &&
             lightHelp.toImage()==darkHelp.toImage() &&
             qRound(lightHelp.width()/lightHelp.devicePixelRatio())==14 &&
             qRound(lightHelp.height()/lightHelp.devicePixelRatio())==14 &&
             orange>40&&transparent>40&&other==0,
             "All help icons use the same transparent 14px orange question mark")&&ok;

    // Dark and light have explicit independent foreground/background pairs.
    // Test the genuine stylesheet text used by both application startup and
    // rebuilt SESSION shell, without any theme-dependent hardcoded widget patch.
    const QString darkTip=STYLE_DARK.mid(STYLE_DARK.lastIndexOf(QStringLiteral("QToolTip {")));
    const QString lightTip=STYLE_LIGHT.mid(STYLE_LIGHT.lastIndexOf(QStringLiteral("QToolTip {")));
    ok=check(darkTip.contains(QStringLiteral("background-color: #000000;")) &&
             darkTip.contains(QStringLiteral("color: #ffffff;")) &&
             lightTip.contains(QStringLiteral("background-color: #ffffff;")) &&
             lightTip.contains(QStringLiteral("color: #000000;")) &&
             darkTip.contains(QStringLiteral("border: 1px solid #ff8a22;")) &&
             lightTip.contains(QStringLiteral("border: 1px solid #ff8a22;")) &&
             darkTip.contains(QStringLiteral("border-radius: 8px;")) &&
             lightTip.contains(QStringLiteral("border-radius: 8px;")) &&
             qApp->styleSheet().contains(QStringLiteral("QToolTip")),
             "Tooltips must have legible contrasting colors in both themes") && ok;

    // Actual hover presentation: two adjacent targets, both themes,
    // no duplicate line and the correct tooltip text.
    {
        QWidget probe(&window,Qt::Tool);
        auto *layout=new QVBoxLayout(&probe);
        auto *first=new QLabel(QStringLiteral("DTC 0"),&probe);
        auto *second=new QLabel(QStringLiteral("DTC 1"),&probe);
        first->setStyleSheet(QStringLiteral("QLabel{background:transparent;border:0;}"));
        first->setToolTip(QStringLiteral("DTC zero unique"));
        second->setToolTip(QStringLiteral("DTC one unique\nDTC one unique"));
        for(auto *label:{first,second}){
            label->setProperty("helpBubbleLeft",true);
            layout->addWidget(label);
        }
        const bool previousDark=qApp->property("ecuDarkTheme").toBool();
        const QString previousStyle=qApp->styleSheet();
        probe.resize(500,100);
        TooltipBubbleManager::install(&probe);
        probe.show();QCoreApplication::processEvents();
        for(bool dark:{false,true}){
            qApp->setProperty("ecuDarkTheme",dark);
            qApp->setStyleSheet(dark?STYLE_DARK:STYLE_LIGHT);
            QCoreApplication::processEvents();
            for(auto *label:{first,second}){
                auto *icon=label->findChild<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly);
                ok=check(icon&&!icon->isHidden(),"Help icon exists")&&ok;
                if(!icon)continue;
                ok=check(qAbs(icon->geometry().center().y()-label->rect().center().y())<=1,"Help icon vertical alignment")&&ok;
                const QPoint point=icon->geometry().center();
                QHelpEvent event(QEvent::ToolTip,point,label->mapToGlobal(point));
                QApplication::sendEvent(label,&event);
                const QString text=QToolTip::text();
                const QString expected=label==first?QStringLiteral("DTC zero unique"):QStringLiteral("DTC one unique");
                const QString other=label==first?QStringLiteral("DTC one unique"):QStringLiteral("DTC zero unique");
                ok=check(text.contains(label->text())&&text.count(expected)==1&&!text.contains(other)
                    &&text.contains(QStringLiteral("<table width=")),"Correct row help, wrapped and deduplicated")&&ok;
                ok=check(renderedTooltip(dark),"Actual Qt tooltip has orange border and contrasting background")&&ok;
            }
        }
        QToolTip::hideText();probe.hide();
        qApp->setProperty("ecuDarkTheme",previousDark);
        qApp->setStyleSheet(previousStyle);
        QCoreApplication::processEvents();
    }
    auto *fileEditor=window.findChild<QLineEdit*>(QStringLiteral("m_logFileNameBox"));
    auto *statusEditor=window.findChild<QWidget*>(QStringLiteral("statusFileEditor"));
    ok=check(fileEditor&&statusEditor&&statusEditor->isAncestorOf(fileEditor)&&
             window.findChildren<QLineEdit*>(QStringLiteral("m_logFileNameBox")).size()==1&&
             !window.findChild<QLabel*>(QStringLiteral("statusFile")),
             "Single editable recording filename is in the bottom status")&&ok;
    ok=check(window.findChild<QTimer*>(QStringLiteral("statusRefreshTimer"))!=nullptr,
             "Status refresh remains connected after moving the recording editor")&&ok;
    OptionsDialog *options=window.findChild<OptionsDialog*>();
    auto *faultAlarm=options?options->findChild<QCheckBox*>(QStringLiteral("faultAudibleAlarmCheckbox")):nullptr;
    ok=check(faultAlarm&&faultAlarm->text()==I18n::text(6110)&&
             faultAlarm->toolTip()==I18n::text(6111)&&!faultAlarm->toolTip().isEmpty(),
             "Audible ECU fault alarm control and translated help")&&ok;
    if(faultAlarm&&options){
        const bool saved=options->faultAlarmEnabled();
        options->show();
        QCoreApplication::processEvents();
        ok=check(faultAlarm->isVisibleTo(options)&&faultAlarm->isChecked()==saved,
                 "Audible alarm shows the stored preference")&&ok;
        faultAlarm->setChecked(!saved);
        ok=check(options->faultAlarmEnabled()==saved,"Alarm edit requires OK")&&ok;
        options->reject();
        options->show();
        QCoreApplication::processEvents();
        ok=check(faultAlarm->isChecked()==saved&&options->faultAlarmEnabled()==saved,
                 "Cancel restores audible alarm preference")&&ok;
        options->hide();
    }
    QCheckBox *autoHide=options?options->findChild<QCheckBox*>(
        QStringLiteral("taskbarAutoHideCheckbox")):nullptr;
    QLabel *explanation=options?options->findChild<QLabel*>(
        QStringLiteral("taskbarAutoHideExplanation")):nullptr;
    ok=check(autoHide && explanation,
             "Taskbar auto-hide control and explanation must exist") && ok;
    if(autoHide && explanation && options){
        // A child can be visible *relative to its own hidden parent* in Qt;
        // isVisibleTo(options)==false was the wrong assertion. Open the
        // dialog and check the actual user-facing explanation.
        const bool defaultDisabled=!autoHide->isChecked();
        const bool explainSystemWide=explanation->text().contains(
            QStringLiteral("tout Windows"));
        const bool explainRestore=explanation->text().contains(
            QStringLiteral("restaur"));
        options->show();
        QCoreApplication::processEvents();
        const bool readable=explanation->isVisibleTo(options);
        auto *portHelp=options->findChild<QLabel*>(QStringLiteral("optionsSerialDeviceHelpLabel"));
        auto *portIcon=portHelp?portHelp->findChild<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly):nullptr;
        ok=check(portIcon&&portIcon->isVisibleTo(options)&&portIcon->size()==QSize(18,18),
                 "Options COM help has the same small icon beside its label")&&ok;
        for(auto *combo:options->findChildren<QComboBox*>())
            if(combo->property("helpBubbleNoIcon").toBool()){
                auto *overlap=combo->findChild<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly);
                ok=check(!overlap||overlap->isHidden(),"Options combo arrow unobstructed")&&ok;
            }
        options->hide();
        ok=check(defaultDisabled,
                 "Taskbar auto-hide must be unchecked by default") && ok;
        ok=check(explainSystemWide && explainRestore,
                 "Taskbar explanation must describe Windows-wide change and recovery") && ok;
        ok=check(readable,
                 "Taskbar explanation must be shown when the Options dialog opens") && ok;
    }

    QFrame *sidebar=window.findChild<QFrame*>(
        QStringLiteral("darkSidebar"));
    QToolButton *toggle=window.findChild<QToolButton*>(
        QStringLiteral("darkSidebarToggle"));
    ok=check(sidebar && toggle,
             "Native sidebar and collapse control missing") && ok;
    // Verify BEFORE clicking any tab. SESSION 151 used to start with a
    // narrower menu and only expand on the first navigation event.
    const int expandedWidth=sidebar ? sidebar->width() : 0;
    ok=check(!sidebar || !sidebar->property("collapsed").toBool(),
             "Sidebar must start expanded, without any click") && ok;
    ok=check(tabs->currentIndex()==0 && navigation->currentRow()==0,
             "The initial visible page and selection must both be Overview") && ok;
    ok=check(expandedWidth==236 && navigation->width()==236,
             "Startup sidebar width must already match its canonical 236px width") && ok;
    // The historical failure was VERTICAL spacing, not sidebar width.
    // The first frame must have its final row height before any tab click.
    const int startupRowHeight=navigation->item(0)->sizeHint().height();
    ok=check(startupRowHeight>=25 && startupRowHeight<=35,
             "Startup rows are too compact before first page click") && ok;
    ok=check(navigation->selectedItems().size()==1 &&
             navigation->selectedItems().first()==navigation->item(0),
             "Overview must be visually selected at startup") && ok;
    // Simulate the reported maximized Windows view BEFORE any navigation.
    // On a full-height window, all menu entries must already use the
    // spacious layout seen after clicking a page (35px).
    window.resize(1920,1080);
    QCoreApplication::processEvents();
    const int fullHeightBeforeClick=navigation->item(0)->sizeHint().height();
    ok=check(fullHeightBeforeClick==35,
             "Full-height menu must have its final 35px rows before clicking") && ok;
    navigation->setCurrentRow(6);
    QCoreApplication::processEvents();
    ok=check(navigation->item(0)->sizeHint().height()==fullHeightBeforeClick,
             "First page click must not change menu row spacing") && ok;
    ok=check(tabs->currentIndex()==6 &&
             navigation->selectedItems().size()==1 &&
             navigation->selectedItems().first()==navigation->item(6),
             "IA MEMS must be the one highlighted tab after selecting it") && ok;
    // Restore the normal test geometry and initial tab for the general tour.
    window.resize(1280,768);
    tabs->setCurrentIndex(0);
    QCoreApplication::processEvents();

    // A switch must work from both the sidebar and the underlying tab widget.
    // No test clicks ECU connection, actuator, reset or session buttons.
    for (int i=0;i<16;i++){
        QWidget *page=actualPage(tabs->widget(i));
        ok=check(page!=nullptr,"Missing page widget") && ok;
        ok=check(!tabs->tabText(i).trimmed().isEmpty(),"Missing translated page title") && ok;
        navigation->setCurrentRow(i);
        QCoreApplication::processEvents();
        ok=check(tabs->currentIndex()==i,"Sidebar to page navigation mismatch") && ok;
        if(page)for(auto *icon:page->findChildren<QLabel*>(QStringLiteral("_ecuHelpBubble")))
            if(icon->isVisibleTo(page))
                ok=check(icon->size()==QSize(18,18)&&icon->pixmap()&&!icon->pixmap()->isNull(),
                         "Every page uses the common small help icon")&&ok;
        ok=check(navigation->currentRow()==tabs->currentIndex() &&
                 navigation->currentItem() &&
                 navigation->currentItem()->text()==tabs->tabText(i) &&
                 navigation->selectedItems().size()==1 &&
                 navigation->selectedItems().first()==navigation->item(i),
                 "Displayed page must be the ONLY visually highlighted sidebar row") && ok;
        ok=check(navigation->item(0)->sizeHint().height()==startupRowHeight,
                 "Page click must not change row spacing at the same window height") && ok;
        if(sidebar)
            ok=check(sidebar->width()==236 &&
                     navigation->width()==236,
                     "Every page must preserve the original 236px menu width") && ok;
    }
    for (int i=tabs->count()-1;i>=0;i--){
        tabs->setCurrentIndex(i);
        QCoreApplication::processEvents();
        ok=check(navigation->currentRow()==i &&
                 navigation->selectedItems().size()==1 &&
                 navigation->selectedItems().first()==navigation->item(i),
                 "Programmatic page change must also update the visual selection") && ok;
        if(sidebar)
            ok=check(sidebar->width()==expandedWidth,
                     "Page change must preserve sidebar width") && ok;
    }

    ok=check(window.findChild<QWidget*>(QStringLiteral("memsDatabaseBrowser"))!=nullptr,
             "Native MEMS database page missing") && ok;
    ok=check(window.findChild<QFrame*>(QStringLiteral("settingsMetrics"))!=nullptr,
             "Native Settings gauges missing") && ok;
    ok=check(window.findChild<QWidget*>(QStringLiteral("injectionRamTestButton"))!=nullptr,
             "Native ROSCO AANMP002 action missing") && ok;
    QWidget *injector=window.findChild<QWidget*>(QStringLiteral("m_injector_time"));
    ok=verifyApprovedVisualRules(window) && ok;
    ok=check(injector!=nullptr,"Native injection dwell source missing") && ok;
    if (injector)
        ok=check(injector->property("maximum").toDouble()==5.0,
                 "Normal-frame injection dwell must use the 0-5ms scale") && ok;

    if(toggle && sidebar){
        toggle->click();
        QCoreApplication::processEvents();
        ok=check(sidebar->width()==58 && sidebar->property("collapsed").toBool(),
                 "Collapse must produce the single canonical icon width") && ok;
        tabs->setCurrentIndex(6);
        QCoreApplication::processEvents();
        ok=check(sidebar->width()==58,
                 "Changing pages must not unexpectedly expand the sidebar") && ok;
        toggle->click();
        QCoreApplication::processEvents();
        ok=check(sidebar->width()==expandedWidth &&
                 !sidebar->property("collapsed").toBool(),
                 "Expand must restore the original sidebar width") && ok;
    }

    for (const QSize size : {QSize(1024,700),QSize(1024,768),QSize(1200,768),QSize(1280,800),QSize(1366,768),QSize(1920,1080)}){
        window.resize(size);
        QCoreApplication::processEvents();
        ok=check(tabs->count()==16 && navigation->count()==16,
                 "Page count changed on resize") && ok;
        ok=check(tabs->currentIndex()==navigation->currentRow() &&
                 navigation->selectedItems().size()==1 &&
                 navigation->selectedItems().first()==
                    navigation->item(tabs->currentIndex()),
                 "Navigation visual selection desynchronized on resize") && ok;
        const int scrollBefore=navigation->verticalScrollBar()->value();
        const int pageBefore=tabs->currentIndex();
        ok=check(uiShellNavigationReady(&window,true),
                 "Every official page must be reachable on the actual viewport") && ok;
        ok=check(navigation->verticalScrollBar()->value()==scrollBefore &&
                 tabs->currentIndex()==pageBefore,
                 "Navigation reachability check must preserve scroll and current page") && ok;
        if(sidebar)
            ok=check(sidebar->width()==expandedWidth &&
                     navigation->width()==expandedWidth,
                     "Resizing must not impose a competing sidebar width") && ok;
        // Verify real geometry with the Database tab visible after layout and
        // resize, rather than merely inspecting section resize modes.
        const int previousTab=tabs->currentIndex();
        if(connectionTabs && connectionTabs->count()==2){
            const int previousConnection=connectionTabs->currentIndex();
            navigation->setCurrentRow(tabs->count()-1);
            QCoreApplication::processEvents();
            for(int section=0;section<connectionTabs->count();++section){
                connectionTabs->setCurrentIndex(section);
                QCoreApplication::processEvents();
                auto *selector=connectionTabs->tabBar();
                auto *bench=connectionTabs->widget(section);
                ok=check(tabs->currentIndex()==tabs->count()-1 &&
                         navigation->currentRow()==tabs->count()-1 &&
                         connectionTabs->currentWidget()==bench &&
                         bench && bench->isVisibleTo(connectionTabs) &&
                         selector && selector->isVisibleTo(connectionTabs) &&
                         selector->rect().contains(selector->tabRect(section)),
                         "Both connection benches must remain selectable at each tested resolution") && ok;
            }
            connectionTabs->setCurrentIndex(previousConnection);
            tabs->setCurrentIndex(previousTab);
            QCoreApplication::processEvents();
        }
        if(size.width()>=1200){
            QWidget *actuatorPage=window.findChild<QWidget*>(QStringLiteral("actuators"));
            int actuatorIndex=-1;
            for(int i=0;i<tabs->count();++i)
                if(actualPage(tabs->widget(i))==actuatorPage){actuatorIndex=i;break;}
            ok=check(actuatorIndex>=0,"Actuator page missing from navigation") && ok;
            if(actuatorIndex>=0){
                tabs->setCurrentIndex(actuatorIndex);
                QCoreApplication::processEvents();
                QCoreApplication::processEvents();
                auto *gauge=actuatorPage->findChild<QWidget*>(QStringLiteral("actuatorGaugeTestCard"));
                auto *state=actuatorPage->findChild<QWidget*>(QStringLiteral("actuatorSystemState"));
                auto *move=actuatorPage->findChild<QWidget*>(QStringLiteral("m_moveIACButton"));
                auto *reason=actuatorPage->findChild<QLabel*>(QStringLiteral("gaugeTestReason"));
                if(gauge&&state&&move&&reason){
                    const QRect g(gauge->mapTo(actuatorPage,QPoint(0,0)),gauge->size());
                    const QRect st(state->mapTo(actuatorPage,QPoint(0,0)),state->size());
                    const QRect m(move->mapTo(actuatorPage,QPoint(0,0)),move->size());
                    const QRect msg(reason->mapTo(gauge,QPoint(0,0)),reason->size());
                    logSmoke(QStringLiteral("SESSION_218_ACTUATOR_LAYOUT %1px: stepperBottom=%2 gauge=%3..%4 state=%5..%6")
                        .arg(size.width()).arg(m.bottom()).arg(g.top()).arg(g.bottom()).arg(st.top()).arg(st.bottom()));
                    ok=check(move->isVisibleTo(&window)&&gauge->isVisibleTo(&window)&&
                             state->isVisibleTo(&window)&&reason->isVisibleTo(&window)&&
                             m.bottom()<g.top()&&g.bottom()<st.top()&&
                             actuatorPage->rect().contains(g)&&actuatorPage->rect().contains(st)&&
                             gauge->rect().contains(msg)&&state->height()>=96&&state->height()<=126,
                             "Actuator sections must be visible, ordered and non-overlapping") && ok;
                    auto *dial=gauge->findChild<QWidget*>(QStringLiteral("actuatorTemperatureDial"));
                    auto *btn=gauge->findChild<QPushButton*>(QStringLiteral("gaugeTestMinimum"));
                    auto *title=actuatorPage->findChild<QLabel*>(QStringLiteral("actuatorStepperTitle"));
                    auto *heater=actuatorPage->findChild<QLabel*>(QStringLiteral("m_O2Heater"));
                    ok=check(dial&&btn&&title&&dial->width()>=132&&dial->height()>=88&&
                             btn->height()==26&&state->width()>=gauge->width()-2&&
                             title->height()==22&&title->y()<30,
                             "Readable dial, compact buttons, full-width system card and top-aligned stepper title")&&ok;
                    ok=check(heater&&heater->wordWrap(),"Heater label permits wrapping instead of clipping")&&ok;
                    if(auto *scroll=qobject_cast<QScrollArea*>(tabs->widget(actuatorIndex)))
                        ok=check(scroll->verticalScrollBar()->maximum()==0,
                                 "Actuator page must not require vertical scrolling") && ok;
                }else ok=check(false,"Actuator section missing after resize") && ok;
            }
        }
        tabs->setCurrentIndex(11);
        QCoreApplication::processEvents();
        if(resultTable && resultTable->horizontalHeader()){
            const bool compactColumns=resultTable->columnWidth(1)==114 &&
                                      resultTable->columnWidth(2)==120;
            // The splitter can leave less than 234 px for the table at
            // small window widths. In that case horizontal scrolling is
            // expected: Result still gets every available pixel (min 40).
            const int expectedResult=qMax(40,resultTable->viewport()->width()-114-120);
            const bool resultGetsSpace=resultTable->columnWidth(0)==expectedResult;
            logSmoke(QStringLiteral("Database columns at %1px: viewport=%2 Result=%3 Generation=%4 Type=%5")
                .arg(size.width()).arg(resultTable->viewport()->width())
                .arg(resultTable->columnWidth(0)).arg(resultTable->columnWidth(1))
                .arg(resultTable->columnWidth(2)));
            ok=check(compactColumns && resultGetsSpace,
                     "Database displayed columns must keep Type 120 and expand Result") && ok;
        }
        tabs->setCurrentIndex(14);
        QCoreApplication::processEvents();
        if(otherPage && rc5Panel && immobiliserPanel && keysPanel){
            const int a=rc5Panel->width(),b=immobiliserPanel->width(),d=keysPanel->width();
            logSmoke(QStringLiteral("Other ECU 3 columns at %1px: %2 %3 %4")
                .arg(size.width()).arg(a).arg(b).arg(d));
            ok=check(qAbs(a-b)<=2 && qAbs(b-d)<=2 && a>=150 &&
                     rc5Panel->isVisibleTo(&window) &&
                     immobiliserPanel->isVisibleTo(&window) &&
                     keysPanel->isVisibleTo(&window),
                     "Three ECU columns must have equal widths and be visible") && ok;
            if(size.width()>=1366){
                QPushButton *rc5=otherPage->findChild<QPushButton*>(QStringLiteral("rc5ConnectButton"));
                QPushButton *five=otherPage->findChild<QPushButton*>(QStringLiteral("lucas5asConnectButton"));
                QPushButton *plip=otherPage->findChild<QPushButton*>(QStringLiteral("lucas5asPlipControlButton"));
                QPushButton *reset=otherPage->findChild<QPushButton*>(QStringLiteral("lucas5asPlipResetButton"));
                const int rc5Y=rc5?rc5->mapTo(otherPage,QPoint(0,0)).y():-1000;
                const int fiveY=five?five->mapTo(otherPage,QPoint(0,0)).y():-2000;
                const int plipY=plip?plip->mapTo(otherPage,QPoint(0,0)).y():-3000;
                const int resetY=reset?reset->mapTo(otherPage,QPoint(0,0)).y():-4000;
                logSmoke(QStringLiteral("Other ECU first controls at %1px: RC5=%2 5AS=%3 PLIP=%4 reset=%5")
                    .arg(size.width()).arg(rc5Y).arg(fiveY).arg(plipY).arg(resetY));
                // Visual review of installed 197 requested a further 4px downward
                // adjustment for PLIP, while RC5/5AS remain unchanged.
                ok=check(rc5 && five && plip && reset &&
                         qAbs(rc5Y-fiveY)<=1 &&
                         qAbs((plipY-fiveY)-4)<=1 && plipY==resetY,
                         "Top six ECU buttons must share exactly the same horizontal row") && ok;
            }
            QTableWidget *plipTable=otherPage->findChild<QTableWidget*>(QStringLiteral("lucas5asPlipTable"));
            QHeaderView *plipHeader=plipTable?plipTable->horizontalHeader():nullptr;
            const int firstHeaderNeeded=plipHeader
                ? plipHeader->fontMetrics().horizontalAdvance(I18n::text(16950))+6 : -1;
            ok=check(plipHeader &&
                     plipHeader->sectionResizeMode(0)==QHeaderView::ResizeToContents &&
                     plipHeader->sectionResizeMode(1)==QHeaderView::Stretch &&
                     plipHeader->sectionResizeMode(2)==QHeaderView::ResizeToContents &&
                     plipTable->columnWidth(0)>=firstHeaderNeeded,
                     "PLIP Emplacement heading must be fully visible; byte column uses remaining width") && ok;
        }
        tabs->setCurrentIndex(previousTab);
        QCoreApplication::processEvents();
    }

    // SESSION 157 let the dark-only rebuild override the saved "Clair"
    // choice at startup. Test a real two-way theme switch on the native
    // 16-page shell, with the existing geometry and selection intact.
    const bool initialDark=qApp->property("ecuDarkTheme").toBool();
    const int originalTab=tabs->currentIndex();
    const int originalWidth=navigation->width();
    const int originalRow=navigation->item(0)->sizeHint().height();
    for(const bool dark:{false,true,false}){
        qApp->setProperty("ecuDarkTheme",dark);
        qApp->setStyleSheet(dark?STYLE_DARK:STYLE_LIGHT);
        applyApplicationVisualStyle(&window);
        QCoreApplication::processEvents();
        if(rc5Panel && immobiliserPanel && keysPanel){
            const QString expected=dark?QStringLiteral("#10161c"):QStringLiteral("#ffffff");
            ok=check(rc5Panel->styleSheet().contains(expected) &&
                     immobiliserPanel->styleSheet().contains(expected) &&
                     keysPanel->styleSheet().contains(expected),
                     "Three ECU columns must match light/dark theme") && ok;
        }
        // The raw 7D/80 page must never show white data on a white surface.
        // Verify both sets of labels across light -> dark -> light switches.
        if(QWidget *raw=window.findChild<QWidget*>(QStringLiteral("raw"))){
            bool coloursOk=true;
            int dataLabels=0;
            for(const char *id:{"raw_1","raw_2"}){
                QWidget *block=raw->findChild<QWidget*>(QString::fromLatin1(id));
                if(!block){coloursOk=false;continue;}
                for(QLabel *label:block->findChildren<QLabel*>()){
                    const QString name=label->objectName();
                    const bool header=name.startsWith(QStringLiteral("header_")) ||
                                      name.startsWith(QStringLiteral("Aheader_"));
                    const QString expected=header
                        ?QStringLiteral("color:#ff9828;")
                        :(dark?QStringLiteral("color:#ffffff;")
                              :QStringLiteral("color:#202936;"));
                    if(!label->styleSheet().contains(expected)) coloursOk=false;
                    if(!header)++dataLabels;
                }
            }
            ok=check(coloursOk && dataLabels>=10,
                 "Raw 7D/80 text must remain readable in both themes") && ok;
        }
        // Inspect every page's actual visible help labels after the theme switch.
        int helpTargets=0;
        for(auto *icon:window.findChildren<QLabel*>(QStringLiteral("_ecuHelpBubble"))){
            if(icon->isHidden())continue;
            ++helpTargets;
            ok=check(icon->size()==QSize(18,18)&&icon->pixmap()&&!icon->pixmap()->isNull(),
                     "Theme switch preserves every small help target")&&ok;
        }
        ok=check(helpTargets>=7,"Permanent help targets must remain present")&&ok;
        const QString global=qApp->styleSheet();
        ok=check(dark
                ?global.contains(QStringLiteral("#1e2128"))
                :global.contains(QStringLiteral("#darkSidebar")) &&
                 global.contains(QStringLiteral("background:#f5f7fa")),
             "Global theme must actually change between white/light and dark") && ok;
        QFrame *sidebarShell=window.findChild<QFrame*>(
            QStringLiteral("darkSidebar"));
        ok=check(sidebarShell &&
                 (dark?sidebarShell->styleSheet().contains(
                            QStringLiteral("#070c11"))
                       :sidebarShell->styleSheet().contains(
                            QStringLiteral("#f5f7fa"))),
                 "Native sidebar must follow the light/dark theme") && ok;
        // Do not accept a mere setting/stylesheet string change: render
        // an actual sidebar pixel. This catches the SESSION 157 failure
        // where "Clair" was stored but the UI remained black.
        if(sidebarShell && sidebarShell->height()>150){
            const QImage drawn=sidebarShell->grab().toImage();
            const QPoint point(qMax(5,drawn.width()-15),
                               qBound(80,drawn.height()/2,drawn.height()-80));
            const QColor color=drawn.pixelColor(point);
            const bool actualLight=color.red()>150 &&
                                  color.green()>150 && color.blue()>150;
            const bool actualDark=color.red()<110 &&
                                 color.green()<110 && color.blue()<110;
            if(!(dark?actualDark:actualLight))
                logSmoke(QStringLiteral("Sidebar pixel mismatch: dark=%1 rgb=(%2,%3,%4) alpha=%5 at %6,%7 size=%8x%9")
                    .arg(dark).arg(color.red()).arg(color.green()).arg(color.blue())
                    .arg(color.alpha()).arg(point.x()).arg(point.y())
                    .arg(drawn.width()).arg(drawn.height()));
            ok=check(dark?actualDark:actualLight,
                     "Rendered menu surface must be light or dark, not merely a saved theme preference") && ok;
        }
        ok=check(tabs->count()==16 && navigation->count()==16 &&
                 navigation->width()==originalWidth &&
                 navigation->item(0)->sizeHint().height()==originalRow &&
                 tabs->currentIndex()==originalTab &&
                 navigation->currentRow()==originalTab &&
                 navigation->selectedItems().size()==1 &&
                 navigation->selectedItems().first()==
                     navigation->item(originalTab),
                 "Theme changes must not disturb 16 pages, sidebar geometry or selection") && ok;

        // Capture the real installed widgets, rather than treating geometry checks
        // as human visual approval. Restore the original size and selected page.
        const QSize priorSize=window.size();
        QDir().mkpath(QStringLiteral("session221-visual"));
        for(const QSize captureSize:{QSize(1200,768),QSize(1366,768),QSize(1920,1080)}){
            window.resize(captureSize);
            for(int page:{0,2,3}){
                tabs->setCurrentIndex(page);QCoreApplication::processEvents();QCoreApplication::processEvents();
                const QString name=QStringLiteral("session221-visual/%1-%2-%3.png")
                    .arg(dark?QStringLiteral("dark"):QStringLiteral("light"))
                    .arg(captureSize.width()).arg(page);
                ok=check(window.grab().save(name,"PNG"),"Save installed UI visual evidence")&&ok;
            }
        }
        window.resize(priorSize);tabs->setCurrentIndex(originalTab);QCoreApplication::processEvents();
        // Test each actual page after its native layout is visible.
        for(int page=0;page<tabs->count();++page){
            tabs->setCurrentIndex(page);
            QCoreApplication::processEvents();
            ok=check(verifyScrollbars(tabs->widget(page),dark),"Every visible page scrollbar must use the common 9px style")&&ok;
        }
        tabs->setCurrentIndex(10);
        QCoreApplication::processEvents();
        if(QLabel *label=window.findChild<QLabel*>(QStringLiteral("label_0x0F"))){
            auto *icon=label->findChild<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly);
            if(icon && icon->isVisible()){
                const QPoint p=icon->geometry().center();
                QHelpEvent e(QEvent::ToolTip,p,label->mapToGlobal(p));
                QApplication::sendEvent(label,&e);
                ok=check(renderedTooltip(dark),"Real All data tooltip uses the shared border")&&ok;
            }else ok=check(false,"Real All data help icon not visible")&&ok;
        }
        QToolTip::hideText();
        tabs->setCurrentIndex(8);
        QCoreApplication::processEvents();
        if(SummaryTab *summary=window.findChild<SummaryTab*>()){
            bool checked=false;
            for(QTableWidget *table:summary->findChildren<QTableWidget*>()){
                for(int row=0;row<table->rowCount();++row){
                    auto *item=table->item(row,1);
                    if(!item||item->toolTip().isEmpty()||table->isRowHidden(row))continue;
                    const QRect r=table->visualItemRect(item);
                    if(!r.intersects(table->viewport()->rect()))continue;
                    const QPoint p=r.center();
                    QHelpEvent e(QEvent::ToolTip,p,table->viewport()->mapToGlobal(p));
                    QApplication::sendEvent(table->viewport(),&e);
                    checked=renderedTooltip(dark);break;
                }
                if(checked)break;
            }
            ok=check(checked,"Real All measurements tooltip uses the shared border")&&ok;
        }
        QToolTip::hideText();
        tabs->setCurrentIndex(originalTab);
        QCoreApplication::processEvents();
        manual.show();
        QCoreApplication::processEvents();
        ok=check(verifyScrollbars(&manual,dark),"Help scrollbars must use the common 9px style")&&ok;
        if(chapters){
            ok=check(chapters->font().pointSizeF()>=10.9 && chapters->wordWrap() &&
                     chapters->textElideMode()==Qt::ElideNone && chapters->width()>=300,
                     "Help chapter navigation must be readable and wrapped")&&ok;
        }
        ok=check(manual.styleSheet().contains(dark
                        ?QStringLiteral("#090e13")
                        :QStringLiteral("#ffffff")) &&
                 manual.findChild<QListWidget*>(
                     QStringLiteral("memsHelpNavigation"))->count()>=24,
                 "Help window, chapters and title-bar theme must remain coherent") && ok;
        manual.hide();
    }
    qApp->setProperty("ecuDarkTheme",initialDark);
    qApp->setStyleSheet(initialDark?STYLE_DARK:STYLE_LIGHT);
    applyApplicationVisualStyle(&window);
    QCoreApplication::processEvents();

    // Also test the Options dialog itself, without accepting or writing
    // any preference. A visual preview cannot change the stored setting.
    if(options){
        QComboBox *theme=options->findChild<QComboBox*>(
            QStringLiteral("themeSelection"));
        ok=check(theme && theme->findData(QStringLiteral("light"))>=0 &&
                 theme->findData(QStringLiteral("dark"))>=0,
                 "Options must expose both real light and dark selections") && ok;
        if(theme){
            const int originalIndex=theme->currentIndex();
            for(const bool dark:{true,false}){
                theme->setCurrentIndex(theme->findData(
                    dark?QStringLiteral("dark"):QStringLiteral("light")));
                QCoreApplication::processEvents();
                ok=check(options->styleSheet().contains(dark
                        ?QStringLiteral("#090e13")
                        :QStringLiteral("#ffffff")),
                        "Options dialog must preview white/light and dark reliably") && ok;
            }
            theme->setCurrentIndex(originalIndex);
        }
    }

    // Native six-language visual regression: all 16 page titles follow the
    // selected SESSION language, not the Windows system locale.
    const int officialTitleKeys[16] = {
        1001,7900,2001,4001,3001,7013,7940,7018,7017,7012,
        5001,7152,6002,16200,16800,0
    };
    for (const QString &language : {
             QStringLiteral("en"),QStringLiteral("es"),
             QStringLiteral("it"),QStringLiteral("pt"),
             QStringLiteral("de"),QStringLiteral("fr")}) {
        if (!I18n::load(language)) {
            ok=check(false,"Six-language translation catalog unavailable") && ok;
            continue;
        }
        ok=check(!I18n::text(297416301).isEmpty()&&!I18n::text(297416301).startsWith(QLatin1Char('[')),
                 "2J calculated injection overview title must be translated") && ok;
        // P09: all existing bit descriptions resolve without changing their
        // canonical text; a real page and report use the same selected language.
        {
            bool translated=true;
            for(const auto &bit:Mems2JProtocol::faultBitLabels()){
                const QString original=QString::fromUtf8(bit.text);
                const QString label=Mems2JFaultPresentation::label(original);
                translated=translated&&!label.isEmpty()&&!label.startsWith(QLatin1Char('['))&&
                    label.contains(QStringLiteral(" : "))&&
                    (language==QStringLiteral("fr")?label==original:label!=original);
            }
            // A clear receipt must use the exact named indications and selected
            // language, with unavailable readback explicitly different from zero.
            const QString source=QString::fromUtf8("Température liquide : tension haute");
            QVariantMap clearReport{{QStringLiteral("before_available"),true},
                {QStringLiteral("before_complete"),true},{QStringLiteral("after_available"),true},
                {QStringLiteral("after_complete"),true},{QStringLiteral("cleared"),QStringList{source}}};
            const auto clearText=Mems2JFaultPresentation::clearComparisonText(clearReport);
            QVariantMap unchanged=clearReport;
            unchanged.remove(QStringLiteral("cleared"));
            unchanged.insert(QStringLiteral("remaining"),QStringList{source});
            const auto unchangedText=Mems2JFaultPresentation::clearComparisonText(unchanged);
            ok=check(!Mems2JFaultPresentation::clearComparisonTitle().isEmpty()&&
                unchangedText.summary!=clearText.summary&&unchangedText.details.contains(Mems2JFaultPresentation::label(source))&&
                (language!=QStringLiteral("fr")||unchangedText.summary.contains(QStringLiteral("Aucun historique disparu lors de la relecture"))),
                "2J acknowledged clear with no disappeared history is explicitly distinguished")&&ok;
            clearReport.insert(QStringLiteral("after_available"),false);
            clearReport.insert(QStringLiteral("after_complete"),false);
            clearReport.remove(QStringLiteral("cleared"));
            const auto unavailableText=Mems2JFaultPresentation::clearComparisonText(clearReport);
            ok=check(clearText.details.contains(Mems2JFaultPresentation::label(source))&&
                clearText.summary!=unavailableText.summary&&unavailableText.details.isEmpty(),
                "2J clear comparison displays translated named receipt, unavailable distinct")&&ok;
            // All 43 help headings and bodies are fixed within one language,
            // independently of the DTC packet or state flags.
            QStringList helpNames;
            const auto catalogue=Mems2JProtocol::faultComponents(QByteArray());
            for(auto it=catalogue.cbegin();it!=catalogue.cend();++it)
                helpNames<<QStringLiteral("errors2JComponentLabel_")+it.key();
            for(int i=0;i<9;++i)helpNames<<QStringLiteral("errors2JGroupLabel%1").arg(i);
            for(int i:{1,2,5,6,7,9})helpNames<<QStringLiteral("errorsDetail%1").arg(i);
            QMap<QString,QStringList> offlineHelp;
            QVariantMap emptyValues;
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},false,false,&emptyValues,true);
            bool staticHelpOk=helpNames.size()==43;
            // A tooltip string alone is not sufficient: verify the actual
            // icon on every row in both independently adopted scroll areas.
            bool errorIconsOk=true;
            const auto iconOk=[](QLabel *label){
                if(!label||label->toolTip().trimmed().isEmpty())return false;
                const auto icons=label->findChildren<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly);
                if(icons.size()!=1)return false;
                auto *icon=icons.constFirst();
                const auto margins=label->contentsMargins();
                return !icon->isHidden()&&icon->size()==QSize(18,18)&&
                    margins.left()>=30&&icon->x()>=0&&icon->geometry().right()<margins.left()&&
                    label->property("helpBubbleLeft").toBool();
            };
            auto *supplementScroll=window.findChild<QScrollArea*>(QStringLiteral("errors2JSupplementScroll"));
            int supplementIcons=0;
            if(supplementScroll&&supplementScroll->widget()){
                for(auto *label:supplementScroll->widget()->findChildren<QLabel*>()){
                    if(!label->objectName().startsWith(QStringLiteral("errors2JSupplementLabel_")))continue;
                    ++supplementIcons;errorIconsOk=iconOk(label)&&errorIconsOk;
                }
            }
            errorIconsOk=errorIconsOk&&supplementIcons==24;
            for(int i=0;i<9;++i)
                errorIconsOk=iconOk(window.findChild<QLabel*>(QStringLiteral("errors2JGroupLabel%1").arg(i)))&&errorIconsOk;
            ok=check(errorIconsOk,"2J all 24 supplementary rows and 9 DTC groups have one actual left help icon")&&ok;
            for(const auto &name:helpNames){
                auto *item=window.findChild<QLabel*>(name);
                if(!item){staticHelpOk=false;continue;}
                const QString heading=item->property("session2JErrorHelpTitle").toString();
                const QString body=item->toolTip();
                staticHelpOk=staticHelpOk&&!heading.isEmpty()&&!body.trimmed().isEmpty()&&body!=heading;
                offlineHelp.insert(name,QStringList{heading,body});
            }
            for(const auto &bit:Mems2JProtocol::faultBitLabels()){
                const QString name=QStringLiteral("errors2JComponentLabel_")+Mems2JProtocol::faultComponentId(bit);
                const QString mask=QStringLiteral("61/19 [%1] / 0x%2").arg(bit.index).arg(unsigned(bit.mask),2,16,QLatin1Char('0'));
                staticHelpOk=staticHelpOk&&offlineHelp.value(name).value(1).contains(mask);
            }
            auto unchangedHelp=[&](){
                for(const auto &name:helpNames){
                    auto *item=window.findChild<QLabel*>(name);
                    if(!item||offlineHelp.value(name)!=QStringList{item->property("session2JErrorHelpTitle").toString(),item->toolTip()})
                        return false;
                }
                return true;
            };
            QByteArray packet(28,char(0));packet[0]=char(0x61);packet[1]=char(0x19);packet[4]=char(4);
            QVariantMap values;Mems2JProtocol::noteFaultReadSuccess(&values,packet,true);
            const auto canonical=Mems2JProtocol::decodeFaults(packet);
            const QString expected=I18n::text(297419704)+QStringLiteral(" : ")+I18n::text(297419729);
            DiagnosticPanel probe;
            probe.update2JData(values,canonical,QStringLiteral("MEMS 2J"));
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),canonical,true,true,&values);
            const auto *label=window.findChild<QLabel*>(QStringLiteral("errors2JComponentLabel_analog_4_4"));
            const auto *list=window.findChild<QPlainTextEdit*>(QStringLiteral("errorsStructuredFaultList"));
            ok=check(translated&&canonical==QStringList{QStringLiteral("Température liquide : tension basse")}&&
                     label&&label->text().contains(expected)&&label->toolTip().contains(expected)&&
                     label->toolTip().contains(QStringLiteral("[4] / 0x04"))&&
                     list&&list->isHidden()&&probe.structuredDiagnosticReport().contains(expected),
                     "2J six-language DTC components, raw masks, and report; duplicate list hidden")&&ok;
            staticHelpOk=staticHelpOk&&unchangedHelp();
            auto *group=window.findChild<QLabel*>(QStringLiteral("errors2JGroupLabel0"));
            auto *componentLamp=window.findChild<QLedIndicator*>(QStringLiteral("errors2JComponentLed_analog_4_4"));
            const QString groupTitle=Mems2JErrorHelp::groupTitle(0)+QStringLiteral(" : ");
            const auto groupTextIs=[&](const QStringList &names,bool complete,bool mapped,bool unknown){
                return group&&group->text()==groupTitle+Mems2JErrorHelp::groupStatus(names,complete,mapped,unknown);
            };
            staticHelpOk=staticHelpOk&&groupTextIs(QStringList{expected},true,true,false)&&componentLamp&&componentLamp->isChecked()&&
                !group->text().contains(QStringLiteral("00 00 04 00"));
            Mems2JProtocol::noteFaultReadSuccess(&values,packet.left(5),false);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,false,&values);
            staticHelpOk=staticHelpOk&&unchangedHelp()&&groupTextIs(QStringList{expected},false,true,false)&&componentLamp&&componentLamp->isChecked()&&
                list&&list->isHidden();
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},false,false,&values);
            staticHelpOk=staticHelpOk&&unchangedHelp()&&groupTextIs({},false,false,false)&&componentLamp&&!componentLamp->isChecked()&&
                componentLamp->property("session261Unavailable").toBool();
            QByteArray healthy(28,char(0));healthy[0]=char(0x61);healthy[1]=char(0x19);
            Mems2JProtocol::noteFaultReadSuccess(&values,healthy,true);
            Mems2JProtocol::decodeMeasurement(0x0f,QByteArray::fromHex("610f22"),&values);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&values);
            staticHelpOk=staticHelpOk&&unchangedHelp()&&groupTextIs({},true,true,false)&&componentLamp&&!componentLamp->isChecked()&&
                !componentLamp->property("session261Unavailable").toBool()&&group&&!group->text().contains(expected);
            // Exact screenshot pattern: DTC 0 = 00 00 02 05.
            // Verify that the three named defects, not merely their count, appear.
            QByteArray three=healthy;three[4]=char(0x02);three[5]=char(0x05);
            Mems2JProtocol::noteFaultReadSuccess(&values,three,true);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&values);
            const QStringList threeNames{
                Mems2JFaultPresentation::label(QStringLiteral("Pression atmosphérique : tension basse")),
                Mems2JFaultPresentation::label(QStringLiteral("MAP : tension basse")),
                Mems2JFaultPresentation::label(QStringLiteral("Papillon : tension basse"))};
            staticHelpOk=staticHelpOk&&unchangedHelp()&&
                groupTextIs(Mems2JFaultPresentation::labels(Mems2JProtocol::decodeFaults(three)),true,true,false)&&list&&list->isHidden();
            for(const auto &name:threeNames)
                staticHelpOk=staticHelpOk&&group&&group->text().contains(name);
            staticHelpOk=staticHelpOk&&group&&!group->text().contains(QStringLiteral("00 00 02 05"));
            QByteArray unknown=healthy;unknown[2]=char(0x80);
            Mems2JProtocol::noteFaultReadSuccess(&values,unknown,true);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&values);
            staticHelpOk=staticHelpOk&&unchangedHelp()&&groupTextIs({},true,true,true)&&
                window.findChild<QLabel*>(QStringLiteral("errors2JUnassigned"))->text()==Mems2JErrorHelp::groupStatus({},true,false,true)&&
                !Mems2JProtocol::unassignedFaultBits(unknown).isEmpty();
            QByteArray optional=healthy;optional.append(char(0x10));
            Mems2JProtocol::noteFaultReadSuccess(&values,optional,true);
            updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&values);
            auto *lastGroup=window.findChild<QLabel*>(QStringLiteral("errors2JGroupLabel8"));
            auto *lastLed=window.findChild<QLedIndicator*>(QStringLiteral("errors2JGroupLed8"));
            staticHelpOk=staticHelpOk&&unchangedHelp()&&lastGroup&&lastLed&&lastLed->isChecked()&&
                lastGroup->text()==Mems2JErrorHelp::groupTitle(8)+QStringLiteral(" : ")+Mems2JErrorHelp::groupStatus(QStringList{Mems2JFaultPresentation::label(QStringLiteral("Correction carburant : historique"))},true,true,false)&&list&&list->isHidden();
            updateErrorDetails(&window,false,nullptr);
            for(int i:{1,2,5,6,7,9}){
                const auto *item=window.findChild<QLabel*>(QStringLiteral("errorsDetail%1").arg(i));
                staticHelpOk=staticHelpOk&&item&&!item->property("session2JErrorHelpTitle").isValid();
            }
            ok=check(staticHelpOk,"2J 43 permanent error helps, all 81 masks, unchanged on live/partial/missing/clear receipts, legacy restoration")&&ok;
        }
        // P09: common field labels share the existing catalogue; test the
        // measurement widget through its public API, not private renderers.
        {
            bool labelsOk=true;int named=0;
            const auto fields=MemsStructuredDisplay::fields(false);
            for(int i=0;i<fields.count;++i){
                const auto &f=fields.rows[i];if(!f.rawLabel)continue;
                ++named;
                const auto translated=I18n::mems2JFieldLabel(QString::fromLatin1(f.key),f.label,f.rawLabel);
                labelsOk=labelsOk&&!translated.isEmpty()&&!translated.startsWith(QLatin1Char('['))&&
                    (language==QStringLiteral("fr")?translated==QString::fromUtf8(f.rawLabel):true);
            }
            SummaryTab probe;
            probe.update2JData(QVariantMap{},QStringLiteral("MEMS 2J"),false,true);
            bool injection=false;
            for(auto *table:probe.findChildren<QTableWidget*>())
                for(int row=0;row<table->rowCount();++row)
                    if(!table->isRowHidden(row)&&table->item(row,0)&&table->item(row,0)->text()==I18n::text(297419607))injection=true;
            ok=check(labelsOk&&named==10&&injection&&
                I18n::mems2JFieldLabel(QStringLiteral("injection_adaptation_us"))==
                I18n::mems2JAdditionalLabel(QStringLiteral("injection_adaptation_us"),QStringLiteral("Adaptation injection 1")),
                "2J common field labels and offline measurement table share existing translations")&&ok;
        }
        // P09: exercise live and replay labels through the actual Analysis
        // widget, not merely the existence of the translation files.
        {
            AnalysisTab probe;
            probe.setDiagnosticLiveAvailable(true);probe.selectDiagnosticLive(false);
            const auto at=QDateTime::currentMSecsSinceEpoch();
            const QString rpm=QStringLiteral("rpm");
            QVariantMap sample{{rpm,1000},{QStringLiteral("_received_at"),QVariantMap{{rpm,at}}},
                {QStringLiteral("_measurement_available"),QVariantMap{{rpm,true}}}};
            probe.appendStructuredDiagnosticData(sample,QStringLiteral("MEMS 2J"));
            auto checkLabel=[&](const QString &raw,const QString &label){
                for(auto *cb:probe.findChildren<QCheckBox*>())
                    if(cb->toolTip().endsWith(QStringLiteral("[")+raw+QStringLiteral("]"))&&cb->text()==label)return true;
                return false;
            };
            const QString expected=I18n::mems2JAdditionalLabel(QStringLiteral("coolant_acquired_c"),QStringLiteral("Température liquide acquise"))+QStringLiteral(" (°C)");
            const QString injection=I18n::text(297419607)+QStringLiteral(" (ms)");
            ok=check(checkLabel(QStringLiteral("coolant_acquired_c"),expected)&&
                     checkLabel(QStringLiteral("injection_calculated1_ms"),injection),
                     "2J live Analysis resolves complementary and calculated-injection labels")&&ok;
            QTemporaryFile replay(QDir::tempPath()+QStringLiteral("/session-2j-i18n-XXXXXX.csv"));
            if(replay.open()){
                replay.write("# STRUCTURED_SCHEMA=1\n# FAMILY=MEMS2J\n#time,rpm,coolant_acquired_c,injection_calculated1_ms,rpm_received_at\n2026-12-05T10:00:00.000Z,1000,80,5,1796464800000\n");
                replay.close();probe.loadFile(replay.fileName());
                ok=check(checkLabel(QStringLiteral("coolant_acquired_c"),expected)&&
                         checkLabel(QStringLiteral("injection_calculated1_ms"),injection)&&
                         checkLabel(QStringLiteral("rpm_received_at"),I18n::text(297419623).arg(I18n::text(29120))),
                         "2J replay Analysis resolves the same labels and received timestamp")&&ok;
            }else ok=check(false,"2J Analysis translation fixture unavailable")&&ok;
        }
        QEvent languageChange(QEvent::LanguageChange);
        QCoreApplication::sendEvent(&window,&languageChange);
        QCoreApplication::processEvents();
        ok=check(tabs->count()==16 && navigation->count()==16,
                 "Language changed the official 16-page count") && ok;
        for (int i=0;i<16;i++) {
            ok=check(navigation->item(i)->text()==tabs->tabText(i),
                     "Sidebar and page titles disagree in selected language") && ok;
            ok=check(tabs->tabText(i)==(i==9?DiagnosticPanel::workshopTitle():i==15?WorkshopTestPage::connectionTitle():I18n::text(officialTitleKeys[i])),
                     "Page title does not match selected SESSION language") && ok;
        }
        ok=check(connectionTabs && connectionTabs->count()==2 &&
                 connectionTabs->tabText(0)==QStringLiteral("MEMS 1.9") &&
                 connectionTabs->tabText(1)==QStringLiteral("MEMS 2J") &&
                 !connectionTabs->tabBar()->isHidden(),
                 "Language change must preserve both native connection selectors") && ok;
        auto *translatedWorkshop=window.findChild<QTabWidget*>(QStringLiteral("workshopSections"));
        ok=check(translatedWorkshop && translatedWorkshop->count()==2 &&
                 translatedWorkshop->tabText(0)==WorkshopTestPage::repairTitle() &&
                 translatedWorkshop->tabText(1)==WorkshopTestPage::technicalTitle(),
                 "Both workshop section titles must follow selected language") && ok;
        QWidget *adjust = window.findChild<QWidget*>(QStringLiteral("settingsAdjust"));
        QPushButton *save = adjust ? adjust->findChild<QPushButton*>(
            QStringLiteral("m_saveAdjustmentsButton")) : nullptr;
        ok=check(save && save->isVisibleTo(adjust) && !save->isEnabled() &&
                 save->text()==I18n::text(7080) && !save->text().startsWith(QLatin1Char('[')) &&
                 !I18n::text(7081).startsWith(QLatin1Char('[')),
                 "ECU settings save button must be translated and disabled offline") && ok;
        const char *const headings[3]={
            "otherEcusAirbagTitle","otherEcusImmobiliserTitle","otherEcusKeysTitle"
        };
        for(int i=0;i<3;++i){
            QLabel *heading=window.findChild<QLabel*>(QString::fromLatin1(headings[i]));
            ok=check(heading && heading->text()==I18n::text(16801+i),
                     "Other ECU column title is not translated") && ok;
        }
        const char *const actionNames[]={
            "rc5ConnectButton","rc5DisconnectButton",
            "rc5ReadFaultsButton","rc5ClearFaultsButton"
        };
        for(int i=0;i<4;++i){
            QPushButton *button=window.findChild<QPushButton*>(
                QString::fromLatin1(actionNames[i]));
            ok=check(button && button->text()==I18n::text(16805+i),
                     "RC5 button must follow the six selected languages") && ok;
        }
        auto *rc5Identify=window.findChild<QPushButton*>(QStringLiteral("rc5IdentificationButton"));
        ok=check(rc5Identify && rc5Identify->text()==I18n::text(297763001)
                 && rc5Identify->toolTip()==I18n::text(297763021),
                 "RC5 identification action and help must follow the selected language") && ok;
        auto *rc5Save=window.findChild<QPushButton*>(QStringLiteral("rc5SaveLogButton"));
        ok=check(rc5Save && rc5Save->text()==I18n::text(16935),
                 "RC5 log action must follow the selected language") && ok;
        const char *const cableIds[]={
            "rc5CableInfoButton","immobiliserCableInfoButton",
            "keysCableInfoButton"
        };
        QPushButton *fiveConnect=window.findChild<QPushButton*>(
            QStringLiteral("lucas5asConnectButton"));
        QPushButton *fiveDisconnect=window.findChild<QPushButton*>(
            QStringLiteral("lucas5asDisconnectButton"));
        QPushButton *fiveRead=window.findChild<QPushButton*>(
            QStringLiteral("lucas5asReadStatusButton"));
        ok=check(fiveConnect && fiveConnect->text()==I18n::text(16805) &&
                 fiveDisconnect && fiveDisconnect->text()==I18n::text(16806) &&
                 fiveRead && fiveRead->text()==I18n::text(16906),
                 "Lucas 5AS diagnostic buttons must follow six languages") && ok;
        const char *const extraIds[]={
            "lucas5asLiveStatusButton","lucas5asTestHornButton",
            "lucas5asTestLedButton","lucas5asTestHazardsButton",
            "lucas5asSaveLogButton"
        };
        const int extraKeys[]={16940,16924,16925,16926,16935};
        for(int i=0;i<5;++i){
            QPushButton *button=window.findChild<QPushButton*>(
                QString::fromLatin1(extraIds[i]));
            ok=check(button && button->text()==I18n::text(extraKeys[i]),
                     "Lucas 5AS extra actions must follow six languages") && ok;
        }
        QPushButton *plipControl=window.findChild<QPushButton*>(
            QStringLiteral("lucas5asPlipControlButton"));
        QPushButton *plipReset=window.findChild<QPushButton*>(
            QStringLiteral("lucas5asPlipResetButton"));
        QTableWidget *plipTable=window.findChild<QTableWidget*>(
            QStringLiteral("lucas5asPlipTable"));
        QLabel *plipWarning=window.findChild<QLabel*>(
            QStringLiteral("lucas5asPlipWarning"));
        QPushButton *learnStart=window.findChild<QPushButton*>(
            QStringLiteral("lucas5asPlipLearnStartButton"));
        QPushButton *learnStop=window.findChild<QPushButton*>(
            QStringLiteral("lucas5asPlipLearnStopButton"));
        ok=check(learnStart && learnStart->text()==I18n::text(16960) &&
                 learnStop && learnStop->text()==I18n::text(16961) &&
                 plipControl && plipControl->text()==I18n::text(16943) &&
                 plipReset && plipReset->text()==I18n::text(16945) &&
                 plipWarning && plipWarning->text()==I18n::text(16954) &&
                 plipTable && plipTable->horizontalHeaderItem(0) &&
                 plipTable->horizontalHeaderItem(0)->text()==I18n::text(16950) &&
                 plipTable->horizontalHeaderItem(1) &&
                 plipTable->horizontalHeaderItem(1)->text()==I18n::text(16951) &&
                 plipTable->horizontalHeaderItem(2) &&
                 plipTable->horizontalHeaderItem(2)->text()==I18n::text(16952),
                 "PLIP interface and limitations translated in six languages") && ok;
        QTableWidget *fiveTable=window.findChild<QTableWidget*>(
            QStringLiteral("lucas5asStatusTable"));
        if(fiveTable)
            ok=check(fiveTable->horizontalHeaderItem(0) &&
                     fiveTable->horizontalHeaderItem(0)->text()==I18n::text(16920) &&
                     fiveTable->horizontalHeaderItem(1) &&
                     fiveTable->horizontalHeaderItem(1)->text()==I18n::text(16921),
                     "Lucas 5AS status columns must be translated") && ok;
        for(int i=0;i<3;++i){
            QPushButton *cable=window.findChild<QPushButton*>(
                QString::fromLatin1(cableIds[i]));
            ok=check(cable && cable->text()==I18n::text(16890),
                     "Cable help button must match the selected language") && ok;
            const QString help=I18n::text(16892+2*i);
            ok=check(!I18n::text(16891+2*i).isEmpty() &&
                     help.contains(QStringLiteral("<html>")) &&
                     help.contains(QStringLiteral("</html>")) &&
                     help.size()>350,
                     "Offline cable documentation must be translated and substantive") && ok;
        }
        QTableWidget *rc5Table=window.findChild<QTableWidget*>(
            QStringLiteral("rc5FaultsTable"));
        if(rc5Table)
            for(int col=0;col<3;++col)
                ok=check(rc5Table->horizontalHeaderItem(col) &&
                         rc5Table->horizontalHeaderItem(col)->text()==
                            I18n::text(16820+col),
                         "RC5 DTC headings must follow selected language") && ok;
        // P09: actual installed Injection panel; restore previous preview.
        {
            const QString previous=window.property("offlineEcuPresentation").toString();
            // Enter 2J through the public presentation API even if it was
            // already selected, so the language-dependent labels refresh.
            const bool initial=window.showOfflineEcuPresentation(QStringLiteral("1.9"));
            const bool preview=window.showOfflineEcuPresentation(QStringLiteral("2J"))&&initial;
            const auto *raw=window.findChild<QWidget*>(QStringLiteral("injectionRawPanel"));
            const auto contains=[&](const QString &expected){
                if(!raw)return false;
                for(const auto *label:raw->findChildren<QLabel*>())
                    if(label->text()==expected)return true;
                return false;
            };
            ok=check(preview&&contains(I18n::text(297419627))&&
                     contains(I18n::text(297419628).arg(QStringLiteral("--"))),
                     "2J offline Injection raw labels follow six languages")&&ok;
            const bool legacy=window.showOfflineEcuPresentation(QStringLiteral("1.9"));
            ok=check(legacy&&contains(I18n::text(7914).arg(QStringLiteral("--")))&&
                     contains(I18n::text(7915).arg(QStringLiteral("--")))&&
                     !contains(I18n::text(297419627)),
                     "Leaving 2J restores legacy Injection raw labels")&&ok;
            if(previous.isEmpty())window.refreshOfflineEcuPresentation();
            else window.showOfflineEcuPresentation(previous);
        }
    }

    // Test the actual installed MainWindow Analysis page, NOT a separate
    // AnalysisTab widget. Load a synthetic CSV with more channels than fit,
    // then force enough graphs to exceed the available viewport height.
    // The previous regression only tested scrollbar policy, not visibility.
    {
        tabs->setCurrentIndex(7);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        QWidget *analysisPage=tabs->widget(7);
        AnalysisTab *analysis=qobject_cast<AnalysisTab*>(analysisPage);
        if (!analysis && analysisPage)
            analysis=analysisPage->findChild<AnalysisTab*>();
        ok=check(analysis!=nullptr,
                 "Installed Analysis page not found inside native window") && ok;
        if (analysis){
            QTemporaryFile sample(QDir::tempPath()+
                                  QStringLiteral("/session-analysis-XXXXXX.csv"));
            const bool fileReady=sample.open();
            ok=check(fileReady,"Synthetic Analysis CSV could not be created") && ok;
            if (fileReady){
                QByteArray header("time");
                for(int column=0;column<36;++column)
                    header.append(",synthetic_signal_").append(QByteArray::number(column));
                sample.write("# Smoke test only, no candidate or ECU data\n");
                sample.write(header+"\n");
                for(int row=0;row<40;++row){
                    QByteArray line=QStringLiteral("00:00:%1")
                        .arg(row,2,10,QChar('0')).toLatin1();
                    for(int column=0;column<36;++column)
                        line.append(',').append(QByteArray::number(row+column));
                    sample.write(line+"\n");
                }
                sample.flush();
                sample.close();
                analysis->loadFile(sample.fileName());
                // Test the installed page and source transitions without
                // connecting an ECU or emitting legacy mode-4 requests.
                auto *worker=window.memsInterface();
                auto *diag=analysis->findChild<QPushButton*>(QStringLiteral("analysisDiagnosticLiveButton"));
                auto *inj=analysis->findChild<QPushButton*>(QStringLiteral("analysisInjectionLiveButton"));
                const bool diagWasEnabled=diag&&diag->isEnabled(),injWasEnabled=inj&&inj->isEnabled();
                ok=check(worker&&diag&&inj&&worker->acquisitionNeeds2J()==Mems2JAcquisition::AnalysisFile,
                    "229 installed Analysis file scope")&&ok;
                if(worker&&diag&&inj){
                    analysis->setDiagnosticLiveAvailable(true);
                    analysis->setInjectionRamReadAvailable(true);
                    analysis->selectDiagnosticLive(false);
                    ok=check(worker->acquisitionNeeds2J()==Mems2JAcquisition::Full,"229 silent diagnostic source transition")&&ok;
                    analysis->selectInjectionLive(false);
                    ok=check(worker->acquisitionNeeds2J()==Mems2JAcquisition::Full,"229 preserve all live injection analysis channels")&&ok;
                    analysis->loadFile(sample.fileName());
                    ok=check(worker->acquisitionNeeds2J()==Mems2JAcquisition::AnalysisFile,"229 file loaded from live mode")&&ok;
                    analysis->setDiagnosticLiveAvailable(diagWasEnabled);
                    analysis->setInjectionRamReadAvailable(injWasEnabled);
                }
                QCoreApplication::processEvents();
                QCoreApplication::processEvents();
            }

            QScrollArea *channels=analysis->findChild<QScrollArea*>(
                QStringLiteral("analysisChannelsScroll"));
            QScrollArea *plots=analysis->findChild<QScrollArea*>(
                QStringLiteral("analysisStackScroll"));
            QPushButton *overlay=analysis->findChild<QPushButton*>(
                QStringLiteral("analysisOverlayButton"));
            ok=check(channels && plots && overlay,
                     "Analysis scroll areas or footer controls missing") && ok;
            if(channels && plots && overlay){
                QScrollBar *channelBar=channels->verticalScrollBar();
                QScrollBar *plotBar=plots->verticalScrollBar();
                const QList<QCheckBox*> channelBoxes=analysis->findChildren<QCheckBox*>();
                ok=check(channelBoxes.count()>=36,
                         "Loaded CSV channels were not created") && ok;
                for(int i=0;i<qMin(9,channelBoxes.count());++i)
                    channelBoxes.at(i)->setChecked(true);
                QCoreApplication::processEvents();
                QCoreApplication::processEvents();

                // The vertical scrollbars are mandatory, independent of
                // whether a particular monitor has space for every entry.
                // Qt must calculate the scroll range from ACTUAL content
                // height relative to the resized viewport, not a fixed pixel
                // threshold tied to one screen resolution.
                const QSize originalSize=window.size();
                for(const QSize size : {QSize(1200,680),QSize(1366,768),
                                        QSize(1920,1080)}){
                    window.resize(size);
                    QCoreApplication::processEvents();
                    QCoreApplication::processEvents();

                    ok=check(channels->isVisibleTo(&window) &&
                             plots->isVisibleTo(&window),
                             "Real Analysis scroll areas hidden at window size") && ok;
                    const int footerY=overlay->mapTo(&window,QPoint(0,0)).y();
                    for(QScrollArea *area:{channels,plots}){
                        QScrollBar *bar=area->verticalScrollBar();
                        const bool visible=bar && bar->isVisibleTo(&window);
                        const bool orange=bar && bar->styleSheet().contains(
                            QStringLiteral("#ff8a22"));
                        const bool mandatory=area->verticalScrollBarPolicy()
                            ==Qt::ScrollBarAlwaysOn;
                        const int contentH=area->widget()?area->widget()->height():-1;
                        const int viewportH=area->viewport()?area->viewport()->height():-1;
                        const int range=bar?bar->maximum():-1;
                        logSmoke(QStringLiteral(
                            "Analysis size=%1x%2 area=%3 visible=%4 "
                            "barWidth=%5 mandatory=%6 contentHeight=%7 "
                            "viewportHeight=%8 max=%9 orange=%10")
                            .arg(size.width()).arg(size.height())
                            .arg(area==channels?QStringLiteral("channels"):
                                                QStringLiteral("plots"))
                            .arg(visible).arg(bar?bar->width():-1)
                            .arg(mandatory).arg(contentH)
                            .arg(viewportH).arg(range).arg(orange));
                        ok=check(mandatory && visible &&
                                 bar->width()==kSessionScrollBarExtent && orange,
                                 "Mandatory Analysis vertical scrollbar not visible") && ok;
                        if(contentH>viewportH+1){
                            ok=check(range>0,
                                "Analysis content exceeds viewport but cannot scroll") && ok;
                        }
                        if(bar && range>0){
                            // The first scroll can itself settle a pending
                            // resizable-content layout. Use the CURRENT range,
                            // not the stale pre-layout maximum.
                            bar->setValue(range);
                            QCoreApplication::processEvents();
                            bar->setValue(bar->maximum());
                            QCoreApplication::processEvents();
                            ok=check(bar->value()==bar->maximum() &&
                                     bar->maximum()>0,
                                "Bottom Analysis data not reachable by scrollbar") && ok;
                            bar->setValue(0);
                        }
                    }
                    ok=check(overlay->mapTo(&window,QPoint(0,0)).y()==footerY,
                        "Analysis footer moved during scrollbar interaction") && ok;
                }
                window.resize(originalSize);
                QCoreApplication::processEvents();

                // Verify the SAME installed Analysis page toggles only its
                // left display. Channel selection remains on the right.
                QPushButton *viewMode=analysis->findChild<QPushButton*>(
                    QStringLiteral("analysisViewModeButton"));
                QPushButton *curvesMode=analysis->findChild<QPushButton*>(
                    QStringLiteral("analysisCurvesModeButton"));
                QPushButton *loadFile=analysis->findChild<QPushButton*>(
                    QStringLiteral("analysisLoadButton"));
                QWidget *modeControls=analysis->findChild<QWidget*>(
                    QStringLiteral("analysisViewModeControls"));
                QWidget *topBar=analysis->findChild<QWidget*>(
                    QStringLiteral("analysisTopBar"));
                QWidget *fileToolbar=analysis->findChild<QWidget*>(
                    QStringLiteral("analysisFileToolbar"));
                ok=check(topBar && fileToolbar &&
                         fileToolbar->parentWidget()==topBar &&
                         modeControls && modeControls->parentWidget()==topBar,
                         "Native Analysis layout must keep load and modes in ONE top bar") && ok;
                QLabel *modeHelp=analysis->findChild<QLabel*>(
                    QStringLiteral("analysisViewModeHelp"));
                ok=check(curvesMode && viewMode && loadFile &&
                         modeControls && !modeHelp,
                         "Two centred Analysis display buttons must have no redundant HELP icon") && ok;
                if(curvesMode && viewMode && loadFile && modeControls && !modeHelp){
                    const auto midY=[&window](QWidget *w){
                        return w->mapTo(&window,QPoint(0,w->height()/2)).y();
                    };
                    logSmoke(QStringLiteral("Analysis toolbar centers: load=%1 curves=%2 columns=%3")
                        .arg(midY(loadFile)).arg(midY(curvesMode)).arg(midY(viewMode)));
                    ok=check(qAbs(midY(loadFile)-midY(curvesMode))<=4 &&
                             qAbs(midY(loadFile)-midY(viewMode))<=4,
                             "Analysis mode controls must share the load-file toolbar row") && ok;
                    QLabel *filename=analysis->findChild<QLabel*>(
                        QStringLiteral("analysisFileLabel"));
                    ok=check(filename && filename->toolTip().isEmpty() &&
                             !filename->findChild<QLabel*>(
                                 QStringLiteral("_ecuHelpBubble"),
                                 Qt::FindDirectChildrenOnly) &&
                             !loadFile->findChild<QLabel*>(
                                 QStringLiteral("_ecuHelpBubble"),
                                 Qt::FindDirectChildrenOnly) &&
                             !viewMode->findChild<QLabel*>(
                                 QStringLiteral("_ecuHelpBubble"),
                                 Qt::FindDirectChildrenOnly) &&
                             !curvesMode->findChild<QLabel*>(
                                 QStringLiteral("_ecuHelpBubble"),
                                 Qt::FindDirectChildrenOnly),
                             "Analysis CSV/TXT and Curves/Columns must not display HELP bubbles") && ok;
                    for(const QSize size : {QSize(1200,680),QSize(1366,768),
                                            QSize(1920,1080)}){
                        window.resize(size);
                        QCoreApplication::processEvents();
                        const int groupMiddle=modeControls->mapTo(
                            analysis,QPoint(modeControls->width()/2,0)).x();
                        logSmoke(QStringLiteral("Analysis toolbar center at %1px: group=%2 content=%3 deltaY=%4")
                            .arg(size.width()).arg(groupMiddle).arg(analysis->width())
                            .arg(midY(loadFile)-midY(curvesMode)));
                        ok=check(qAbs(groupMiddle-analysis->width()/2)<=100 &&
                                 qAbs(midY(loadFile)-midY(curvesMode))<=4 &&
                                 !modeHelp,
                                 "Analysis curve/column toolbar off-center or clipped") && ok;
                    }
                    window.resize(originalSize);
                    QCoreApplication::processEvents();
                }
                QTableView *dataTable=analysis->findChild<QTableView*>(
                    QStringLiteral("analysisValuesTable"));
                QWidget *rightPanel=analysis->findChild<QWidget*>(
                    QStringLiteral("analysisRightPanel"));
                ok=check(viewMode && curvesMode && dataTable && rightPanel,
                         "Analysis left curves/columns selector is missing") && ok;
                if(viewMode && curvesMode && dataTable && rightPanel){
                    int selected=0;
                    for(QCheckBox *cb:channelBoxes){
                        if(cb->isChecked())++selected;
                        ok=check(!cb->text().trimmed().isEmpty() &&
                                 cb->toolTip().contains(cb->text()),
                            "Analysis right-side channel name or full-name tooltip missing") && ok;
                    }
                    viewMode->setChecked(true);
                    QCoreApplication::processEvents();
                    ok=check(dataTable->isVisibleTo(&window) &&
                             !plots->isVisibleTo(&window) &&
                             rightPanel->isVisibleTo(&window),
                             "Analysis columns mode must replace only left-hand plots") && ok;
                    ok=check(dataTable->model() &&
                             dataTable->model()->rowCount()==40 &&
                             dataTable->model()->columnCount()==selected+1,
                             "CSV values table should show time and selected channels") && ok;
                    if(dataTable->model() && selected>0){
                        ok=check(dataTable->model()->headerData(
                              1,Qt::Horizontal).toString()==
                              channelBoxes.at(
                                  [&channelBoxes](){
                                      for(int i=0;i<channelBoxes.size();++i)
                                          if(channelBoxes.at(i)->isChecked())return i;
                                      return 0;
                                  }())->text(),
                            "Selected CSV channel name missing in table header") && ok;
                    }
                    for(const QSize size : {QSize(1200,680),QSize(1366,768),
                                            QSize(1920,1080)}){
                        window.resize(size);
                        QCoreApplication::processEvents();
                        ok=check(dataTable->isVisibleTo(&window) &&
                                 rightPanel->isVisibleTo(&window),
                                 "Columns table or right panel hidden after resize") && ok;
                    }
                    window.resize(originalSize);
                    curvesMode->setChecked(true);
                    QCoreApplication::processEvents();
                    ok=check(plots->isVisibleTo(&window) &&
                             !dataTable->isVisibleTo(&window) &&
                             rightPanel->isVisibleTo(&window),
                             "Curve view not restored without changing right panel") && ok;

                    // Conventional CSV: header on FIRST line, UTF-8 BOM,
                    // quoted names, semicolon fields, French decimal comma.
                    // The old reader blindly dropped line one and accepted
                    // only comma delimiters, so user CSV channel names vanished.
                    QTemporaryFile frenchCsv(QDir::tempPath()+
                         QStringLiteral("/session-standard-csv-XXXXXX.csv"));
                    const bool csvReady=frenchCsv.open();
                    ok=check(csvReady,"Standard CSV test file unavailable") && ok;
                    if(csvReady){
                        frenchCsv.write(QByteArray::fromHex("efbbbf"));
                        frenchCsv.write("Heure;\"Regime moteur\";\"Temperature eau\"\n");
                        frenchCsv.write("12:00:00;1250;82,5\n");
                        frenchCsv.write("12:00:01;1350;83,0\n");
                        frenchCsv.flush();
                        frenchCsv.close();
                        analysis->loadFile(frenchCsv.fileName());
                        QCoreApplication::processEvents();
                        const QList<QCheckBox*> csvBoxes=
                            analysis->findChildren<QCheckBox*>();
                        ok=check(csvBoxes.size()==2 &&
                                 csvBoxes.at(0)->text()==QStringLiteral("Regime moteur") &&
                                 csvBoxes.at(1)->text()==QStringLiteral("Temperature eau") &&
                                 csvBoxes.at(0)->toolTip().contains(
                                    QStringLiteral("Regime moteur")),
                                 "Semicolon CSV must display both complete right-side names") && ok;
                        for(QCheckBox *cb:csvBoxes) cb->setChecked(true);
                        viewMode->setChecked(true);
                        QCoreApplication::processEvents();
                        if(dataTable->model()){
                            ok=check(dataTable->model()->columnCount()==3 &&
                                     dataTable->model()->rowCount()==2 &&
                                     dataTable->model()->headerData(
                                          1,Qt::Horizontal).toString()==QStringLiteral("Regime moteur") &&
                                     dataTable->model()->data(
                                          dataTable->model()->index(0,0)).toString()==QStringLiteral("12:00:00") &&
                                     dataTable->model()->data(
                                          dataTable->model()->index(0,2)).toString()==QStringLiteral("82,5"),
                                     "Standard CSV headings, time and exact decimal values not displayed") && ok;
                        }
                        // Load a real structured log with a sparse row and
                        // its complete evidence comment. The next row must
                        // not inherit this receipt.
                        QTemporaryFile structuredCsv(QDir::tempPath()+QStringLiteral("/session-structured-csv-XXXXXX.csv"));
                        if(structuredCsv.open()){
                            const QVariantMap evidence{{QStringLiteral("rpm"),0},
                                {QStringLiteral("_received_at"),QVariantMap{{QStringLiteral("rpm"),qint64(1234)}}}};
                            structuredCsv.write("# STRUCTURED_SCHEMA=1\n#time,rpm,rpm_received_at\n# RECEIVED_JSON=");
                            structuredCsv.write(MemsStructuredSample::receivedEvidenceJson(evidence));
                            structuredCsv.write("\n2026-12-02T10:00:00.000Z,,\n2026-12-02T10:00:01.000Z,,\n");
                            structuredCsv.close();analysis->loadFile(structuredCsv.fileName());
                            for(auto *cb:analysis->findChildren<QCheckBox*>())cb->setChecked(true);
                            if(dataTable->model())ok=check(dataTable->model()->rowCount()==2&&
                                dataTable->model()->data(dataTable->model()->index(0,1)).toString()==QStringLiteral("0")&&
                                dataTable->model()->data(dataTable->model()->index(1,1)).toString()!=QStringLiteral("0"),
                                "Structured CSV must recover the recorded zero only in its own row")&&ok;
                        }else ok=check(false,"Structured CSV test file unavailable")&&ok;
                        // 235: session selection uses file content, not a
                        // guessed filename or a broad TXT extension.
                        QTemporaryDir folders;
                        bool pickerOk=folders.isValid();
                        if(pickerOk){
                            QDir root(folders.path());
                            pickerOk=root.mkdir(QStringLiteral("older"))&&root.mkdir(QStringLiteral("newer"));
                            const auto write=[&](const QString &name,const QByteArray &data){
                                QFile f(root.filePath(name));
                                return f.open(QIODevice::WriteOnly)&&f.write(data)==data.size();
                            };
                            const QString newer=QStringLiteral("newer/trace.txt"),older=QStringLiteral("older/custom.txt");
                            const QString empty=QStringLiteral("newer/empty.txt"),mode4=QStringLiteral("newer/mode4.txt");
                            pickerOk=pickerOk&&write(newer,"2026-12-06 RX 61 19\n")&&
                                write(older,"# STRUCTURED_SCHEMA=1\n# FAMILY=MEMS2J\n#time,rpm\n2026-12-06T10:00:00.000Z,0\n")&&
                                write(empty,"#time,rpm\n")&&write(mode4,"# FAMILY=MODE4\n# MODE4_RECEIVED_JSON={}\n");
                            const QFileInfoList candidates{QFileInfo(root.filePath(newer)),QFileInfo(root.filePath(empty)),
                                QFileInfo(root.filePath(mode4)),QFileInfo(root.filePath(older))};
                            pickerOk=pickerOk&&!AnalysisTab::isMeasurementFile(root.filePath(newer))&&
                                !AnalysisTab::isMeasurementFile(root.filePath(empty))&&!AnalysisTab::isMeasurementFile(root.filePath(mode4))&&
                                AnalysisTab::isMeasurementFile(root.filePath(older))&&
                                AnalysisTab::latestMeasurementDirectory(candidates,root.path())==root.filePath(QStringLiteral("older"))&&
                                AnalysisTab::latestMeasurementDirectory(QFileInfoList{},root.path())==root.path()&&
                                AnalysisTab::isMeasurementFile(frenchCsv.fileName());
                        }
                        ok=check(pickerOk,"235 latest usable measurement folder, custom names, legacy CSV and no communication/evidence-only files")&&ok;
                        // Synthetic 2J receipts exercise the real CSV loader
                        // and the data actually passed to the individual chart.
                        // This is not a recorded vehicle session.
                        QTemporaryFile replay2J(QDir::tempPath()+QStringLiteral("/session-2j-curves-XXXXXX.csv"));
                        if(replay2J.open()){
                            const qint64 origin=QDateTime::fromString(QStringLiteral("2026-12-05T10:00:00.000Z"),Qt::ISODateWithMs).toMSecsSinceEpoch();
                            const QString rpm=QStringLiteral("rpm"),map=QStringLiteral("map_kpa");
                            replay2J.write("# STRUCTURED_SCHEMA=1\n# FAMILY=MEMS2J\n#time,rpm,map_kpa,rpm_received_at,map_kpa_received_at\n");
                            const auto receipt=[&](int row,int value,int rpmOffset,int sequence,bool accepted,int csvValue){
                                const qint64 at=origin+rpmOffset,mapAt=origin+row*1000+200;
                                const QString battery=QStringLiteral("battery_v");
                                const QVariantMap evidence{{rpm,value},{map,40+row},{battery,12.5+row/10.0},
                                    {QStringLiteral("_received_at"),QVariantMap{{rpm,at},{map,mapAt},{battery,mapAt}}},
                                    {QStringLiteral("_measurement_available"),QVariantMap{{rpm,accepted},{map,true},{battery,true}}},
                                    {QStringLiteral("_measurement_field_sequence"),QVariantMap{{rpm,sequence},{map,row+1},{battery,row+1}}}};
                                replay2J.write("# RECEIVED_JSON=");
                                replay2J.write(MemsStructuredSample::receivedEvidenceJson(evidence));
                                const auto stamp=QDateTime::fromMSecsSinceEpoch(origin+row*1000+300,Qt::UTC).toString(Qt::ISODateWithMs);
                                replay2J.write(QStringLiteral("\n%1,%2,%3,%4,%5\n").arg(stamp).arg(csvValue).arg(40+row).arg(at).arg(mapAt).toUtf8());
                                return evidence;
                            };
                            const auto first=receipt(0,0,100,1,true,0);
                            const auto repeat=receipt(1,0,100,1,true,0);
                            const auto failed=receipt(2,0,100,1,false,0);
                            const auto resumed=receipt(3,1200,3100,4,true,1200);
                            receipt(4,1200,3100,4,true,1400); // contradictory CSV
                            receipt(5,1300,5100,6,true,1300);
                            receipt(6,1300,5100,7,true,1300); // independent same-ms receipt
                            replay2J.close();
                            AnalysisTab probe;
                            const auto rpmChart=[&]()->SingleChartWidget*{
                                QString label;
                                for(auto *cb:probe.findChildren<QCheckBox*>()){
                                    const bool isRpm=cb->toolTip().endsWith(QStringLiteral("[rpm]"))||cb->text()==rpm;
                                    cb->setChecked(isRpm);
                                    if(isRpm)label=cb->text();
                                }
                                QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
                                for(auto *chart:probe.findChildren<SingleChartWidget*>())
                                    if(!label.isEmpty()&&chart->chartName()==label)return chart;
                                return nullptr;
                            };
                            probe.loadFile(replay2J.fileName());
                            // 234: recovered battery is located AFTER the
                            // original receipt-time columns. Verify the same
                            // field is selected in the chart and value table.
                            const auto boxes=probe.findChildren<QCheckBox*>();
                            QCheckBox *batteryBox=nullptr;bool noMetadata=true;
                            for(auto *cb:boxes){
                                noMetadata=noMetadata&&!cb->toolTip().contains(QStringLiteral("_received_at]"));
                                if(cb->toolTip().endsWith(QStringLiteral("[battery_v]")))batteryBox=cb;
                            }
                            auto *all=probe.findChild<QPushButton*>(QStringLiteral("analysisSelectAllButton"));
                            auto *none=probe.findChild<QPushButton*>(QStringLiteral("analysisSelectNoneButton"));
                            auto *overlayProbe=probe.findChild<QPushButton*>(QStringLiteral("analysisOverlayButton"));
                            auto *tableProbe=probe.findChild<QTableView*>(QStringLiteral("analysisValuesTable"));
                            bool selectorOk=noMetadata&&batteryBox&&all&&none&&overlayProbe&&tableProbe&&tableProbe->model();
                            if(selectorOk){
                                none->click();selectorOk=tableProbe->model()->columnCount()==1;
                                batteryBox->setChecked(true);
                                selectorOk=selectorOk&&tableProbe->model()->columnCount()==2&&
                                    tableProbe->model()->data(tableProbe->model()->index(0,1)).toString().toDouble()==12.5;
                                QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
                                bool batteryChart=false;
                                for(auto *plot:probe.findChildren<SingleChartWidget*>())
                                    batteryChart|=plot->chartName()==batteryBox->text()&&plot->chartValues().size()==7&&plot->chartValues().first()==12.5;
                                selectorOk=selectorOk&&batteryChart;
                                overlayProbe->setChecked(true);all->click();
                                selectorOk=selectorOk&&tableProbe->model()->columnCount()==boxes.size()+1;
                                for(auto *cb:boxes)selectorOk=selectorOk&&cb->isChecked();
                                none->click();selectorOk=selectorOk&&tableProbe->model()->columnCount()==1;
                                for(auto *cb:boxes)selectorOk=selectorOk&&!cb->isChecked();
                                overlayProbe->setChecked(false);batteryBox->setChecked(true);
                            }
                            ok=check(selectorOk,"234 replay selector excludes receipt metadata, preserves column identity, individual/all/none and overlay")&&ok;
                            auto *chart=rpmChart();
                            bool replayOk=chart&&chart->chartValues().size()==7&&chart->chartTime().size()==7;
                            if(replayOk){
                                const auto &v=chart->chartValues(),&t=chart->chartTime();
                                replayOk=v[0]==0&&MemsStructuredSample::isNoNewPlotReceipt(v[1])&&qIsNaN(v[2])&&
                                    v[3]==1200&&qIsNaN(v[4])&&v[5]==1300&&v[6]==1300&&
                                    qAbs(t[0]+0.2)<1e-8&&t[1]==t[0]&&qAbs(t[2]-2.0)<1e-8&&
                                    qAbs(t[3]-2.8)<1e-8&&qAbs(t[4]-4.0)<1e-8&&
                                    qAbs(t[5]-4.8)<1e-8&&t[6]==t[5];
                            }
                            ok=check(replayOk,"2J CSV chart preserves receipt times, zero, cache, real gap, contradiction and equal-ms receipts")&&ok;
                            probe.setDiagnosticLiveAvailable(true);
                            probe.selectDiagnosticLive(false);
                            probe.appendStructuredDiagnosticData(first,QStringLiteral("MEMS 2J"));
                            probe.appendStructuredDiagnosticData(repeat,QStringLiteral("MEMS 2J"));
                            probe.appendStructuredDiagnosticData(failed,QStringLiteral("MEMS 2J"));
                            probe.appendStructuredDiagnosticData(resumed,QStringLiteral("MEMS 2J"));
                            chart=rpmChart();
                            bool liveOk=chart&&chart->chartValues().size()==4&&chart->chartTime().size()==4;
                            if(liveOk){
                                const auto &v=chart->chartValues(),&t=chart->chartTime();
                                liveOk=v[0]==0&&MemsStructuredSample::isNoNewPlotReceipt(v[1])&&qIsNaN(v[2])&&v[3]==1200&&
                                    t[1]==t[0]&&qAbs((t[3]-t[0])-3.0)<1e-6;
                            }
                            ok=check(liveOk,"2J live curve uses the same receipts after leaving file replay")&&ok;
                            probe.loadFile(replay2J.fileName());
                            chart=rpmChart();
                            ok=check(chart&&chart->chartValues().size()==7&&chart->chartTime().size()==7&&
                                qAbs(chart->chartTime().first()+0.2)<1e-8,
                                "2J file replay replaces live times and values")&&ok;
                        }else ok=check(false,"2J curve CSV test file unavailable")&&ok;
                        QTemporaryFile reorderedCsv(QDir::tempPath()+QStringLiteral("/session-reordered-csv-XXXXXX.csv"));
                        if(reorderedCsv.open()){
                            reorderedCsv.write("# MEMS80_7D_SCHEMA=3\n#na_frame7d_hex,na_timestamp,time,na_sample_valid,na_frame80_hex\n");
                            reorderedCsv.write("060000000004,2026-12-02T10:00:00.000Z,10:00:00,1,030384\n");
                            reorderedCsv.close();analysis->loadFile(reorderedCsv.fileName());
                            for(auto *cb:analysis->findChildren<QCheckBox*>())
                                cb->setChecked(cb->toolTip().contains(QStringLiteral("80x01-02_engine-rpm")));
                            if(dataTable->model())ok=check(dataTable->model()->rowCount()==1&&
                                dataTable->model()->columnCount()==2&&
                                dataTable->model()->data(dataTable->model()->index(0,1)).toString()==QStringLiteral("900"),
                                "Reordered V3 header must replay intact RPM frame")&&ok;
                        }else ok=check(false,"Reordered CSV test file unavailable")&&ok;
                        ok=check(rightPanel->isVisibleTo(&window),
                                 "Right-side channel selection changed in columns mode") && ok;
                        curvesMode->setChecked(true);
                        QCoreApplication::processEvents();
                        ok=check(plots->isVisibleTo(&window),
                                 "Original curves lost after reading a standard CSV") && ok;
                    }
                }
            }
        }
    }

    if (ok) qInfo().noquote() << "SESSION_UI_SMOKE_PASS 16 native pages, bidirectional navigation, "
                               "five window sizes, light/dark theme switching, Help and Options, "
                               "approved visual style, all six interface languages, MEMS/Settings/ROSCO, dwell 0-5ms";
    return ok;
}

} // namespace

int runUiShellSmokeTest(QApplication &app)
{
    logSmoke(QStringLiteral("ENTER smoke test"));
    // Never touch the real install's user profile or persistent database.
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("ECU Mems Manager Smoke"));
    QCoreApplication::setApplicationName(QStringLiteral("ECU Mems Manager UI Smoke"));
    if (!I18n::load(QStringLiteral("fr"))) {
        qCritical() << "SESSION_UI_SMOKE_FAIL French translations unavailable";
        return 2;
    }
    I18n::install(&app);
    const bool settingsOnly=app.arguments().contains(QStringLiteral("--settings-only"));
    // Exercise the actual service and library routing in general smoke tests.
    if(!settingsOnly){
        using namespace Mems16Na;
        SessionEvidence na;
        auto tx=[&](std::uint8_t command,const std::vector<std::uint8_t> &response){
            na.tx({command});na.rx(response);na.finish();
        };
        tx(0xd0,{0xd0,0x98,0,2,2});
        tx(0xd1,{0xd1,'A','A','N','M','P','0','0','2',0x98,0,2,2});
        std::vector<std::uint8_t> a(29,0),b(33,0);
        a[0]=0x80;a[1]=28;a[5]=255;a[7]=255;a[16]=8;a[17]=32;
        // The raw pair and complete DLL structure must be the same sample.
        a[2]=0x03;a[3]=0x84;a[4]=100;a[8]=40;a[9]=138;
        a[24]=0x04;a[25]=0xe2;
        b[0]=0x7d;b[1]=32;b[6]=0x40;b[10]=1;b[12]=129;
        b[15]=255;b[17]=255;b[18]=255;b[20]=126;b[21]=0x7f;b[22]=0xff;b[23]=255;
        tx(0x80,a);tx(0x7d,b);
        if(!na.ready()||!na.identifiedProfile()){logSmoke(QStringLiteral("FAIL IA NA test identity"));return 8;}
        mems_raw_frames raw{};
        std::copy(a.begin()+1,a.end(),raw.frame80);
        std::copy(b.begin()+1,b.end(),raw.frame7d);
        mems_data d{};
        if(!mems_decode_raw_pair(&raw,&d)||d.engine_rpm!=900||d.battery_voltage!=138||
           d.coolant_temp!=100||d.map_kpa!=40||d.coil_time!=1250||
           d.long_term_fuel_trim!=129||d.idle_error2!=0x7f||d.uk10!=0xff||d.dtc2!=0x40||d.dtc4!=255){
            logSmoke(QStringLiteral("FAIL IA NA coherent raw/DLL fixture"));return 8;
        }
        DiagnosticPanel panel;panel.updateData(&d,&na);
        auto *service=IaMemsService::instance();
        QString answer;
        const auto connection=QObject::connect(service,&IaMemsService::responseReady,&app,[&](const QString &value){answer=value;});
        auto ask=[&](const QString &question){
            answer.clear();service->askWithLibrary(question);return answer;
        };
        service->setNaDiagnostic(na,d,panel.naDiagnosticReport());
        bool passed=true;
        const auto require=[&](bool result,const QString &label){
            if(!result){passed=false;logSmoke(QStringLiteral("FAIL IA NA ")+label);}
        };
        const QString diagnostic=ask(QStringLiteral("diagnostic moteur"));
        const QString title=panel.naDiagnosticReport().section(QLatin1Char('\n'),0,0);
        require(!title.isEmpty()&&diagnostic.contains(title),QStringLiteral("live diagnostic report"));
        require(diagnostic.contains(I18n::text(29019)),QStringLiteral("live diagnostic DTC2 state"));
        require(diagnostic.contains(QStringLiteral("8 µs")),QStringLiteral("live diagnostic injection"));
        require(diagnostic.contains(QStringLiteral("-1 RPM")),QStringLiteral("live diagnostic idle error"));
        require(ask(QStringLiteral("DTC 4")).contains(I18n::text(29001)),QStringLiteral("live DTC4"));
        require(ask(QStringLiteral("DTC 2")).contains(I18n::text(29019)),QStringLiteral("live DTC2"));
        require(ask(QStringLiteral("correction temps injection")).contains(QStringLiteral("8 µs")),QStringLiteral("focused injection"));
        require(ask(QStringLiteral("historique")).contains(I18n::text(29083).arg(1)),QStringLiteral("first history sample"));
        require(ask(QStringLiteral("historique")).contains(QStringLiteral("rpm : min 900")),QStringLiteral("NA base measurement history"));
        require(ask(QStringLiteral("historique DTC 2")).contains(QStringLiteral("na_dtc2_raw : min 64")),QStringLiteral("NA historical DTC not current substitution"));
        // Loss of an optional capture does not invalidate a newly received
        // complete DLL structure. The very same values and DTCs must survive.
        na.discardPair();panel.updateData(&d,&na);
        require(!na.rawPairValid(),QStringLiteral("no auxiliary capture fixture"));
        service->setNaDiagnostic(na,d,panel.naDiagnosticReport());
        const QString withoutTrace=ask(QStringLiteral("diagnostic moteur"));
        require(withoutTrace.contains(QStringLiteral("8 µs")),QStringLiteral("DLL-only injection"));
        require(withoutTrace.contains(QStringLiteral("-1 RPM")),QStringLiteral("DLL-only idle error"));
        require(withoutTrace.contains(I18n::text(29019)),QStringLiteral("DLL-only DTC2 state"));
        require(ask(QStringLiteral("DTC 4")).contains(I18n::text(29001)),QStringLiteral("DLL-only DTC4"));
        require(ask(QStringLiteral("DTC 2")).contains(I18n::text(29019)),QStringLiteral("DLL-only DTC2"));
        require(ask(QStringLiteral("historique")).contains(I18n::text(29083).arg(2)),QStringLiteral("second history sample"));
        // Without either receipt, no physical field or DTC is available.
        const auto absent=receivedMeasurements(na,nullptr);
        require(absent.injectionTime.availability==Availability::Missing&&
                absent.idleError.availability==Availability::Missing&&
                receivedDtc(na,Group::Dtc2,nullptr).availability==Availability::Missing,
                QStringLiteral("missing sample is not a DLL receipt"));
        require(numeric(absent.injectionTime,0,QStringLiteral(" µs"))==I18n::text(29048),
                QStringLiteral("missing sample unavailable"));
        // A shorter reply on the same known NA ECU must not erase the
        // two complete observations or make them current.
        SessionEvidence partialNa=na;
        const std::uint8_t shortNa80[]={1},shortNa7d[]={6,0,0,0,0,64};
        require(partialNa.observeRawPair(shortNa80,1,shortNa7d,6,QDateTime::currentMSecsSinceEpoch()-100),
                QStringLiteral("NA partial transition fixture"));
        const QString rosco=MemsPartial::name(false);
        {
            AnalysisTab liveAnalysis;
            liveAnalysis.setDiagnosticLiveAvailable(true);liveAnalysis.selectDiagnosticLive(false);
            auto *table=liveAnalysis.findChild<QTableView*>(QStringLiteral("analysisValuesTable"));
            liveAnalysis.appendDiagnosticData(&d,&na);
            liveAnalysis.appendDiagnosticData(&d,&na);
            require(table&&table->model()->rowCount()==2,QStringLiteral("complete graph baseline"));
            liveAnalysis.appendStructuredDiagnosticData(MemsPartial::values(partialNa),rosco,&partialNa);
            require(table&&table->model()->rowCount()==1,QStringLiteral("partial graph separate schema"));
            liveAnalysis.appendDiagnosticData(&d,&na);
            require(table&&table->model()->rowCount()==3,QStringLiteral("complete graph history retained"));
            SessionEvidence nextPartial=partialNa;
            require(nextPartial.observeRawPair(shortNa80,1,shortNa7d,6,partialNa.rawPairReceivedAt()+1),
                    QStringLiteral("second partial graph receipt"));
            liveAnalysis.appendStructuredDiagnosticData(MemsPartial::values(nextPartial),rosco,&nextPartial);
            require(table&&table->model()->rowCount()==2,QStringLiteral("partial graph history retained"));
            liveAnalysis.setDiagnosticLiveAvailable(false);liveAnalysis.setDiagnosticLiveAvailable(true);
            liveAnalysis.appendDiagnosticData(&d,&na);
            require(table&&table->model()->rowCount()==1,QStringLiteral("new transport graph isolated"));
        }
        service->setStructuredDiagnostic(rosco,MemsPartial::values(partialNa),QString(),&partialNa);
        require(ask(QStringLiteral("historique")).contains(QStringLiteral("rpm : min 900")),
                QStringLiteral("NA complete history survives partial sample"));
        service->clearPartialDiagnostic(true,&na);
        service->setNaDiagnostic(na,d,panel.naDiagnosticReport());
        const auto restoredNa=ask(QStringLiteral("historique"));
        require(restoredNa.contains(I18n::text(29083).arg(3))&&restoredNa.contains(QStringLiteral("dtc2_raw : min 64")),
                QStringLiteral("NA histories survive return to complete sample"));
        service->setConnected(false);service->clearNaDiagnostic();
        const QString reference=ask(QStringLiteral("AANMP002 DTC 4"));
        require(reference.contains(I18n::text(29001))&&reference.contains(I18n::text(29074)),
                QStringLiteral("offline DTC4 documentary reference"));
        // Exercise the real service with ordinary complete and partial
        // samples, including an unknown identity and received zero.
        service->setConnected(true);
        SessionEvidence ordinary;
        raw.frame80[13]=1;raw.frame7d[5]=0x42;
        mems_data ordinaryData{};
        const qint64 receipt=QDateTime::currentMSecsSinceEpoch();
        require(mems_decode_raw_pair(&raw,&ordinaryData)&&ordinary.observeRawPair(raw.frame80,28,raw.frame7d,32,receipt),
                QStringLiteral("ordinary complete DTC fixture"));
        const QString kline=MemsPartial::name(true);
        service->setOrdinaryDtcEvidence(ordinary,&ordinaryData,kline);
        const QString common=ask(QStringLiteral("DTC 0 MEMS 1.9"));
        require(common.contains(kline)&&common.contains(I18n::text(29063).arg(1))&&common.contains(I18n::text(29006)),
                QStringLiteral("anonymous complete DTC0"));
        const QString anonymous=ask(QStringLiteral("DTC 2"));
        require(anonymous.contains(kline)&&anonymous.contains(I18n::text(29063).arg(66))&&anonymous.contains(I18n::text(29002)),
                QStringLiteral("anonymous complete DTC2 raw"));
        const QString correctionQuestion=QStringLiteral("correction temps injection MEMS 1.9");
        const QString anonymousCorrection=ask(correctionQuestion);
        require(anonymousCorrection.contains(kline)&&
                anonymousCorrection.contains(I18n::text(6846).arg(
                    QString::number(int(ordinaryData.short_term_fuel_trim)-100)+QStringLiteral(" ")+I18n::text(2973901),
                    QStringLiteral("1 ")+I18n::text(2973901)))&&
                !anonymousCorrection.contains(QStringLiteral("8 µs")),
                QStringLiteral("anonymous complete injection historical value"));
        qint64 partialReceipt=receipt-100;
        raw.frame80[0]=1;raw.frame7d[0]=6;
        require(ordinary.observeRawPair(raw.frame80,1,raw.frame7d,6,++partialReceipt),
                QStringLiteral("partial DTC fixture"));
        service->setStructuredDiagnostic(kline,MemsPartial::values(ordinary),QString());
        service->setOrdinaryDtcEvidence(ordinary,nullptr,kline);
        require(ask(QStringLiteral("DTC 2 MEMS 1.9")).contains(I18n::text(29063).arg(66)),
                QStringLiteral("anonymous partial DTC2 raw"));
        const QString missingGroup=ask(QStringLiteral("DTC 4"));
        require(missingGroup.contains(I18n::text(29048))&&!missingGroup.contains(I18n::text(29063).arg(0)),
                QStringLiteral("absent partial DTC4"));
        ordinary.tx({0xd0});ordinary.rx({0xd0,0x90,0,9,0});ordinary.finish();
        ordinary.tx({0xd1});ordinary.rx({0xd1,'K','B','H','B','G','0','0','9',0x90,0,9,0});ordinary.finish();
        raw.frame7d[5]=4;
        require(ordinary.observeRawPair(raw.frame80,1,raw.frame7d,6,++partialReceipt),
                QStringLiteral("qualified partial DTC fixture"));
        service->setStructuredDiagnostic(kline,MemsPartial::values(ordinary),QString());
        service->setOrdinaryDtcEvidence(ordinary,nullptr,kline);
        const QString known=ask(QStringLiteral("DTC 2"));
        require(known.contains(I18n::text(29063).arg(4))&&known.contains(I18n::text(29017)),
                QStringLiteral("documented partial DTC2 interpretation"));
        const QString absentCorrection=ask(correctionQuestion);
        require(absentCorrection.contains(I18n::text(6846).arg(I18n::text(29048),I18n::text(29048)))&&
                !absentCorrection.contains(QStringLiteral("0 µs")),
                QStringLiteral("both correction bytes absent"));
        raw.frame7d[0]=12;raw.frame7d[11]=129;
        require(ordinary.observeRawPair(raw.frame80,1,raw.frame7d,12,++partialReceipt),
                QStringLiteral("partial injection correction only"));
        service->setStructuredDiagnostic(kline,MemsPartial::values(ordinary),QString());
        service->setOrdinaryDtcEvidence(ordinary,nullptr,kline);
        require(ask(correctionQuestion).contains(I18n::text(6846).arg(I18n::text(29048),QStringLiteral("8 µs"))),
                QStringLiteral("long correction survives missing short correction"));
        raw.frame7d[0]=13;raw.frame7d[12]=103;
        require(ordinary.observeRawPair(raw.frame80,1,raw.frame7d,13,++partialReceipt),
                QStringLiteral("partial both injection corrections"));
        service->setStructuredDiagnostic(kline,MemsPartial::values(ordinary),QString());
        service->setOrdinaryDtcEvidence(ordinary,nullptr,kline);
        require(ask(correctionQuestion).contains(I18n::text(6846).arg(QStringLiteral("3 %"),QStringLiteral("8 µs"))),
                QStringLiteral("qualified partial corrections"));
        raw.frame7d[0]=6;raw.frame7d[5]=0;
        require(ordinary.observeRawPair(raw.frame80,1,raw.frame7d,6,++partialReceipt),
                QStringLiteral("received zero DTC fixture"));
        service->setStructuredDiagnostic(kline,MemsPartial::values(ordinary),QString());
        service->setOrdinaryDtcEvidence(ordinary,nullptr,kline);
        require(ask(QStringLiteral("DTC 2")).contains(I18n::text(29063).arg(0)),
                QStringLiteral("received DTC zero retained"));
        service->clearPartialDiagnostic(true,&ordinary);
        ExpertContext ordinaryContext;
        ordinaryContext.family=QStringLiteral("1.9");
        service->setContext(ordinaryContext);
        ExpertObservation receivedHistory;
        receivedHistory.timestampMs=QDateTime::currentMSecsSinceEpoch();
        receivedHistory.values.insert(QStringLiteral("rpm"),0);
        receivedHistory.values.insert(QStringLiteral("short_term_trim_pct"),3);
        receivedHistory.values.insert(QStringLiteral("unlisted_received_raw"),0);
        service->addObservation(receivedHistory);
        require(ask(QStringLiteral("unlisted_received_raw MEMS 1.9")).contains(QStringLiteral("unlisted_received_raw : 0")),
                QStringLiteral("ordinary unlisted current field bypasses documentary search"));
        require(ask(QStringLiteral("short_term_trim_pct MEMS 1.9")).contains(QStringLiteral("3 %")),
                QStringLiteral("ordinary qualified named current field"));
        require(ask(QStringLiteral("valeurs actuelles MEMS 1.9")).contains(QStringLiteral("unlisted_received_raw : 0")),
                QStringLiteral("ordinary current values retain additional received fields"));
        const QString historicalOrdinary=ask(QStringLiteral("historique MEMS 1.9"));
        require(historicalOrdinary.contains(QStringLiteral("short_term_trim_pct : min 3")),
                QStringLiteral("ordinary history bypasses documentary search"));
        require(historicalOrdinary.contains(QStringLiteral("dtc2_raw : min 0")),
                QStringLiteral("partial history survives complete sample"));
        service->setStructuredDiagnostic(kline,MemsPartial::values(ordinary),QString(),&ordinary);
        const auto afterShort=ask(QStringLiteral("historique MEMS 1.9"));
        require(afterShort.contains(QStringLiteral("short_term_trim_pct : min 3")),
                QStringLiteral("complete history survives next partial sample"));
        service->clearPartialDiagnostic(true,&ordinary);
        require(ask(QStringLiteral("historique MEMS 1.9")).contains(QStringLiteral("dtc2_raw : min 0")),
                QStringLiteral("partial history survives repeated complete transition"));
        service->setConnected(false);
        QObject::disconnect(connection);
        service->clearConversation();
        service->setProperty("iaMemsActiveDocumentaryComponent",QVariant());
        if(!passed){logSmoke(QStringLiteral("FAIL IA NA service routing"));return 8;}
        logSmoke(QStringLiteral("SESSION_209_IA_NA_SERVICE_PASS"));
    }
    // The real application prepares the reference cache, user database and
    // index before it creates MainWindow. Reproduce that lifecycle rather than
    // forcing the page constructor to rebuild the first-run index on the UI thread.
    logSmoke(QStringLiteral("Before reference package preparation"));
    MemsReferencePackageAction action=MemsReferencePackageAction::Unavailable;
    if (!refreshMemsReferencePackage(&action)) {
        logSmoke(QStringLiteral("FAIL reference package preparation"));
        return 4;
    }
    logSmoke(QStringLiteral("Reference package prepared"));
    {
        MemsReferenceDatabase reference;
        if (!reference.open()) {
            logSmoke(QStringLiteral("FAIL reference database open"));
            return 5;
        }
        reference.close();
    }
    synchronizeMemsReferenceLanguage();
    logSmoke(QStringLiteral("Reference language synchronized"));
    DatabaseManager database;
    if (!database.open()) {
        logSmoke(QStringLiteral("FAIL user test database open"));
        return 6;
    }
    logSmoke(QStringLiteral("Before global reference index build"));
    QString indexError;
    if (!MemsGlobalSearchIndex::ensureBuilt(&indexError)) {
        logSmoke(QStringLiteral("FAIL global reference index: ")+indexError);
        return 7;
    }
    logSmoke(QStringLiteral("Global reference index ready"));
    logSmoke(QStringLiteral("Before MainWindow constructor"));

    MainWindow window;
    logSmoke(QStringLiteral("After MainWindow constructor"));
    window.setAttribute(Qt::WA_QuitOnClose,false);
    window.setProperty("ecuSkipExitConfirmation",true);
    window.resize(1280,768);
    // Exercise the same pre-show initialization order as the real startup.
    window.ensurePolished();
    buildUiShell(&window);
    window.show();
    logSmoke(QStringLiteral("After show()"));

    // Check the first rendered menu before any page navigation.
    QTimer::singleShot(350,&window,[&app,&window,settingsOnly](){
        logSmoke(QStringLiteral("Enter timer / start checks"));
        const bool startupMenu=settingsOnly||uiShellNavigationReady(&window,true);
        if(!startupMenu)logSmoke(QStringLiteral("FAIL first rendered startup navigation"));
        const bool instrumentsOnly=app.arguments().contains(QStringLiteral("--session224-instruments"));
        const bool layoutOk=(settingsOnly?verifySettingsLayout(window):(instrumentsOnly?verifyInstrumentLayout224(window):verifyUi(window)))&&startupMenu;
        bool ok=layoutOk&&(settingsOnly||!instrumentsOnly||verifyDiagnosticFaultText(window));
        if(!settingsOnly){
            // Run independently of the selected layout-test mode, including
            // the EXE workflow's --session224-instruments route.
            const bool dialogThemes=verifyWorkshopDialogThemes(window);
            logSmoke(dialogThemes?QStringLiteral("SESSION_398_WORKSHOP_DIALOG_THEMES_PASS"):QStringLiteral("SESSION_398_WORKSHOP_DIALOG_THEMES_FAIL"));
            ok=dialogThemes&&ok;
            using GS=DiagnosticPanel::WorkshopState;
            bool guidedOk=true;
            const int routes[][2]={{4,19},{13,22},{1,23},{12,35},{10,36}};
            for(const auto &r:routes){
                const auto order=DiagnosticPanel::guidedKOrder(r[0]);
                guidedOk=guidedOk&&DiagnosticPanel::guidedKOrderId(r[0])==r[1]&&
                    order.size()==r[1]&&order.endsWith(QLatin1Char('A'))&&
                    order.left(r[1]-1)==QString(r[1]-1,QLatin1Char('0'));
            }
            guidedOk=guidedOk&&DiagnosticPanel::guidedKOrder(0).isEmpty()&&
                DiagnosticPanel::guidedKOrder(-1).isEmpty()&&
                DiagnosticPanel::guidedWorkshopState(GS::Conform,true)==GS::Conform&&
                DiagnosticPanel::guidedWorkshopState(GS::Conform,false)==GS::Incomplete&&
                DiagnosticPanel::guidedWorkshopState(GS::Fault,false)==GS::Fault&&
                DiagnosticPanel::guidedWorkshopState(GS::Incomplete,true)==GS::Incomplete&&
                DiagnosticPanel::guidedWorkshopState(GS::Running,true)==GS::Incomplete;
            logSmoke(guidedOk?QStringLiteral("DDBR8002_GUIDED_RESULT_PASS"):QStringLiteral("DDBR8002_GUIDED_RESULT_FAIL"));
            ok=guidedOk&&ok;
        }
        // No ECU request: the same track remains visible in all three
        // states. Verify the animation lifecycle and hidden legacy lamps.
        auto *connectionProgress=window.findChild<QWidget*>(QStringLiteral("uiConnectionProgress"));
        auto *good=window.findChild<QWidget*>(QStringLiteral("m_commsGoodLed"));
        auto *bad=window.findChild<QWidget*>(QStringLiteral("m_commsBadLed"));
        auto *comm=window.findChild<QWidget*>(QStringLiteral("m_communicationsStatusLabel"));
        const auto trackState=[&](UiConnectionState state,bool animated){
            return connectionProgress&&connectionProgress->isVisible()&&
                connectionProgress->width()>0&&connectionProgress->height()>0&&
                connectionProgress->property("connectionState").toInt()==static_cast<int>(state)&&
                connectionProgress->property("connectionAnimationActive").toBool()==animated;
        };
        bool progressOk=trackState(UiConnectionState::Disconnected,false)&&
            good&&good->isHidden()&&bad&&bad->isHidden()&&comm&&comm->isHidden();
        const QSize trackSize=connectionProgress?connectionProgress->size():QSize();
        setUiConnectionProgress(&window,UiConnectionState::Connecting);
        QApplication::processEvents();
        progressOk=progressOk&&trackState(UiConnectionState::Connecting,true)&&connectionProgress->size()==trackSize;
        setUiConnectionProgress(&window,UiConnectionState::Connected);
        QApplication::processEvents();
        progressOk=progressOk&&trackState(UiConnectionState::Connected,true)&&connectionProgress->size()==trackSize;
        setUiConnectionProgress(&window,UiConnectionState::Connected);
        progressOk=progressOk&&trackState(UiConnectionState::Connected,true);
        setUiConnectionProgress(&window,UiConnectionState::Disconnected);
        QApplication::processEvents();
        progressOk=progressOk&&trackState(UiConnectionState::Disconnected,false)&&connectionProgress->size()==trackSize&&
            good->isHidden()&&bad->isHidden();
        logSmoke(progressOk?QStringLiteral("CONNECTION_PROGRESS_HEADER_PASS"):QStringLiteral("CONNECTION_PROGRESS_HEADER_FAIL"));
        ok=ok&&progressOk;
        if(!settingsOnly){
            // Exercise each module's connection bar independently without serial I/O.
            auto *fivePanel=window.findChild<QWidget*>(QStringLiteral("otherEcusImmobiliser"));
            auto *fiveTrack=fivePanel?fivePanel->findChild<QWidget*>(QStringLiteral("lucas5asConnectionProgress")):nullptr;
            const auto fiveState=[&](UiConnectionState state,bool animated){
                return fiveTrack&&fiveTrack!=connectionProgress&&
                    fiveTrack->property("connectionState").toInt()==static_cast<int>(state)&&
                    fiveTrack->property("connectionAnimationActive").toBool()==animated;
            };
            bool fiveOk=fiveState(UiConnectionState::Disconnected,false);
            updateUiConnectionProgress(fiveTrack,UiConnectionState::Connecting);
            fiveOk=fiveOk&&fiveState(UiConnectionState::Connecting,true)&&
                trackState(UiConnectionState::Disconnected,false);
            updateUiConnectionProgress(fiveTrack,UiConnectionState::Connected);
            setUiConnectionProgress(&window,UiConnectionState::Connecting);
            fiveOk=fiveOk&&fiveState(UiConnectionState::Connected,true)&&
                trackState(UiConnectionState::Connecting,true);
            setUiConnectionProgress(&window,UiConnectionState::Connected);
            updateUiConnectionProgress(fiveTrack,UiConnectionState::Disconnected);
            fiveOk=fiveOk&&fiveState(UiConnectionState::Disconnected,false)&&
                trackState(UiConnectionState::Connected,true);
            setUiConnectionProgress(&window,UiConnectionState::Disconnected);
            fiveOk=fiveOk&&trackState(UiConnectionState::Disconnected,false);
            logSmoke(fiveOk?QStringLiteral("INDEPENDENT_5AS_CONNECTION_PROGRESS_PASS"):
                            QStringLiteral("INDEPENDENT_5AS_CONNECTION_PROGRESS_FAIL"));
            ok=ok&&fiveOk;
            auto *rc5Panel=window.findChild<QWidget*>(QStringLiteral("otherEcusAirbagRc5"));
            auto *rc5Track=rc5Panel?rc5Panel->findChild<QWidget*>(QStringLiteral("rc5ConnectionProgress")):nullptr;
            const auto rc5State=[&](UiConnectionState state,bool animated){
                return rc5Track && rc5Track!=fiveTrack && rc5Track!=connectionProgress &&
                    rc5Track->height()==trackSize.height() &&
                    rc5Track->property("connectionState").toInt()==static_cast<int>(state) &&
                    rc5Track->property("connectionAnimationActive").toBool()==animated;
            };
            bool rc5Ok=rc5State(UiConnectionState::Disconnected,false);
            updateUiConnectionProgress(rc5Track,UiConnectionState::Connecting);
            rc5Ok=rc5Ok&&rc5State(UiConnectionState::Connecting,true)&&
                fiveState(UiConnectionState::Disconnected,false)&&trackState(UiConnectionState::Disconnected,false);
            updateUiConnectionProgress(rc5Track,UiConnectionState::Connected);
            updateUiConnectionProgress(fiveTrack,UiConnectionState::Connecting);
            setUiConnectionProgress(&window,UiConnectionState::Connected);
            rc5Ok=rc5Ok&&rc5State(UiConnectionState::Connected,true);
            updateUiConnectionProgress(rc5Track,UiConnectionState::Disconnected);
            rc5Ok=rc5Ok&&rc5State(UiConnectionState::Disconnected,false)&&
                fiveState(UiConnectionState::Connecting,true)&&trackState(UiConnectionState::Connected,true);
            updateUiConnectionProgress(fiveTrack,UiConnectionState::Disconnected);
            setUiConnectionProgress(&window,UiConnectionState::Disconnected);
            logSmoke(rc5Ok?QStringLiteral("INDEPENDENT_RC5_CONNECTION_PROGRESS_PASS"):
                           QStringLiteral("INDEPENDENT_RC5_CONNECTION_PROGRESS_FAIL"));
            ok=ok&&rc5Ok;
        }
        if(!settingsOnly){
            auto *option=window.findChild<QComboBox*>(QStringLiteral("defaultEcuSelection"));
            auto *summary=window.findChild<SummaryTab*>();
            auto *reset=window.findChild<QPushButton*>(QStringLiteral("m_resetECUButton"));
            auto *actuator=window.findChild<QWidget*>(QStringLiteral("actuatorListCard"));
            bool preview=option&&option->count()==5&&summary&&reset&&actuator;
            // Help is selected by field key only, with no live receipt input.
            const QString adaptationHelp=Mems2JRowHelp::text(QStringLiteral("injection_adaptation_us"));
            const QString purgeHelp=Mems2JRowHelp::text(QStringLiteral("purge_requested_percent"));
            bool helpOk=!adaptationHelp.isEmpty()&&purgeHelp.contains(QStringLiteral("100"))&&
                Mems2JRowHelp::text(QStringLiteral("_unknown_2j_help")).isEmpty();
            // The ECU reports two component faults without a single numeric measurement.
            QByteArray faultPacket(14,char(0));
            faultPacket[0]=char(0x61);faultPacket[1]=char(0x19);faultPacket[12]=char(0x44);
            const auto componentBits=Mems2JProtocol::faultComponents(faultPacket);
            const QString coolantFault=Mems2JRowHelp::reportedFault(QStringLiteral("coolant_c"),componentBits);
            const QString ambientFault=Mems2JRowHelp::reportedFault(QStringLiteral("ambient_c"),componentBits);
            QList<MemsStructuredSample::Received2JRow> faultOnly;
            Mems2JRowHelp::appendFaultOnlyRows(faultOnly,componentBits);
            helpOk=helpOk&&!coolantFault.isEmpty()&&!ambientFault.isEmpty()&&
                Mems2JRowHelp::reportedFault(QStringLiteral("oil_c"),componentBits).isEmpty()&&
                Mems2JRowHelp::withFault(QStringLiteral("--"),coolantFault)==coolantFault&&
                faultOnly.size()==1&&faultOnly.constFirst().translationKey==QStringLiteral("ambient_c")&&
                faultOnly.constFirst().received==QStringLiteral("--")&&faultOnly.constFirst().at==0&&
                Mems2JRowHelp::highlight(QStringLiteral("lambda_fault1_present"),QStringLiteral("1"),QStringLiteral("Oui"),false)&&
                !Mems2JRowHelp::highlight(QStringLiteral("lambda_fault1_present"),QStringLiteral("1"),QStringLiteral("Oui"),true)&&
                !Mems2JRowHelp::highlight(QStringLiteral("engine_started"),QStringLiteral("1"),QStringLiteral("Oui"),false)&&
                !Mems2JRowHelp::highlight(QStringLiteral("lambda_fault1_present"),QStringLiteral("--"),QStringLiteral("Oui"),false);
            // Exact coverage of the documented mechanic catalogue in all
            // six distributed languages, with no generic label-only bubbles.
            const QString savedLanguage=I18n::language();
            QHash<QString,QString> frenchHelp;
            for(const QString &language:{QStringLiteral("fr"),QStringLiteral("en"),QStringLiteral("de"),
                                         QStringLiteral("es"),QStringLiteral("it"),QStringLiteral("pt")}){
                const bool loaded=I18n::load(language);
                helpOk=helpOk&&loaded;
                int count=0;
                for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()}){
                    for(int i=0;i<list.count;++i){
                        const auto &field=list.rows[i];
                        const QString key=QString::fromLatin1(field.key);
                        if(!MemsStructuredSample::mechanic2JField(key))continue;
                        const QString tip=Mems2JRowHelp::text(key);
                        const QString label=I18n::mems2JFieldLabel(key,field.label,field.rawLabel);
                        helpOk=helpOk&&!tip.trimmed().isEmpty()&&tip.simplified()!=label.simplified();
                        if(language==QStringLiteral("fr"))frenchHelp.insert(key,tip);
                        else helpOk=helpOk&&frenchHelp.contains(key)&&tip!=frenchHelp.value(key);
                        ++count;
                    }
                }
                // The six T04/T06 monitoring rows already added to the
                // mechanic catalogue must also pass the full six-language
                // help audit. Preserve the exact coverage assertion.
                helpOk=helpOk&&count==191;
                // The documented calibration references are explanatory
                // only and must be identical without any ECU identification.
                const struct {const char *first;const char *second;int low,high,backup;} refs[]={
                    {"map_kpa","map_acquired_kpa",10,940,843},
                    {"intake_c","intake_acquired_c",31,1001,586},
                    {"throttle_deg","throttle_voltage_v",46,891,290},
                    {"battery_v","battery_acquired_v",239,837,558},
                    {"coolant_c","coolant_acquired_c",31,1001,252},
                    {"fuel_temp_c","fuel_acquired_c",31,1001,252},
                    {"oil_c","oil_acquired_c",26,1001,252},
                    {"ambient_c","ambient_acquired_c",31,1001,593}
                };
                for(const auto &ref:refs)for(const char *name:{ref.first,ref.second}){
                    const QString tip=Mems2JRowHelp::text(QString::fromLatin1(name));
                    helpOk=helpOk&&tip.contains(QStringLiteral("ADHME002/ADHME005"))&&
                        tip.contains(QString::number(ref.low))&&tip.contains(QString::number(ref.high))&&
                        tip.contains(QString::number(ref.backup));
                }
                for(const char *name:{"lambda_feedback_percent","lambda_bank1_average_percent"}){
                    const QString tip=Mems2JRowHelp::text(QString::fromLatin1(name));
                    helpOk=helpOk&&tip.contains(QStringLiteral("ADHME002/ADHME005"))&&
                        tip.contains(QStringLiteral("80"))&&tip.contains(QStringLiteral("120"))&&
                        tip.contains(QStringLiteral("60"));
                }
                helpOk=helpOk&&!Mems2JRowHelp::text(QStringLiteral("lambda_bank2_feedback_percent")).contains(QStringLiteral("ADHME002/ADHME005"));
            }
            const bool restored=I18n::load(savedLanguage);
            helpOk=helpOk&&restored&&frenchHelp.size()==191&&
                Mems2JRowHelp::reportedFault(QStringLiteral("coolant_acquired_c"),componentBits)==coolantFault&&
                Mems2JRowHelp::reportedFault(QStringLiteral("ambient_acquired_c"),componentBits)==ambientFault&&
                Mems2JRowHelp::withFault(I18n::text(29000),coolantFault)==coolantFault&&
                Mems2JRowHelp::withFault(QStringLiteral("90 °C"),coolantFault).startsWith(coolantFault)&&
                !Mems2JRowHelp::highlight(QStringLiteral("idle_control_abort_flag"),QStringLiteral("1"),QStringLiteral("Oui"),false)&&
                Mems2JRowHelp::highlight(QStringLiteral("throttle_strategy_state"),QStringLiteral("3"),QStringLiteral("3"),false)&&
                !Mems2JRowHelp::highlight(QStringLiteral("throttle_strategy_state"),QStringLiteral("2"),QStringLiteral("2"),false);
            // A present fault must precede stored low/high reports on the
            // same fixed-width row, without dropping any of the ECU bits.
            QByteArray priorityPacket(28,char(0));
            priorityPacket[0]=char(0x61);priorityPacket[1]=char(0x19);
            priorityPacket[4]=char(0x04);priorityPacket[8]=char(0x04);
            priorityPacket[12]=char(0x04);priorityPacket[26]=char(0x10);
            const auto priorityComponents=Mems2JProtocol::faultComponents(priorityPacket);
            const QString ordered=Mems2JRowHelp::reportedFault(QStringLiteral("coolant_c"),priorityComponents);
            const QStringList orderedParts=ordered.split(QStringLiteral(" ; "));
            const QString bank1=Mems2JRowHelp::reportedFault(QStringLiteral("lambda_feedback_percent"),priorityComponents);
            helpOk=helpOk&&orderedParts.size()==3&&
                orderedParts.value(0)==Mems2JFaultPresentation::label(QString::fromUtf8("Température liquide : présent"))&&
                orderedParts.value(1).contains(I18n::text(297419741))&&
                orderedParts.value(2).contains(I18n::text(297419741))&&
                !bank1.isEmpty()&&
                Mems2JRowHelp::reportedFault(QStringLiteral("lambda_bank1_average_percent"),priorityComponents)==bank1&&
                Mems2JRowHelp::reportedFault(QStringLiteral("lambda_bank1_average_percent"),priorityComponents,false).isEmpty()&&
                Mems2JRowHelp::reportedFault(QStringLiteral("lambda_other_correction_percent"),priorityComponents).isEmpty()&&
                Mems2JRowHelp::text(QStringLiteral("injection_async_count")).contains(QStringLiteral("32767"))&&
                Mems2JRowHelp::text(QStringLiteral("injection_transient_percent")).contains(QStringLiteral("100"))&&
                Mems2JRowHelp::text(QStringLiteral("lambda_sensor_estimated_mv")).contains(QStringLiteral("900"))&&
                !Mems2JRowHelp::highlight(QStringLiteral("lambda_sensor_estimated_mv"),QStringLiteral("4500"),QStringLiteral("1000 mV"),false);
            // Exercise the real SummaryTab renderer with a received partial
            // DTC block, without a numeric coolant or ambient measurement.
            {
                SummaryTab probe;
                probe.update2JData(QVariantMap{},QStringLiteral("MEMS 2J"),false,true);
                const QString ambientTitle=I18n::mems2JFieldLabel(QStringLiteral("ambient_c"));
                const QString purgeTitle=I18n::mems2JFieldLabel(QStringLiteral("purge_requested_percent"));
                auto cell=[&](const QString &title,int col)->QTableWidgetItem*{
                    for(auto *table:probe.findChildren<QTableWidget*>())
                        for(int row=0;row<table->rowCount();++row)
                            if(!table->isRowHidden(row)&&table->item(row,0)&&table->item(row,0)->text()==title)
                                return table->item(row,col);
                    return nullptr;
                };
                const auto *ambientOffline=cell(ambientTitle,1);
                const auto *purgeOffline=cell(purgeTitle,1);
                const QString ambientTip=ambientOffline?ambientOffline->toolTip():QString();
                const QString purgeTip=purgeOffline?purgeOffline->toolTip():QString();
                QVariantMap sample;
                Mems2JProtocol::noteFaultReadSuccess(&sample,faultPacket,false);
                const bool decoded=Mems2JProtocol::decodeMeasurement(0x16,QByteArray::fromHex("61161388"),&sample);
                probe.update2JData(sample,QStringLiteral("MEMS 2J"),true,false);
                const auto *ambientLive=cell(ambientTitle,1);
                const auto *purgeLive=cell(purgeTitle,1);
                const auto *ambientRaw=cell(ambientTitle,2);
                const auto *ambientResult=cell(ambientTitle,3);
                helpOk=helpOk&&decoded&&!ambientTip.isEmpty()&&!purgeTip.isEmpty()&&
                    ambientLive&&purgeLive&&ambientRaw&&ambientResult&&
                    ambientLive->toolTip()==ambientTip&&purgeLive->toolTip()==purgeTip&&
                    ambientRaw->text()==QStringLiteral("--")&&ambientRaw->toolTip().isEmpty()&&
                    ambientResult->text()==ambientFault&&ambientResult->toolTip().isEmpty()&&
                    ambientResult->data(FaultTextPresentation::FaultRole).toBool();
                probe.update2JData(QVariantMap{},QStringLiteral("MEMS 2J"),false,true);
                const auto *offlineAgain=cell(ambientTitle,1);
                const auto *offlineResult=cell(ambientTitle,3);
                helpOk=helpOk&&offlineAgain&&offlineResult&&offlineAgain->toolTip()==ambientTip&&
                    offlineResult->text()==QStringLiteral("--")&&!offlineResult->data(FaultTextPresentation::FaultRole).toBool();

                // Exercise the complementary raw-row renderer independently
                // of a serial port, using the same two real layout containers.
                QWidget rawProbe;
                rawProbe.setObjectName(QStringLiteral("raw"));
                for(const char *id:{"raw_1","raw_2"}){
                    auto *block=new QWidget(&rawProbe);
                    block->setObjectName(QString::fromLatin1(id));
                    new QGridLayout(block);
                }
                auto rawCell=[&](const QString &title,int col)->QLabel*{
                    for(auto *panel:rawProbe.findChildren<QWidget*>(QStringLiteral("structured2JBytes"))){
                        auto *grid=qobject_cast<QGridLayout*>(panel->layout());
                        if(!grid)continue;
                        for(int row=0;row<grid->count()/4;++row){
                            auto *item=grid->itemAtPosition(row,1);
                            auto *name=item?qobject_cast<QLabel*>(item->widget()):nullptr;
                            if(name&&name->text()==title){
                                auto *wanted=grid->itemAtPosition(row,col);
                                return wanted?qobject_cast<QLabel*>(wanted->widget()):nullptr;
                            }
                        }
                    }
                    return nullptr;
                };
                const auto rawTitle=I18n::mems2JAdditionalLabel(QStringLiteral("ambient_c"),QString::fromUtf8("Température extérieure traitée"));
                updateRawData2JBytes(&rawProbe,QVariantMap{},true);
                const auto *offName=rawCell(rawTitle,1);
                const QString rawTip=offName?offName->toolTip():QString();
                updateRawData2JBytes(&rawProbe,sample,false);
                const auto *liveName=rawCell(rawTitle,1);
                const auto *liveRaw=rawCell(rawTitle,2);
                const auto *liveResult=rawCell(rawTitle,3);
                helpOk=helpOk&&!rawTip.isEmpty()&&rawTip==ambientTip&&liveName&&liveRaw&&liveResult&&
                    liveName->toolTip()==rawTip&&liveRaw->text()==QStringLiteral("--")&&
                    liveRaw->toolTip().isEmpty()&&liveResult->toolTip().isEmpty()&&
                    liveResult->text()==ambientFault&&liveResult->property("ecuConfirmedFaultText").toBool();
                QByteArray healthy(28,char(0));healthy[0]=char(0x61);healthy[1]=char(0x19);
                Mems2JProtocol::noteFaultReadSuccess(&sample,healthy,true);
                updateRawData2JBytes(&rawProbe,sample,false);
                const auto *afterName=rawCell(rawTitle,1);
                const auto *afterResult=rawCell(rawTitle,3);
                helpOk=helpOk&&afterName&&afterResult&&afterName->toolTip()==rawTip&&
                    !afterResult->property("ecuConfirmedFaultText").toBool()&&afterResult->text()!=ambientFault;
                // A stored synchronization event is still shown when its
                // reading becomes unavailable, but not coloured as a new
                // qualified ECU observation. A real fresh set bit remains orange.
                const bool syncDecoded=Mems2JProtocol::decodeMeasurement(0x11,QByteArray::fromHex("611104"),&sample);
                const QString syncKey=QStringLiteral("sync_loss_logged");
                const QString syncTitle=I18n::mems2JAdditionalLabel(syncKey,QString::fromUtf8("Perte de synchronisation moteur mémorisée"));
                probe.update2JData(sample,QStringLiteral("MEMS 2J"),false,false);
                updateRawData2JBytes(&rawProbe,sample,false);
                auto *syncSummary=cell(syncTitle,3);
                auto *syncRaw=rawCell(syncTitle,3);
                helpOk=helpOk&&syncDecoded&&syncSummary&&syncRaw&&
                    syncSummary->data(FaultTextPresentation::FaultRole).toBool()&&
                    syncRaw->property("ecuConfirmedFaultText").toBool();
                auto availability=sample.value(QStringLiteral("_measurement_available")).toMap();
                availability.insert(syncKey,false);
                sample.insert(QStringLiteral("_measurement_available"),availability);
                probe.update2JData(sample,QStringLiteral("MEMS 2J"),false,false);
                updateRawData2JBytes(&rawProbe,sample,false);
                syncSummary=cell(syncTitle,3);syncRaw=rawCell(syncTitle,3);
                helpOk=helpOk&&syncSummary&&syncRaw&&
                    syncSummary->text().contains(I18n::text(2974001))&&syncRaw->text().contains(I18n::text(2974001))&&
                    !syncSummary->data(FaultTextPresentation::FaultRole).toBool()&&
                    !syncRaw->property("ecuConfirmedFaultText").toBool();
            }
            preview=preview&&helpOk;
            logSmoke(helpOk?QStringLiteral("SESSION_356_STATIC_HELP_AND_FAULT_WITHOUT_MEASURE_PASS"):
                            QStringLiteral("SESSION_356_STATIC_HELP_AND_FAULT_WITHOUT_MEASURE_FAIL"));
            // Pure policy checks: no port or recording file is opened.
            auto *worker=window.memsInterface();
            worker->set2JAcquisitionNeeds(true,false);
            preview=preview&&worker->acquisitionNeeds2J()==2;
            worker->set2JAcquisitionNeeds(true,true);
            preview=preview&&worker->acquisitionNeeds2J()==1&&worker->supplementaryRam2JRequired();
            // Stopping explicit recording restores the page-only policy.
            worker->set2JAcquisitionNeeds(true,false);
            preview=preview&&worker->acquisitionNeeds2J()==2&&worker->supplementaryRam2JRequired();
            worker->set2JAcquisitionNeeds(false,false);
            preview=preview&&worker->acquisitionNeeds2J()==1;
            worker->set2JAcquisitionNeeds(false,true);
            preview=preview&&worker->acquisitionNeeds2J()==1;
            for(int scope:{int(Mems2JAcquisition::Injection),int(Mems2JAcquisition::Settings),
                           int(Mems2JAcquisition::Errors),int(Mems2JAcquisition::Actuators)}){
                worker->set2JAcquisitionScope(scope,false);
                preview=preview&&worker->acquisitionNeeds2J()==scope;
                worker->set2JAcquisitionScope(scope,true);
                preview=preview&&worker->acquisitionNeeds2J()==Mems2JAcquisition::Full;
            }
            if(auto *mainTabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"))){
                auto *overview=window.findChild<QWidget*>(QStringLiteral("overview_tab"));
                const int old=mainTabs->currentIndex();
                int overviewIndex=-1,otherIndex=-1;
                for(int i=0;i<mainTabs->count();++i){
                    auto *page=mainTabs->widget(i);
                    if(page&&overview&&(page==overview||page->isAncestorOf(overview)))overviewIndex=i;
                    else otherIndex=i;
                }
                preview=preview&&overviewIndex>=0&&otherIndex>=0;
                if(overviewIndex>=0&&otherIndex>=0){
                    mainTabs->setCurrentIndex(otherIndex);
                    mainTabs->setCurrentIndex(overviewIndex);
                    preview=preview&&worker->supplementaryRam2JRequired();
                    mainTabs->setCurrentIndex(otherIndex);
                    preview=preview&&worker->acquisitionNeeds2J()!=Mems2JAcquisition::Overview;
                    // Real installed pages, not an artificial page index.
                    for(const char *name:{"database_tab","usb_cable_diagnostic_tab","other_ecus_tab","ECU"}){
                        auto *target=window.findChild<QWidget*>(QString::fromLatin1(name));
                        int index=-1;
                        for(int i=0;i<mainTabs->count();++i){
                            auto *candidate=mainTabs->widget(i);
                            if(candidate&&target&&(candidate==target||candidate->isAncestorOf(target))){index=i;break;}
                        }
                        preview=preview&&index>=0;
                        if(index>=0){mainTabs->setCurrentIndex(index);
                            preview=preview&&worker->acquisitionNeeds2J()==Mems2JAcquisition::PassivePage;}
                    }
                    auto *workshopSections=window.findChild<QTabWidget*>(QStringLiteral("workshopSections"));
                     preview=preview&&workshopSections&&mainTabs->count()>9;
                     if(workshopSections&&mainTabs->count()>9){
                         const int previousSection=workshopSections->currentIndex();
                         mainTabs->setCurrentIndex(9);
                         workshopSections->setCurrentIndex(0);
                         preview=preview&&worker->acquisitionNeeds2J()==Mems2JAcquisition::Workshop;
                         workshopSections->setCurrentIndex(1);
                         preview=preview&&worker->acquisitionNeeds2J()==Mems2JAcquisition::PassivePage;
                         workshopSections->setCurrentIndex(previousSection);
                     }
                     auto *test2J=window.findChild<QWidget*>(QStringLiteral("mems2j_test_tab"));
                    int testIndex=-1;
                    for(int i=0;i<mainTabs->count();++i){auto *candidate=mainTabs->widget(i);
                        if(candidate&&test2J&&(candidate==test2J||candidate->isAncestorOf(test2J))){testIndex=i;break;}}
                    preview=preview&&testIndex>=0;
                    auto *connectionSections=window.findChild<QTabWidget*>(QStringLiteral("connection_tests_tab"));
                     preview=preview&&connectionSections&&testIndex==mainTabs->count()-1;
                     if(testIndex>=0&&connectionSections){
                         const int previous=connectionSections->currentIndex();
                         mainTabs->setCurrentIndex(testIndex);
                         connectionSections->setCurrentIndex(0);
                         preview=preview&&worker->acquisitionNeeds2J()==Mems2JAcquisition::PassivePage;
                         connectionSections->setCurrentIndex(1);
                         preview=preview&&worker->acquisitionNeeds2J()==Mems2JAcquisition::ConnectionTest;
                         connectionSections->setCurrentIndex(previous);
                     }
                    auto *workshopPanel=window.findChild<DiagnosticPanel*>();
                    int workshopIndex=-1;
                    for(int i=0;i<mainTabs->count();++i){auto *candidate=mainTabs->widget(i);
                        if(candidate&&workshopPanel&&(candidate==workshopPanel||candidate->isAncestorOf(workshopPanel))){workshopIndex=i;break;}}
                    preview=preview&&workshopIndex>=0;
                    if(workshopIndex>=0){
                        mainTabs->setCurrentIndex(workshopIndex);
                        preview=preview&&worker->acquisitionNeeds2J()==Mems2JAcquisition::Workshop&&worker->supplementaryRam2JRequired();
                    }
                    mainTabs->setCurrentIndex(old);
                }
            }else preview=false;
            {
                DiagnosticPanel workshop;
                QVariantMap sample;
                Mems2JProtocol::decodeMeasurement(0x0C,QByteArray::fromHex("610c0000000003e8000007d000000000000003e80000"),&sample);
                Mems2JProtocol::decodeMeasurement(0x0B,QByteArray::fromHex("610b03e807d0000000000000000000"),&sample);
                Mems2JProtocol::decodeMeasurement(0x14,QByteArray::fromHex("611408"),&sample);
                Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("610900c8"),&sample);
                Mems2JProtocol::decodeMeasurement(0x11,QByteArray::fromHex("611101"),&sample);
                workshop.update2JData(sample,{},QStringLiteral("MEMS 2J"));
                const auto report=workshop.structuredDiagnosticReport();
                preview=preview&&report.contains(QStringLiteral("n=4 | min [3]=0.000 ms | max [2]=2.000 ms | Δ=2.000 ms"))&&
                    report.contains(QStringLiteral("n=2 | min [1]=2.000 ms | max [2]=4.000 ms | Δ=2.000 ms"));
                Mems2JProtocol::decodeMeasurement(0x14,QByteArray::fromHex("611400"),&sample);
                workshop.update2JData(sample,{},QStringLiteral("MEMS 2J"));
                const auto after=workshop.structuredDiagnosticReport();
                preview=preview&&after.contains(QRegularExpression(QStringLiteral("\\d{2}:\\d{2}:\\d{2}\\.\\d{3}")));
                workshop.endNaSession();
                preview=preview&&workshop.structuredDiagnosticReport().isEmpty();
            }
            int starts=0;
            const auto trace=QObject::connect(&window,&MainWindow::requestToStartPolling,&window,[&](){++starts;});
            if(preview)for(const char *selection:{"1.3","1.6","1.9","2J","3","1.9"}){
                const QString id=QString::fromLatin1(selection);
                preview=window.showOfflineEcuPresentation(id)&&preview;
                const bool structured=id==QStringLiteral("2J")||id==QStringLiteral("3");
                auto *ramButton=window.findChild<QPushButton*>(QStringLiteral("injectionRamTestButton"));
                auto *ramWarning=window.findChild<QLabel*>(QStringLiteral("injectionRamTestWarning"));
                auto *ramFolder=window.findChild<QPushButton*>(QStringLiteral("injectionTestFolderButton"));
                preview=preview&&ramButton&&ramWarning&&ramFolder&&
                    ramButton->isHidden()!=(id==QStringLiteral("1.6"))&&
                    ramWarning->isHidden()!=(id==QStringLiteral("1.6"));
                // Exercise every grouped workshop action in every offline family.
                auto *workshopView=dynamic_cast<WorkshopTestPage*>(window.findChild<QWidget*>(QStringLiteral("workshop_tests_page")));
                preview=preview&&workshopView;
                if(workshopView){
                    workshopView->refresh();
                    auto *captureTabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
                    auto *captureSections=window.findChild<QTabWidget*>(QStringLiteral("workshopSections"));
                    const int capturePriorTab=captureTabs?captureTabs->currentIndex():-1;
                    const int capturePriorSection=captureSections?captureSections->currentIndex():-1;
                    const QSize capturePriorSize=window.size();
                    const bool captureRequested=id==QStringLiteral("2J");
                    const bool capture=captureRequested&&captureTabs&&captureSections;
                    if(captureRequested&&!capture){logSmoke(QStringLiteral("WORKSHOP_CAPTURE_NAVIGATION_MISSING"));preview=false;}
                    if(capture){
                        captureTabs->setCurrentIndex(9);captureSections->setCurrentIndex(0);
                        window.resize(1024,768);QCoreApplication::processEvents();workshopView->refresh();QCoreApplication::processEvents();
                        // Windows limits the client area on the 1024x768 display
                        // to the work area (749 px high on the hosted runner).
                        // Validate the real compact viewport, not the requested size.
                        const QSize actual=window.size();
                        const bool geometry=workshopView->isVisibleTo(&window)&&
                            actual.width()>0&&actual.width()<=1024&&actual.height()>0&&actual.height()<=768&&
                            workshopView->width()>0&&workshopView->height()>0;
                        // Never short-circuit directory creation after a prior check.
                        const bool folder=QDir().mkpath(QStringLiteral("session398-workshop-visual"));
                        logSmoke(QStringLiteral("SESSION_398_WORKSHOP_CAPTURE requested=1024x768 actual=%1x%2 geometry=%3 folder=%4")
                            .arg(actual.width()).arg(actual.height()).arg(geometry).arg(folder));
                        preview=geometry&&folder&&preview;
                        // The original defect accumulated at each 500 ms refresh.
                        // Exercise actual timer callbacks, not just one screenshot.
                        QEventLoop workshopRefreshLoop;
                        QTimer::singleShot(1700,&workshopRefreshLoop,&QEventLoop::quit);
                        workshopRefreshLoop.exec();
                        const bool stable=window.size()==actual;
                        logSmoke(QStringLiteral("SESSION_400_WORKSHOP_REFRESH_GEOMETRY_%1").arg(stable?QStringLiteral("PASS"):QStringLiteral("FAIL")));
                        preview=stable&&preview;
                    }
                    const auto group=structured?id:QStringLiteral("legacy");
                    const auto catalogue=DiagnosticPanel::workshopCatalog(group);
                    for(const char *language:{"fr","en","de","it","es","pt","nl","ja"}){
                        for(int i=0;i<catalogue.size();++i){
                            const auto excerpt=WorkshopTestPage::helpExcerpt(group,i,QString::fromLatin1(language));
                            if(excerpt.isEmpty()||!excerpt.contains(QStringLiteral("<p"))){
                                logSmoke(QStringLiteral("WORKSHOP_HELP_MISSING %1 %2 %3").arg(group).arg(i).arg(QString::fromLatin1(language)));
                                preview=false;
                            }
                        }
                    }
                    auto *report=workshopView->findChild<QPushButton*>(QStringLiteral("workshopReport"));
                    preview=preview&&report&&!report->isEnabled();
                    int seen=0;
                    for(int i=0;i<catalogue.size();++i){
                        auto *run=workshopView->findChild<QPushButton*>(QStringLiteral("workshopRun_%1").arg(i));
                        auto *help=workshopView->findChild<QPushButton*>(QStringLiteral("workshopHelp_%1").arg(i));
                        auto *result=workshopView->findChild<QPushButton*>(QStringLiteral("workshopResult_%1").arg(i));
                        auto *led=workshopView->findChild<QLedIndicator*>(QStringLiteral("workshopLed_%1").arg(i));
                        auto *status=workshopView->findChild<QLabel*>(QStringLiteral("workshopStatus_%1").arg(i));
                        auto *card=workshopView->findChild<QWidget*>(QStringLiteral("workshopCard_%1").arg(WorkshopTestPage::category(group,i)));
                        preview=preview&&run&&help&&result&&card;
                        if(run&&help&&result&&card){
                            ++seen;
                            preview=preview&&!run->isEnabled()&&!result->isEnabled()&&help->isEnabled()&&
                                run->property("workshopIndex").toInt()==i&&card->isAncestorOf(run)&&
                                run->text().startsWith(QStringLiteral("▶ "))&&run->text().size()>2&&
                                run->toolTip().isEmpty()&&help->toolTip().isEmpty()&&
                                help->property("helpBubbleNoIcon").toBool()&&
                                led&&status&&!status->text().isEmpty()&&!led->isChecked()&&
                                !led->isEnabled()&&led->testAttribute(Qt::WA_TransparentForMouseEvents)&&result->isHidden();
                        }
                    }
                    preview=preview&&seen==catalogue.size()&&
                        !workshopView->findChild<QPushButton*>(QStringLiteral("workshopRun_%1").arg(catalogue.size()));
                    auto *groups=workshopView->findChild<QWidget*>(QStringLiteral("workshopGroups"));
                    auto *tests=workshopView->findChild<QScrollArea*>(QStringLiteral("workshopCardsScroll"));
                    auto *legend=workshopView->findChild<QWidget*>(QStringLiteral("workshopLegend"));
                    preview=preview&&groups&&tests&&legend&&!tests->isAncestorOf(groups)&&
                        !workshopView->findChild<QPushButton*>(QStringLiteral("workshopBackToGroups"));
                    if(groups&&tests&&legend){
                        QCoreApplication::processEvents();
                        auto *legendGrid=qobject_cast<QGridLayout*>(legend->layout());
                        preview=preview&&legendGrid&&legendGrid->count()==5&&legendGrid->rowCount()==1;
                        const auto fitsHorizontally=[&window](QWidget *child,QWidget *bounds){
                            if(!child||!bounds||child->width()<=0)return false;
                            const int left=child->mapTo(&window,QPoint(0,0)).x();
                            const int right=left+child->width();
                            const int boundLeft=bounds->mapTo(&window,QPoint(0,0)).x();
                            return left>=qMax(0,boundLeft)&&right<=qMin(window.width(),boundLeft+bounds->width());
                        };
                        QSize groupSize;
                        int selectedCount=0;
                        for(auto *button:groups->findChildren<QPushButton*>()){
                            if(groupSize.isEmpty())groupSize=button->size();
                            preview=preview&&button->size()==groupSize;
                            if(capture)preview=fitsHorizontally(button,groups)&&preview;
                            if(button->isChecked())++selectedCount;
                        }
                        preview=preview&&selectedCount==1;
                        if(capture){
                            for(int state=0;state<5;++state)
                                preview=fitsHorizontally(legend->findChild<QWidget*>(QStringLiteral("workshopLegend_%1").arg(state)),legend)&&preview;
                            preview=fitsHorizontally(report,workshopView)&&preview;
                            preview=tests->verticalScrollBarPolicy()==Qt::ScrollBarAsNeeded&&preview;
                            QCoreApplication::processEvents();
                            const bool saved=window.grab().save(QStringLiteral("session398-workshop-visual/2J-groupes-1024x768.png"),"PNG");
                            logSmoke(QStringLiteral("SESSION_398_WORKSHOP_OVERVIEW_CAPTURE %1").arg(saved?QStringLiteral("PASS"):QStringLiteral("FAIL")));
                            preview=saved&&preview;
                        }
                        for(int cat=1;cat<WorkshopTestPage::categoryLabels().size();++cat){
                            bool expected=false;
                            for(int i=0;i<catalogue.size();++i)expected=expected||WorkshopTestPage::category(group,i)==cat;
                            auto *button=workshopView->findChild<QPushButton*>(QStringLiteral("workshopGroup_%1").arg(cat));
                            auto *card=workshopView->findChild<QWidget*>(QStringLiteral("workshopCard_%1").arg(cat));
                            preview=preview&&(bool(button)==expected)&&(bool(card)==expected);
                            if(button&&card){
                                int count=0;
                                for(int i=0;i<catalogue.size();++i)if(WorkshopTestPage::category(group,i)==cat)++count;
                                preview=preview&&button->property("workshopTestCount").toInt()==count&&!button->icon().isNull()&&button->toolTip().isEmpty();
                                button->click();
                                preview=preview&&button->isChecked()&&!card->isHidden()&&!groups->isHidden()&&!tests->isHidden();
                                if(capture){
                                    QCoreApplication::processEvents();
                                    for(int index=0;index<catalogue.size();++index){
                                        if(WorkshopTestPage::category(group,index)!=cat)continue;
                                        auto *run=workshopView->findChild<QPushButton*>(QStringLiteral("workshopRun_%1").arg(index));
                                        auto *help=workshopView->findChild<QPushButton*>(QStringLiteral("workshopHelp_%1").arg(index));
                                        preview=fitsHorizontally(run,tests->viewport())&&fitsHorizontally(help,tests->viewport())&&preview;
                                    }
                                    const bool saved=window.grab().save(QStringLiteral("session398-workshop-visual/2J-groupe-%1-1024x768.png").arg(cat),"PNG");
                                    logSmoke(QStringLiteral("SESSION_398_WORKSHOP_GROUP_%1_CAPTURE %2").arg(cat).arg(saved?QStringLiteral("PASS"):QStringLiteral("FAIL")));
                                    preview=saved&&preview;
                                }
                                for(int other=1;other<WorkshopTestPage::categoryLabels().size();++other){
                                    if(other==cat)continue;
                                    auto *otherCard=workshopView->findChild<QWidget*>(QStringLiteral("workshopCard_%1").arg(other));
                                    preview=preview&&(!otherCard||otherCard->isHidden());
                                }
                                for(auto *otherButton:groups->findChildren<QPushButton*>())
                                    preview=preview&&(otherButton->isChecked()==(otherButton==button));
                            }
                        }
                    }
                    if(capture){
                        const auto compactSize=window.size();
                        const auto priorState=window.windowState();
                        window.showMaximized();QCoreApplication::processEvents();workshopView->refresh();QCoreApplication::processEvents();
                        const auto maximizedSize=window.size();
                        QEventLoop workshopMaximizedLoop;
                        QTimer::singleShot(1700,&workshopMaximizedLoop,&QEventLoop::quit);
                        workshopMaximizedLoop.exec();
                        bool maxFits=window.size()==maximizedSize;
                        if(groups)for(auto *button:groups->findChildren<QPushButton*>()){
                            const int left=button->mapTo(&window,QPoint(0,0)).x();
                            maxFits=maxFits&&left>=0&&left+button->width()<=window.width();
                        }
                        else maxFits=false;
                        logSmoke(QStringLiteral("SESSION_400_WORKSHOP_MAXIMIZED_GEOMETRY_%1").arg(maxFits?QStringLiteral("PASS"):QStringLiteral("FAIL")));
                        preview=maxFits&&preview;
                        window.setWindowState(priorState);window.resize(compactSize);QCoreApplication::processEvents();
                        captureSections->setCurrentIndex(capturePriorSection);captureTabs->setCurrentIndex(capturePriorTab);
                        window.resize(capturePriorSize);QCoreApplication::processEvents();
                    }
                }
                // Both lambda cards use the nominal sensor estimate only for 2J.
                for(const char *name:{"m_lambda_voltage","e_lambda"}){
                    auto *g=window.findChild<QObject*>(QString::fromLatin1(name));
                    preview=preview&&g;
                    if(!g)continue;
                    if(id==QStringLiteral("2J")){
                        preview=preview&&g->property("sessionGaugeMin").toDouble()==0.0&&
                            g->property("sessionGaugeMax").toDouble()==1000.0&&
                            g->property("sessionGaugeTitle").toString()==I18n::text(297416302)&&
                            g->property("session220Unavailable").toBool()&&
                            !g->property("sessionCorrectionValue").isValid();
                    }else preview=preview&&!g->property("sessionGaugeMax").isValid()&&
                        !g->property("sessionCorrectionValue").isValid();
                }
                // All eleven overview dials and the status card share one title size.
                auto *overviewStatus=window.findChild<QWidget*>(QStringLiteral("overviewSystemCard"));
                int sharedHeadings=0;
                for(auto *card:window.findChildren<QWidget*>()){
                    if(!card->objectName().startsWith(QStringLiteral("overviewGauge_")))continue;
                    ++sharedHeadings;
                    preview=preview&&overviewStatus&&card->property("sessionGaugeHeadingSize").isValid()&&
                        card->property("sessionGaugeHeadingSize")==overviewStatus->property("sessionGaugeHeadingSize");
                }
                preview=preview&&sharedHeadings==11;
                // Only 2J Aperçu reuses the advance card for calculated injection.
                auto *overviewGauge=window.findChild<QObject*>(QStringLiteral("m_ignition_advance"));
                auto *settingsAdvance=window.findChild<QObject*>(QStringLiteral("e_ignition_advance"));
                preview=preview&&overviewGauge&&settingsAdvance;
                if(overviewGauge&&settingsAdvance){
                    const bool injection=id==QStringLiteral("2J");
                    preview=preview&&(overviewGauge->property("session219Unit").toString()==QStringLiteral("ms"))==injection&&
                        settingsAdvance->property("session219Unit").toString()!=QStringLiteral("ms");
                    if(injection)preview=preview&&
                        overviewGauge->property("sessionGaugeTitle").toString()==I18n::text(297416301)&&
                        overviewGauge->property("sessionGaugeMin").toDouble()==0.0&&
                        overviewGauge->property("sessionGaugeMax").toDouble()==20.0&&
                        overviewGauge->property("session220Unavailable").toBool()&&
                        !overviewGauge->property("sessionCorrectionValue").isValid();
                    else preview=preview&&!overviewGauge->property("sessionGaugeTitle").isValid()&&
                        !overviewGauge->property("sessionGaugeMax").isValid();
                }
                preview=preview&&window.isEcuDisconnected()&&!window.memsInterface()->isConnected()&&
                    window.property("offlineEcuPresentation").toString()==id&&
                    !window.property("session221DisplayConnected").toBool()&&!reset->isEnabled()&&
                    actuator->isHidden()==(id==QStringLiteral("3"))&&starts==0;
                auto *discrete=window.findChild<QWidget*>(QStringLiteral("actuatorDiscrete2JControls"));
                auto *legacy=window.findChild<QWidget*>(QStringLiteral("layoutWidget_4"));
                auto *idleMonitor=window.findChild<QWidget*>(QStringLiteral("actuator2JIdleMonitor"));
                auto *gaugeCard=window.findChild<QWidget*>(QStringLiteral("actuatorGaugeTestCard"));
                auto *tachCard=window.findChild<QWidget*>(QStringLiteral("actuatorRevCounterTestCard"));
                const bool preview2J=id==QStringLiteral("2J");
                preview=preview&&idleMonitor&&gaugeCard&&tachCard&&idleMonitor->isHidden()!=preview2J&&
                    gaugeCard->isHidden()==preview2J&&tachCard->isHidden()==preview2J;
                // Real 2J control pages, with restoration of the legacy layout.
                {
                    auto *top=window.findChild<QWidget*>(QStringLiteral("errorsStored"));
                    auto *bottom=window.findChild<QWidget*>(QStringLiteral("errorsLive"));
                    auto *right=window.findChild<QWidget*>(QStringLiteral("actuatorIacCard"));
                    auto *stepper=window.findChild<QWidget*>(QStringLiteral("actuatorStepperControls"));
                    auto *instruments=window.findChild<QLayout*>(QStringLiteral("actuatorInstrumentLayout"));
                    auto *el=top?qobject_cast<QVBoxLayout*>(top->parentWidget()->layout()):nullptr;
                    auto *rl=right?qobject_cast<QVBoxLayout*>(right->layout()):nullptr;
                    auto *idle=qobject_cast<QScrollArea*>(idleMonitor);
                    auto *supplement=window.findChild<QScrollArea*>(QStringLiteral("errors2JSupplementScroll"));
                    auto *groups=window.findChild<QScrollArea*>(QStringLiteral("errors2JGroups"));
                    bool fit=el&&rl&&top&&bottom&&stepper&&instruments&&idle&&supplement&&groups;
                    if(fit){
                        fit=el->stretch(el->indexOf(top))==(preview2J?2:7)&&
                            el->stretch(el->indexOf(bottom))==(preview2J?3:5)&&
                            rl->stretch(rl->indexOf(instruments))==(preview2J?0:1)&&
                            stepper->sizePolicy().verticalPolicy()==(preview2J?QSizePolicy::Fixed:QSizePolicy::Preferred);
                        for(auto *scroll:{idle,supplement,groups})
                            fit=fit&&scroll->verticalScrollBarPolicy()==(preview2J?Qt::ScrollBarAsNeeded:Qt::ScrollBarAlwaysOff);
                    }
                    if(preview2J&&fit){
                        auto *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
                        const int previous=tabs?tabs->currentIndex():-1;
                        const QSize oldSize=window.size();
                        for(const char *name:{"actuators","errors"}){
                            auto *page=window.findChild<QWidget*>(QString::fromLatin1(name));
                            int index=-1;
                            if(tabs)for(int i=0;i<tabs->count();++i)
                                if(actualPage(tabs->widget(i))==page){index=i;break;}
                            if(index<0){fit=false;continue;}
                            tabs->setCurrentIndex(index);
                            for(const QSize size:{QSize(1024,768),QSize(1649,928)}){
                                window.resize(size);QCoreApplication::processEvents();
                                auto *outer=qobject_cast<QScrollArea*>(tabs->widget(index));
                                const bool act=QString::fromLatin1(name)==QStringLiteral("actuators");
                                const QString tag=QStringLiteral("2J_LAYOUT %1 requested=%2x%3 actual=%4x%5")
                                    .arg(QString::fromLatin1(name)).arg(size.width()).arg(size.height()).arg(window.width()).arg(window.height());
                                auto require=[&](bool passed,const QString &what){
                                    logSmoke(tag+QStringLiteral(" ")+what+(passed?QStringLiteral(" PASS"):QStringLiteral(" FAIL")));
                                    fit=passed&&fit;
                                };
                                require(outer&&outer->verticalScrollBarPolicy()==(act?Qt::ScrollBarAsNeeded:Qt::ScrollBarAlwaysOff),QStringLiteral("outer policy"));
                                if(act){
                                    const int gap=idle->geometry().top()-stepper->geometry().bottom()-1;
                                    require(gap>=0&&gap<=24,QStringLiteral("IAC gap=%1").arg(gap));
                                }else {
                                    // Reproduce received DTCs, not just empty offline labels.
                                    QByteArray packet(28,char(0));packet[0]=char(0x61);packet[1]=char(0x19);
                                    packet[4]=char(0x02);packet[5]=char(0x05);packet[8]=char(0x18);
                                    packet[12]=char(0x1a);packet[13]=char(0x05);
                                    QVariantMap values;Mems2JProtocol::noteFaultReadSuccess(&values,packet,true);
                                    updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),Mems2JProtocol::decodeFaults(packet),true,true,&values);
                                    QCoreApplication::processEvents();
                                    auto *system=window.findChild<QWidget*>(QStringLiteral("errors2JSystemState"));
                                    auto *footer=window.findChild<QWidget*>(QStringLiteral("errorsReceivedDetails"));
                                    auto *clear=window.findChild<QPushButton*>(QStringLiteral("m_clearFaultsButton"));
                                    auto *clearLive=window.findChild<QPushButton*>(QStringLiteral("m_clearRecordedAnomalies"));
                                    const auto contained=[&](QWidget *w){
                                        return outer&&w&&w->isVisibleTo(&window)&&outer->viewport()->rect().contains(
                                            QRect(w->mapTo(outer->viewport(),QPoint(0,0)),w->size()));
                                    };
                                    require(outer&&outer->verticalScrollBar()->maximum()==0,QStringLiteral("outer scroll=%1").arg(outer?outer->verticalScrollBar()->maximum():-1));
                                    require(bottom->geometry().top()>top->geometry().bottom(),QStringLiteral("card separation"));
                                    for(auto *w:{top,bottom,system,footer,static_cast<QWidget*>(clear),static_cast<QWidget*>(clearLive)}){
                                        const QRect rr=w&&outer?QRect(w->mapTo(outer->viewport(),QPoint(0,0)),w->size()):QRect();
                                        require(contained(w),QStringLiteral("%1 rect=%2,%3 %4x%5 viewport=%6x%7")
                                            .arg(w?w->objectName():QStringLiteral("missing")).arg(rr.x()).arg(rr.y()).arg(rr.width()).arg(rr.height())
                                            .arg(outer?outer->viewport()->width():-1).arg(outer?outer->viewport()->height():-1));
                                    }
                                    require(groups->width()>=supplement->width()*2/3,QStringLiteral("DTC width=%1 supplement width=%2").arg(groups->width()).arg(supplement->width()));
                                    const int saved=supplement->verticalScrollBar()->maximum()/2;
                                    supplement->verticalScrollBar()->setValue(saved);
                                    Mems2JProtocol::noteFaultReadSuccess(&values,packet,true);
                                    updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},true,true,&values);
                                    QCoreApplication::processEvents();
                                    require(supplement->verticalScrollBar()->value()==saved,QStringLiteral("scroll anchor %1 -> %2").arg(saved).arg(supplement->verticalScrollBar()->value()));
                                    QVariantMap empty;
                                    updateErrorStructuredFaults(&window,QStringLiteral("MEMS 2J"),{},false,false,&empty,true);
                                }
                                auto *area=act?idle:groups;
                                auto *last=window.findChild<QLabel*>(act?QStringLiteral("idle2JValue_idle_learned_base_steps"):QStringLiteral("errors2JGroupLabel5"));
                                if(last){
                                    area->ensureWidgetVisible(last,0,0);
                                    const QRect rect(last->mapTo(area->viewport(),QPoint(0,0)),last->size());
                                    require(rect.top()>=0&&rect.bottom()<area->viewport()->height(),QStringLiteral("last row %1 top=%2 bottom=%3 viewport=%4").arg(last->objectName()).arg(rect.top()).arg(rect.bottom()).arg(area->viewport()->height()));
                                }else require(false,QStringLiteral("missing last row"));
                            }
                        }
                        if(tabs&&previous>=0)tabs->setCurrentIndex(previous);
                        window.resize(oldSize);QCoreApplication::processEvents();
                    }
                    logSmoke(fit?QStringLiteral("2J_CONTROL_LAYOUT_PASS"):QStringLiteral("2J_CONTROL_LAYOUT_FAIL"));
                    preview=preview&&fit;
                }
                if(preview2J){
                    auto *adjust=window.findChild<QWidget*>(QStringLiteral("settingsAdjust"));
                    preview=preview&&adjust&&!adjust->isHidden();
                    for(const char *name:{"m_fuel_trim_plusButton","m_fuel_trim_minusButton",
                        "m_idle_decay_plusButton","m_idle_decay_minusButton",
                        "m_idle_speed_plusButton","m_idle_speed_minusButton",
                        "m_ignition_advance_plusButton","m_ignition_advance_minusButton",
                        "m_saveAdjustmentsButton","m_resetAdjustmentsButton","m_resetECUButton"}){
                        auto *button=adjust?adjust->findChild<QPushButton*>(QString::fromLatin1(name)):nullptr;
                        const bool present=button&&!button->isHidden()&&!button->isEnabled();
                        logSmoke(QStringLiteral("2J_OFFLINE_SETTINGS %1 %2").arg(QString::fromLatin1(name),
                            present?QStringLiteral("PASS"):QStringLiteral("FAIL")));
                        preview=preview&&present;
                    }
                    for(const char *name:{"emi_idledecay","e_IdleDecay_lcd"}){
                        auto *widget=adjust?adjust->findChild<QWidget*>(QString::fromLatin1(name)):nullptr;
                        preview=preview&&widget&&!widget->isHidden();
                    }
                    for(const auto *key:{"idle_test_phase","idle_learning_phase","idle_learning_authorized","iac_monitor_pass_signal","iac_monitor_abort_signal","iac_monitor_phase","idle_learned_base_steps"}){
                        const auto *v=window.findChild<QLabel*>(QStringLiteral("idle2JValue_")+QString::fromLatin1(key));
                        const auto *l=window.findChild<QLabel*>(QStringLiteral("idle2JLabel_")+QString::fromLatin1(key));
                        preview=preview&&v&&v->text()==QStringLiteral("--")&&l&&!l->toolTip().isEmpty();
                    }
                }
                preview=preview&&discrete&&legacy&&discrete->isHidden()!=preview2J;
                if(id==QStringLiteral("2J")&&discrete&&legacy){
                    const auto buttons=discrete->findChildren<QPushButton*>();
                    preview=preview&&legacy->isHidden()&&buttons.size()==29;
                    auto *purgeDuty=discrete->findChild<QWidget*>(QStringLiteral("actuator2JPurgeDuty"));
                    const int controlHeight=buttons.isEmpty()?0:buttons.constFirst()->height();
                    bool uniform=controlHeight>=28&&purgeDuty&&purgeDuty->height()==controlHeight&&
                        purgeDuty->minimumHeight()==controlHeight&&purgeDuty->maximumHeight()==controlHeight;
                    for(auto *button:buttons)
                        uniform=uniform&&button->height()==controlHeight&&
                            button->minimumHeight()==controlHeight&&button->maximumHeight()==controlHeight;
                    logSmoke(uniform?QStringLiteral("2J_ACTUATOR_EQUAL_HEIGHT_PASS"):QStringLiteral("2J_ACTUATOR_EQUAL_HEIGHT_FAIL"));
                    preview=preview&&uniform;
                    int commandButtons=0,placeholderButtons=0;
                    for(auto *button:buttons){
                        preview=preview&&!button->isEnabled();
                        if(button->property("discreteAction").isValid())++commandButtons;
                        else ++placeholderButtons;
                    }
                    preview=preview&&commandButtons==29&&placeholderButtons==0;
                    // Exercise the real existing result signal and label offline:
                    // no serial operation, no ECU activation, no new widget.
                    auto *resultLabel=discrete->findChild<QLabel*>(QStringLiteral("actuatorDiscrete2JResult"));
                    auto *resultWorker=window.memsInterface();
                    bool coilUi=resultLabel&&resultWorker;
                    if(coilUi){
                        const QString savedText=resultLabel->text(),savedLanguage=I18n::language();
                        const auto savedToken=discrete->property("discreteToken"),savedId=discrete->property("discreteId"),
                            savedLog=discrete->property("discreteLogPath"),savedRecovery=discrete->property("discreteRecovery");
                        const auto deliver=[&](int routine,const QVariantMap &report){
                            discrete->setProperty("discreteToken",QVariant::fromValue<qulonglong>(123456));
                            discrete->setProperty("discreteId",routine);
                            discrete->setProperty("discreteLogPath",QVariant());
                            resultWorker->discrete2JTestFinished(123456,routine,report);
                            QCoreApplication::processEvents();
                            return resultLabel->text();
                        };
                        const QVariantMap ack{{QStringLiteral("acknowledged"),true}};
                        for(const QString &language:{QStringLiteral("fr"),QStringLiteral("en"),QStringLiteral("de"),
                            QStringLiteral("it"),QStringLiteral("es"),QStringLiteral("pt"),QStringLiteral("nl"),QStringLiteral("ja")}){
                            coilUi=I18n::load(language)&&coilUi;
                            QVariantMap report{{QStringLiteral("start"),ack},{QStringLiteral("coil_charge_raw"),77}};
                            QVariantMap read{{QStringLiteral("read_state"),QStringLiteral("received")},
                                {QStringLiteral("charge_testbook_us"),200}};
                            report.insert(QStringLiteral("coil_testbook_result"),read);
                            const auto valid=deliver(0xc1,report);
                            coilUi=coilUi&&valid.contains(QStringLiteral("200 µs"))&&!valid.contains(QStringLiteral("77"));
                            read.insert(QStringLiteral("charge_testbook_us"),0);
                            report.insert(QStringLiteral("coil_testbook_result"),read);
                            coilUi=coilUi&&deliver(0xc1,report).contains(QStringLiteral("0 µs"));
                            read.insert(QStringLiteral("read_state"),QStringLiteral("refused"));
                            report.insert(QStringLiteral("coil_testbook_result"),read);
                            const auto refused=deliver(0xc1,report);
                            coilUi=coilUi&&!refused.contains(QStringLiteral("µs"))&&refused.contains(QStringLiteral("77"));
                            read.insert(QStringLiteral("read_state"),QStringLiteral("received"));
                            report.insert(QStringLiteral("coil_testbook_result"),read);
                            report.insert(QStringLiteral("interrupted"),true);
                            coilUi=coilUi&&!deliver(0xc1,report).contains(QStringLiteral("µs"));
                            report.remove(QStringLiteral("interrupted"));
                            coilUi=coilUi&&!deliver(0xc2,report).contains(QStringLiteral("µs"));
                        }
                        coilUi=I18n::load(savedLanguage)&&coilUi;
                        discrete->setProperty("discreteToken",savedToken);discrete->setProperty("discreteId",savedId);
                        discrete->setProperty("discreteLogPath",savedLog);discrete->setProperty("discreteRecovery",savedRecovery);
                        resultLabel->setText(savedText);
                    }
                    logSmoke(coilUi?QStringLiteral("2J_TESTBOOK_C1_RESULT_UI_PASS"):QStringLiteral("2J_TESTBOOK_C1_RESULT_UI_FAIL"));
                    preview=preview&&coilUi;
                    for(const char *name:{"actuator2JInjectorPlaceholder","actuator2JCoilPlaceholder",
                                          "actuator2JResetPlaceholder"}){
                        const auto matches=discrete->findChildren<QPushButton*>(QString::fromLatin1(name));
                        preview=preview&&matches.size()==1;
                        if(matches.size()==1){
                            const auto *button=matches.constFirst();
                            preview=preview&&!button->isHidden()&&!button->isEnabled()&&
                                button->property("discreteAction").toInt()==3&&
                                button->property("discreteId").isValid();
                        }
                    }
                    for(const auto *name:{"m_moveIACButton","m_IACMinusButton","m_IACPlusButton",
                                          "m_testIgnitionCoilButton","m_testFuelInjectorButton"}){
                        auto *button=window.findChild<QPushButton*>(QString::fromLatin1(name));
                        preview=preview&&button&&!button->isEnabled();
                    }
                }
                if(structured){
                    int rows=0;
                    for(auto *table:summary->findChildren<QTableWidget*>())
                        for(int row=0;row<table->rowCount();++row)if(!table->isRowHidden(row)){
                            ++rows;
                            auto *item=table->item(row,2);
                            preview=preview&&item&&item->text()==QStringLiteral("--");
                        }
                    const int expected=id==QStringLiteral("2J")?
                        MemsStructuredSample::mechanic2JBaseFields().size()+MemsStructuredSample::catalogue2JDisplayRows(false).size():
                        MemsStructuredDisplay::fields(true).count;
                    preview=preview&&rows==expected;
                    if(id==QStringLiteral("2J")){
                        auto *raw=window.findChild<QWidget*>(QStringLiteral("raw"));
                        auto *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
                        const int previous=tabs?tabs->currentIndex():-1;
                        const QSize previousSize=window.size();
                        int rawIndex=-1;
                        if(tabs)for(int i=0;i<tabs->count();++i)
                            if(actualPage(tabs->widget(i))==raw){rawIndex=i;break;}
                        bool geometry=raw&&tabs&&rawIndex>=0;
                        if(geometry){
                            tabs->setCurrentIndex(rawIndex);
                            for(const QSize size:{QSize(1024,768),QSize(1366,768)}){
                                window.resize(size);QCoreApplication::processEvents();
                                fitRawDataPage(raw);QCoreApplication::processEvents();
                                int count=0,temperatureHelps=0,documentedHelps=0;
                                const auto panels=raw->findChildren<QWidget*>(QStringLiteral("structured2JBytes"));
                                geometry=geometry&&panels.size()==2;
                                for(auto *panel:panels){
                                    auto *grid=qobject_cast<QGridLayout*>(panel->layout());
                                    if(!grid){geometry=false;continue;}
                                    const int n=grid->count()/4;count+=n;
                                    const int fixed=n?grid->rowMinimumHeight(0):0;
                                    for(int row=0;row<n;++row)geometry=geometry&&grid->rowMinimumHeight(row)==fixed;
                                    for(int col=0;col<4;++col){
                                        int bottom=-1;
                                        for(int row=0;row<n;++row){
                                            auto *item=grid->itemAtPosition(row,col);
                                            auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr;
                                            if(!label){geometry=false;continue;}
                                            const QRect rect=label->geometry();
                                            geometry=geometry&&label->isVisibleTo(&window)&&rect.top()>bottom&&
                                                rect.height()==fixed&&rect.height()>=label->fontMetrics().height()&&
                                                !label->wordWrap()&&panel->rect().contains(rect);
                                            bottom=rect.bottom();
                                            const auto *bubble=label->findChild<QLabel*>(QStringLiteral("_ecuHelpBubble"),Qt::FindDirectChildrenOnly);
                                            if(col!=1)geometry=geometry&&label->toolTip().isEmpty()&&(!bubble||bubble->isHidden());
                                            if(col==1&&!label->toolTip().trimmed().isEmpty())++documentedHelps;
                                            if(col==1&&label->toolTip().contains(I18n::text(2983530)))++temperatureHelps;
                                        }
                                    }
                                }
                                auto *scroll=qobject_cast<QScrollArea*>(tabs->widget(rawIndex));
                                geometry=geometry&&count==MemsStructuredSample::catalogue2JDisplayRows(false).size()&&documentedHelps==count&&temperatureHelps==2&&
                                    scroll&&raw->height()>scroll->viewport()->height();
                                logSmoke(QStringLiteral("SESSION_353 raw 2J %1x%2 rows=%3 height=%4 %5")
                                    .arg(window.width()).arg(window.height()).arg(count).arg(raw->height()).arg(geometry?QStringLiteral("PASS"):QStringLiteral("FAIL")));
                            }
                            tabs->setCurrentIndex(previous);window.resize(previousSize);QCoreApplication::processEvents();
                        }
                        preview=preview&&geometry;
                        for(const char *id:{"analog_4_4","analog_4_16"}){
                            const auto *label=window.findChild<QLabel*>(QStringLiteral("errors2JComponentLabel_")+QString::fromLatin1(id));
                            preview=preview&&label&&label->toolTip().contains(I18n::text(2983530));
                        }
                    }
                    logSmoke(QStringLiteral("OFFLINE %1: %2/%3 documented rows").arg(id).arg(rows).arg(expected));
                }
            }
            QObject::disconnect(trace);
            logSmoke(preview?QStringLiteral("SESSION_350_OFFLINE_PRESENTATION_PASS"):QStringLiteral("SESSION_350_OFFLINE_PRESENTATION_FAIL"));
            ok=ok&&preview;
        }
        logSmoke(ok?QStringLiteral("Checks PASS"):QStringLiteral("Checks FAIL"));
        window.close();
        logSmoke(QStringLiteral("After close"));
        app.exit(ok?0:1);
    });
    QTimer::singleShot(240000,&app,[&app](){
        qCritical() << "SESSION_UI_SMOKE_FAIL UI timeout";
        logSmoke(QStringLiteral("Timeout in event loop"));
        app.exit(3);
    });
    logSmoke(QStringLiteral("Enter Qt event loop"));
    const int result=app.exec();
    logSmoke(QStringLiteral("Qt event loop returned: ")+QString::number(result));
    return result;
}
