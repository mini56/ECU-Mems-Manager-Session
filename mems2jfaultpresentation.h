#pragma once
#include "i18n.h"
#include <QStringList>

// Presentation only. The canonical decoder labels, packet bytes and
// offset/mask identities remain independent of the selected language.
namespace Mems2JFaultPresentation {
inline QString translatedPart(const QString &source){
    static const struct {const char *source;int key;} parts[]={
        {"Température extérieure",297419701},
        {"Alimentation",297419702},
        {"Température huile",297419703},
        {"Température liquide",297419704},
        {"Pression atmosphérique",297419705},
        {"Température carburant",297419706},
        {"Purge",297419707},
        {"VIS 1",297419708},
        {"Système",297419709},
        {"Batterie",297419710},
        {"Lambda banc 1",297419711},
        {"Cliquetis",297419712},
        {"Lambda banc 2",297419713},
        {"Potentiomètre EGR",297419714},
        {"Papillon",297419715},
        {"Air admission",297419716},
        {"MAP",297419717},
        {"VIS/VVT",297419718},
        {"Étage de commande",297419719},
        {"Étage de commande groupe A",297419720},
        {"Étage de commande groupe B",297419721},
        {"Étage de commande groupe C",297419722},
        {"Synchronisation moteur",297419723},
        {"Vitesse route",297419724},
        {"Communication boîte auto",297419725},
        {"Correction carburant banc 1",297419726},
        {"Correction carburant banc 2",297419727},
        {"Correction carburant",297419728},
        {"tension basse",297419729},
        {"tension haute",297419730},
        {"présent",297419731},
        {"incohérence détectée",297419732},
        {"déclenchement détecté (bit 1)",297419733},
        {"déclenchement détecté",297419734},
        {"historique (incohérence)",297419735},
        {"historique (bit 1)",297419736},
        {"historique (bit 2)",297419737},
        {"historique (bit 3)",297419738},
        {"historique (bit 4)",297419739},
        {"présent (second groupe)",297419740},
        {"historique",297419741}
    };
    for(const auto &part:parts)
        if(source==QString::fromUtf8(part.source))return I18n::text(part.key);
    return source;
}
inline QString label(const QString &source){
    const QString separator=QStringLiteral(" : ");
    const int split=source.indexOf(separator);
    if(split<0)return source;
    return translatedPart(source.left(split))+separator+translatedPart(source.mid(split+separator.size()));
}
inline QStringList labels(const QStringList &source){
    QStringList result;
    for(const auto &value:source)result<<label(value);
    return result;
}
}
