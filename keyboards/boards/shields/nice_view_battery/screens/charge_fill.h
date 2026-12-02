#pragma once

#include <stdint.h>

struct charge_span {
    int start;
    int end;
};

/* Raw X increases toward the physical top on both Temporal halves. */
static inline struct charge_span charge_unfilled_span(int width, unsigned int level) {
    if (level > 100) level = 100;
    const int filled = (width * (int)level + 50) / 100;
    return (struct charge_span){filled, width};
}

static inline void charge_invert_l8(uint8_t *data, int width, int height, uint32_t stride,
                                    int canvas_x, struct charge_span span) {
    int start = span.start - canvas_x;
    int end = span.end - canvas_x;
    if (start < 0) start = 0;
    if (end > width) end = width;
    for (int y = 0; y < height; y++) {
        for (int x = start; x < end; x++) {
            data[y * stride + x] = (uint8_t)~data[y * stride + x];
        }
    }
}
