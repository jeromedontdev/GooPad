#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "cJSON.h"

static inline unsigned goopad_refresh_default(const cJSON *item)
{
    const cJSON *widget = cJSON_GetObjectItemCaseSensitive(item, "widget");
    if (!cJSON_IsString(widget)) return 0;
    const char *kind = widget->valuestring;
    if (!strcmp(kind, "weather") || !strcmp(kind, "air_quality") || !strcmp(kind, "github")) return 60;
    if (!strcmp(kind, "weather_alerts")) return 15;
    if (!strcmp(kind, "home_state")) return 3;
    if (!strcmp(kind, "exchange_rate")) return 720;
    if (!strcmp(kind, "crypto")) return 10;
    if (!strcmp(kind, "stock")) {
        const cJSON *provider = cJSON_GetObjectItemCaseSensitive(item, "stockProvider");
        return cJSON_IsString(provider) && !strcmp(provider->valuestring, "finnhub") ? 10 : 360;
    }
    if (!strcmp(kind, "news")) {
        const cJSON *extras = cJSON_GetObjectItemCaseSensitive(item, "newsExtras");
        return cJSON_IsArray(extras) && cJSON_GetArraySize(extras) ? 15 : 60;
    }
    return 0;
}

static inline bool goopad_refresh_valid(const cJSON *item)
{
    const cJSON *foreground = cJSON_GetObjectItemCaseSensitive(item, "refreshMinutes");
    const cJSON *background = cJSON_GetObjectItemCaseSensitive(item, "backgroundRefreshMinutes");
    if ((foreground || background) && !goopad_refresh_default(item)) return false;
    return (!foreground || (cJSON_IsNumber(foreground) && foreground->valuedouble == foreground->valueint &&
                             foreground->valueint >= 1 && foreground->valueint <= 10080)) &&
           (!background || (cJSON_IsNumber(background) && background->valuedouble == background->valueint &&
                             background->valueint >= 1 && background->valueint <= 30240));
}

static inline unsigned goopad_refresh_seconds(const cJSON *item, bool visible)
{
    const cJSON *foreground = cJSON_GetObjectItemCaseSensitive(item, "refreshMinutes");
    const cJSON *background = cJSON_GetObjectItemCaseSensitive(item, "backgroundRefreshMinutes");
    unsigned minutes = cJSON_IsNumber(foreground) ? (unsigned)foreground->valueint : goopad_refresh_default(item);
    if (!visible) minutes = cJSON_IsNumber(background) ? (unsigned)background->valueint : minutes * 3;
    return minutes * 60;
}

static inline bool goopad_refresh_due(int64_t attempted, int64_t retry_at, int64_t now, unsigned interval)
{
    return now >= retry_at && (attempted < 0 || now - attempted >= interval);
}
