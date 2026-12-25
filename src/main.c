#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>
#include <ncurses.h>

#include "ui.h"
#include "dirlist.h"
#include "player.h"
#include "volume.h"

static int pick_next_index(int current, int count, int shuffle) {
	if (count <= 0) return -1;
	if (shuffle) {
		if (count == 1) return 0;
		int next;
		do {
			next = rand() % count;
		} while (next == current);
		return next;
	}
	return (current + 1) % count;
}

/* Directory currently shown in the browser pane. */
static char browseDir[PATH_MAX];
static MusicList browse = {0};

/* Folder the play queue comes from (may differ from browseDir). */
static char playDir[PATH_MAX] = "";
static MusicList playlist = {0};
static int playingIndex = -1;

/* Switch the browser to a new directory. Returns 0 on success. */
static int open_browse_dir(const char *path) {
	char resolved[PATH_MAX];
	if (!realpath(path, resolved)) return -1;

	MusicList tmp = {0};
	if (scan_directory(resolved, &tmp, 1) != 0) return -1;

	free_music_list(&browse);
	browse = tmp;
	snprintf(browseDir, sizeof(browseDir), "%s", resolved);
	return 0;
}

/* Make the given folder the play queue. Returns 0 on success. */
static int set_play_dir(const char *path) {
	char resolved[PATH_MAX];
	if (!realpath(path, resolved)) return -1;
	if (playlist.count > 0 && strcmp(resolved, playDir) == 0) return 0;

	MusicList tmp = {0};
	if (scan_directory(resolved, &tmp, 0) != 0) return -1;

	free_music_list(&playlist);
	playlist = tmp;
	playingIndex = -1;
	snprintf(playDir, sizeof(playDir), "%s", resolved);
	return 0;
}

static void play_index(int idx) {
	if (idx < 0 || idx >= playlist.count) return;
	playingIndex = idx;
	if (player_load(playlist.paths[idx]) == 0) {
		player_play();
	}
}

static const char *current_play_path(void) {
	if (playingIndex < 0 || playingIndex >= playlist.count) return NULL;
	return playlist.paths[playingIndex];
}

/* If the playing track is visible in the browser, move the cursor to it. */
static void follow_playing(int *selected) {
	const char *p = current_play_path();
	if (!p || strcmp(browseDir, playDir) != 0) return;
	int i = find_path(&browse, p);
	if (i >= 0) *selected = i;
}

static void go_to_dir(const char *path, int *selected, int *scroll) {
	char previous[PATH_MAX];
	snprintf(previous, sizeof(previous), "%s", browseDir);

	if (open_browse_dir(path) != 0) return;

	/* When going up, keep the cursor on the folder we came from. */
	int i = find_path(&browse, previous);
	*selected = (i >= 0) ? i : 0;
	*scroll = 0;
}

int main(int argc, char **argv) {
	const char *startPath = (argc > 1) ? argv[1] : ".";

	if (open_browse_dir(startPath) != 0) {
		fprintf(stderr, "Could not open directory: %s\n", startPath);
		return 1;
	}

	if (player_init() != 0) {
		fprintf(stderr, "Failed to initialize mpg123\n");
		free_music_list(&browse);
		return 1;
	}

	int haveVolume = (volume_init() == 0);

	srand((unsigned int)time(NULL));

	initCurses();
	drawUi();
	halfdelay(2);

	int selected = 0;
	int scroll = 0;
	int shuffle = 0;
	int running = 1;

	while (running) {
		if (player_is_finished()) {
			player_stop();
			int next = pick_next_index(playingIndex, playlist.count, shuffle);
			if (next >= 0) {
				play_index(next);
				follow_playing(&selected);
			} else {
				playingIndex = -1;
			}
		}

		int ch = getch();
		switch (ch) {
			case KEY_UP:
			case 'k':
				if (selected > 0) selected--;
				break;
			case KEY_DOWN:
			case 'j':
				if (selected < browse.count - 1) selected++;
				break;
			case '\n':
			case KEY_ENTER:
			case KEY_RIGHT:
				if (selected < browse.count) {
					if (browse.is_dir[selected]) {
						go_to_dir(browse.paths[selected], &selected, &scroll);
					} else if (set_play_dir(browseDir) == 0) {
						play_index(find_path(&playlist, browse.paths[selected]));
					}
				}
				break;
			case KEY_BACKSPACE:
			case KEY_LEFT:
			case 127:
			case 8:
				if (strcmp(browseDir, "/") != 0) {
					char parent[PATH_MAX];
					snprintf(parent, sizeof(parent), "%s", browseDir);
					char *slash = strrchr(parent, '/');
					if (slash == parent) slash[1] = '\0'; /* parent is "/" */
					else if (slash) *slash = '\0';
					go_to_dir(parent, &selected, &scroll);
				}
				break;
			case 'p':
			case 'P': {
				/* Play the whole highlighted folder (or the current one). */
				const char *target = browseDir;
				if (selected < browse.count && browse.is_dir[selected]) {
					target = browse.paths[selected];
				}
				if (set_play_dir(target) == 0 && playlist.count > 0) {
					play_index(shuffle ? rand() % playlist.count : 0);
					follow_playing(&selected);
				}
				break;
			}
			case ' ':
				player_pause();
				break;
			case 'n':
			case 'N': {
				int next = pick_next_index(playingIndex, playlist.count, shuffle);
				if (next >= 0) {
					play_index(next);
					follow_playing(&selected);
				}
				break;
			}
			case 's':
			case 'S':
				shuffle = !shuffle;
				break;
			case '+':
			case '=':
				if (haveVolume) volume_change(5);
				break;
			case '-':
			case '_':
				if (haveVolume) volume_change(-5);
				break;
			case 'q':
			case 'Q':
				running = 0;
				break;
			default:
				break;
		}

		if (selected >= browse.count) selected = browse.count > 0 ? browse.count - 1 : 0;
		int visibleRows = dirVisibleRows();
		if (selected < scroll) scroll = selected;
		if (selected >= scroll + visibleRows) scroll = selected - visibleRows + 1;

		int vol = haveVolume ? volume_get() : -1;
		drawHeader(vol);
		drawDir(&browse, selected, scroll, current_play_path());
		drawPlaylist(browseDir, playDir[0] ? playDir : NULL, playlist.count, shuffle);
		drawNowPlaying(player_current_name(), player_get_state(), player_get_progress());
		drawControls();
	}

	player_stop();
	player_cleanup();
	if (haveVolume) volume_cleanup();

	destroyUi();
	endwin();

	free_music_list(&browse);
	free_music_list(&playlist);
	return 0;
}
