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
