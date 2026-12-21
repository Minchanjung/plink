#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include <mpg123.h>
#include <pulse/simple.h>
#include <pulse/error.h>

#include "player.h"

static mpg123_handle *mh = NULL;
static pa_simple *pa_stream = NULL;

static pthread_t play_thread;
static int thread_started = 0;

static pthread_mutex_t state_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t state_cond = PTHREAD_COND_INITIALIZER;

static volatile PlayerState state = PLAYER_STOPPED;
static volatile int finished_flag = 0;

static off_t total_frames = 0;
static volatile off_t current_pos = 0;

static char current_name[256] = {0};

static void *playback_thread(void *arg) {
	(void)arg;
	unsigned char buffer[4096];
	size_t done;

	for (;;) {
		pthread_mutex_lock(&state_mutex);
		while (state == PLAYER_PAUSED) {
			pthread_cond_wait(&state_cond, &state_mutex);
		}
		PlayerState s = state;
		pthread_mutex_unlock(&state_mutex);

		if (s == PLAYER_STOPPED) break;

		int err = mpg123_read(mh, buffer, sizeof(buffer), &done);
		if (done > 0) {
			int pa_err;
			if (pa_simple_write(pa_stream, buffer, done, &pa_err) < 0) {
				break;
			}
			current_pos = mpg123_tell(mh);
		}
		if (err == MPG123_DONE || (err != MPG123_OK && done == 0)) {
			finished_flag = 1;
			break;
		}
	}

	pthread_mutex_lock(&state_mutex);
	if (state != PLAYER_STOPPED) {
		state = PLAYER_STOPPED;
	}
	pthread_mutex_unlock(&state_mutex);

	return NULL;
}

int player_init(void) {
	return mpg123_init() == MPG123_OK ? 0 : -1;
}

static void close_current(void) {
	if (thread_started) {
		pthread_mutex_lock(&state_mutex);
		state = PLAYER_STOPPED;
		pthread_cond_broadcast(&state_cond);
		pthread_mutex_unlock(&state_mutex);

		pthread_join(play_thread, NULL);
		thread_started = 0;
	}

	if (mh) {
		mpg123_close(mh);
		mpg123_delete(mh);
		mh = NULL;
	}
	if (pa_stream) {
		pa_simple_free(pa_stream);
		pa_stream = NULL;
	}
}

void player_cleanup(void) {
	close_current();
	mpg123_exit();
}

int player_load(const char *path) {
	close_current();

	int err;
	mh = mpg123_new(NULL, &err);
	if (!mh) return -1;

	if (mpg123_open(mh, path) != MPG123_OK) {
		mpg123_delete(mh);
		mh = NULL;
		return -1;
	}

	long rate;
	int channels, encoding;
	if (mpg123_getformat(mh, &rate, &channels, &encoding) != MPG123_OK) {
		mpg123_close(mh);
		mpg123_delete(mh);
		mh = NULL;
		return -1;
	}
	mpg123_format_none(mh);
	mpg123_format(mh, rate, channels, encoding);

	pa_sample_spec spec;
	spec.rate = (uint32_t)rate;
	spec.channels = (uint8_t)channels;
	spec.format = PA_SAMPLE_S16LE;

	int pa_err;
	pa_stream = pa_simple_new(NULL, "musicplayertui", PA_STREAM_PLAYBACK, NULL,
	                           "playback", &spec, NULL, NULL, &pa_err);
	if (!pa_stream) {
		mpg123_close(mh);
		mpg123_delete(mh);
		mh = NULL;
		return -1;
	}

	total_frames = mpg123_length(mh);
	current_pos = 0;
	finished_flag = 0;

	const char *slash = strrchr(path, '/');
	strncpy(current_name, slash ? slash + 1 : path, sizeof(current_name) - 1);
	current_name[sizeof(current_name) - 1] = '\0';

	state = PLAYER_STOPPED;
	return 0;
}

int player_play(void) {
	if (!mh || !pa_stream) return -1;

	pthread_mutex_lock(&state_mutex);
	if (state == PLAYER_PAUSED) {
		state = PLAYER_PLAYING;
		pthread_cond_broadcast(&state_cond);
		pthread_mutex_unlock(&state_mutex);
		return 0;
	}
	if (thread_started) {
		pthread_mutex_unlock(&state_mutex);
		return 0;
	}
	state = PLAYER_PLAYING;
	pthread_mutex_unlock(&state_mutex);

	if (pthread_create(&play_thread, NULL, playback_thread, NULL) != 0) {
		state = PLAYER_STOPPED;
		return -1;
	}
	thread_started = 1;
	return 0;
}

void player_pause(void) {
	pthread_mutex_lock(&state_mutex);
	if (state == PLAYER_PLAYING) {
		state = PLAYER_PAUSED;
	} else if (state == PLAYER_PAUSED) {
		state = PLAYER_PLAYING;
		pthread_cond_broadcast(&state_cond);
	}
	pthread_mutex_unlock(&state_mutex);
}

void player_stop(void) {
	close_current();
}

int player_is_finished(void) {
	return finished_flag;
}

PlayerState player_get_state(void) {
	return state;
}

double player_get_progress(void) {
	if (total_frames <= 0) return 0.0;
	return (double)current_pos / (double)total_frames;
}

const char *player_current_name(void) {
	return current_name;
}
