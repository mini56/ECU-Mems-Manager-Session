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
inline bool plotColumn(const std::string &key){
    const std::string suffix="_received_at";
    return key!="frame80_raw"&&key!="frame7d_raw"&&key!="faults_raw"&&
        key!="_faults_current"&&key!="_faults_complete"&&key!="DATA_00_RAW"&&key!="DATA_06_RAW"&&
        key!="_measurement_packets"&&key!="_measurement_packets_at"&&key!="_receipt_sequence"&&
        key!="_read_refusals"&&key!="_read_refusals_at"&&
        key!="_measurement_sources"&&key!="_measurement_available"&&
        !(key.size()>=suffix.size()&&key.compare(key.size()-suffix.size(),suffix.size(),suffix)==0);
}
}
