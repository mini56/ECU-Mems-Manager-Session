#pragma once
#include "i18n.h"
#include <QStringList>
#include <QVariantMap>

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

// Report the exact before/after DTC comparison in the existing clear dialog.
// Counts are counts of decoded indications, not a count of broken parts.
inline QString clearComparisonTitle(){
    const QString lang=I18n::language();
    const int l=lang=="en"?1:lang=="de"?2:lang=="es"?3:lang=="it"?4:lang=="pt"?5:lang=="nl"?6:lang=="ja"?7:0;
    static const char *titles[]={"Bilan de l’effacement MEMS 2J","MEMS 2J clear result","MEMS 2J Löschergebnis","Resultado del borrado MEMS 2J","Esito cancellazione MEMS 2J","Resultado da limpeza MEMS 2J","Resultaat wissen MEMS 2J","MEMS 2J 消去結果"};
    return QString::fromUtf8(titles[l]);
}
struct ClearComparisonText {QString summary,details;};
inline ClearComparisonText clearComparisonText(const QVariantMap &report){
    const QString lang=I18n::language();
    const int l=lang=="en"?1:lang=="de"?2:lang=="es"?3:lang=="it"?4:lang=="pt"?5:lang=="nl"?6:lang=="ja"?7:0;
    static const char *messages[][8]={
        {"Effacement MEMS 2J acquitté. Bilan du dernier relevé avant et de la relecture après :","MEMS 2J clear acknowledged. Last reading before and readback after:","MEMS 2J Löschung bestätigt. Letzte vorherige und nachfolgende Abfrage:","Borrado MEMS 2J aceptado. Última lectura anterior y lectura posterior:","Cancellazione MEMS 2J accettata. Ultima lettura prima e rilettura dopo:","Limpeza MEMS 2J aceite. Última leitura anterior e leitura posterior:","Wissen MEMS 2J bevestigd. Overzicht van de laatste uitlezing vóór en de heruitlezing na het wissen:","MEMS 2Jの消去要求は受理されました。消去前の最終読み出しと消去後の再読み出しの比較："},
        {"Relevé avant indisponible ou incomplet : comparaison limitée.","Previous reading missing or incomplete: comparison is limited.","Vorherige Abfrage fehlt oder ist unvollständig: Vergleich eingeschränkt.","Lectura anterior ausente o incompleta: comparación limitada.","Lettura precedente assente o incompleta: confronto limitato.","Leitura anterior ausente ou incompleta: comparação limitada.","Vorige uitlezing niet beschikbaar of onvolledig: beperkte vergelijking.","消去前の読み出しがないか不完全です。比較には制限があります。"},
        {"Relecture après indisponible ou incomplète : effacement complet non vérifiable.","Readback missing or incomplete: full clearing cannot be verified.","Nachfolgende Abfrage fehlt oder ist unvollständig: vollständige Löschung nicht prüfbar.","Lectura posterior ausente o incompleta: no se puede verificar el borrado completo.","Rilettura assente o incompleta: cancellazione completa non verificabile.","Leitura posterior ausente ou incompleta: limpeza completa não verificável.","Heruitlezing niet beschikbaar of onvolledig: volledig wissen niet verifieerbaar.","再読み出しがないか不完全です。完全な消去は確認できません。"},
        {"Historiques disparus","Stored indications no longer reported","Nicht mehr gemeldete gespeicherte Einträge","Registros históricos desaparecidos","Segnalazioni memorizzate non più presenti","Registos históricos desaparecidos","Opgeslagen meldingen die niet meer worden gemeld","消去後に報告されなくなった履歴"},
        {"Historiques encore signalés","Stored indications still reported","Weiterhin gemeldete gespeicherte Einträge","Registros históricos aún indicados","Segnalazioni ancora memorizzate","Registos históricos ainda indicados","Opgeslagen meldingen die nog worden gemeld","引き続き報告される履歴"},
        {"Historiques nouvellement observés","Newly observed stored indications","Neu beobachtete gespeicherte Einträge","Registros históricos nuevos observados","Segnalazioni memorizzate appena osservate","Registos históricos recém-observados","Nieuw waargenomen opgeslagen meldingen","新たに確認された履歴"},
        {"Défauts présents après","Present faults after clearing","Aktuelle Fehler nach Löschung","Fallos presentes después","Guasti presenti dopo","Falhas presentes após","Aanwezige storingen na wissen","消去後の現在故障"},
        {"Contrôles détectés après","Detected indications after clearing","Erkannte Einträge nach Löschung","Indicaciones detectadas después","Segnalazioni rilevate dopo","Indicações detetadas após","Gedetecteerde meldingen na wissen","消去後に検出された項目"},
        {"Historiques non vérifiables","Stored indications not verifiable","Nicht prüfbare gespeicherte Einträge","Registros históricos no verificables","Segnalazioni memorizzate non verificabili","Registos históricos não verificáveis","Niet-verifieerbare opgeslagen meldingen","確認できない履歴"},
        {"Des bits restent non interprétés.","Some bits remain uninterpreted.","Einige Bits sind nicht interpretiert.","Quedan bits sin interpretar.","Alcuni bit non sono interpretati.","Há bits por interpretar.","Sommige bits zijn nog niet geïnterpreteerd.","未解釈のビットが残っています。"},
        {"Un défaut disparu ne prouve pas une réparation durable. Vérifiez le composant puis relisez les défauts après fonctionnement.","A missing fault does not prove a lasting repair. Check the component and read faults again after operation.","Ein verschwundener Fehler beweist keine dauerhafte Reparatur. Bauteil prüfen und Fehler nach Betrieb erneut auslesen.","Un fallo desaparecido no demuestra una reparación duradera. Compruebe el componente y vuelva a leer los fallos tras el funcionamiento.","Un guasto scomparso non prova una riparazione duratura. Controllare il componente e rileggere i guasti dopo il funzionamento.","Uma falha desaparecida não prova uma reparação duradoura. Verifique o componente e releia as falhas após funcionamento.","Een verdwenen storing bewijst geen blijvende reparatie. Controleer het onderdeel en lees de storingen na gebruik opnieuw uit.","故障表示が消えても修理が完了したとは限りません。部品を点検し、作動後に故障を再読み出ししてください。"},
        {"Détail des indications :","Indication details:","Einzelheiten der Einträge:","Detalle de las indicaciones:","Dettaglio delle segnalazioni:","Detalhes das indicações:","Details van de meldingen:","検出項目の詳細："},
        {"Aucun historique disparu lors de la relecture. Des défauts mémorisés restent signalés.","No stored indication disappeared on readback. Stored faults are still reported.","Bei der Nachabfrage ist kein gespeicherter Eintrag verschwunden. Gespeicherte Fehler werden weiterhin gemeldet.","No desapareció ningún registro en la relectura. Siguen indicándose fallos memorizados.","Nessuna segnalazione memorizzata è scomparsa alla rilettura. Sono ancora presenti guasti memorizzati.","Nenhum registo desapareceu na releitura. Continuam a ser indicadas falhas memorizadas.","Bij de heruitlezing is geen opgeslagen melding verdwenen. Er worden nog opgeslagen storingen gemeld.","再読み出しで消えた履歴はありません。記憶された故障が引き続き報告されています。"}
    };
    const auto t=[&](int i){return QString::fromUtf8(messages[i][l]);};
    QStringList summary{t(0)},details{t(11)};
    if(report.value(QStringLiteral("before_available")).toBool()&&report.value(QStringLiteral("after_available")).toBool()&&
       report.value(QStringLiteral("before_complete")).toBool()&&report.value(QStringLiteral("after_complete")).toBool()&&
       report.value(QStringLiteral("cleared")).toStringList().isEmpty()&&!report.value(QStringLiteral("remaining")).toStringList().isEmpty())
        summary<<t(12);
    if(!report.value(QStringLiteral("before_complete")).toBool())summary<<t(1);
    if(!report.value(QStringLiteral("after_complete")).toBool())summary<<t(2);
    const char *keys[]={"cleared","remaining","newly_observed","present","detected","unavailable"};
    for(int i=0;i<6;++i){
        const auto entries=report.value(QString::fromLatin1(keys[i])).toStringList();
        const bool verifiable= i==0||i==2?
            report.value(QStringLiteral("before_available")).toBool()&&report.value(QStringLiteral("after_available")).toBool():
            i==5?report.value(QStringLiteral("before_available")).toBool():report.value(QStringLiteral("after_available")).toBool();
        if(!entries.isEmpty()||verifiable){
            summary<<t(3+i)+QStringLiteral(" : ")+QString::number(entries.size());
            if(!entries.isEmpty())details<<QString()<<t(3+i)<<labels(entries);
        }
    }
    if(report.value(QStringLiteral("unknown")).toBool())summary<<t(9);
    summary<<t(10);
    return {summary.join(QLatin1Char('\n')),details.size()>1?details.join(QLatin1Char('\n')):QString()};
}
}
