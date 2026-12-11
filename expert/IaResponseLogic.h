#ifndef IA_RESPONSE_LOGIC_H
#define IA_RESPONSE_LOGIC_H

#include "i18n.h"
#include "IaMemsConversationRouting.h"

#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QtGlobal>

#include <cmath>
#include <limits>

namespace IaResponseLogic {

enum class Intent {
    None,
    Battery,
    Rpm,
    Coolant,
    Map,
    Lambda,
    Advance,
    Dwell,
    Idle,
    Throttle,
    EngineState,
    Diagnostic,
    Captures
};

// The structured diagnostic answer must keep the actual received fields
// associated with its requested measurement, including ordinary raw evidence.
// This is a selection of existing keys, not a decoder or a conversion.
inline bool structuredFieldSelected(Intent intent,const QString &key,bool history=false)
{
    if(history||intent==Intent::None||intent==Intent::EngineState)return true;
    switch(intent){
    case Intent::Battery:return key==QStringLiteral("battery_v");
    case Intent::Rpm:return key==QStringLiteral("rpm");
    case Intent::Coolant:return key==QStringLiteral("coolant_c")||key==QStringLiteral("coolant_raw");
    case Intent::Map:return key==QStringLiteral("map_kpa");
    case Intent::Lambda:return key.startsWith(QStringLiteral("lambda_"))||
        key==QStringLiteral("closed_loop")||key==QStringLiteral("loop_status_raw");
    case Intent::Throttle:return key.startsWith(QStringLiteral("throttle_"))||key.startsWith(QStringLiteral("tps_ref"))||
        key==QStringLiteral("learn_count")||key==QStringLiteral("learn_count_raw")||key==QStringLiteral("idle_switch_raw");
    case Intent::Dwell:return key.startsWith(QStringLiteral("coil"));
    case Intent::Advance:return key==QStringLiteral("ignition_advance_deg")||key==QStringLiteral("ignition_adjustment_deg");
    case Intent::Idle:return key.startsWith(QStringLiteral("idle_"))||key==QStringLiteral("rpm_error")||
        key==QStringLiteral("hot_idle_raw")||key==QStringLiteral("learn_voltage_v")||key==QStringLiteral("learn_voltage_v_raw");
    default:return false;
    }
}

inline QString normalize(QString text)
{
    const QString decomposed = text.toLower().simplified().normalized(QString::NormalizationForm_D);
    QString result;
    result.reserve(decomposed.size());
    for (const QChar ch : decomposed) {
        const QChar::Category category = ch.category();
        if (category == QChar::Mark_NonSpacing
            || category == QChar::Mark_SpacingCombining
            || category == QChar::Mark_Enclosing)
            continue;
        result.append(ch);
    }
    return result;
}

inline bool hasAny(const QString &text, std::initializer_list<const char*> words)
{
    for (const char *word : words) {
        if (text.contains(QString::fromUtf8(word)))
            return true;
    }
    return false;
}

inline QString languageCode()
{
    QString code = I18n::language().trimmed().toLower();
    if (code != QStringLiteral("fr") && code != QStringLiteral("en")
        && code != QStringLiteral("es") && code != QStringLiteral("it")
        && code != QStringLiteral("pt") && code != QStringLiteral("de")
        && code != QStringLiteral("nl") && code != QStringLiteral("ja"))
        code = QStringLiteral("fr");
    return code;
}

inline QString text8(const char *fr, const char *en, const char *es,
                     const char *it, const char *pt, const char *de, const char *nl, const char *ja)
{
    const QString lang = languageCode();
    if (lang == QStringLiteral("en")) return QString::fromUtf8(en);
    if (lang == QStringLiteral("es")) return QString::fromUtf8(es);
    if (lang == QStringLiteral("it")) return QString::fromUtf8(it);
    if (lang == QStringLiteral("pt")) return QString::fromUtf8(pt);
    if (lang == QStringLiteral("de")) return QString::fromUtf8(de);
    if (lang == QStringLiteral("nl")) return QString::fromUtf8(nl);
    if (lang == QStringLiteral("ja")) return QString::fromUtf8(ja);
    return QString::fromUtf8(fr);
}

inline qint64 &lastMeasurementTimestampStorage()
{
    static qint64 timestampMs = 0;
    return timestampMs;
}

inline void noteMeasurementTimestamp(qint64 timestampMs)
{
    if (timestampMs > 0)
        lastMeasurementTimestampStorage() = timestampMs;
}

inline QString lastMeasurementTimestampText()
{
    const qint64 timestampMs = lastMeasurementTimestampStorage();
    if (timestampMs <= 0)
        return QString();
    return QDateTime::fromMSecsSinceEpoch(timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
}

inline bool isMetricDefinitionQuestion(const QString &text)
{
    const bool definition = hasAny(text, {
        "c'est quoi", "c est quoi", "qu'est-ce", "qu est ce", "que signifie", "signifie quoi",
        "a quoi sert", "quel est le role", "quel role",
        "what is", "meaning of", "what does", "what is the purpose",
        "que es", "que significa", "para que sirve",
        "cos'e", "cos e", "cosa significa", "a cosa serve",
        "o que e", "o que significa", "para que serve",
        "was ist", "was bedeutet", "wozu dient"
    });
    if (!definition)
        return false;

    const bool asksMeasurement = hasAny(text, {
        "valeur", "mesure", "combien", "actuel", "actuelle", "en direct", "valeur normale",
        "current value", "measurement", "reading", "live value", "normal value",
        "valor", "medicion", "medicao", "misura", "wert", "messwert"
    });
    if (asksMeasurement)
        return false;

    return hasAny(text, {
        "batterie", "tension batterie", "battery", "bateria", "batteria", "batteriespannung",
        "regime", "rpm", "tr/min", "engine speed", "revoluciones", "revolucoes", "giri motore", "motordrehzahl",
        "temperature liquide", "temperature moteur", "liquide refroidissement", "ldr", "coolant", "refrigerante", "kuehlmittel",
        "map", "pression collecteur", "pression admission", "manifold pressure", "saugrohrdruck",
        "lambda", "sonde o2", "sonde oxygene", "oxygen sensor", "o2 sensor", "lambdasonde",
        "avance", "allumage", "ignition advance", "timing advance", "zuendwinkel",
        "dwell", "temps bobine", "charge bobine", "coil time", "coil charge", "spulenladezeit",
        "ralenti", "idle", "marcha lenta", "minimo", "leerlauf",
        "papillon", "tps", "throttle", "mariposa", "borboleta", "farfalla", "drosselklappe"
    });
}

inline Intent classify(const QString &question)
{
    const QString text = normalize(question);

    // A technical-document request has priority over a live-value intent.
    // Example: "broche MAP" is documentation, not a request for the MAP reading.
    if (IaMemsConversationRouting::isDocumentationQuestion(question))
        return Intent::None;

    if (isMetricDefinitionQuestion(text))
        return Intent::None;

    if (hasAny(text, {"capture", "captures", "screenshot", "screenshots", "captura", "capturas",
                      "schermata", "schermate", "captura de tela", "capturas de tela", "bildschirmfoto", "screenshots"}))
        return Intent::Captures;

    if (hasAny(text, {"etat moteur", "etat du moteur", "comment est le moteur", "moteur tourne",
                      "engine state", "engine status", "how is the engine", "motor state",
                      "estado motor", "estado del motor", "estado do motor", "stato motore", "stato del motore",
                      "motorzustand", "zustand des motors"}))
        return Intent::EngineState;

    if (hasAny(text, {"diagnostic", "diagnostique", "anormal", "anomalie", "panne", "probleme moteur", "probleme ecu",
                      "diagnosis", "diagnose", "fault", "engine problem", "ecu problem",
                      "diagnostico", "averia", "problema motor", "problema ecu",
                      "diagnosi", "guasto", "problema motore",
                      "diagnose", "fehler", "motorproblem", "steuergeraet problem"}))
        return Intent::Diagnostic;

    if (hasAny(text, {"batterie", "tension batterie", "voltage batterie", "battery", "battery voltage",
                      "bateria", "tension bateria", "tensao bateria", "voltagem bateria",
                      "batteria", "tensione batteria", "batteriespannung"}))
        return Intent::Battery;
    if (hasAny(text, {"regime", "rpm", "tr/min", "engine speed", "revoluciones", "revolucoes", "giri motore", "motordrehzahl"}))
        return Intent::Rpm;
    if (hasAny(text, {"temperature liquide", "temperature moteur", "liquide refroidissement", "ldr", "coolant", "coolant temperature",
                      "temperatura refrigerante", "temperatura liquido", "temperatura do refrigerante", "temperatura acqua", "kuehlmittel", "kuehlmitteltemperatur"}))
        return Intent::Coolant;
    if (hasAny(text, {"map", "pression collecteur", "pression admission", "manifold pressure", "presion colector", "pressao coletor", "pressione collettore", "saugrohrdruck"}))
        return Intent::Map;
    if (hasAny(text, {"lambda", "sonde o2", "sonde oxygene", "oxygen sensor", "o2 sensor", "sonda oxigeno", "sonda lambda", "lambdasonde"}))
        return Intent::Lambda;
    if (hasAny(text, {"avance", "allumage", "ignition advance", "timing advance", "avance encendido", "avanco ignicao", "anticipo accensione", "zuendwinkel"}))
        return Intent::Advance;
    if (hasAny(text, {"dwell", "temps bobine", "charge bobine", "coil time", "coil charge", "tiempo bobina", "tempo bobina", "tempo carica bobina", "spulenladezeit"}))
        return Intent::Dwell;
    if (hasAny(text, {"ralenti", "idle", "ralenti moteur", "ralenti chaud", "ralenti en caliente", "marcha lenta", "minimo", "leerlauf"}))
        return Intent::Idle;
    if (hasAny(text, {"papillon", "tps", "throttle", "mariposa", "borboleta", "farfalla", "drosselklappe"}))
        return Intent::Throttle;

    return Intent::None;
}

// A named structured field must remain accessible even when it is not
// represented by one of the historical general-purpose intents.
inline bool structuredFieldMentioned(const QString &question,const QString &key,const QString &label)
{
    const QString q=normalize(question);
    if(IaMemsConversationRouting::isDocumentationQuestion(question)||isMetricDefinitionQuestion(q))return false;
    const auto containsTerm=[&](const QString &term){
        const QString t=normalize(term);
        return !t.isEmpty()&&q.contains(QRegularExpression(
            QStringLiteral("\\b")+QRegularExpression::escape(t)+QStringLiteral("\\b")));
    };
    return containsTerm(key)||containsTerm(label);
}
inline QString structuredPacketId(const QString &question)
{
    // Only an explicit positive measurement response identifier, not a
    // request to send a new command. This is a read of retained evidence.
    const auto match=QRegularExpression(QStringLiteral("\\b61\\s*[/:-]\\s*([0-9a-f]{2})\\b"))
        .match(normalize(question));
    return match.hasMatch()?match.captured(1).toUpper():QString();
}

inline QString number(double value, int decimals)
{
    if (!std::isfinite(value))
        return QStringLiteral("—");
    return QString::number(value, 'f', decimals);
}

// Absence must not become the default QHash value of zero. Reuse the
// existing non-finite numeric formatter without inventing a measurement.
inline double receivedNumber(const QHash<QString,double> &values,const QString &key)
{
    return values.value(key,std::numeric_limits<double>::quiet_NaN());
}
inline bool hasNumber(const QHash<QString,double> &values,const QString &key)
{
    return std::isfinite(receivedNumber(values,key));
}

inline QString availabilityPrefix(bool connected, const QString &timestampText = QString())
{
    if (connected)
        return text8("Mesure ECU actuelle", "Current ECU measurement", "Medición ECU actual",
                     "Misura ECU attuale", "Medição ECU atual", "Aktueller ECU-Messwert","Actuele ECU-meting","現在のECU測定値");

    QString stamp = timestampText.trimmed();
    if (stamp.isEmpty())
        stamp = lastMeasurementTimestampText();
    if (!stamp.isEmpty()) {
        return text8("Dernière mesure ECU disponible le %1", "Last ECU measurement available on %1",
                     "Última medición ECU disponible el %1", "Ultima misura ECU disponibile il %1",
                     "Última medição ECU disponível em %1", "Letzter verfügbarer ECU-Messwert vom %1","Laatste beschikbare ECU-meting op %1","%1 時点の最新ECU測定値").arg(stamp);
    }
    return text8("Dernière mesure ECU disponible", "Last ECU measurement available", "Última medición ECU disponible",
                 "Ultima misura ECU disponibile", "Última medição ECU disponível", "Letzter verfügbarer ECU-Messwert","Laatste beschikbare ECU-meting","最新の利用可能なECU測定値");
}

inline QString metricAnswer(Intent intent,
                            const QHash<QString, double> &values,
                            bool connected,
                            const QString &timestampText = QString())
{
    if (values.isEmpty())
        return text8("Je n'ai encore aucune mesure ECU disponible.", "I do not have any ECU measurement available yet.",
                     "Todavía no tengo ninguna medición ECU disponible.", "Non ho ancora alcuna misura ECU disponibile.",
                     "Ainda não tenho nenhuma medição ECU disponível.", "Es ist noch kein ECU-Messwert verfügbar.","Er is nog geen ECU-meting beschikbaar.","まだECU測定値がありません。");

    const QString prefix = availabilityPrefix(connected, timestampText);
    switch (intent) {
    case Intent::Battery:
        return text8("%1 : tension batterie %2 V.", "%1: battery voltage %2 V.", "%1: tensión de batería %2 V.",
                     "%1: tensione batteria %2 V.", "%1: tensão da bateria %2 V.", "%1: Batteriespannung %2 V.","%1: accuspanning %2 V.","%1：バッテリー電圧 %2 V。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("battery_v")), 1));
    case Intent::Rpm:
        return text8("%1 : régime moteur %2 tr/min.", "%1: engine speed %2 rpm.", "%1: régimen motor %2 rpm.",
                     "%1: regime motore %2 giri/min.", "%1: rotação do motor %2 rpm.", "%1: Motordrehzahl %2 U/min.","%1: motortoerental %2 omw/min.","%1：エンジン回転数 %2 rpm。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("rpm")), 0));
    case Intent::Coolant:
        return text8("%1 : température liquide de refroidissement %2 °C.", "%1: coolant temperature %2 °C.",
                     "%1: temperatura del refrigerante %2 °C.", "%1: temperatura liquido di raffreddamento %2 °C.",
                     "%1: temperatura do líquido de arrefecimento %2 °C.", "%1: Kühlmitteltemperatur %2 °C.","%1: koelvloeistoftemperatuur %2 °C.","%1：冷却水温 %2 °C。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("coolant_c")), 0));
    case Intent::Map:
        return text8("%1 : pression collecteur MAP %2 kPa.", "%1: MAP manifold pressure %2 kPa.",
                     "%1: presión MAP del colector %2 kPa.", "%1: pressione collettore MAP %2 kPa.",
                     "%1: pressão MAP do coletor %2 kPa.", "%1: MAP-Saugrohrdruck %2 kPa.","%1: inlaatspruitstukdruk MAP %2 kPa.","%1：吸気マニホールド圧MAP %2 kPa。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("map_kpa")), 0));
    case Intent::Lambda:
        return text8("%1 : tension sonde lambda %2 mV.", "%1: lambda sensor voltage %2 mV.",
                     "%1: tensión de la sonda lambda %2 mV.", "%1: tensione sonda lambda %2 mV.",
                     "%1: tensão da sonda lambda %2 mV.", "%1: Lambdasondenspannung %2 mV.","%1: lambdasondespanning %2 mV.","%1：ラムダセンサー電圧 %2 mV。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("lambda_mv")), 0));
    case Intent::Advance:
        return text8("%1 : avance à l'allumage %2°.", "%1: ignition advance %2°.", "%1: avance de encendido %2°.",
                     "%1: anticipo accensione %2°.", "%1: avanço de ignição %2°.", "%1: Zündwinkel %2°.","%1: ontstekingsvervroeging %2°.","%1：点火進角 %2°。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("ignition_advance_deg")), 1));
    case Intent::Dwell:
        return text8("%1 : temps de charge bobine (dwell) %2 ms.", "%1: coil dwell time %2 ms.",
                     "%1: tiempo de carga de bobina (dwell) %2 ms.", "%1: tempo di carica bobina (dwell) %2 ms.",
                     "%1: tempo de carga da bobina (dwell) %2 ms.", "%1: Spulenladezeit (Dwell) %2 ms.","%1: bobinelaadtijd (dwell) %2 ms.","%1：コイル通電時間（ドエル）%2 ms。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("coil_time_ms")), 3));
    case Intent::Idle:
        return text8("%1 : position IAC %2 ; erreur de ralenti %3 ; erreur de ralenti chaud corrigée %4 ECU.",
                     "%1: IAC position %2; idle error %3; corrected hot-idle error %4 ECU.",
                     "%1: posición IAC %2; error de ralentí %3; error de ralentí caliente corregido %4 ECU.",
                     "%1: posizione IAC %2; errore minimo %3; errore minimo a caldo corretto %4 ECU.",
                     "%1: posição IAC %2; erro de marcha lenta %3; erro de marcha lenta quente corrigido %4 ECU.",
                     "%1: IAC-Position %2; Leerlauffehler %3; korrigierter Warmlauf-Leerlauffehler %4 ECU.","%1: IAC-positie %2; stationairafwijking %3; gecorrigeerde warme-stationairafwijking %4 ECU.","%1：IAC位置 %2、アイドル偏差 %3、暖機後アイドル補正偏差 %4 ECU。")
            .arg(prefix,
                 number(receivedNumber(values,QStringLiteral("iac_position")), 0),
                 number(receivedNumber(values,QStringLiteral("idle_error_raw")), 0),
                 number(receivedNumber(values,QStringLiteral("idle_error_hot_corrected")), 0));
    case Intent::Throttle:
        return text8("%1 : position papillon brute %2 / 255.", "%1: raw throttle position %2 / 255.",
                     "%1: posición bruta de mariposa %2 / 255.", "%1: posizione farfalla grezza %2 / 255.",
                     "%1: posição bruta da borboleta %2 / 255.", "%1: rohe Drosselklappenposition %2 / 255.","%1: ruwe gaskleppositie %2 / 255.","%1：スロットル位置生値 %2 / 255。")
            .arg(prefix, number(receivedNumber(values,QStringLiteral("throttle_pot_raw")), 0));
    default:
        return QString();
    }
}

inline QString engineStateAnswer(const QHash<QString, double> &values,
                                 bool connected,
                                 const QString &timestampText = QString())
{
    if (values.isEmpty())
        return text8("Je n'ai encore aucune mesure ECU disponible pour décrire l'état du moteur.",
                     "I do not have any ECU measurement available yet to describe the engine state.",
                     "Todavía no tengo ninguna medición ECU disponible para describir el estado del motor.",
                     "Non ho ancora misure ECU disponibili per descrivere lo stato del motore.",
                     "Ainda não tenho medições ECU disponíveis para descrever o estado do motor.",
                     "Es sind noch keine ECU-Messwerte verfügbar, um den Motorzustand zu beschreiben.","Er is nog geen ECU-meting beschikbaar om de motortoestand te beschrijven.","エンジン状態を説明するためのECU測定値がまだありません。");

    const double rpm = receivedNumber(values,QStringLiteral("rpm"));
    QStringList lines;
    lines << text8("État moteur d'après %1 :", "Engine state from %1:", "Estado del motor según %1:",
                   "Stato motore da %1:", "Estado do motor com base em %1:", "Motorzustand anhand von %1:","Motortoestand volgens %1:","%1 に基づくエンジン状態：")
                 .arg(availabilityPrefix(connected, timestampText).toLower());
    if(std::isfinite(rpm))lines << (rpm > 0.5
        ? text8("• Moteur en marche à %1 tr/min.", "• Engine running at %1 rpm.", "• Motor en marcha a %1 rpm.",
                "• Motore in funzione a %1 giri/min.", "• Motor em funcionamento a %1 rpm.", "• Motor läuft mit %1 U/min.","• Motor draait met %1 omw/min.","• エンジン運転中：%1 rpm。").arg(number(rpm, 0))
        : text8("• Moteur à l'arrêt selon le régime reçu : 0 tr/min.", "• Engine stopped according to received speed: 0 rpm.",
                "• Motor parado según el régimen recibido: 0 rpm.", "• Motore fermo secondo il regime ricevuto: 0 giri/min.",
                "• Motor parado segundo a rotação recebida: 0 rpm.", "• Motor steht laut empfangener Drehzahl: 0 U/min.","• Motor staat stil volgens ontvangen toerental: 0 omw/min.","• 受信回転数によるとエンジン停止中：0 rpm。"));
    lines << text8("• Batterie : %1 V ; MAP : %2 kPa ; liquide : %3 °C.", "• Battery: %1 V; MAP: %2 kPa; coolant: %3 °C.",
                   "• Batería: %1 V; MAP: %2 kPa; refrigerante: %3 °C.", "• Batteria: %1 V; MAP: %2 kPa; liquido: %3 °C.",
                   "• Bateria: %1 V; MAP: %2 kPa; líquido: %3 °C.", "• Batterie: %1 V; MAP: %2 kPa; Kühlmittel: %3 °C.","• Accu: %1 V; MAP: %2 kPa; koelvloeistof: %3 °C.","• バッテリー：%1 V、MAP：%2 kPa、冷却水：%3 °C。")
                 .arg(number(receivedNumber(values,QStringLiteral("battery_v")), 1),
                      number(receivedNumber(values,QStringLiteral("map_kpa")), 0),
                      number(receivedNumber(values,QStringLiteral("coolant_c")), 0));
    lines << text8("• Avance : %1° ; dwell bobine : %2 ms ; boucle fermée : %3.",
                   "• Ignition advance: %1°; coil dwell: %2 ms; closed loop: %3.",
                   "• Avance: %1°; dwell bobina: %2 ms; bucle cerrado: %3.",
                   "• Anticipo: %1°; dwell bobina: %2 ms; anello chiuso: %3.",
                   "• Avanço: %1°; dwell bobina: %2 ms; malha fechada: %3.",
                   "• Zündwinkel: %1°; Spulen-Dwell: %2 ms; geschlossener Regelkreis: %3.","• Ontstekingsvervroeging: %1°; bobinelaadtijd: %2 ms; gesloten lus: %3.","• 点火進角：%1°、コイル通電時間：%2 ms、閉ループ：%3。")
                 .arg(number(receivedNumber(values,QStringLiteral("ignition_advance_deg")), 1),
                      number(receivedNumber(values,QStringLiteral("coil_time_ms")), 3),
                      !hasNumber(values,QStringLiteral("closed_loop"))
                          ? text8("non confirmé","unconfirmed","no confirmado","non confermato","não confirmado","nicht bestätigt","niet bevestigd","未確認")
                          : values.value(QStringLiteral("closed_loop")) != 0.0
                              ? text8("oui", "yes", "sí", "sì", "sim", "ja","ja","はい")
                              : text8("non", "no", "no", "no", "não", "nein","nee","いいえ"));
    if(hasNumber(values,QStringLiteral("fault_mask")))lines << (values.value(QStringLiteral("fault_mask")) == 0.0
        ? text8("• Aucun bit défaut actif dans les champs DTC 7D/80 surveillés.",
                "• No active fault bit in the monitored 7D/80 DTC fields.",
                "• Ningún bit de fallo activo en los campos DTC 7D/80 supervisados.",
                "• Nessun bit guasto attivo nei campi DTC 7D/80 monitorati.",
                "• Nenhum bit de falha ativo nos campos DTC 7D/80 monitorados.",
                "• Kein aktives Fehlerbit in den überwachten 7D/80-DTC-Feldern.","• Geen actief storingsbit in de bewaakte DTC-velden 7D/80.","• 監視対象のDTCフィールド7D/80に有効な故障ビットはありません。")
        : text8("• Des bits défaut sont actifs dans les champs DTC 7D/80 surveillés.",
                "• Fault bits are active in the monitored 7D/80 DTC fields.",
                "• Hay bits de fallo activos en los campos DTC 7D/80 supervisados.",
                "• Sono attivi bit guasto nei campi DTC 7D/80 monitorati.",
                "• Existem bits de falha ativos nos campos DTC 7D/80 monitorados.",
                "• In den überwachten 7D/80-DTC-Feldern sind Fehlerbits aktiv.","• Er zijn actieve storingsbits in de bewaakte DTC-velden 7D/80.","• 監視対象のDTCフィールド7D/80に有効な故障ビットがあります。"));
    if(!hasNumber(values,QStringLiteral("fault_mask"))||
       (values.contains(QStringLiteral("fault_interpretation_complete"))&&
        values.value(QStringLiteral("fault_interpretation_complete"))==0.0))
        lines << text8("• Interprétation des DTC partielle : l'absence de bits identifiés ne prouve pas l'absence de défaut.",
            "• DTC interpretation is partial: no identified bits does not prove no faults.",
            "• Interpretación DTC parcial: la ausencia de bits identificados no demuestra ausencia de fallos.",
            "• Interpretazione DTC parziale: l'assenza di bit identificati non dimostra l'assenza di guasti.",
            "• Interpretação DTC parcial: a ausência de bits identificados não comprova a ausência de falhas.",
            "• DTC-Auswertung unvollständig: keine identifizierten Bits beweisen keine Fehlerfreiheit.","• Gedeeltelijke DTC-interpretatie: afwezigheid van geïdentificeerde bits bewijst niet dat er geen storing is.","• DTCの解釈は部分的です。識別済みビットがないことは故障がないことを証明しません。");
    return lines.join(QLatin1Char('\n'));
}

inline QString diagnosticAnswer(const QHash<QString, double> &values,
                                bool connected,
                                const QString &timestampText = QString())
{
    if (values.isEmpty())
        return text8("Je ne peux pas établir de diagnostic sans mesure ECU disponible.",
                     "I cannot establish a diagnostic without an available ECU measurement.",
                     "No puedo establecer un diagnóstico sin una medición ECU disponible.",
                     "Non posso formulare una diagnosi senza una misura ECU disponibile.",
                     "Não posso estabelecer um diagnóstico sem uma medição ECU disponível.",
                     "Ohne verfügbaren ECU-Messwert kann ich keine Diagnose erstellen.","Zonder beschikbare ECU-meting kan ik geen diagnose stellen.","ECU測定値がなければ診断できません。");

    QStringList findings;
    const double faultMask = receivedNumber(values,QStringLiteral("fault_mask"));
    const double battery = receivedNumber(values,QStringLiteral("battery_v"));
    const double dwell = receivedNumber(values,QStringLiteral("coil_time_ms"));
    const double hotIdle = receivedNumber(values,QStringLiteral("idle_error_hot_corrected"));

    if(std::isfinite(faultMask))findings << (faultMask != 0.0
        ? text8("• Des bits défaut sont actifs dans les DTC 7D/80 surveillés.", "• Fault bits are active in the monitored 7D/80 DTC fields.",
                "• Hay bits de fallo activos en los DTC 7D/80 supervisados.", "• Sono attivi bit guasto nei DTC 7D/80 monitorati.",
                "• Existem bits de falha ativos nos DTC 7D/80 monitorados.", "• In den überwachten 7D/80-DTC-Feldern sind Fehlerbits aktiv.","• Er zijn actieve storingsbits in de bewaakte DTC's 7D/80.","• 監視対象DTC 7D/80に有効な故障ビットがあります。")
        : text8("• Aucun bit défaut actif dans les DTC 7D/80 surveillés.", "• No active fault bit in the monitored 7D/80 DTC fields.",
                "• Ningún bit de fallo activo en los DTC 7D/80 supervisados.", "• Nessun bit guasto attivo nei DTC 7D/80 monitorati.",
                "• Nenhum bit de falha ativo nos DTC 7D/80 monitorados.", "• Kein aktives Fehlerbit in den überwachten 7D/80-DTC-Feldern.","• Geen actief storingsbit in de bewaakte DTC's 7D/80.","• 監視対象DTC 7D/80に有効な故障ビットはありません。"));

    if(!std::isfinite(faultMask)||
       (values.contains(QStringLiteral("fault_interpretation_complete"))&&
        values.value(QStringLiteral("fault_interpretation_complete"))==0.0))
        findings << text8("• Interprétation des DTC partielle : l'absence de bits identifiés ne prouve pas l'absence de défaut.",
            "• DTC interpretation is partial: no identified bits does not prove no faults.",
            "• Interpretación DTC parcial: la ausencia de bits identificados no demuestra ausencia de fallos.",
            "• Interpretazione DTC parziale: l'assenza di bit identificati non dimostra l'assenza di guasti.",
            "• Interpretação DTC parcial: a ausência de bits identificados não comprova a ausência de falhas.",
            "• DTC-Auswertung unvollständig: keine identifizierten Bits beweisen keine Fehlerfreiheit.","• Gedeeltelijke DTC-interpretatie: afwezigheid van geïdentificeerde bits bewijst niet dat er geen storing is.","• DTCの解釈は部分的です。識別済みビットがないことは故障がないことを証明しません。");

    if (!std::isfinite(battery)) {
        // No battery conclusion without a battery measurement.
    } else if (battery < 11.5)
        findings << text8("• Batterie basse : %1 V.", "• Low battery: %1 V.", "• Batería baja: %1 V.",
                          "• Batteria bassa: %1 V.", "• Bateria baixa: %1 V.", "• Batteriespannung niedrig: %1 V.","• Lage accuspanning: %1 V.","• バッテリー電圧低下：%1 V。").arg(number(battery, 1));
    else if (battery > 15.2)
        findings << text8("• Batterie élevée : %1 V.", "• High battery voltage: %1 V.", "• Tensión de batería alta: %1 V.",
                          "• Tensione batteria alta: %1 V.", "• Tensão da bateria alta: %1 V.", "• Batteriespannung hoch: %1 V.","• Hoge accuspanning: %1 V.","• バッテリー電圧上昇：%1 V。").arg(number(battery, 1));
    else
        findings << text8("• Tension batterie cohérente : %1 V.", "• Battery voltage coherent: %1 V.", "• Tensión de batería coherente: %1 V.",
                          "• Tensione batteria coerente: %1 V.", "• Tensão da bateria coerente: %1 V.", "• Batteriespannung plausibel: %1 V.","• Accuspanning plausibel: %1 V.","• バッテリー電圧は妥当：%1 V。").arg(number(battery, 1));

    // Same indicative limits as the automatic diagnostic panel.
    if (!std::isfinite(dwell)) {
        // No coil conclusion without a coil measurement.
    } else if (!hasNumber(values,QStringLiteral("rpm")) || values.value(QStringLiteral("rpm")) <= 0 ||
        !std::isfinite(battery) || battery < 13.5 || battery > 14.5) {
        findings << text8("• Temps bobine : %1 ms ; non évalué (moteur tournant et 13,5–14,5 V requis).",
                          "• Coil dwell: %1 ms; not evaluated (running engine and 13.5–14.5 V required).",
                          "• Tiempo de bobina: %1 ms; no evaluado (motor en marcha y 13,5–14,5 V requeridos).",
                          "• Tempo bobina: %1 ms; non valutato (motore in funzione e 13,5–14,5 V richiesti).",
                          "• Tempo da bobina: %1 ms; não avaliado (motor em funcionamento e 13,5–14,5 V necessários).",
                          "• Spulenladezeit: %1 ms; nicht bewertet (laufender Motor und 13,5–14,5 V erforderlich).","• Bobinelaadtijd: %1 ms; niet beoordeeld (draaiende motor en 13,5–14,5 V vereist).","• コイル通電時間：%1 ms。未評価（エンジン運転中かつ13.5～14.5 Vが必要）。").arg(number(dwell, 3));
    } else if (dwell > 4.0) {
        findings << text8("• Temps bobine : %1 ms ; anomalie possible du circuit primaire, à vérifier.",
                          "• Coil dwell: %1 ms; possible primary circuit anomaly, check required.",
                          "• Tiempo de bobina: %1 ms; posible anomalía del circuito primario, verificar.",
                          "• Tempo bobina: %1 ms; possibile anomalia del circuito primario, verificare.",
                          "• Tempo da bobina: %1 ms; possível anomalia do circuito primário, verificar.",
                          "• Spulenladezeit: %1 ms; mögliche Störung im Primärkreis, prüfen.","• Bobinelaadtijd: %1 ms; mogelijke afwijking in het primaire circuit, te controleren.","• コイル通電時間：%1 ms。一次回路の異常の可能性があるため点検してください。").arg(number(dwell, 3));
    } else if (dwell < 2.0 || dwell > 3.5) {
        findings << text8("• Temps bobine : %1 ms ; à surveiller, hors plage indicative 2,0–3,5 ms.",
                          "• Coil dwell: %1 ms; monitor, outside the indicative 2.0–3.5 ms range.",
                          "• Tiempo de bobina: %1 ms; vigilar, fuera del intervalo indicativo 2,0–3,5 ms.",
                          "• Tempo bobina: %1 ms; da monitorare, fuori dall'intervallo indicativo 2,0–3,5 ms.",
                          "• Tempo da bobina: %1 ms; monitorizar, fora da faixa indicativa 2,0–3,5 ms.",
                          "• Spulenladezeit: %1 ms; beobachten, außerhalb des Richtbereichs 2,0–3,5 ms.","• Bobinelaadtijd: %1 ms; bewaken, buiten het indicatieve bereik 2,0–3,5 ms.","• コイル通電時間：%1 ms。目安範囲2.0～3.5 ms外のため要監視。").arg(number(dwell, 3));
    } else {
        findings << text8("• Temps bobine : %1 ms ; dans la plage indicative 2,0–3,5 ms.",
                          "• Coil dwell: %1 ms; within the indicative 2.0–3.5 ms range.",
                          "• Tiempo de bobina: %1 ms; dentro del intervalo indicativo 2,0–3,5 ms.",
                          "• Tempo bobina: %1 ms; nell'intervallo indicativo 2,0–3,5 ms.",
                          "• Tempo da bobina: %1 ms; dentro da faixa indicativa 2,0–3,5 ms.",
                          "• Spulenladezeit: %1 ms; im Richtbereich 2,0–3,5 ms.","• Bobinelaadtijd: %1 ms; binnen het indicatieve bereik 2,0–3,5 ms.","• コイル通電時間：%1 ms。目安範囲2.0～3.5 ms内。").arg(number(dwell, 3));
    }

    if (hasNumber(values,QStringLiteral("lambda_fault_active"))&&values.value(QStringLiteral("lambda_fault_active")) != 0.0)
        findings << text8("• Défaut lambda actif détecté dans les bits surveillés.", "• Active lambda fault detected in the monitored bits.",
                          "• Fallo lambda activo detectado en los bits supervisados.", "• Guasto lambda attivo rilevato nei bit monitorati.",
                          "• Falha lambda ativa detectada nos bits monitorados.", "• Aktiver Lambdafehler in den überwachten Bits erkannt.","• Actieve lambdastoring gedetecteerd in bewaakte bits.","• 監視対象ビットでラムダの現在故障を検出。");
    if (hasNumber(values,QStringLiteral("tps_fault_active"))&&values.value(QStringLiteral("tps_fault_active")) != 0.0)
        findings << text8("• Défaut TPS actif détecté dans les bits surveillés.", "• Active TPS fault detected in the monitored bits.",
                          "• Fallo TPS activo detectado en los bits supervisados.", "• Guasto TPS attivo rilevato nei bit monitorati.",
                          "• Falha TPS ativa detectada nos bits monitorados.", "• Aktiver TPS-Fehler in den überwachten Bits erkannt.","• Actieve TPS-storing gedetecteerd in bewaakte bits.","• 監視対象ビットでTPSの現在故障を検出。");
    if (std::fabs(hotIdle) > 15.0)
        findings << text8("• Erreur de ralenti chaud corrigée à surveiller : %1 ECU.", "• Corrected hot-idle error to watch: %1 ECU.",
                          "• Error de ralentí caliente corregido a vigilar: %1 ECU.", "• Errore minimo a caldo corretto da controllare: %1 ECU.",
                          "• Erro de marcha lenta quente corrigido a observar: %1 ECU.", "• Korrigierter Warmlauf-Leerlauffehler beobachten: %1 ECU.","• Gecorrigeerde warme-stationairafwijking te bewaken: %1 ECU.","• 暖機後アイドル補正偏差は要監視：%1 ECU。").arg(number(hotIdle, 0));

    QStringList lines;
    lines << text8("Diagnostic direct à partir de %1 :", "Direct diagnostic from %1:", "Diagnóstico directo a partir de %1:",
                   "Diagnosi diretta da %1:", "Diagnóstico direto a partir de %1:", "Direkte Diagnose anhand von %1:","Directe diagnose op basis van %1:","%1 に基づく直接診断：")
                 .arg(availabilityPrefix(connected, timestampText).toLower());
    lines.append(findings);
    lines << text8("Ces contrôles sont des vérifications de cohérence de MEMS Manager ; ils ne remplacent pas une spécification constructeur.",
                   "These checks are MEMS Manager consistency checks; they do not replace a manufacturer specification.",
                   "Estos controles son verificaciones de coherencia de MEMS Manager; no sustituyen una especificación del fabricante.",
                   "Questi controlli sono verifiche di coerenza di MEMS Manager; non sostituiscono una specifica del costruttore.",
                   "Estes controles são verificações de coerência do MEMS Manager; não substituem uma especificação do fabricante.",
                   "Diese Prüfungen sind Plausibilitätsprüfungen von MEMS Manager; sie ersetzen keine Herstellerspezifikation.","Deze controles zijn plausibiliteitscontroles van MEMS Manager; ze vervangen geen fabrieksspecificatie.","これらはMEMS Managerの整合性チェックであり、メーカー仕様に代わるものではありません。");
    return lines.join(QLatin1Char('\n'));
}

inline QString capturesAnswer()
{
    return text8(
        "Les captures de MEMS Manager sont des images de l'écran enregistrées par la fonction « Vue instantanée ». IA MEMS n'ouvre ni n'analyse automatiquement le contenu des fichiers image enregistrés. Je peux en revanche analyser les mesures ECU et leur historique lorsqu'ils sont disponibles dans la session, et l'onglet Analyse peut exploiter les journaux CSV/TXT pour étudier leur évolution.",
        "MEMS Manager captures are screen images saved by the snapshot function. IA MEMS does not automatically open or analyse the contents of saved image files. I can analyse ECU measurements and their history when they are available in the session, and the Analysis tab can use CSV/TXT logs to study their evolution.",
        "Las capturas de MEMS Manager son imágenes de pantalla guardadas por la función de instantánea. IA MEMS no abre ni analiza automáticamente el contenido de los archivos de imagen guardados. Puedo analizar las mediciones ECU y su historial cuando están disponibles en la sesión, y la pestaña Análisis puede utilizar registros CSV/TXT para estudiar su evolución.",
        "Le catture di MEMS Manager sono immagini dello schermo salvate dalla funzione istantanea. IA MEMS non apre né analizza automaticamente il contenuto dei file immagine salvati. Posso analizzare le misure ECU e il loro storico quando sono disponibili nella sessione, e la scheda Analisi può utilizzare i log CSV/TXT per studiarne l'evoluzione.",
        "As capturas do MEMS Manager são imagens do ecrã guardadas pela função de instantâneo. A IA MEMS não abre nem analisa automaticamente o conteúdo dos ficheiros de imagem guardados. Posso analisar as medições ECU e o respetivo histórico quando estão disponíveis na sessão, e o separador Análise pode utilizar registos CSV/TXT para estudar a sua evolução.",
        "MEMS-Manager-Aufnahmen sind Bildschirmbilder, die mit der Schnappschussfunktion gespeichert werden. IA MEMS öffnet oder analysiert gespeicherte Bilddateien nicht automatisch. Ich kann ECU-Messwerte und deren Verlauf analysieren, wenn sie in der Sitzung verfügbar sind, und die Registerkarte Analyse kann CSV/TXT-Protokolle zur Verlaufsauswertung verwenden.","Schermafbeeldingen van MEMS Manager worden opgeslagen met de functie ‘Momentopname’. IA MEMS opent of analyseert de opgeslagen afbeeldingsbestanden niet automatisch. Ik kan wel de ECU-metingen en hun historie analyseren wanneer die in de sessie beschikbaar zijn; het tabblad Analyse kan CSV/TXT-logboeken gebruiken om hun verloop te bestuderen.","MEMS Managerのスクリーンショットは「スナップショット」機能で保存された画面画像です。IA MEMSは保存画像ファイルを自動的に開いたり解析したりしません。ただし、セッション内で利用できるECU測定値とその履歴は解析できます。また、分析タブではCSV/TXTログを使用して値の推移を調べられます。");
}

} // namespace IaResponseLogic

#endif // IA_RESPONSE_LOGIC_H