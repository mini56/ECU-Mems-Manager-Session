#ifndef MEMSGLOBALSEARCHINDEX_H
#define MEMSGLOBALSEARCHINDEX_H

#include <QString>
#include <QVariantList>

class MemsGlobalSearchIndex
{
public:
    static bool ensureBuilt(QString *errorMessage=nullptr);
    static QString indexPath();
    static int documentCount();
    // -1 requests all matching documents; positive limits are not clamped.
    static QVariantList search(const QString &text,
                               const QString &category=QString(),
                               int limit=100);
};

#endif
