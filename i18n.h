#ifndef I18N_H
#define I18N_H

#include <QObject>
#include <QDir>
#include <QHash>
#include <QString>

class QApplication;
class QWidget;

class I18n : public QObject
{
    Q_OBJECT
public:
    static bool load(const QString &languageCode);
    static bool verifyEmbeddedCatalogues();
    static QString text(const char *source);
    static QString text(const QString &source);
    static QString text(int key);
    static QString mems2JAdditionalLabel(const QString &key,const QString &fallback);
    static QString mems2JFieldLabel(const QString &key,int numeric=0,const char *description=nullptr);
    static QString mems2JAdditionalText(const QString &source);
    static QString language();
    static QString disconnectedStatus();
    static void install(QApplication *app);
    static void apply(QWidget *root);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit I18n(QObject *parent = nullptr);
    static I18n *instance();
    bool loadDictionary(const QString &fileName);
    QString lookup(const QString &source) const;
    QString lookupKey(int key) const;
    void applyObject(QObject *object);

    QString m_language;
    QHash<QString, QString> m_dictionary;
    QHash<int, QString> m_keyDictionary;
    QHash<QString, QString> m_mems2JAdditionalLabels;
    QHash<QString, QString> m_mems2JAdditionalTexts;
    bool m_applying = false;
};

#endif
