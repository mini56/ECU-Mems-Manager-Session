#ifndef ANALYSISTAB_H
#define ANALYSISTAB_H

#include <QWidget>
#include <QVector>
#include <QStringList>
#include <QColor>
#include <QCheckBox>
#include <QComboBox>
#include <QPlainTextEdit>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QMap>
#include <QVariantMap>
#include <QElapsedTimer>
#include <QFileInfo>
#include "rosco.h"
#include "mems16na_session_evidence.h"

class QButtonGroup;
class QTableView;
class QStackedWidget;
class AnalysisValuesTableModel;

class SingleChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SingleChartWidget(const QString &name, const QColor &color, QWidget *parent = 0);
    void setData(const QVector<double> &time, const QVector<double> &values);
    const QString &chartName() const { return m_name; }
    const QColor &chartColor() const { return m_color; }
    const QVector<double> &chartTime() const { return m_time; }
    const QVector<double> &chartValues() const { return m_values; }
    bool chartHasCursor() const { return m_hasCursor; }
    int chartCursorX() const { return m_cursorX; }
protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
private:
    QString m_name;
    QColor m_color;
    QVector<double> m_time;
    QVector<double> m_values;
    bool m_hasCursor;
    int m_cursorX;
};

class ChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ChartWidget(QWidget *parent = 0);
    void setData(const QVector<double> &time,
                 const QVector<QVector<double> > &series,
                 const QStringList &names,
                 const QVector<QColor> &colors,
                 const QVector<QVector<double>> &fieldTimes = {});
    void setVisible(int index, bool visible);
    void clearData();
protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
private:
    QVector<double> m_time;
    QVector<QVector<double> > m_series;
    QVector<QVector<double>> m_fieldTimes;
    QStringList m_names;
    QVector<QColor> m_colors;
    QVector<bool> m_visible;
    bool m_hasCursor;
    int m_cursorX;
};

class AnalysisTab : public QWidget
{
    Q_OBJECT
public:
    enum LiveSource {
        FileSource,
        DiagnosticLiveSource,
        InjectionLiveSource
    };

    explicit AnalysisTab(QWidget *parent = 0);
    void loadFile(const QString &path);
    // Initial picker only; manual imports still use the existing parser.
    static bool isMeasurementFile(const QString &path);
    static QString latestMeasurementDirectory(const QFileInfoList &newestFirst,const QString &fallback);

    bool diagnosticLiveSelected() const { return m_liveSource == DiagnosticLiveSource; }
    bool injectionLiveSelected() const { return m_liveSource == InjectionLiveSource; }
    bool fileSourceSelected() const { return m_liveSource == FileSource; }
    void selectDiagnosticLive(bool notify = true);
    void selectInjectionLive(bool notify = true);
    void setDiagnosticLiveAvailable(bool available);
    void setInjectionRamReadAvailable(bool available, const QString &reason = QString());
    void appendDiagnosticData(const mems_data *data, const Mems16Na::SessionEvidence *na = nullptr,qint64 receivedAt=0);
    void appendStructuredDiagnosticData(const QVariantMap &values,const QString &family,
                                        const Mems16Na::SessionEvidence *ordinary=nullptr);
    void appendInjectionSample(double finalMs, double baseMs, double transientMs,
                               quint16 baseRaw, quint16 transientRaw, bool transientActive,
                               bool transientRawReceived,bool stateKnown);

signals:
    void liveSourceRequested(bool injectionMode);
    // Separate from the legacy mode-4 request: also emitted for silent
    // source selection on a tab transition and for successful file loads.
    void acquisitionSourceChanged();

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onLoadFileClicked();
    void onCheckboxToggled(bool checked);
    void onSelectAllClicked();
    void onSelectNoneClicked();
    void onOverlayToggled(bool checked);
    void onDiagnosticLiveClicked();
    void onInjectionLiveClicked();

private:
    void parseCsv(const QString &path);
    void rebuildCheckboxes();
    void updateChartVisibility();
    void addStackedChart(int index);
    void removeStackedChart(int index);
    void rebuildOverlayChart();
    void onViewModeToggled(bool columns);
    void refreshCommunicationFiles();
    void showCommunicationFile(const QString &path);
    void syncTableColumns();
    void prepareDiagnosticLive();
    void prepareNaLive(const Mems16Na::SessionEvidence &na);
    QString m_naLiveIdentity;
    bool m_naLiveReset = true;
    QVariantMap m_structuredReceivedAt,m_structuredReceivedValues,m_structuredReceivedSequences;
    // Keep distinct existing channel schemas across valid frame-length changes.
    struct LiveHistory {
        QVector<double> time;
        QVector<QVector<double>> columns;
        QStringList rawNames,timeTexts;
        QVector<QStringList> columnTexts;
        QVariantMap receipts,receiptValues,receiptSequences;
        QElapsedTimer clock;
    };
    QMap<QString,LiveHistory> m_ordinaryLiveHistories;
    QString m_ordinaryLiveSchema;
    Mems16Na::SessionEvidence m_ordinaryLiveEvidence;
    void resetOrdinaryLiveHistory();
    void checkOrdinaryLiveIdentity(const Mems16Na::SessionEvidence *evidence);
    void saveOrdinaryLiveHistory();
    void restoreOrdinaryLiveHistory(const QString &schema);
    void prepareInjectionLive();
    void appendLiveRow(const QVector<double> &values,const QVector<qint64> &receiptTimes = {});
    const QVector<double> &plotTimeForColumn(int index) const;
    qint64 m_plotEpoch2J = 0;
    QVector<QVector<double>> m_plotTimes2J;
    void refreshLiveCharts();
    void setLiveButtons(bool diagnostic, bool injection);

    QLabel *m_fileLabel;
    QPushButton *m_loadButton;
    QPushButton *m_selectAllButton;
    QPushButton *m_selectNoneButton;
    QPushButton *m_overlayButton;
    QPushButton *m_diagnosticLiveButton;
    QPushButton *m_injectionLiveButton;
    QButtonGroup *m_liveButtonGroup;

    QScrollArea *m_checkboxScrollArea;
    QWidget *m_checkboxContainer;
    QVBoxLayout *m_checkboxLayout;

    QPushButton *m_viewModeButton; // Columns, retained name for existing tests
    QPushButton *m_curvesModeButton;
    QPushButton *m_communicationsModeButton;
    QPushButton *m_communicationOpenButton;
    QComboBox *m_communicationFiles;
    QPlainTextEdit *m_communicationText;
    QWidget *m_chartPanel;
    QStackedWidget *m_leftStack;
    QTableView *m_valuesTable;
    AnalysisValuesTableModel *m_valuesModel;
    QScrollArea *m_stackScrollArea;
    QWidget *m_stackContainer;
    QVBoxLayout *m_stackLayout;
    QMap<int, SingleChartWidget*> m_stackedCharts;

    ChartWidget *m_overlayChart;
    bool m_overlayMode;
    LiveSource m_liveSource;
    QElapsedTimer m_liveClock;

    QVector<double> m_time;
    QVector<QVector<double> > m_columns;
    QStringList m_columnNames;
    QStringList m_rawColumnNames;
    QStringList m_originalTimeTexts;
    QVector<QStringList> m_originalColumnTexts;
    // Indexed by the original column; a null slot is non-plot metadata
    // in 2J replay. Never renumber a measurement after a metadata column.
    QVector<QCheckBox*> m_checkboxes;
    QVector<QColor> m_colors;
};

#endif // ANALYSISTAB_H
