#include <stdio.h>
#include <stdlib.h>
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

int main(int argc, char **argv) {
	const char *dirPath = (argc > 1) ? argv[1] : ".";

	MusicList list = {0};
	if (scan_directory(dirPath, &list) != 0) {
		fprintf(stderr, "Could not open directory: %s\n", dirPath);
		return 1;
	}

	if (player_init() != 0) {
		fprintf(stderr, "Failed to initialize mpg123\n");
		free_music_list(&list);
		return 1;
	}

	int haveVolume = (volume_init() == 0);

	srand((unsigned int)time(NULL));

	initCurses();
	drawUi();
	halfdelay(2);

	int selected = 0;
	int scroll = 0;
	int playingIndex = -1;
	int shuffle = 0;
	int running = 1;

	while (running) {
		if (player_is_finished()) {
			player_stop();
			int next = pick_next_index(playingIndex, list.count, shuffle);
			if (next >= 0) {
				playingIndex = next;
				selected = next;
				if (player_load(list.paths[playingIndex]) == 0) {
					player_play();
				}
			} else {
				playingIndex = -1;
			}
		}

		int ch = getch();
		switch (ch) {
			case KEY_UP:
				if (selected > 0) selected--;
				break;
			case KEY_DOWN:
				if (selected < list.count - 1) selected++;
				break;
			case '\n':
			case KEY_ENTER:
				if (list.count > 0) {
					playingIndex = selected;
					if (player_load(list.paths[playingIndex]) == 0) {
						player_play();
					}
				}
				break;
			case ' ':
				player_pause();
				break;
			case 'n':
			case 'N': {
				int next = pick_next_index(playingIndex, list.count, shuffle);
				if (next >= 0) {
					playingIndex = next;
					selected = next;
					if (player_load(list.paths[playingIndex]) == 0) {
						player_play();
					}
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

		int visibleRows = dirVisibleRows();
		if (selected < scroll) scroll = selected;
		if (selected >= scroll + visibleRows) scroll = selected - visibleRows + 1;

		int vol = haveVolume ? volume_get() : -1;
		drawHeader(vol);
		drawDir(&list, selected, scroll);
		drawPlaylist(dirPath, shuffle);
		drawNowPlaying(player_current_name(), player_get_state(), player_get_progress());
		drawControls();
	}

	player_stop();
	player_cleanup();
	if (haveVolume) volume_cleanup();

	destroyUi();
	endwin();

	free_music_list(&list);
	return 0;
}
