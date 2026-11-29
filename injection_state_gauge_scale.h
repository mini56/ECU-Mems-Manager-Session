#ifndef INJECTION_STATE_GAUGE_SCALE_H
#define INJECTION_STATE_GAUGE_SCALE_H

#include <cstdint>

// Raw state may be an 8-bit counter or a 16-bit state word. Keep the
// readable 0..40 scale until it is exceeded; expand in 1/2/5 steps so
// the forty minor ticks always represent integral raw values.
inline unsigned injectionStateGaugeMaximum(std::uint16_t raw,
                                           unsigned currentMaximum=40u)
{
    unsigned decade=40u;
    while(raw>decade*5u)decade*=10u;
    const unsigned required=raw<=decade?decade:raw<=decade*2u?decade*2u:decade*5u;
    return required>currentMaximum?required:currentMaximum;
}

// A received incremental counter needs a previous sample to establish activity.
// Profiles without a counter retain their existing calculated transient value.
inline bool injectionTransientGaugeAvailable(bool stateReceived,bool stateKnown)
{
    return !stateReceived||stateKnown;
}

#endif
