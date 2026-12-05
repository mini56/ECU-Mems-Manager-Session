#include "legacyhotidle.h"
#include "analysistab.h"
#include "i18n.h"
#include "mems16na_analysis.h"
#include "mems_structured_sample.h"
#include "mems_structured_display.h"
#include "tooltipbubblemanager.h"
#include "styles.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QPlainTextEdit>
#include <QAbstractScrollArea>
#include <QFile>
#include <QFileDialog>
#include <QDir>
#include "ecucommunicationlog.h"
#include <QFileInfo>
#include <QFontMetrics>
#include <QFontDatabase>
#include <QTextCursor>
#include <QGridLayout>
#include <QMessageBox>
#include <QPainter>
#include <QFrame>
#include <QShowEvent>
#include <QResizeEvent>
#include <QTimer>
#include <QPalette>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTime>
#include <QTextStream>
#include <QTableView>
#include <QAbstractTableModel>
#include <QStackedWidget>
#include <QHeaderView>
#include <QPixmap>
#include <QtMath>
#include <utility>
#include <limits>

namespace {

// Original AnalysisTab owns styling and resizing: no application-wide filter.
static void fitAnalysisModernSizing(QWidget *tab);

// Qt's dark application-wide scrollbar palette left the scroll tracks practically
// invisible on the actual Analysis page. Give each scrolling region
// a distinct, always-visible thumb. Do not alter other pages or the page zoom.
static void configureAnalysisVisibleScroll(QAbstractScrollArea *area, Qt::ScrollBarPolicy horizontalPolicy=Qt::ScrollBarAlwaysOff)
{
    if (!area) return;
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    area->setHorizontalScrollBarPolicy(horizontalPolicy);
    QScrollBar *bar=area->verticalScrollBar();
    bar->setFixedWidth(kSessionScrollBarExtent);
    bar->setSingleStep(36);
    bar->setPageStep(qMax(80,area->viewport()->height()-36));
    bar->setStyleSheet(sessionScrollBarStyle(qApp && qApp->property("ecuDarkTheme").toBool()));
    // Mandatory scrollbar on the REAL Analysis panel, at every window height.
    // Qt updates the scroll range automatically when the viewport is resized.
    // Never hide/reparent the containing QScrollArea to "fix" a missing bar.
    area->updateGeometry();
}
    static qreal analysisUiScale(QWidget *tab)
    {
        QWidget *top = tab ? tab->window() : nullptr;
        if (top && top->property("globalUiScale").isValid())
            return qBound<qreal>(0.62, top->property("globalUiScale").toDouble(), 1.18);
        return 1.0;
    }

    static void applyAnalysisModernStyle(QWidget *tab)
    {
        if (!tab)
            return;

        tab->setMinimumSize(0, 0);
        tab->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        tab->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        tab->setAttribute(Qt::WA_StyledBackground, true);
        const bool darkTheme=qApp && qApp->property("ecuDarkTheme").toBool();
        tab->setStyleSheet(darkTheme ? QStringLiteral(
            "AnalysisTab{background:#0b0f14;color:#dce2e7;}"
            "QWidget{color:#dce2e7;}"
            "QLabel{background:transparent;border:0;color:#dce2e7;}"
            "#analysisRightPanel{background:#0f151b;border:1px solid #26313b;border-radius:0;}"
            "#analysisParametersTitle,#analysisToolsTitle{color:#ff9828;font-weight:700;padding:3px 0;border-bottom:1px solid #2b3540;}"
            "#analysisFileLabel{color:#aeb8bf;font-style:italic;}"
            "QPushButton{background:#17202a;color:#dce2e7;border:1px solid #34414d;border-radius:2px;padding:4px 8px;font-weight:600;min-height:23px;}"
            "QPushButton:hover{border-color:#ff8a1c;color:#fff;}"
            "QPushButton:pressed{background:#202b36;}"
            "QPushButton:checked{background:#ff8a1c;color:#101419;border-color:#ff9b32;}"
            "QPushButton:disabled{background:#111820;color:#5f6972;border-color:#28323b;}"
            "QScrollArea{background:#0d1218;border:0;}"
            "QScrollArea>QWidget>QWidget{background:#0d1218;}"
            "QCheckBox{spacing:6px;padding:2px 1px;color:#dce2e7;background:transparent;}"
        ) : QStringLiteral(
            "AnalysisTab{background:#ffffff;color:#202936;}"
            "QWidget{color:#202936;}"
            "QLabel{background:transparent;border:0;color:#202936;}"
            "#analysisRightPanel{background:#f8fafc;border:1px solid #ccd6df;border-radius:0;}"
            "#analysisParametersTitle,#analysisToolsTitle{color:#a95400;font-weight:700;padding:3px 0;border-bottom:1px solid #d2dce4;}"
            "#analysisFileLabel{color:#526273;font-style:italic;}"
            "QPushButton{background:#f3f6f9;color:#263442;border:1px solid #bcc9d5;border-radius:2px;padding:4px 8px;font-weight:600;min-height:23px;}"
            "QPushButton:hover{border-color:#ff8a1c;color:#202936;}"
            "QPushButton:pressed{background:#e5ecf3;}"
            "QPushButton:checked{background:#ff8a1c;color:#101419;border-color:#ff9b32;}"
            "QPushButton:disabled{background:#f4f6f8;color:#95a2ae;border-color:#d6dee6;}"
            "QScrollArea{background:#ffffff;border:0;}"
            "QScrollArea>QWidget>QWidget{background:#ffffff;}"
            "QCheckBox{spacing:6px;padding:2px 1px;color:#202936;background:transparent;}"
        ));

        const QList<QScrollArea*> scrollAreas = tab->findChildren<QScrollArea*>();
        for (QScrollArea *scroll : scrollAreas)
        {
            scroll->setFrameShape(QFrame::NoFrame);
            scroll->setWidgetResizable(true);
            if (scroll->objectName()==QStringLiteral("analysisChannelsScroll") ||
                scroll->objectName()==QStringLiteral("analysisStackScroll"))
                configureAnalysisVisibleScroll(scroll);
            if (scroll->viewport())
            {
                scroll->viewport()->setAutoFillBackground(false);
                scroll->viewport()->setStyleSheet(darkTheme ? QStringLiteral("background:#0d1218;") : QStringLiteral("background:#ffffff;"));
            }
        }

        // The TX/RX reader has its own scroll range and needs the same visible
        // orange vertical thumb as the existing Analysis scrolling panels.
        if (QPlainTextEdit *communication=tab->findChild<QPlainTextEdit*>(QStringLiteral("analysisCommunicationText")))
            configureAnalysisVisibleScroll(communication,Qt::ScrollBarAsNeeded);

        // Only the left table is styled; existing right-side controls are unchanged.
        if (QTableView *table=tab->findChild<QTableView*>(QStringLiteral("analysisValuesTable"))) {
            table->setStyleSheet(darkTheme ? QStringLiteral(
                "QTableView{background:#0d151b;color:#e5edf2;alternate-background-color:#14212a;"
                "gridline-color:#31414d;border:1px solid #31414d;selection-background-color:#68411f;}"
                "QHeaderView::section{background:#1d2b36;color:#ffb05c;border:1px solid #344452;padding:5px;font-weight:700;}"
            ) : QStringLiteral(
                "QTableView{background:#ffffff;color:#202936;alternate-background-color:#f2f6f9;"
                "gridline-color:#cbd6df;border:1px solid #cbd6df;selection-background-color:#ffe0bd;}"
                "QHeaderView::section{background:#eaf0f5;color:#9b4d00;border:1px solid #cbd6df;padding:5px;font-weight:700;}"
            ));
        }
        fitAnalysisModernSizing(tab);
    }

    static void fitAnalysisModernSizing(QWidget *tab)
    {
        if (!tab)
            return;

        const qreal scale = analysisUiScale(tab);
        if (QLayout *root = tab->layout())
        {
            const int margin = qBound(4, qRound(6.0 * scale), 8);
            root->setContentsMargins(margin, margin, margin, margin);
            root->setSpacing(margin);
            root->setSizeConstraint(QLayout::SetDefaultConstraint);
        }

        QWidget *right = tab->findChild<QWidget*>(QStringLiteral("analysisRightPanel"));
        const int rightWidth = qBound(210, qRound(tab->width() * 0.20), 300);
        if (right)
        {
            right->setMinimumWidth(rightWidth);
            right->setMaximumWidth(rightWidth);
        }

        const qreal base = tab->property("analysisBaseFontPointSize").isValid()
            ? tab->property("analysisBaseFontPointSize").toDouble()
            : 9.0;
        QFont font = tab->font();
        font.setPointSizeF(qMax<qreal>(6.5, base * scale));
        tab->setFont(font);
        tab->setProperty("analysisScale", scale);

        const int buttonHeight = qBound(22, qRound(27.0 * scale), 32);
        const QList<QPushButton*> buttons = tab->findChildren<QPushButton*>();
        for (QPushButton *button : buttons)
        {
            button->setMinimumHeight(buttonHeight);
            button->setMaximumHeight(qMax(buttonHeight, 34));
        }

        const QList<QWidget*> children = tab->findChildren<QWidget*>();
        for (QWidget *child : children)
        {
            const QString cls = QString::fromLatin1(child->metaObject()->className());
            if (cls == QStringLiteral("SingleChartWidget") || cls == QStringLiteral("ChartWidget"))
            {
                child->setMinimumHeight(qBound(105, qRound(170.0 * scale), 220));
                child->setMaximumHeight(QWIDGETSIZE_MAX);
                child->setMinimumWidth(0);
                child->setMaximumWidth(QWIDGETSIZE_MAX);
                child->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            }
        }
    }


// Labels only: the raw column keys, evidence and CSV schema are unchanged.
// Additional fields reuse the complete lot-119 catalogue; explicitly
// named common/legacy fields use the dedicated Analysis translations.
static QString analysis2JLabel(const QString &key,int numeric=0,const char *description=nullptr)
{
    static const struct {const char *key;int id;} labels[]={
        {"lambda_voltage_v",297419601},
        {"fuel_temp_c",297419602},
        {"idle_target_correction_rpm",297419603},
        {"ignition_correction_deg",297419604},
        {"coil1_ms",297419605},
        {"coil2_ms",297419606},
        {"injection_calculated1_ms",297419607},
        {"injection_calculated2_ms",297419608},
        {"injection_calculated3_ms",297419609},
        {"injection_calculated4_ms",297419610},
        {"lambda_o2_raw",297419611},
        {"fuel_raw",297419612},
        {"idle_target_rpm",297419613},
        {"idle_offset_raw10",297419614},
        {"coil1_raw",297419615},
        {"coil2_raw",297419616},
        {"injector1_raw",297419617},
        {"injector2_raw",297419618},
        {"injector3_raw",297419619},
        {"injector4_raw",297419620},
        {"_faults_current",297419621},
        {"_faults_complete",297419622}
    };
    for(const auto &label:labels)
        if(key==QString::fromLatin1(label.key))return I18n::text(label.id);
    for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()})
        for(int i=0;i<list.count;++i){
            const auto &f=list.rows[i];
            if(key!=QString::fromLatin1(f.key))continue;
            return f.rawLabel?I18n::mems2JAdditionalLabel(key,QString::fromUtf8(f.rawLabel)):I18n::text(f.label);
        }
    return description?QString::fromUtf8(description):numeric?I18n::text(numeric):key;
}

static QString friendlyColumnName(const QString &rawName)
{
    const QString naName=Mems16Na::Analysis::label(rawName);
    if(!naName.isEmpty())return naName;
    QMap<QString, QString> names;
    {
        names["80x01-02_engine-rpm"] = I18n::text(6400);
        names["80x03_coolant_temp"] = I18n::text(6401);
        names["80x04_ambient_temp"] = I18n::text(6402);
        names["80x05_intake_air_temp"] = I18n::text(6403);
        names["80x06_fuel_temp"] = I18n::text(6404);
        names["80x07_map_kpa"] = I18n::text(6405);
        names["80x08_battery_voltage"] = I18n::text(6406);
        names["80x09_throttle_pot"] = I18n::text(2971905);
        names["80x0A_idle_switch"] = I18n::text(6408);
        names["80x0C_park_neutral_switch"] = I18n::text(6409);
        names["80x0D-0E_fault_codes"] = I18n::text(6410);
        names["80x0F_idle_set_point"] = I18n::text(6411);
        names["80x10_idle_hot"] = I18n::text(6412);
        names["80x12_iac_position"] = I18n::text(2971906);
        names["80x13-14_idle_error"] = I18n::text(6414);
        names["80x15_ignition_advance_offset"] = I18n::text(6415);
        names["80x16_ignition_advance"] = I18n::text(6416);
        names["80x17-18_coil_time"] = I18n::text(6417);
        names["80x19_crankshaft_position_sensor"] = I18n::text(6418);
        names["7dx01_ignition_switch"] = I18n::text(6419);
        names["7dx02_throttle_angle"] = I18n::text(2971907);
        names["7dx04_air_fuel_ratio"] = I18n::text(6421);
        names["7dx05_dtc2"] = I18n::text(6422);
        names["7dx06_lambda_voltage"] = I18n::text(6423);
        names["7dx07_lambda_sensor_frequency"] = I18n::text(6424);
        names["7dx08_lambda_sensor_dutycycle"] = I18n::text(6425);
        names["7dx09_lambda_sensor_status"] = I18n::text(6426);
        names["7dx0A_closed_loop"] = I18n::text(6427);
        names["7dx0B_long_term_fuel_trim"] = I18n::text(2971902);
        names["7dx0C_short_term_fuel_trim"] = I18n::text(2971908);
        names["7dx0D_carbon_canister_dutycycle"] = I18n::text(6430);
        names["7dx0E_dtc3"] = I18n::text(6431);
        names["7dx0F_idle_base_pos"] = I18n::text(6432);
        names["7dx11_dtc4"] = I18n::text(6433);
        names["7dx12_ignition_advance2"] = I18n::text(2971909);
        names["7dx13_idle_speed_offset"] = I18n::text(2971910);
        names["7dx14-15_idle_error_hot_corrected"] = I18n::text(6436);
        names["7dx14-15_raw"] = I18n::text(6437);
        names["7dx16_dtc5"] = I18n::text(6438);
    }
    if (names.contains(rawName)) return names.value(rawName);
    if (rawName.contains("_uk") || rawName.contains("uk1") || rawName.contains("uk2"))
        return I18n::text(6439).arg(rawName);
    return rawName;
}

static QStringList diagnosticRawNames()
{
    return QStringList()
        << "80x01-02_engine-rpm" << "80x03_coolant_temp" << "80x04_ambient_temp"
        << "80x05_intake_air_temp" << "80x06_fuel_temp" << "80x07_map_kpa"
        << "80x08_battery_voltage" << "80x09_throttle_pot" << "80x0A_idle_switch"
        << "80x0B_uk1" << "80x0C_park_neutral_switch" << "80x0D-0E_fault_codes"
        << "80x0F_idle_set_point" << "80x10_idle_hot" << "80x11_uk2"
        << "80x12_iac_position" << "80x13-14_idle_error" << "80x15_ignition_advance_offset"
        << "80x16_ignition_advance" << "80x17-18_coil_time" << "80x19_crankshaft_position_sensor"
        << "80x1A_uk4" << "80x1B_uk5"
        << "7dx01_ignition_switch" << "7dx02_throttle_angle" << "7dx03_uk6"
        << "7dx04_air_fuel_ratio" << "7dx05_dtc2" << "7dx06_lambda_voltage"
        << "7dx07_lambda_sensor_frequency" << "7dx08_lambda_sensor_dutycycle"
        << "7dx09_lambda_sensor_status" << "7dx0A_closed_loop"
        << "7dx0B_long_term_fuel_trim" << "7dx0C_short_term_fuel_trim"
        << "7dx0D_carbon_canister_dutycycle" << "7dx0E_dtc3" << "7dx0F_idle_base_pos"
        << "7dx10_uk7" << "7dx11_dtc4" << "7dx12_ignition_advance2"
        << "7dx13_idle_speed_offset" << "7dx14-15_idle_error_hot_corrected"
        << "7dx14-15_raw" << "7dx16_dtc5" << "7dx17_uk11" << "7dx18_uk12"
        << "7dx19_uk13" << "7dx1A_uk14" << "7dx1B_uk15" << "7dx1C_uk16"
        << "7dx1D_uk1A" << "7dx1E_uk1B" << "7dx1F_uk1C";
}

static QVector<double> diagnosticValues(const mems_data *d)
{
    QVector<double> v;
    if (!d) return v;
    const int raw7d1415 = LegacyHotIdle::raw(d->idle_error2,d->uk10);
    v << d->engine_rpm
      << (int(d->coolant_temp) - 55) << (int(d->ambient_temp) - 55)
      << (int(d->intake_air_temp) - 55) << (int(d->fuel_temp) - 55)
      << d->map_kpa << (d->battery_voltage / 10.0) << (d->throttle_pot * 0.02)
      << d->idle_switch << d->uk1 << d->park_neutral_switch
      << (((quint16)d->dtc1 << 8) | d->dtc0)
      << d->idle_set_point << d->idle_hot << d->uk2 << d->iac_position << d->idle_error
      << d->ignition_advance_offset << ((d->ignition_advance * 0.5) - 24.0)
      << (d->coil_time * 0.002) << d->uk3 << d->uk4 << d->uk5
      << d->ignition_switch << d->throttle_angle << d->uk6 << d->air_fuel_ratio << d->dtc2
      << (d->lambda_voltage * 5.0) << d->lambda_sensor_frequency << d->lambda_sensor_dutycycle
      << d->lambda_sensor_status << d->closed_loop << d->long_term_fuel_trim
      << d->short_term_fuel_trim << d->carbon_canister_dutycycle << d->dtc3
      << d->idle_base_pos << d->uk7 << d->dtc4 << d->ignition_advance2
      << d->idle_speed_offset << LegacyHotIdle::corrected(raw7d1415,d->idle_hot) << raw7d1415
      << d->dtc5 << d->uk11 << d->uk12 << d->uk13 << d->uk14 << d->uk15 << d->uk16
      << d->uk1A << d->uk1B << d->uk1C;
    return v;
}

static void drawEmptyMessage(QPainter &p, const QRect &r, const QString &message)
{
    p.setPen((qApp && qApp->property("ecuDarkTheme").toBool()) ? QColor("#8a93a6") : QColor("#475564"));
    p.drawText(r, Qt::AlignCenter | Qt::TextWordWrap, message);
}

struct AxisSpec
{
    double minimum;
    double maximum;
    double step;
    int decimals;
};

static bool chartNameIs(const QString &name, int textId)
{
    return name == I18n::text(textId);
}

static bool isBinarySignal(const QString &name)
{
    return chartNameIs(name, 6408) ||
           chartNameIs(name, 6409) ||
           chartNameIs(name, 6418) ||
           chartNameIs(name, 6419) ||
           chartNameIs(name, 6426) ||
           chartNameIs(name, 6427);
}

static bool isFixedPercentSignal(const QString &name)
{
    return chartNameIs(name, 6407) ||
           chartNameIs(name, 6413) ||
           chartNameIs(name, 6425) ||
           chartNameIs(name, 6430);
}

static bool isZeroBasedSignal(const QString &name)
{
    return chartNameIs(name, 6400) ||
           chartNameIs(name, 6405) ||
           chartNameIs(name, 6410) ||
           chartNameIs(name, 6411) ||
           chartNameIs(name, 6412) ||
           chartNameIs(name, 6417) ||
           chartNameIs(name, 6421) ||
           chartNameIs(name, 6422) ||
           chartNameIs(name, 6423) ||
           chartNameIs(name, 6424) ||
           chartNameIs(name, 6431) ||
           chartNameIs(name, 6432) ||
           chartNameIs(name, 6433) ||
           chartNameIs(name, 6437) ||
           chartNameIs(name, 6438);
}

static bool isIntegerSignal(const QString &name)
{
    return chartNameIs(name, 6400) ||
           chartNameIs(name, 6410) ||
           chartNameIs(name, 6411) ||
           chartNameIs(name, 6412) ||
           chartNameIs(name, 6418) ||
           chartNameIs(name, 6419) ||
           chartNameIs(name, 6422) ||
           chartNameIs(name, 6426) ||
           chartNameIs(name, 6427) ||
           chartNameIs(name, 6431) ||
           chartNameIs(name, 6432) ||
           chartNameIs(name, 6433) ||
           chartNameIs(name, 6437) ||
           chartNameIs(name, 6438);
}

static double minimumUsefulSpan(const QString &name)
{
    if (chartNameIs(name, 6400))
        return 500.0;
    if (chartNameIs(name, 6401) || chartNameIs(name, 6402) ||
        chartNameIs(name, 6403) || chartNameIs(name, 6404))
        return 2.0;
    if (chartNameIs(name, 6406))
        return 0.8;
    if (chartNameIs(name, 6417))
        return 0.5;
    if (isIntegerSignal(name))
        return 4.0;
    return 1.0;
}

static double niceStep(double rawStep)
{
    if (rawStep <= 0.0)
        return 1.0;

    const double exponent = qFloor(qLn(rawStep) / qLn(10.0));
    const double power = qPow(10.0, exponent);
    const double fraction = rawStep / power;

    double niceFraction = 1.0;
    if (fraction <= 1.0)
        niceFraction = 1.0;
    else if (fraction <= 2.0)
        niceFraction = 2.0;
    else if (fraction <= 2.5)
        niceFraction = 2.5;
    else if (fraction <= 5.0)
        niceFraction = 5.0;
    else
        niceFraction = 10.0;

    return niceFraction * power;
}

static int decimalsForStep(double step)
{
    if (step >= 1.0)
        return 0;
    if (step >= 0.1)
        return 1;
    if (step >= 0.01)
        return 2;
    return 3;
}

static AxisSpec axisForChart(const QString &name, const QVector<double> &values)
{
    if (isBinarySignal(name))
        return { 0.0, 1.0, 1.0, 0 };

    if (isFixedPercentSignal(name))
        return { 0.0, 100.0, 25.0, 0 };

    double rawMin=0.0,rawMax=0.0;
    bool found=false;
    for(double value:values) {
        if(!qIsFinite(value))continue;
        if(!found){rawMin=rawMax=value;found=true;}
        else {rawMin=qMin(rawMin,value);rawMax=qMax(rawMax,value);}
    }

    const bool zeroBased = isZeroBasedSignal(name);
    const bool integerSignal = isIntegerSignal(name);
    const double minSpan = minimumUsefulSpan(name);
    double span = rawMax - rawMin;

    if (zeroBased && rawMin >= 0.0)
    {
        rawMin = 0.0;
        rawMax = qMax(rawMax * 1.08, minSpan);
    }
    else if (span < minSpan)
    {
        const double center = (rawMin + rawMax) * 0.5;
        rawMin = center - minSpan * 0.5;
        rawMax = center + minSpan * 0.5;
    }
    else
    {
        const double padding = span * 0.08;
        rawMin -= padding;
        rawMax += padding;
    }

    span = rawMax - rawMin;
    double step = niceStep(span / 4.0);
    if (integerSignal && step < 1.0)
        step = 1.0;

    double minimum = qFloor(rawMin / step) * step;
    double maximum = qCeil(rawMax / step) * step;

    if (zeroBased && minimum < 0.0)
        minimum = 0.0;
    if (maximum <= minimum)
        maximum = minimum + step;

    return { minimum, maximum, step, decimalsForStep(step) };
}

static void paintAnalysisChart(SingleChartWidget *chart)
{
    if (!chart)
        return;

    QPainter painter(chart);
    painter.setRenderHint(QPainter::Antialiasing);
    const bool darkTheme=qApp && qApp->property("ecuDarkTheme").toBool();
    painter.fillRect(chart->rect(), (darkTheme?QColor("#0b1116"):QColor("#ffffff")));

    const QString &name = chart->chartName();
    const QColor &curveColor = chart->chartColor();
    const QVector<double> &time = chart->chartTime();
    const QVector<double> &values = chart->chartValues();

    painter.setPen((darkTheme?QColor("#e7edf0"):QColor("#101820")));
    QFont titleFont = painter.font();
    titleFont.setBold(true);
    titleFont.setPointSize(9);
    painter.setFont(titleFont);
    painter.drawText(QRect(0, 4, chart->width(), 18), Qt::AlignHCenter, name);

    const int leftMargin = 55;
    const int rightMargin = 10;
    const int topMargin = 26;
    const int bottomMargin = 20;
    const QRect plotRect(leftMargin, topMargin,
                         chart->width() - leftMargin - rightMargin,
                         chart->height() - topMargin - bottomMargin);

    painter.setPen(QPen((darkTheme?QColor("#35414b"):QColor("#bac6d0")), 1));
    painter.setBrush((darkTheme?QColor("#151d23"):QColor("#ffffff")));
    painter.drawRect(plotRect);

    if (time.isEmpty() || values.isEmpty())
    {
        painter.setPen((darkTheme?QColor("#aab5bd"):QColor("#344250")));
        painter.drawText(plotRect, Qt::AlignCenter, I18n::text(6440));
        return;
    }

    auto range=MemsStructuredSample::replayTimeRange(time);
    MemsStructuredSample::plotEventRange2J(time,values,range);
    const double tMin = range.minimum;
    const double tMax = range.maximum;
    const double tSpan = (tMax - tMin) > 0.0001 ? (tMax - tMin) : 1.0;

    const AxisSpec axis = axisForChart(name, values);
    const double vSpan = axis.maximum - axis.minimum;

    QFont axisFont = painter.font();
    axisFont.setBold(false);
    axisFont.setPointSize(7);
    painter.setFont(axisFont);

    const int tickCount = qMax(2, int(qRound(vSpan / axis.step)) + 1);
    for (int i = 0; i < tickCount; ++i)
    {
        const double value = axis.maximum - axis.step * i;
        if (value < axis.minimum - axis.step * 0.001)
            break;
        const double fraction = (axis.maximum - value) / vSpan;
        const int y = plotRect.top() + qRound(plotRect.height() * fraction);

        painter.setPen((darkTheme?QColor("#2a343d"):QColor("#dbe3e9")));
        painter.drawLine(plotRect.left(), y, plotRect.right(), y);

        painter.setPen((darkTheme?QColor("#aab5bd"):QColor("#344250")));
        painter.drawText(QRect(0, y - 8, leftMargin - 6, 16),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(value, 'f', axis.decimals));
    }

    painter.setPen(QPen(curveColor, 2));
    QPolygonF poly;
    const int count = qMin(time.count(), values.count());
    for (int i = 0; i < count; ++i)
    {
        const bool backwards=i>0&&MemsStructuredSample::replayTimeDiscontinuity(time[i-1],time[i]);
        const bool skipped=MemsStructuredSample::isNoNewPlotReceipt(values[i]);
        if(backwards||(!qIsFinite(values[i])&&!skipped)) {
            if(poly.size()==1)painter.drawPoint(poly.first());
            else if(poly.size()>1)painter.drawPolyline(poly);
            poly.clear();
        }
        if(!qIsFinite(values[i]))continue;
        const double xFraction = (time[i] - tMin) / tSpan;
        const double yFraction = (values[i] - axis.minimum) / vSpan;
        const double x = plotRect.left() + xFraction * plotRect.width();
        const double y = plotRect.bottom() - yFraction * plotRect.height();
        poly << QPointF(x, y);
    }
    if(poly.size()==1)painter.drawPoint(poly.first());
    else if(poly.size()>1)painter.drawPolyline(poly);

    painter.setPen((darkTheme?QColor("#aab5bd"):QColor("#344250")));
    for (int i = 0; i <= 5; ++i)
    {
        const double t = tMin + (tSpan * i) / 5.0;
        const int x = plotRect.left() + (plotRect.width() * i) / 5;
        painter.drawText(QRect(x - 30, plotRect.bottom() + 2, 60, 16),
                         Qt::AlignCenter,
                         QStringLiteral("%1 s").arg(t - tMin, 0, 'f', 0));
    }

    if (chart->chartHasCursor() && chart->chartCursorX() >= plotRect.left() &&
        chart->chartCursorX() <= plotRect.right())
    {
        const int cursorX = chart->chartCursorX();
        painter.setPen(QPen((darkTheme?QColor("#7f8b94"):QColor("#526170")), 1, Qt::DashLine));
        painter.drawLine(cursorX, plotRect.top(), cursorX, plotRect.bottom());

        const double xFraction = double(cursorX - plotRect.left()) / double(plotRect.width());
        const double tAtCursor = tMin + xFraction * tSpan;
        int index = -1;
        double best = 1e18;
        for (int i = 0; i < qMin(time.count(),values.count()); ++i)
        {
            if(MemsStructuredSample::isNoNewPlotReceipt(values[i]))continue;
            const double distance = qAbs(time[i] - tAtCursor);
            if (distance < best)
            {
                best = distance;
                index = i;
            }
        }

        if (index >= 0 && index < values.count())
        {
            const int valueDecimals = qMax(1, axis.decimals);
            const QString label = qIsFinite(values[index])?QString::number(values[index], 'f', valueDecimals):I18n::text(29000);
            QFontMetrics metrics(axisFont);
            const int textWidth = metrics.horizontalAdvance(label) + 10;
            int boxX = cursorX + 6;
            if (boxX + textWidth > plotRect.right())
                boxX = cursorX - 6 - textWidth;

            painter.setPen(QPen((darkTheme?QColor("#3a4650"):QColor("#c4ced7")), 1));
            painter.setBrush((darkTheme?QColor("#0a1015"):QColor("#ffffff")));
            painter.drawRect(boxX, plotRect.top() + 4, textWidth, 16);
            painter.setPen(curveColor);
            painter.drawText(QRect(boxX + 5, plotRect.top() + 4, textWidth - 5, 16),
                             Qt::AlignVCenter | Qt::AlignLeft, label);
        }
    }
}

static void updateAnalysisEmpty(QWidget *analysis,QLabel *fileLabel,QLabel *empty)
{
    if(!analysis || !empty) return;
    const bool noFile=!fileLabel || fileLabel->text()==I18n::text(6443);
    empty->setVisible(noFile);
}

static void configureNativeAnalysis(QWidget *analysis)
{
    if(!analysis) return;

    // The AnalysisTab constructor owns the SINGLE header row. The former
    // native styling pass created a second header and REPARENTED Load CSV/TXT
    // out of the row, causing the exact 45px misalignment seen on Windows.
    // This pass now styles and sizes the existing header only.
    QWidget *topBar=analysis->findChild<QWidget*>(QStringLiteral("analysisTopBar"));
    QWidget *rightPanel=analysis->findChild<QWidget*>(QStringLiteral("analysisRightPanel"));
    QLabel *fileLabel=analysis->findChild<QLabel*>(QStringLiteral("analysisFileLabel"));
    if(!topBar || !rightPanel)return;

    QWidget *files=analysis->findChild<QWidget*>(QStringLiteral("analysisFileToolbar"));
    QWidget *modes=analysis->findChild<QWidget*>(QStringLiteral("analysisViewModeControls"));
    QPushButton *load=analysis->findChild<QPushButton*>(QStringLiteral("analysisLoadButton"));
    if(files && modes && load && fileLabel){
        // Reserve the same width to the right as the file controls take on
        // the left. The maximum file-name width shrinks on 1200px screens,
        // keeping the two mode buttons truly centred without overlay.
        const int inner=analysis->width()-36;
        const int modeWidth=modes->sizeHint().width();
        const int fileWidth=qMax(85,(inner-modeWidth)/2-load->sizeHint().width()-20);
        fileLabel->setWordWrap(false);
        fileLabel->setMaximumWidth(qBound(85,fileWidth,260));
        // The filename is already visible; suppress its redundant HELP bubble.
        fileLabel->setToolTip(QString());
        if(QGridLayout *grid=qobject_cast<QGridLayout*>(topBar->layout()))
            grid->setColumnMinimumWidth(2,files->sizeHint().width());
    }

    topBar->setStyleSheet((qApp && qApp->property("ecuDarkTheme").toBool()) ? QStringLiteral("#analysisTopBar{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #18232b,stop:1 #0d151b);border:1px solid #2d3943;border-left:3px solid #ff7a00;border-radius:6px;}") : QStringLiteral("#analysisTopBar{background:#f7f9fb;border:1px solid #cbd6df;border-left:3px solid #ff7a00;border-radius:6px;}"));
    rightPanel->setStyleSheet((qApp && qApp->property("ecuDarkTheme").toBool()) ? QStringLiteral("#analysisRightPanel{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #131c23,stop:1 #091116);border:1px solid #2d3943;border-radius:6px;}") : QStringLiteral("#analysisRightPanel{background:#f8fafc;border:1px solid #cbd6df;border-radius:6px;}"));
    topBar->setFixedHeight(qBound(34,analysis->height()/13,43));
    const int rightW=qBound(205,qRound(analysis->width()*0.21),300);
    rightPanel->setMinimumWidth(rightW); rightPanel->setMaximumWidth(rightW);

    QScrollArea *stack=analysis->findChild<QScrollArea*>(QStringLiteral("analysisStackScroll"));
    if(stack && stack->widget()) {
        stack->setFrameShape(QFrame::NoFrame); stack->setWidgetResizable(true);
        configureAnalysisVisibleScroll(stack);
        QLabel *empty=stack->widget()->findChild<QLabel*>(QStringLiteral("analysisEmptyState"),Qt::FindDirectChildrenOnly);
        if(!empty) {
            empty=new QLabel(I18n::text(6443)+QStringLiteral("\n\n")+I18n::text(6442),stack->widget());
            empty->setObjectName(QStringLiteral("analysisEmptyState"));
            empty->setAlignment(Qt::AlignCenter); empty->setWordWrap(true);
            empty->setStyleSheet((qApp && qApp->property("ecuDarkTheme").toBool()) ? QStringLiteral("color:#8f9da6;background:#0c141a;border:1px dashed #34424d;border-radius:8px;padding:28px;font-size:13px;") : QStringLiteral("color:#475564;background:#ffffff;border:1px dashed #c3cfd9;border-radius:8px;padding:28px;font-size:13px;"));
            if(QVBoxLayout *vl=qobject_cast<QVBoxLayout*>(stack->widget()->layout())) vl->insertWidget(0,empty,1,Qt::AlignCenter);
        }
        updateAnalysisEmpty(analysis,fileLabel,empty);
        if(!analysis->findChild<QTimer*>(QStringLiteral("analysisEmptyTimer"))) {
            QTimer *timer=new QTimer(analysis); timer->setObjectName(QStringLiteral("analysisEmptyTimer")); timer->setInterval(350);
            QObject::connect(timer,&QTimer::timeout,analysis,[analysis,fileLabel,empty](){updateAnalysisEmpty(analysis,fileLabel,empty);}); timer->start();
        }
    }
}

} // namespace

SingleChartWidget::SingleChartWidget(const QString &name, const QColor &color, QWidget *parent)
    : QWidget(parent), m_name(name), m_color(color), m_hasCursor(false), m_cursorX(0)
{
    setMinimumHeight(150);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
}

void SingleChartWidget::setData(const QVector<double> &time, const QVector<double> &values)
{
    m_time = time;
    m_values = values;
    update();
}

void SingleChartWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_hasCursor = true;
    m_cursorX = event->pos().x();
    update();
}

void SingleChartWidget::leaveEvent(QEvent *event)
{
    Q_UNUSED(event);
    m_hasCursor = false;
    update();
}

// Authoritative chart drawing: previously intercepted by a global Paint
// event filter. This native method renders exactly the same chart.
void SingleChartWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    paintAnalysisChart(this);
}
