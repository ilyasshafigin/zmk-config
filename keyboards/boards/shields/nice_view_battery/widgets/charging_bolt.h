#pragma once

#include <stdbool.h>
#include <stdint.h>

/* Test pixel centers against the approved polygon in physical portrait coordinates. */
static inline bool charging_bolt_contains(int x, int y) {
    static const int vertices[][2] = {
        {42, 47}, {13, 90}, {31, 90}, {25, 121}, {56, 77}, {37, 77},
    };
    const int px = 2 * x + 1;
    const int py = 2 * y + 1;
    bool inside = false;
    for (int i = 0, j = 5; i < 6; j = i++) {
        const int ax = 2 * vertices[i][0], ay = 2 * vertices[i][1];
        const int bx = 2 * vertices[j][0], by = 2 * vertices[j][1];
        if ((ay > py) != (by > py)) {
            const int cross = (bx - ax) * (py - ay) - (px - ax) * (by - ay);
            if ((by > ay) ? cross > 0 : cross < 0) inside = !inside;
        }
    }
    return inside;
}

/* Middle canvas: physical x = raw y, physical y = 151 - local raw x. */
static inline void charging_bolt_render(uint8_t *data, int width, int height, uint32_t stride,
                                        bool foreground_white) {
    const uint8_t foreground = foreground_white ? 255 : 0;
    const uint8_t background = foreground_white ? 0 : 255;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            data[y * stride + x] = charging_bolt_contains(y, 151 - x) ? foreground : background;
        }
    }
}
