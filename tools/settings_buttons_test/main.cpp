#include <QApplication>
#include <QDebug>
#include <QFrame>
#include <QLabel>
#include <QLCDNumber>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QLayout>
#include <QFontMetrics>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QImage>
#include <cstdio>
#include <QStyle>
#include <QStyleOptionButton>
#include "settingspage.h"
#include "overviewpage.h"
#include "i18n.h"
#include "qledindicator/qledindicator.h"

// Only the external system-status widget is substituted: its established
// minimum size is retained. No MainWindow, ECU, IA or database implementation.
QWidget *createEmbeddedSystemStateIndicator(QMainWindow *,QWidget *parent)
{
    auto *w=new QWidget(parent); w->setMinimumSize(64,88); return w;
}
static void logMessage(QtMsgType,const QMessageLogContext &,const QString &message)
{
    QFile file(QStringLiteral("settings-buttons.log"));
    if(file.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text)){
        QTextStream stream(&file);stream.setCodec("UTF-8");stream<<message<<'\n';stream.flush();
    }
    const QByteArray bytes=message.toUtf8();
    std::fprintf(stderr,"%s\n",bytes.constData());std::fflush(stderr);
}
int main(int argc,char **argv)
{
    QFile::remove(QStringLiteral("settings-buttons.log"));
    qInstallMessageHandler(logMessage);
    QApplication app(argc,argv);
    qInfo()<<"QPA"<<app.platformName();
    if(app.platformName()!=QStringLiteral("windows")){qCritical()<<"FAIL native Windows platform required";return 2;}
    app.setProperty("ecuDarkTheme",true);
    if(!I18n::load(QStringLiteral("fr"))) return 2;
    QFont f(QStringLiteral("Segoe UI")); f.setPointSizeF(10.0); app.setFont(f);
    app.setStyleSheet(QStringLiteral("QWidget{background:#10161c;color:#edf2f4;} QLabel{background:transparent;} QScrollArea{border:0;}"));
    QMainWindow window;
    auto *scroll=new QScrollArea(&window);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *page=new QWidget;
    page->setObjectName(QStringLiteral("emission_tab"));
    scroll->setWidget(page); window.setCentralWidget(scroll);
    struct Item {const char *name;int key;};
    const Item labels[]={{"emi_shorttermftrim",2020},{"emi_idledecay",2022},{"emi_rpm",2018},{"emi_ignadvance",2024}};
    const Item buttons[]={{"m_fuel_trim_plusButton",2002},{"m_fuel_trim_minusButton",2003},
        {"m_idle_decay_plusButton",2004},{"m_idle_decay_minusButton",2005},
        {"m_idle_speed_plusButton",2006},{"m_idle_speed_minusButton",2007},
        {"m_ignition_advance_minusButton",2008},{"m_ignition_advance_plusButton",2009},
        {"m_saveAdjustmentsButton",7080},{"m_resetAdjustmentsButton",2028},{"m_resetECUButton",2027}};
    for(const auto &i:labels){auto *w=new QLabel(I18n::text(i.key),page);w->setObjectName(QString::fromLatin1(i.name));}
    for(const auto &i:buttons){auto *w=new QPushButton(I18n::text(i.key),page);w->setObjectName(QString::fromLatin1(i.name));w->setEnabled(false);}
    for(const char *name:{"e_FuelTrim_lcd","e_IdleDecay_lcd","e_IdleSpeed_lcd","e_IgnitionAdvance_lcd"}){
        auto *w=new QLCDNumber(page);w->setObjectName(QString::fromLatin1(name));}
    for(const char *name:{"m_revCounter_exhaust","e_idle_error","e_ignition_advance","e_short_term_fuel_trim","e_lambda"}){
        auto *w=new QWidget(page);w->setObjectName(QString::fromLatin1(name));}
    for(const char *name:{"idleswitch_led","closedloop_led"}){
        auto *w=new QLedIndicator(page);w->setObjectName(QString::fromLatin1(name));}
    auto *note=new QLineEdit(I18n::text(2026),page);note->setObjectName(QStringLiteral("lineEdit_3"));
    buildSettingsPage(&window);
    // Actual button styling and minimum-height rule from darkstyle.cpp.
    for(auto *w:page->findChildren<QPushButton*>()){
        w->setStyleSheet(QStringLiteral("QPushButton{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #1b252c,stop:1 #111920);color:#eaf0f3;border:1px solid #35434e;border-radius:5px;padding:5px 10px;font-weight:650;}QPushButton:disabled{background:#141b20;color:#63707a;border-color:#27313a;}"));
        w->setMinimumHeight(qMax(27,w->fontMetrics().height()+12));
    }
    for(auto *w:page->findChildren<QWidget*>()){
        if(!qobject_cast<QLabel*>(w)&&!qobject_cast<QPushButton*>(w))continue;
        QFont font=w->font();if(font.pointSizeF()>0&&font.pointSizeF()<9.8){font.setPointSizeF(9.8);w->setFont(font);}
    }
    bool ok=true;
    auto check=[&](bool v,const QString &msg){if(!v){qCritical().noquote()<<"FAIL"<<msg;ok=false;}};
    QDir().mkpath(QStringLiteral("captures"));
    // Exact content viewport dimensions recorded in the failed session 288.
    for(const QSize size:{QSize(962,671),QSize(1128,662),QSize(1682,953)}){
        window.resize(size);window.show();
        for(int n=0;n<3;++n){app.processEvents();fitSettingsPage(&window);if(page->layout()){page->layout()->invalidate();page->layout()->activate();}}
        app.processEvents();
        auto *middle=page->findChild<QFrame*>(QStringLiteral("settingsAdjust"));
        if(!middle){qCritical()<<"FAIL missing adjustment panel";return 1;}
        auto visible=[&](QWidget *w){return w&&w->isVisibleTo(&window)&&middle->rect().contains(QRect(w->mapTo(middle,QPoint(0,0)),w->size()))&&scroll->viewport()->rect().contains(QRect(w->mapTo(scroll->viewport(),QPoint(0,0)),w->size()));};
        qInfo()<<"VIEWPORT"<<scroll->viewport()->size()<<"PAGE"<<page->size()<<"MINIMUM"<<page->minimumSizeHint();
        for(const auto &i:labels){auto *w=middle->findChild<QLabel*>(QString::fromLatin1(i.name));
            if(w)qInfo()<<i.name<<w->width()<<w->fontMetrics().horizontalAdvance(w->text())<<w->font()<<w->text();
            check(w&&visible(w)&&!w->wordWrap()&&!w->text().isEmpty()&&!w->text().contains(QLatin1Char('\n'))&&w->fontMetrics().horizontalAdvance(w->text())+2*w->margin()<=w->contentsRect().width(),QString::fromLatin1(i.name));}
        for(const auto &i:buttons){auto *w=middle->findChild<QPushButton*>(QString::fromLatin1(i.name));
            if(w)qInfo()<<i.name<<w->width()<<w->fontMetrics().horizontalAdvance(w->text())<<w->font()<<w->text();
            check(w&&visible(w)&&!w->isEnabled()&&w->fontMetrics().horizontalAdvance(w->text())+22<=w->contentsRect().width(),QString::fromLatin1(i.name));}
        check(scroll->horizontalScrollBar()->maximum()==0&&scroll->verticalScrollBar()->maximum()==0,QStringLiteral("page overflow"));
        // Check that Qt actually renders text, rather than merely allocating widgets.
        auto *probe=middle->findChild<QLabel*>(QStringLiteral("emi_shorttermftrim"));
        if(probe){const QImage full=probe->grab().toImage();
            int ink=0;for(int y=0;y<full.height();++y)for(int x=0;x<full.width();++x){const QColor p=full.pixelColor(x,y);if(p.red()>170&&p.green()>170&&p.blue()>170)++ink;}
            check(ink>30,QStringLiteral("native label text not rendered"));qInfo()<<"LABEL INK PIXELS"<<ink;
        }
        check(scroll->viewport()->grab().save(QStringLiteral("captures/reglages-%1.png").arg(size.width())),QStringLiteral("capture"));
    }
    qInfo()<< (ok?"SETTINGS_BUTTONS_PASS":"SETTINGS_BUTTONS_FAIL");
    return ok?0:1;
}
