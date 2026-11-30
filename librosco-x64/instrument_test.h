#ifndef MEMS_MANAGER_INSTRUMENT_TEST_H
#define MEMS_MANAGER_INSTRUMENT_TEST_H
#include "diagnostic_reads.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Current-session D0/D1 identity, already verified by caller. Only documented
 * instrument paths are selected; an absent profile does not restrict any other
 * diagnostic operation. Caller guarantees exclusive session ownership,
 * stationary vehicle, and absence of other forced outputs. No auto reset.
 * Monitor a fresh 80/7D pair before START and repeatedly during the test.
 * A completed exchange is not a measurement of the instrument movement.
 * Any unconfirmed restoration or ambiguous start closes the serial link.
 * Callbacks must be fast, synchronous and must not reenter the session. */
enum mems_instrument_action { MEMS_INSTRUMENT_GAUGE_MIN=1, MEMS_INSTRUMENT_GAUGE_MAX=2, MEMS_INSTRUMENT_TACHOMETER=3 };
typedef struct mems_instrument_report {
    uint8_t start_attempted,start_ack,stop_attempted,stop_ack,disconnected;
    uint32_t safe_samples;
} mems_instrument_report;
ROSCO_API mems_diagnostic_result mems_manager_rosco_test_rpm_gauge(
    mems_info* info,bool kline,bool local_echo,const char* firmware,size_t length,
    uint32_t identity,uint8_t action,bool no_other_forced,
    mems_instrument_report* report,mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
