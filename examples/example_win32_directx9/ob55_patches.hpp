#pragma once

#include <cstddef>

// OB55 byte-level feature definitions.
//
// This header is deliberately platform-neutral: it only stores bytes and offsets. The panel itself
// does not scan or write process memory; the tables keep the search/replace patterns beside the
// controls they describe so the feature metadata stays complete and reviewable. ob55_apply.hpp holds
// the optional Windows-side loader that locates and applies these entries at runtime.
namespace ob55 {

struct Patch {
    const char* name;
    const char* build;
    const unsigned char* search;
    std::size_t search_size;
    std::size_t replace_offset; // byte offset within `search` where `replace` begins
    const unsigned char* replace;
    std::size_t replace_size;
};

// A loader scans for `search`, then writes `replace_size` bytes at `match + replace_offset`. The
// replacement may be shorter than the search (Aim FOV rewrites only its trailing four bytes), so
// a loader must not overwrite bytes beyond the replacement.

// Guest Reset: enables the guest-account reset path. The leading two instructions are rewritten
// to `mov w0, #1` (0x01 0x00 0xA0 0xE3) followed by 0x1E 0xFF 0x2F 0xE1; the remaining 25
// bytes are the surrounding control-flow signature and are copied unchanged.
inline constexpr unsigned char guest_reset_search[] = {
    0x10, 0x40, 0x2D, 0xE9, 0xD0, 0x40, 0x9F, 0xE5,
    0x04, 0x40, 0x8F, 0xE0, 0x00, 0x00, 0xD4, 0xE5,
    0x00, 0x00, 0x50, 0xE3, 0x04, 0x00, 0x00, 0x1A,
    0xC0, 0x00, 0x9F, 0xE5, 0x00, 0x00, 0x9F, 0xE7,
    0xF1,
};
inline constexpr unsigned char guest_reset_replace[] = {
    0x01, 0x00, 0xA0, 0xE3, 0x1E, 0xFF, 0x2F, 0xE1,
    0x04, 0x40, 0x8F, 0xE0, 0x00, 0x00, 0xD4, 0xE5,
    0x00, 0x00, 0x50, 0xE3, 0x04, 0x00, 0x00, 0x1A,
    0xC0, 0x00, 0x9F, 0xE5, 0x00, 0x00, 0x9F, 0xE7,
    0xF1,
};

// Aim FOV: rewrites the trailing 1.0f constant at offset 12 to +infinity. The preceding floats
// (3.0f, 45.0f, 0.0f) are unchanged; only the final four bytes are replaced.
inline constexpr unsigned char aim_fov_search[] = {
    0x00, 0x00, 0x40, 0x40,
    0x00, 0x00, 0x70, 0x42,
    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xC0, 0x3F,
};
inline constexpr unsigned char aim_fov_replace[] = {
    0x00, 0x00, 0xC0, 0x7F,
};

static_assert(sizeof(guest_reset_search) == 33 && sizeof(guest_reset_replace) == 33);
static_assert(sizeof(aim_fov_search) == 16 && sizeof(aim_fov_replace) == 4);
static_assert(12 + sizeof(aim_fov_replace) == sizeof(aim_fov_search));

inline constexpr Patch patches[] = {
    { "GUEST RESET", "OB55", guest_reset_search, sizeof(guest_reset_search), 0,
      guest_reset_replace, sizeof(guest_reset_replace) },
    { "Aim Fov", "OB55", aim_fov_search, sizeof(aim_fov_search), 12,
      aim_fov_replace, sizeof(aim_fov_replace) },
};

} // namespace ob55
