#include "iamemstab.h"
#include "styles.h"
#include "i18n.h"

#include "mainwindow.h"
#include "memsinterface.h"
#include "mems219_units.h"
#include "memsextendeddtc_presentation.h"
#include "legacyhotidle.h"
#include "expert/IaMemsDiagramCatalog.h"
#include "expert/IaMemsConversationRouting.h"
#include "expert/IaMemsService.h"
#include "expert/IaMemsNaContext.h"
#include "expert/IaMemsDocumentaryPipeline.h"
#include "database/MemsDocumentaryRepository.h"
#include "database/MemsDocumentaryPackCatalog.h"
#include "database/MemsDocumentaryImageViewer.h"
#include "database/MemsReferenceDatabase.h"
#include "database/MemsReferenceSheetRenderer.h"

#include <QDateTime>
#include <QDir>
#include <QDialog>
#include <QFile>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSet>
#include <QShowEvent>
#include <QTextBrowser>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariantMap>
#include <QXmlStreamReader>
#include <QRegularExpression>


namespace {

QString iaReferenceXmlHtml(const QString &path)
{
    return MemsReferenceSheetRenderer::renderFile(
        path, I18n::text(16400));
}

QString printableFirmware(QByteArray response)
{
    QByteArray printable;
    for (char byte : response) {
        const unsigned char c = static_cast<unsigned char>(byte);
        if (c >= 0x20 && c <= 0x7e)
            printable.append(byte);
    }
    QString text = QString::fromLatin1(printable).trimmed();
    if (text.size() >= 8 && text.size() % 2 == 0) {
        const int half = text.size() / 2;
        if (text.left(half) == text.mid(half))
            text = text.left(half);
    }
    return text;
}

QString injectionLabel(const QString &raw)
{
    const QString text = IaMemsConversationRouting::normalize(raw);
    if (text.contains(QStringLiteral("spi")) || text.contains(QStringLiteral("monopoint"))
        || text.contains(QStringLiteral("single point")))
        return QStringLiteral("SPi");
    if (text.contains(QStringLiteral("mpi")) || text.contains(QStringLiteral("multipoint"))
        || text.contains(QStringLiteral("multi point")))
        return QStringLiteral("MPi");
    return QString();
}

bool isBareInductionSelection(const QString &raw)
{
    const QString text = IaMemsConversationRouting::normalize(raw);
    return text == QStringLiteral("spi") || text == QStringLiteral("mpi");
}

QString shortMpiAnswer(const QString &raw)
{
    const QString text = IaMemsConversationRouting::normalize(raw);
    if (IaMemsConversationRouting::explicitInduction(raw) != QStringLiteral("MPi"))
        return QString();

    if (text == QStringLiteral("mpi"))
        return I18n::text(16401);

    if (text == QStringLiteral("injecteur mpi")
        || text == QStringLiteral("injecteurs mpi")
        || text == QStringLiteral("mpi injecteur")
        || text == QStringLiteral("mpi injecteurs")) {
        return I18n::text(16402);
    }
    return QString();
}

} // namespace

IaMemsTab::IaMemsTab(MainWindow *mainWindow, QWidget *parent)
    : QWidget(parent),
      m_mainWindow(mainWindow),
      m_mems(mainWindow ? mainWindow->memsInterface() : nullptr),
      m_service(IaMemsService::instance())
{
    setObjectName(QStringLiteral("ia_mems_tab"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(10);

    QHBoxLayout *header = new QHBoxLayout;
    QLabel *title = new QLabel(QStringLiteral("IA MEMS"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(qMax(titleFont.pointSize() + 4, 14));
    titleFont.setBold(true);
    title->setFont(titleFont);
    header->addWidget(title);
    header->addStretch(1);

    m_status = new QLabel(this);
    m_status->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    header->addWidget(m_status);
    root->addLayout(header);

    QLabel *subtitle = new QLabel(
        I18n::text(16403),
        this);
    subtitle->setWordWrap(true);
    root->addWidget(subtitle);

    QWidget *transcriptPane = new QWidget(this);
    QHBoxLayout *transcriptLayout = new QHBoxLayout(transcriptPane);
    transcriptLayout->setContentsMargins(0, 0, 0, 0);
    transcriptLayout->setSpacing(6);

    m_transcript = new QTextBrowser(transcriptPane);
    m_transcript->setObjectName(QStringLiteral("iaMemsTranscript"));
    m_transcript->setOpenExternalLinks(false);
    m_transcript->setOpenLinks(false);
    connect(m_transcript,&QTextBrowser::anchorClicked,this,[this](const QUrl &url){
        if(!url.isLocalFile()) return;
        const QString selected=QFileInfo(url.toLocalFile()).canonicalFilePath();
        if(selected.isEmpty() || !m_offeredDocumentaryImagePaths.contains(selected))
            return;
        MemsDocumentaryImageViewer::show(this,selected);
    });
    m_transcript->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_transcript->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_transcript->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    transcriptLayout->addWidget(m_transcript, 1);

    QScrollBar *transcriptScroll = new QScrollBar(Qt::Vertical, transcriptPane);
    transcriptScroll->setObjectName(QStringLiteral("iaMemsTranscriptScroll"));
    transcriptScroll->setFixedWidth(kSessionScrollBarExtent);
    transcriptLayout->addWidget(transcriptScroll);

    QScrollBar *internalScroll = m_transcript->verticalScrollBar();
    QObject::connect(internalScroll, &QScrollBar::rangeChanged,
                     transcriptPane,
                     [internalScroll, transcriptScroll](int minimum, int maximum) {
                         transcriptScroll->setRange(minimum, maximum);
                         transcriptScroll->setPageStep(internalScroll->pageStep());
                         transcriptScroll->setSingleStep(internalScroll->singleStep());
                     });
    QObject::connect(internalScroll, &QScrollBar::valueChanged,
                     transcriptScroll, &QScrollBar::setValue);
    QObject::connect(transcriptScroll, &QScrollBar::valueChanged,
                     internalScroll, &QScrollBar::setValue);
    transcriptScroll->setRange(internalScroll->minimum(), internalScroll->maximum());
    transcriptScroll->setPageStep(internalScroll->pageStep());
    transcriptScroll->setSingleStep(internalScroll->singleStep());

    root->addWidget(transcriptPane, 1);

    m_diagramButton = new QPushButton(this);
    m_diagramButton->setObjectName(QStringLiteral("iaMemsDiagramButton"));
    m_diagramButton->setVisible(false);
    root->addWidget(m_diagramButton, 0, Qt::AlignLeft);

    m_documentButton = new QPushButton(this);
    m_documentButton->setObjectName(QStringLiteral("iaMemsDocumentButton"));
    m_documentButton->setVisible(false);
    root->addWidget(m_documentButton, 0, Qt::AlignLeft);

    QHBoxLayout *input = new QHBoxLayout;
    m_question = new QLineEdit(this);
    m_question->setObjectName(QStringLiteral("iaMemsQuestion"));
    m_question->setPlaceholderText(I18n::text(16404));
    m_question->setClearButtonEnabled(true);
    input->addWidget(m_question, 1);

    m_sendButton = new QPushButton(I18n::text(16405), this);
    m_sendButton->setObjectName(QStringLiteral("iaMemsSend"));
    input->addWidget(m_sendButton);
    root->addLayout(input);

    // Exactly one owner of the Send action. With the Rover corpus installed,
    // the IA service performs both searching and numbered source selection.
    // The older Pack001 navigator remains available only without Rover.
    if (MemsDocumentaryRepository::isPackInstalled()) {
        connect(m_sendButton,&QPushButton::clicked,this,&IaMemsTab::sendQuestion);
        connect(m_question,&QLineEdit::returnPressed,this,&IaMemsTab::sendQuestion);
    } else {
        connectIaMemsDocumentaryPipeline(this,m_question,m_sendButton,m_transcript);
    }
    connect(m_diagramButton, &QPushButton::clicked,
            this, &IaMemsTab::openSuggestedDiagram);
    connect(m_documentButton, &QPushButton::clicked,
            this, &IaMemsTab::openSuggestedDocument);

    if (m_service) {
        connect(m_service, &IaMemsService::responseReady,
                this, &IaMemsTab::onServiceResponse);
        connect(m_service, &IaMemsService::systemMessage,
                this, &IaMemsTab::onServiceSystemMessage);
        connect(m_service, &IaMemsService::statusChanged,
                this, &IaMemsTab::updateStatus);
    }

    if (m_mems) {
        m_connected = m_mems->isConnected();
        if (m_service)
            m_service->setConnected(m_connected);

        connect(m_mems, &MEMSInterface::dataReady,
                this, &IaMemsTab::captureEcuSample, Qt::QueuedConnection);
        connect(m_mems, &MEMSInterface::injectionLiveSample,
                this, &IaMemsTab::onInjectionSample, Qt::QueuedConnection);
        connect(m_mems, &MEMSInterface::readModeChanged, this, [this](const QString &mode){
            if(m_service)m_service->setInjectionReadMode(mode==QStringLiteral("injection"));
        }, Qt::QueuedConnection);
        connect(m_mems, &MEMSInterface::connected,
                this, &IaMemsTab::onEcuConnected, Qt::QueuedConnection);
        connect(m_mems, &MEMSInterface::disconnected,
                this, &IaMemsTab::onEcuDisconnected, Qt::QueuedConnection);
        connect(m_mems, &MEMSInterface::readError,
                this, &IaMemsTab::onEcuDisconnected, Qt::QueuedConnection);
        connect(m_mems, &MEMSInterface::serialInterfaceDetected,
                this,
                [this](const QString &, const QString &, const QString &protocol) {
                    if (!m_service)
                        return;
                    ExpertContext context;
                    if (protocol.contains(QStringLiteral("1.9")))
                        context.family = QStringLiteral("1.9");
                    else if (protocol.contains(QStringLiteral("1.6")))
                        context.family = QStringLiteral("1.6");
                    else if (protocol.contains(QStringLiteral("1.3")))
                        context.family = QStringLiteral("1.3");
                    else if (protocol.contains(QStringLiteral("1.2")))
                        context.family = QStringLiteral("1.2");
                    if (!context.family.isEmpty()) {
                        m_detectedFamily = context.family;
                        context.firmware = m_firmwareIdentifier;
                        m_service->setContext(context);
                    }
                },
                Qt::QueuedConnection);

        connect(m_mems, &MEMSInterface::protocolResponse,
                this,
                [this](quint8 command, const QByteArray &response) {
                    if (command == 0xD0 && !response.isEmpty())
                        m_ecuIdHex = QString::fromLatin1(response.toHex(' ')).toUpper();
                    if (command != 0xD1)
                        return;
                    const QString firmware = printableFirmware(response);
                    if (firmware.isEmpty())
                        return;
                    m_firmwareIdentifier = firmware;
                    if (m_service) {
                        ExpertContext context;
                        context.family = m_detectedFamily;
                        context.firmware = m_firmwareIdentifier;
                        m_service->setContext(context);
                    }
                },
                Qt::QueuedConnection);
    }

    appendSystemMessage(I18n::text(16406));

    updateStatus();
}

void IaMemsTab::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // L'onglet est uniquement une vue. Le service IA est unique et appartient
    // à l'application ; il est activé après l'affichage, sans reparentage et
    // sans filtre global sur les événements QWidget.
    if (m_service) {
        IaMemsService *service = m_service;
        QTimer::singleShot(0, service, [service]() {
            service->activate();
        });
    }
}

void IaMemsTab::appendMessage(const QString &speaker, const QString &text)
{
    if (!m_transcript)
        return;

    const QString safeSpeaker = speaker.toHtmlEscaped();
    QString safeText = text.toHtmlEscaped();
    safeText.replace(QLatin1Char('\n'), QStringLiteral("<br>"));

    const QString messageAnchor = QStringLiteral("ia-message-%1")
                  .arg(m_transcript->document()->characterCount());
    m_transcript->append(QStringLiteral("<a name='%1'></a><p><b>%2</b><br>%3</p>")
         .arg(messageAnchor, safeSpeaker, safeText));

    if (QScrollBar *bar = m_transcript->verticalScrollBar()) {
        if (speaker == QStringLiteral("IA MEMS"))
            m_transcript->scrollToAnchor(messageAnchor);
        else
            bar->setValue(bar->maximum());
    }
}

void IaMemsTab::appendSystemMessage(const QString &text)
{
    appendMessage(QStringLiteral("IA MEMS"), text);
}

void IaMemsTab::updateDiagramSuggestion(const QString &question)
{
    m_diagramTitle.clear();
    m_diagramQuestion.clear();

    if (!m_diagramButton)
        return;

    m_diagramButton->setProperty("iaMemsDiagramEvidence", QString());

    const IaMemsDiagramSuggestion suggestion =
        IaMemsDiagramCatalog::suggestionForQuestion(question);
    if (!suggestion.isValid()) {
        m_diagramButton->setVisible(false);
        m_diagramButton->setText(QString());
        return;
    }

    m_diagramTitle = suggestion.key;
    m_diagramQuestion = question;
    m_diagramButton->setText(I18n::text(16407));
    m_diagramButton->setVisible(true);
}

void IaMemsTab::openSuggestedDiagram()
{
    if (m_diagramTitle.isEmpty() || m_diagramQuestion.isEmpty())
        return;

    const QString evidence = m_diagramButton
        ? m_diagramButton->property("iaMemsDiagramEvidence").toString()
        : QString();
    const IaMemsDiagramSuggestion suggestion = evidence.trimmed().isEmpty()
        ? IaMemsDiagramCatalog::suggestionForQuestion(m_diagramQuestion)
        : IaMemsDiagramCatalog::suggestionForEvidence(m_diagramQuestion, evidence);
    if (!suggestion.isValid() || suggestion.key != m_diagramTitle) {
        m_diagramTitle.clear();
        m_diagramQuestion.clear();
        if (m_diagramButton) {
            m_diagramButton->setText(QString());
            m_diagramButton->setVisible(false);
        }
        appendSystemMessage(I18n::text(16408));
        return;
    }

    const QFileInfo fileInfo(suggestion.absolutePath);
    QDialog viewer(this);
    viewer.setObjectName(QStringLiteral("iaMemsDiagramViewer"));
    viewer.setWindowTitle(QStringLiteral("IA MEMS — %1").arg(suggestion.key));
    viewer.resize(qBound(480, width() - 40, 900),
                  qBound(360, height() - 40, 650));

    QVBoxLayout *layout = new QVBoxLayout(&viewer);
    QTextBrowser *browser = new QTextBrowser(&viewer);
    browser->setObjectName(QStringLiteral("iaMemsDiagramBrowser"));
    browser->setOpenExternalLinks(false);
    browser->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    browser->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    const QString localUrl = QUrl::fromLocalFile(fileInfo.canonicalFilePath())
                                 .toString()
                                 .toHtmlEscaped();
    const QString title = suggestion.key.toHtmlEscaped();
    browser->setHtml(QStringLiteral(
        "<style>body{background:#0a1015;color:#dce3e8;font-family:'Segoe UI',Arial,sans-serif;}"
        "h1{color:#ff9828;font-size:16pt;margin:0 0 10px 0;}"
        ".diagram{background:#0d151b;border:1px solid #34414b;padding:10px;text-align:center;}"
        ".diagram img{max-width:100%;height:auto;}</style>"
        "<h1>%1</h1><div class='diagram'><img src='%2'></div>")
        .arg(title, localUrl));
    layout->addWidget(browser, 1);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &viewer);
    connect(buttons, &QDialogButtonBox::rejected, &viewer, &QDialog::reject);
    layout->addWidget(buttons);
    viewer.exec();
}


void IaMemsTab::updateDocumentSuggestion(const QString &question)
{
    m_documentGeneration.clear();
    if (!m_documentButton)
        return;

    if (!IaMemsConversationRouting::isDocumentationQuestion(question)) {
        m_documentButton->setVisible(false);
        m_documentButton->setText(QString());
        return;
    }

    QString generation = IaMemsConversationRouting::requestedGeneration(question);
    if (generation.isEmpty())
        generation = m_detectedFamily;
    if (generation.isEmpty()) {
        m_documentButton->setVisible(false);
        m_documentButton->setText(QString());
        return;
    }

    m_documentGeneration = generation;
    m_documentButton->setText(I18n::text(16409).arg(generation));
    m_documentButton->setVisible(true);
}

void IaMemsTab::openSuggestedDocument()
{
    if (m_documentGeneration.isEmpty())
        return;

    MemsReferenceDatabase database;
    if (!database.open()) {
        appendSystemMessage(I18n::text(16410));
        return;
    }
    const QString path = database.generationXmlPath(QStringLiteral("MEMS %1").arg(m_documentGeneration));
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        appendSystemMessage(I18n::text(16411).arg(m_documentGeneration));
        return;
    }

    QDialog viewer(this);
    viewer.setObjectName(QStringLiteral("iaMemsDocumentViewer"));
    viewer.setWindowTitle(I18n::text(16412).arg(m_documentGeneration));
    viewer.resize(qBound(520, width() - 40, 1000), qBound(380, height() - 40, 700));

    QVBoxLayout *layout = new QVBoxLayout(&viewer);
    QTextBrowser *browser = new QTextBrowser(&viewer);
    browser->setObjectName(QStringLiteral("iaMemsDocumentBrowser"));
    browser->setOpenExternalLinks(false);
    browser->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    browser->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    browser->setHtml(iaReferenceXmlHtml(path));
    layout->addWidget(browser, 1);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &viewer);
    connect(buttons, &QDialogButtonBox::rejected, &viewer, &QDialog::reject);
    layout->addWidget(buttons);
    viewer.exec();
}

QString IaMemsTab::resolveInductionFromKnownContext(const QString &question, QString *evidence) const
{
    if (evidence)
        evidence->clear();

    MemsReferenceDatabase database;
    if (!database.open())
        return QString();

    const QStringList probes = IaMemsConversationRouting::inductionEvidenceProbes(
        question, m_connected, m_firmwareIdentifier);
    if (probes.isEmpty())
        return QString();

    int requestedYear = 0;
    const QRegularExpression yearRx(QStringLiteral("\\b(19[89][0-9]|20[0-2][0-9])\\b"));
    const QRegularExpressionMatch yearMatch = yearRx.match(question);
    if (yearMatch.hasMatch())
        requestedYear = yearMatch.captured(1).toInt();

    for (const QString &probe : probes) {
        const QVariantList rows = database.searchEcus(probe, m_detectedFamily, 250);
        QSet<QString> inductions;
        for (const QVariant &item : rows) {
            const QVariantMap row = item.toMap();
            if (requestedYear > 0) {
                const int from = row.value(QStringLiteral("year_from")).toInt();
                const int to = row.value(QStringLiteral("year_to")).toInt();
                if ((from > 0 && requestedYear < from) || (to > 0 && requestedYear > to))
                    continue;
            }
            const QString injection = injectionLabel(row.value(QStringLiteral("injection")).toString());
            if (!injection.isEmpty())
                inductions.insert(injection);
        }
        if (inductions.size() == 1) {
            if (evidence)
                *evidence = probe;
            return *inductions.constBegin();
        }
    }
    return QString();
}

QString IaMemsTab::clarificationPrompt(const QString &question) const
{
    if (IaMemsConversationRouting::needsInductionClarification(question))
        return I18n::text(16413);
    if (IaMemsConversationRouting::needsGenerationClarification(question, m_detectedFamily))
        return I18n::text(16414);
    return QString();
}

void IaMemsTab::answerLocally(const QString &text)
{
    appendMessage(QStringLiteral("IA MEMS"), text);
    if (m_sendButton)
        m_sendButton->setEnabled(true);
    if (m_question) {
        m_question->setEnabled(true);
        m_question->setFocus();
    }
    updateStatus();
}

void IaMemsTab::sendQuestion()
{
    if (!m_question || !m_service)
        return;

    const QString question = m_question->text().trimmed();
    if (question.isEmpty())
        return;

    m_question->clear();
    appendMessage(I18n::text(16415), question);

    QString effectiveQuestion = question;
    const QString explicitSelection = IaMemsConversationRouting::explicitInduction(question);
    const bool bareSelection = isBareInductionSelection(question);

    if (m_pendingClarificationQuestion.isEmpty() && bareSelection && !explicitSelection.isEmpty()) {
        const QString previousQuestion = property("iaLastVariantClarificationQuestion").toString();
        const QString previousSelection = property("iaLastVariantClarificationAnswer").toString();
        if (!previousQuestion.isEmpty()
            && !previousSelection.isEmpty()
            && explicitSelection.compare(previousSelection, Qt::CaseInsensitive) != 0) {
            effectiveQuestion = QStringLiteral("%1 %2")
                                    .arg(previousQuestion, explicitSelection)
                                    .simplified();
            setProperty("iaLastVariantClarificationAnswer", explicitSelection);
            appendMessage(QStringLiteral("IA MEMS"),
                          I18n::text(16416)
                              .arg(explicitSelection));
        }
    } else if (m_pendingClarificationQuestion.isEmpty() && !bareSelection) {
        setProperty("iaLastVariantClarificationQuestion", QVariant());
        setProperty("iaLastVariantClarificationAnswer", QVariant());
    }

    if (!m_pendingClarificationQuestion.isEmpty()) {
        const QString pending = m_pendingClarificationQuestion;
        m_pendingClarificationQuestion.clear();
        if (IaMemsConversationRouting::isSearchDirective(question)
            || IaMemsConversationRouting::isUnknownDirective(question)) {
            if (IaMemsConversationRouting::needsInductionClarification(pending)) {
                QString evidence;
                const QString resolved = resolveInductionFromKnownContext(pending, &evidence);
                if (resolved.isEmpty()) {
                    answerLocally(I18n::text(16417));
                    return;
                }
                effectiveQuestion = QStringLiteral("%1 %2").arg(pending, resolved);
                answerLocally(I18n::text(16418).arg(resolved, evidence));
            } else if (IaMemsConversationRouting::needsGenerationClarification(pending, m_detectedFamily)) {
                if (m_detectedFamily.isEmpty()) {
                    answerLocally(I18n::text(16419));
                    return;
                }
                effectiveQuestion = QStringLiteral("%1 MEMS %2").arg(pending, m_detectedFamily);
                answerLocally(I18n::text(16420).arg(m_detectedFamily));
            } else {
                effectiveQuestion = pending;
            }
        } else {
            if (IaMemsConversationRouting::needsInductionClarification(pending)) {
                const QString selected = IaMemsConversationRouting::explicitInduction(question);
                if (!selected.isEmpty()) {
                    setProperty("iaLastVariantClarificationQuestion", pending);
                    setProperty("iaLastVariantClarificationAnswer", selected);
                }
            }
            effectiveQuestion = QStringLiteral("%1 %2").arg(pending, question).simplified();
        }
        m_pendingClarificationQuestion.clear();
    }

    effectiveQuestion = IaMemsConversationRouting::enrichWithKnownGeneration(effectiveQuestion, m_detectedFamily);

    const QString prompt = clarificationPrompt(effectiveQuestion);
    if (!prompt.isEmpty()) {
        m_pendingClarificationQuestion = effectiveQuestion;
        answerLocally(prompt);
        return;
    }

    const QString localMpiAnswer = shortMpiAnswer(effectiveQuestion);
    if (!localMpiAnswer.isEmpty()) {
        answerLocally(localMpiAnswer);
        return;
    }

    updateDiagramSuggestion(effectiveQuestion);
    updateDocumentSuggestion(effectiveQuestion);

    if (m_sendButton)
        m_sendButton->setEnabled(false);
    m_question->setEnabled(false);

    m_service->askWithLibrary(IaMemsConversationRouting::focusedQuestion(effectiveQuestion));
}

void IaMemsTab::onServiceResponse(const QString &text)
{
    appendMessage(QStringLiteral("IA MEMS"), text);
    // Une opération de plusieurs pages propose TOUTES les images source
    // authentifiées (pages 59 à 62 pour la dépose de la culasse), pas
    // uniquement la première image retrouvée par recherche FTS.
    if(m_service && m_transcript){
        QStringList offered=m_service->property(
            "iaMemsLastDocumentaryImagePaths").toStringList();
        if(offered.isEmpty()){
            const QString legacy=m_service->property(
                "iaMemsLastDocumentaryImagePath").toString();
            if(!legacy.isEmpty())
                offered.append(legacy);
        }
        m_service->setProperty("iaMemsLastDocumentaryImagePaths",QVariant());
        m_service->setProperty("iaMemsLastDocumentaryImagePath",QVariant());
        QStringList imageRoots;
        for(const QString &database :
            MemsDocumentaryPackCatalog::installedDatabasePaths(
                MemsDocumentaryPackCatalog::selectedLanguage())){
            const QString imageRoot=QFileInfo(QDir(QFileInfo(database)
                .absolutePath()).filePath(QStringLiteral("images"))).canonicalFilePath();
            if(!imageRoot.isEmpty())
                imageRoots.append(imageRoot);
        }
        QStringList html;
        for(const QString &candidate:offered){
            const QFileInfo file(candidate);
            const QString canonical=file.canonicalFilePath();
            if(canonical.isEmpty() || !file.isFile() || file.isSymLink() ||
               m_offeredDocumentaryImagePaths.contains(canonical))
                continue;
            bool insideInstalledPack=false;
            for(const QString &imageRoot:imageRoots){
                if(canonical.startsWith(imageRoot+QLatin1Char('/'),
                                        Qt::CaseInsensitive)){
                    insideInstalledPack=true;
                    break;
                }
            }
            if(!insideInstalledPack)
                continue;
            m_offeredDocumentaryImagePaths.insert(canonical);
            const QString imageUrl=QUrl::fromLocalFile(canonical)
                .toString(QUrl::FullyEncoded).toHtmlEscaped();
            const QRegularExpression pageSuffix(
                QStringLiteral("_PDF_([0-9]+)\\.[^.]+$"),
                QRegularExpression::CaseInsensitiveOption);
            const QRegularExpressionMatch match=pageSuffix.match(file.fileName());
            const QString imageLabel=(match.hasMatch()
                ? I18n::text(16423).arg(match.captured(1).toInt())
                : file.fileName()).toHtmlEscaped();
            html.append(QStringLiteral(
                "<td style='vertical-align:top;padding:5px;'>"
                "<a href='%1'><b>%2</b><br>"
                "<img src='%1' width='330'></a></td>")
                .arg(imageUrl,imageLabel));
        }
        if(!html.isEmpty()){
            QString grid=QStringLiteral(
                "<p><b>%1</b></p>"
                "<table cellspacing='5' cellpadding='3'>").arg(I18n::text(16424).toHtmlEscaped());
            for(int i=0;i<html.size();i+=2){
                grid+=QStringLiteral("<tr>")+html.at(i);
                if(i+1<html.size())
                    grid+=html.at(i+1);
                grid+=QStringLiteral("</tr>");
            }
            grid+=QStringLiteral("</table>");
            m_transcript->append(grid);
        }
    }

    if (m_service && m_diagramButton) {
        const QString evidenceQuestion =
            m_service->property("iaMemsLastLibraryQuestion").toString().trimmed();
        const QString evidence =
            m_service->property("iaMemsLastLibraryEvidence").toString().trimmed();
        if (!evidenceQuestion.isEmpty() && !evidence.isEmpty()) {
            const IaMemsDiagramSuggestion suggestion =
                IaMemsDiagramCatalog::suggestionForEvidence(evidenceQuestion, evidence);
            if (suggestion.isValid()) {
                m_diagramTitle = suggestion.key;
                m_diagramQuestion = evidenceQuestion;
                m_diagramButton->setProperty("iaMemsDiagramEvidence", evidence);
                m_diagramButton->setText(I18n::text(16407));
                m_diagramButton->setVisible(true);
            }
        }
    }

    if (m_sendButton)
        m_sendButton->setEnabled(true);
    if (m_question) {
        m_question->setEnabled(true);
        m_question->setFocus();
    }
    updateStatus();
}

void IaMemsTab::onServiceSystemMessage(const QString &text)
{
    if (!text.trimmed().isEmpty())
        appendSystemMessage(text);
    updateStatus();
}

void IaMemsTab::updateStatus()
{
    if (!m_status)
        return;

    QStringList parts;
    parts << (m_connected ? I18n::text(16421) : I18n::text(16422));
    if (m_service)
        parts << m_service->statusText();

    m_status->setText(parts.join(QStringLiteral("  •  ")));
    m_status->setToolTip(m_service ? m_service->lastError() : QString());
}

void IaMemsTab::onEcuConnected()
{
    m_connected = true;
    if (m_service)
        m_service->setConnected(true);
    updateStatus();
}

void IaMemsTab::onEcuDisconnected()
{
    m_connected = false;
     m_detectedFamily.clear();
    m_firmwareIdentifier.clear();
    m_ecuIdHex.clear();
    if (m_service)
        m_service->setConnected(false);
    updateStatus();
}

void IaMemsTab::onInjectionSample(double finalMs,
                                  double baseMs,
                                  double transientMs,
                                  quint16,
                                  quint16,
                                  quint8 transientCounter)
{
    if (!m_connected || !m_mems || !m_mems->isConnected()) return;
    if(m_service)m_service->addInjectionObservation(finalMs,baseMs,transientMs,transientCounter);
}

void IaMemsTab::captureEcuSample()
{
    if (!m_mems || !m_service || !m_connected || !m_mems->isConnected())
        return;

    // Structured K-Line samples are published by MainWindow, not the legacy DLL buffer.
    if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J||m_mems->ecuFamily()==MemsEcuFamily::Mems3)return;
    Mems16Na::SessionEvidence na;
    mems_data *data = m_mems->getData(&na);
    // The MainWindow publishes the exact Diagnostic snapshot for NA.
    // Never add a second legacy interpretation of a confirmed NA sample.
    if (!data || na.identifiedProfile())
        return;

    ExpertObservation observation;
    observation.timestampMs = QDateTime::currentMSecsSinceEpoch();

    observation.values.insert(QStringLiteral("rpm"), data->engine_rpm);
    observation.values.insert(QStringLiteral("coolant_raw"),data->coolant_temp);
    observation.values.insert(QStringLiteral("intake_raw"),data->intake_air_temp);
    observation.values.insert(QStringLiteral("idle_switch_raw"),data->idle_switch);
    observation.values.insert(QStringLiteral("dtc0_raw"),data->dtc0);
    observation.values.insert(QStringLiteral("dtc1_raw"),data->dtc1);
    if(Mems219::temperatureAvailable(data->coolant_temp))
        observation.values.insert(QStringLiteral("coolant_c"), static_cast<int>(data->coolant_temp) - 55.0);
    if(Mems219::temperatureAvailable(data->intake_air_temp))
        observation.values.insert(QStringLiteral("intake_air_c"), static_cast<int>(data->intake_air_temp) - 55.0);
    observation.values.insert(QStringLiteral("map_kpa"), data->map_kpa);
    observation.values.insert(QStringLiteral("battery_v"), data->battery_voltage / 10.0);
    observation.values.insert(QStringLiteral("lambda_mv"), data->lambda_voltage * 5.0);
    const auto shortTrim=Mems219::correctionReading(na,true,data->short_term_fuel_trim);
    const auto longTrim=Mems219::correctionReading(na,false,data->long_term_fuel_trim);
    observation.values.insert(QStringLiteral("short_term_trim_raw"),data->short_term_fuel_trim);
    observation.values.insert(QStringLiteral("long_term_trim_raw"),data->long_term_fuel_trim);
    if(shortTrim.kind==Mems219::CorrectionKind::Qualified)
        observation.values.insert(QStringLiteral("short_term_trim_pct"),shortTrim.value);
    else if(shortTrim.kind==Mems219::CorrectionKind::Historical)
        observation.values.insert(QStringLiteral("short_term_trim_raw_delta"),shortTrim.value);
    if(longTrim.kind==Mems219::CorrectionKind::Qualified)
        observation.values.insert(QStringLiteral("injection_time_us"),longTrim.value);
    else if(longTrim.kind==Mems219::CorrectionKind::Historical)
        observation.values.insert(QStringLiteral("long_term_trim_raw_delta"),longTrim.value);
    observation.values.insert(QStringLiteral("ignition_advance_deg"), data->ignition_advance * 0.5 - 24.0);
    observation.values.insert(QStringLiteral("coil_time_ms"), data->coil_time * 0.002);
    observation.values.insert(QStringLiteral("iac_position"), data->iac_position);
    observation.values.insert(QStringLiteral("idle_error_raw"), data->idle_error);

    observation.values.insert(QStringLiteral("idle_error_hot_corrected"),
        LegacyHotIdle::corrected(LegacyHotIdle::raw(data->idle_error2,data->uk10),data->idle_hot));

    observation.values.insert(QStringLiteral("uk3_raw"), data->uk3);
    const auto frame=Mems217::frame7d(na);
    const unsigned loop=Mems217::present(frame,10)?frame.bytes[10]:data->closed_loop;
    if(Mems217::ordinaryLoopKnown(na,loop))
        observation.values.insert(QStringLiteral("closed_loop"),loop);
    observation.values.insert(QStringLiteral("closed_loop_raw"),data->closed_loop);
    observation.values.insert(QStringLiteral("idle_switch_closed"), data->idle_switch == 0 ? 1.0 : 0.0);
    observation.values.insert(QStringLiteral("throttle_pot_raw"), data->throttle_pot);
    const auto dtc2=MemsExtendedDtc::diagnosticDtc2(&na,data->dtc2);
    const char *firmware=na.firmwareName().c_str();
    if(MemsExtendedDtc::dtc2Known(firmware)&&dtc2.status!=MemsExtendedDtc::Status::Missing&&dtc2.raw!=255)
        observation.values.insert(QStringLiteral("lambda_fault_active"),(dtc2.faults&4)?1.0:0.0);
    observation.values.insert(QStringLiteral("tps_fault_active"),
        ((data->dtc1&0x80)||(MemsExtendedDtc::short13(firmware)&&(dtc2.faults&1)))?1.0:0.0);
    // Keep the historical raw octets, but use the same interpreted bits as Diagnostic.
    observation.values.insert(QStringLiteral("dtc2_raw"),dtc2.raw);
    observation.values.insert(QStringLiteral("fault_mask_raw"),
                              static_cast<double>(static_cast<quint32>(data->dtc0)
                              | (static_cast<quint32>(data->dtc1) << 8)
                              | (static_cast<quint32>(data->dtc2) << 16)));
    quint64 mask=quint64(data->dtc0)|(quint64(data->dtc1)<<8)|(quint64(dtc2.faults)<<16);
    bool complete=dtc2.status==MemsExtendedDtc::Status::Decoded;
    for(int group=3;group<=5;++group){
        const auto dtc=na.extendedDtc(group,group==3?data->dtc3:group==4?data->dtc4:data->dtc5);
        observation.values.insert(QStringLiteral("dtc%1_raw").arg(group),
            dtc.status==MemsExtendedDtc::Status::Missing?
                (group==3?data->dtc3:group==4?data->dtc4:data->dtc5):dtc.raw);
        mask|=quint64(dtc.faults)<<(group*8);
        if(dtc.status==MemsExtendedDtc::Status::Missing||dtc.status==MemsExtendedDtc::Status::Unverified)
            complete=false;
    }
    observation.values.insert(QStringLiteral("fault_mask"),double(mask));
    observation.values.insert(QStringLiteral("fault_interpretation_complete"),complete?1.0:0.0);
    IaMemsNa::appendOrdinaryReceivedEvidence(observation,na,*data);

     m_service->addObservation(observation);
}
