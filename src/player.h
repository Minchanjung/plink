#ifndef PLAYER_H
#define PLAYER_H

typedef enum {
	PLAYER_STOPPED,
	PLAYER_PLAYING,
	PLAYER_PAUSED
} PlayerState;

int player_init(void);
void player_cleanup(void);

int player_load(const char *path);
int player_play(void);
void player_pause(void);
void player_stop(void);

int player_is_finished(void);
PlayerState player_get_state(void);
double player_get_progress(void);
const char *player_current_name(void);

#endif
