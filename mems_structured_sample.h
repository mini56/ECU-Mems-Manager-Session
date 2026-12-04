#pragma once
#include <cstdint>
#include <string>
namespace MemsStructuredSample {
inline bool fresh(std::int64_t received,std::int64_t now){
    return received>0&&now>=received&&now-received<=3000;
}
inline bool newReceipt(std::int64_t received,std::int64_t previous){
    return received>0&&received>previous;
}
// Independent receipts can share a millisecond; a different value at that
// time remains a receipt. A stale or unchanged cache is still rejected.
inline bool newNumericReceipt(std::int64_t received,std::int64_t previous,bool changedAtSameTime){
    return newReceipt(received,previous)||(received>0&&received==previous&&changedAtSameTime);
}
// Packet sequence distinguishes independently received identical values
// even when the wall clock has not advanced (or was adjusted backwards).
// An equal sequence is the same cached field, never a new observation.
inline bool newFieldReceipt(std::int64_t received,std::int64_t previous,bool changedAtSameTime,
                            std::uint64_t sequence,std::uint64_t previousSequence){
    if(received<=0)return false;
    if(sequence>0)return sequence>previousSequence;
    return newNumericReceipt(received,previous,changedAtSameTime);
}
// Journal order is acquisition order, not necessarily wall-clock order.
// Preserve all recorded instants; a backwards clock jump breaks a curve
// segment rather than deleting the sample or inventing elapsed time.
struct ReplayTimeRange {
    double minimum=0,maximum=0;
};
template<class Times> inline ReplayTimeRange replayTimeRange(const Times &times){
    ReplayTimeRange range;
    bool first=true;
    for(double t:times){
        if(first){range.minimum=range.maximum=t;first=false;}
        else{if(t<range.minimum)range.minimum=t;if(t>range.maximum)range.maximum=t;}
    }
    return range;
}
inline bool replayTimeDiscontinuity(double previous,double current){
    return current<previous;
}
inline bool plotColumn(const std::string &key){
    const std::string suffix="_received_at";
    return key!="frame80_raw"&&key!="frame7d_raw"&&key!="faults_raw"&&
        key!="_faults_current"&&key!="_faults_complete"&&key!="DATA_00_RAW"&&key!="DATA_06_RAW"&&
        key!="cpu32_stack_word0_raw"&&key!="cpu32_stack_word1_raw"&&
        key!="_measurement_packets"&&key!="_measurement_packets_at"&&key!="_receipt_sequence"&&
        key!="_read_refusals"&&key!="_read_refusals_at"&&
        key!="_measurement_sources"&&key!="_measurement_available"&&
        key!="_measurement_field_sequence"&&key!="_measurement_projection"&&
        !(key.size()>=suffix.size()&&key.compare(key.size()-suffix.size(),suffix.size(),suffix)==0);
}
}
