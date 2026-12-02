#include "aboutbox.h"
#include <QMessageBox>
#include <QApplication>
#include "nativewindowstyle.h"
#include <QObject>
#include <QString>
#include <QIcon>
#include "i18n.h"
#define tr I18n::text

void AboutBox::showAbout(QWidget* parent)
{
    const QString text =
        QStringLiteral("<h2>ECU Mems Manager</h2>")
        + QStringLiteral("<p>") + I18n::text(2982022) + QStringLiteral(" ") + QStringLiteral(APP_VERSION) + QStringLiteral("</p>")
        + QStringLiteral("<p><b>") + I18n::text(6200) /* EN: Compatible with: */ + QStringLiteral("</b></p>")
        + QStringLiteral("<ul>")
        + QStringLiteral("<li>Rover MEMS 1.2 (") + I18n::text(6206) /* EN: to be tested */ + QStringLiteral(")</li>")
        + QStringLiteral("<li>Rover MEMS 1.3</li>")
        + QStringLiteral("<li>Rover MEMS 1.6</li>")
        + QStringLiteral("<li>Rover MEMS 1.9</li>")
        + QStringLiteral("<li>Rover MEMS 2J (") + I18n::text(6206) /* EN: awaiting real ECU test */ + QStringLiteral(")</li>")
        + QStringLiteral("<li>Rover MEMS 3 (") + I18n::text(6206) /* EN: awaiting real ECU test */ + QStringLiteral(")</li>")
        + QStringLiteral("</ul>")
        + QStringLiteral("<p><b>") + I18n::text(6201) /* EN: Protocol: */ + QStringLiteral("</b> ROSCO / K-Line MEMS 1.9 / 2J / 3</p>")
        + QStringLiteral("<p>") + I18n::text(6207) /* EN: MEMS 2J/3 live readings, engine faults and explicit fault clearing; no experimental ECU programming. */ + QStringLiteral("</p>")
        + QStringLiteral("<p>") + I18n::text(6208) /* Lucas 5AS diagnostic and confirmed output tests, pending physical validation. */ + QStringLiteral("</p>")
        + QStringLiteral("<p><b>") + I18n::text(6202) /* EN: Development: */ + QStringLiteral("</b> Claude Lespagnol</p>")
        + QStringLiteral("<p><b>") + I18n::text(6204) /* EN: Special thanks to: */ + QStringLiteral("</b></p>")
        + QStringLiteral("<ul>")
        + QStringLiteral("<li>Andrew Revill — MEMS Mapper / MEMSTools</li>")
        + QStringLiteral("<li>Leopold Gunther — mems-rosco</li>")
        + QStringLiteral("<li>Colin Bourassa — memsgauge / memsreader</li>")
        + QStringLiteral("<li>haro78 — MEMSScan</li>")
        + QStringLiteral("<li>James Portman — rovermems.com</li>")
        + QStringLiteral("</ul>")
        + QStringLiteral("<p>") + I18n::text(6205) /* EN: Prior Rover MEMS research and diagnostic tools. */ + QStringLiteral("</p>");

    QMessageBox box(parent);
    box.setWindowTitle(I18n::text(6203) /* EN: About ECU Mems Manager */);
    box.setTextFormat(Qt::RichText);
    box.setText(text);
    box.setStandardButtons(QMessageBox::Ok);
    if (parent && !parent->windowIcon().isNull())
        box.setIconPixmap(parent->windowIcon().pixmap(64, 64));
    box.setStyleSheet(QStringLiteral(
        "QMessageBox QPushButton{background:#ff7a00;color:#101419;border:1px solid #ff9828;border-radius:5px;padding:6px 16px;font-weight:700;min-width:70px;}"
        "QMessageBox QPushButton:hover{background:#ff9828;}"
        "QMessageBox QPushButton:pressed{background:#d96500;}"));
    applyNativeTitleBar(&box,qApp && qApp->property("ecuDarkTheme").toBool());
    box.exec();
}
