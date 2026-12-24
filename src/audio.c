#ifdef ENABLE_VOLUME

#include <glib.h>

#include "audio.h" 

static void on_object_manager_installed(WpObjectManager* om, struct audio_status* audio) {
    (void) om;

    audio->initialized = true;
    g_main_loop_quit(audio->loop);
}

static void on_plugin_loaded(WpCore* core, GAsyncResult* result, struct audio_status* audio) {
    GError* error = NULL;

    if (!wp_core_load_component_finish(core, result, &error)) {
        fprintf(stderr, "WirePlumber: %s\n", error->message);
        g_error_free(error);

        audio->init_failed = true;
        g_main_loop_quit(audio->loop);
        return;
    }

    if (--audio->pending_plugins == 0) {
        audio->mixer_api = wp_plugin_find(core, "mixer-api");

        if (!audio->mixer_api) {
            fprintf(stderr, "WirePlumber: mixer-api not found\n");
            audio->init_failed = true;
            g_main_loop_quit(audio->loop);
            return;
        }

        g_object_set(audio->mixer_api, "scale", 1, NULL);

        wp_core_install_object_manager(audio->core, audio->om);
    }
}

bool audio_create(struct audio_status* audio) {
    wp_init(WP_INIT_ALL);

    audio->loop = g_main_loop_new(NULL, FALSE);

    WpProperties* properties = wp_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Manager",
        PW_KEY_MEDIA_ROLE, "Music",
        NULL
    );

    if (!properties) {
        return FALSE;
    }

    audio->core = wp_core_new(NULL, NULL, properties);
    audio->om = wp_object_manager_new();

    wp_object_manager_add_interest(audio->om, WP_TYPE_GLOBAL_PROXY, NULL);
    wp_object_manager_request_object_features(audio->om, WP_TYPE_GLOBAL_PROXY, WP_PIPEWIRE_OBJECT_FEATURES_MINIMAL);

    g_signal_connect(audio->om, "installed", G_CALLBACK(on_object_manager_installed), audio);

    audio->pending_plugins = 2;

    wp_core_load_component(audio->core, "libwireplumber-module-default-nodes-api", "module", NULL, NULL, NULL, (GAsyncReadyCallback) on_plugin_loaded, audio);
    wp_core_load_component(audio->core, "libwireplumber-module-mixer-api", "module", NULL, NULL, NULL, (GAsyncReadyCallback) on_plugin_loaded, audio);

    if (!wp_core_connect(audio->core)) {
        fprintf(stderr, "WirePlumber: could not connect to PipeWire\n");
        audio->init_failed = true;
        return false;
    }

    g_main_loop_run(audio->loop);

    if (audio->init_failed) {
        return false;
    }

    audio->default_nodes_api = wp_plugin_find(audio->core, "default-nodes-api");
    if (!audio->default_nodes_api) {
        fprintf(stderr, "WirePlumber: default-nodes-api not found\n");
        audio->init_failed = true;
        return false;
    }

    return audio->initialized;
}

void audio_destroy(struct audio_status* audio) {
    g_clear_object(&audio->default_nodes_api);
    g_clear_object(&audio->mixer_api);
    g_clear_object(&audio->om);
    g_clear_object(&audio->core);

    if (audio->loop) {
        g_main_loop_unref(audio->loop);
    }
}

int audio_get_volume(struct audio_status* audio) {
    if (!audio->initialized) {
        return AUDIO_VOLUME_UNAVAILABLE;
    }

    guint32 id = SPA_ID_INVALID;

    g_signal_emit_by_name(audio->default_nodes_api, "get-default-node", "Audio/Sink", &id);

    if (id == SPA_ID_INVALID || id == 0) {
        return AUDIO_VOLUME_UNAVAILABLE;
    }

    g_autoptr(WpPipewireObject) proxy = wp_object_manager_lookup(audio->om, WP_TYPE_GLOBAL_PROXY, WP_CONSTRAINT_TYPE_G_PROPERTY, "bound-id", "=u", id, NULL);
    if (!proxy) {
        return AUDIO_VOLUME_UNAVAILABLE;
    }

    GVariant* variant = NULL;

    g_signal_emit_by_name(audio->mixer_api, "get-volume", id, &variant);
    if (!variant) {
        return AUDIO_VOLUME_UNAVAILABLE;
    }

    gboolean muted = FALSE;
    gdouble volume = 1.0;

    gboolean valid = g_variant_lookup(variant, "volume", "d", &volume) && g_variant_lookup(variant, "mute", "b", &muted);

    g_variant_unref(variant);

    if (!valid) {
        return AUDIO_VOLUME_UNAVAILABLE;
    }

    if (muted) {
        return AUDIO_MUTED;
    }

    return (int) (volume * 100.0);
}

#endif /* ENABLE_VOLUME */
