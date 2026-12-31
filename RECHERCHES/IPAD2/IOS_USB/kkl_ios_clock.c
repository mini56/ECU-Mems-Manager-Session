#ifdef __APPLE__
#include <mach/mach_time.h>
#include <stdint.h>
uint64_t kkl_mach_millis(void) {
    mach_timebase_info_data_t tb;
    if(mach_timebase_info(&tb)!=0 || !tb.denom)return 0;
    uint64_t ticks=mach_absolute_time();
    /* Quotient/remainder avoids overflowing when converting nanoseconds. */
    uint64_t q=ticks/tb.denom,r=ticks%tb.denom;
    return (q/1000000)*tb.numer+
           ((q%1000000)*tb.numer+r*(uint64_t)tb.numer/tb.denom)/1000000;
}
#endif
