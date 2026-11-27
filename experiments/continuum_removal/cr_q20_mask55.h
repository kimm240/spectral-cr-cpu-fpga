#ifndef CR_Q20_MASK55_H
#define CR_Q20_MASK55_H
#include <stddef.h>
#include <stdint.h>

/* Pixel-major 55-byte binary mask. A pixel is eligible iff all bytes are 0.
 * Invalid mask values and insufficient capacity reject before any writes.
 * Buffers must not overlap. Indices retain increasing original pixel order.
 * No interpretation of EnMAP 2D flags or sensor calibration is implied. */
int cr_q20_mask55_select(const uint8_t *mask, size_t count,
                         uint32_t *indices, size_t capacity, size_t *selected);
/* Build four spectra from selected indices; pad the last batch by repeating
 * its first valid lane. The caller must discard lanes >= valid_lanes. */
int cr_q20_mask55_gather4(const uint16_t *pixels, size_t pixel_count,
                          const uint32_t *indices, size_t valid_lanes,
                          uint16_t *batch);
/* Write only valid lanes to original positions; reject duplicate or unordered
 * indices and out-of-bounds indices before writing anything. */
int cr_q20_mask55_scatter4(const uint32_t *batch, const uint32_t *indices,
                           size_t valid_lanes, uint32_t *image, size_t pixel_count);
#endif
