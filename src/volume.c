#include <pulse/pulseaudio.h>

#include "volume.h"

static pa_threaded_mainloop *mainloop = NULL;
static pa_context *context = NULL;
static pa_cvolume current_volume;
static int volume_known = 0;
static int channel_count = 2;

static void context_state_cb(pa_context *c, void *userdata) {
	(void)c;
	(void)userdata;
	pa_threaded_mainloop_signal(mainloop, 0);
}

static void sink_info_cb(pa_context *c, const pa_sink_info *info, int eol, void *userdata) {
	(void)c;
	(void)userdata;
	if (eol > 0 || !info) {
		pa_threaded_mainloop_signal(mainloop, 0);
		return;
	}
	current_volume = info->volume;
	channel_count = info->volume.channels;
	volume_known = 1;
}

static void success_cb(pa_context *c, int success, void *userdata) {
	(void)c;
	(void)success;
	(void)userdata;
	pa_threaded_mainloop_signal(mainloop, 0);
}

static void wait_for_operation(pa_operation *op) {
	if (!op) return;
	while (pa_operation_get_state(op) == PA_OPERATION_RUNNING) {
		pa_threaded_mainloop_wait(mainloop);
	}
	pa_operation_unref(op);
}

int volume_init(void) {
	mainloop = pa_threaded_mainloop_new();
	if (!mainloop) return -1;

	pa_mainloop_api *api = pa_threaded_mainloop_get_api(mainloop);
	context = pa_context_new(api, "musicplayertui");
	if (!context) return -1;

	pa_context_set_state_callback(context, context_state_cb, NULL);

	if (pa_context_connect(context, NULL, PA_CONTEXT_NOFLAGS, NULL) < 0) {
		return -1;
	}

	if (pa_threaded_mainloop_start(mainloop) < 0) {
		return -1;
	}

	pa_threaded_mainloop_lock(mainloop);
	pa_context_state_t state;
	while ((state = pa_context_get_state(context)) != PA_CONTEXT_READY) {
		if (state == PA_CONTEXT_FAILED || state == PA_CONTEXT_TERMINATED) {
			pa_threaded_mainloop_unlock(mainloop);
			return -1;
		}
		pa_threaded_mainloop_wait(mainloop);
	}

	pa_operation *op = pa_context_get_sink_info_by_name(context, "@DEFAULT_SINK@", sink_info_cb, NULL);
	wait_for_operation(op);
	pa_threaded_mainloop_unlock(mainloop);

	return volume_known ? 0 : -1;
}

void volume_cleanup(void) {
	if (!mainloop) return;

	if (context) {
		pa_context_disconnect(context);
		pa_context_unref(context);
		context = NULL;
	}
	pa_threaded_mainloop_stop(mainloop);
	pa_threaded_mainloop_free(mainloop);
	mainloop = NULL;
}

int volume_get(void) {
	if (!volume_known) return -1;
	pa_volume_t avg = pa_cvolume_avg(&current_volume);
	return (int)((avg * 100 + PA_VOLUME_NORM / 2) / PA_VOLUME_NORM);
}

int volume_set(int percent) {
	if (!context || !mainloop) return -1;
	if (percent < 0) percent = 0;
	if (percent > 150) percent = 150;

	pa_cvolume vol;
	pa_volume_t target = (pa_volume_t)(((long)percent * PA_VOLUME_NORM) / 100);
	pa_cvolume_set(&vol, channel_count, target);

	pa_threaded_mainloop_lock(mainloop);
	pa_operation *op = pa_context_set_sink_volume_by_name(context, "@DEFAULT_SINK@", &vol, success_cb, NULL);
	wait_for_operation(op);
	pa_threaded_mainloop_unlock(mainloop);

	current_volume = vol;
	return 0;
}

int volume_change(int delta_percent) {
	int cur = volume_get();
	if (cur < 0) cur = 0;
	return volume_set(cur + delta_percent);
}
