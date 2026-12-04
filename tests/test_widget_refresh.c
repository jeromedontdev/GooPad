#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_MACROS 4
#define ESP_OK 0
#define ESP_LOGW(...) ((void)0)
typedef int esp_err_t;
typedef struct { char text[768]; bool paused; } lv_obj_t;
static lv_obj_t pages, labels[MAX_MACROS], gifs[MAX_MACROS], overlay;
static lv_obj_t *s_pages = &pages, *s_info_overlay, *s_battery_label;
static lv_obj_t *s_widget_labels[MAX_MACROS], *s_gif_objects[MAX_MACROS];
static unsigned s_widget_types[MAX_MACROS], s_widget_stats[MAX_MACROS];
static bool s_widget_fahrenheit[MAX_MACROS], s_gif_paused[MAX_MACROS];
static bool s_page_scrolling, s_menu_animating;
static int s_gif_pages[MAX_MACROS], s_macro_page[MAX_MACROS], s_page_width = 480;
static int s_time_offset, scroll_x;
static int64_t s_countdown_targets[MAX_MACROS], s_stopwatch_elapsed[MAX_MACROS], s_stopwatch_started[MAX_MACROS];
static bool s_stopwatch_running[MAX_MACROS], s_pomodoro_break[MAX_MACROS], s_alarm_enabled[MAX_MACROS];
static unsigned s_focus_minutes[MAX_MACROS], s_break_minutes[MAX_MACROS];
static char s_widget_formats[MAX_MACROS][97], s_alarm_times[MAX_MACROS][6];
static struct { struct { bool present; int level_pct; } power; } g_app;
static unsigned snapshots[MAX_MACROS], graphics[MAX_MACROS], invalidations[MAX_MACROS], fits[MAX_MACROS], sounds;
static int64_t uptime = 120000000;
static const char *reading = "Current data";
static size_t strlcpy(char *out, const char *in, size_t capacity)
{
    size_t size = strlen(in);
    if (capacity) snprintf(out, capacity, "%s", in);
    return size;
}
static int lv_obj_get_scroll_x(lv_obj_t *object) { (void)object; return scroll_x; }
static void lv_gif_pause(lv_obj_t *object) { object->paused = true; }
static void lv_gif_resume(lv_obj_t *object) { object->paused = false; }
static const char *lv_label_get_text(lv_obj_t *object) { return object->text; }
static void lv_label_set_text(lv_obj_t *object, const char *text) { strlcpy(object->text, text, sizeof(object->text)); }
static int64_t esp_timer_get_time(void) { return uptime; }
static struct tm *gmtime_r(const time_t *epoch, struct tm *out) { *out = *gmtime(epoch); return out; }
static esp_err_t hw_audio_play_sound(const char *sound, void *unused)
{ (void)unused; assert(!strcmp(sound, "chime")); sounds++; return ESP_OK; }
static void invalidate_macro_page(unsigned i) { invalidations[i]++; }
static void fit_widget_text(unsigned i, const char *text) { (void)text; fits[i]++; }
static bool goopad_alarm_ready(void) { return true; }
static void goopad_request_text(unsigned i, char *out, size_t size)
{ snapshots[i]++; strlcpy(out, reading, size); }
static void goopad_live_widget_text(unsigned i, char *out, size_t size) { goopad_request_text(i, out, size); }
static void goopad_pc_stat_text(unsigned stat, bool fahrenheit, char *out, size_t size)
{ (void)stat; (void)fahrenheit; strlcpy(out, reading, size); }
static bool goopad_time_text(char *out, size_t size, const char *format, const struct tm *now)
{ (void)format; (void)now; strlcpy(out, "12:00", size); return true; }
static void update_widget_graphic(unsigned i, const struct tm *now, bool synced)
{ (void)now; (void)synced; graphics[i]++; }
static void update_weather_icon(unsigned i) { (void)i; }
#include "update.inc"

static unsigned next_widget;
static int64_t next[32], now = 100, next_nws_request;
static const char *urls[32], *kinds[32];
static int intervals[32];
#include "schedule.inc"

int main(void)
{
    for (unsigned i = 0; i < 32; i++) {
        urls[i] = i < 3 || i == 31 ? "https://example.invalid" : "";
        kinds[i] = "weather";
        intervals[i] = 900;
    }
    assert(poll_cycle() == 0);
    /* A deferred/preempted tile becomes due again before every cycle. */
    next[0] = 0;
    assert(poll_cycle() == 1);
    next[0] = 0;
    assert(poll_cycle() == 2);
    assert(poll_cycle() == 31);
    assert(poll_cycle() == 0);
    assert(poll_cycle() == -1);
    next[1] = 0;
    kinds[1] = "weather_alerts";
    next_nws_request = now + 30;
    assert(poll_cycle() == -1 && next[1] == next_nws_request);
    now += 30;
    assert(poll_cycle() == 1);
    for (unsigned i = 0; i < MAX_MACROS; i++) {
        s_widget_labels[i] = &labels[i];
        s_widget_types[i] = 7;
        s_macro_page[i] = i % 2;
        s_gif_objects[i] = &gifs[i];
        s_gif_pages[i] = i % 2;
        s_gif_paused[i] = gifs[i].paused = true;
    }
    update_widgets();
    assert(snapshots[0] == 1 && snapshots[1] == 0 && snapshots[2] == 1 && snapshots[3] == 0);
    assert(graphics[0] == 1 && graphics[1] == 0 && invalidations[1] == 0 && fits[1] == 0);
    assert(!gifs[0].paused && gifs[1].paused);
    reading = "Updated data";
    update_widgets();
    assert(!strcmp(labels[0].text, reading) && labels[1].text[0] == '\0');
    s_page_scrolling = true;
    scroll_x = 240;
    update_widgets();
    assert(gifs[0].paused && gifs[1].paused && snapshots[0] == 2 && snapshots[1] == 0);
    s_page_scrolling = false;
    scroll_x = 480;
    update_widgets();
    assert(!strcmp(labels[1].text, reading) && snapshots[0] == 2 && snapshots[1] == 1);
    assert(gifs[0].paused && !gifs[1].paused);
    s_widget_types[0] = 9;
    s_stopwatch_running[0] = true;
    s_stopwatch_started[0] = uptime - 61000000;
    s_stopwatch_elapsed[0] = 60000000;
    s_break_minutes[0] = 5;
    s_info_overlay = &overlay;
    update_widgets();
    assert(sounds == 1 && s_pomodoro_break[0] && !s_stopwatch_running[0]);
    assert(s_stopwatch_elapsed[0] == 300000000 && snapshots[1] == 1);
    assert(gifs[0].paused && gifs[1].paused);
    update_widgets();
    assert(sounds == 1);
    s_info_overlay = NULL;
    scroll_x = 0;
    update_widgets();
    assert(!strcmp(labels[0].text, "Break\n05:00"));
    s_widget_types[0] = 5;
    s_stopwatch_elapsed[0] = 10000000;
    s_stopwatch_started[0] = uptime;
    s_stopwatch_running[0] = true;
    scroll_x = 480;
    uptime += 65000000;
    update_widgets();
    scroll_x = 0;
    update_widgets();
    assert(!strcmp(labels[0].text, "00:01:15"));
    puts("Actual widget refresh: hidden pages/overlay skip rendering; swipes pause GIFs; destination catches up; hidden timers survive");
    puts("Actual poll admission: deferred tiles do not starve peers; due times, wraparound and NWS spacing preserved");
    return 0;
}
