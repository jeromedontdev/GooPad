#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "goopad_refresh.h"
#define GOOPAD_NEWS_TEXT_BYTES 640
#include "state.inc"
static live_refresh_t refresh[32];
static unsigned next_widget, source_counts[32];
static int64_t next[32], now = 100, next_nws_request;
static const char *kinds[32];
static char readings[32][640];
static const char *goopad_news_extra_url(const cJSON *extras, unsigned index)
{ (void)extras; (void)index; return "https://example.invalid/feed"; }
static size_t strlcpy(char *out, const char *in, size_t capacity)
{ size_t size = strlen(in); if (capacity) snprintf(out, capacity, "%s", in); return size; }
static int64_t esp_timer_get_time(void) { return now * 1000000; }
static void set_live_text(unsigned i, const char *text) { strlcpy(readings[i], text, sizeof(readings[i])); }
static void set_live_waiting(unsigned i, const char *text) { set_live_text(i, text); }
static void publish(unsigned i, unsigned source, unsigned sources, bool valid_data, const char *text)
{
    bool good = false, weather_valid = valid_data;
    const char *kind = kinds[i];
    for (unsigned j = 0; j < sources; j++) good |= refresh[i].good[j];
#include "publish.inc"
}
static void rotate_news(unsigned i, unsigned sources)
{
#include "rotate.inc"
}
static void home_action(unsigned i, bool home_state, unsigned home_revision)
{
#include "home.inc"
}
static int poll_cycle(bool complete)
{
    bool fetched = false;
    int selected = -1;
#include "loop.inc"
        unsigned sources = source_counts[i], interval = 600;
        const char *kind = kinds[i];
        char url[256] = "";
        const cJSON *news_extras = NULL;
        if (sources) strlcpy(url, "https://example.invalid", sizeof(url));
#include "admission.inc"
        selected = (int)i;
        if (complete) {
#include "complete.inc"
        } else next[i] = now + 1;
    }
    return selected;
}
static cJSON *item(const char *json) { cJSON *value = cJSON_Parse(json); assert(value); return value; }
static bool home_response(const char *json)
{
    cJSON *payload = item(json);
    char text[640];
    bool valid_data = false;
#include "home-response.inc"
    if (valid_data) set_live_text(2, text);
    cJSON_Delete(payload);
    return valid_data;
}
int main(void)
{
    cJSON *weather = item("{\"widget\":\"weather\"}");
    assert(goopad_refresh_seconds(weather, true) == 3600 && goopad_refresh_seconds(weather, false) == 10800);
    cJSON_AddNumberToObject(weather, "refreshMinutes", 90);
    assert(goopad_refresh_seconds(weather, false) == 16200);
    cJSON_AddNumberToObject(weather, "backgroundRefreshMinutes", 240);
    assert(goopad_refresh_valid(weather) && goopad_refresh_seconds(weather, false) == 14400);
    cJSON_ReplaceItemInObjectCaseSensitive(weather, "refreshMinutes", cJSON_CreateNumber(1.5));
    assert(!goopad_refresh_valid(weather));
    cJSON_Delete(weather);
    const char *invalid[] = {
        "{\"widget\":\"weather\",\"refreshMinutes\":0}", "{\"widget\":\"weather\",\"refreshMinutes\":10081}",
        "{\"widget\":\"weather\",\"backgroundRefreshMinutes\":30241}", "{\"widget\":\"weather\",\"refreshMinutes\":\"60\"}",
        "{\"widget\":\"pc_monitor\",\"refreshMinutes\":1}", "{\"widget\":\"now_playing\",\"backgroundRefreshMinutes\":1}"
    };
    for (unsigned i = 0; i < sizeof(invalid)/sizeof(*invalid); i++) {
        cJSON *value = item(invalid[i]); assert(!goopad_refresh_valid(value)); cJSON_Delete(value);
    }
    assert(!goopad_refresh_due(100, 0, 100 + 10799, 10800));
    assert(goopad_refresh_due(100, 0, 100 + 3600, 3600));
    assert(!goopad_refresh_due(-1, 200, 199, 3600));
    for (unsigned i = 0; i < 32; i++) {
        for (unsigned j = 0; j < 4; j++) refresh[i].attempted[j] = -1;
        source_counts[i] = i < 3 || i == 31 ? 1 : 0;
        kinds[i] = "weather";
    }
    assert(poll_cycle(false) == 0); now++;
    assert(poll_cycle(true) == 1);
    assert(poll_cycle(true) == 2);
    assert(poll_cycle(true) == 31);
    assert(poll_cycle(true) == 0 && poll_cycle(true) == -1);
    next[1] = 0; refresh[1].attempted[0] = -1; kinds[1] = "weather_alerts";
    next_nws_request = now + 30;
    assert(poll_cycle(true) == -1 && next[1] == next_nws_request);
    now += 30; assert(poll_cycle(true) == 1);
    publish(0, 0, 1, true, "Good weather");
    publish(0, 0, 1, false, "Unavailable");
    assert(!strcmp(readings[0], "Good weather"));
    publish(4, 0, 1, false, "Unavailable");
    assert(!strcmp(readings[4], "Waiting for data"));
    source_counts[3] = 4; kinds[3] = "news";
    refresh[3].headlines = calloc(4, sizeof(*refresh[3].headlines)); assert(refresh[3].headlines);
    for (unsigned source = 0; source < 4; source++) {
        assert(poll_cycle(true) == 3 && refresh[3].attempted[source] == now);
    }
    assert(poll_cycle(true) == -1);
    publish(3, 0, 4, true, "First source");
    publish(3, 1, 4, true, "Second source");
    publish(3, 1, 4, false, "Failed source");
    assert(!strcmp(readings[3], "First source"));
    now += 59; rotate_news(3, 4); assert(!strcmp(readings[3], "First source"));
    now++; rotate_news(3, 4); assert(!strcmp(readings[3], "Second source"));
    assert(!strcmp(refresh[3].headlines[1], "Second source"));
    refresh[2].attempted[0] = now;
    home_action(2, false, 1); assert(refresh[2].attempted[0] == now);
    home_action(2, true, 1); assert(refresh[2].attempted[0] == -1 && next[2] == now + 1);
    home_action(2, true, 1); assert(next[2] == now + 1);
    assert(home_response("{\"state\":\"on\"}") && !strcmp(readings[2], "on"));
    assert(!home_response("{\"state\":\"unavailable\"}") && !strcmp(readings[2], "on"));
    assert(!home_response("{\"state\":\"unknown\"}") && !strcmp(readings[2], "on"));
    assert(!home_response("{\"state\":null}") && !strcmp(readings[2], "on"));
    free(refresh[3].headlines);
    puts("Actual refresh policy: validated overrides, visibility due times, fair admission, source caches, old-data retention and post-action HA refresh passed");
    return 0;
}
