#pragma once
#include "goopad_gradient.h"
#include <math.h>

typedef goopad_gradient_t goopad_icon_gradient_t;
typedef struct {
    uint32_t color;
    unsigned width;
} goopad_icon_outline_t;

static inline bool goopad_icon_gradient_parse(const cJSON *macro, goopad_icon_gradient_t *out)
{
    const cJSON *gradient = cJSON_GetObjectItemCaseSensitive(macro, "iconGradient");
    memset(out, 0, sizeof(*out));
    if (!gradient) return true;
    if (!cJSON_IsObject(gradient)) return false;
    const cJSON *direction = cJSON_GetObjectItemCaseSensitive(gradient, "direction");
    const cJSON *stops = cJSON_GetObjectItemCaseSensitive(gradient, "stops");
    if (stops) return direction && goopad_gradient_parse_fields(stops, direction, out);
    const cJSON *start = cJSON_GetObjectItemCaseSensitive(gradient, "start");
    const cJSON *end = cJSON_GetObjectItemCaseSensitive(gradient, "end");
    if (!cJSON_IsString(start) || strlen(start->valuestring) != 6 ||
        strspn(start->valuestring, "0123456789abcdefABCDEF") != 6 ||
        !cJSON_IsString(end) || strlen(end->valuestring) != 6 ||
        strspn(end->valuestring, "0123456789abcdefABCDEF") != 6 ||
        !cJSON_IsString(direction) ||
        (strcmp(direction->valuestring, "vertical") && strcmp(direction->valuestring, "horizontal"))) return false;
    out->colors[0] = (uint32_t)strtoul(start->valuestring, NULL, 16);
    out->colors[1] = (uint32_t)strtoul(end->valuestring, NULL, 16);
    out->positions[1] = 100;
    out->count = 2;
    out->direction = !strcmp(direction->valuestring, "horizontal") ? GOOPAD_GRADIENT_HORIZONTAL : GOOPAD_GRADIENT_VERTICAL;
    return true;
}

static inline bool goopad_icon_outline_parse(const cJSON *macro, goopad_icon_outline_t *out)
{
    const cJSON *outline = cJSON_GetObjectItemCaseSensitive(macro, "iconOutline");
    memset(out, 0, sizeof(*out));
    if (!outline) return true;
    if (!cJSON_IsObject(outline)) return false;
    const cJSON *width = cJSON_GetObjectItemCaseSensitive(outline, "width");
    const cJSON *color = cJSON_GetObjectItemCaseSensitive(outline, "color");
    if (!cJSON_IsNumber(width) || width->valuedouble != width->valueint ||
        width->valueint < 0 || width->valueint > 4 ||
        !cJSON_IsString(color) || strlen(color->valuestring) != 6 ||
        strspn(color->valuestring, "0123456789abcdefABCDEF") != 6) return false;
    out->width = (unsigned)width->valueint;
    out->color = (uint32_t)strtoul(color->valuestring, NULL, 16);
    return true;
}

static inline uint16_t goopad_icon_rgb565(uint32_t color)
{
    return (uint16_t)(((color >> 19) & 31) << 11 | ((color >> 10) & 63) << 5 | ((color >> 3) & 31));
}

static inline void goopad_icon_gradient_apply(uint8_t *pixels, unsigned side, const goopad_icon_gradient_t *gradient)
{
    if (side < 2 || gradient->count < 2) return;
    for (unsigned y = 0; y < side; y++) for (unsigned x = 0; x < side; x++) {
        unsigned position;
        if (gradient->direction == GOOPAD_GRADIENT_CIRCLE) {
            float dx = (float)(2 * (int)x - (int)side + 1), dy = (float)(2 * (int)y - (int)side + 1);
            position = (unsigned)(sqrtf((dx * dx + dy * dy) / 2.0f) * 10000.0f / (side - 1) + 0.5f);
        } else {
            unsigned coordinate = gradient->direction == GOOPAD_GRADIENT_HORIZONTAL ? x : y;
            position = (coordinate * 10000 + (side - 1) / 2) / (side - 1);
        }
        if (position > 10000) position = 10000;
        unsigned stop = 1;
        while (stop + 1 < gradient->count && position > gradient->positions[stop] * 100u) stop++;
        unsigned lo = gradient->positions[stop - 1] * 100u, hi = gradient->positions[stop] * 100u;
        uint32_t color = 0;
        for (unsigned shift = 0; shift <= 16; shift += 8) {
            unsigned a = (gradient->colors[stop - 1] >> shift) & 255, b = (gradient->colors[stop] >> shift) & 255;
            color |= ((a * (hi - position) + b * (position - lo) + (hi - lo) / 2) / (hi - lo)) << shift;
        }
        uint16_t value = goopad_icon_rgb565(color);
        unsigned offset = (y * side + x) * 2;
        pixels[offset] = value & 255;
        pixels[offset + 1] = value >> 8;
    }
}

/* Scratch holds one alpha plane plus a bounded sliding-maximum queue. */
static inline bool goopad_icon_outline_apply(const uint8_t *source, unsigned side, unsigned radius,
                                              uint32_t color, uint8_t *dest, uint8_t *scratch)
{
    unsigned size = side + 2 * radius, count = size * size, source_count = side * side;
    if (!side || size > 255) return false;
    const uint8_t *alpha = source + source_count * 2;
    uint8_t *out_alpha = dest + count * 2, *queue = scratch + count;
    uint16_t outline = goopad_icon_rgb565(color);
    for (unsigned y = 0; y < size; y++) {
        unsigned head = 0, tail = 0, next = 0;
        if (y >= radius && y < radius + side) {
            const uint8_t *row = alpha + (y - radius) * side;
            for (unsigned x = 0; x < size; x++) {
                unsigned left = x > 2 * radius ? x - 2 * radius : 0, right = x < side ? x : side - 1;
                while (next <= right) {
                    while (tail > head && row[queue[tail - 1]] <= row[next]) tail--;
                    queue[tail++] = (uint8_t)next++;
                }
                while (tail > head && queue[head] < left) head++;
                scratch[y * size + x] = tail > head ? row[queue[head]] : 0;
            }
        } else {
            memset(scratch + y * size, 0, size);
        }
    }
    for (unsigned x = 0; x < size; x++) {
      unsigned head = 0, tail = 0, next = 0;
      for (unsigned y = 0; y < size; y++) {
        unsigned top = y > radius ? y - radius : 0, bottom = y + radius < size ? y + radius : size - 1;
        while (next <= bottom) {
            while (tail > head && scratch[queue[tail - 1] * size + x] <= scratch[next * size + x]) tail--;
            queue[tail++] = (uint8_t)next++;
        }
        while (tail > head && queue[head] < top) head++;
        unsigned maximum = scratch[queue[head] * size + x];
        unsigned original = 0, source_index = 0;
        if (x >= radius && x < radius + side && y >= radius && y < radius + side) {
            source_index = (y - radius) * side + x - radius;
            original = alpha[source_index];
        }
        unsigned offset = y * size + x;
        /* Composite the original antialiased pixel over the dilated outline. */
        unsigned combined = original + (maximum * (255 - original) + 127) / 255;
        uint16_t foreground = original ? (uint16_t)(source[source_index * 2] | source[source_index * 2 + 1] << 8) : 0;
        unsigned back = combined - original;
        unsigned r = combined ? (((foreground >> 11) * original + (outline >> 11) * back + combined / 2) / combined) : 0;
        unsigned g = combined ? ((((foreground >> 5) & 63) * original + ((outline >> 5) & 63) * back + combined / 2) / combined) : 0;
        unsigned b = combined ? (((foreground & 31) * original + (outline & 31) * back + combined / 2) / combined) : 0;
        uint16_t value = (uint16_t)(r << 11 | g << 5 | b);
        dest[offset * 2] = value & 255;
        dest[offset * 2 + 1] = value >> 8;
        out_alpha[offset] = (uint8_t)combined;
      }
    }
    return true;
}
