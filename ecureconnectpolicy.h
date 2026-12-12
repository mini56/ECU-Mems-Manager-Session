#ifndef ECU_RECONNECT_POLICY_H
#define ECU_RECONNECT_POLICY_H

// UI-thread session lifecycle. Only an involuntary loss of an established
// session can arm an automatic retry. The worker must acknowledge closure
// before another attempt is allowed.
class EcuReconnectPolicy
{
public:
    enum class State { Idle, Connecting, Connected, LostClosing, RetryWaiting, Reconnecting, Cancelling };
    enum class Outcome { None, Retry, Alert, ManualFailure };
    static constexpr int maxRetries=3;

    State state() const { return m_state; }
    int attempts() const { return m_attempts; }
    bool startManual() {
        if(m_state!=State::Idle)return false;
        m_attempts=0;
        m_state=State::Connecting;
        return true;
    }
    bool startRetry() {
        if(m_state!=State::RetryWaiting || m_attempts>=maxRetries)return false;
        ++m_attempts;
        m_state=State::Reconnecting;
        return true;
    }
    bool established() {
        if(m_state!=State::Connecting && m_state!=State::Reconnecting)return false;
        m_state=State::Connected;
        return true;
    }
    void receivedData() {
        if(m_state==State::Connected)m_attempts=0;
    }
    bool lost() {
        if(m_state!=State::Connected)return false;
        m_state=State::LostClosing;
        return true;
    }
    // Return whether the worker still owes a terminal acknowledgement.
    bool cancel() {
        m_attempts=0;
        if(m_state==State::Idle || m_state==State::RetryWaiting) {
            m_state=State::Idle;
            return false;
        }
        m_state=State::Cancelling;
        return true;
    }
    Outcome failed() {
        if(m_state==State::Reconnecting)return nextRetry();
        if(m_state==State::Connecting) {
            m_state=State::Idle;
            return Outcome::ManualFailure;
        }
        if(m_state==State::Cancelling)m_state=State::Idle;
        return Outcome::None;
    }
    // Called only for a 2J closure following an explicitly uncertain
    // active transaction. Do not retry until the operator requests it.
    void requireManualAfterClose(){
        if(m_state==State::Connected||m_state==State::LostClosing)
            m_manualAfterClose=true;
    }
    Outcome closed() {
        if(m_manualAfterClose){
            m_manualAfterClose=false;
            m_attempts=0;
            m_state=State::Idle;
            return Outcome::None;
        }
        if(m_state==State::LostClosing || m_state==State::Connected ||
           m_state==State::Reconnecting)return nextRetry();
        if(m_state==State::Connecting) {
            m_state=State::Idle;
            return Outcome::ManualFailure;
        }
        if(m_state==State::Cancelling)m_state=State::Idle;
        return Outcome::None;
    }
    bool waiting() const { return m_state==State::RetryWaiting; }
    bool idle() const { return m_state==State::Idle; }
    bool connected() const { return m_state==State::Connected; }
    bool cancelling() const { return m_state==State::Cancelling; }
    bool starting() const { return m_state==State::Connecting || m_state==State::Reconnecting; }
private:
    Outcome nextRetry() {
        if(m_attempts>=maxRetries) {
            m_state=State::Idle;
            return Outcome::Alert;
        }
        m_state=State::RetryWaiting;
        return Outcome::Retry;
    }
    State m_state=State::Idle;
    int m_attempts=0;
    bool m_manualAfterClose=false;
};

// Passive witness of acquisition recovery, separate from the retry policy.
// A handshake or a receipt belonging to the closing session cannot finish it.
class EcuAcquisitionResume
{
public:
    enum class Phase { Idle, Closing, Waiting, AwaitReceipt };
    enum class Result { None, Confirmed, ContextMismatch, IncompleteContext };
    bool active() const {return m_phase!=Phase::Idle;}
    Phase phase() const {return m_phase;}
    void begin(){m_phase=Phase::Closing;}
    void reset(){m_phase=Phase::Idle;}
    void retryAfterClose(){
        if(active())m_phase=Phase::Waiting;
    }
    void established(){
        if(m_phase==Phase::Waiting)m_phase=Phase::AwaitReceipt;
    }
    Result receipt(bool freshNormal,bool contextKnown,bool contextMatches) const {
        if(m_phase!=Phase::AwaitReceipt||!freshNormal)return Result::None;
        if(!contextKnown)return Result::IncompleteContext;
        return contextMatches?Result::Confirmed:Result::ContextMismatch;
    }
private:
    Phase m_phase=Phase::Idle;
};

#endif
