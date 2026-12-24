#ifndef AUDIO_H
#define AUDIO_H

#include <pipewire/pipewire.h>
#include <pipewire/keys.h>
#include <spa/utils/defs.h>
#include <wp/wp.h>

#define AUDIO_VOLUME_UNAVAILABLE (-1)
#define AUDIO_MUTED (-2)

struct audio_status {
    WpCore* core;
    WpObjectManager* om;
    WpPlugin* default_nodes_api;
    WpPlugin* mixer_api;
    GMainLoop* loop;

    unsigned int pending_plugins;

    bool initialized;
    bool init_failed;
};

bool audio_create(struct audio_status* audio);
void audio_destroy(struct audio_status* audio);
int audio_get_volume(struct audio_status* audio);

#endif /* AUDIO_H */
