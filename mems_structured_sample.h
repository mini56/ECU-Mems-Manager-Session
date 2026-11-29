#pragma once
#include <cstdint>
#include <string_view>
namespace MemsStructuredSample {
inline bool fresh(std::int64_t received,std::int64_t now){
    return received>0&&now>=received&&now-received<=3000;
}
inline bool plotColumn(std::string_view key){
    constexpr std::string_view suffix="_received_at";
    return key!="frame80_raw"&&key!="frame7d_raw"&&
        !(key.size()>=suffix.size()&&key.substr(key.size()-suffix.size())==suffix);
}
}
