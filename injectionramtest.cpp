#ifndef MEMS_DIAGNOSTIC_WORKER_ONLY
#include "mainwindow.h"
#endif
#include "injectionramtestui.h"
#include "injectionramtestlogger.h"
#include "injectionrapidplan.h"
#include "mems_mode4_word_reply.h"
#include "mems80_reply.h"
#include "memsinterface.h"
#include "i18n.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDialog>
#include <QElapsedTimer>
#include <QEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStringList>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <initializer_list>

#ifdef WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/select.h>
#endif

namespace {

static QByteArray testBytes(std::initializer_list<int> values)
{
    QByteArray bytes;
    for (int value : values)
        bytes.append(char(value & 0xFF));
    return bytes;
}

static quint8 byteAt(const QByteArray &bytes, int index)
{
    return static_cast<quint8>(static_cast<unsigned char>(bytes.at(index)));
}

static QString hexText(const QByteArray &bytes)
{
    if (bytes.isEmpty())
        return QStringLiteral("<aucune réponse>");
    return QString::fromLatin1(bytes.toHex(' ').toUpper());
}

static bool isAllowedTestRequest(const QByteArray &request)
{
    // Session requests only. Block and word requests are separately checked against the identified profile.
    return request == testBytes({0xF0}) ||
           request == testBytes({0xF4}) ||
           request == testBytes({0xF5}) ||
           request == testBytes({0xD1}) ||
           request == testBytes({0x80}) ||
           request == testBytes({0xC4}) ||
           request == testBytes({0xDC});
}

static bool exactModeReply(const QByteArray &response, quint8 modeValue)
{
    if (response.size() == 2)
        return byteAt(response, 0) == 0xF0 && byteAt(response, 1) == modeValue;

    if (response.size() == 3)
        return byteAt(response, 0) == 0xF0 &&
               byteAt(response, 1) == 0xF0 &&
               byteAt(response, 2) == modeValue;

    return false;
}

static bool decodeKnownModeReply(const QByteArray &response, quint8 *modeValue)
{
    if (!modeValue)
        return false;

    const quint8 knownModes[] = {0x14, 0x1E, 0x50};
    for (quint8 candidate : knownModes)
    {
        if (exactModeReply(response, candidate))
        {
            *modeValue = candidate;
            return true;
        }
    }
    return false;
}

static bool exactNaReply(const QByteArray &response,const Mems16Na::SessionEvidence &session,bool localEcho)
{
    if(!session.hasIdentity()||session.firmwareName().empty())return false;
    Mems16Na::SessionEvidence fresh;
    const auto &id=session.identity();
    fresh.tx({0xD0});fresh.rx({0xD0,id[0],id[1],id[2],id[3]});fresh.finish();
    std::vector<std::uint8_t> bytes;
    if(response.isEmpty()||byteAt(response,0)!=0xD1||
       (localEcho&&(response.size()<2||byteAt(response,1)!=0xD1)))return false;
    const int start=localEcho?1:0;
    for(int i=start;i<response.size();++i)bytes.push_back(byteAt(response,i));
    fresh.tx({0xD1});fresh.rx(bytes);fresh.finish();
    return !fresh.firmwareName().empty()&&fresh.firmwareName()==session.firmwareName()&&fresh.identity()==session.identity();
}

static bool parseExactData80(const QByteArray &response,bool localEcho,
                             quint16 *rpm,
                             quint8 *batteryDecivolts = nullptr)
{
    return Mems80Reply::decode(reinterpret_cast<const std::uint8_t*>(response.constData()),
                              std::size_t(response.size()),localEcho,rpm,batteryDecivolts);
}

static bool exactEchoReply(const QByteArray &response, quint8 value)
{
    if (response.size() == 1)
        return byteAt(response, 0) == value;

    if (response.size() == 2)
        return byteAt(response, 0) == value && byteAt(response, 1) == value;

    return false;
}

static bool parseExactWordReply(const QByteArray &response, quint8 command, bool localEcho, quint16 *value)
{
    return MemsMode4Reply::decode(reinterpret_cast<const std::uint8_t*>(response.constData()),
        static_cast<std::size_t>(response.size()),command,localEcho,value);
}

static QWidget *realTabPage(QWidget *tab)
{
    if (!tab)
        return nullptr;
    if (QScrollArea *scroll = qobject_cast<QScrollArea*>(tab))
        return scroll->widget();
    return tab;
}

static quint16 highWordC001(quint16 value)
{
    const quint32 product = quint32(value) * quint32(0xC001u);
    return quint16((product >> 16) & 0xFFFFu);
}

class InjectionRamTestDialog final : public QDialog
{
public:
    explicit InjectionRamTestDialog(QWidget *parent = nullptr)
        : QDialog(parent), m_running(false)
    {
    }

    void setTestRunning(bool running)
    {
        m_running = running;
    }

protected:
    void reject() override
    {
        if (!m_running)
            QDialog::reject();
    }

    void closeEvent(QCloseEvent *event) override
    {
        if (m_running)
        {
            event->ignore();
            return;
        }
        QDialog::closeEvent(event);
    }

private:
    bool m_running;
};

} // namespace

/*
 * AANMP002 transient injection capture, build #671 target.
 *
 * Phase 1: short idle communication/cadence check on RAM 0x0280/0x0281.
 * Phase 2: longer maximum-cadence capture while the operator varies engine speed.
 *
 * Important change from #670:
 * - no 2000 rpm software guard during the capture;
 * - no live R5E read in the fast loop;
 * - block 0x02 is selected once, then command 0x40 is repeated;
 * - no 600 ms pre-capture delay and no 15 ms inter-sample sleep;
 * - the next 0x40 is sent only after a complete valid reply to the previous one;
 * - on 0x0280 > 0, 0x026E and 0x03C8 are read immediately.
 */
void MEMSInterface::onInjectionRamTestRequested()
{
    if (property("injectionRamTestRunning").toBool())
    {
        emit injectionRamTestFinished(false, 0, 0,
                                      QStringLiteral("TEST REFUSÉ — UN TEST EST DÉJÀ EN COURS"),
                                      QStringLiteral("Aucune commande supplémentaire n'a été envoyée."));
        return;
    }

    const bool phase2Requested = property("injectionRamPhase2Requested").toBool();
    setProperty("injectionRamPhase2Requested", false);

    if (phase2Requested && !property("injectionRamPhase1Ready").toBool())
    {
        emit injectionRamTestFinished(false, 0, 0,
                                      QStringLiteral("PHASE 2 REFUSÉE — PHASE 1 À REFAIRE"),
                                      QStringLiteral("La phase 1 de contrôle au ralenti n'est pas validée."));
        return;
    }

    setProperty("injectionRamTestRunning", true);

    QString log;
    quint16 resultPrimary = 0;
    quint16 correctionRaw = 0;
    bool normalSessionConfirmed = false;
    bool normalLocalEcho = false; // Established by exact F0 reply, not inferred from 80 length.
    bool mode3Confirmed = false;
    bool mode4Confirmed = false;
    bool mode4LocalEcho = false; // Established by the exact F0 1E confirmation.
    bool mode4Attempted = false;
    bool timingsOk = true;
    bool sessionTouched = false;

    auto finish = [this, &log, &timingsOk, &sessionTouched, &normalSessionConfirmed](bool success,
                               quint16 primaryValue,
                               quint16 correctionValue,
                               const QString &status)
    {
        if(sessionTouched){
            if(!timingsOk||!normalSessionConfirmed||m_stopPolling){
                success=false;
                m_stopPolling=true;
                setDiagnosticMode(MemsDiagnosticMode::Unknown);
                setProperty("injectionRamPhase1Ready",false);
                log+=QStringLiteral("Transport non confirmé : reprise des commandes normales interdite.\n");
            }else setDiagnosticMode(MemsDiagnosticMode::Normal);
        }
        setProperty("injectionRamTestRunning", false);
        emit injectionRamTestFinished(success, primaryValue, correctionValue, status, log);
    };

    if (!(m_initComplete && mems_is_connected(&m_memsinfo)))
    {
        setProperty("injectionRamPhase1Ready", false);
        log = QStringLiteral("ECU non connecté.\nAucune commande de test n'a été envoyée.");
        finish(false, 0, 0, QStringLiteral("TEST REFUSÉ — ECU NON CONNECTÉ"));
        return;
    }

    const QString firmware=QString::fromLatin1(m_naSession.firmwareName().data(),int(m_naSession.firmwareName().size()));
    const auto &id=m_naSession.identity();
    const QByteArray phaseIdentity(reinterpret_cast<const char*>(id.data()),int(id.size()));
    InjectionRapidPlan plan;
    if(ecuFamily()!=MemsEcuFamily::Rosco13_16||
       !m_naSession.hasIdentity()||firmware!=firmware.trimmed().toUpper()||
       !injectionRapidPlanForNa(firmware,&plan)||
       (phase2Requested&&(property("injectionRamPhase1Firmware").toString()!=firmware||
                          property("injectionRamPhase1Identity").toByteArray()!=phaseIdentity)))
    {
        setProperty("injectionRamPhase1Ready",false);
        finish(false,0,0,QStringLiteral("TEST REFUSÉ — ADRESSES RAM DU TEST NON ÉTABLIES, PROTOCOLE INCOMPATIBLE OU PHASE 1 À REFAIRE"));
        return;
    }
    const auto allowedRequest=[&](const QByteArray &request){
        return isAllowedTestRequest(request)||
            (mode4Confirmed&&request.size()==1&&plan.permitsBlock(byteAt(request,0)));
    };
    auto exchange = [this,&allowedRequest,&timingsOk](const QByteArray &request, QByteArray &response, int quietLimitMs = 150) -> bool
    {
        response.clear();
        if (!timingsOk || request.isEmpty() || !allowedRequest(request) ||
            !(m_initComplete && mems_is_connected(&m_memsinfo)))
        {
            return false;
        }

#ifdef WIN32
        HANDLE h = m_memsinfo.sd;
        if (h == INVALID_HANDLE_VALUE || h == NULL)
            return false;

        COMMTIMEOUTS oldTimeouts;
        if (!GetCommTimeouts(h, &oldTimeouts))
            return false;

        COMMTIMEOUTS timeouts = oldTimeouts;
        const bool fastExchange = quietLimitMs <= 20;
        timeouts.ReadIntervalTimeout = fastExchange ? 5 : 20;
        timeouts.ReadTotalTimeoutConstant = fastExchange ? 10 : 35;
        timeouts.ReadTotalTimeoutMultiplier = 0;
        timeouts.WriteTotalTimeoutConstant = 100;
        timeouts.WriteTotalTimeoutMultiplier = 5;

        if (!SetCommTimeouts(h, &timeouts))
            return false;
        const auto restoreTimings=[&](){
            if(!SetCommTimeouts(h,&oldTimeouts)){
                timingsOk=false;
                return false;
            }
            return true;
        };

        if (!PurgeComm(h, PURGE_RXCLEAR))
        {
            restoreTimings();
            return false;
        }

        DWORD written = 0;
        const DWORD requested = static_cast<DWORD>(request.size());
        const BOOL writeOk = WriteFile(h, request.constData(), requested, &written, NULL);
        if (!writeOk || written != requested)
        {
            restoreTimings();
            return false;
        }

        QElapsedTimer overall;
        QElapsedTimer quiet;
        overall.start();
        quiet.start();
        bool gotAny = false;

        while (overall.elapsed() < 900 && (!gotAny || quiet.elapsed() < quietLimitMs))
        {
            unsigned char buffer[64];
            DWORD count = 0;
            if (!ReadFile(h, buffer, sizeof(buffer), &count, NULL))
                break;

            if (count > 0)
            {
                response.append(reinterpret_cast<const char*>(buffer), int(count));
                gotAny = true;
                quiet.restart();
            }
        }

        return restoreTimings() && gotAny;
#else
        const int fd = m_memsinfo.sd;
        if (fd < 0)
            return false;

        const ssize_t requested = static_cast<ssize_t>(request.size());
        if (write(fd, request.constData(), size_t(request.size())) != requested)
            return false;

        QElapsedTimer overall;
        QElapsedTimer quiet;
        overall.start();
        quiet.start();
        bool gotAny = false;

        while (overall.elapsed() < 900 && (!gotAny || quiet.elapsed() < quietLimitMs))
        {
            fd_set set;
            FD_ZERO(&set);
            FD_SET(fd, &set);
            struct timeval timeout;
            timeout.tv_sec = 0;
            timeout.tv_usec = (quietLimitMs <= 20) ? 5000 : 30000;

            const int ready = select(fd + 1, &set, NULL, NULL, &timeout);
            if (ready < 0)
                break;
            if (ready == 0)
                continue;

            unsigned char buffer[64];
            const ssize_t count = read(fd, buffer, sizeof(buffer));
            if (count > 0)
            {
                response.append(reinterpret_cast<const char*>(buffer), int(count));
                gotAny = true;
                quiet.restart();
            }
        }

        return gotAny;
#endif
    };

    auto send = [&exchange, &log, &allowedRequest](const QByteArray &request,
                                  QByteArray &response,
                                  int quietLimitMs = 150) -> bool
    {
        if (!allowedRequest(request))
        {
            response.clear();
            log += QStringLiteral("BLOCAGE INTERNE : commande hors liste blanche refusée.\n");
            return false;
        }

        log += QStringLiteral("TX : %1\n").arg(hexText(request));
        const bool ok = exchange(request, response, quietLimitMs);
        log += QStringLiteral("RX : %1\n").arg(hexText(response));
        return ok;
    };

    auto sendNormal = [&](const QByteArray &request, QByteArray &response) -> bool
    {
        if (!normalSessionConfirmed)
        {
            response.clear();
            log += QStringLiteral("BLOCAGE INTERNE : commande session normale refusée sans confirmation F0 50.\n");
            return false;
        }
        return send(request, response);
    };

    auto sendMode3 = [&](const QByteArray &request, QByteArray &response) -> bool
    {
        if (!mode3Confirmed)
        {
            response.clear();
            log += QStringLiteral("BLOCAGE INTERNE : commande mode 3 refusée sans confirmation F0 14.\n");
            return false;
        }
        return send(request, response);
    };

    auto sendMode4 = [&](const QByteArray &request, QByteArray &response) -> bool
    {
        if (!mode4Confirmed)
        {
            response.clear();
            log += QStringLiteral("BLOCAGE INTERNE : lecture mode 4 refusée sans confirmation F0 1E.\n");
            return false;
        }
        return send(request, response, 20);
    };

    int selectedBlock=-1;
    auto selectMode4Block = [&](quint8 block) -> bool
    {
        if (!mode4Confirmed||!plan.permitsBlock(block))
        {
            log += QStringLiteral("BLOCAGE INTERNE : bloc mode 4 hors liste blanche refusé.\n");
            return false;
        }

        QByteArray dcResponse;
        if (!sendMode4(testBytes({0xDC}), dcResponse) || !exactEchoReply(dcResponse, 0xDC) ||
            dcResponse.size()!=(mode4LocalEcho?2:1))
            return false;

        QByteArray blockResponse;
        if (!sendMode4(testBytes({block}), blockResponse) || !exactEchoReply(blockResponse, block) ||
            blockResponse.size()!=(mode4LocalEcho?2:1))
            return false;

        selectedBlock=block;
        return true;
    };

    // Fast one-word Mode-4 read. There is no artificial quiet period: as soon as
    // the exact 3-byte or doubled-echo 4-byte reply is complete, the call returns.
    auto fastReadMode4Word = [this, &mode4Confirmed, &mode4LocalEcho, &plan, &selectedBlock, &timingsOk](quint16 address, quint16 *value) -> bool
    {
        if (!timingsOk || !value || !mode4Confirmed || (address&1u) || !plan.permitsWord(address) ||
            selectedBlock!=int(address>>8) ||
            !(m_initComplete && mems_is_connected(&m_memsinfo)))
        {
            return false;
        }
        const quint8 command=InjectionRapidPlan::command(address);
        const int expected=int(MemsMode4Reply::wireSize(mode4LocalEcho));
        QByteArray response;

#ifdef WIN32
        HANDLE h = m_memsinfo.sd;
        if (h == INVALID_HANDLE_VALUE || h == NULL)
            return false;

        COMMTIMEOUTS oldTimeouts;
        if (!GetCommTimeouts(h, &oldTimeouts))
            return false;

        COMMTIMEOUTS timeouts = oldTimeouts;
        timeouts.ReadIntervalTimeout = 1;
        timeouts.ReadTotalTimeoutConstant = 12;
        timeouts.ReadTotalTimeoutMultiplier = 0;
        timeouts.WriteTotalTimeoutConstant = 60;
        timeouts.WriteTotalTimeoutMultiplier = 0;

        if (!SetCommTimeouts(h, &timeouts))
            return false;
        const auto restoreTimings=[&](){
            if(!SetCommTimeouts(h,&oldTimeouts)){
                timingsOk=false;
                return false;
            }
            return true;
        };

        if (!PurgeComm(h, PURGE_RXCLEAR))
        {
            restoreTimings();
            return false;
        }

        const unsigned char tx = command;
        DWORD written = 0;
        if (!WriteFile(h, &tx, 1, &written, NULL) || written != 1)
        {
            restoreTimings();
            return false;
        }

        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < 120 && response.size() < expected)
        {
            unsigned char rx = 0;
            DWORD count = 0;
            if (!ReadFile(h, &rx, 1, &count, NULL))
                break;
            if (count == 0)
                continue;

            response.append(char(rx));
        }
        return restoreTimings() && parseExactWordReply(response,command,mode4LocalEcho,value);
#else
        const int fd = m_memsinfo.sd;
        if (fd < 0)
            return false;

        const unsigned char tx = command;
        if (write(fd, &tx, 1) != 1)
            return false;

        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < 120 && response.size() < expected)
        {
            fd_set set;
            FD_ZERO(&set);
            FD_SET(fd, &set);
            struct timeval timeout;
            timeout.tv_sec = 0;
            timeout.tv_usec = 12000;

            const int ready = select(fd + 1, &set, NULL, NULL, &timeout);
            if (ready <= 0)
                continue;

            unsigned char rx = 0;
            if (read(fd, &rx, 1) != 1)
                continue;

            response.append(char(rx));
        }
        return parseExactWordReply(response,command,mode4LocalEcho,value);
#endif
    };

    auto restoreNormalSession = [&]() -> bool
    {
        log += QStringLiteral("\n--- Retour contrôlé à la session normale ---\n");
        normalSessionConfirmed = false;
        mode4Confirmed = false;

        if (mode4Attempted)
        {
            QByteArray f5Response;
            send(testBytes({0xF5}), f5Response);

            QByteArray modeResponse;
            if (!send(testBytes({0xF0}), modeResponse) || !exactModeReply(modeResponse, 0x14))
            {
                mode3Confirmed = false;
                log += QStringLiteral("MODE 3 NON CONFIRMÉ après F5.\n");
                return false;
            }

            mode3Confirmed = true;
            mode4Attempted = false;
            log += QStringLiteral("MODE 3 CONFIRMÉ (F0 14).\n");
        }

        if (!mode3Confirmed)
        {
            log += QStringLiteral("Retour session normale refusé : mode 3 non confirmé.\n");
            return false;
        }

        QByteArray f4Response;
        send(testBytes({0xF4}), f4Response);

        QByteArray normalResponse;
        if (!send(testBytes({0xF0}), normalResponse) || !exactModeReply(normalResponse, 0x50))
        {
            mode3Confirmed = false;
            log += QStringLiteral("SESSION NORMALE NON CONFIRMÉE après F4.\n");
            return false;
        }

        normalLocalEcho = normalResponse.size()==3;
        normalSessionConfirmed = true;
        mode3Confirmed = false;
        log += QStringLiteral("SESSION NORMALE CONFIRMÉE (F0 50).\n");
        return true;
    };

    auto abortAfterMode4Attempt = [&](const QString &reason)
    {
        log += QStringLiteral("\nARRÊT DU TEST : %1\n").arg(reason);
        setProperty("injectionRamPhase1Ready", false);
        if (restoreNormalSession())
        {
            finish(false, resultPrimary, correctionRaw,
                   QStringLiteral("TEST ARRÊTÉ — SESSION NORMALE CONFIRMÉE"));
        }
        else
        {
            m_stopPolling = true;
            log += QStringLiteral("Polling normal arrêté et connexion fermée par sécurité.\n");
            finish(false, resultPrimary, correctionRaw,
                   QStringLiteral("TEST ARRÊTÉ — SESSION NON CONFIRMÉE — DÉCONNECTER ET COUPER LE CONTACT"));
        }
    };

    log += QStringLiteral("TEST DYNAMIQUE RAM TEMPS INJECTION — %1\n").arg(firmware);
    log += phase2Requested
        ? QStringLiteral("BUILD #671 — PHASE 2 : capture rapide à régime variable.\n")
        : QStringLiteral("BUILD #671 — PHASE 1 : contrôle rapide au ralenti.\n");
    log += QStringLiteral("Véhicule immobilisé. Lecture seule. Aucun contrôle logiciel 2000 tr/min pendant la capture.\n");
    log += QStringLiteral("Lecture rapide adaptée au profil identifié ; chaque réponse doit être complète.\n\n");

    QByteArray response;

    // CHECK 1 — Prove or restore a known normal diagnostic session.
    sessionTouched=true;
    setDiagnosticMode(MemsDiagnosticMode::Transition);
    if (!send(testBytes({0xF0}), response))
    {
        setProperty("injectionRamPhase1Ready", false);
        m_stopPolling = true;
        log += QStringLiteral("Impossible de lire le mode initial. D1/80/C4 non envoyés.\n");
        finish(false, 0, 0,
               QStringLiteral("TEST REFUSÉ — MODE INITIAL INCONNU — DÉCONNECTER ET COUPER LE CONTACT"));
        return;
    }

    quint8 initialMode = 0;
    if (!decodeKnownModeReply(response, &initialMode))
    {
        setProperty("injectionRamPhase1Ready", false);
        m_stopPolling = true;
        log += QStringLiteral("Réponse F0 initiale non reconnue. D1/80/C4 non envoyés.\n");
        finish(false, 0, 0,
               QStringLiteral("TEST REFUSÉ — MODE INITIAL INCONNU — DÉCONNECTER ET COUPER LE CONTACT"));
        return;
    }

    if (initialMode == 0x50)
    {
        normalLocalEcho = response.size()==3;
        normalSessionConfirmed = true;
        log += QStringLiteral("Session normale déjà confirmée (F0 50).\n\n");
    }
    else
    {
        if (initialMode == 0x1E)
        {
            log += QStringLiteral("Mode 4 détecté au départ. Retour F5 demandé avant toute identification.\n");
            QByteArray f5Response;
            send(testBytes({0xF5}), f5Response);

            response.clear();
            if (!send(testBytes({0xF0}), response) || !exactModeReply(response, 0x14))
            {
                setProperty("injectionRamPhase1Ready", false);
                m_stopPolling = true;
                finish(false, 0, 0,
                       QStringLiteral("TEST REFUSÉ — MODE 3 NON CONFIRMÉ — DÉCONNECTER ET COUPER LE CONTACT"));
                return;
            }
            mode3Confirmed = true;
        }
        else if (initialMode == 0x14)
        {
            mode3Confirmed = true;
        }

        QByteArray f4Response;
        send(testBytes({0xF4}), f4Response);

        response.clear();
        if (!send(testBytes({0xF0}), response) || !exactModeReply(response, 0x50))
        {
            setProperty("injectionRamPhase1Ready", false);
            m_stopPolling = true;
            finish(false, 0, 0,
                   QStringLiteral("TEST REFUSÉ — SESSION NORMALE NON CONFIRMÉE — DÉCONNECTER ET COUPER LE CONTACT"));
            return;
        }

        normalLocalEcho = response.size()==3;
        normalSessionConfirmed = true;
        mode3Confirmed = false;
        log += QStringLiteral("Session normale confirmée après F4 (F0 50).\n\n");
    }

    // CHECK 2 — Exact ECU identity.
    response.clear();
    if (!sendNormal(testBytes({0xD1}), response) || !exactNaReply(response,m_naSession,normalLocalEcho))
    {
        setProperty("injectionRamPhase1Ready", false);
        log += QStringLiteral("Identité ECU incohérente. C4 n’a pas été envoyé.\n");
        finish(false, 0, 0, QStringLiteral("TEST REFUSÉ — IDENTITÉ ECU NON CONFIRMÉE"));
        return;
    }
    log += QStringLiteral("ECU %1 confirmé.\n\n").arg(firmware);

    // Fresh normal RPM is kept only as context. Phase 1 also uses it to make sure
    // the first cadence test really starts near idle; phase 2 has no RPM limit.
    response.clear();
    quint16 freshRpm = 0;
    quint8 batteryDecivolts = 0;
    if (!sendNormal(testBytes({0x80}), response) ||
        !parseExactData80(response,normalLocalEcho, &freshRpm))
    {
        setProperty("injectionRamPhase1Ready", false);
        finish(false, 0, 0, QStringLiteral("TEST REFUSÉ — CONTRÔLE RPM INITIAL IMPOSSIBLE"));
        return;
    }

    log += QStringLiteral("Régime avant entrée Mode 4 : %1 tr/min.\n").arg(freshRpm);
    const bool batteryReceived=parseExactData80(response,normalLocalEcho,&freshRpm,&batteryDecivolts);
    log += QStringLiteral("Tension batterie : %1 V.\n")
               .arg(batteryReceived?QString::number(double(batteryDecivolts)/10.0,'f',1):QStringLiteral("--"));

    if (!phase2Requested && (freshRpm < 500 || freshRpm > 1500))
    {
        setProperty("injectionRamPhase1Ready", false);
        log += QStringLiteral("Phase 1 demandée au ralenti : régime initial hors fenêtre 500–1500 tr/min.\n");
        finish(false, 0, 0, QStringLiteral("PHASE 1 REFUSÉE — METTRE LE MOTEUR AU RALENTI ET REFAIRE"));
        return;
    }

    // Enter mode 3 then mode 4 with the already-proven session guards.
    QByteArray f5Response;
    send(testBytes({0xF5}), f5Response);

    response.clear();
    if (!send(testBytes({0xF0}), response) || !exactModeReply(response, 0x14))
    {
        setProperty("injectionRamPhase1Ready", false);
        normalSessionConfirmed = false;
        mode3Confirmed = false;
        m_stopPolling = true;
        finish(false, 0, 0,
               QStringLiteral("TEST REFUSÉ — MODE 3 NON CONFIRMÉ — DÉCONNECTER ET COUPER LE CONTACT"));
        return;
    }

    normalSessionConfirmed = false;
    mode3Confirmed = true;
    log += QStringLiteral("Mode 3 confirmé (F0 14).\n");

    response.clear();
    if (!sendMode3(testBytes({0xC4}), response))
    {
        mode4Attempted = true;
        mode3Confirmed = false;
        abortAfterMode4Attempt(QStringLiteral("aucune réponse après C4"));
        return;
    }

    mode4Attempted = true;
    mode3Confirmed = false;

    response.clear();
    if (!send(testBytes({0xF0}), response, 20) || !exactModeReply(response, 0x1E))
    {
        abortAfterMode4Attempt(QStringLiteral("mode 4 non confirmé par réponse exacte F0 1E"));
        return;
    }
    mode4LocalEcho = response.size()==3;
    mode4Confirmed = true;
    log += QStringLiteral("Mode 4 confirmé (F0 1E).\n");

    const quint16 counterWord=quint16(plan.counter&0xFFFEu);
    if (!selectMode4Block(quint8(counterWord>>8)))
    {
        abortAfterMode4Attempt(QStringLiteral("sélection du bloc compteur impossible"));
        return;
    }
    log += QStringLiteral("Bloc compteur sélectionné. Début de la boucle rapide.\n\n");

    const qint64 captureDurationMs = phase2Requested ? 8000 : 1500;
    QElapsedTimer captureTimer;
    captureTimer.start();

    int reads = 0;
    quint8 maxTransientCounter = 0;
    quint8 minPreviousX = 0xFF;
    quint8 maxPreviousX = 0;
    quint16 lastPair = 0;
    bool transientSeen = false;
    qint64 transientAtMs = -1;
    quint8 transientCounter = 0;
    quint8 previousX = 0, previousCounter=0;
    bool havePreviousCounter=false;

    while (captureTimer.elapsed() < captureDurationMs)
    {
        quint16 pair = 0;
        if (!fastReadMode4Word(counterWord, &pair))
        {
            log += QStringLiteral("Lecture rapide interrompue après %1 lectures à %2 ms : réponse absente ou invalide.\n")
                       .arg(reads)
                       .arg(captureTimer.elapsed());
            abortAfterMode4Attempt(QStringLiteral("communication rapide perdue"));
            return;
        }

        ++reads;
        lastPair = pair;
        const quint8 counter=plan.counterByte(pair);
        const quint8 prev=quint8((plan.counter&1u)?pair:pair>>8);
        const bool detected=plan.event(counter,havePreviousCounter,previousCounter);
        previousCounter=counter;havePreviousCounter=true;

        if (counter > maxTransientCounter)
            maxTransientCounter = counter;
        if (prev < minPreviousX)
            minPreviousX = prev;
        if (prev > maxPreviousX)
            maxPreviousX = prev;

        if (detected)
        {
            transientSeen = true;
            transientAtMs = captureTimer.elapsed();
            transientCounter = counter;
            previousX = prev;
            break;
        }
    }

    const qint64 elapsedMs = captureTimer.elapsed();
    const double averageMs = reads > 0 ? double(elapsedMs) / double(reads) : 0.0;
    const double readsPerSecond = elapsedMs > 0 ? (double(reads) * 1000.0) / double(elapsedMs) : 0.0;

    log += QStringLiteral("--- STATISTIQUES BOUCLE RAPIDE ---\n");
    log += QStringLiteral("Durée : %1 ms ; lectures complètes : %2 ; moyenne : %3 ms/lecture ; cadence : %4 lectures/s.\n")
               .arg(elapsedMs)
               .arg(reads)
               .arg(averageMs, 0, 'f', 2)
               .arg(readsPerSecond, 0, 'f', 1);
    log += QStringLiteral("Compteur max=%1 ; octet voisin=%2..%3 ; dernière paire=0x%4.\n")
               .arg(maxTransientCounter)
               .arg(minPreviousX == 0xFF ? 0 : minPreviousX)
               .arg(maxPreviousX)
               .arg(lastPair, 4, 16, QLatin1Char('0'))
               .toUpper();

    if (!phase2Requested)
    {
        // Phase 1 is a communication/cadence gate only. Even if a non-zero counter
        // happens at idle, report it, but do not perform the scientific phase-2 readout.
        if (transientSeen)
        {
            log += QStringLiteral("NOTE PHASE 1 : Événement compteur (%1) à %2 ms ; octet voisin=%3.\n")
                       .arg(transientCounter)
                       .arg(transientAtMs)
                       .arg(previousX);
        }

        if (!restoreNormalSession())
        {
            setProperty("injectionRamPhase1Ready", false);
            m_stopPolling = true;
            finish(false, 0, 0,
                   QStringLiteral("PHASE 1 ARRÊTÉE — SESSION NON CONFIRMÉE — DÉCONNECTER ET COUPER LE CONTACT"));
            return;
        }

        QByteArray final80;
        quint16 finalRpm = 0;
        quint8 finalBattery = 0;
        if (!sendNormal(testBytes({0x80}), final80) ||
            !parseExactData80(final80,normalLocalEcho, &finalRpm))
        {
            setProperty("injectionRamPhase1Ready", false);
            finish(false, 0, 0,
                   QStringLiteral("PHASE 1 TERMINÉE — SESSION NORMALE CONFIRMÉE — CONTRÔLE FINAL IMPOSSIBLE"));
            return;
        }

        const bool finalBatteryReceived=parseExactData80(final80,normalLocalEcho,&finalRpm,&finalBattery);
        log += QStringLiteral("Régime après phase 1 : %1 tr/min ; batterie %2 V.\n")
                   .arg(finalRpm)
                   .arg(finalBatteryReceived?QString::number(double(finalBattery)/10.0,'f',1):QStringLiteral("--"));
        setProperty("injectionRamPhase1Firmware",firmware);
        setProperty("injectionRamPhase1Identity",phaseIdentity);
        setProperty("injectionRamPhase1Ready", true);
        finish(true, 0, 0,
               QStringLiteral("PHASE 1 OK — LANCEZ LA PHASE 2 ET FAITES VARIER LE RÉGIME"));
        return;
    }

    // Phase 2: read only the exact mapped words, switching blocks as required.
    if (transientSeen)
    {
        log += QStringLiteral("*** TRANSITOIRE CAPTURÉ à %1 ms : compteur=%2 ; octet voisin=%3. ***\n")
                   .arg(transientAtMs).arg(transientCounter).arg(previousX);
        quint16 transientRaw=0,baseRaw=0;
        if ((selectedBlock!=int(plan.source>>8)&&!selectMode4Block(quint8(plan.source>>8)))||
            !fastReadMode4Word(plan.source,&transientRaw))
        {
            abortAfterMode4Attempt(QStringLiteral("lecture source transitoire impossible"));
            return;
        }
        if ((selectedBlock!=int(plan.base>>8)&&!selectMode4Block(quint8(plan.base>>8)))||
            !fastReadMode4Word(plan.base,&baseRaw))
        {
            abortAfterMode4Attempt(QStringLiteral("lecture temps de base impossible"));
            return;
        }
        resultPrimary=baseRaw;
        correctionRaw=transientRaw;
        const double baseMs=double(baseRaw)*plan.baseScale;
        const double transientMs=double(plan.additive?highWordC001(transientRaw):transientRaw)*plan.transientScale;
        log += QStringLiteral("Temps de base : %1 (%2 ms) ; transitoire : %3 (%4 ms).\n")
                   .arg(baseRaw).arg(baseMs,0,'f',3).arg(transientRaw).arg(transientMs,0,'f',3);
        if(plan.additive)
            log += QStringLiteral("Candidat additif : %1 ms.\n").arg(baseMs+transientMs,0,'f',3);
        else
            log += QStringLiteral("Impulsion asynchrone distincte : ne pas additionner au temps synchrone.\n");
        log += QStringLiteral("Valeur de comparaison ; validation physique non déduite automatiquement.\n");
    }
    else
    {
        log += QStringLiteral("AUCUN TRANSITOIRE CAPTURÉ pendant la phase 2 rapide.\n");
    }

    if (!restoreNormalSession())
    {
        setProperty("injectionRamPhase1Ready", false);
        m_stopPolling = true;
        finish(false, resultPrimary, correctionRaw,
               QStringLiteral("TEST ARRÊTÉ — SESSION NON CONFIRMÉE — DÉCONNECTER ET COUPER LE CONTACT"));
        return;
    }

    QByteArray final80;
    quint16 finalRpm = 0;
    quint8 finalBattery = 0;
    if (!sendNormal(testBytes({0x80}), final80) ||
        !parseExactData80(final80,normalLocalEcho, &finalRpm))
    {
        setProperty("injectionRamPhase1Ready", false);
        finish(false, resultPrimary, correctionRaw,
               QStringLiteral("PHASE 2 TERMINÉE — SESSION NORMALE CONFIRMÉE — CONTRÔLE RPM FINAL IMPOSSIBLE"));
        return;
    }

    const bool finalBatteryReceived=parseExactData80(final80,normalLocalEcho,&finalRpm,&finalBattery);
    log += QStringLiteral("Régime après retour normal : %1 tr/min ; batterie %2 V.\n")
               .arg(finalRpm)
               .arg(finalBatteryReceived?QString::number(double(finalBattery)/10.0,'f',1):QStringLiteral("--"));

    setProperty("injectionRamPhase1Ready", false);

    if (transientSeen)
    {
        finish(true, resultPrimary, correctionRaw,
               QStringLiteral("TRANSITOIRE CAPTURÉ — SESSION NORMALE CONFIRMÉE"));
    }
    else
    {
        finish(false, resultPrimary, correctionRaw,
               QStringLiteral("PHASE 2 TERMINÉE — AUCUN TRANSITOIRE CAPTURÉ"));
    }
}

#ifndef MEMS_DIAGNOSTIC_WORKER_ONLY
namespace {

// Keep raw statuses and persisted diagnostic journals stable. Localize only
// the displayed result, never the strings used to control the test sequence.
static QString localizedRamResultLine(const QString &line)
{
    static const struct { const char *source; int key; } messages[] = {
        {"TEST REFUSÉ — UN TEST EST DÉJÀ EN COURS", 2981019},
        {"PHASE 2 REFUSÉE — PHASE 1 À REFAIRE", 2981020},
        {"TEST REFUSÉ — ECU NON CONNECTÉ", 2981021},
        {"TEST REFUSÉ — ADRESSES RAM DU TEST NON ÉTABLIES, PROTOCOLE INCOMPATIBLE OU PHASE 1 À REFAIRE", 2981022},
        {"TEST ARRÊTÉ — SESSION NORMALE CONFIRMÉE", 2981023},
        {"TEST ARRÊTÉ — SESSION NON CONFIRMÉE — DÉCONNECTER ET COUPER LE CONTACT", 2981024},
        {"TEST REFUSÉ — MODE INITIAL INCONNU — DÉCONNECTER ET COUPER LE CONTACT", 2981025},
        {"TEST REFUSÉ — MODE 3 NON CONFIRMÉ — DÉCONNECTER ET COUPER LE CONTACT", 2981026},
        {"TEST REFUSÉ — SESSION NORMALE NON CONFIRMÉE — DÉCONNECTER ET COUPER LE CONTACT", 2981027},
        {"TEST REFUSÉ — IDENTITÉ ECU NON CONFIRMÉE", 2981028},
        {"TEST REFUSÉ — CONTRÔLE RPM INITIAL IMPOSSIBLE", 2981029},
        {"PHASE 1 REFUSÉE — METTRE LE MOTEUR AU RALENTI ET REFAIRE", 2981030},
        {"PHASE 1 ARRÊTÉE — SESSION NON CONFIRMÉE — DÉCONNECTER ET COUPER LE CONTACT", 2981031},
        {"PHASE 1 TERMINÉE — SESSION NORMALE CONFIRMÉE — CONTRÔLE FINAL IMPOSSIBLE", 2981032},
        {"PHASE 1 OK — LANCEZ LA PHASE 2 ET FAITES VARIER LE RÉGIME", 2981033},
        {"PHASE 2 TERMINÉE — SESSION NORMALE CONFIRMÉE — CONTRÔLE RPM FINAL IMPOSSIBLE", 2981034},
        {"TRANSITOIRE CAPTURÉ — SESSION NORMALE CONFIRMÉE", 2981035},
        {"PHASE 2 TERMINÉE — AUCUN TRANSITOIRE CAPTURÉ", 2981036},
        {"ERREUR : impossible d'enregistrer automatiquement le journal du test.", 2981037},
        {"Fichier enregistré automatiquement :", 2981038},
        {"Aucune commande supplémentaire n'a été envoyée.", 2981039},
        {"La phase 1 de contrôle au ralenti n'est pas validée.", 2981040},
        {"ECU non connecté.", 2981041},
        {"Aucune commande de test n'a été envoyée.", 2981042},
        {"Transport non confirmé : reprise des commandes normales interdite.", 2981043}
,
        {"BLOCAGE INTERNE : commande hors liste blanche refusée.", 2981044},
        {"BLOCAGE INTERNE : commande session normale refusée sans confirmation F0 50.", 2981045},
        {"BLOCAGE INTERNE : commande mode 3 refusée sans confirmation F0 14.", 2981046},
        {"BLOCAGE INTERNE : lecture mode 4 refusée sans confirmation F0 1E.", 2981047},
        {"BLOCAGE INTERNE : bloc mode 4 hors liste blanche refusé.", 2981048},
        {"--- Retour contrôlé à la session normale ---", 2981049},
        {"MODE 3 NON CONFIRMÉ après F5.", 2981050},
        {"MODE 3 CONFIRMÉ (F0 14).", 2981051},
        {"Retour session normale refusé : mode 3 non confirmé.", 2981052},
        {"SESSION NORMALE NON CONFIRMÉE après F4.", 2981053},
        {"SESSION NORMALE CONFIRMÉE (F0 50).", 2981054},
        {"ARRÊT DU TEST : %1", 2981055},
        {"Polling normal arrêté et connexion fermée par sécurité.", 2981056},
        {"TEST DYNAMIQUE RAM TEMPS INJECTION — %1", 2981057},
        {"BUILD #671 — PHASE 2 : capture rapide à régime variable.", 2981058},
        {"BUILD #671 — PHASE 1 : contrôle rapide au ralenti.", 2981059},
        {"Véhicule immobilisé. Lecture seule. Aucun contrôle logiciel 2000 tr/min pendant la capture.", 2981060},
        {"Lecture rapide adaptée au profil identifié ; chaque réponse doit être complète.", 2981061},
        {"Impossible de lire le mode initial. D1/80/C4 non envoyés.", 2981062},
        {"Réponse F0 initiale non reconnue. D1/80/C4 non envoyés.", 2981063},
        {"Session normale déjà confirmée (F0 50).", 2981064},
        {"Mode 4 détecté au départ. Retour F5 demandé avant toute identification.", 2981065},
        {"Session normale confirmée après F4 (F0 50).", 2981066},
        {"Identité ECU incohérente. C4 n’a pas été envoyé.", 2981067},
        {"ECU %1 confirmé.", 2981068},
        {"Régime avant entrée Mode 4 : %1 tr/min.", 2981069},
        {"Tension batterie : %1 V.", 2981070},
        {"Phase 1 demandée au ralenti : régime initial hors fenêtre 500–1500 tr/min.", 2981071},
        {"Mode 3 confirmé (F0 14).", 2981072},
        {"Mode 4 confirmé (F0 1E).", 2981073},
        {"Bloc compteur sélectionné. Début de la boucle rapide.", 2981074},
        {"Lecture rapide interrompue après %1 lectures à %2 ms : réponse absente ou invalide.", 2981075},
        {"--- STATISTIQUES BOUCLE RAPIDE ---", 2981076},
        {"Durée : %1 ms ; lectures complètes : %2 ; moyenne : %3 ms/lecture ; cadence : %4 lectures/s.", 2981077},
        {"Compteur max=%1 ; octet voisin=%2..%3 ; dernière paire=0x%4.", 2981078},
        {"NOTE PHASE 1 : Événement compteur (%1) à %2 ms ; octet voisin=%3.", 2981079},
        {"Régime après phase 1 : %1 tr/min ; batterie %2 V.", 2981080},
        {"*** TRANSITOIRE CAPTURÉ à %1 ms : compteur=%2 ; octet voisin=%3. ***", 2981081},
        {"Temps de base : %1 (%2 ms) ; transitoire : %3 (%4 ms).", 2981082},
        {"Candidat additif : %1 ms.", 2981083},
        {"Impulsion asynchrone distincte : ne pas additionner au temps synchrone.", 2981084},
        {"Valeur de comparaison ; validation physique non déduite automatiquement.", 2981085},
        {"AUCUN TRANSITOIRE CAPTURÉ pendant la phase 2 rapide.", 2981086},
        {"Régime après retour normal : %1 tr/min ; batterie %2 V.", 2981087},
        {"aucune réponse après C4", 2981088},
        {"mode 4 non confirmé par réponse exacte F0 1E", 2981089},
        {"sélection du bloc compteur impossible", 2981090},
        {"communication rapide perdue", 2981091},
        {"lecture source transitoire impossible", 2981092},
        {"lecture temps de base impossible", 2981093},
        {"<aucune réponse>", 2981094},
        {"TX : %1", 2981095},
        {"RX : %1", 2981096}
    };
    for (const auto &message : messages)
        if (line == QString::fromUtf8(message.source))
            return I18n::text(message.key);
    // Match only complete known templates and retain received numbers and bytes.
    for (const auto &message : messages) {
        const QString source = QString::fromUtf8(message.source);
        if (!source.contains(QStringLiteral("%1"))) continue;
        QString pattern = QRegularExpression::escape(source);
        int count = 0;
        for (int n = 1; n <= 4; ++n) {
            const QString marker = QRegularExpression::escape(QStringLiteral("%")+QString::number(n));
            if (!pattern.contains(marker)) break;
            pattern.replace(marker,QStringLiteral("(.*?)"));
            ++count;
        }
        const auto match = QRegularExpression(QStringLiteral("\\A")+pattern+QStringLiteral("\\z")).match(line);
        if (!match.hasMatch()) continue;
        QString translated = I18n::text(message.key);
        for (int n = 1; n <= count; ++n) {
            const QString marker = QStringLiteral("%")+QString::number(n);
            if (translated.contains(marker)) translated.replace(marker,localizedRamResultLine(match.captured(n)));
        }
        return translated;
    }
    return line;
}

static QString localizedRamResult(const QString &raw)
{
    QStringList lines = raw.split(QLatin1Char('\n'));
    for (QString &line : lines)
        line = localizedRamResultLine(line);
    return lines.join(QLatin1Char('\n'));
}

static void openDialog(MainWindow *window);

static bool installButton(MainWindow *window)
    {
        if (!window)
            return false;

        QTabWidget *tabs = window->findChild<QTabWidget*>(QStringLiteral("Tab_main"));
        if (!tabs)
            return false;

        QWidget *roscoPage = nullptr;
        QGroupBox *session = nullptr;

        for (int i = 0; i < tabs->count() && !session; ++i)
        {
            QWidget *page = realTabPage(tabs->widget(i));
            if (!page)
                continue;

            const QList<QGroupBox*> groups = page->findChildren<QGroupBox*>();
            for (QGroupBox *group : groups)
            {
                if (group && (group->objectName()==QStringLiteral("workshopRoscoSession") ||
                              group->title().trimmed() == I18n::text(7000).trimmed()))
                {
                    roscoPage = page;
                    session = group;
                    break;
                }
            }
        }

        if (!roscoPage || !session)
            return false;

        if (session->findChild<QPushButton*>(QStringLiteral("injectionRamTestButton")))
            return true;

        QGridLayout *grid = qobject_cast<QGridLayout*>(session->layout());
        if (!grid)
            return false;

        const int row = grid->rowCount();
        QLabel *warning = new QLabel(
            I18n::text(2981001),
            session);
        warning->setObjectName(QStringLiteral("injectionRamTestWarning"));
        warning->setWordWrap(true);
        warning->setStyleSheet(QStringLiteral("font-weight:700; color:#ff9828;"));
        grid->addWidget(warning, row, 0, 1, 4);

        QPushButton *button = new QPushButton(I18n::text(2981002), session);
        button->setObjectName(QStringLiteral("injectionRamTestButton"));
        button->setMinimumHeight(30);
        grid->addWidget(button, row + 1, 0, 1, 4);

        QObject::connect(button, &QPushButton::clicked, window, [window]()
        {
            openDialog(window);
        });

        InjectionRamTestLog::addFolderButton(session,grid,I18n::text(2981003));
        // Presentation only. The serial worker still owns the original RAM
        // plan validation. A combined 1.3/1.6 live identification must not
        // silently exclude a possible 1.6; the existing worker checks it.
        const auto refreshRamPresentation=[window,warning,button](){
            auto *mems=window->memsInterface();
            const bool connected=mems&&mems->isConnected();
            const bool relevant=connected?mems->ecuFamily()==MemsEcuFamily::Rosco13_16:
                window->property("offlineEcuPresentation").toString()==QStringLiteral("1.6");
            warning->setVisible(relevant);
            button->setVisible(relevant);
        };
        QObject::connect(window,&MainWindow::offlineEcuPresentationChanged,session,
                         [refreshRamPresentation](const QString &){refreshRamPresentation();});
        auto *presentationTimer=new QTimer(session);
        presentationTimer->setInterval(500);
        QObject::connect(presentationTimer,&QTimer::timeout,session,refreshRamPresentation);
        presentationTimer->start();
        refreshRamPresentation();
        return true;
    }

    static void openDialog(MainWindow *window)
    {
        if (!window)
            return;

        MEMSInterface *mems = window->memsInterface();
        if (mems)
        {
            mems->setProperty("injectionRamPhase1Ready", false);
            mems->setProperty("injectionRamPhase2Requested", false);
        }

        InjectionRamTestDialog dialog(window);
        // Stable dialog title for all qualified rapid-capture NA profiles.
        dialog.setWindowTitle(I18n::text(2981004));
        dialog.setModal(true);
        dialog.resize(820, 700);

        QVBoxLayout *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(14, 14, 14, 14);
        layout->setSpacing(9);

        QLabel *warning = new QLabel(
            I18n::text(2981005),
            &dialog);
        warning->setWordWrap(true);
        warning->setAlignment(Qt::AlignCenter);
        warning->setStyleSheet(QStringLiteral("font-size:15px; font-weight:700; color:#ff9828;"));
        layout->addWidget(warning);

        QLabel *info = new QLabel(
            I18n::text(2981006),
            &dialog);
        info->setWordWrap(true);
        layout->addWidget(info);

        QLabel *sequence = new QLabel(
            I18n::text(2981007),
            &dialog);
        sequence->setWordWrap(true);
        layout->addWidget(sequence);

        QCheckBox *confirmStopped = new QCheckBox(
            I18n::text(2981008),
            &dialog);
        QCheckBox *confirmVariable = new QCheckBox(
            I18n::text(2981009),
            &dialog);
        layout->addWidget(confirmStopped);
        layout->addWidget(confirmVariable);

        QLabel *status = new QLabel(I18n::text(2981010), &dialog);
        status->setWordWrap(true);
        status->setStyleSheet(QStringLiteral("font-weight:700;"));
        layout->addWidget(status);

        QPlainTextEdit *output = new QPlainTextEdit(&dialog);
        output->setObjectName(QStringLiteral("injectionRamTestOutput"));
        output->setReadOnly(true);
        output->setPlaceholderText(I18n::text(2981011));
        layout->addWidget(output, 1);

        QHBoxLayout *buttons = new QHBoxLayout;
        QPushButton *run = new QPushButton(I18n::text(2981012), &dialog);
        QPushButton *close = new QPushButton(I18n::text(2981013), &dialog);
        run->setEnabled(false);
        buttons->addWidget(run);
        buttons->addStretch(1);
        buttons->addWidget(close);
        layout->addLayout(buttons);

        const auto updateRunEnabled = [run, confirmStopped, confirmVariable]()
        {
            run->setEnabled(confirmStopped->isChecked() && confirmVariable->isChecked());
        };
        QObject::connect(confirmStopped, &QCheckBox::toggled, &dialog,
                         [updateRunEnabled](bool) { updateRunEnabled(); });
        QObject::connect(confirmVariable, &QCheckBox::toggled, &dialog,
                         [updateRunEnabled](bool) { updateRunEnabled(); });
        QObject::connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);

        if (mems)
        {
            QObject::connect(mems, &MEMSInterface::injectionRamTestFinished, &dialog,
                             [&dialog, mems, status, output, close, confirmStopped, confirmVariable, run]
                             (bool success,
                              quint16 primaryRaw,
                              quint16 correctionValue,
                              const QString &finalStatus,
                              const QString &testLog)
            {
                Q_UNUSED(primaryRaw)
                Q_UNUSED(correctionValue)

                dialog.setTestRunning(false);
                status->setText(localizedRamResult(finalStatus));
                status->setStyleSheet(success
                    ? QStringLiteral("font-weight:700; color:#55c979;")
                    : QStringLiteral("font-weight:700; color:#ff9828;"));
                output->setPlainText(testLog);
                InjectionRamTestLog::saveFinishedPhase(output);
                output->setPlainText(localizedRamResult(output->toPlainText()));
                close->setEnabled(true);

                const bool phase1Ready = mems && mems->property("injectionRamPhase1Ready").toBool();
                if (phase1Ready && finalStatus.startsWith(QStringLiteral("PHASE 1 OK")))
                {
                    confirmStopped->setEnabled(false);
                    confirmVariable->setEnabled(false);
                    run->setText(I18n::text(2981014));
                    run->setEnabled(true);
                }
                else
                {
                    // A completed phase 2 or an inconclusive capture may be repeated
                    // without closing the dialog, provided normal polling is restored.
                    const bool retry=mems&&mems->isConnected()&&
                        (finalStatus.contains(QStringLiteral("SESSION NORMALE CONFIRMÉE"))||
                         finalStatus==QStringLiteral("PHASE 2 TERMINÉE — AUCUN TRANSITOIRE CAPTURÉ"));
                    confirmStopped->setChecked(false);
                    confirmVariable->setChecked(false);
                    confirmStopped->setEnabled(retry);
                    confirmVariable->setEnabled(retry);
                    run->setText(I18n::text(2981012));
                    run->setEnabled(false);
                }
            });
        }

        QObject::connect(run, &QPushButton::clicked, &dialog,
                         [&dialog, mems, status, output, close, confirmStopped, confirmVariable, run]()
        {
            if (!mems || !confirmStopped->isChecked() || !confirmVariable->isChecked())
                return;

            const bool phase2 = mems->property("injectionRamPhase1Ready").toBool();
            InjectionRamTestLog::beginPhase(output);
            mems->setProperty("injectionRamPhase2Requested", phase2);

            run->setEnabled(false);
            confirmStopped->setEnabled(false);
            confirmVariable->setEnabled(false);
            close->setEnabled(false);
            dialog.setTestRunning(true);

            if (phase2)
            {
                status->setText(I18n::text(2981015));
                output->setPlainText(I18n::text(2981016));
            }
            else
            {
                status->setText(I18n::text(2981017));
                output->setPlainText(I18n::text(2981018));
            }
            status->setStyleSheet(QStringLiteral("font-weight:700; color:#ff9828;"));

            QMetaObject::invokeMethod(mems,
                                      "onInjectionRamTestRequested",
                                      Qt::QueuedConnection);
        });

        dialog.exec();
    }

} // namespace

void initializeInjectionRamTestUi(MainWindow *window)
{
    installButton(window);
}
#endif
