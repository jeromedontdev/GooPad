#pragma once
#include "cJSON.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t start, end;
    bool horizontal;
} goopad_icon_gradient_t;

static inline bool goopad_icon_gradient_parse(const cJSON *macro, goopad_icon_gradient_t *out)
{
    const cJSON *gradient = cJSON_GetObjectItemCaseSensitive(macro, "iconGradient");
    memset(out, 0, sizeof(*out));
    if (!gradient) return true;
    if (!cJSON_IsObject(gradient)) return false;
    const cJSON *start = cJSON_GetObjectItemCaseSensitive(gradient, "start");
    const cJSON *end = cJSON_GetObjectItemCaseSensitive(gradient, "end");
    const cJSON *direction = cJSON_GetObjectItemCaseSensitive(gradient, "direction");
    if (!cJSON_IsString(start) || strlen(start->valuestring) != 6 ||
        strspn(start->valuestring, "0123456789abcdefABCDEF") != 6 ||
        !cJSON_IsString(end) || strlen(end->valuestring) != 6 ||
        strspn(end->valuestring, "0123456789abcdefABCDEF") != 6 ||
        !cJSON_IsString(direction) ||
        (strcmp(direction->valuestring, "vertical") && strcmp(direction->valuestring, "horizontal"))) return false;
    out->start = (uint32_t)strtoul(start->valuestring, NULL, 16);
    out->end = (uint32_t)strtoul(end->valuestring, NULL, 16);
    out->horizontal = !strcmp(direction->valuestring, "horizontal");
    return true;
}

static inline void goopad_icon_gradient_apply(uint8_t *pixels, unsigned side, const goopad_icon_gradient_t *gradient)
{
    if (side < 2) return;
    unsigned range = side - 1;
    for (unsigned position = 0; position < side; position++) {
        unsigned rgb[3];
        for (unsigned c = 0; c < 3; c++) {
            unsigned shift = 16 - c * 8;
            unsigned start = (gradient->start >> shift) & 255, end = (gradient->end >> shift) & 255;
            rgb[c] = (start * (range - position) + end * position + range / 2) / range;
        }
        uint16_t color = (uint16_t)((rgb[0] >> 3) << 11 | (rgb[1] >> 2) << 5 | (rgb[2] >> 3));
        for (unsigned other = 0; other < side; other++) {
            unsigned offset = (gradient->horizontal ? other * side + position : position * side + other) * 2;
            pixels[offset] = color & 255;
            pixels[offset + 1] = color >> 8;
        }
    }
}
