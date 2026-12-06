#pragma once

#include <stdbool.h>
#include "cJSON.h"

typedef struct {
    int zoom;
    int x;
    int y;
} goopad_visual_t;

static inline bool goopad_visual_parse(const cJSON *macro, goopad_visual_t *visual)
{
    const char *keys[] = {"visualZoom", "visualOffsetX", "visualOffsetY"};
    int values[] = {100, 0, 0};
    for (unsigned i = 0; i < 3; i++) {
        const cJSON *item = cJSON_GetObjectItemCaseSensitive(macro, keys[i]);
        if (!item) continue;
        int minimum = i == 0 ? 25 : -100;
        int maximum = i == 0 ? 400 : 100;
        if (!cJSON_IsNumber(item) || item->valuedouble < minimum ||
            item->valuedouble > maximum || item->valuedouble != item->valueint) return false;
        values[i] = item->valueint;
    }
    *visual = (goopad_visual_t){values[0], values[1], values[2]};
    return true;
}
