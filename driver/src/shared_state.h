#pragma once
#include <stdint.h>

// Tiny shared region: just a magic + an enable bit. The driver does
// everything else by intercepting other drivers' pose submissions, so
// the companion no longer has to ferry tracker poses through here.

static const uint32_t kSharedMagic = 0x564F4658;   // 'VXOF'
static const float    kXOffset     = 5.0f;

#if defined(_WIN32)
static const char* const kSharedName = "ViveXOffsetSharedV1";
#else
static const char* const kSharedName = "/vive_x_offset_v1";
#endif

#pragma pack(push, 1)
struct SharedState {
    uint32_t magic;
    uint32_t enabled;
    uint32_t version;
    uint32_t _pad;
};
#pragma pack(pop)

static_assert(sizeof(SharedState) == 16, "SharedState layout drifted");
