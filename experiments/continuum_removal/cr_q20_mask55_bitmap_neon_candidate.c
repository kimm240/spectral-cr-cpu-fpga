#include "cr_q20_mask55.h"
#include <limits.h>
#include <string.h>
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif
#define B 55u

int cr_q20_mask55_select(const uint8_t *mask, size_t count,
                         uint32_t *indices, size_t capacity, size_t *selected) {
    if (!selected || count > UINT32_MAX || count > SIZE_MAX/B ||
        (count && !mask)) return -1;
    /* Small images use a private bitmap to avoid a second mask-cube scan.
       The first scan still checks every byte before any caller-visible write. */
    if (count <= 4096) {
        uint8_t bits[512] = {0};
        size_t n = 0;
        for (size_t p = 0; p < count; ++p) {
            unsigned any = 0, invalid = 0;
#if defined(__ARM_NEON)
            const uint8_t *pixel = mask + p*B;
            uint8x16_t a = vld1q_u8(pixel);
            uint8x16_t b = vld1q_u8(pixel + 16);
            uint8x16_t c = vld1q_u8(pixel + 32);
            uint8x16_t vector_bits = vorrq_u8(vorrq_u8(a,b),c);
            uint64x2_t wide = vreinterpretq_u64_u8(vector_bits);
            uint64_t combined = vgetq_lane_u64(wide,0) | vgetq_lane_u64(wide,1);
            any |= (combined != 0);
            invalid |= (combined & UINT64_C(0xfefefefefefefefe)) != 0;
            for (unsigned i = 48; i < B; ++i) {
                unsigned v = pixel[i];
                any |= v;
                invalid |= v & ~1u;
            }
#else
            for (unsigned b = 0; b < B; ++b) {
                unsigned v = mask[p*B+b];
                any |= v;
                invalid |= v & ~1u;
            }
#endif
            if (invalid) return -1;
            if (!any) { bits[p >> 3] |= (uint8_t)(1u << (p & 7)); ++n; }
        }
        if (n > capacity || (n && !indices)) return -1;
        size_t j = 0;
        for (size_t p = 0; p < count; ++p)
            if (bits[p >> 3] & (1u << (p & 7))) indices[j++] = (uint32_t)p;
        *selected = n;
        return 0;
    }
    size_t n = 0;
    for (size_t p = 0; p < count; ++p) {
        unsigned any = 0;
        for (unsigned b = 0; b < B; ++b) {
            unsigned v = mask[p*B+b];
            if (v > 1) return -1;
            any |= v;
        }
        n += !any;
    }
    if (n > capacity || (n && !indices)) return -1;
    size_t j = 0;
    for (size_t p = 0; p < count; ++p) {
        unsigned any = 0;
        for (unsigned b = 0; b < B; ++b) any |= mask[p*B+b];
        if (!any) indices[j++] = (uint32_t)p;
    }
    *selected = n;
    return 0;
}

static int check_indices(const uint32_t *indices, size_t lanes, size_t count) {
    if (lanes > 4 || (lanes && !indices) || count > SIZE_MAX/(B*sizeof(uint32_t))) return -1;
    for (size_t i = 0; i < lanes; ++i)
        if (indices[i] >= count || (i && indices[i] <= indices[i-1])) return -1;
    return 0;
}
int cr_q20_mask55_gather4(const uint16_t *pixels, size_t count,
                          const uint32_t *indices, size_t lanes, uint16_t *batch) {
    if (check_indices(indices, lanes, count) || !lanes || !pixels || !batch) return -1;
    for (size_t i = 0; i < 4; ++i)
        memcpy(batch + i*B, pixels + (size_t)indices[i < lanes ? i : 0]*B, B*sizeof(*batch));
    return 0;
}
int cr_q20_mask55_scatter4(const uint32_t *batch, const uint32_t *indices,
                           size_t lanes, uint32_t *image, size_t count) {
    if (check_indices(indices, lanes, count) || (lanes && (!batch || !image))) return -1;
    for (size_t i = 0; i < lanes; ++i)
        memcpy(image + (size_t)indices[i]*B, batch + i*B, B*sizeof(*image));
    return 0;
}
