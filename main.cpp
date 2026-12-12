#include <QApplication>
#include <QLocale>
#include <QSettings>
#include <QMessageBox>
#include <QSplashScreen>
#include <QProgressBar>
#include <QPalette>
#include <QLabel>
#include <QPainter>
#include <QFont>
#include <QScreen>
#include <QGuiApplication>
#include <QDialog>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QIcon>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QTimer>
#include <QStandardPaths>
#include <QSaveFile>
#include <QDebug>
#include <QProcess>
#include <QEventLoop>
#include <QLayout>
#include <QListWidget>
#include <QTabWidget>
#include "uishell.h"
#include <QStringList>
#include "splashprogress.h"

#include "mainwindow.h"
#include "tooltipbubblemanager.h"
#include "desktopshortcut.h"
#include "database/DatabaseManager.h"
#include "database/MemsReferenceDatabase.h"
#include "database/MemsReferenceLanguageSync.h"
#include "database/MemsGlobalSearchIndex.h"
#include "database/MemsReferencePackageRefresh.h"
#include "database/MemsPreparedReference.h"
#include "i18n.h"
#include "singleinstance.h"
#include "uishellsmoketest.h"
#include "taskbarautohide.h"

namespace
{
enum class StartupStepState
{
    Pending,
    Active,
    Done,
    Error
};

QProgressBar *g_startupProgress = nullptr;
QLabel *g_profileStep = nullptr;
QLabel *g_databaseStep = nullptr;
QLabel *g_indexStep = nullptr;
QLabel *g_portsStep = nullptr;
QLabel *g_interfaceStep = nullptr;
QSplashScreen *g_startupSplash = nullptr;

void setStartupProgress(int percent)
{
    if (!g_startupProgress)
        return;
    g_startupProgress->setValue(qBound(0, percent, 100));
    if (qApp)
        qApp->processEvents();
}

void setStep(QLabel *label, StartupStepState state, const QString &text)
{
    if (!label)
        return;

    QString marker;
    QString markerColor;
    QString textColor = QStringLiteral("#E7ECF2");

    switch (state)
    {
    case StartupStepState::Pending:
        marker = QStringLiteral("○");
        markerColor = QStringLiteral("#66717D");
        textColor = QStringLiteral("#8E99A5");
        break;
    case StartupStepState::Active:
        marker = QStringLiteral("●");
        markerColor = QStringLiteral("#ff9828");
        break;
    case StartupStepState::Done:
        marker = QString::fromUtf8("✓");
        markerColor = QStringLiteral("#48C77B");
        break;
    case StartupStepState::Error:
        marker = QStringLiteral("!");
        markerColor = QStringLiteral("#FF6B6B");
        textColor = QStringLiteral("#FFD7D7");
        break;
    }

    label->setText(QStringLiteral(
        "<span style=\"color:%1;font-weight:700;\">%2</span> "
        "<span style=\"color:%3;\">%4</span>")
        .arg(markerColor, marker, textColor, text.toHtmlEscaped()));
    label->setTextFormat(Qt::RichText);
    if (qApp)
        qApp->processEvents();
}

void updateStartupProgress(int percent)
{
    if (!g_startupProgress || !g_startupSplash)
        return;

    percent = qBound(0, percent, 100);
    setStartupProgress(70 + ((percent * 22) / 100));

    if (percent >= 100)
    {
        setStep(g_portsStep, StartupStepState::Done, I18n::text(24));
        setStep(g_interfaceStep, StartupStepState::Active, I18n::text(25));
    }
    else
    {
        setStep(g_portsStep, StartupStepState::Active, I18n::text(23).arg(percent));
    }
}

QString chooseInitialLanguage()
{
    QDialog dialog;
    dialog.setWindowTitle(I18n::text(2));
    dialog.setModal(true);
    dialog.setMinimumWidth(620);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QLabel *title = new QLabel(I18n::text(3), &dialog);
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    QLabel *info = new QLabel(I18n::text(4), &dialog);
    info->setAlignment(Qt::AlignCenter);
    layout->addWidget(info);

    QGridLayout *grid = new QGridLayout();
    struct LanguageChoice { const char *code; const char *nativeName; const char *icon; };
    const LanguageChoice choices[] = {
        {"fr", "Français",  ":/flags/fr.png"},
        {"en", "English",   ":/flags/en.png"},
        {"es", "Español",   ":/flags/es.png"},
        {"it", "Italiano",  ":/flags/it.png"},
        {"pt", "Português", ":/flags/pt.png"},
        {"de", "Deutsch",   ":/flags/de.png"},
        {"nl", "Nederlands", ":/flags/nl.png"},
        {"ja", "日本語",      ":/flags/ja.png"}
    };

    QString selected;
    const int choiceCount = int(sizeof(choices) / sizeof(choices[0]));
    for (int i = 0; i < choiceCount; ++i)
    {
        QPushButton *button = new QPushButton(
            QIcon(QString::fromLatin1(choices[i].icon)),
            QString::fromUtf8(choices[i].nativeName), &dialog);
        button->setIconSize(QSize(48, 32));
        button->setMinimumSize(180, 52);
        const QString code = QString::fromLatin1(choices[i].code);
        QObject::connect(button, &QPushButton::clicked, &dialog, [&dialog, &selected, code]() {
            selected = code;
            dialog.accept();
        });
        grid->addWidget(button, i / 3, i % 3);
    }
    layout->addLayout(grid);

    if (dialog.exec() != QDialog::Accepted || selected.isEmpty())
        return QStringLiteral("fr");
    return selected;
}

QSplashScreen *createStartupSplash()
{
    // Scaling a 640x360 raster image degrades the title lettering
    // at low resolution. Draw in physical pixels while keeping the exact
    // same 640x360 logical layout and font sizes on every monitor.
    constexpr int splashWidth = 640;
    constexpr int splashHeight = 360;
    const QScreen *screen = QGuiApplication::primaryScreen();
    const qreal deviceScale = qMax<qreal>(
        1.0, screen ? screen->devicePixelRatio() : 1.0);
    QPixmap pixmap(qRound(splashWidth * deviceScale),
                   qRound(splashHeight * deviceScale));
    pixmap.setDevicePixelRatio(deviceScale);
    pixmap.fill(QColor(QStringLiteral("#111820")));

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setPen(QPen(QColor(QStringLiteral("#3A4652")), 1));
    painter.drawRoundedRect(QRect(1, 1, splashWidth - 2, splashHeight - 2), 8, 8);

    painter.setPen(QColor(QStringLiteral("#ff9828")));
    QFont titleFont = painter.font();
    titleFont.setBold(true);
    titleFont.setPointSize(19);
    painter.setFont(titleFont);
    painter.drawText(QRect(28, 24, 584, 38), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("ECU MEMS Manager SESSION"));

    painter.setPen(QColor(QStringLiteral("#AAB4BF")));
    QFont subFont = painter.font();
    subFont.setBold(false);
    subFont.setPointSize(10);
    painter.setFont(subFont);
    painter.drawText(QRect(28, 65, 584, 22), Qt::AlignLeft | Qt::AlignVCenter,
                     I18n::text(8));
    painter.drawText(QRect(28, 88, 584, 22), Qt::AlignLeft | Qt::AlignVCenter,
                     I18n::text(9).arg(QStringLiteral(APP_VERSION)));
    painter.end();

    QSplashScreen *splash = new QSplashScreen(
        pixmap, Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint);

    const auto makeStepLabel = [splash](int y) {
        QLabel *label = new QLabel(splash);
        label->setGeometry(30, y, 580, 25);
        QFont font = label->font();
        font.setPointSize(10);
        label->setFont(font);
        // Native splash styling belongs here, not in a deferred global
        // event filter that changes an already-visible splash window.
        label->setStyleSheet(QStringLiteral("color:#ffffff;background:transparent;"));
        return label;
    };

    g_profileStep = makeStepLabel(126);
    g_databaseStep = makeStepLabel(160);
    g_indexStep = makeStepLabel(194);
    g_portsStep = makeStepLabel(228);
    g_interfaceStep = makeStepLabel(262);

    QProgressBar *progress = new QProgressBar(splash);
    progress->setGeometry(30, 310, 580, 20);
    progress->setRange(0, 100);
    progress->setValue(0);
    progress->setTextVisible(true);
    QPalette progressPalette=progress->palette();
    progressPalette.setColor(QPalette::Text,Qt::white);
    progressPalette.setColor(QPalette::HighlightedText,Qt::white);
    progress->setPalette(progressPalette);
    progress->setStyleSheet(QStringLiteral(
        "QProgressBar {"
        "  border: 1px solid #3A4652;"
        "  border-radius: 5px;"
        "  background: #0C1218;"
        "  color: #E7ECF2;"
        "  text-align: center;"
        "}"
        "QProgressBar::chunk {"
        "  background: #ff9828;"
        "  border-radius: 4px;"
        "}"));

    // Show the original build identity in its original position and style
    // without installing a permanent application-wide splash patch.
    QLabel *buildIdentity=new QLabel(splash);
    buildIdentity->setObjectName(QStringLiteral("buildIdentityLabel"));
    buildIdentity->setGeometry(300,88,310,22);
    buildIdentity->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QFont buildFont=buildIdentity->font();
    buildFont.setPointSize(9);
    buildIdentity->setFont(buildFont);
    buildIdentity->setText(I18n::text(44)
        .arg(QStringLiteral(APP_BUILD_NUMBER))
        .arg(QStringLiteral(APP_COMMIT_SHA)));
    buildIdentity->setStyleSheet(QStringLiteral("color:#AAB4BF;background:transparent;"));
    buildIdentity->show();

    g_startupProgress = progress;
    g_startupSplash = splash;

    setStep(g_profileStep, StartupStepState::Pending, I18n::text(15));
    setStep(g_databaseStep, StartupStepState::Pending, I18n::text(31));
    setStep(g_indexStep, StartupStepState::Pending, I18n::text(32));
    setStep(g_portsStep, StartupStepState::Pending, I18n::text(29));
    setStep(g_interfaceStep, StartupStepState::Pending, I18n::text(30));

    return splash;
}
}

int main(int argc, char *argv[])
{
    // The private crash-recovery worker runs with NO QApplication, UI, ECU,
    // network or single-instance manager. It observes only its parent
    // process and the taskbar setting explicitly authorised by the user.
    if(argc>1 && QString::fromLocal8Bit(argv[1])
                  ==QStringLiteral("--taskbar-restore-watchdog")){
        if(argc!=4)return 2;
        bool validPid=false,validToken=false;
        const quint32 pid=QString::fromLocal8Bit(argv[2]).toUInt(&validPid);
        const quint64 token=QString::fromLocal8Bit(argv[3]).toULongLong(&validToken);
        return validPid && validToken
            ? TaskbarAutoHide::monitorParent(pid,token) : 2;
    }
    // Diagnostic trace only for the noninteractive Windows CI smoke command.
    // Write before QApplication: absence of this line means the process never reached main().
    bool smokeRequested = false;
    for (int i=1; i<argc; ++i)
        smokeRequested |= QString::fromLocal8Bit(argv[i])==QStringLiteral("--session-ui-smoke-test");
    if (smokeRequested) {
        QFile trace(QStringLiteral("session_ui_smoke_trace.log"));
        if (trace.open(QIODevice::WriteOnly|QIODevice::Truncate|QIODevice::Text))
            trace.write("ENTER main() before QApplication\n");
    }
    // Qt and Windows determine the native DPI and available screen area.
    // Keep each Qt widget at its native size; no whole-page scaling.
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);
    QApplication app(argc, argv);
    // Isolated read-only test of the actual EXE, before any user settings or ECU access.
    if(app.arguments().contains(QStringLiteral("--session-i18n-selftest"))){
        I18n::install(&app);
        return I18n::verifyEmbeddedCatalogues()?0:28;
    }
    QElapsedTimer startupClock;
    startupClock.start();
    // Build-time only: isolated cache, no ECU, no user data and no UI.
    if(app.arguments().contains(QStringLiteral("--prepare-reference-cache"))){
        const QStringList args=app.arguments();
        if(args.size()!=4)return 20;
        const QString lang=args.at(2), output=args.at(3);
        if(!QStringList{QStringLiteral("fr"),QStringLiteral("en"),QStringLiteral("es"),
                         QStringLiteral("it"),QStringLiteral("pt"),QStringLiteral("de")}.contains(lang))return 21;
        memsDisablePreparedReference();
        QStandardPaths::setTestModeEnabled(true);
        app.setOrganizationName(QStringLiteral("ECU Mems Reference Builder"));
        app.setApplicationName(QStringLiteral("ECU Mems Reference Builder"));
        if(!I18n::load(lang) || !refreshMemsReferencePackage())return 22;
        MemsReferenceDatabase reference;
        if(!reference.open())return 23;
        const QString dbPath=reference.databasePath();
        reference.close();
        synchronizeMemsReferenceLanguage();
        if(!MemsGlobalSearchIndex::ensureBuilt())return 24;
        auto copy=[&](const QString &source,const QString &target){
            if(!QDir().mkpath(QFileInfo(target).absolutePath()))return false;
            if(QFileInfo::exists(target))return false;
            return QFile::copy(source,target);
        };
        const QString database=output+QStringLiteral("/ecu_mems_reference_r5.sqlite");
        if(!QFileInfo::exists(database) && !copy(dbPath,database))return 25;
        for(const QString &g:{QStringLiteral("1.2"),QStringLiteral("1.3"),QStringLiteral("1.6"),QStringLiteral("1.9")}){
            const QString source=reference.generationXmlPath(g);
            if(!copy(source,output+QStringLiteral("/fiches/")+lang+QLatin1Char('/')+QFileInfo(source).fileName()))return 26;
        }
        if(!copy(MemsGlobalSearchIndex::indexPath(),output+QStringLiteral("/indexes/")+lang+QStringLiteral(".sqlite")))return 27;
        qInfo().noquote()<<"REFERENCE_BUILD_READY"<<lang<<startupClock.elapsed();
        return 0;
    }
    const QString startupProbe=app.arguments().contains(QStringLiteral("--session-startup-probe"))
        ? qEnvironmentVariable("MEMS_STARTUP_READY_FILE"):QString();
    if(!startupProbe.isEmpty())QStandardPaths::setTestModeEnabled(true);
    TooltipBubbleManager::install(nullptr);
    if (smokeRequested) {
        QFile trace(QStringLiteral("session_ui_smoke_trace.log"));
        if (trace.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text))
            trace.write("ENTER after QApplication constructor\n");
    }
    // Isolated Windows CI smoke test: never install a runner token, contact an ECU,
    // or alter normal user settings. This runs the actual MainWindow and UI code.
    if (app.arguments().contains(QStringLiteral("--session-ui-smoke-test")))
        return runUiShellSmokeTest(app);
    QStringList restartArgs=app.arguments().mid(1);
    const int parentArg=restartArgs.indexOf(QStringLiteral("--session-restart-parent"));
    if(parentArg>=0){
        if(parentArg+1>=restartArgs.size())return 29;
        bool valid=false;
        const quint32 pid=restartArgs.at(parentArg+1).toUInt(&valid);
        if(!valid || !waitForRestartParent(pid))return 29;
        restartArgs.removeAt(parentArg+1);
        restartArgs.removeAt(parentArg);
    }
    installSingleInstanceManager(&app);
    // Recover any interrupted session before reapplying the user's current
    // preference. This is independent of the installed documentary packs.
    TaskbarAutoHide::recoverPreviousSession();
    QObject::connect(&app,&QCoreApplication::aboutToQuit,
                     [](){TaskbarAutoHide::restore();});
    // Preserve this storage-related internal identifier on upgrades.
    QApplication::setApplicationName("ECU Mems Manager");
    QApplication::setApplicationDisplayName(QStringLiteral("ECU MEMS Manager SESSION"));
    QApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    QApplication::setOrganizationName("ECU Mems Manager");

    QSettings languageSettings(QSettings::IniFormat, QSettings::UserScope, PROJECTNAME);
    languageSettings.beginGroup("Settings");
    bool languageConfigured = languageSettings.value("LanguageConfigured", false).toBool();
    QString language = languageSettings.value("Language", "fr").toString().toLower();
    const QString lastInstallerLanguage =
        languageSettings.value("LastInstallerLanguage").toString().toLower();
    languageSettings.endGroup();

    // The native Inno Setup language selection is the default for SESSION.
    // Keep the user's subsequent Options choice when the installer has not
    // selected a different language since the last application launch.
    const QString installerFile =
        QCoreApplication::applicationDirPath() + QStringLiteral("/session-install-language.ini");
    QSettings installerSettings(installerFile, QSettings::IniFormat);
    const QString installerLanguage =
        installerSettings.value(QStringLiteral("Installation/Language")).toString().toLower();

    const QStringList supportedLanguages = {
        QStringLiteral("fr"), QStringLiteral("en"), QStringLiteral("es"),
        QStringLiteral("it"), QStringLiteral("pt"), QStringLiteral("de"), QStringLiteral("nl"), QStringLiteral("ja")
    };
    if (!supportedLanguages.contains(language))
        language = QStringLiteral("fr");

    if (supportedLanguages.contains(installerLanguage) &&
        (!languageConfigured || installerLanguage != lastInstallerLanguage)) {
        language = installerLanguage;
        languageConfigured = true;
        languageSettings.beginGroup("Settings");
        languageSettings.setValue("Language", language);
        languageSettings.setValue("LanguageConfigured", true);
        languageSettings.setValue("LastInstallerLanguage", installerLanguage);
        languageSettings.endGroup();
        languageSettings.sync();
    }

    if (!languageConfigured)
    {
        I18n::load(QStringLiteral("en"));
        language = chooseInitialLanguage();
        languageSettings.beginGroup("Settings");
        languageSettings.setValue("Language", language);
        languageSettings.setValue("LanguageConfigured", true);
        languageSettings.endGroup();
        languageSettings.sync();
    }

    I18n::load(language);
    I18n::install(&app);
    app.setProperty("memsPreparedReferenceLanguage",(language == QStringLiteral("nl") || language == QStringLiteral("ja")) ? QStringLiteral("en") : language);

    DesktopShortcut::ensureIfEnabled();

    QSplashScreen *splash = createStartupSplash();
    splash->show();
    app.processEvents();

    setStep(g_profileStep, StartupStepState::Active, I18n::text(15));
    setStartupProgress(5);
    setStep(g_profileStep, StartupStepState::Done, I18n::text(16));
    setStartupProgress(12);

    setStep(g_databaseStep, StartupStepState::Active, I18n::text(17));
    setStartupProgress(20);

    // Normal installed builds open the read-only prepared reference directly.
    // If missing or invalid, preserve the existing local recovery path.
    auto prepareReference=[&](){
        MemsReferencePackageAction action=MemsReferencePackageAction::Unavailable;
        if(!refreshMemsReferencePackage(&action))return false;
        MemsReferenceDatabase reference;
        if(!reference.open())return false;
        reference.close();
        synchronizeMemsReferenceLanguage();
        qInfo()<<"STARTUP_REFERENCE_READY_MS"<<startupClock.elapsed();
        return true;
    };
    bool referenceReady=prepareReference();
    if(!referenceReady && !memsPreparedReferenceRoot().isEmpty()){
        memsDisablePreparedReference();
        referenceReady=prepareReference();
    }
    if(!referenceReady){
        setStep(g_databaseStep,StartupStepState::Error,I18n::text(27));
        QMessageBox::critical(nullptr,I18n::text(12),I18n::text(27));
        splash->close();delete splash;return 1;
    }
    DatabaseManager database;
    if(!database.open()){
        setStep(g_databaseStep,StartupStepState::Error,I18n::text(13));
        QMessageBox::critical(nullptr,I18n::text(12),I18n::text(13));
        splash->close();delete splash;return 1;
    }
    setStep(g_databaseStep,StartupStepState::Done,I18n::text(20));
    setStartupProgress(42);
    setStep(g_indexStep,StartupStepState::Active,I18n::text(21));
    setStartupProgress(50);
    QString indexError;
    bool indexReady=MemsGlobalSearchIndex::ensureBuilt(&indexError);
    if(!indexReady && !memsPreparedReferenceRoot().isEmpty()){
        memsDisablePreparedReference();
        indexReady=prepareReference() && MemsGlobalSearchIndex::ensureBuilt(&indexError);
    }
    if(!indexReady){
        setStep(g_indexStep,StartupStepState::Error,I18n::text(28));
        QMessageBox::critical(nullptr,I18n::text(12),I18n::text(28));
        database.close();splash->close();delete splash;return 1;
    }
    qInfo()<<"STARTUP_INDEX_READY_MS"<<startupClock.elapsed();
    setStep(g_indexStep, StartupStepState::Done, I18n::text(22));
    setStartupProgress(68);

    setStep(g_portsStep, StartupStepState::Active, I18n::text(23).arg(0));
    setStep(g_interfaceStep, StartupStepState::Pending, I18n::text(30));
    setStartupProgress(70);
    g_splashProgressCallback = updateStartupProgress;

    MainWindow window;
    qInfo()<<"STARTUP_WINDOW_CONSTRUCTED_MS"<<startupClock.elapsed();
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &window, [&window]() {
        if (window.isVisible())
            window.close();
    });

    if (QObject *injectorGauge = window.findChild<QObject*>(QStringLiteral("m_injector_time")))
    {
        injectorGauge->setProperty("minimum", 0.0);
        injectorGauge->setProperty("maximum", 5.0);
    }

    setStep(g_portsStep, StartupStepState::Done, I18n::text(24));
    setStep(g_interfaceStep, StartupStepState::Active, I18n::text(25));
    setStartupProgress(94);
    // Build the full native shell while the splash still covers startup.
    // Give responsive layout its final screen dimensions before first show.
    if (QScreen *screen=QGuiApplication::primaryScreen()) {
        const QRect available=screen->availableGeometry();
        window.resize(available.size());
        window.move(available.topLeft());
    }
    window.ensurePolished();
    if(window.centralWidget() && window.centralWidget()->layout())
        window.centralWidget()->layout()->activate();
    buildUiShell(&window);
    qInfo()<<"STARTUP_SHELL_READY_MS"<<startupClock.elapsed();
    window.showMaximized();
    app.processEvents(QEventLoop::ExcludeUserInputEvents);
    if(window.centralWidget()){
        if(window.centralWidget()->layout())window.centralWidget()->layout()->activate();
        window.centralWidget()->repaint();
    }
    window.repaint();
    app.processEvents(QEventLoop::ExcludeUserInputEvents);
    qInfo()<<"STARTUP_FIRST_RENDER_MS"<<startupClock.elapsed();
    setStep(g_interfaceStep, StartupStepState::Done, I18n::text(26));
    setStartupProgress(100);
    splash->finish(&window);
    delete splash;
    g_startupSplash = nullptr;
    g_startupProgress = nullptr;
    g_profileStep = nullptr;
    g_databaseStep = nullptr;
    g_indexStep = nullptr;
    g_portsStep = nullptr;
    g_interfaceStep = nullptr;
    g_splashProgressCallback = nullptr;

    // Defaults off. An already hidden taskbar belongs to Windows and is
    // never forcibly unhidden by the application.
    const bool taskbarRequested=languageSettings.value(
        QStringLiteral("Settings/TaskbarAutoHide"),false).toBool();
    if(taskbarRequested && !TaskbarAutoHide::apply(true)){
        languageSettings.setValue(QStringLiteral("Settings/TaskbarAutoHide"),false);
        languageSettings.sync();
        QMessageBox::warning(&window,I18n::text(2982016),I18n::text(2982018));
    }
    QTimer::singleShot(0,&window,[&](){
        qInfo()<<"STARTUP_WINDOW_READY_MS"<<startupClock.elapsed();
        if(!startupProbe.isEmpty()){
            auto *tabs=window.findChild<QTabWidget*>(QStringLiteral("Tab_main"));
            auto *nav=window.findChild<QListWidget*>(QStringLiteral("uiRebuildNav"));
            const bool shellReady=window.property("uiShellReady").toBool();
            const bool navigationReady=uiShellNavigationReady(&window,true);
            const int tabCount=tabs?tabs->count():-1;
            const int navCount=nav?nav->count():-1;
            // Keep the installed-startup diagnostic separate from the success marker.
            // Report the actual geometry and all entries, including on failure.
            QStringList report;
            report << QStringLiteral("platform=%1 window=%2x%3 shell=%4 navigation=%5 tabs=%6 sidebar=%7")
                         .arg(QGuiApplication::platformName()).arg(window.width()).arg(window.height())
                         .arg(shellReady).arg(navigationReady).arg(tabCount).arg(navCount);
            if(auto *screen=QGuiApplication::primaryScreen())
                report << QStringLiteral("screenAvailable=%1x%2").arg(screen->availableGeometry().width()).arg(screen->availableGeometry().height());
            if(nav){
                const QRect viewport=nav->viewport()->rect();
                report << QStringLiteral("viewport=%1x%2 current=%3 selected=%4 visible=%5")
                             .arg(viewport.width()).arg(viewport.height()).arg(nav->currentRow())
                             .arg(nav->selectedItems().size()).arg(nav->isVisibleTo(&window));
                for(int i=0;i<navCount;++i){
                    auto *item=nav->item(i);
                    if(!item)continue;
                    const QRect rect=nav->visualItemRect(item);
                    report << QStringLiteral("row=%1 y=%2 height=%3 visible=%4 hidden=%5 label=%6 tab=%7")
                                 .arg(i).arg(rect.y()).arg(rect.height()).arg(rect.intersects(viewport))
                                 .arg(item->isHidden()).arg(item->text())
                                 .arg(tabs&&i<tabCount?tabs->tabText(i):QString());
                }
            }
            QSaveFile diagnostic(startupProbe+QStringLiteral(".diagnostic"));
            if(diagnostic.open(QIODevice::WriteOnly)){
                const QByteArray bytes=report.join(QLatin1Char('\n')).toUtf8();
                if(diagnostic.write(bytes)==bytes.size())diagnostic.commit();
            }
            if(!shellReady||!navigationReady){
                qCritical()<<"REAL_STARTUP_NAVIGATION_FAILED";
                window.setProperty("ecuSkipExitConfirmation",true);
                app.exit(31);
                return;
            }
            qInfo()<<"REAL_STARTUP_NAVIGATION_PASS"<<navCount;
            QSaveFile marker(startupProbe);
            if(marker.open(QIODevice::WriteOnly)){
                const QByteArray payload=QByteArray::number(startupClock.elapsed())+"\n"+
                    (memsPreparedReferenceRoot().isEmpty()?"fallback":"prepared")+"\nmenu="+
                    QByteArray::number(navCount)+"\n";
                if(marker.write(payload)==payload.size())marker.commit();
            }
        }
    });
    const int result = app.exec();
    database.close();
    if(app.property("ecuRestartRequested").toBool()){
#ifdef Q_OS_WIN
        restartArgs<<QStringLiteral("--session-restart-parent")<<QString::number(QCoreApplication::applicationPid());
#endif
        if(!QProcess::startDetached(QCoreApplication::applicationFilePath(),restartArgs)){
            QMessageBox::critical(nullptr,I18n::text(29100),I18n::text(29102));
            return 30;
        }
    }
    return result;
}
