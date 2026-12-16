#pragma once
#include <stdint.h>

namespace cw {
constexpr uint32_t sweepInterval(bool dimmed) { return dimmed ? 67U : 20U; }
constexpr uint32_t patchDeadline(bool dimmed) { return dimmed ? 100U : 65U; }
constexpr int tipMargin(bool dimmed) { return dimmed ? 12 : 11; }

// Keep servicing the radio at the original poll deadline. Use short waits
// during a response, a key debounce, or a vibration (including pulse gaps).
inline uint32_t idleWait(bool urgent, bool connected, bool awaiting,
                         uint32_t pollAge, uint32_t period) {
    if (urgent) return 5U;
    if (!connected) return 100U;
    if (pollAge>=period) return 1U;
    const uint32_t cap=awaiting ? 12U : 100U;
    return period-pollAge < cap ? period-pollAge : cap;
}
}
