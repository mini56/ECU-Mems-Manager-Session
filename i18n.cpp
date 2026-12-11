#include "i18n.h"
#include "mems_structured_display.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QDir>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QWidget>
#include <QXmlStreamReader>
#include <QTranslator>
#include <QByteArray>

I18n::I18n(QObject *parent) : QObject(parent) {}

I18n *I18n::instance()
{
    static I18n s_instance;
    return &s_instance;
}

bool I18n::load(const QString &languageCode)
{
    I18n *self = instance();
    self->m_language = languageCode.toLower();
    self->m_dictionary.clear();
    self->m_keyDictionary.clear();
    self->m_mems2JAdditionalLabels.clear();
    self->m_mems2JAdditionalTexts.clear();

    const QString base = QCoreApplication::applicationDirPath() + "/translations/";

    const auto loadJson = [self](const QString &fileName) {
        QFile jsonFile(fileName);
        if (!jsonFile.open(QIODevice::ReadOnly | QIODevice::Text))
            return;
        const QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
        if (!doc.isObject())
            return;
        const QJsonObject obj = doc.object();
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            bool ok = false;
            const int key = it.key().toInt(&ok);
            if (ok && it.value().isString())
                self->m_keyDictionary.insert(key, it.value().toString());
        }
    };

    // Retain the legacy external catalogues, including additional external
    // keys. The catalogue embedded at compilation is authoritative for the
    // keys it ships, so replacing just the EXE cannot leave stale UI strings.
    const auto loadCatalogues = [&](const QString &directory) {
        loadJson(directory + self->m_language + ".json");
        QDir rootDir(directory);
        const QStringList rootModules = rootDir.entryList(
            QStringList() << (self->m_language + "_*.json"), QDir::Files, QDir::Name);
        for (const QString &fileName : rootModules)
            loadJson(rootDir.filePath(fileName));
        const QString languagePath = directory + self->m_language + "/";
        QDir languageDir(languagePath);
        if (languageDir.exists()) {
            loadJson(languagePath + self->m_language + ".json");
            const QStringList modularFiles = languageDir.entryList(
                QStringList() << (self->m_language + "_*.json"), QDir::Files, QDir::Name);
            for (const QString &fileName : modularFiles)
                loadJson(languageDir.filePath(fileName));
        }
    };
    loadCatalogues(base);
    loadCatalogues(QStringLiteral(":/session-translations/"));

    // Separate technical-key namespace: no collision with numeric UI keys,
    // no legacy catalogue override, no change to the protocol or journal.
    QFile labels(QStringLiteral(":/session-translations/")+self->m_language+
                 QStringLiteral("/mems2j_additional_labels.json"));
    if(labels.open(QIODevice::ReadOnly)){
        const auto doc=QJsonDocument::fromJson(labels.readAll());
        if(doc.isObject()){
            const auto obj=doc.object();
            const auto fields=MemsStructuredDisplay::additional2JFields();
            for(int i=0;i<fields.count;++i){
                const auto &f=fields.rows[i];
                const QString key=QString::fromLatin1(f.key);
                const auto value=obj.value(key);
                if(value.isString()&&!value.toString().trimmed().isEmpty())
                    self->m_mems2JAdditionalLabels.insert(key,value.toString());
            }
        }
    }

    // Secondary 2J text is scoped to its new presentation paths.
    QFile secondary(QStringLiteral(":/session-translations/")+self->m_language+
                    QStringLiteral("/mems2j_additional_texts.json"));
    if(secondary.open(QIODevice::ReadOnly)){
        const auto doc=QJsonDocument::fromJson(secondary.readAll());
        const auto obj=doc.object();
        for(auto it=obj.constBegin();it!=obj.constEnd();++it)
            if(it.value().isString()&&!it.value().toString().trimmed().isEmpty())
                self->m_mems2JAdditionalTexts.insert(it.key(),it.value().toString());
    }
    const QString tsFile = base + "ECUMemsManager_" + self->m_language + ".ts";
    const bool legacyLoaded = self->loadDictionary(tsFile);

    return !self->m_keyDictionary.isEmpty() || legacyLoaded;
}

bool I18n::verifyEmbeddedCatalogues()
{
    const QStringList languages={QStringLiteral("fr"),QStringLiteral("en"),QStringLiteral("de"),
        QStringLiteral("es"),QStringLiteral("it"),QStringLiteral("pt"),QStringLiteral("nl"),QStringLiteral("ja")};
    for(const QString &lang:languages){
        const QDir folder(QStringLiteral(":/session-translations/")+lang);
        QStringList names{lang+QStringLiteral(".json")};
        names+=folder.entryList(QStringList{lang+QStringLiteral("_*.json")},QDir::Files,QDir::Name);
        if(names.size()<2||!load(lang))return false;
        QHash<int,QString> expected;
        for(const QString &name:names){
            QFile file(folder.filePath(name));
            if(!file.open(QIODevice::ReadOnly))return false;
            const auto doc=QJsonDocument::fromJson(file.readAll());
            if(!doc.isObject())return false;
            const auto obj=doc.object();
            for(auto it=obj.constBegin();it!=obj.constEnd();++it){
                bool ok=false;const int key=it.key().toInt(&ok);
                if(ok&&it.value().isString())expected.insert(key,it.value().toString());
            }
        }
        if(expected.isEmpty())return false;
        // Check the actual embedded 2J catalogue and its presentation lookup.
        QFile labels(folder.filePath(QStringLiteral("mems2j_additional_labels.json")));
        if(!labels.open(QIODevice::ReadOnly))return false;
        const auto labelDoc=QJsonDocument::fromJson(labels.readAll());
        if(!labelDoc.isObject())return false;
        const auto labelObject=labelDoc.object();
        const auto fields=MemsStructuredDisplay::additional2JFields();
        if(labelObject.size()!=fields.count||instance()->m_mems2JAdditionalLabels.size()!=fields.count)return false;
        for(int i=0;i<fields.count;++i){
            const auto &f=fields.rows[i];
            const QString key=QString::fromLatin1(f.key);
            const QString fallback=QString::fromUtf8(f.rawLabel);
            const auto translated=labelObject.value(key);
            if(!translated.isString()||translated.toString().trimmed().isEmpty()||
               mems2JAdditionalLabel(key,fallback)!=translated.toString()||
               (lang==QStringLiteral("fr")&&translated.toString()!=fallback))return false;
        }
        if(mems2JAdditionalLabel(QStringLiteral("_unknown_2j_label"),QStringLiteral("fallback"))!=QStringLiteral("fallback"))
            return false;
        QFile secondary(folder.filePath(QStringLiteral("mems2j_additional_texts.json")));
        QFile secondaryFr(QStringLiteral(":/session-translations/fr/mems2j_additional_texts.json"));
        if(!secondary.open(QIODevice::ReadOnly)||!secondaryFr.open(QIODevice::ReadOnly))return false;
        const auto textDoc=QJsonDocument::fromJson(secondary.readAll());
        const auto frDoc=QJsonDocument::fromJson(secondaryFr.readAll());
        if(!textDoc.isObject()||!frDoc.isObject())return false;
        const auto texts=textDoc.object();
        const auto fr=frDoc.object();
        if(texts.size()!=37||fr.size()!=37||instance()->m_mems2JAdditionalTexts.size()!=37)return false;
        for(auto it=fr.constBegin();it!=fr.constEnd();++it){
            const auto translated=texts.value(it.key());
            if(!it.value().isString()||it.value().toString()!=it.key()||
               !translated.isString()||translated.toString().trimmed().isEmpty()||
               mems2JAdditionalText(it.key())!=translated.toString())return false;
            for(const QString &token:{QStringLiteral("%1"),QStringLiteral("%2"),QStringLiteral("%3")})
                if(it.key().count(token)!=translated.toString().count(token))return false;
        }
        if(mems2JAdditionalText(QStringLiteral("_unknown_2j_text"))!=QStringLiteral("_unknown_2j_text"))return false;
        for(auto it=expected.cbegin();it!=expected.cend();++it)
            if(!it.value().isEmpty()&&text(it.key())!=it.value())return false;
        // P09: every dedicated Analysis label must exist in the actual
        // embedded catalogue, including the timestamp format placeholder.
        for(int key=297419601;key<=297419628;++key)
            if(expected.value(key).trimmed().isEmpty()||text(key)!=expected.value(key))return false;
        if(text(297419623).count(QStringLiteral("%1"))!=1)return false;
        if(text(297419626).count(QStringLiteral("%1"))!=1||
           text(297419626).count(QStringLiteral("%2"))!=1||
           text(297419628).count(QStringLiteral("%1"))!=1||
           text(297419628).contains(QStringLiteral("%2")))return false;
        for(int key:{297419624,297419625,297419627})
            if(text(key).contains(QStringLiteral("%1"))||text(key).contains(QStringLiteral("%2")))return false;
        // P09: complete DTC presentation catalogue, separate from the decoder.
        for(int key=297419701;key<=297419742;++key)
            if(expected.value(key).trimmed().isEmpty()||text(key)!=expected.value(key))return false;
        // Exact dialog and Qt button keys reported by the installed 329.
        for(int key=2982000;key<=2982033;++key)
            if(expected.value(key).trimmed().isEmpty()||text(key)==QStringLiteral("[%1]").arg(key))return false;
        for(int key:{2981000,2982100,2982200,2982300,2982400,2982500,2982600,2982601,2982602,2982603})
            if(expected.value(key).trimmed().isEmpty()||text(key)==QStringLiteral("[%1]").arg(key))return false;
        // Check the actual Qt translation route of the OK/Yes/No buttons.
        if(QCoreApplication::translate("QPlatformTheme","OK")!=text(2982033)||
           QCoreApplication::translate("QMessageBox","Yes")!=text(2982002)||
           QCoreApplication::translate("QDialogButtonBox","No")!=text(2982003))return false;
    }
    return true;
}

bool I18n::loadDictionary(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QXmlStreamReader xml(&file);
    QString source;
    QString translation;
    bool inMessage = false;

    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == QStringLiteral("message")) {
                inMessage = true;
                source.clear();
                translation.clear();
            } else if (inMessage && xml.name() == QStringLiteral("source")) {
                source = xml.readElementText(QXmlStreamReader::IncludeChildElements);
            } else if (inMessage && xml.name() == QStringLiteral("translation")) {
                translation = xml.readElementText(QXmlStreamReader::IncludeChildElements);
            }
        } else if (xml.isEndElement() && xml.name() == QStringLiteral("message")) {
            if (!source.isEmpty())
                m_dictionary.insert(source, translation.isEmpty() ? source : translation);
            inMessage = false;
        }
    }

    return !xml.hasError() && !m_dictionary.isEmpty();
}

QString I18n::lookup(const QString &source) const
{
    if (source.isEmpty()) return source;
    const auto numericToken = [this](const QString &value, bool *matched) -> QString {
        *matched = false;
        if (value.size() < 2 || value.at(0).unicode() != 64) return QString();
        bool ok = false;
        const int key = value.mid(1).toInt(&ok);
        if (!ok) return QString();
        *matched = true;
        return lookupKey(key);
    };
    bool matched = false;
    const QString keyed = numericToken(source, &matched);
    if (matched) return keyed;
    const auto it = m_dictionary.constFind(source);
    return it == m_dictionary.constEnd() || it.value().isEmpty() ? source : it.value();
}

QString I18n::lookupKey(int key) const
{
    const auto it = m_keyDictionary.constFind(key);
    if (it != m_keyDictionary.constEnd() && !it.value().isEmpty()) return it.value();
    return QString("[%1]").arg(key, 4, 10, QLatin1Char('0'));
}

QString I18n::text(const char *source) { return instance()->lookup(QString::fromUtf8(source)); }
QString I18n::text(const QString &source) { return instance()->lookup(source); }
QString I18n::text(int key) { return instance()->lookupKey(key); }
QString I18n::mems2JAdditionalLabel(const QString &key,const QString &fallback)
{
    if(key.isEmpty())return fallback;
    const auto *self=instance();
    const auto it=self->m_mems2JAdditionalLabels.constFind(key);
    return it==self->m_mems2JAdditionalLabels.constEnd()?fallback:it.value();
}
QString I18n::mems2JFieldLabel(const QString &key,int numeric,const char *description)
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

QString I18n::mems2JAdditionalText(const QString &source)
{
    const auto *self=instance();
    const auto it=self->m_mems2JAdditionalTexts.constFind(source);
    return it==self->m_mems2JAdditionalTexts.constEnd()?source:it.value();
}
QString I18n::language() { return instance()->m_language; }

// Native status text used by the Overview and Errors cards.
QString I18n::disconnectedStatus()
{
    return text(2981000);
}

namespace {
class SessionQtTranslator final : public QTranslator
{
public:
    using QTranslator::QTranslator;
    bool isEmpty() const override { return false; }
    QString translate(const char *context,const char *sourceText,
                      const char *disambiguation=nullptr,int n=-1) const override
    {
        Q_UNUSED(disambiguation)
        Q_UNUSED(n)
        const QByteArray ctx(context);
        if(ctx=="MemsDocumentaryPresentation") {
            static const struct { const char *source; int key; } messages[]={
                {"Base documentaire Rover absente.",299810200},
                {"Ouverture SQLite impossible : %1",299810201},
                {"Lecture seule documentaire non garantie.",299810202},
                {"Schéma documentaire natif incomplet : %1",299810203},
                {"Métadonnées documentaires invalides.",299810204},
                {"Langues des sources incohérentes.",299810205},
                {"Index documentaire natif incomplet.",299810206},
                {"Intégrité SQLite documentaire non conforme.",299810207},
                {"Références documentaires incohérentes.",299810208},
                {"Schéma documentaire incomplet : %1",299810209},
                {"Corpus Rover incomplet ou provenance invalide (482 pages requises).",299810210},
                {"Métadonnées multilingues Rover absentes.",299810211},
                {"Version ou provenance multilingue incorrecte.",299810212},
                {"Références de la base documentaire incohérentes.",299810213},
                {"Vérification de la couverture française impossible.",299810214},
                {"Rubriques retrouvées pour « %1 » :",299810215},
                {" [mention dans le document]",299810216},
                {" — %1 références",299810217},
                {" — page %1",299810218},
                {"Réponds par le numéro de la rubrique à consulter, ou écris une autre recherche.",299810219},
                {"Manuel constructeur %1 — %2 étapes disponibles dans l'ordre.",299810220},
                {"Précautions constructeur :",299810221},
                {"Étapes de l'opération :",299810222},
                {"Dépose",299810223},
                {"Repose",299810224},
                {"Contrôle",299810225},
                {"Réglage",299810226},
                {"Manuel constructeur %1 — %2 étapes conservées dans l'ordre d'origine.",299810227},
                {"Précautions et conditions documentaires :",299810228},
                {"Pages constructeur associées : %1.",299810229},
                {"Mention de « %1 » dans la documentation :",299810230},
                {"Source constructeur : %1%2",299810231},
                {", page %1",299810232},
                {"\nSource constructeur : %1",299810233},
                {"Aucun texte disponible pour cette rubrique.",299810234},
                {"Référence ECU retrouvée dans la base locale : %1.",299810300},
                {"Marque",299810301},
                {"Système",299810302},
                {"Injection",299810303},
                {"Constructeur(s)",299810304},
                {"Modèle(s)",299810305},
                {"Années répertoriées : %1",299810306},
                {"Notes de référence : %1",299810307},
                {"Affectations enregistrées :",299810308},
                {"%1 autres affectations consultables dans « Base de données ».",299810309},
                {"%1 fichier(s) associé(s) dans la base.",299810310},
                {"Source : base ECU locale de SESSION, en lecture seule.",299810311},
                {"La base des références ECU n'a pas pu être ouverte. Je ne peux pas vérifier « %1 » actuellement. Aucune identification n'est inventée.",299810312},
                {"La référence « %1 » n'a pas été identifiée dans les références ECU et les faits experts actuellement disponibles. Ce résultat ne prouve pas qu'elle n'existe pas ; il ne s'agit pas d'une recherche de procédure RAVE. Vérifie le code complet inscrit sur le calculateur ou consulte la page « Base de données ».",299810313},
                {"MEMSLibrary.dll absente.",299810314},
                {"MEMSLibrary_Pack_001 absent.",299810315},
                {"Chargement MEMSLibrary.dll impossible : %1",299810316},
                {"ABI2 MEMSLibrary incomplète.",299810317},
                {"Identité ABI2 MEMSLibrary invalide.",299810318},
                {"Validation du pack MEMSLibrary impossible (code %1).",299810319},
                {"Le pack MEMSLibrary chargé n'est pas le Pack001 validé.",299810320},
                {"page %1",299810321},
                {"page non indiquée",299810322},
                {"Source %1, %2",299810323},
                {"révision %1",299810324},
                {"langue %1",299810325},
                {"type %1",299810326},
                {"Pack001 absent",299810327},
                {"Index documentaire Pack001 indisponible",299810328},
                {" [famille : %1]",299810329},
                {" (source : %1)",299810330},
                {" [preuve : %1]",299810331},
                {"Informations supplémentaires de la base experte :\n",299810332}
            };
            const QString source=QString::fromUtf8(sourceText);
            for(const auto &item:messages)
                if(source==QString::fromUtf8(item.source))return I18n::text(item.key);
            return QString();
        }
        if(ctx!="QPlatformTheme" && ctx!="QDialogButtonBox" && ctx!="QMessageBox" &&
           ctx!="QFileDialog" && ctx!="QInputDialog" && ctx!="QFileSystemModel" &&
           ctx!="QDirModel" && ctx!="QLineEdit" && ctx!="QTextControl" &&
           ctx!="QWidgetTextControl" && ctx!="QAbstractSpinBox") return QString();
        const QString source=QString::fromUtf8(sourceText);
        QString plain=source;
        plain.remove(QLatin1Char('&'));
        static const struct { const char *text; int key; } buttons[]={
            {"Yes",2982002},{"No",2982003},{"Cancel",2982024},
            {"Open",2982025},{"Save",2982026},{"Close",2982027},
            {"Apply",2982028},{"Retry",2982029},{"Ignore",2982030},
            {"Abort",2982031},{"Help",2982032},{"OK",2982033},
            {"File name:",299810100},
            {"Files of type:",299810101},
            {"Look in:",299810102},
            {"Save in:",299810103},
            {"File",299810104},
            {"Folder",299810105},
            {"Name",299810106},
            {"Size",299810107},
            {"Type",299810108},
            {"Date Modified",299810109},
            {"All Files (*)",299810110},
            {"All Files (*.*)",299810111},
            {"New Folder",299810112},
            {"Computer",299810113},
            {"This PC",299810114},
            {"My Computer",299810115},
            {"Parent Directory",299810116},
            {"List View",299810117},
            {"Detail View",299810118},
            {"Back",299810119},
            {"Forward",299810120},
            {"Show hidden files",299810121},
            {"Select All",299810122},
            {"Rename",299810123},
            {"Delete",299810124},
            {"Refresh",299810125},
            {"Yes to All",299810126},
            {"No to All",299810127},
            {"Save All",299810128},
            {"Discard",299810129},
            {"Reset",299810130},
            {"Restore Defaults",299810131},
            {"Don't Save",299810132},
            {"Select",299810133},
            {"Choose",299810134},
            {"Undo",299810135},
            {"Redo",299810136},
            {"Cut",299810137},
            {"Copy",299810138},
            {"Paste",299810139},
            {"Are you sure you want to delete '%1'?",299810140},
            {"File not found.\nPlease verify the correct file name was given.",299810141},
            {"The file already exists.\nDo you want to replace it?",299810142},
            {"%1 already exists.\nDo you want to replace it?",299810143},
            {"Open File",299810144},
            {"Save As",299810145},
            {"Find Directory",299810146},
            {"New folder",299810147}
        };
        for(const auto &button:buttons)
            if(plain==QString::fromLatin1(button.text)) {
                QString translated=I18n::text(button.key);
                if(source.startsWith(QLatin1Char('&'))&&!translated.startsWith(QLatin1Char('[')))
                    translated.prepend(QLatin1Char('&'));
                return translated;
            }
        return QString();
    }
};
}

void I18n::install(QApplication *app)
{
    if (!app) return;
    static SessionQtTranslator translator;
    app->installTranslator(&translator);
    app->installEventFilter(instance());
}

void I18n::apply(QWidget *root)
{
    if (!root) return;
    I18n *self = instance();
    if (self->m_applying) return;
    self->m_applying = true;
    self->applyObject(root);
    const QList<QObject*> objects = root->findChildren<QObject*>();
    for (QObject *object : objects) self->applyObject(object);
    self->m_applying = false;
}

void I18n::applyObject(QObject *object)
{
    if (!object) return;
    if (QWidget *w = qobject_cast<QWidget*>(object)) {
        if (!w->windowTitle().isEmpty()) w->setWindowTitle(lookup(w->windowTitle()));
        if (!w->toolTip().isEmpty()) w->setToolTip(lookup(w->toolTip()));
        if (!w->statusTip().isEmpty()) w->setStatusTip(lookup(w->statusTip()));
        if (!w->whatsThis().isEmpty()) w->setWhatsThis(lookup(w->whatsThis()));
    }
    if (QLabel *w = qobject_cast<QLabel*>(object)) w->setText(lookup(w->text()));
    if (QAbstractButton *w = qobject_cast<QAbstractButton*>(object)) w->setText(lookup(w->text()));
    if (QGroupBox *w = qobject_cast<QGroupBox*>(object)) w->setTitle(lookup(w->title()));
    if (QLineEdit *w = qobject_cast<QLineEdit*>(object)) {
        if (w->text().startsWith(QLatin1Char('@'))) w->setText(lookup(w->text()));
        w->setPlaceholderText(lookup(w->placeholderText()));
    }
    if (QTextEdit *w = qobject_cast<QTextEdit*>(object)) w->setPlaceholderText(lookup(w->placeholderText()));
    if (QPlainTextEdit *w = qobject_cast<QPlainTextEdit*>(object)) w->setPlaceholderText(lookup(w->placeholderText()));
    if (QAction *a = qobject_cast<QAction*>(object)) {
        a->setText(lookup(a->text())); a->setToolTip(lookup(a->toolTip())); a->setStatusTip(lookup(a->statusTip()));
    }
    if (QComboBox *box = qobject_cast<QComboBox*>(object))
        for (int i = 0; i < box->count(); ++i) box->setItemText(i, lookup(box->itemText(i)));
    if (QTabWidget *tabs = qobject_cast<QTabWidget*>(object))
        for (int i = 0; i < tabs->count(); ++i) { tabs->setTabText(i, lookup(tabs->tabText(i))); tabs->setTabToolTip(i, lookup(tabs->tabToolTip(i))); }
    if (QTableWidget *table = qobject_cast<QTableWidget*>(object)) {
        for (int c = 0; c < table->columnCount(); ++c) if (QTableWidgetItem *item = table->horizontalHeaderItem(c)) item->setText(lookup(item->text()));
        for (int r = 0; r < table->rowCount(); ++r) if (QTableWidgetItem *item = table->verticalHeaderItem(r)) item->setText(lookup(item->text()));
    }
}

bool I18n::eventFilter(QObject *watched, QEvent *event)
{
    if (!m_applying && watched && (event->type() == QEvent::Show || event->type() == QEvent::Polish))
        if (QWidget *w = qobject_cast<QWidget*>(watched)) apply(w);
    return QObject::eventFilter(watched, event);
}
