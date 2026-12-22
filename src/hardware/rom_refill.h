#pragma once
#include <cstdint>
namespace mda {
// Saturating check: a dry timeline MUST schedule another ROM CPU frame.
inline bool needsRomRefill(uint64_t generated, uint64_t consumed, uint64_t aheadThreshold) {
    return generated <= consumed || generated-consumed < aheadThreshold;
}
}
