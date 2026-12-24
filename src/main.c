#include <glib.h>

#if ENABLE_X11
#include <X11/Xlib.h>
#endif

#include <err.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef ENABLE_BATTERY
#include "battery.h"
#endif

#ifdef ENABLE_HOSTNAME
#include "hostname.h"
#endif

#ifdef ENABLE_VOLUME
#include "audio.h"
#endif

#define UPDATE_INTERVAL_MS 1000

#define TIME_FORMAT "%a %X %x"

struct state {
    GMainLoop* loop;

#if ENABLE_X11
    Display* display;
    Window root;
#endif

#if ENABLE_VOLUME
    struct audio_status audio;
#endif

#if ENABLE_HOSTNAME
    char* hostname;
#endif
};

static void append(char* buf, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf + strlen(buf), fmt, ap);
    va_end(ap);
}

static gboolean status_tick(gpointer data) {
    struct state* state = data;

    char buffer[256] = {};

#if ENABLE_HOSTNAME
    if (state->hostname) {
        append(buffer, "[%s]", state->hostname);
    }
#endif

#if ENABLE_VOLUME
    int volume = audio_get_volume(&state->audio);
    if (volume == AUDIO_VOLUME_UNAVAILABLE) {
        append(buffer, "[VOL: N/A]");
    } else if (volume == AUDIO_MUTED) {
        append(buffer, "[VOL: MUTE]");
    } else {
        append(buffer, "[VOL: %d%%]", volume);
    }
#endif

#if ENABLE_BATTERY
    int batt_perc;
    if (battery_percentage(BATTERY_NAME, &batt_perc)) {
        append(buffer, "[BAT: %d%%]", batt_perc);
    } else {
        append(buffer, "[BAT: N/A]");
    }
#endif

    const time_t timestamp = time(NULL);
    if (timestamp == (time_t) -1) {
        warn("time");
        g_main_loop_quit(state->loop);
        return G_SOURCE_REMOVE;
    }

    struct tm tm;
    if (!localtime_r(&timestamp, &tm)) {
        warn("localtime_r");
        g_main_loop_quit(state->loop);
        return G_SOURCE_REMOVE;
    }

    const size_t offset = strlen(buffer);
    const size_t remaining = sizeof(buffer) - offset;

    const size_t len = strftime(buffer + offset, remaining, "[" TIME_FORMAT "]", &tm);
    if (len == 0) {
        warnx("stftime formatting failed");
        g_main_loop_quit(state->loop);
        return G_SOURCE_REMOVE;
    }

#if ENABLE_X11
    XStoreName(state->display, state->root, buffer);
    XFlush(state->display);
#else
    puts(buffer);
    fflush(stdout);
#endif

    return G_SOURCE_CONTINUE;
}

int main(void) {
    struct state state = {};

    state.loop = g_main_loop_new(NULL, FALSE);

#if ENABLE_X11
    state.display = XOpenDisplay(NULL);
    if (!state.display) {
        errx(EXIT_FAILURE, "failed to open X display");
    }

    state.root = DefaultRootWindow(state.display);
#endif

#if ENABLE_HOSTNAME
    if (!hostname_read(&state.hostname)) {
        warnx("failed to read hostname");
    }
#endif

#if ENABLE_VOLUME
    if (!audio_create(&state.audio)) {
        warnx("failed to initialize audio status");
    }
#endif

    status_tick(&state);

    g_timeout_add(UPDATE_INTERVAL_MS, status_tick, &state);
    g_main_loop_run(state.loop);

#if ENABLE_VOLUME
    audio_destroy(&state.audio);
#endif

#if ENABLE_HOSTNAME
    free(state.hostname);
#endif

#if ENABLE_X11
    XCloseDisplay(state.display);
#endif

    g_main_loop_unref(state.loop);
    return EXIT_SUCCESS;
}
