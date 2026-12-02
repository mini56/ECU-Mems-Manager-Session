#include "IaMemsService.h"
#include "../i18n.h"
#include "../mems_structured_sample_qt.h"
#include "../memsextendeddtc_presentation.h"
#include "../memscorrection_presentation.h"

#include "IaResponseLogic.h"
#include "IaMemsNaContext.h"
#include "IaMemsConversationRouting.h"
#include "LocalAiClient.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QPointer>
#include <QRegularExpression>
#include <QSet>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace {

enum class KnowledgeQueryKind {
    General,
    WireColor,
    Pinout
};

QString normalized(const QString &text)
{
    QString value = IaResponseLogic::normalize(text);
    // Narrow corrections for real AZERTY typing mistakes observed in IA MEMS.
    // Do not globally translate digit 4: protocol commands such as D4 must stay intact.
    value.replace(QRegularExpression(QStringLiteral("\\bc4est\\b")), QStringLiteral("c est"));
    value.replace(QRegularExpression(QStringLiteral("\\bl4onglet\\b")), QStringLiteral("l onglet"));
    value.replace(QRegularExpression(QStringLiteral("\\bl4apercu\\b")), QStringLiteral("l apercu"));
    if (value.contains(QStringLiteral("cadran"))
        || value.contains(QStringLiteral("regime"))
        || value.contains(QStringLiteral("tr/min")))
        value.replace(QRegularExpression(QStringLiteral("\\btpm\\b")), QStringLiteral("rpm"));
    return value.simplified();
}

bool containsAny(const QString &text, const QStringList &needles)
{
    for (const QString &needle : needles) {
        if (text.contains(needle))
            return true;
    }
    return false;
}

bool containsWord(const QString &text, const QString &word)
{
    const QRegularExpression rx(QStringLiteral("(^|[^a-z0-9_])%1([^a-z0-9_]|$)")
                                    .arg(QRegularExpression::escape(word)));
    return rx.match(text).hasMatch();
}

bool knowledgeTermMatches(const QString &text, const QString &term)
{
    static const QSet<QString> tokenTerms = {
        QStringLiteral("ect"), QStringLiteral("iat"), QStringLiteral("map"),
        QStringLiteral("tps"), QStringLiteral("ckp"), QStringLiteral("cmp"),
        QStringLiteral("iac"), QStringLiteral("iacv"), QStringLiteral("obd"),
        QStringLiteral("spi"), QStringLiteral("mpi"), QStringLiteral("rpm"),
        QStringLiteral("pin")
    };
    if (tokenTerms.contains(term) || term.size() <= 3)
        return containsWord(text, term);
    return text.contains(term);
}

KnowledgeQueryKind knowledgeQueryKind(const QString &questionText)
{
    if (IaMemsConversationRouting::isWireColourQuestion(questionText))
        return KnowledgeQueryKind::WireColor;

    if (containsWord(questionText, QStringLiteral("broche"))
        || questionText.contains(QStringLiteral("pinout"))
        || questionText.contains(QStringLiteral("connecteur"))
        || containsWord(questionText, QStringLiteral("prise"))
        || containsWord(questionText, QStringLiteral("obd"))
        || questionText.contains(QStringLiteral("cablage"))
        || questionText.contains(QStringLiteral("wiring")))
        return KnowledgeQueryKind::Pinout;

    return KnowledgeQueryKind::General;
}

bool hasWireColorEvidence(const QString &text)
{
    return IaMemsConversationRouting::hasDirectWireColourEvidence(text);
}

bool hasPinoutEvidence(const QString &text)
{
    return text.contains(QStringLiteral("wiring"))
        || containsWord(text, QStringLiteral("broche"))
        || text.contains(QStringLiteral("pinout"))
        || text.contains(QStringLiteral("connector"))
        || text.contains(QStringLiteral("connecteur"))
        || text.contains(QStringLiteral("socket"))
        || text.contains(QStringLiteral("diagnostic_socket"))
        || containsWord(text, QStringLiteral("obd"))
        || text.contains(QStringLiteral("c159"))
        || text.contains(QStringLiteral("c549"))
        || containsWord(text, QStringLiteral("prise"));
}

QString number(double value, int decimals = 1)
{
    if (!std::isfinite(value))
        return QStringLiteral("—");
    return QString::number(value, 'f', decimals);
}

void appendUniqueTerm(QStringList &terms, const QString &term)
{
    if (!term.isEmpty() && !terms.contains(term) && terms.size() < 12)
        terms.append(term);
}

QStringList knowledgeTerms(const QString &question)
{
    QString text = normalized(question);
    text.replace(QRegularExpression(QStringLiteral("[^a-z0-9_.-]+")), QStringLiteral(" "));
    const QSet<QString> stopWords = {
        QStringLiteral("que"), QStringLiteral("quoi"), QStringLiteral("sur"), QStringLiteral("les"),
        QStringLiteral("des"), QStringLiteral("une"), QStringLiteral("dans"), QStringLiteral("pour"),
        QStringLiteral("avec"), QStringLiteral("est"), QStringLiteral("sais"), QStringLiteral("sait"),
        QStringLiteral("peux"), QStringLiteral("dire"), QStringLiteral("cette"), QStringLiteral("ce"),
        QStringLiteral("cet"), QStringLiteral("mon"), QStringLiteral("ma"), QStringLiteral("mes"),
        QStringLiteral("mems"), QStringLiteral("source"), QStringLiteral("sources"),
        QStringLiteral("preuve"), QStringLiteral("preuves"), QStringLiteral("document"),
        QStringLiteral("documentation")
    };

    QStringList result;
    const QStringList words = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString &word : words) {
        if (word.size() < 3 || stopWords.contains(word))
            continue;
        appendUniqueTerm(result, word);
        if (result.size() >= 7)
            break;
    }

    const QStringList original = result;
    for (const QString &term : original) {
        if (term == QStringLiteral("bobine")) {
            appendUniqueTerm(result, QStringLiteral("dwell"));
            appendUniqueTerm(result, QStringLiteral("coil"));
            appendUniqueTerm(result, QStringLiteral("allumage"));
        } else if (term == QStringLiteral("papillon")) {
            appendUniqueTerm(result, QStringLiteral("tps"));
            appendUniqueTerm(result, QStringLiteral("throttle"));
        } else if (term == QStringLiteral("ralenti")) {
            appendUniqueTerm(result, QStringLiteral("iac"));
            appendUniqueTerm(result, QStringLiteral("iacv"));
            appendUniqueTerm(result, QStringLiteral("idle"));
        } else if (term == QStringLiteral("liquide") || term == QStringLiteral("refroidissement")) {
            appendUniqueTerm(result, QStringLiteral("ect"));
            appendUniqueTerm(result, QStringLiteral("coolant"));
        } else if (term == QStringLiteral("temperature")) {
            appendUniqueTerm(result, QStringLiteral("ect"));
            appendUniqueTerm(result, QStringLiteral("iat"));
        } else if (term == QStringLiteral("admission")) {
            appendUniqueTerm(result, QStringLiteral("iat"));
        } else if (term == QStringLiteral("vilebrequin")) {
            appendUniqueTerm(result, QStringLiteral("ckp"));
        } else if (term == QStringLiteral("cames")) {
            appendUniqueTerm(result, QStringLiteral("cmp"));
        } else if (term == QStringLiteral("lambda")) {
            appendUniqueTerm(result, QStringLiteral("oxygen"));
        } else if (term == QStringLiteral("broche") || term == QStringLiteral("connecteur")
                   || term == QStringLiteral("obd")) {
            appendUniqueTerm(result, QStringLiteral("wiring"));
            appendUniqueTerm(result, QStringLiteral("pin"));
        }
    }
    return result;
}

int verificationScore(const QString &level)
{
    if (level == QStringLiteral("verifie_constructeur")) return 8;
    if (level == QStringLiteral("decoded_by_project")) return 7;
    if (level == QStringLiteral("recoupee")) return 6;
    if (level == QStringLiteral("source_externe")) return 4;
    if (level == QStringLiteral("plausible")) return 2;
    if (level == QStringLiteral("non_verifie")) return 0;
    if (level == QStringLiteral("conflit_a_verifier")) return -2;
    return 0;
}

bool asksForSourceDetails(const QString &question)
{
    const QString text = normalized(question);
    return containsAny(text, {
        QStringLiteral("source"), QStringLiteral("preuve"), QStringLiteral("document"),
        QStringLiteral("documentation"), QStringLiteral("d ou vient"),
        QStringLiteral("origine de l information"), QStringLiteral("reference constructeur")
    });
}

struct KnowledgeScopeRequest
{
    QString induction;
    QString market;
    QString transmission;
    bool highCompression = false;
};

KnowledgeScopeRequest knowledgeScopeRequest(const QString &questionText)
{
    KnowledgeScopeRequest request;
    if (containsWord(questionText, QStringLiteral("spi"))
        || questionText.contains(QStringLiteral("monopoint")))
        request.induction = QStringLiteral("spi");
    else if (containsWord(questionText, QStringLiteral("mpi"))
             || questionText.contains(QStringLiteral("multipoint")))
        request.induction = QStringLiteral("mpi");

    if (questionText.contains(QStringLiteral("japon"))
        || questionText.contains(QStringLiteral("japan")))
        request.market = QStringLiteral("japan");
    else if (containsWord(questionText, QStringLiteral("uk"))
             || questionText.contains(QStringLiteral("royaume uni"))
             || questionText.contains(QStringLiteral("britannique")))
        request.market = QStringLiteral("uk");
    else if (questionText.contains(QStringLiteral("europe"))
             || questionText.contains(QStringLiteral("europeen")))
        request.market = QStringLiteral("europe");

    if (questionText.contains(QStringLiteral("automatique"))
        || questionText.contains(QStringLiteral("automatic")))
        request.transmission = QStringLiteral("automatic");
    else if (questionText.contains(QStringLiteral("manuelle"))
             || containsWord(questionText, QStringLiteral("manual")))
        request.transmission = QStringLiteral("manual");

    request.highCompression = questionText.contains(QStringLiteral("haute compression"))
        || questionText.contains(QStringLiteral("high compression"));
    return request;
}

bool factMatchesScopeRequest(const ExpertFact &fact,
                             const KnowledgeScopeRequest &request,
                             const QString &questionText)
{
    const QString structuredScope = normalized(fact.notes);
    const QString primaryScope = normalized(QStringLiteral("%1 %2 %3 %4")
        .arg(fact.factKey, fact.topic, fact.statement, fact.firmware));
    if (!IaMemsConversationRouting::explicitVariantLabelsCompatible(questionText, primaryScope))
        return false;

    const QString explicitScope = normalized(QStringLiteral("%1 %2 %3 %4 %5")
        .arg(fact.factKey, fact.topic, fact.statement, fact.notes, fact.family));

    // Legacy facts do not always carry the new structured "Portee" note.  An
    // explicit incompatible label in their own statement/topic is still a
    // proved incompatibility and must be rejected before ranking/Qwen.
    const bool explicitSpi = containsWord(explicitScope, QStringLiteral("spi"));
    const bool explicitMpi = containsWord(explicitScope, QStringLiteral("mpi"));
    if (request.induction == QStringLiteral("spi") && explicitMpi && !explicitSpi)
        return false;
    if (request.induction == QStringLiteral("mpi") && explicitSpi && !explicitMpi)
        return false;

    const bool explicitJapan = explicitScope.contains(QStringLiteral("japan"))
        || explicitScope.contains(QStringLiteral("japon"));
    const bool explicitEurope = explicitScope.contains(QStringLiteral("europe"));
    const bool explicitUk = containsWord(explicitScope, QStringLiteral("uk"))
        || explicitScope.contains(QStringLiteral("royaume uni"));
    if (request.market == QStringLiteral("japan")
        && (explicitEurope || explicitUk) && !explicitJapan)
        return false;
    if ((request.market == QStringLiteral("europe") || request.market == QStringLiteral("uk"))
        && explicitJapan && !explicitEurope && !explicitUk)
        return false;

    const bool explicitAutomatic = explicitScope.contains(QStringLiteral("automatic"))
        || explicitScope.contains(QStringLiteral("automatique"));
    const bool explicitManual = containsWord(explicitScope, QStringLiteral("manual"))
        || explicitScope.contains(QStringLiteral("manuelle"));
    if (request.transmission == QStringLiteral("automatic") && explicitManual && !explicitAutomatic)
        return false;
    if (request.transmission == QStringLiteral("manual") && explicitAutomatic && !explicitManual)
        return false;

    if (!structuredScope.contains(QStringLiteral("portee")))
        return true;

    // Keep the stricter structured-scope checks for foundation facts.
    const bool scopeSpi = containsWord(structuredScope, QStringLiteral("spi"));
    const bool scopeMpi = containsWord(structuredScope, QStringLiteral("mpi"));
    if (request.induction == QStringLiteral("spi") && scopeMpi && !scopeSpi)
        return false;
    if (request.induction == QStringLiteral("mpi") && scopeSpi && !scopeMpi)
        return false;

    const bool scopeJapan = structuredScope.contains(QStringLiteral("japan"))
        || structuredScope.contains(QStringLiteral("japon"));
    const bool scopeEurope = structuredScope.contains(QStringLiteral("europe"));
    const bool scopeUk = containsWord(structuredScope, QStringLiteral("uk"))
        || structuredScope.contains(QStringLiteral("royaume uni"));
    if (request.market == QStringLiteral("japan") && (scopeEurope || scopeUk) && !scopeJapan)
        return false;
    if ((request.market == QStringLiteral("europe") || request.market == QStringLiteral("uk"))
        && scopeJapan && !scopeEurope && !scopeUk)
        return false;

    const bool scopeAutomatic = structuredScope.contains(QStringLiteral("automatic"))
        || structuredScope.contains(QStringLiteral("automatique"));
    const bool scopeManual = containsWord(structuredScope, QStringLiteral("manual"))
        || structuredScope.contains(QStringLiteral("manuelle"));
    if (request.transmission == QStringLiteral("automatic") && scopeManual && !scopeAutomatic)
        return false;
    if (request.transmission == QStringLiteral("manual") && scopeAutomatic && !scopeManual)
        return false;

    return true;
}

bool scopeQualifierTerm(const QString &term)
{
    return IaMemsConversationRouting::isKnowledgeContextQualifier(term);
}

bool genericIntentTerm(const QString &term, KnowledgeQueryKind kind)
{
    if (kind == KnowledgeQueryKind::Pinout) {
        return term == QStringLiteral("broche") || term == QStringLiteral("broches")
            || term == QStringLiteral("pinout") || term == QStringLiteral("connecteur")
            || term == QStringLiteral("connector") || term == QStringLiteral("cablage")
            || term == QStringLiteral("wiring") || term == QStringLiteral("pin")
            || term == QStringLiteral("prise");
    }
    if (kind == KnowledgeQueryKind::WireColor) {
        return term == QStringLiteral("couleur") || term == QStringLiteral("color")
            || term == QStringLiteral("colour") || term == QStringLiteral("wire")
            || term == QStringLiteral("wiring") || term == QStringLiteral("fil")
            || term == QStringLiteral("fils") || term == QStringLiteral("sonde")
            || term == QStringLiteral("capteur");
    }
    return false;
}

int scopeMatchBonus(const ExpertFact &fact, const KnowledgeScopeRequest &request)
{
    const QString scope = normalized(fact.notes);
    if (!scope.contains(QStringLiteral("portee")))
        return 0;
    int bonus = 0;
    if (!request.induction.isEmpty() && containsWord(scope, request.induction))
        bonus += 4;
    if (request.market == QStringLiteral("japan")
        && (scope.contains(QStringLiteral("japan")) || scope.contains(QStringLiteral("japon"))))
        bonus += 4;
    if (request.transmission == QStringLiteral("automatic")
        && (scope.contains(QStringLiteral("automatic")) || scope.contains(QStringLiteral("automatique"))))
        bonus += 3;
    if (request.transmission == QStringLiteral("manual")
        && (containsWord(scope, QStringLiteral("manual")) || scope.contains(QStringLiteral("manuelle"))))
        bonus += 3;
    if (request.highCompression && scope.contains(QStringLiteral("high compression")))
        bonus += 3;
    return bonus;
}

} // namespace

IaMemsService *IaMemsService::instance()
{
    static QPointer<IaMemsService> service;
    if (!service) {
        QObject *application = QCoreApplication::instance();
        service = new IaMemsService(application);
        service->setObjectName(QStringLiteral("iaMemsApplicationService"));
    }
    return service.data();
}

IaMemsService::IaMemsService(QObject *parent)
    : QObject(parent),
      m_localAi(new LocalAiClient(this))
{
    connect(m_localAi, &LocalAiClient::stateChanged,
            this, &IaMemsService::statusChanged);
    connect(m_localAi, &LocalAiClient::responseReady,
            this, [this](const QString &text) {
                m_pendingGrounding.clear();
                emit responseReady(text);
                emit statusChanged();
            });

    connect(m_localAi, &LocalAiClient::responseError,
            this, [this](const QString &message) {
                QString fallback = m_pendingGrounding.trimmed();
                if (fallback.isEmpty())
                    fallback = QStringLiteral("Je ne peux pas répondre avec le moteur conversationnel local pour le moment.");
                m_pendingGrounding.clear();
                emit responseReady(fallback);
                emit systemMessage(QStringLiteral("Moteur conversationnel local indisponible : %1").arg(message));
                emit statusChanged();
            });

    m_engine.setContext(m_context);
}

void IaMemsService::activate()
{
    if (!m_knowledgeAttempted)
        openPackagedKnowledge();

    m_activated = true;

    if (m_localAi
        && m_localAi->state() != LocalAiClient::Starting
        && m_localAi->state() != LocalAiClient::Ready
        && m_localAi->state() != LocalAiClient::Busy) {
        m_localAi->initialize();
    }

    emit statusChanged();
}

void IaMemsService::openPackagedKnowledge()
{
    m_knowledgeAttempted = true;
    m_knowledgeReady = false;
    m_databasePath.clear();
    m_knowledgeError.clear();

    const QString path = QDir(QCoreApplication::applicationDirPath())
                             .filePath(QStringLiteral("database/expert/ia_mems_reference_r20.sqlite"));

    if (!QFileInfo::exists(path) || !QFileInfo(path).isFile()) {
        m_knowledgeError = QStringLiteral("Base experte r20 absente du package.");
        emit systemMessage(QStringLiteral(
            "La base experte MEMS préconstruite n'est pas disponible. Le dialogue local reste utilisable sans cette base."));
        emit statusChanged();
        return;
    }

    if (!m_reader.openReadOnly(path)) {
        m_knowledgeError = m_reader.lastError();
        emit systemMessage(QStringLiteral(
            "La base experte MEMS n'a pas pu être ouverte en lecture seule. Le dialogue local reste utilisable."));
        emit statusChanged();
        return;
    }

    m_databasePath = path;
    m_knowledgeReady = true;
    m_engine.setKnowledgeReader(&m_reader);
    emit systemMessage(I18n::text(16612));
    emit statusChanged();
}

void IaMemsService::setConnected(bool connected)
{
    if (m_connected == connected)
        return;
    m_connected = connected;
    m_injectionActive=false;
    m_ordinaryReport.clear();m_ordinaryReportAt=0;
    m_ordinaryDtcAt=0;m_ordinaryDtcFamily.clear();
    if(!connected){
        clearNaDiagnostic();
        clearPartialDiagnostic();
        m_naHistory.clear();m_naHistoryProfile=nullptr;
    } else {
        // A new transport session must not reuse the preceding ECU's samples.
        m_structuredFamily.clear();m_structuredValues.clear();m_structuredReport.clear();
        m_structuredHistory.clear();m_structuredLastNumericReceipt.clear();m_structuredTimestamp=0;
        m_partialHistoryFamily.clear();m_partialHistoryEvidence.reset();
        m_naHistory.clear();m_naHistoryProfile=nullptr;
        m_injectionHistory.clear();
        m_history.clear();
        m_engine.clearSamples();
        m_lastAnalysis=ExpertAnalysisResult();
    }
    emit statusChanged();
}

void IaMemsService::setContext(const ExpertContext &context)
{
    m_context = context;
    if(const auto *profile=m_naEvidence.identifiedProfile()){
        m_context.family=QStringLiteral("1.6");
        m_context.firmware=QString::fromLatin1(profile->firmware);
    }
    m_engine.setContext(m_context);
    emit statusChanged();
}

void IaMemsService::setOrdinaryDiagnosticReport(const QString &report)
{
    m_ordinaryReport=report;
    m_ordinaryReportAt=report.isEmpty()?0:QDateTime::currentMSecsSinceEpoch();
}

// The ordinary diagnostic route supplies actual received DTCs even when
// the specialised NA catalogue cannot identify the firmware.
void IaMemsService::setOrdinaryDtcEvidence(const Mems16Na::SessionEvidence &evidence,const mems_data *complete,const QString &family)
{
    m_ordinaryDtcAt=0;m_ordinaryDtcFamily.clear();
    if(!complete&&!evidence.partialPair())return;
    m_ordinaryDtcEvidence=evidence;
    m_ordinaryDtcComplete=complete&&!evidence.partialPair();
    m_ordinaryDtcData=m_ordinaryDtcComplete?*complete:mems_data{};
    m_ordinaryDtcFamily=family;
    m_ordinaryDtcAt=evidence.rawPairReceivedAt();
    if(m_ordinaryDtcComplete&&m_ordinaryDtcAt<=0)
        m_ordinaryDtcAt=QDateTime::currentMSecsSinceEpoch();
}

bool IaMemsService::ordinaryEvidenceMatches(const QString &question) const
{
    if(!m_connected||m_ordinaryDtcAt<=0||m_ordinaryDtcFamily.isEmpty()||
       !IaMemsConversationRouting::structuredGenerationCompatible(question,m_ordinaryDtcFamily))return false;
    const auto *p=m_ordinaryDtcEvidence.identifiedProfile();
    const auto *requested=IaMemsNa::requestedProfile(question);
    if(requested&&requested!=p)return false;
    return !p||IaMemsConversationRouting::liveGenerationCompatible(question,{QStringLiteral("1.6")});
}

QString IaMemsService::ordinaryCorrectionAnswer(const QString &question) const
{
    if(!ordinaryEvidenceMatches(question)||!IaMemsNa::asksInjectionCorrection(question))return QString();
    const QString t=IaResponseLogic::normalize(question);
    // A current-sample answer must not impersonate an historical series.
    if(IaResponseLogic::hasAny(t,{"historique","history","historico","verlauf","evolution","tendance","trend"}))return QString();
    const auto *complete=m_ordinaryDtcComplete?&m_ordinaryDtcData:nullptr;
    const auto shortReading=Mems219::correctionReading(m_ordinaryDtcEvidence,true,
        complete?int(complete->short_term_fuel_trim):-1);
    const auto longReading=Mems219::correctionReading(m_ordinaryDtcEvidence,false,
        complete?int(complete->long_term_fuel_trim):-1);
    const QString stamp=QDateTime::fromMSecsSinceEpoch(m_ordinaryDtcAt).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
    const bool fresh=!m_injectionActive&&MemsStructuredSample::fresh(m_ordinaryDtcAt,QDateTime::currentMSecsSinceEpoch());
    // Reuse the ordinary diagnostic's existing labels, interpretation and
    // units. Historical offsets stay historical, and absent bytes stay absent.
    return m_ordinaryDtcFamily+QStringLiteral(" — ")+IaResponseLogic::availabilityPrefix(fresh,stamp)+
        QStringLiteral("\n")+I18n::text(6845)+QStringLiteral(" : ")+I18n::text(6846)
            .arg(MemsCorrection::detail(shortReading,true),MemsCorrection::detail(longReading,false));
}

QString IaMemsService::ordinaryDtcAnswer(const QString &question,int group) const
{
    using namespace Mems16Na;
    if(group<0||group>6||!ordinaryEvidenceMatches(question))return QString();
    const auto *p=m_ordinaryDtcEvidence.identifiedProfile();
    const auto *complete=m_ordinaryDtcComplete?&m_ordinaryDtcData:nullptr;
    const auto d=receivedDtc(m_ordinaryDtcEvidence,static_cast<Group>(group),complete);
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    const QString stamp=QDateTime::fromMSecsSinceEpoch(m_ordinaryDtcAt).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
    QStringList lines{m_ordinaryDtcFamily+QStringLiteral(" — ")+IaResponseLogic::availabilityPrefix(
        !m_injectionActive&&MemsStructuredSample::fresh(m_ordinaryDtcAt,now),stamp),
        IaMemsNa::groupName(group)};
    if(d.availability==Availability::Missing){
        lines<<I18n::text(29048);
        return lines.join(QLatin1Char('\n'));
    }
    lines<<I18n::text(29063).arg(d.raw);
    if(p||group<2)lines<<dtcText(p,static_cast<Group>(group),d);
    else lines<<MemsExtendedDtc::text(&m_ordinaryDtcEvidence,group,d.raw);
    return lines.join(QLatin1Char('\n'));
}

void IaMemsService::clearNaDiagnostic(bool retainHistory)
{
    m_ordinaryReport.clear();m_ordinaryReportAt=0;
    m_ordinaryDtcAt=0;m_ordinaryDtcFamily.clear();
    if(!m_naEvidence.identifiedProfile())return;
    m_naEvidence.reset();
    m_naData={};
    m_naReport.clear();
    if(!retainHistory){
        m_naHistory.clear();m_naHistoryProfile=nullptr;
        m_history.clear();
        m_engine.clearSamples();
        m_lastAnalysis=ExpertAnalysisResult();
        m_context=ExpertContext();
        m_engine.setContext(m_context);
    }
    emit statusChanged();
}

void IaMemsService::setNaDiagnostic(const Mems16Na::SessionEvidence &na,const mems_data &data,const QString &report)
{
    m_ordinaryReport.clear();m_ordinaryReportAt=0;
    m_ordinaryDtcAt=0;m_ordinaryDtcFamily.clear();
    const auto *profile=na.identifiedProfile();
    if(!profile){clearNaDiagnostic();return;}
    checkPartialHistoryIdentity(&na);
    const bool changed=m_naEvidence.identifiedProfile()!=profile || m_naEvidence.identity()!=na.identity();
    const bool historyChanged=m_naHistoryProfile!=profile||m_naHistoryIdentity!=na.identity();
    if(historyChanged){
        m_naHistoryProfile=profile;m_naHistoryIdentity=na.identity();
        m_naHistory.clear();
        // Ordinary observations from this same transport session remain
        // historical evidence, not inputs to the specialised NA decoder.
    }
    m_naEvidence=na;
    m_naData=data;
    m_naReport=report;
    m_connected=true;
    if(changed){
        ExpertContext context;
        context.family=QStringLiteral("1.6");
        context.firmware=QString::fromLatin1(profile->firmware);
        setContext(context);
    }
    const auto sample=IaMemsNa::observation(na,data,QDateTime::currentMSecsSinceEpoch());
    m_naHistory.append(sample);
    if(m_naHistory.size()>kMaximumSamples)m_naHistory.removeFirst();
    IaResponseLogic::noteMeasurementTimestamp(sample.timestampMs);
}

QString IaMemsService::naAnswer(const QString &question) const
{
    using namespace Mems16Na;
    if(IaMemsNa::otherRoute(question)||!IaMemsNa::relevant(question))return QString();
    const int dtc=IaMemsNa::requestedDtc(question);
    const auto *actual=m_naEvidence.identifiedProfile();
    const auto *requested=IaMemsNa::requestedProfile(question);
    if(!actual){
        const QString ordinary=dtc>=0&&!IaMemsNa::historyRequested(question)?
            ordinaryDtcAnswer(question,dtc):ordinaryCorrectionAnswer(question);
        if(!ordinary.isEmpty())return ordinary;
    }
    if(!IaMemsConversationRouting::liveGenerationCompatible(question,{QStringLiteral("1.6")}))return QString();
    const bool live=m_connected && actual;
    if(!live || (requested && requested!=actual)){
        if(IaMemsNa::explicitReference(question))return IaMemsNa::referenceAnswer(question);
        return QString();
    }
    const qint64 age=m_naHistory.isEmpty()? -1:QDateTime::currentMSecsSinceEpoch()-m_naHistory.constLast().timestampMs;
    const bool fresh=!m_injectionActive&&age>=0&&age<=3000;
    const QString t=IaResponseLogic::normalize(question);
    if(dtc>=0&&!IaMemsNa::historyRequested(question)){
        if(fresh){
            const auto key=dtc<6?QStringLiteral("na_dtc%1_raw").arg(dtc):QStringLiteral("na_7d10_raw");
            const auto &values=m_naHistory.constLast().values;
            return IaMemsNa::dtcAnswer(dtc,m_naEvidence,false,values.contains(key)?int(values.value(key)):-1);
        }
        return I18n::text(29048)+QStringLiteral("\n")+IaMemsNa::dtcAnswer(dtc,m_naEvidence,true);
    }
    if(IaResponseLogic::hasAny(t,{"historique","history","historico","verlauf","evolution","tendance","trend"})){
        QStringList lines;
        lines<<I18n::text(29049)+QStringLiteral(" : ")+QString::fromLatin1(m_naEvidence.identifiedProfile()->firmware);
        lines<<I18n::text(29083).arg(m_naHistory.size());
        if(!fresh&&!m_naHistory.isEmpty())
            lines<<IaResponseLogic::availabilityPrefix(false,QDateTime::fromMSecsSinceEpoch(
                m_naHistory.constLast().timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")));
        lines<<IaMemsNa::supplementaryHistory(m_naHistory);
        if(!m_history.isEmpty())lines<<historyAnswer(false);
        lines<<retainedPartialHistory();
        return lines.join(QLatin1Char('\n'));
    }
    if(!fresh)return I18n::text(29052)+QStringLiteral("\n")+I18n::text(29048);
    // Use the same decoder for focused readings and the same live report
    // for all diagnostic questions (including dwell and engine-state checks).
    const auto m=receivedMeasurements(m_naEvidence,&m_naData);
    const auto intent=IaResponseLogic::classify(question);
    const QString heading=I18n::text(29049)+QStringLiteral(" : ")+QString::fromLatin1(actual->firmware)+QStringLiteral("\n");
    auto reading=[&](int key,const QString &value){return I18n::text(key)+QStringLiteral(" : ")+value;};
    if(intent==IaResponseLogic::Intent::Throttle){
        QStringList rows{heading.trimmed(),reading(29027,numeric(m.throttleVoltage,2,QStringLiteral(" V"))),
                         reading(6627,numeric(m.throttleAngle,1,QStringLiteral(" °")))};
        for(int i=0;i<4;++i)rows<<I18n::text(29032).arg(i+1)+QStringLiteral(" : ")+numeric(m.throttleReference[i],2,QStringLiteral(" TPS"));
        rows<<reading(29033,numeric(m.learnCount,0))<<I18n::text(29041);
        return rows.join(QLatin1Char('\n'));
    }
    if(intent==IaResponseLogic::Intent::Idle){
        return heading+reading(29031,numeric(m.idleError,0,QStringLiteral(" RPM")))+QStringLiteral("\n")+
            reading(29024,idleCorrection(m))+QStringLiteral("\n")+reading(29025,steps(m.idleHot))+QStringLiteral("\n")+
            reading(29030,steps(m.idleBase))+QStringLiteral("\n")+I18n::text(29043)+QStringLiteral("\n")+I18n::text(29054);
    }
    if(intent==IaResponseLogic::Intent::Lambda){
        return heading+reading(29057,numeric(m.lambdaMv,0,QStringLiteral(" mV")))+QStringLiteral("\n")+
            reading(29058,state(m.lambdaFault,29038,29039))+QStringLiteral("\n")+
            reading(29059,state(m.closedLoop,29038,29039))+QStringLiteral("\n")+IaMemsNa::dtcAnswer(2,m_naEvidence,false,m_naData.dtc2);
    }
    if(IaMemsNa::asksInjectionCorrection(question))
        return heading+reading(29029,numeric(m.injectionTime,0,QStringLiteral(" µs")))+QStringLiteral("\n")+I18n::text(29044)+QStringLiteral("\n")+I18n::text(29054);
    if(!m_naHistory.isEmpty()&&(intent==IaResponseLogic::Intent::Battery||intent==IaResponseLogic::Intent::Rpm||
       intent==IaResponseLogic::Intent::Coolant||intent==IaResponseLogic::Intent::Map||intent==IaResponseLogic::Intent::Advance))
        return heading+IaResponseLogic::metricAnswer(intent,m_naHistory.constLast().values,true);
    return m_naReport+QStringLiteral("\n\n")+IaMemsNa::measurementDetails(m_naEvidence,&m_naData);
}

void IaMemsService::checkPartialHistoryIdentity(const Mems16Na::SessionEvidence *evidence)
{
    if(!evidence)return;
    const auto &previous=m_partialHistoryEvidence;
    const bool different=(previous.hasIdentity()&&evidence->hasIdentity()&&previous.identity()!=evidence->identity())||
        (!previous.firmwareName().empty()&&!evidence->firmwareName().empty()&&previous.firmwareName()!=evidence->firmwareName());
    if(different){
        m_structuredHistory.clear();m_structuredLastNumericReceipt.clear();
        m_naHistory.clear();m_naHistoryProfile=nullptr;
        m_history.clear();m_engine.clearSamples();m_lastAnalysis=ExpertAnalysisResult();
        m_partialHistoryEvidence.reset();
    }
    // A missing D0/D1 is not a new identity. Retain the strongest evidence
    // observed during this transport session.
    if(evidence->hasIdentity()&&(!m_partialHistoryEvidence.hasIdentity()||
       !evidence->firmwareName().empty()))m_partialHistoryEvidence=*evidence;
}

void IaMemsService::clearPartialDiagnostic(bool retainHistory,const Mems16Na::SessionEvidence *next)
{
    if(retainHistory)checkPartialHistoryIdentity(next);
    const bool active=m_structuredFamily.endsWith(QStringLiteral("80/7D"));
    if(!retainHistory&&!m_partialHistoryFamily.isEmpty()){
        m_partialHistoryFamily.clear();m_partialHistoryEvidence.reset();
        m_structuredHistory.clear();m_structuredLastNumericReceipt.clear();
    }
    if(!active)return;
    m_ordinaryDtcAt=0;m_ordinaryDtcFamily.clear();
    m_structuredFamily.clear();m_structuredValues.clear();m_structuredReport.clear();
    m_structuredTimestamp=0;
    if(!retainHistory){
        m_history.clear();m_engine.clearSamples();m_lastAnalysis=ExpertAnalysisResult();
        m_context=ExpertContext();m_engine.setContext(m_context);
    }
    emit statusChanged();
}

QStringList IaMemsService::retainedPartialHistory() const
{
    if(m_partialHistoryFamily.isEmpty()||m_structuredHistory.isEmpty())return {};
    QStringList lines{m_partialHistoryFamily,I18n::text(29083).arg(m_structuredHistory.size()),
        IaResponseLogic::availabilityPrefix(false,QDateTime::fromMSecsSinceEpoch(
            m_structuredHistory.constLast().timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")))};
    lines<<IaMemsNa::supplementaryHistory(m_structuredHistory);
    return lines;
}

QStringList IaMemsService::retainedNaHistory() const
{
    if(!m_naHistoryProfile||m_naHistory.isEmpty())return {};
    QStringList lines{I18n::text(29049)+QStringLiteral(" : ")+QString::fromLatin1(m_naHistoryProfile->firmware),
        I18n::text(29083).arg(m_naHistory.size()),
        IaResponseLogic::availabilityPrefix(false,QDateTime::fromMSecsSinceEpoch(
            m_naHistory.constLast().timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")))};
    lines<<IaMemsNa::supplementaryHistory(m_naHistory);
    return lines;
}

void IaMemsService::setStructuredDiagnostic(const QString &family,const QVariantMap &received,const QString &report,
                                           const Mems16Na::SessionEvidence *ordinary)
{
    const bool partial=family==QStringLiteral("ROSCO 80/7D")||family==QStringLiteral("MEMS 1.9 80/7D");
    if(!partial&&family!=QStringLiteral("MEMS 2J")&&family!=QStringLiteral("MEMS 3"))return;
    const QVariantMap values=partial&&ordinary?IaMemsNa::partialObservationValues(received,*ordinary):received;
    clearNaDiagnostic(partial);
    if(m_structuredFamily!=family){
        const bool samePartial=partial&&m_partialHistoryFamily==family;
        if(!samePartial){
            m_structuredHistory.clear();m_structuredLastNumericReceipt.clear();
        }
        m_structuredValues.clear();m_structuredReport.clear();m_structuredTimestamp=0;
        // A change in length within the same ordinary transport is not a
        // new ECU session. Keep full and partial histories separate.
        if(!partial||(!m_partialHistoryFamily.isEmpty()&&!samePartial)||
           (!m_structuredFamily.isEmpty()&&!m_structuredFamily.endsWith(QStringLiteral("80/7D")))){
            m_history.clear();m_engine.clearSamples();m_lastAnalysis=ExpertAnalysisResult();
            m_naHistory.clear();m_naHistoryProfile=nullptr;
            m_partialHistoryEvidence.reset();
        }
        m_partialHistoryFamily=partial?family:QString();
        m_structuredFamily=family;
        ExpertContext context=partial?m_context:ExpertContext();
        if(partial&&family==QStringLiteral("MEMS 1.9 80/7D"))context.family=QStringLiteral("1.9");
        else if(!partial)context.family=family==QStringLiteral("MEMS 2J")?QStringLiteral("2J"):QStringLiteral("3");
        setContext(context);
    }
    if(partial)checkPartialHistoryIdentity(ordinary);
    const QVariantMap times=values.value(QStringLiteral("_received_at")).toMap();
    m_structuredValues=values;m_structuredReport=report;
    m_structuredTimestamp=MemsStructuredSample::latestEvidenceReceived(values);
    ExpertObservation sample;sample.timestampMs=0;
    for(auto it=values.cbegin();it!=values.cend();++it){
        if(it.key().startsWith(QLatin1Char('_')))continue;
        // Packet text and reception metadata are not physical measurements.
        if(!MemsStructuredSample::plotColumn(it.key().toStdString()))continue;
        const qint64 received=times.value(it.key()).toLongLong();
        if(!MemsStructuredSample::newReceipt(received,m_structuredLastNumericReceipt.value(it.key()).toLongLong()))continue;
        bool ok=false;const double value=it.value().toDouble(&ok);
        if(ok&&std::isfinite(value)){
            sample.values.insert(it.key(),value);
            sample.timestampMs=qMax(sample.timestampMs,received);
            m_structuredLastNumericReceipt.insert(it.key(),received);
        }
    }
    if(!sample.values.isEmpty()){
        m_structuredHistory.append(sample);
        if(m_structuredHistory.size()>kMaximumSamples)m_structuredHistory.removeFirst();
    }
}

QString IaMemsService::structuredAnswer(const QString &question) const
{
    if(m_structuredFamily.isEmpty()||IaMemsNa::otherRoute(question))return QString();
    const auto intent=IaResponseLogic::classify(question);
    const QString t=IaResponseLogic::normalize(question);
    const bool history=IaResponseLogic::hasAny(t,{"historique","history","historico","verlauf","evolution","tendance","trend"});
    const bool general=IaResponseLogic::hasAny(t,{"valeur","mesure","actuel","diagnostic","panne","defaut","fault","measurement","values"});
    if(intent==IaResponseLogic::Intent::Captures)return QString();
    if(!IaMemsConversationRouting::structuredGenerationCompatible(question,m_structuredFamily))
        return QString();
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    const bool live=m_connected&&!m_injectionActive&&MemsStructuredSample::fresh(m_structuredTimestamp,now);
    const QString stamp=m_structuredTimestamp>0?QDateTime::fromMSecsSinceEpoch(m_structuredTimestamp).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")):I18n::text(29048);
    const QString heading=m_structuredFamily+QStringLiteral(" — ")+IaResponseLogic::availabilityPrefix(live,stamp);
    QStringList lines{heading};
    struct Field {const char *key;int label;const char *unit;int decimals;};
    const Field fields[]={
        {"rpm",29120,"tr/min",0},{"coolant_c",29121,"°C",1},{"intake_c",29122,"°C",1},
        {"oil_c",29123,"°C",1},{"map_kpa",29124,"kPa",2},{"battery_v",29126,"V",2},
        {"throttle_deg",29125,"°",2},{"throttle_mv",29151,"mV",0},
        {"lambda_feedback_percent",29127,"%",2},{"lambda_mv",29152,"mV",0},
        {"lambda_o2_raw",29128,"",0},{"coil1_raw",29135,"",0},{"coil2_raw",29136,"",0},
        {"coil1_us",29153,"µs",0},{"coil2_us",29154,"µs",0},
        {"idle_steps",29130,"",1},{"idle_target_rpm",29131,"tr/min",0},
        {"rpm_error",29133,"tr/min",0},{"closed_loop",29146,"0/1",0},
        {"fuel_raw",29129,"",0},{"idle_offset_raw10",29132,"",1},{"speed_raw",29134,"",0},
        {"injector1_raw",29137,"",0},{"injector2_raw",29138,"",0},
        {"injector3_raw",29139,"",0},{"injector4_raw",29140,"",0},
        {"ignition_on",29141,"0/1",0},{"throttle_closed",29142,"0/1",0},
        {"ac_requested",29143,"0/1",0},{"primary_sync",29144,"0/1",0},
        {"secondary_sync",29145,"0/1",0},{"cam_raw",29147,"",0},
        {"rpm_deviation_raw",29155,"",0},
        {"ignition_advance_deg",6621,"°",1},{"ignition_adjustment_deg",6643,"°",1},
        {"ambient_c",29046,"°C",0},{"fuel_c",29047,"°C",0},
        {"idle_amplitude_rpm",29056,"RPM",0},{"idle_signed_rpm",29024,"RPM",0},
        {"idle_hot_steps",29025,"",0},{"learn_voltage_v",29026,"V",1},
        {"throttle_voltage_v",29027,"V",2},{"injection_time_us",29029,"µs",0},
        {"idle_base_steps",29030,"",0},{"idle_error_rpm",29031,"RPM",0},
        {"learn_count",29033,"",0},{"throttle_angle_deg",6627,"°",1},
        {"tps_ref1_tps",29032,"TPS",2},{"tps_ref2_tps",29032,"TPS",2},
        {"tps_ref3_tps",29032,"TPS",2},{"tps_ref4_tps",29032,"TPS",2}};
    const auto fieldLabel=[](const Field &field){
        QString label=I18n::text(field.label);
        if(field.label==29032)label=label.arg(QString::fromLatin1(field.key).mid(7,1));
        return label;
    };
    const bool structuredProtocol=m_structuredFamily==QStringLiteral("MEMS 2J")||m_structuredFamily==QStringLiteral("MEMS 3");
    const QString packetId=structuredProtocol?IaResponseLogic::structuredPacketId(question):QString();
    if(!packetId.isEmpty()){
        const auto packets=m_structuredValues.value(QStringLiteral("_measurement_packets")).toMap();
        const auto times=m_structuredValues.value(QStringLiteral("_measurement_packets_at")).toMap();
        const qint64 ms=times.value(packetId).toLongLong();
        if(!packets.contains(packetId)||ms<=0)return heading+QStringLiteral("\n")+I18n::text(29048);
        const QString packetStamp=QDateTime::fromMSecsSinceEpoch(ms).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
        return heading+QStringLiteral("\n")+I18n::text(29062).arg(QStringLiteral("61/")+packetId)+QStringLiteral(" : ")+
            QString::fromLatin1(packets.value(packetId).toByteArray().toHex(' ').toUpper())+QStringLiteral(" — ")+
            IaResponseLogic::availabilityPrefix(m_connected&&!m_injectionActive&&MemsStructuredSample::fresh(ms,now),packetStamp);
    }
    const bool dtcRequest=structuredProtocol&&t.contains(QRegularExpression(QStringLiteral("\\bdtc\\b")));
    if(dtcRequest&&!history&&!m_structuredReport.isEmpty())return heading+QStringLiteral("\n")+m_structuredReport;
    // Keep targeted questions about oil, air, cam, injector and other
    // existing fields on the measurement route, not documentary fallback.
    bool named=false;
    for(const auto &field:fields)
        if(IaResponseLogic::structuredFieldMentioned(question,QString::fromLatin1(field.key),fieldLabel(field)))named=true;
    for(auto it=m_structuredValues.cbegin();it!=m_structuredValues.cend();++it)
        if(IaMemsNa::structuredExtraField(it.key(),it.value(),MemsStructuredSample::receivedAt(m_structuredValues,it.key()))&&
           IaResponseLogic::structuredFieldMentioned(question,it.key(),QString()))named=true;
    if(!named&&!history&&!general&&!dtcRequest&&intent==IaResponseLogic::Intent::None)return QString();
    const bool targeted=named&&!history&&intent==IaResponseLogic::Intent::None;
    auto append=[&](const Field &field){
        const QString key=QString::fromLatin1(field.key);
        if(!m_structuredValues.contains(key))return;
        bool ok=false;const double value=m_structuredValues.value(key).toDouble(&ok);
        if(!ok||!std::isfinite(value))return;
        const QString unit=QString::fromUtf8(field.unit);
        QString line=fieldLabel(field)+QStringLiteral(" : ")+QString::number(value,'f',field.decimals);
        if(!unit.isEmpty())line+=QStringLiteral(" ")+unit;
        const qint64 ms=MemsStructuredSample::receivedAt(m_structuredValues,key);
        const bool current=m_connected&&!m_injectionActive&&MemsStructuredSample::fresh(ms,now);
        const QString fieldStamp=ms>0?QDateTime::fromMSecsSinceEpoch(ms).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")):I18n::text(29048);
        line+=QStringLiteral(" — ")+IaResponseLogic::availabilityPrefix(current,fieldStamp);
        if(current)line+=QStringLiteral(" — ")+fieldStamp;
        if(history)line+=IaMemsNa::structuredHistorySuffix(m_structuredHistory,key,field.decimals);
        lines<<line;
    };
    using Intent=IaResponseLogic::Intent;
    for(const auto &field:fields){
        const QString key=QString::fromLatin1(field.key);
        if(IaResponseLogic::structuredFieldMentioned(question,key,fieldLabel(field))||
           (!targeted&&IaResponseLogic::structuredFieldSelected(intent,key,history)))append(field);
    }
    {
        for(auto it=m_structuredValues.cbegin();it!=m_structuredValues.cend();++it){
            if(!IaMemsNa::structuredExtraField(it.key(),it.value(),MemsStructuredSample::receivedAt(m_structuredValues,it.key())))continue;
            if(!IaResponseLogic::structuredFieldMentioned(question,it.key(),QString())&&
               (targeted||!IaResponseLogic::structuredFieldSelected(intent,it.key(),history)))continue;
            bool listed=false;for(const auto &field:fields)if(it.key()==QString::fromLatin1(field.key)){listed=true;break;}
            if(listed)continue;
            const qint64 ms=MemsStructuredSample::receivedAt(m_structuredValues,it.key());
            const QString fieldStamp=ms>0?QDateTime::fromMSecsSinceEpoch(ms).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")):I18n::text(29048);
            QString line=it.key()+QStringLiteral(" : ")+it.value().toString()+QStringLiteral(" — ")+
                IaResponseLogic::availabilityPrefix(m_connected&&!m_injectionActive&&MemsStructuredSample::fresh(ms,now),fieldStamp);
            if(history)line+=IaMemsNa::structuredHistorySuffix(m_structuredHistory,it.key(),-1);
            lines<<line;
        }
    }
    if(history){
        // A shorter subsequent packet may omit a previously received field.
        // Keep its historical series without manufacturing a new measurement.
        const QStringList retained=m_structuredLastNumericReceipt.keys();
        for(const QString &key:retained){
            if(m_structuredValues.contains(key))continue;
            const auto suffix=IaMemsNa::structuredHistorySuffix(m_structuredHistory,key,-1);
            if(suffix.isEmpty())continue;
            const qint64 ms=m_structuredLastNumericReceipt.value(key).toLongLong();
            if(ms<=0)continue;
            QString label=key;
            for(const auto &field:fields)if(key==QString::fromLatin1(field.key)){label=fieldLabel(field);break;}
            lines<<label+QStringLiteral(" — ")+IaResponseLogic::availabilityPrefix(false,
                QDateTime::fromMSecsSinceEpoch(ms).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")))+suffix;
        }
    }
    if((intent==Intent::Diagnostic||(dtcRequest&&history))&&!m_structuredReport.isEmpty()){
        // Preserve the established diagnostic report, but do not discard
        // explicitly requested fields or historical series already assembled.
        if(!named&&!history)return heading+QStringLiteral("\n")+m_structuredReport;
        lines.insert(1,m_structuredReport);
    }
    if(history&&!m_partialHistoryFamily.isEmpty()){
        if(!m_history.isEmpty())lines<<historyAnswer(false);
        lines<<retainedNaHistory();
    }
    if(lines.size()==1)lines<<I18n::text(29000);
    if(intent==Intent::Dwell||intent==Intent::Lambda||intent==Intent::Idle)lines<<I18n::text(29054);
    return lines.join(QLatin1Char('\n'));
}

void IaMemsService::addInjectionObservation(double finalMs,double baseMs,double transientMs,quint8 counter)
{
    ExpertObservation sample;
    sample.timestampMs=QDateTime::currentMSecsSinceEpoch();
    sample.values.insert(QStringLiteral("injection_final_ms"),finalMs);
    sample.values.insert(QStringLiteral("injection_base_ms"),baseMs);
    sample.values.insert(QStringLiteral("injection_transient_ms"),transientMs);
    sample.values.insert(QStringLiteral("injection_transient_state"),counter);
    m_injectionHistory.append(sample);
    if(m_injectionHistory.size()>kMaximumSamples)m_injectionHistory.removeFirst();
}

QString IaMemsService::injectionAnswer(const QString &question) const
{
    using namespace IaResponseLogic;
    if(IaMemsConversationRouting::isDocumentationQuestion(question)||IaMemsNa::otherRoute(question))return QString();
    // An explicit different/multiple generation request cannot be answered
    // using this ECU's RAM sample. A decimal value is not a family request.
    const auto requested=IaMemsConversationRouting::liveGenerations(question);
    if(requested.size()>1||requested.contains(QStringLiteral("2J"))||requested.contains(QStringLiteral("3"))||
       (!m_context.family.isEmpty()&&!IaMemsConversationRouting::liveGenerationCompatible(question,{m_context.family.toUpper()})))return QString();
    const QString t=normalize(question);
    const bool injection=hasAny(t,{"injection","inyeccion","einspritz","iniezion","injecao"});
    if(!hasAny(t,{"mode 4","mode4"})&&
       !(injection&&hasAny(t,{"final","base","transitoire","transient","transitorio","transitoria","endzeit","einspritzzeit"})))return QString();
    if(hasAny(t,{"apprentissage","learning","reglage","adjustment"}))return QString();
    if(m_injectionHistory.isEmpty())return I18n::text(29000);
    const auto &last=m_injectionHistory.constLast();
    // Mode 4 has its own sampling clock; never present a saved RAM sample as a normal live frame.
    const qint64 age=QDateTime::currentMSecsSinceEpoch()-last.timestampMs;
    QStringList lines{QStringLiteral("Mode 4 — ")+availabilityPrefix(m_connected&&m_injectionActive&&age>=0&&age<=3000,
        QDateTime::fromMSecsSinceEpoch(last.timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")))};
    const struct {const char *key;int label;} fields[]={{"injection_final_ms",7901},{"injection_base_ms",7902},
        {"injection_transient_ms",7903},{"injection_transient_state",7904}};
    const bool history=hasAny(t,{"historique","history","historico","verlauf","evolution","trend","tendance"});
    for(const auto &field:fields){
        const QString key=QString::fromLatin1(field.key);
        const double v=last.values.value(key);
        QString line=I18n::text(field.label)+QStringLiteral(" : ")+QString::number(v,'f',field.label==7904?0:3);
        if(history){
            double lo=v,hi=v;
            for(const auto &s:m_injectionHistory){lo=qMin(lo,s.values.value(key));hi=qMax(hi,s.values.value(key));}
            line+=QStringLiteral(" (min %1 / max %2)").arg(lo,0,'f',3).arg(hi,0,'f',3);
        }
        lines<<line;
    }
    return lines.join(QLatin1Char('\n'));
}

void IaMemsService::addObservation(const ExpertObservation &observation)
{
    if(m_naEvidence.identifiedProfile())return;
    if (observation.timestampMs > 0)
        IaResponseLogic::noteMeasurementTimestamp(observation.timestampMs);

    m_history.append(observation);
    if (m_history.size() > kMaximumSamples)
        m_history.removeFirst();

    if (m_engine.sampleCount() >= kMaximumSamples) {
        m_engine.clearSamples();
        for (const ExpertObservation &sample : m_history)
            m_engine.addSample(sample);
    } else {
        m_engine.addSample(observation);
    }
}

void IaMemsService::ask(const QString &question)
{
    const QString trimmed = question.trimmed();
    if (trimmed.isEmpty())
        return;

    const QString injection=injectionAnswer(trimmed);
    const QString named=injection.isEmpty()?namedReceivedAnswer(trimmed):QString();
    const QString na=injection.isEmpty()&&named.isEmpty()&&!IaMemsConversationRouting::isDocumentationQuestion(trimmed)?naAnswer(trimmed):QString();
    QString direct=!injection.isEmpty()?injection:!named.isEmpty()?named:na.isEmpty()?structuredAnswer(trimmed):na;
    if(direct.isEmpty())direct=ordinaryHistoryRoute(trimmed);
    if(!direct.isEmpty()){
        m_pendingGrounding.clear();
        emit responseReady(direct);emit statusChanged();return;
    }
    updateContextFromQuestion(trimmed);
    m_pendingGrounding = groundingFor(trimmed);

    if (m_localAi && m_localAi->isReady()) {
        m_localAi->ask(trimmed, m_pendingGrounding);
        emit statusChanged();
        return;
    }

    const QString fallback = m_pendingGrounding.trimmed().isEmpty()
        ? QStringLiteral("L'IA locale n'est pas encore prête.")
        : m_pendingGrounding;
    m_pendingGrounding.clear();
    emit responseReady(fallback);
    emit statusChanged();
}

void IaMemsService::clearConversation()
{
    if (m_localAi)
        m_localAi->clearConversation();
}

bool IaMemsService::localAiReady() const
{
    return m_localAi && m_localAi->isReady();
}

QString IaMemsService::statusText() const
{
    QStringList parts;
    if (m_knowledgeReady)
        parts << I18n::text(16600);
    else if (m_knowledgeAttempted)
        parts << I18n::text(16601);
    else
        parts << I18n::text(16602);

    if (!m_context.family.isEmpty())
        parts << QStringLiteral("MEMS %1").arg(m_context.family);
    if (!m_context.firmware.isEmpty())
        parts << m_context.firmware;
    if (m_localAi)
        parts << m_localAi->statusText();

    return parts.join(QStringLiteral("  •  "));
}

QString IaMemsService::lastError() const
{
    QStringList errors;
    if (!m_knowledgeError.trimmed().isEmpty())
        errors << m_knowledgeError.trimmed();
    if (m_localAi && !m_localAi->lastError().trimmed().isEmpty())
        errors << m_localAi->lastError().trimmed();
    return errors.join(QStringLiteral(" | "));
}

ExpertContext IaMemsService::questionContext(const QString &question) const
{
    ExpertContext context=m_context;
    const QString text = normalized(question);
    const bool versionContext = containsAny(text, {
        QStringLiteral("mems"), QStringLiteral("ecu"), QStringLiteral("obd"), QStringLiteral("rosco")
    });
    if (versionContext && text.contains(QStringLiteral("1.2")))
        context.family = QStringLiteral("1.2");
    else if (versionContext && text.contains(QStringLiteral("1.3")))
        context.family = QStringLiteral("1.3");
    else if (versionContext && text.contains(QStringLiteral("1.6")))
        context.family = QStringLiteral("1.6");
    else if (versionContext && text.contains(QStringLiteral("1.9")))
        context.family = QStringLiteral("1.9");

    const QString structured=IaMemsConversationRouting::requestedStructuredGeneration(question);
    if(!structured.isEmpty())context.family=structured;
    // Keep documentary lookup as before. Do not select an arbitrary first
    // family or mistake a numerical reading for an identity in live queries.
    if(!IaMemsConversationRouting::isDocumentationQuestion(question)){
        const auto requested=IaMemsConversationRouting::liveGenerations(question);
        context.family=requested.size()==1?requested.constFirst():requested.isEmpty()?m_context.family:QString();
    }
    if(context.family!=m_context.family)context.firmware.clear();

    static const QRegularExpression firmwareRx(QStringLiteral("\\b([A-Z]{4,}[A-Z0-9]*[0-9]{3,})\\b"));
    QRegularExpressionMatchIterator iterator = firmwareRx.globalMatch(question.toUpper());
    while (iterator.hasNext()) {
        const QString candidate = iterator.next().captured(1);
        if (!candidate.startsWith(QStringLiteral("MNE")) && !candidate.startsWith(QStringLiteral("MKC"))) {
            context.firmware = candidate;
            break;
        }
    }

    return context;
}

void IaMemsService::updateContextFromQuestion(const QString &question)
{
    // A documentary question cannot relabel acquired ECU observations.
    if(m_connected||!m_history.isEmpty()||!m_structuredHistory.isEmpty()||
       !m_naHistory.isEmpty()||!m_injectionHistory.isEmpty())return;
    m_context=questionContext(question);
    m_engine.setContext(m_context);
    emit statusChanged();
}

QString IaMemsService::groundingFor(const QString &question)
{
    const QString text = normalized(question);

    if (containsAny(text, {QStringLiteral("bonjour"), QStringLiteral("bonsoir"),
                           QStringLiteral("salut"), QStringLiteral("hello")}))
        return QStringLiteral(
            "Bonjour. Je suis IA MEMS. Je peux répondre à vos questions sur ECU MEMS Manager, les systèmes MEMS et les mesures de l'ECU connecté.");

    if (containsAny(text, {QStringLiteral("faute"), QStringLiteral("fautes"),
                           QStringLiteral("orthographe"), QStringLiteral("mal ecrit"),
                           QStringLiteral("erreur de frappe")}))
        return QStringLiteral(
            "Les fautes d'orthographe ou de frappe ne sont pas un problème si le sens reste compréhensible. Une précision ne doit être demandée que si l'ambiguïté change réellement la réponse.");

    const QString software = softwareAnswer(question);
    if (!software.isEmpty())
        return software;
    if(!IaMemsConversationRouting::isDocumentationQuestion(question)){
        const QString injection=injectionAnswer(question);
        if(!injection.isEmpty())return injection;
        const QString na=naAnswer(question);
        if(!na.isEmpty())return na;
        const QString structured=structuredAnswer(question);
        if(!structured.isEmpty())return structured;
    }

    if (containsAny(text, {QStringLiteral("aide"), QStringLiteral("que peux tu"),
                           QStringLiteral("que peux-tu"), QStringLiteral("comment te parler")}))
        return helpAnswer();

    if (IaMemsConversationRouting::isDocumentationQuestion(question)) {
        if (IaMemsConversationRouting::isReferenceSheetRequest(question)) {
            const QString generation = IaMemsConversationRouting::requestedGeneration(question);
            return QStringLiteral("La fiche XML MEMS %1 est disponible dans le package local. Utilisez le bouton proposé pour l'ouvrir.")
                .arg(generation);
        }
        const QString documentaryKnowledge = knowledgeAnswer(question);
        if (!documentaryKnowledge.isEmpty())
            return documentaryKnowledge;
        return QStringLiteral("Je n\'ai pas trouvé de donnée documentaire vérifiée correspondant exactement à cette demande. Je peux préciser la recherche si vous me donnez le véhicule, la génération MEMS ou la variante SPi/MPi lorsqu\'elle est pertinente.");
    }

    const IaResponseLogic::Intent intent = IaResponseLogic::classify(question);
    if (intent == IaResponseLogic::Intent::Captures)
        return IaResponseLogic::capturesAnswer();
    const auto requested=IaMemsConversationRouting::liveGenerations(question);
    if(requested.size()>1||(!m_context.family.isEmpty()&&
       !IaMemsConversationRouting::liveGenerationCompatible(question,{m_context.family.toUpper()}))){
        const QString documentaryKnowledge=knowledgeAnswer(question);
        return documentaryKnowledge.isEmpty()?I18n::text(29000):documentaryKnowledge;
    }
    const qint64 age=m_history.isEmpty()?-1:QDateTime::currentMSecsSinceEpoch()-m_history.constLast().timestampMs;
    const bool fresh=m_connected&&!m_injectionActive&&m_structuredFamily.isEmpty()&&age>=0&&age<=3000;
    // Do not let the general metric classifier replace an explicit history
    // request with one current reading.
    if(IaMemsNa::historyRequested(question))return historyAnswer();
    if (intent == IaResponseLogic::Intent::EngineState)
        return IaResponseLogic::engineStateAnswer(m_history.isEmpty() ? QHash<QString, double>() : m_history.constLast().values,
                                                  fresh);
    if (intent == IaResponseLogic::Intent::Diagnostic){
        if(m_connected&&!m_injectionActive&&!m_ordinaryReport.isEmpty()&&MemsStructuredSample::fresh(m_ordinaryReportAt,QDateTime::currentMSecsSinceEpoch()))
            return m_ordinaryReport;
        return IaResponseLogic::diagnosticAnswer(m_history.isEmpty() ? QHash<QString, double>() : m_history.constLast().values,
                                                 fresh);
    }
    if (intent != IaResponseLogic::Intent::None)
        return IaResponseLogic::metricAnswer(intent,
                                             m_history.isEmpty() ? QHash<QString, double>() : m_history.constLast().values,
                                             fresh);

    if (containsAny(text, {QStringLiteral("historique"), QStringLiteral("evolution"),
                           QStringLiteral("tendance"), QStringLiteral("oscill"),
                           QStringLiteral("depuis")}))
        return historyAnswer();

    if (containsAny(text, {QStringLiteral("anormal"), QStringLiteral("normal"),
                           QStringLiteral("normale"), QStringLiteral("diagnostic"),
                           QStringLiteral("panne"), QStringLiteral("probleme"),
                           QStringLiteral("cause"), QStringLiteral("hypothese")}))
        return analysisAnswer();

    if (containsAny(text, {QStringLiteral("valeur"), QStringLiteral("mesure"),
                           QStringLiteral("actuel"), QStringLiteral("actuelle")}))
        return currentValuesAnswer();

    const QString knowledge = knowledgeAnswer(question);
    if (!knowledge.isEmpty())
        return knowledge;

    return QStringLiteral(
        "Je n'ai pas assez d'éléments pour relier cette question à une mesure ou à un fait MEMS précis.");
}

QString IaMemsService::softwareAnswer(const QString &question) const
{
    const QString text = normalized(question);
    const bool softwareIntent = containsAny(text, {
        QStringLiteral("onglet"), QStringLiteral("cadran"), QStringLiteral("mems manager"),
        QStringLiteral("logiciel"), QStringLiteral("programme"),
        QStringLiteral("a quoi sert"), QStringLiteral("comment fonctionne"),
        QStringLiteral("c'est quoi"), QStringLiteral("c est quoi")
    });
    if (!softwareIntent)
        return QString();

    if (containsAny(text, {QStringLiteral("que peut faire"), QStringLiteral("que peux faire"),
                           QStringLiteral("fonctionnalite"), QStringLiteral("possibilites")}))
        return QStringLiteral(
            "ECU MEMS Manager dialogue avec les ECU Rover/Mini MEMS pris en charge, affiche les mesures en direct, lit les défauts, exécute les tests et réglages supportés, analyse les journaux CSV/TXT, consulte la base technique, expose les fonctions ROSCO, suit l'injection lorsque ce mode est disponible et fournit IA MEMS pour expliquer les mesures, l'historique et les hypothèses diagnostiques.");

    if (containsAny(text, {QStringLiteral("qui a concu"), QStringLiteral("qui a cree"),
                           QStringLiteral("auteur"), QStringLiteral("developpe par")}))
        return QStringLiteral(
            "ECU MEMS Manager a été conçu et développé par Claude Lespagnol. Les sources comme Andrew Revill ou RoverMEMS sont des références techniques intégrées au projet, pas les concepteurs de MEMS Manager.");

    if (text.contains(QStringLiteral("apercu")) && text.contains(QStringLiteral("cadran")))
        return QStringLiteral(
            "L'onglet Aperçu contient 11 cadrans : régime moteur, température du liquide, MAP, position papillon, tension batterie, correction court terme, tension lambda, temps d'injection, température d'air, position de ralenti/IAC et avance à l'allumage. Un indicateur d'état système complète ces cadrans.");

    if (text.contains(QStringLiteral("cadran"))
        && !containsAny(text, {QStringLiteral("valeur"), QStringLiteral("mesure"),
                               QStringLiteral("actuel"), QStringLiteral("actuelle")})) {
        if (containsAny(text, {QStringLiteral("rpm"), QStringLiteral("regime"), QStringLiteral("tr/min")}))
            return QStringLiteral("Le cadran Régime affiche la vitesse de rotation du moteur en tr/min (RPM).");
        if (containsAny(text, {QStringLiteral("map"), QStringLiteral("pression collecteur")}))
            return QStringLiteral("Le cadran MAP affiche la pression absolue du collecteur d'admission en kPa.");
        if (containsAny(text, {QStringLiteral("temperature liquide"), QStringLiteral("liquide refroidissement")}))
            return QStringLiteral("Le cadran Température liquide affiche la température du liquide de refroidissement en °C.");
        if (containsAny(text, {QStringLiteral("papillon"), QStringLiteral("tps")}))
            return QStringLiteral("Le cadran Papillon affiche la position du papillon en pourcentage.");
        if (text.contains(QStringLiteral("batterie")))
            return QStringLiteral("Le cadran Batterie affiche la tension d'alimentation en volts.");
        if (text.contains(QStringLiteral("lambda")))
            return QStringLiteral("Le cadran Lambda affiche la tension de la sonde lambda en mV.");
        if (text.contains(QStringLiteral("injection")))
            return QStringLiteral("Le cadran Temps d'injection affiche la durée d'injection disponible dans le mode d'acquisition prévu.");
        if (containsAny(text, {QStringLiteral("temperature air"), QStringLiteral("iat")}))
            return QStringLiteral("Le cadran Température d'air affiche la température d'air d'admission en °C.");
        if (containsAny(text, {QStringLiteral("ralenti"), QStringLiteral("iac")}))
            return QStringLiteral("Le cadran Position de ralenti affiche la position de commande IAC disponible.");
        if (containsAny(text, {QStringLiteral("avance"), QStringLiteral("allumage")}))
            return QStringLiteral("Le cadran Avance affiche l'avance à l'allumage en degrés.");
    }

    if (text.contains(QStringLiteral("analyse")))
        return QStringLiteral("L'onglet Analyse étudie les journaux de diagnostic CSV/TXT et permet de visualiser l'évolution des canaux de mesure.");
    if (text.contains(QStringLiteral("apercu")))
        return QStringLiteral("L'onglet Aperçu présente les principales mesures ECU en direct sous forme de cadrans et d'indicateurs.");
    if (text.contains(QStringLiteral("injection")))
        return QStringLiteral("L'onglet Injection affiche les mesures d'injection acquises par le mode prévu pour cela. IA MEMS n'active aucun mode de polling de son propre chef.");
    if (text.contains(QStringLiteral("reglage")))
        return QStringLiteral("L'onglet Réglages contient les ajustements de service supportés par l'ECU. Ces fonctions peuvent modifier réellement le comportement de l'ECU.");
    if (text.contains(QStringLiteral("actionneur")))
        return QStringLiteral("L'onglet Actionneurs exécute les tests d'actionneurs supportés. Ces commandes peuvent actionner réellement des organes du véhicule.");
    if (text.contains(QStringLiteral("erreur")) || text.contains(QStringLiteral("defaut")))
        return QStringLiteral("L'onglet Erreurs affiche les défauts et états associés renvoyés par l'ECU.");
    if (text.contains(QStringLiteral("diagnostic automatique")) || text.contains(QStringLiteral("diagnostique automatique")))
        return QStringLiteral("L'onglet Diagnostic automatique vérifie les mesures ECU courantes et signale les anomalies ou points à surveiller.");
    if (text.contains(QStringLiteral("toutes les mesures")))
        return QStringLiteral("L'onglet Toutes les mesures rassemble les paramètres décodés dans une vue détaillée.");
    if (text.contains(QStringLiteral("rosco")))
        return QStringLiteral("L'onglet ECU/ROSCO expose les fonctions de session et de diagnostic ROSCO prises en charge. Les fonctions dangereuses ou non validées restent bloquées.");
    if (text.contains(QStringLiteral("toutes les donnees")))
        return QStringLiteral("L'onglet Toutes les données présente les champs MEMS bruts et décodés.");
    if (text.contains(QStringLiteral("base")) && text.contains(QStringLiteral("donnee")))
        return QStringLiteral("L'onglet Base de données donne accès à la documentation et aux données techniques intégrées à MEMS Manager. IA MEMS utilise la base experte préconstruite en lecture seule.");
    if (text.contains(QStringLiteral("ia mems")) || text == QStringLiteral("ia"))
        return QStringLiteral("IA MEMS combine les mesures ECU déjà acquises, leur historique, le moteur expert, la base de connaissances et Qwen local. Le modèle n'a aucun accès aux commandes d'écriture ECU.");

    return QString();
}

QString IaMemsService::namedReceivedAnswer(const QString &question) const
{
    if(!m_structuredFamily.isEmpty()||IaMemsNa::otherRoute(question)||IaMemsNa::historyRequested(question)||
       IaMemsConversationRouting::isDocumentationQuestion(question))return QString();
    const bool na=m_naEvidence.identifiedProfile()!=nullptr;
    const auto &history=na?m_naHistory:m_history;
    if(history.isEmpty())return QString();
    const QString family=na?QStringLiteral("1.6"):m_context.family.toUpper();
    if(!IaMemsConversationRouting::liveGenerationCompatible(question,{family}))return QString();
    const auto *requested=IaMemsNa::requestedProfile(question);
    if(requested&&m_context.firmware.compare(QString::fromLatin1(requested->firmware),Qt::CaseInsensitive)!=0)
        return QString();
    const auto explicitContext=questionContext(question);
    if(!explicitContext.firmware.isEmpty()&&explicitContext.firmware.compare(m_context.firmware,Qt::CaseInsensitive)!=0)
        return QString();
    const auto &sample=history.constLast();
    if(sample.timestampMs<=0)return QString();
    const QStringList lines=IaMemsNa::receivedFieldLines(sample,question);
    if(lines.isEmpty()){
        // Preserve the established metric, DTC and workshop routes. A clear
        // request for current ECU values must not be diverted to document search.
        if(na||IaResponseLogic::classify(question)!=IaResponseLogic::Intent::None||
           IaMemsNa::requestedDtc(question)>=0||IaMemsNa::asksInjectionCorrection(question))return QString();
        const QString text=IaResponseLogic::normalize(question);
        if(IaResponseLogic::isMetricDefinitionQuestion(text))return QString();
        if(IaResponseLogic::hasAny(text,{"valeurs ecu","mesures ecu","valeurs actuelles","mesures actuelles",
            "current values","current measurements","ecu measurements","valores actuales","medidas actuales",
            "valores atuais","misure attuali","valori attuali","aktuelle messwerte"}))
            return currentValuesAnswer();
        return QString();
    }
    // "RPM" is also the ordinary natural-language metric name. Preserve
    // that original answer when it is the only requested channel.
    if(lines.size()==1&&IaResponseLogic::classify(question)==IaResponseLogic::Intent::Rpm&&
       IaResponseLogic::structuredFieldMentioned(question,QStringLiteral("rpm"),QString()))
        return QString();
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    const QString stamp=QDateTime::fromMSecsSinceEpoch(sample.timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
    const bool fresh=m_connected&&!m_injectionActive&&MemsStructuredSample::fresh(sample.timestampMs,now);
    return IaResponseLogic::availabilityPrefix(fresh,stamp)+QStringLiteral("\n")+lines.join(QLatin1Char('\n'));
}

QString IaMemsService::currentValuesAnswer() const
{
    if (m_history.isEmpty()) {
        if(!m_injectionHistory.isEmpty())return injectionAnswer(QStringLiteral("Mode 4"));
        return QStringLiteral("Je n'ai encore reçu aucune mesure ECU.");
    }

    const QHash<QString, double> &v = m_history.constLast().values;
    const auto value=[&v](const QString &key,int decimals){
        return v.contains(key)?number(v.value(key),decimals):I18n::text(29000);
    };
    QStringList lines;
    const qint64 age=QDateTime::currentMSecsSinceEpoch()-m_history.constLast().timestampMs;
    lines << IaResponseLogic::availabilityPrefix(m_connected&&!m_injectionActive&&m_structuredFamily.isEmpty()&&age>=0&&age<=3000,
        QDateTime::fromMSecsSinceEpoch(m_history.constLast().timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")))+QStringLiteral(" :")
          << QStringLiteral("• Régime : %1 tr/min").arg(value(QStringLiteral("rpm"), 0))
          << QStringLiteral("• Température liquide : %1 °C").arg(value(QStringLiteral("coolant_c"), 0))
          << QStringLiteral("• MAP : %1 kPa").arg(value(QStringLiteral("map_kpa"), 0))
          << QStringLiteral("• Batterie : %1 V").arg(value(QStringLiteral("battery_v"), 1))
          << QStringLiteral("• Lambda : %1 mV").arg(value(QStringLiteral("lambda_mv"), 0))
          << QStringLiteral("• Avance : %1°").arg(value(QStringLiteral("ignition_advance_deg"), 1))
          << QStringLiteral("• Dwell bobine : %1 ms").arg(value(QStringLiteral("coil_time_ms"), 3));
    lines<<IaMemsNa::receivedFieldLines(m_history.constLast(),QString(),
        {QStringLiteral("rpm"),QStringLiteral("coolant_c"),QStringLiteral("map_kpa"),
         QStringLiteral("battery_v"),QStringLiteral("lambda_mv"),QStringLiteral("ignition_advance_deg"),
         QStringLiteral("coil_time_ms")});
    if(!m_injectionHistory.isEmpty()){
        const auto &injection=m_injectionHistory.constLast();
        lines<<QStringLiteral("• ")+I18n::text(7901)+QStringLiteral(" : ")+
            number(injection.values.value(QStringLiteral("injection_final_ms")),3)+QStringLiteral(" — ")+
            QDateTime::fromMSecsSinceEpoch(injection.timestampMs).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
    }
    return lines.join(QLatin1Char('\n'));
}

QString IaMemsService::ordinaryHistoryRoute(const QString &question) const
{
    // An explicit history request with received samples must not be sent
    // through documentary search or model rewriting first.
    if((m_history.isEmpty()&&m_structuredHistory.isEmpty()&&m_naHistory.isEmpty())||!IaMemsNa::historyRequested(question)||
       IaMemsNa::otherRoute(question)||IaMemsConversationRouting::isDocumentationQuestion(question))return QString();
    const auto requested=IaMemsNa::requestedProfile(question);
    if(requested&&m_context.firmware.compare(QString::fromLatin1(requested->firmware),Qt::CaseInsensitive)!=0)
        return QString();
    if(!IaMemsConversationRouting::liveGenerationCompatible(question,{m_context.family.toUpper()})&&
       (m_partialHistoryFamily.isEmpty()||
        !IaMemsConversationRouting::structuredGenerationCompatible(question,m_partialHistoryFamily)))
        return QString();
    return historyAnswer();
}

QString IaMemsService::historyAnswer(bool includePartial) const
{
    if (m_history.isEmpty()){
        QStringList retained;
        if(includePartial){retained<<retainedPartialHistory();retained<<retainedNaHistory();}
        return retained.isEmpty()?QStringLiteral("Je n'ai pas encore assez d'historique pour décrire une évolution."):
            retained.join(QLatin1Char('\n'));
    }

    const ExpertAnalysisResult analysis = m_engine.analyze();
    const qint64 elapsedMs = m_history.constLast().timestampMs - m_history.constFirst().timestampMs;
    QStringList lines;
    if(m_history.size()==1)
        lines<<QStringLiteral("Je n'ai pas encore assez d'historique pour décrire une évolution.");
    lines << QStringLiteral("Historique analysé : %1 échantillons sur environ %2 s.")
             .arg(m_history.size())
             .arg(number(elapsedMs / 1000.0, 0));

    const struct Metric { const char *key; const char *label; const char *unit; int decimals; } metrics[] = {
        {"rpm", "Régime", "tr/min", 0},
        {"map_kpa", "MAP", "kPa", 1},
        {"coolant_c", "Température liquide", "°C", 1},
        {"battery_v", "Batterie", "V", 2},
        {"lambda_mv", "Lambda", "mV", 0},
        {"ignition_advance_deg", "Avance", "°", 1},
        {"coil_time_ms", "Dwell bobine", "ms", 3}
    };

    for (const Metric &metric : metrics) {
        const QString key = QString::fromLatin1(metric.key);
        if (!analysis.statistics.contains(key))
            continue;
        const ExpertSeriesStats stats = analysis.statistics.value(key);
        if(stats.count==1){
            lines<<QStringLiteral("• %1 : %2 %3").arg(QString::fromUtf8(metric.label),
                number(stats.last,metric.decimals),QString::fromUtf8(metric.unit));
            continue;
        }
        lines << QStringLiteral("• %1 : moyenne %2 %3, min %4, max %5, tendance %6 %3/s")
                 .arg(QString::fromUtf8(metric.label),
                      number(stats.mean, metric.decimals),
                      QString::fromUtf8(metric.unit),
                      number(stats.minimum, metric.decimals),
                      number(stats.maximum, metric.decimals),
                      number(stats.slopePerSecond, metric.decimals));
    }
    lines<<IaMemsNa::supplementaryHistory(m_history,true);
    if(includePartial){lines<<retainedPartialHistory();lines<<retainedNaHistory();}
    return lines.join(QLatin1Char('\n'));
}

QString IaMemsService::analysisAnswer()
{
    if (m_history.isEmpty())
        return QStringLiteral("Je ne peux pas faire d'analyse sans mesure ECU.");

    m_lastAnalysis = m_engine.analyze();
    if (m_lastAnalysis.hypotheses.isEmpty()) {
        QString text = QStringLiteral(
            "Je n'ai actuellement aucune hypothèse diagnostique suffisamment étayée par les règles chargées. Je ne vais pas inventer une cause à partir d'une seule valeur.");
        if (!m_knowledgeReady)
            text += QStringLiteral(" La base experte n'est pas disponible.");
        return text;
    }

    QStringList lines;
    lines << QStringLiteral("Hypothèses actuelles du moteur expert :");
    const int maximum = qMin(5, m_lastAnalysis.hypotheses.size());
    for (int i = 0; i < maximum; ++i) {
        const ExpertHypothesis &hypothesis = m_lastAnalysis.hypotheses.at(i);
        lines << QStringLiteral("%1. %2 — confiance %3 % — preuve %4")
                 .arg(i + 1)
                 .arg(hypothesis.title)
                 .arg(number(hypothesis.confidence * 100.0, 0))
                 .arg(verificationLabel(hypothesis.verificationLevel));
        for (const QString &evidence : hypothesis.evidence)
            lines << QStringLiteral("   • %1").arg(evidence);
        if (!hypothesis.strongConclusionAllowed)
            lines << QStringLiteral("   • Conclusion forte interdite avec ce niveau de preuve.");
        for (const QString &recommendation : hypothesis.recommendations)
            lines << QStringLiteral("   → %1").arg(recommendation);
    }
    return lines.join(QLatin1Char('\n'));
}

QString IaMemsService::knowledgeAnswer(const QString &question) const
{
    if (!m_knowledgeReady || !m_reader.isOpen())
        return QString();

    const QString questionText = normalized(question);
    const KnowledgeQueryKind queryKind = knowledgeQueryKind(questionText);
    const bool explicitEct = containsWord(questionText, QStringLiteral("ect"));
    const bool explicitIat = containsWord(questionText, QStringLiteral("iat"));
    const bool asksTorque = containsAny(questionText, {
        QStringLiteral("couple"), QStringLiteral("serrage"), QStringLiteral("torque")
    });
    const QStringList terms = knowledgeTerms(question);
    if (terms.isEmpty())
        return QString();

    QStringList specificTerms;
    for (const QString &term : terms) {
        if (!scopeQualifierTerm(term) && !genericIntentTerm(term, queryKind))
            specificTerms.append(term);
    }
    if (specificTerms.isEmpty())
        specificTerms = terms;

    struct RankedFact {
        ExpertFact fact;
        int score = 0;
        int matches = 0;
    };

    const bool sourceDetails = asksForSourceDetails(question);
    const KnowledgeScopeRequest requestedScope = knowledgeScopeRequest(questionText);
    const ExpertContext searchContext=questionContext(question);
    const QList<ExpertFact> facts = m_reader.facts(searchContext);
    QVector<RankedFact> ranked;
    ranked.reserve(facts.size());

    for (const ExpertFact &fact : facts) {
        if (!factMatchesScopeRequest(fact, requestedScope, questionText))
            continue;

        const bool foundationFact = normalized(fact.notes).contains(QStringLiteral("portee"));
        const QString identity = normalized(QStringLiteral("%1 %2 %3")
                                                .arg(fact.factKey, fact.topic, fact.firmware));
        const QString body = foundationFact
            ? normalized(QStringLiteral("%1 %2").arg(fact.statement, fact.family))
            : normalized(QStringLiteral("%1 %2 %3").arg(fact.statement, fact.notes, fact.family));
        const QString searchable = identity + QLatin1Char(' ') + body;
        const QString directEvidence = normalized(QStringLiteral("%1 %2 %3")
                                                   .arg(fact.factKey, fact.topic, fact.statement));

        if (explicitEct && !knowledgeTermMatches(searchable, QStringLiteral("ect")))
            continue;
        if (explicitIat && !knowledgeTermMatches(searchable, QStringLiteral("iat")))
            continue;

        if (queryKind == KnowledgeQueryKind::WireColor && !hasWireColorEvidence(fact.statement))
            continue;
        if (queryKind == KnowledgeQueryKind::Pinout && !hasPinoutEvidence(searchable))
            continue;
        if (asksTorque && !IaMemsConversationRouting::hasTorqueEvidence(directEvidence))
            continue;

        RankedFact candidate;
        candidate.fact = fact;

        // Scope words are deliberately not sufficient to make a result relevant.
        // At least one component/topic term must match first; scope is then used
        // only to reject incompatibilities and to prefer an exact proved scope.
        for (const QString &term : specificTerms) {
            if (knowledgeTermMatches(identity, term)) {
                candidate.score += 5;
                ++candidate.matches;
            } else if (knowledgeTermMatches(body, term)) {
                candidate.score += 2;
                ++candidate.matches;
            }
        }
        if (candidate.matches == 0)
            continue;

        candidate.score += qMin(candidate.matches, 4) * 3;
        candidate.score += verificationScore(fact.verificationLevel);
        candidate.score += scopeMatchBonus(fact, requestedScope);
        if (queryKind == KnowledgeQueryKind::WireColor)
            candidate.score += 24;
        else if (queryKind == KnowledgeQueryKind::Pinout)
            candidate.score += 16;

        if (!searchContext.family.trimmed().isEmpty()
            && fact.family.compare(searchContext.family, Qt::CaseInsensitive) == 0)
            candidate.score += 4;
        if (!searchContext.firmware.trimmed().isEmpty()
            && fact.firmware.compare(searchContext.firmware, Qt::CaseInsensitive) == 0)
            candidate.score += 6;

        const QString topic = normalized(fact.topic);
        if (topic.size() >= 3 && questionText.contains(topic))
            candidate.score += 4;

        ranked.append(candidate);
    }

    if (ranked.isEmpty()) {
        if (queryKind == KnowledgeQueryKind::WireColor) {
            if (questionText.contains(QStringLiteral("temperature")))
                return QStringLiteral(
                    "Je n'ai pas de couleur de fil vérifiée correspondant exactement à cette demande dans la base. Je ne vais pas en inventer une. Sur les montages MEMS, « capteur de température » peut désigner l'ECT (liquide de refroidissement) ou l'IAT (air d'admission) : précise lequel et, si possible, le véhicule ou la variante ECU.");
            return QStringLiteral(
                "Je n'ai pas de couleur de fil vérifiée correspondant exactement à cette demande dans la base. Je ne vais pas en inventer une ; précise le capteur, le véhicule ou la variante ECU recherchée.");
        }
        if (queryKind == KnowledgeQueryKind::Pinout) {
            if (IaMemsConversationRouting::isMiniSpiMapPinoutQuestion(question))
                return IaMemsConversationRouting::miniSpiMapPinoutAnswer();
            return QStringLiteral(
                "Je n'ai pas de brochage vérifié correspondant exactement à cette demande dans le contexte MEMS sélectionné. Précise le signal, le capteur ou le connecteur recherché ; je ne vais pas inventer une broche.");
        }
        return QString();
    }

    std::sort(ranked.begin(), ranked.end(), [](const RankedFact &left, const RankedFact &right) {
        if (left.score != right.score)
            return left.score > right.score;
        if (left.matches != right.matches)
            return left.matches > right.matches;
        return left.fact.factKey < right.fact.factKey;
    });

    QVector<RankedFact> uniqueRanked;
    uniqueRanked.reserve(ranked.size());
    QSet<QString> seenStatements;
    for (const RankedFact &candidate : ranked) {
        const QString signature =
            IaMemsConversationRouting::knowledgeStatementSignature(candidate.fact.statement);
        if (signature.trimmed().isEmpty() || seenStatements.contains(signature))
            continue;
        seenStatements.insert(signature);
        uniqueRanked.append(candidate);
    }
    ranked = uniqueRanked;

    const bool lambdaWireColour = queryKind == KnowledgeQueryKind::WireColor
        && (questionText.contains(QStringLiteral("lambda"))
            || questionText.contains(QStringLiteral("oxygen"))
            || questionText.contains(QStringLiteral("o2")));
    const int maximum = qMin(queryKind == KnowledgeQueryKind::General ? 3 : 4, ranked.size());
    if (maximum == 1 && !lambdaWireColour) {
        const ExpertFact &fact = ranked.constFirst().fact;
        QString answer = fact.statement.trimmed();
        if (queryKind == KnowledgeQueryKind::WireColor
            && (questionText.contains(QStringLiteral("lambda")) || questionText.contains(QStringLiteral("oxygen")))
            && normalized(fact.statement).contains(QStringLiteral("relais"))) {
            answer.prepend(QStringLiteral("La base ne donne pas directement les couleurs des fils de la sonde lambda pour ce contexte. Fait de câblage vérifié le plus proche :\n"));
        }
        if (!fact.verificationLevel.trimmed().isEmpty())
            answer += QStringLiteral("\nNiveau de preuve : %1.").arg(verificationLabel(fact.verificationLevel));
        if (sourceDetails && !fact.sourceKey.trimmed().isEmpty())
            answer += QStringLiteral("\nSource : %1.").arg(fact.sourceKey.trimmed());
        if (sourceDetails && !fact.notes.trimmed().isEmpty())
            answer += QStringLiteral("\nNote : %1").arg(fact.notes.trimmed());
        return answer;
    }

    QStringList answers;
    if (lambdaWireColour) {
        bool topFactsAreSpiJapan = true;
        bool hasSignalColour = false;
        bool hasRelayColour = false;
        bool hasShieldColour = false;
        for (int i = 0; i < maximum; ++i) {
            const QString statement = normalized(ranked.at(i).fact.statement);
            const bool spiJapan = containsWord(statement, QStringLiteral("spi"))
                && (statement.contains(QStringLiteral("japan")) || statement.contains(QStringLiteral("japon")));
            if (!spiJapan)
                topFactsAreSpiJapan = false;
            const QString role = IaMemsConversationRouting::wireColourRoleLabel(ranked.at(i).fact.statement);
            if (role == QStringLiteral("Signal sonde"))
                hasSignalColour = true;
            else if (role == QStringLiteral("Commande relais/chauffage"))
                hasRelayColour = true;
            else if (role == QStringLiteral("Blindage / masse écran"))
                hasShieldColour = true;
        }
        answers << QStringLiteral("Couleurs de fil vérifiées disponibles :");
        if (requestedScope.induction.isEmpty() && requestedScope.market.isEmpty() && topFactsAreSpiJapan)
            answers << QStringLiteral("Portée des faits trouvés : Mini SPi Japon 97MY.");
        if (!hasSignalColour && (hasRelayColour || hasShieldColour))
            answers << QStringLiteral("La base ne fournit pas la couleur des deux voies de signal +VE/-VE de la sonde. Les faits ci-dessous concernent uniquement les liaisons directement vérifiées ; je ne complète pas par déduction.");
    } else if (queryKind == KnowledgeQueryKind::WireColor)
        answers << QStringLiteral("Couleurs de fil vérifiées les plus pertinentes :");
    else if (queryKind == KnowledgeQueryKind::Pinout)
        answers << QStringLiteral("Brochage vérifié le plus pertinent :");
    else
        answers << QStringLiteral("Les faits les plus pertinents de la base MEMS sont :");

    for (int i = 0; i < maximum; ++i) {
        const ExpertFact &fact = ranked.at(i).fact;
        QString line = QStringLiteral("• %1").arg(fact.statement.trimmed());
        if (lambdaWireColour) {
            const QString role = IaMemsConversationRouting::wireColourRoleLabel(fact.statement);
            if (!role.isEmpty())
                line = QStringLiteral("• %1 — %2").arg(role, fact.statement.trimmed());
        }
        if (!fact.verificationLevel.trimmed().isEmpty())
            line += QStringLiteral(" — preuve : %1").arg(verificationLabel(fact.verificationLevel));
        if (sourceDetails && !fact.sourceKey.trimmed().isEmpty())
            line += QStringLiteral(" ; source : %1").arg(fact.sourceKey.trimmed());
        answers << line;
        if (sourceDetails && !fact.notes.trimmed().isEmpty())
            answers << QStringLiteral("  Note : %1").arg(fact.notes.trimmed());
    }
    return answers.join(QLatin1Char('\n'));
}

QString IaMemsService::verificationLabel(const QString &level) const
{
    if (level == QStringLiteral("verifie_constructeur")) return QStringLiteral("constructeur");
    if (level == QStringLiteral("decoded_by_project")) return QStringLiteral("décodé par le projet");
    if (level == QStringLiteral("recoupee")) return QStringLiteral("recoupée");
    if (level == QStringLiteral("source_externe")) return QStringLiteral("source externe");
    if (level == QStringLiteral("plausible")) return QStringLiteral("plausible");
    if (level == QStringLiteral("non_verifie")) return QStringLiteral("non vérifiée");
    if (level == QStringLiteral("conflit_a_verifier")) return QStringLiteral("conflit à vérifier");
    return level.isEmpty() ? QStringLiteral("inconnu") : level;
}

QString IaMemsService::helpAnswer() const
{
    return QStringLiteral(
        "Vous pouvez me demander ce que je vois d'anormal, les valeurs actuelles, l'évolution des mesures, une information sur un firmware ou une famille MEMS, ou le fonctionnement d'un onglet de MEMS Manager. Les mesures réelles, les hypothèses et les connaissances externes restent distinguées.");
}
