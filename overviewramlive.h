#ifndef OVERVIEW_RAM_LIVE_H
#define OVERVIEW_RAM_LIVE_H

#include "mems16na_session_evidence.h"
#include "rosco.h"

class MainWindow;

namespace MemsOverview {
struct Dwell {
    bool available;
    double milliseconds;
    Dwell(bool present=false,double ms=0):available(present),milliseconds(ms){}
};
// Same historical scale for a complete ordinary receipt and for its
// independently received 80/17-18 word. Never read an absent byte.
inline Dwell ordinaryDwell(const Mems16Na::SessionEvidence &s,const mems_data *complete){
    if(complete&&!s.incompleteReceipt())return {true,double(complete->coil_time)*0.002};
    const auto a=s.frame80();
    if(a.bytes&&a.size>24)return {true,double(Mems16Na::word(a,23))*0.002};
    return {};
}
}

// Binds normal ECU frame data to the native Overview display once.
void initializeOverviewLive(MainWindow *window);

#endif
