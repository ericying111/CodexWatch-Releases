#pragma once

namespace cw {
struct Preset { const char *name; const char *key; const char *host; };
// Optional seeds, imported once per PC identity. Keys are 64 hex digits.
// The host hint may be empty. Never share a build, source or archive that
// contains real keys. Prefer private enrollment through the temporary AP.
static const Preset presets[] = {
    // Public builds contain only this sentinel. Pair via USB after installation.
    {nullptr, nullptr, nullptr}
};
}
