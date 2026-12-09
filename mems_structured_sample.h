#pragma once
#include <cstdint>
#include <string>
#include <limits>
#include <cmath>
namespace MemsStructuredSample {
// Passive display bounds only, not a sensor validity or actuator limit.
// Expand to cover a received reading; never contract within a session.
inline double expandedDisplayMax2J(double base,double previous,double value,double step,bool accepted){
    double bound=std::isfinite(previous)&&previous>base?previous:base;
    if(accepted&&std::isfinite(value)&&value>bound&&step>0)bound=std::ceil(value/step)*step;
    return bound;
}
inline double expandedDisplayMin2J(double base,double previous,double value,double step,bool accepted){
    double bound=std::isfinite(previous)&&previous<base?previous:base;
    if(accepted&&std::isfinite(value)&&value<bound&&step>0)bound=std::floor(value/step)*step;
    return bound;
}
// Preserve the historical resting needle offline and all other ECU families.
// In a live 2J view an unavailable field is not a measured zero.
inline bool drawMeasurementNeedle(bool live2J,bool unavailable){
    return !live2J||!unavailable;
}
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
// Internal plot state: a repeated, still-valid field is not a new
// sample and is not a failed read. Only explicitly verified cached
// values may use this marker. It is never a physical measurement.
inline double noNewPlotReceipt(){return std::numeric_limits<double>::infinity();}
inline bool isNoNewPlotReceipt(double value){return value==noNewPlotReceipt();}
inline bool plotCacheUnchanged(std::int64_t received,std::int64_t previous,bool changed,
                               std::uint64_t sequence,std::uint64_t previousSequence){
    if(received<=0||received!=previous||changed)return false;
    return sequence==previousSequence;
}
inline double plotReceipt2J(double value,bool valid,bool current,bool newlyReceived,bool sameReceipt){
    if(!valid||!current||!std::isfinite(value))return std::numeric_limits<double>::quiet_NaN();
    if(newlyReceived)return value;
    return sameReceipt?noNewPlotReceipt():std::numeric_limits<double>::quiet_NaN();
}
// A 2J point belongs to its own receipt, not the snapshot carrying it.
// A skipped cache has no new time; retain the preceding plot-event time
// so asynchronous fields cannot cause a spurious backwards-time break.
// Gap markers keep the row's observation time, never a measured value.
inline double plotEventTime2J(double point,std::int64_t received,std::int64_t origin,
                              double rowTime,double previousEventTime){
    if(isNoNewPlotReceipt(point))return previousEventTime;
    if(std::isfinite(point)&&received>0&&origin>0)
        return (received-origin)/1000.0;
    return rowTime;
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
// A skipped cache has no event of its own. In a rolling window its
// previous event may already have been evicted; do not extend the axis.
template<class Times,class Values> inline bool plotEventRange2J(const Times &times,const Values &values,ReplayTimeRange &range){
    bool found=false;
    for(int i=0;i<times.size()&&i<values.size();++i){
        if(isNoNewPlotReceipt(values[i])||!std::isfinite(times[i]))continue;
        const double t=times[i];
        if(!found){range.minimum=range.maximum=t;found=true;}
        else{if(t<range.minimum)range.minimum=t;if(t>range.maximum)range.maximum=t;}
    }
    return found;
}
inline bool replayTimeDiscontinuity(double previous,double current){
    return current<previous;
}
// Preserve the two internal T07 observations in the technical catalogue
// and session evidence; their mechanic-facing projection is not yet approved.
inline bool internalSelfTest2JField(const std::string &key){
    return key=="ecu_self_test_ram_positive_flag"||key=="ecu_self_test_read_guard";
}
inline bool plotColumn(const std::string &key){
    const std::string suffix="_received_at";
    return !internalSelfTest2JField(key)&&key!="frame80_raw"&&key!="frame7d_raw"&&key!="faults_raw"&&
        key!="_faults_current"&&key!="_faults_complete"&&key!="DATA_00_RAW"&&key!="DATA_06_RAW"&&
        key!="cpu32_stack_word0_raw"&&key!="cpu32_stack_word1_raw"&&
        key!="_measurement_packets"&&key!="_measurement_packets_at"&&key!="_receipt_sequence"&&
        key!="_read_refusals"&&key!="_read_refusals_at"&&
        key!="_measurement_sources"&&key!="_measurement_available"&&
        key!="_measurement_field_sequence"&&key!="_measurement_projection"&&
        !(key.size()>=suffix.size()&&key.compare(key.size()-suffix.size(),suffix.size(),suffix)==0);
}
}
