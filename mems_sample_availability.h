#pragma once
// Protected by the interface data mutex, independently of transport state.
class MemsSampleAvailability {
public:
    void invalidate(){complete_=false;}
    void publishComplete(){complete_=true;}
    bool legacyAvailable(bool connected) const{return connected&&complete_;}
private:
    bool complete_=false;
};

// Identity discovery is optional enrichment of an already acquired session.
// This state never grants permission to read or controls data availability.
class MemsOptionalIdentityRead {
public:
    void noteDiagnosticReceipt(){received_=true;}
    bool takeIfEligible(bool eligible){
        if(!received_||attempted_||!eligible)return false;
        attempted_=true;return true;
    }
private:
    bool received_=false,attempted_=false;
};
