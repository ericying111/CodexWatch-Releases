#pragma once
#include <stdint.h>

namespace cw {
// A connection to the access point can succeed well before the router hands
// out an address. Apply the longer deadline only while still associated.
inline bool stationExpired(uint32_t now,uint32_t started,bool associated) {
    return now-started >= (associated ? 30000U : 10500U);
}

// Back off between complete rounds, never between saved networks in a round.
// Input skips only the pending wait. A new outage gets a fresh fast window.
class StationRetry {
    uint32_t outageAt=0, failedAt=0, waitMs=0;
    bool offline=false, waiting=false;
public:
    void reset() { *this=StationRetry{}; }
    void retryNow() { waiting=false; }

    bool ready(uint32_t now) {
        if (!offline) { outageAt=now; offline=true; }
        if (waiting && now-failedAt<waitMs) return false;
        waiting=false;
        return true;
    }

    void roundFailed(uint32_t now) {
        failedAt=now;
        waiting=true;
        // Freeze the deadline for this wait. Keep the longest delay even
        // when an uninterrupted outage lasts through a millis() wrap.
        if (waitMs==300000U) return;
        const uint32_t age=now-outageAt;
        waitMs=age<60000U   ? 12000U :
               age<300000U  ? 30000U :
               age<900000U  ? 60000U :
               age<3600000U ? 180000U : 300000U;
    }
};
}
