#include <QApplication>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QDateTime>
#include <QEvent>
#include <QFrame>
#include <QFontMetrics>
#include <QGridLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QStringList>
#include <QRadialGradient>
#include <QSizePolicy>
#include <QTimer>
#include <QToolButton>
#include <QVariant>
#include <QVector>
#include <QVBoxLayout>
#include <QWidget>
#include <QtMath>
#include "i18n.h"
#include "mainwindow.h"
#include "overviewpage.h"
#include "applicationvisualstyle.h"
#include "mems219_units.h"
#include "mems_structured_sample.h"

namespace {

QString backupValueWarning()
{
    const QString lang=I18n::language().left(2).toLower();
    if(lang==QStringLiteral("en"))return QStringLiteral("BACKUP VALUE IN USE");
    if(lang==QStringLiteral("de"))return QStringLiteral("ERSATZWERT AKTIV");
    if(lang==QStringLiteral("es"))return QStringLiteral("VALOR DE RESPALDO EN USO");
    if(lang==QStringLiteral("it"))return QStringLiteral("VALORE SOSTITUTIVO IN USO");
    if(lang==QStringLiteral("pt"))return QStringLiteral("VALOR DE RESERVA EM USO");
    if(lang==QStringLiteral("nl"))return QStringLiteral("VERVANGINGSWAARDE ACTIEF");
    if(lang==QStringLiteral("ja"))return QStringLiteral("代替値を使用中");
    return QStringLiteral("VALEUR DE SECOURS UTILISER");
}
class RebuildGaugeCard : public QWidget
{
public:
    RebuildGaugeCard(QMainWindow *owner,QObject *source,const QString &title,const QString &unit,
                     qreal titleSize,QWidget *parent=nullptr)
        : QWidget(parent),m_owner(owner),m_source(source),m_title(title),m_unit(unit),m_titleSize(titleSize)
    {
        setMinimumSize(64,88);
        setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        setAttribute(Qt::WA_TransparentForMouseEvents,true);
        m_clock.start();
    }

    void sample()
    {
        if(!m_source) {m_history.clear();update();return;}
        const QString unit=displayUnit();
        const QString semantic=m_source->property("sessionGaugeTitle").toString();
        if(unit!=m_historyUnit||semantic!=m_historySemantic){
            m_history.clear();m_historyUnit=unit;m_historySemantic=semantic;
        }
        if(offline()||unavailable()){m_history.clear();update();return;}
        const QVariant v=readingValue();
        if(!v.isValid()) return;

        const qint64 now=m_clock.elapsed();
        m_history.append(qMakePair(now,v.toDouble()));
        const qint64 cutoff=now-120000;
        while(!m_history.isEmpty() && m_history.first().first<cutoff) m_history.removeFirst();
        if(m_history.size()>600) m_history.remove(0,m_history.size()-600);
        update();
    }

    QString dataSnapshot() const {
        const QVariant value = readingValue();
        return QStringLiteral("%1:value=%2,offline=%3,unavailable=%4")
            .arg(m_source ? m_source->objectName() : QStringLiteral("<missing>"))
            .arg(value.isValid() ? value.toString() : QStringLiteral("<invalid>"))
            .arg(offline() ? 1 : 0).arg(unavailable() ? 1 : 0);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing,true);
        p.setRenderHint(QPainter::TextAntialiasing,true);
        const bool darkTheme=qApp && qApp->property("ecuDarkTheme").toBool();

        const qreal baseW=188.0;
        const qreal baseH=226.0;
        const qreal s=qMin(width()/baseW,height()/baseH);
        p.translate((width()-baseW*s)/2.0,(height()-baseH*s)/2.0);
        p.scale(s,s);

        const QRectF card(0,0,baseW,baseH);
        p.setPen(QPen(darkTheme?QColor("#34414a"):QColor("#c4cdd5"),1.0));
        p.setBrush(darkTheme?QColor("#0c1217"):QColor("#ffffff"));
        p.drawRoundedRect(card.adjusted(.5,.5,-.5,-.5),5.0,5.0);

        const QString overrideTitle=m_source?m_source->property("sessionGaugeTitle").toString():QString();
        const QString gaugeTitle=(overrideTitle.isEmpty()?m_title:overrideTitle).toUpper();
        const QFont titleFont=GaugeHeading::styledFont(p.font(),m_titleSize);
        p.setFont(titleFont);
        p.setPen(darkTheme?QColor("#edf2f4"):QColor("#101820"));
        p.drawText(QRectF(6,5,176,18),Qt::AlignCenter,gaugeTitle);
        p.setPen(QPen(darkTheme?QColor("#27333b"):QColor("#cbd5de"),1.0));
        p.drawLine(QPointF(8,25),QPointF(180,25));

        double value=offline()||unavailable()?0.0:readingValue().toDouble();
        double minv=m_source?m_source->property("minimum").toDouble():0.0;
        double maxv=m_source?m_source->property("maximum").toDouble():100.0;
        if(!qIsFinite(minv) || !qIsFinite(maxv) || qFuzzyCompare(minv,maxv)) {
            minv=0.0;
            maxv=100.0;
        }

        if(m_source&&m_source->property("sessionGaugeMin").isValid()&&m_source->property("sessionGaugeMax").isValid()){
            minv=m_source->property("sessionGaugeMin").toDouble();
            maxv=m_source->property("sessionGaugeMax").toDouble();
        }
        if(historicalCorrection()){minv=-100.0;maxv=156.0;}
        const QString sourceName=m_source?m_source->objectName():QString();
        const bool rpmGauge=(sourceName==QStringLiteral("m_revCounter"));
        const bool coolantGauge=(sourceName==QStringLiteral("m_waterTempGauge"));
        const bool batteryGauge=(sourceName==QStringLiteral("m_battery"));
        const bool airGauge=(sourceName==QStringLiteral("m_airTempGauge"));
        const bool calculatedInjectionGauge=sourceName==QStringLiteral("m_ignition_advance")&&displayUnit()==QStringLiteral("ms");
        const bool advanceGauge=sourceName==QStringLiteral("m_ignition_advance")&&!calculatedInjectionGauge;
        const bool fahrenheit=displayUnit()==QStringLiteral("°F");
        auto temp=[&](double c){return fahrenheit?Mems219::celsiusToFahrenheit(c):c;};

        // Opening centred at the bottom, matching the readable MemsFCR-style
        // placement: scale around the upper 270 degrees, value in the lower gap.
        // The complete dial is lowered slightly to clear the separator under the title.
        const QPointF c(94,106);
        const qreal r=75.0;
        const qreal startDeg=135.0;
        const qreal sweepDeg=270.0;
        const qreal arcR=r-10.5;

        QRadialGradient bezel(c-QPointF(16,19),r*1.22);
        bezel.setColorAt(0,darkTheme?QColor("#56616a"):QColor("#f9fafb"));
        bezel.setColorAt(.17,darkTheme?QColor("#252e35"):QColor("#9fa9b3"));
        bezel.setColorAt(.55,darkTheme?QColor("#10171c"):QColor("#eef1f4"));
        bezel.setColorAt(.83,darkTheme?QColor("#060a0d"):QColor("#b0bac3"));
        bezel.setColorAt(1,darkTheme?QColor("#020304"):QColor("#e9edf1"));
        p.setPen(QPen(darkTheme?QColor("#66727a"):QColor("#87939d"),1.35));
        p.setBrush(bezel);
        p.drawEllipse(c,r,r);

        p.setPen(QPen(darkTheme?QColor("#151d22"):QColor("#d5dce2"),5.8));
        p.setBrush(darkTheme?QColor("#05090c"):QColor("#ffffff"));
        p.drawEllipse(c,r-5.8,r-5.8);
        p.setPen(QPen(darkTheme?QColor("#3d4a53"):QColor("#acb8c2"),1.2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(c,r-10.5,r-10.5);

        auto drawArcRange=[&](double lo,double hi,const QColor &color,qreal width) {
            if(hi<=minv || lo>=maxv || hi<=lo) return;
            lo=qMax(lo,minv);
            hi=qMin(hi,maxv);
            const qreal f0=(lo-minv)/(maxv-minv);
            const qreal f1=(hi-minv)/(maxv-minv);
            QPainterPath path;
            const int steps=36;
            for(int i=0;i<=steps;i++) {
                const qreal f=f0+(f1-f0)*i/qreal(steps);
                const qreal a=qDegreesToRadians(startDeg+sweepDeg*f);
                const QPointF pt=c+QPointF(qCos(a)*arcR,qSin(a)*arcR);
                if(i==0) path.moveTo(pt); else path.lineTo(pt);
            }
            p.setPen(QPen(color,width,Qt::SolidLine,Qt::RoundCap));
            p.drawPath(path);
        };

        QPainterPath baseArc;
        const int arcSteps=100;
        for(int i=0;i<=arcSteps;i++) {
            const qreal a=qDegreesToRadians(startDeg+sweepDeg*i/qreal(arcSteps));
            const QPointF pt=c+QPointF(qCos(a)*arcR,qSin(a)*arcR);
            if(i==0) baseArc.moveTo(pt); else baseArc.lineTo(pt);
        }
        p.setPen(QPen(darkTheme?QColor("#38434a"):QColor("#9aa7b2"),2.1,Qt::SolidLine,Qt::RoundCap));
        p.drawPath(baseArc);

        // Requested operating/warning ranges.
        if(rpmGauge) {
            drawArcRange(6000.0,6500.0,QColor("#ff9a20"),3.8);
            drawArcRange(6500.0,8000.0,QColor("#ff3d32"),4.2);
        } else if(batteryGauge) {
            drawArcRange(13.5,14.5,QColor("#63d64b"),3.8);
            drawArcRange(14.5,maxv,QColor("#ff3d32"),4.2);
        } else if(coolantGauge) {
            drawArcRange(temp(85.0),temp(95.0),QColor("#63d64b"),3.8);
            drawArcRange(temp(95.0),maxv,QColor("#ff3d32"),4.2);
        } else if(airGauge) {
            drawArcRange(temp(50.0),temp(80.0),QColor("#ff3d32"),4.2);
        } else if(advanceGauge) {
            drawArcRange(5.0,15.0,QColor("#63d64b"),3.8);
            drawArcRange(15.0,maxv,QColor("#ff3d32"),4.2);
        }

        // Park the air-temperature needle on its lower stop when no reading exists.
        // Keep the numeric offline value and the centered lambda zero unchanged.
        const double needleValue=airGauge&&(offline()||unavailable())?minv:value;
        double n=(needleValue-minv)/(maxv-minv);
        n=qBound(0.0,n,1.0);
        const qreal currentDeg=startDeg+sweepDeg*n;

        p.save();
        p.translate(c);
        const int tickCount=rpmGauge?64:40;
        for(int i=0;i<=tickCount;i++) {
            const bool major=rpmGauge?(i%8==0):(i%10==0);
            const bool medium=!major && (rpmGauge?(i%4==0):(i%5==0));
            const qreal a=qDegreesToRadians(startDeg+sweepDeg*i/qreal(tickCount));
            const qreal ro=r-8.0;
            const qreal len=major?13.5:(medium?8.2:4.5);
            const QPointF po(qCos(a)*ro,qSin(a)*ro);
            const QPointF pi(qCos(a)*(ro-len),qSin(a)*(ro-len));
            const QColor col=darkTheme
                ? (major?QColor("#f4f6f7"):(medium?QColor("#b4bec5"):QColor("#707d85")))
                : (major?QColor("#101820"):(medium?QColor("#344250"):QColor("#6c7781")));
            p.setPen(QPen(col,major?1.55:(medium?1.0:.68),Qt::SolidLine,Qt::FlatCap));
            p.drawLine(pi,po);
        }
        p.restore();

        // Scale numbers follow the MemsFCR reference: smaller and clearly
        // inside the tick ring rather than sitting on the graduation marks.
        QFont scaleFont=p.font();
        scaleFont.setBold(true);
        scaleFont.setPointSizeF(rpmGauge?6.3:6.2);
        p.setFont(scaleFont);
        p.setPen(darkTheme?QColor("#eef2f4"):QColor("#101820"));

        const int labelCount=rpmGauge?8:4;
        for(int i=0;i<=labelCount;i++) {
            const double fv=minv+(maxv-minv)*i/qreal(labelCount);
            const qreal a=qDegreesToRadians(startDeg+sweepDeg*i/qreal(labelCount));
            const qreal rr=r-32.0;
            QPointF pos=c+QPointF(qCos(a)*rr,qSin(a)*rr);

            if(i==0) pos+=QPointF(-2,-4);
            else if(i==labelCount) pos+=QPointF(2,-4);

            QString txt;
            if(rpmGauge) {
                txt=QString::number(qRound(fv/1000.0));
            } else if(qAbs(maxv-minv)<=25.0) {
                txt=QString::number(fv,'f',1);
            } else {
                txt=QString::number(fv,'f',0);
            }
            p.drawText(QRectF(pos.x()-17,pos.y()-6,34,12),Qt::AlignCenter,txt);
        }

        const qreal ang=qDegreesToRadians(currentDeg);
        const QPointF d(qCos(ang),qSin(ang));
        const QPointF normal(-d.y(),d.x());
        const QPointF tip=c+d*(r-13);
        const QPointF rear=c-d*11;
        QPainterPath needle;
        needle.moveTo(tip);
        needle.lineTo(c+normal*3.4);
        needle.lineTo(rear);
        needle.lineTo(c-normal*3.4);
        needle.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#ff7417"));
        if(MemsStructuredSample::drawMeasurementNeedle(
               !offline()&&m_owner&&m_owner->property("session2JLiveGauge").toBool(),unavailable()))
            p.drawPath(needle);

        p.setPen(QPen(QColor("#77838a"),1.0));
        p.setBrush(QColor("#293239"));
        p.drawEllipse(c,6.3,6.3);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#59636a"));
        p.drawEllipse(c,2.6,2.6);

        // The live value and unit are raised into the black opening so they no
        // longer sit on the lower rim of the dial.
        QFont valueFont=p.font();
        valueFont.setBold(true);
        valueFont.setPointSizeF(18.5);
        p.setFont(valueFont);
        p.setPen(darkTheme?QColor("#ffffff"):QColor("#101820"));
        const bool oneDecimalValue=batteryGauge || advanceGauge ||
            (qAbs(value)<10.0 && qAbs(maxv-minv)<=40.0);
        const bool signedIacGauge=sourceName==QStringLiteral("m_idle_position")&&m_source&&
            m_source->property("session2JIacDisplay").toBool();
        const QString val=offline()?QStringLiteral("0"):unavailable()?QStringLiteral("--"):QString::number(value,'f',calculatedInjectionGauge?2:(oneDecimalValue||signedIacGauge)?1:0);
        p.drawText(QRectF(51,124,86,25),Qt::AlignCenter,val);

        QFont unitFont=p.font();
        unitFont.setBold(true);
        unitFont.setPointSizeF(7.7);
        p.setFont(unitFont);
        p.setPen(darkTheme?QColor("#d0d8dc"):QColor("#101820"));
        p.drawText(QRectF(48,148,92,14),Qt::AlignCenter,displayUnit());

        const bool live2J=!offline()&&m_owner&&m_owner->property("session2JLiveGauge").toBool();
        const bool preview2J=offline()&&m_owner&&m_owner->property("offlineEcuPresentation").toString()==QStringLiteral("2J");
        if((live2J||preview2J)&&(airGauge||sourceName==QStringLiteral("m_mapGauge"))){
            const bool active=live2J&&MemsStructuredSample::fresh(m_source->property("session2JBackupAt").toLongLong(),
                                                                  QDateTime::currentMSecsSinceEpoch());
            p.save();
            p.setPen(QPen(active?QColor("#b84d00"):QColor("#99704b"),1.0));
            p.setBrush(active?QColor("#ff8a00"):(darkTheme?QColor("#342a21"):QColor("#e2d9cf")));
            p.drawEllipse(QPointF(14,177),5.0,5.0);
            if(active){
                const QString warning=backupValueWarning();
                QFont font=unitFont;
                font.setPixelSize(11);
                p.setFont(font);
                p.setPen(darkTheme?QColor("#ffad50"):QColor("#963b00"));
                const QFontMetricsF metrics(p.font(),p.device());
                const qreal fit=qMin(1.0,154.0/qMax(1.0,metrics.boundingRect(warning).width()+2.0));
                p.translate(24,177);
                p.scale(fit,1.0);
                p.drawText(QRectF(0,-11,156/fit,22),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextSingleLine,warning);
            }
            p.restore();
        }
        // Compact two-minute trace, leaving maximum height for the dial.
        const QRectF tr(8,192,172,25);
        p.setPen(QPen(darkTheme?QColor("#2d3942"):QColor("#cbd4dc"),.85));
        p.setBrush(darkTheme?QColor("#070c10"):QColor("#ffffff"));
        p.drawRoundedRect(tr,3.0,3.0);

        p.setPen(QPen(darkTheme?QColor("#192229"):QColor("#d8e0e7"),.5));
        const qreal midY=tr.top()+tr.height()/2.0;
        p.drawLine(tr.left()+4,midY,tr.right()-4,midY);
        for(int i=1;i<6;i++) {
            const qreal x=tr.left()+tr.width()*i/6.0;
            p.drawLine(x,tr.top()+3,x,tr.bottom()-3);
        }

        if(!offline()&&!unavailable()&&displayUnit()==m_historyUnit&&
           overrideTitle==m_historySemantic&&m_history.size()>1) {
            double hmin=m_history.first().second;
            double hmax=hmin;
            for(const auto &pt:m_history) {
                hmin=qMin(hmin,pt.second);
                hmax=qMax(hmax,pt.second);
            }
            if(qAbs(hmax-hmin)<.001) {
                hmin-=1.0;
                hmax+=1.0;
            }

            const qint64 tmax=m_history.last().first;
            const qint64 tmin=qMax<qint64>(0,tmax-120000);
            QPainterPath path;
            bool first=true;
            for(const auto &pt:m_history) {
                if(pt.first<tmin) continue;
                const qreal x=tr.left()+5+((pt.first-tmin)/120000.0)*(tr.width()-10);
                const qreal y=tr.bottom()-3-((pt.second-hmin)/(hmax-hmin))*(tr.height()-6);
                if(first) {
                    path.moveTo(x,y);
                    first=false;
                } else {
                    path.lineTo(x,y);
                }
            }
            p.setPen(QPen(QColor(255,122,0,42),2.6,Qt::SolidLine,Qt::RoundCap));
            p.drawPath(path);
            p.setPen(QPen(QColor("#ff7a00"),1.25,Qt::SolidLine,Qt::RoundCap));
            p.drawPath(path);
        }
    }

private:
    QPointer<QMainWindow> m_owner;
    QPointer<QObject> m_source;
    QString m_title;
    QString m_unit,m_historyUnit,m_historySemantic;
    bool offline() const {return !m_owner || !m_owner->property("session221DisplayConnected").toBool();}
    bool unavailable() const {return !m_source||m_source->property("session220Unavailable").toBool();}
    bool historicalCorrection() const {return !offline()&&!unavailable()&&m_source&&m_source->property("sessionCorrectionHistorical").toBool();}
    QVariant readingValue() const {
        if(!m_source)return QVariant();
        const QVariant correction=m_source->property("sessionCorrectionValue");
        return correction.isValid()?correction:m_source->property("value");
    }
    QString displayUnit() const {const QString u=m_source?m_source->property("session219Unit").toString():QString();return u.isEmpty()?m_unit:u;}
    qreal m_titleSize=8.0;
    QElapsedTimer m_clock;
    QVector<QPair<qint64,double>> m_history;
};

class SystemStateCard : public QWidget
{
public:
    explicit SystemStateCard(MainWindow *window,QObject *source,QWidget *parent=nullptr,bool embedded=false,qreal titleSize=8.2):QWidget(parent),m_window(window),m_source(source),m_embedded(embedded),m_titleSize(titleSize)
    {
        setMinimumSize(64,88);
        setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing,true);
        p.setRenderHint(QPainter::TextAntialiasing,true);
        const bool darkTheme=qApp && qApp->property("ecuDarkTheme").toBool();

        const qreal baseW=188.0;
        const qreal baseH=m_embedded?200.0:226.0;
        const qreal s=qMin(width()/baseW,height()/baseH);
        p.translate((width()-baseW*s)/2.0,(height()-baseH*s)/2.0);
        p.scale(s,s);
        if(m_embedded)p.translate(0,-26.0);

        if(!m_embedded){
        const QRectF card(0,0,baseW,baseH);
        p.setPen(QPen(darkTheme?QColor("#34414a"):QColor("#c4cdd5"),1.0));
        p.setBrush(darkTheme?QColor("#0c1217"):QColor("#ffffff"));
        p.drawRoundedRect(card.adjusted(.5,.5,-.5,-.5),5.0,5.0);

        const QFont f=GaugeHeading::styledFont(p.font(),m_titleSize);
        p.setFont(f);
        p.setPen(darkTheme?QColor("#edf2f4"):QColor("#101820"));
        p.drawText(QRectF(6,5,176,18),Qt::AlignCenter,I18n::text(7149));
        p.setPen(QPen(darkTheme?QColor("#27333b"):QColor("#cbd5de"),1.0));
        p.drawLine(QPointF(8,25),QPointF(180,25));

        }

        const bool fault=m_source?m_source->property("checked").toBool():false;
        const bool disconnected=m_window&&m_window->isEcuDisconnected();
        const bool unavailable=m_source&&m_source->property("session261Unavailable").toBool();
        const QPointF c(94,97);
        const qreal rr=45;
        QPainterPath shield;
        shield.moveTo(c.x(),c.y()-rr);
        shield.lineTo(c.x()+rr*.75,c.y()-rr*.65);
        shield.lineTo(c.x()+rr*.62,c.y()+rr*.28);
        shield.quadTo(c.x(),c.y()+rr,c.x()-rr*.62,c.y()+rr*.28);
        shield.lineTo(c.x()-rr*.75,c.y()-rr*.65);
        shield.closeSubpath();

        const QColor state=(disconnected||unavailable)?QColor("#ff9828"):(fault?QColor("#ff4b3b"):QColor("#6bdd45"));
        p.setPen(QPen(state,2.6));
        p.setBrush(Qt::NoBrush);
        p.drawPath(shield);
        p.setPen(QPen(state,3.3,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        if(!unavailable&&(!fault||disconnected)) {
            p.drawLine(QPointF(c.x()-18,c.y()+2),QPointF(c.x()-5,c.y()+15));
            p.drawLine(QPointF(c.x()-5,c.y()+15),QPointF(c.x()+23,c.y()-18));
        }

        QFont st=p.font();
        st.setBold(true);
        st.setPointSizeF(9.2);
        p.setFont(st);
        p.setPen(state);
        p.drawText(QRectF(10,157,168,28),Qt::AlignCenter,disconnected?I18n::disconnectedStatus():unavailable?I18n::text(29048):(fault?I18n::text(7144):I18n::text(7143)));

        QFont sub=p.font();
        sub.setBold(false);
        sub.setPointSizeF(6.0);
        p.setFont(sub);
        p.setPen(darkTheme?QColor("#8d99a3"):QColor("#485767"));
        p.drawText(QRectF(14,190,160,24),Qt::AlignCenter|Qt::TextWordWrap,I18n::text(7145));
    }

private:
    MainWindow *m_window=nullptr;
    QObject *m_source=nullptr;
    bool m_embedded=false;
    qreal m_titleSize=8.2;
};

// Overview page owns responsive spacing and its 12 cards. The old
// application-wide visual-completion override is no longer necessary.
static void fitNativeOverviewLayout(QWidget *overview)
{
    if(!overview) return;
    QWidget *window=overview->window();
    const qreal scale=window && window->property("globalUiScale").isValid()
        ? qBound<qreal>(0.64,window->property("globalUiScale").toDouble(),1.30)
        : 1.0;
    if(QLayout *layout=overview->layout()) {
        const int margin=qBound(3,qRound(7*scale),9);
        const int gap=qBound(3,qRound(5*scale),7);
        layout->setContentsMargins(margin,margin,margin,margin);
        layout->setSpacing(gap);
    }
    for(QWidget *card:overview->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)) {
        if(card->inherits("RebuildGaugeCard") || card->inherits("SystemStateCard")) {
            card->setMinimumSize(64,88);
            card->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
            card->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        }
    }
}

static void buildOverviewCards(QMainWindow *w,QWidget *overview)
    {
        if(overview->layout()) return;

        const QList<QWidget*> old=overview->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly);
        for(QWidget *child:old) child->hide();

        overview->setMinimumSize(0,0);
        overview->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        overview->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        overview->setAttribute(Qt::WA_StyledBackground,true);
        overview->setStyleSheet(QStringLiteral("#overview_tab{background:#090e13;}"));

        QVBoxLayout *root=new QVBoxLayout(overview);
        root->setContentsMargins(8,6,8,6);
        root->setSpacing(5);
        root->setSizeConstraint(QLayout::SetDefaultConstraint);

        QFrame *heading=new QFrame(overview);
        heading->setObjectName(QStringLiteral("overviewHeading"));
        heading->setAttribute(Qt::WA_StyledBackground,true);
        heading->setStyleSheet(QStringLiteral("#overviewHeading{background:#10161c;border:1px solid #29343e;border-radius:4px;}"));
        heading->setMinimumHeight(34);
        heading->setMaximumHeight(44);
        heading->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);

        QVBoxLayout *hv=new QVBoxLayout(heading);
        hv->setContentsMargins(12,4,12,4);
        hv->setSpacing(0);

        QLabel *title=new QLabel(I18n::text(1001).toUpper(),heading);
        QFont tf=title->font();
        tf.setBold(true);
        tf.setPointSizeF(9.5);
        title->setFont(tf);
        title->setStyleSheet(QStringLiteral("color:#ff9828;background:transparent;"));

        QLabel *sub=new QLabel(I18n::text(7146),heading);
        QFont sf=sub->font();
        sf.setPointSizeF(6.8);
        sub->setFont(sf);
        sub->setStyleSheet(QStringLiteral("color:#83909a;background:transparent;"));

        hv->addWidget(title);
        hv->addWidget(sub);
        root->addWidget(heading,0);

        QGridLayout *grid=new QGridLayout;
        grid->setContentsMargins(0,0,0,0);
        grid->setHorizontalSpacing(5);
        grid->setVerticalSpacing(5);
        grid->setSizeConstraint(QLayout::SetDefaultConstraint);
        for(int col=0;col<6;col++) grid->setColumnStretch(col,1);
        grid->setRowStretch(0,1);
        grid->setRowStretch(1,1);

        struct G { const char *name; int titleKey; const char *unit; int row; int col; };
        const G gauges[]={
            {"m_revCounter",1011,"tr/min",0,0},
            {"m_waterTempGauge",1017,"°C",0,1},
            {"m_mapGauge",1012,"kPa",0,2},
            {"m_throttle_pos",1003,"%",0,3},
            {"m_battery",1006,"V",0,4},
            {"m_short_term_correction",2972101,"%",0,5},
            {"m_lambda_voltage",7142,"mV",1,0},
            {"m_injector_time",7147,"ms",1,1},
            {"m_airTempGauge",1018,"°C",1,2},
            {"m_idle_position",7148,"%",1,3},
            {"m_ignition_advance",7141,"°",1,4}
        };

        QStringList titles;
        for(const G &g:gauges)titles.append(I18n::text(g.titleKey));
        // Include all dynamic family-dependent headings before fitting the
        // common font; no individual card may shrink its title afterward.
        for(int key:{29127,29125,29151,29130,297416301,297416302,7149})
            titles.append(I18n::text(key));
        const qreal titleSize=GaugeHeading::sharedPointSize(w->font(),titles,164.0);
        QVector<RebuildGaugeCard*> cards;
        for(const G &g:gauges) {
            // Bind to the original gauge on the page before a shell-wide lookup.
            QObject *src=overview->findChild<QObject*>(QString::fromLatin1(g.name));
            if(!src) src=w->findChild<QObject*>(QString::fromLatin1(g.name));
            if(!src && QString::fromLatin1(g.name)==QStringLiteral("m_injector_time")) {
                QWidget *injectorSource=new QWidget(overview);
                injectorSource->setObjectName(QStringLiteral("m_injector_time"));
                injectorSource->setProperty("minimum",0.0);
                injectorSource->setProperty("maximum",20.0);
                injectorSource->setProperty("value",0.0);
                injectorSource->setProperty("session220Unavailable",true);
                injectorSource->hide();
                src=injectorSource;
            }
            RebuildGaugeCard *gaugeCard=new RebuildGaugeCard(w,src,I18n::text(g.titleKey),QString::fromUtf8(g.unit),titleSize,overview);
            gaugeCard->setObjectName(QStringLiteral("overviewGauge_")+QString::fromLatin1(g.name));
            gaugeCard->setProperty("sessionGaugeHeadingSize",titleSize);
            grid->addWidget(gaugeCard,g.row,g.col);
            cards.append(gaugeCard);
        }

        QObject *sys=w->findChild<QObject*>(QStringLiteral("m_engine_error"));
        SystemStateCard *systemCard=new SystemStateCard(qobject_cast<MainWindow*>(w),sys,overview,false,titleSize);
        systemCard->setObjectName(QStringLiteral("overviewSystemCard"));
        systemCard->setProperty("sessionGaugeHeadingSize",titleSize);
        grid->addWidget(systemCard,1,5);
        root->addLayout(grid,1);

        QTimer *timer=new QTimer(overview);
        timer->setInterval(500);
        QObject::connect(timer,&QTimer::timeout,overview,[cards,systemCard](){
            for(RebuildGaugeCard *card:cards) card->sample();
            systemCard->update();
        });
        timer->start();
        fitNativeOverviewLayout(overview);
}
} // namespace

void buildOverviewPage(QMainWindow *window)
{
    if (!window)
        return;
    QWidget *overview = window->findChild<QWidget*>(QStringLiteral("overview_tab"));
    if (overview)
        buildOverviewCards(window, overview);
}

QString overviewDataSnapshot(QMainWindow *window)
{
    if (!window) return QStringLiteral("main-window-unavailable");
    QWidget *page = window->findChild<QWidget *>(QStringLiteral("overview_tab"));
    if (!page) return QStringLiteral("overview-page-unavailable");
    QStringList fields;
    for (QWidget *child : page->findChildren<QWidget *>())
        if (auto *card = dynamic_cast<RebuildGaugeCard *>(child)) fields.append(card->dataSnapshot());
    return QStringLiteral("display-connected=%1 cards=%2 %3")
        .arg(window->property("session221DisplayConnected").toBool() ? 1 : 0)
        .arg(fields.size()).arg(fields.join(QStringLiteral("; ")));
}

void fitOverviewPage(QWidget *page)
{
    fitNativeOverviewLayout(page);
}

QWidget *createEmbeddedSystemStateIndicator(QMainWindow *window,QWidget *parent)
{
    auto *source=window?window->findChild<QObject*>(QStringLiteral("m_engine_error")):nullptr;
    auto *indicator=new SystemStateCard(qobject_cast<MainWindow*>(window),source,parent,true);
    indicator->setMinimumSize(64,88);
    auto *timer=new QTimer(indicator);
    timer->setInterval(500);
    QObject::connect(timer,&QTimer::timeout,indicator,[indicator](){indicator->update();});
    timer->start();
    return indicator;
}
