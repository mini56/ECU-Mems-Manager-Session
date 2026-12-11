#include "MemsDocumentaryUpdateDialog.h"
#include "../i18n.h"
#include "../nativewindowstyle.h"
#include <QApplication>
#include "MemsDocumentaryLocalInstaller.h"
#ifdef Q_OS_WIN
#include "MemsDocumentaryWindowsTransport.h"
#include <QSharedPointer>
#include <QThread>
#endif

#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

namespace {
constexpr qint64 kMaxManifestBytes = 256 * 1024;
constexpr qint64 kMaxEncryptedPackBytes = 256LL * 1024 * 1024;

// Only translate user-visible errors here. The original error strings
// are retained by the transport and installer, including retry decisions.
QString documentaryErrorText(const QString &raw)
{
    if(raw.isEmpty())return raw;
    static const struct { const char *source; int key; } messages[]={
        {"SQLite documentaire illisible.",2982100},
        {"Base refusée : langue, provenance, pages, index, intégrité ou illustrations non conformes.",2982101},
        {"Fichier SQLite documentaire absent ou trop volumineux.",2982102},
        {"Emplacement documentaire Windows indisponible.",2982103},
        {"Pack documentaire sans identifiants du schéma commun.",2982104},
        {"Installation annulée : un document existe déjà dans une autre collection. Aucun ancien manuel n'est remplacé.",2982105},
        {"Doublon de collection documentaire installée.",2982106},
        {"Impossible de créer le dossier documentaire.",2982107},
        {"Impossible de préparer la nouvelle base.",2982108},
        {"Copie des pages constructeur impossible.",2982109},
        {"Contrôle final du pack échoué : %1",2982110},
        {"Sauvegarde de l'ancienne base impossible : installation annulée.",2982111},
        {"Installation annulée. Ancienne base restaurée.",2982112},
        {"Langue de base non prise en charge.",2982113},
        {"Fichier documentaire %1 introuvable ou ambigu.",2982114},
        {"Archive ZIP documentaire invalide.",2982115},
        {"Langue non prise en charge.",2982116},
        {"Dossier temporaire indisponible.",2982117},
        {"Extracteur ZIP Windows introuvable.",2982118},
        {"Extraction ZIP refusée ; aucune base modifiée.",2982119},
        {"Archive contenant trop de fichiers ou de données.",2982120},
        {"Import ZIP intégré uniquement sous Windows ; utiliser un dossier déjà extrait pour le test.",2982121},
        {"Mot de passe obligatoire.",2982122},
        {"Dossier temporaire inaccessible.",2982123},
        {"Pack documentaire chiffré refusé : %1",2982124},
        {"dérivation de la clé impossible.",2982125},
        {"moteur cryptographique Windows indisponible.",2982126},
        {"initialisation AES-256 impossible.",2982127},
        {"mot de passe incorrect ou paquet altéré (authentification AES-GCM).",2982128},
        {"fichier absent ou taille invalide.",2982129},
        {"mot de passe obligatoire.",2982130},
        {"fichier inaccessible.",2982131},
        {"archive tronquée.",2982132},
        {"format ou version inconnue.",2982133},
        {"longueur ou en-tête invalide.",2982134},
        {"AES-GCM disponible uniquement dans le Setup Windows.",2982135},
        {"le contenu déchiffré n'est pas une archive ZIP.",2982136},
        {"destination temporaire inaccessible.",2982137},
        {"échec de l'écriture sécurisée du ZIP.",2982138},
        {"Ouverture HTTPS impossible",2982139},
        {"TLS 1.2 indisponible sur Windows",2982140},
        {"Connexion au serveur impossible",2982141},
        {"Requête HTTPS impossible",2982142},
        {"Protection HTTPS indisponible",2982143},
        {"Configuration du proxy impossible",2982144},
        {"Reprise HTTPS impossible",2982145},
        {"Échec du téléchargement HTTPS",2982146},
        {"Statut HTTPS illisible",2982147},
        {"Serveur HTTP %1",2982148},
        {"Réponse de reprise HTTP invalide.",2982149},
        {"Impossible d'écrire le fichier de reprise.",2982150},
        {"Téléchargement interrompu",2982151},
        {"Lecture HTTPS interrompue",2982152},
        {"Réception interrompue.",2982153},
        {"Fichier trop volumineux.",2982154},
        {"Écriture du pack interrompue.",2982155},
        {"Fichier incomplet ou SHA-256 non conforme.",2982156},
        {"Catalogue GitHub vide.",2982157},
        {"Adresse HTTPS ou limite de fichier invalide.",2982158},
        {"Empreinte SHA-256 absente ou invalide.",2982159},
        {"Impossible de finaliser le pack vérifié.",2982160},
        {"Transport Windows indisponible.",2982161}
    };
    for(const auto &item:messages) {
        const QString source=QString::fromUtf8(item.source);
        if(raw==source)return I18n::text(item.key);
        const int placeholder=source.indexOf(QStringLiteral("%1"));
        if(placeholder>=0) {
            const QString prefix=source.left(placeholder);
            const QString suffix=source.mid(placeholder+2);
            if(!prefix.isEmpty()&&raw.startsWith(prefix)&&raw.endsWith(suffix)&&
               raw.size()>=prefix.size()+suffix.size()) {
                const QString value=raw.mid(prefix.size(),raw.size()-prefix.size()-suffix.size());
                return I18n::text(item.key).arg(documentaryErrorText(value));
            }
        }
        // WinHTTP error codes are evidence, not translated text.
        if(raw.startsWith(source+QStringLiteral(" (WinHTTP "))&&raw.endsWith(QLatin1Char(')')))
            return I18n::text(item.key)+raw.mid(source.size());
    }
    return raw;
}

QNetworkRequest secureRequest(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setRawHeader("User-Agent", "ECU-MEMS-Manager-SESSION-documentary-updater");
    return request;
}

QString languageName(const QString &language)
{
    if (language == QStringLiteral("fr")) return QStringLiteral("Français");
    if (language == QStringLiteral("pt")) return QStringLiteral("Português");
    if (language == QStringLiteral("es")) return QStringLiteral("Español");
    if (language == QStringLiteral("it")) return QStringLiteral("Italiano");
    if (language == QStringLiteral("de")) return QStringLiteral("Deutsch");
    if (language == QStringLiteral("nl")) return QStringLiteral("Nederlands");
    if (language == QStringLiteral("ja")) return QStringLiteral("日本語");
    return QStringLiteral("English");
}
}

MemsDocumentaryUpdateDialog::MemsDocumentaryUpdateDialog(
    const QString &language, QWidget *parent)
    : QDialog(parent),
      m_language(language.left(2).toLower())
{
    if (m_language != QStringLiteral("fr") &&
        m_language != QStringLiteral("en") &&
        m_language != QStringLiteral("pt") &&
        m_language != QStringLiteral("es") &&
        m_language != QStringLiteral("it") &&
        m_language != QStringLiteral("de") &&
        m_language != QStringLiteral("nl") &&
        m_language != QStringLiteral("ja"))
        m_language = QStringLiteral("fr");

    setWindowTitle(I18n::text(16300));
    setObjectName(QStringLiteral("documentaryUpdateDialog"));
    setMinimumWidth(430);
    setModal(true);
    const bool dark=qApp&&qApp->property("ecuDarkTheme").toBool();
    setStyleSheet(dark?QStringLiteral(
        "QDialog{background:#090e13;color:#e7ecef;}"
        "QLabel{color:#e7ecef;background:transparent;}"
        "QPushButton{background:#18232b;color:#edf2f5;border:1px solid #3b4b58;border-radius:5px;padding:6px;}"
        "QPushButton:hover,QPushButton:focus{border-color:#ff8a00;}"
        "QPushButton:disabled{background:#171e24;color:#69747d;border-color:#29323a;}"):
        QStringLiteral(
        "QDialog{background:#ffffff;color:#202936;}"
        "QLabel{color:#202936;background:transparent;}"
        "QPushButton{background:#f0f4f8;color:#202936;border:1px solid #bfcbd7;border-radius:5px;padding:6px;}"
        "QPushButton:hover,QPushButton:focus{border-color:#f07800;}"
        "QPushButton:disabled{background:#e9edf1;color:#8b939c;border-color:#d5dde5;}"));
    applyNativeTitleBar(this,dark);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18,18,18,16);
    layout->setSpacing(14);
    QLabel *heading = new QLabel(
        I18n::text(16301).arg(
               languageName(m_language)), this);
    heading->setWordWrap(true);
    heading->setStyleSheet(QStringLiteral(
        "font-size:14px;font-weight:700;color:#ff9828;"));
    layout->addWidget(heading);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("documentaryUpdateStatus"));
    m_status->setWordWrap(true);
    m_status->setMinimumHeight(64);
    layout->addWidget(m_status);

    m_progress = new QProgressBar(this);
    m_progress->setObjectName(QStringLiteral("documentaryDownloadProgress"));
    m_progress->setRange(0,100);
    m_progress->setValue(0);
    m_progress->setVisible(false);
    layout->addWidget(m_progress);

    QHBoxLayout *actions = new QHBoxLayout;
    m_check = new QPushButton(
        I18n::text(16302), this);
    m_check->setObjectName(QStringLiteral("documentaryCheckUpdate"));
    m_download = new QPushButton(
        I18n::text(16303), this);
    m_download->setObjectName(QStringLiteral("documentaryDownloadUpdate"));
    m_download->setEnabled(false);
    m_installLocal = new QPushButton(
        I18n::text(16304),this);
    m_installLocal->setObjectName(QStringLiteral("documentaryInstallLocalEncrypted"));
    QPushButton *close = new QPushButton(
        I18n::text(16305), this);
    actions->addWidget(m_check);
    actions->addWidget(m_download);
    actions->addWidget(m_installLocal);
    actions->addWidget(close);
    layout->addLayout(actions);

    connect(m_check,&QPushButton::clicked,this,[this](){checkManifest();});
    connect(m_download,&QPushButton::clicked,this,[this](){startDownload();});
    connect(m_installLocal,&QPushButton::clicked,this,[this](){installLocalEncrypted();});
    connect(close,&QPushButton::clicked,this,&QDialog::reject);
    checkManifest();
}

MemsDocumentaryUpdateDialog::~MemsDocumentaryUpdateDialog()
{
    if (m_reply)
        m_reply->abort();
    if (m_target)
        m_target->cancelWriting();
}

void MemsDocumentaryUpdateDialog::setStatus(const QString &message)
{
    if (m_status)
        m_status->setText(message);
}

void MemsDocumentaryUpdateDialog::setBusy(bool busy)
{
    m_check->setEnabled(!busy);
    m_download->setEnabled(!busy && m_offer.available);
    if(m_installLocal) m_installLocal->setEnabled(!busy);
}

void MemsDocumentaryUpdateDialog::checkManifest()
{
#ifdef Q_OS_WIN
    checkManifestWindows();
    return;
#endif
    if (m_reply)
        return;
    m_offer = MemsDocumentaryOffer{};
    m_manifestBytes.clear();
    setBusy(true);
    setStatus(I18n::text(16306));

    QNetworkReply *reply = m_network.get(secureRequest(
        QUrl(MemsDocumentaryPackCatalog::manifestUrl())));
    m_reply = reply;
    connect(reply,&QNetworkReply::readyRead,this,[this,reply](){
        const QByteArray data = reply->readAll();
        if (m_manifestBytes.size() + data.size() > kMaxManifestBytes) {
            reply->abort();
            return;
        }
        m_manifestBytes.append(data);
    });
    connect(reply,&QNetworkReply::finished,this,[this,reply](){
        if (m_reply != reply)
            return;
        const QByteArray tail = reply->readAll();
        if (m_manifestBytes.size() + tail.size() <= kMaxManifestBytes)
            m_manifestBytes.append(tail);
        m_reply = nullptr;
        const int httpStatus=reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString networkReason=reply->errorString();
        const bool success = reply->error() == QNetworkReply::NoError &&
            httpStatus == 200 &&
            reply->url().scheme() == QStringLiteral("https") &&
            !m_manifestBytes.isEmpty() &&
            m_manifestBytes.size() <= kMaxManifestBytes;
        reply->deleteLater();
        if (!success) {
            // Une erreur SSL, réseau ou HTTP doit être visible et diagnosticable,
            // sans prétendre qu'aucune base n'est publiée sur GitHub.
            const QString reason=QStringLiteral("HTTP %1 / %2")
                .arg(httpStatus).arg(networkReason.left(180));
            setStatus(I18n::text(16307)
                    .arg(reason));
        } else {
            showManifestResult(m_manifestBytes);
        }
        setBusy(false);
    });
}

void MemsDocumentaryUpdateDialog::showManifestResult(const QByteArray &data)
{
            m_offer = MemsDocumentaryPackCatalog::parseManifest(
                data, m_language);
            if (!m_offer.error.isEmpty()) {
                setStatus(I18n::text(16308));
            } else if (!m_offer.available) {
                setStatus(I18n::text(16309).arg(
                        languageName(m_language)));
            } else {
                QSettings versionSettings(QSettings::IniFormat,
                    QSettings::UserScope,QStringLiteral("ECU_Mems_Manager"));
                const QString savedVersion=versionSettings.value(
                    QStringLiteral("DocumentaryVersions/%1").arg(m_language))
                    .toString();
                if(savedVersion==m_offer.version &&
                   QFileInfo::exists(MemsDocumentaryPackCatalog::installedDatabasePath(
                        m_language))){
                    m_offer.available=false;
                    setStatus(I18n::text(16310)
                            .arg(languageName(m_language),savedVersion));
                }else setStatus(I18n::text(16311)
                        .arg(m_offer.version));
            }

}


#ifdef Q_OS_WIN
void MemsDocumentaryUpdateDialog::checkManifestWindows()
{
    if (m_windowsTransportBusy)
        return;
    m_offer=MemsDocumentaryOffer{};
    m_windowsTransportBusy=true;
    setBusy(true);
    setStatus(I18n::text(16312));

    const QString url=MemsDocumentaryPackCatalog::manifestUrl();
    auto result=QSharedPointer<MemsDocumentaryHttpResult>::create();
    QThread *worker=QThread::create([result,url](){
        *result=MemsDocumentaryWindowsTransport::get(url,kMaxManifestBytes);
    });
    connect(worker,&QThread::finished,this,[this,result](){
        m_windowsTransportBusy=false;
        if(result->ok()){
            showManifestResult(result->body);
        }else{
            setStatus(I18n::text(16313).arg(documentaryErrorText(result->error)));
        }
        setBusy(false);
    });
    connect(worker,&QThread::finished,worker,&QObject::deleteLater);
    worker->start();
}

void MemsDocumentaryUpdateDialog::downloadPackWindows()
{
    if(m_windowsTransportBusy || !m_offer.available)
        return;
    const QString root=QStandardPaths::writableLocation(
        QStandardPaths::AppLocalDataLocation);
    if(root.isEmpty()){
        setStatus(I18n::text(16314));
        return;
    }
    const QString directory=QDir(root).filePath(
        QStringLiteral("documentary/downloads/%1").arg(m_language));
    if(!QDir().mkpath(directory)){
        setStatus(I18n::text(16315));
        return;
    }
    m_savedFilePath=QDir(directory).filePath(
        QStringLiteral("mems_documentary_%1_%2.encrypted")
            .arg(m_language,m_offer.version));
    const QString destination=m_savedFilePath;
    const QString url=m_offer.releaseUrl;
    const QByteArray expectedHash=m_offer.sha256.toLatin1();

    m_windowsTransportBusy=true;
    m_progress->setRange(0,0);
    m_progress->setVisible(true);
    setBusy(true);
    setStatus(I18n::text(16316));

    auto result=QSharedPointer<MemsDocumentaryHttpResult>::create();
    QThread *worker=QThread::create([result,url,destination,expectedHash](){
        *result=MemsDocumentaryWindowsTransport::get(
            url,kMaxEncryptedPackBytes,destination,expectedHash);
    });
    connect(worker,&QThread::finished,this,[this,result](){
        m_windowsTransportBusy=false;
        m_progress->setRange(0,100);
        m_progress->setVisible(false);
        if(result->ok()){
            installVerifiedDownloadedPackage();
        }else{
            setStatus(I18n::text(16317).arg(documentaryErrorText(result->error)));
        }
        setBusy(false);
    });
    connect(worker,&QThread::finished,worker,&QObject::deleteLater);
    worker->start();
}
#endif

void MemsDocumentaryUpdateDialog::startDownload()
{
#ifdef Q_OS_WIN
    downloadPackWindows();
    return;
#endif
    if (m_reply || !m_offer.available)
        return;
    const QString root = QStandardPaths::writableLocation(
        QStandardPaths::AppLocalDataLocation);
    if (root.isEmpty()) {
        setStatus(I18n::text(16318));
        return;
    }
    const QString dir = QDir(root).filePath(
        QStringLiteral("documentary/downloads/%1").arg(m_language));
    if (!QDir().mkpath(dir)) {
        setStatus(I18n::text(16319));
        return;
    }
    // Version and language were validated before any filesystem use.
    m_savedFilePath = QDir(dir).filePath(
        QStringLiteral("mems_documentary_%1_%2.encrypted")
            .arg(m_language, m_offer.version));
    m_target.reset(new QSaveFile(m_savedFilePath));
    if (!m_target->open(QIODevice::WriteOnly)) {
        m_target.reset();
        setStatus(I18n::text(16320));
        return;
    }
    m_sha.reset();
    m_progress->setRange(0,100);
    m_progress->setValue(0);
    m_progress->setVisible(true);
    setBusy(true);
    setStatus(I18n::text(16321));

    QNetworkReply *reply = m_network.get(secureRequest(QUrl(m_offer.releaseUrl)));
    m_reply = reply;
    connect(reply,&QNetworkReply::readyRead,this,[this,reply](){
        const QByteArray data = reply->readAll();
        if (!m_target || m_target->size() + data.size() > kMaxEncryptedPackBytes) {
            reply->abort();
            return;
        }
        if (m_target->write(data) != data.size()) {
            reply->abort();
            return;
        }
        m_sha.addData(data);
    });
    connect(reply,&QNetworkReply::downloadProgress,this,[this](qint64 received,qint64 total){
        if (received > kMaxEncryptedPackBytes || total > kMaxEncryptedPackBytes) {
            if (m_reply)
                m_reply->abort();
            return;
        }
        if (total > 0)
            m_progress->setValue(static_cast<int>(qMin<qint64>(100,received*100/total)));
    });
    connect(reply,&QNetworkReply::finished,this,[this,reply](){
        finishDownload(reply);
    });
}

void MemsDocumentaryUpdateDialog::finishDownload(QNetworkReply *reply)
{
    if (m_reply != reply)
        return;
    const QByteArray tail = reply->readAll();
    bool success = reply->error() == QNetworkReply::NoError &&
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200 &&
        reply->url().scheme() == QStringLiteral("https") &&
        m_target && m_target->size() + tail.size() <= kMaxEncryptedPackBytes;
    if (success) {
        success = m_target->write(tail) == tail.size();
        if (success)
            m_sha.addData(tail);
    }
    if (success) {
        success = m_sha.result().toHex() == m_offer.sha256.toLatin1() &&
            m_target->size() > 0;
    }
    if (success)
        success = m_target->commit();
    else if (m_target)
        m_target->cancelWriting();
    m_target.reset();
    m_reply = nullptr;
    reply->deleteLater();
    m_progress->setVisible(false);
    if (success) {
        installVerifiedDownloadedPackage();
    } else {
        setStatus(I18n::text(16322));
    }
    setBusy(false);
}

void MemsDocumentaryUpdateDialog::installVerifiedDownloadedPackage()
{
        bool accepted=false;
        QString password=QInputDialog::getText(
            this,I18n::text(16323),
            I18n::text(16324),
            QLineEdit::Password,QString(),&accepted);
        if(!accepted || password.isEmpty()){
            setStatus(I18n::text(16325));
            setBusy(false);
            return;
        }
        const QString error=MemsDocumentaryLocalInstaller::installEncrypted(
            m_savedFilePath,m_language,password);
        password.fill(QChar(' '));
        if(error.isEmpty()){
            QSettings settings(QSettings::IniFormat,QSettings::UserScope,
                               QStringLiteral("ECU_Mems_Manager"));
            settings.setValue(
                QStringLiteral("DocumentaryVersions/%1").arg(m_language),
                m_offer.version);
            settings.sync();
            setStatus(I18n::text(16326)
                   .arg(languageName(m_language),m_offer.version));
        }else{
            setStatus(documentaryErrorText(error));
            QMessageBox::warning(this,
                I18n::text(16327),documentaryErrorText(error));
        }

}

void MemsDocumentaryUpdateDialog::installLocalEncrypted()
{
    const QString archive=QFileDialog::getOpenFileName(
        this,I18n::text(16328),
        QString(),I18n::text(2982162));
    if(archive.isEmpty())
        return;
    bool accepted=false;
    QString password=QInputDialog::getText(
        this,I18n::text(16329),
        I18n::text(16330),
        QLineEdit::Password,QString(),&accepted);
    if(!accepted || password.isEmpty()){
        password.fill(QChar(' '));
        setStatus(I18n::text(16331));
        return;
    }
    setBusy(true);
    setStatus(I18n::text(16332));
    // Both online and offline delivery use the same AES-GCM gate. An
    // unencrypted ZIP must never be a supported installation shortcut.
    const QString error=MemsDocumentaryLocalInstaller::installEncrypted(
        archive,m_language,password);
    password.fill(QChar(' '));
    setBusy(false);
    if(!error.isEmpty()){
        setStatus(documentaryErrorText(error));
        QMessageBox::warning(this,
            I18n::text(16333),documentaryErrorText(error));
        return;
    }
    const QString message=I18n::text(16334)
        .arg(languageName(m_language));
    setStatus(message);
    QMessageBox::information(this,
        I18n::text(16335),message);
}
