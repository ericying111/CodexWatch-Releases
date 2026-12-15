#pragma once
#include <stdint.h>

namespace cw {
// A connection to the access point can succeed well before the router hands
// out an address. Apply the longer deadline only while still associated.
inline bool stationExpired(uint32_t now,uint32_t started,bool associated) {
    return now-started >= (associated ? 30000U : 10500U);
}
}
