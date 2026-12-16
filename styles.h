#ifndef STYLES_H
#define STYLES_H

#include <QString>

// One geometry and palette for every native scrollbar, including dialogs.
constexpr int kSessionScrollBarExtent=9;
inline QString sessionScrollBarStyle(bool dark)
{
    return QStringLiteral(
        "QScrollBar:vertical{background:%1;width:%2px;margin:0;border:0;padding:0;}"
        "QScrollBar:horizontal{background:%1;height:%2px;margin:0;border:0;padding:0;}"
        "QScrollBar::handle:vertical{background:#ff8a22;border:0;border-radius:4px;min-height:28px;margin:0;}"
        "QScrollBar::handle:horizontal{background:#ff8a22;border:0;border-radius:4px;min-width:28px;margin:0;}"
        "QScrollBar::handle:hover{background:#ffb05a;}"
        "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
        "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0;}"
        "QScrollBar::add-page,QScrollBar::sub-page{background:transparent;}"
    ).arg(dark?QStringLiteral("#202a32"):QStringLiteral("#e0e5eb")).arg(kSessionScrollBarExtent);
}

// Shared native tooltip appearance, used by all shell variants.
inline QString helpTooltipStyle(bool dark)
{
    return QStringLiteral("QTipLabel, QToolTip {\n"
        "    background-color: %1;\n"
        "    color: %2;\n"
        "    border: 1px solid #ff8a22;\n"
        "    padding: 6px 9px;\n"
        "    border-radius: 8px;\n"
        "}\n").arg(dark?QStringLiteral("#000000"):QStringLiteral("#ffffff"),
                   dark?QStringLiteral("#ffffff"):QStringLiteral("#000000"));
}

// Shared controls: reuse the existing orange chevron resource and shell palette.
inline QString sessionComboArrowStyle(){
    return QStringLiteral("QComboBox{padding-right:26px;}QComboBox::drop-down{border:none;width:24px;subcontrol-origin:padding;subcontrol-position:top right;}QComboBox::down-arrow{image:url(:/icons/options_combo_chevron.png);width:12px;height:8px;}");
}
inline QString sessionWorkshopButtonStyle(bool dark,bool primary){
    const QString normal=dark?QStringLiteral("qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #1b252c,stop:1 #111920)"):QStringLiteral("#f3f6f9");
    return QStringLiteral("QPushButton{background:%1;color:%2;border:1px solid %3;border-radius:5px;padding:5px 10px;font-weight:650;}QPushButton:hover{border-color:#ff8a1c;background:%4;}QPushButton:pressed{background:%5;}QPushButton:disabled{background:%6;color:%7;border-color:%8;}")
        .arg(primary?QStringLiteral("#ff941f"):normal,primary?QStringLiteral("#151515"):dark?QStringLiteral("#eaf0f3"):QStringLiteral("#263442"),
            primary?QStringLiteral("#d87c12"):dark?QStringLiteral("#35434e"):QStringLiteral("#bfcbd7"),
            primary?QStringLiteral("#ffb354"):dark?QStringLiteral("#202a31"):QStringLiteral("#e6edf5"),
            primary?QStringLiteral("#dd7a12"):dark?QStringLiteral("#0b1116"):QStringLiteral("#d9e1e9"),
            dark?QStringLiteral("#141b20"):QStringLiteral("#f3f5f8"),dark?QStringLiteral("#63707a"):QStringLiteral("#9ca8b5"),dark?QStringLiteral("#27313a"):QStringLiteral("#d6dce2"));
}
inline QString sessionWorkshopGroupStyle(bool dark){
    return QStringLiteral("QGroupBox{background:%1;color:%2;border:1px solid %3;border-radius:6px;margin-top:15px;font-weight:700;}QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 6px;color:%4;}")
        .arg(dark?QStringLiteral("#10171e"):QStringLiteral("#f7f9fb"),dark?QStringLiteral("#e7edf0"):QStringLiteral("#202936"),dark?QStringLiteral("#35434e"):QStringLiteral("#d9e1e9"),dark?QStringLiteral("#ffa149"):QStringLiteral("#a95800"));
}
// Feuille de style moderne - thème clair
static const QString STYLE_LIGHT = R"(
QWidget {
    background-color: #ffffff;
    color: #1f2430;
    font-family: "Segoe UI", "Helvetica Neue", Arial, sans-serif;
    /* Widget-level approved font sizes remain authoritative. */
}
QMainWindow, QDialog {
    background-color: #ffffff;
}
QGroupBox {
    background-color: #ffffff;
    border: 1px solid #dcdfe4;
    border-radius: 8px;
    margin-top: 14px;
    padding: 10px;
    font-weight: 600;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 12px;
    padding: 0 6px;
    color: #2f6fed;
}
QLabel {
    background-color: transparent;
}
QPushButton {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #7bb8ff, stop:0.49 #2f7dff, stop:0.5 #1f66e6, stop:1 #1653c2);
    color: #ffffff;
    border: 1px solid #14479e;
    border-radius: 8px;
    padding: 6px 16px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #96c8ff, stop:0.49 #4a90ff, stop:0.5 #2f7ded, stop:1 #1f66c8);
}
QPushButton:pressed {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #1653c2, stop:0.5 #1f66e6, stop:0.51 #2f7dff, stop:1 #7bb8ff);
    padding-top: 7px;
}
QPushButton:disabled {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #f2f3f5, stop:0.5 #dfe2e8, stop:1 #cdd1d8);
    color: #9aa0ab;
    border: 1px solid #c7cbd4;
}
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox {
    background-color: #ffffff;
    border: 1px solid #d3d7de;
    border-radius: 5px;
    padding: 4px 6px;
    selection-background-color: #2f6fed;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
    border: 1px solid #2f6fed;
}
QComboBox::drop-down {
    border: none;
    width: 20px;
}
QComboBox QAbstractItemView {
    background-color: #ffffff;
    border: 1px solid #d3d7de;
    selection-background-color: #2f6fed;
    selection-color: #ffffff;
}
QCheckBox, QRadioButton {
    spacing: 6px;
}
QTabWidget::pane {
    border: 1px solid #dcdfe4;
    border-radius: 8px;
    background-color: #ffffff;
    top: -1px;
}
QTabBar::tab {
    background-color: #e7e9ee;
    color: #565d6b;
    border: 1px solid #dcdfe4;
    border-bottom: none;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
    padding: 8px 18px;
    margin-right: 2px;
    font-weight: 600;
}
QTabBar::tab:selected {
    background-color: #ffffff;
    color: #2f6fed;
}
QTabBar::tab:hover {
    color: #2f6fed;
}
QMenuBar {
    background-color: #ffffff;
    border-bottom: 1px solid #dcdfe4;
}
QMenuBar::item:selected {
    background-color: #e7edfd;
    border-radius: 4px;
}
QMenu {
    background-color: #ffffff;
    border: 1px solid #dcdfe4;
}
QMenu::item:selected {
    background-color: #2f6fed;
    color: #ffffff;
}
QStatusBar {
    background-color: #ffffff;
    border-top: 1px solid #dcdfe4;
}
QTableWidget, QTableView {
    background-color: #ffffff;
    alternate-background-color: #f4f6fa;
    color: #1f2430;
    gridline-color: #eceef2;
    border: 1px solid #dcdfe4;
    border-radius: 6px;
}
QTableWidget::item, QTableView::item {
    color: #1f2430;
}
QTableWidget::item:selected, QTableView::item:selected {
    background-color: #2f6fed;
    color: #ffffff;
}
QHeaderView::section {
    background-color: #eceef2;
    color: #565d6b;
    padding: 4px;
    border: none;
    font-weight: 600;
}
)" + sessionScrollBarStyle(false) + helpTooltipStyle(false) + sessionComboArrowStyle();

// Feuille de style moderne - thème sombre
static const QString STYLE_DARK = R"(
QWidget {
    background-color: #1e2128;
    color: #e6e8ee;
    font-family: "Segoe UI", "Helvetica Neue", Arial, sans-serif;
    font-size: 9pt;
}
QMainWindow, QDialog {
    background-color: #1e2128;
}
QGroupBox {
    background-color: #262a33;
    border: 1px solid #363b47;
    border-radius: 8px;
    margin-top: 14px;
    padding: 10px;
    font-weight: 600;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 12px;
    padding: 0 6px;
    color: #ff9828;
}
QLabel {
    background-color: transparent;
}
QPushButton {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #27333c, stop:0.49 #754016, stop:0.5 #1b252c, stop:1 #111920);
    color: #ffffff;
    border: 1px solid #35434e;
    border-radius: 8px;
    padding: 6px 16px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #3a444c, stop:0.49 #303a43, stop:0.5 #26313a, stop:1 #202a31);
}
QPushButton:pressed {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #111920, stop:0.5 #1b252c, stop:0.51 #754016, stop:1 #27333c);
    padding-top: 7px;
}
QPushButton:disabled {
    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #3a3f4a, stop:0.5 #2f333c, stop:1 #26292f);
    color: #6b7180;
    border: 1px solid #363b47;
}
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox {
    background-color: #2b2f39;
    border: 1px solid #40465400;
    border: 1px solid #35434e;
    border-radius: 5px;
    padding: 4px 6px;
    color: #e6e8ee;
    selection-background-color: #754016;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
    border: 1px solid #ff9828;
}
QComboBox::drop-down {
    border: none;
    width: 20px;
}
QComboBox QAbstractItemView {
    background-color: #2b2f39;
    color: #e6e8ee;
    border: 1px solid #35434e;
    selection-background-color: #754016;
    selection-color: #ffffff;
}
QCheckBox, QRadioButton {
    spacing: 6px;
}
QTabWidget::pane {
    border: 1px solid #363b47;
    border-radius: 8px;
    background-color: #262a33;
    top: -1px;
}
QTabBar::tab {
    background-color: #22252d;
    color: #9aa1b0;
    border: 1px solid #363b47;
    border-bottom: none;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
    padding: 8px 18px;
    margin-right: 2px;
    font-weight: 600;
}
QTabBar::tab:selected {
    background-color: #262a33;
    color: #ff9828;
}
QTabBar::tab:hover {
    color: #ff9828;
}
QMenuBar {
    background-color: #22252d;
    border-bottom: 1px solid #363b47;
}
QMenuBar::item:selected {
    background-color: #3a2918;
    border-radius: 4px;
}
QMenu {
    background-color: #262a33;
    border: 1px solid #363b47;
    color: #e6e8ee;
}
QMenu::item:selected {
    background-color: #754016;
    color: #ffffff;
}
QStatusBar {
    background-color: #22252d;
    border-top: 1px solid #363b47;
}
QTableWidget, QTableView {
    background-color: #262a33;
    alternate-background-color: #20242c;
    color: #e6e8ee;
    gridline-color: #363b47;
    border: 1px solid #363b47;
    border-radius: 6px;
}
QTableWidget::item, QTableView::item {
    color: #e6e8ee;
}
QTableWidget::item:selected, QTableView::item:selected {
    background-color: #754016;
    color: #ffffff;
}
QHeaderView::section {
    background-color: #2b2f39;
    color: #9aa1b0;
    padding: 4px;
    border: none;
    font-weight: 600;
}
)" + sessionScrollBarStyle(true) + helpTooltipStyle(true) + sessionComboArrowStyle();

#endif // STYLES_H
