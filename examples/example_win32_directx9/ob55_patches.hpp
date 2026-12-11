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

// Emulator bypass (external) #1: rewrites the first eight bytes of the signature — a `mov r0, r0`
// (0x00 0x00 0xA0 0xE3) followed by a branch (0x1E 0xFF 0x2F 0xE1). The remaining 40 bytes are
// untouched, so the surrounding code path keeps matching after the write.
inline constexpr unsigned char bypass_external_1_search[] = {
    0x30, 0x48, 0x2D, 0xE9, 0x0C, 0x41, 0x9F, 0xE5,
    0x04, 0x40, 0x8F, 0xE0, 0x00, 0x00, 0xD4, 0xE5,
    0x00, 0x00, 0x50, 0xE3, 0x07, 0x00, 0x00, 0x1A,
    0xFC, 0x00, 0x9F, 0xE5, 0x00, 0x00, 0x9F, 0xE7,
    0x35, 0xD8, 0xB5, 0xEB, 0xF4, 0x00, 0x9F, 0xE5,
    0x00, 0x00, 0x9F, 0xE7, 0x32, 0xD8, 0xB5, 0xEB,
};
inline constexpr unsigned char bypass_external_1_replace[] = {
    0x00, 0x00, 0xA0, 0xE3, 0x1E, 0xFF, 0x2F, 0xE1,
};

// Emulator bypass (external) #2: same eight-byte replacement applied at a second, independent
// signature (32 bytes, different trailing register encoding `DC 01 9F E5`).
inline constexpr unsigned char bypass_external_2_search[] = {
    0xF0, 0x4B, 0x2D, 0xE9, 0xF0, 0x51, 0x9F, 0xE5,
    0x00, 0x40, 0xA0, 0xE1, 0x05, 0x50, 0x8F, 0xE0,
    0x00, 0x00, 0xD5, 0xE5, 0x00, 0x00, 0x50, 0xE3,
    0x07, 0x00, 0x00, 0x1A, 0xDC, 0x01, 0x9F, 0xE5,
};
inline constexpr unsigned char bypass_external_2_replace[] = {
    0x00, 0x00, 0xA0, 0xE3, 0x1E, 0xFF, 0x2F, 0xE1,
};

// Speed hack: replaces the first two occurrences of `02 2B 07 3D` (12 bytes) with `E3 A5 9B 3C`
// twice. The third occurrence and the trailing `00 00 00 00 9B 6C F2 41` are unchanged, and the
// total length stays 20 bytes, so the write is a straight in-place substitution at offset 0.
inline constexpr unsigned char speed_hack_search[] = {
    0x02, 0x2B, 0x07, 0x3D, 0x02, 0x2B, 0x07, 0x3D, 0x02, 0x2B, 0x07, 0x3D,
    0x00, 0x00, 0x00, 0x00, 0x9B, 0x6C, 0xF2, 0x41,
};
inline constexpr unsigned char speed_hack_replace[] = {
    0xE3, 0xA5, 0x9B, 0x3C, 0xE3, 0xA5, 0x9B, 0x3C, 0x02, 0x2B, 0x07, 0x3D,
    0x00, 0x00, 0x00, 0x00, 0x9B, 0x6C, 0xF2, 0x41,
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
static_assert(sizeof(bypass_external_1_search) == 48 && sizeof(bypass_external_1_replace) == 8);
static_assert(sizeof(bypass_external_2_search) == 32 && sizeof(bypass_external_2_replace) == 8);
static_assert(sizeof(speed_hack_search) == 20 && sizeof(speed_hack_replace) == 20);

// The build tag is free-form metadata and is not read by the loader; the labels below mirror the
// module headings the byte sets arrived under. Rename them to "OB55" if they target the same build
// as the two entries above.
inline constexpr Patch patches[] = {
    { "GUEST RESET", "OB55", guest_reset_search, sizeof(guest_reset_search), 0,
      guest_reset_replace, sizeof(guest_reset_replace) },
    { "Aim Fov", "OB55", aim_fov_search, sizeof(aim_fov_search), 12,
      aim_fov_replace, sizeof(aim_fov_replace) },
    { "Emulator Bypass (External) #1", "EXTERNAL", bypass_external_1_search, sizeof(bypass_external_1_search), 0,
      bypass_external_1_replace, sizeof(bypass_external_1_replace) },
    { "Emulator Bypass (External) #2", "EXTERNAL", bypass_external_2_search, sizeof(bypass_external_2_search), 0,
      bypass_external_2_replace, sizeof(bypass_external_2_replace) },
    { "Speed Hack", "SPEED HACK", speed_hack_search, sizeof(speed_hack_search), 0,
      speed_hack_replace, sizeof(speed_hack_replace) },
};

} // namespace ob55
