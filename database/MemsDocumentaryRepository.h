#ifndef MEMSDOCUMENTARYREPOSITORY_H
#define MEMSDOCUMENTARYREPOSITORY_H

#include <QSqlDatabase>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

// The sole read-only interface to the versioned Rover documentary SQLite.
// This interface never issues ECU commands or treats OCR discovery as approved
// technical instructions. Both the database browser and IA MEMS use search().
class MemsDocumentaryRepository
{
public:
    explicit MemsDocumentaryRepository(const QString &databaseFile = QString());
    ~MemsDocumentaryRepository();
    MemsDocumentaryRepository(const MemsDocumentaryRepository &) = delete;
    MemsDocumentaryRepository &operator=(const MemsDocumentaryRepository &) = delete;

    static QString databasePath();
    static QString originalPdfPath();
    static bool isPackInstalled();

    bool open();
    bool isOpen() const;
    QString lastError() const;
    // Positive maximum is the caller's requested limit; -1 selects all matches.
    QVariantList search(const QString &question, int maximum = 12,
                        bool allowOcrDiscovery = true,
                        const QString &language = QString()) const;
    // Shared source-grounded topic selection for IA MEMS. Distinguishes
    // manufacturer headings from incidental mentions in documentary text.
    static QStringList subjectTerms(const QString &question);
    static QVariantList relevantChoices(const QString &question,
                                        const QVariantList &hits);
    // Identical headings are grouped without discarding any original row.
    // A chosen group opens its preserved source rows as a second menu.
    static QVariantList groupedChoices(const QVariantList &hits);
    // Resolve a displayed one-based menu number against the exact rows
    // shown, without searching or guessing a documentary reference.
    static QVariantMap choiceForNumber(const QVariantList &choices,
                                       const QString &response);
    static QString answerFromHits(const QVariantList &hits);
    // Reconstitue toutes les étapes et exigences liées à l'opération exacte,
    // dans l'ordre constructeur. Renvoie toutes les pages illustrées utiles.
    QString procedureAnswer(const QVariantMap &hit,
                            QStringList *imagePaths = nullptr) const;
    // Page constructeur exacte issue du pack installe (jamais un chemin libre fourni par l'IA).
    static QString imagePathForHit(const QVariantMap &hit);
    static QString numberedMenu(const QString &question, const QVariantList &choices,
                                bool french);

private:
    QVariantList searchLocal(const QString &question, int maximum,
                             bool allowOcrDiscovery, const QString &language) const;
    void openExtraReaders();
    QString m_explicitPath;
    QList<MemsDocumentaryRepository *> m_additionalReaders;
    QSqlDatabase m_database;
    QString m_connectionName;
    QString m_error;
    // French is published atomically: every original unit translated and
    // translation-reviewed. Until then, no mixed-language pages are returned.
    bool m_frenchComplete = false;
    // Base documentaire native multimanuel par langue, jamais traduite à la volée.
    bool m_nativeDocumentary = false;
};

#endif
