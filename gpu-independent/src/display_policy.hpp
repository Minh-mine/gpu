// New portable policy module. Distributed under the accompanying LICENSE.
#pragma once
#include <stdint.h>
namespace gpu {
// Units are layout metadata, not monitor dimensions. No rounding is allowed.
inline bool convertStride(uint32_t value, uint32_t sourceUnit,
                          uint32_t targetUnit, uint32_t& result) noexcept {
    if (!value || !sourceUnit || !targetUnit) return false;
    const uint64_t bytes = uint64_t(value) * sourceUnit;
    const uint64_t converted = bytes / targetUnit;
    if (bytes % targetUnit || converted > UINT32_MAX) return false;
    result = static_cast<uint32_t>(converted);
    return true;
}
inline bool acceptWidth(uint32_t width, uint32_t limit) noexcept {
    return width && (!limit || width <= limit);
}

// All device values must come from a validated firmware/driver snapshot.
struct Surface {
    uint32_t width, height, bytesPerPixel, pitchBytes, strideUnitBytes;
    uint64_t allocationBytes;
};
struct Timing {
    uint32_t width, height, horizontalTotal, verticalTotal;
    uint64_t pixelClockHz;
};
struct Mode { uint32_t id, depth; Timing timing; };
inline bool valid(const Timing& t) noexcept {
    return t.width && t.height && t.pixelClockHz &&
        t.horizontalTotal >= t.width && t.verticalTotal >= t.height;
}
inline bool stride(const Surface& s, uint32_t& units) noexcept {
    if (!s.width || !s.height || !s.bytesPerPixel || !s.strideUnitBytes) return false;
    const uint64_t row = uint64_t(s.width) * s.bytesPerPixel;
    const uint64_t size = uint64_t(s.pitchBytes) * s.height;
    if (row > s.pitchBytes || size > s.allocationBytes ||
        s.pitchBytes % s.strideUnitBytes) return false;
    units = s.pitchBytes / s.strideUnitBytes;
    return true;
}
// Match an actual enumerated mode; never synthesize an Apple mode identifier.
// Reject ambiguity instead of silently selecting an arbitrary mode/depth.
inline bool bootMode(const Timing& firmware, const Mode* modes,
                     uint32_t count, Mode& out) noexcept {
    if (!valid(firmware) || !modes) return false;
    const Mode* match = nullptr;
    for (uint32_t i = 0; i < count; ++i) {
        const auto& t = modes[i].timing;
        if (valid(t) && t.width == firmware.width && t.height == firmware.height &&
            t.horizontalTotal == firmware.horizontalTotal &&
            t.verticalTotal == firmware.verticalTotal && t.pixelClockHz == firmware.pixelClockHz) {
            if (match) return false;
            match = &modes[i];
        }
    }
    if (!match) return false;
    out = *match;
    return true;
}
}
