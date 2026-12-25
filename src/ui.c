#include <stdio.h>
#include <string.h>
#include <ncurses.h>

#include "ui.h"

WINDOW *win_header;
WINDOW *win_dir;
WINDOW *win_playlist;
WINDOW *win_nowPlaying;
WINDOW *win_controls;

void initCurses(void) {
	initscr();
	raw();
	keypad(stdscr, TRUE);
	noecho();
	curs_set(0);

	if (has_colors()) {
		start_color();
		/* Use the terminal's own default fg/bg (-1) so the UI follows
		 * whatever color scheme the terminal is using. The named colors
		 * below map to the terminal's ANSI palette, so they are themed too. */
		use_default_colors();
		init_pair(1, COLOR_CYAN, -1);
		init_pair(2, COLOR_GREEN, -1);
		init_pair(3, COLOR_YELLOW, -1);
		init_pair(4, -1, -1);
		init_pair(5, COLOR_MAGENTA, -1);
	}
}

void drawUi(void) {
	int rows, cols;
	getmaxyx(stdscr, rows, cols);

	int dirWidth = cols / 3;
	int playlistWidth = cols - dirWidth;
	int contentRows = rows - 6;

	win_header = newwin(2, cols, 0, 0);
	win_dir = newwin(contentRows, dirWidth, 2, 0);
	win_playlist = newwin(contentRows, playlistWidth, 2, dirWidth);
	win_nowPlaying = newwin(2, cols, rows - 4, 0);
	win_controls = newwin(2, cols, rows - 2, 0);
}

void destroyUi(void) {
	delwin(win_header);
	delwin(win_dir);
	delwin(win_playlist);
	delwin(win_nowPlaying);
	delwin(win_controls);
}

void drawHeader(int volume) {
	werase(win_header);
	int cols = getmaxx(win_header);

	wbkgd(win_header, COLOR_PAIR(1));
	wattron(win_header, A_BOLD | COLOR_PAIR(1));
	mvwprintw(win_header, 0, 2, "My Music Player");

	char volStr[32];
	if (volume >= 0) {
		snprintf(volStr, sizeof(volStr), "[Vol: %d%%]", volume);
	} else {
		snprintf(volStr, sizeof(volStr), "[Vol: --]");
	}
	mvwprintw(win_header, 0, cols - (int)strlen(volStr) - 2, "%s", volStr);
	wattroff(win_header, A_BOLD | COLOR_PAIR(1));
	wrefresh(win_header);
}

void drawDir(const MusicList *list, int selected, int scroll, const char *playingPath) {
	werase(win_dir);
	box(win_dir, 0, 0);
	mvwprintw(win_dir, 0, 2, " Browse ");

	int rows = getmaxy(win_dir) - 2;
	int cols = getmaxx(win_dir) - 4;

	if (list->count == 0) {
		mvwprintw(win_dir, 1, 2, "(empty)");
	}

	for (int i = 0; i < rows && (scroll + i) < list->count; i++) {
		int idx = scroll + i;
		attr_t attrs = 0;
		if (list->is_dir[idx]) {
			attrs |= COLOR_PAIR(1) | A_BOLD;
		} else if (playingPath && strcmp(list->paths[idx], playingPath) == 0) {
			attrs |= COLOR_PAIR(2) | A_BOLD;
		}
		if (idx == selected) attrs |= A_REVERSE;

		wattron(win_dir, attrs);
		mvwprintw(win_dir, i + 1, 2, "%-*.*s", cols, cols, list->names[idx]);
		wattroff(win_dir, attrs);
	}
	wrefresh(win_dir);
}

void drawPlaylist(const char *browseDir, const char *playDir, int trackCount, int shuffle) {
	werase(win_playlist);
	box(win_playlist, 0, 0);
	mvwprintw(win_playlist, 0, 2, " Info ");

	int cols = getmaxx(win_playlist) - 4;
	mvwprintw(win_playlist, 1, 2, "%-.*s", cols, "Browsing:");
	mvwprintw(win_playlist, 2, 4, "%-.*s", cols - 2, browseDir);
	mvwprintw(win_playlist, 4, 2, "%-.*s", cols, "Playing from:");
	if (playDir) {
		mvwprintw(win_playlist, 5, 4, "%-.*s", cols - 2, playDir);
		mvwprintw(win_playlist, 6, 4, "%d track%s", trackCount, trackCount == 1 ? "" : "s");
	} else {
		mvwprintw(win_playlist, 5, 4, "(no folder selected)");
	}
	mvwprintw(win_playlist, 8, 2, "Shuffle: %s", shuffle ? "ON" : "OFF");
	wrefresh(win_playlist);
}

void drawNowPlaying(const char *name, PlayerState state, double progress) {
	werase(win_nowPlaying);
	int cols = getmaxx(win_nowPlaying);

	const char *stateStr = "Stopped";
	if (state == PLAYER_PLAYING) stateStr = "Playing";
	else if (state == PLAYER_PAUSED) stateStr = "Paused";

	mvwprintw(win_nowPlaying, 0, 1, "Now Playing: %s  [%s]",
	          (name && name[0]) ? name : "(none)", stateStr);

	int barWidth = cols - 4;
	if (barWidth > 0) {
		int filled = (int)(progress * barWidth);
		if (filled > barWidth) filled = barWidth;
		if (filled < 0) filled = 0;

		mvwaddch(win_nowPlaying, 1, 1, '[');
		for (int i = 0; i < barWidth; i++) {
			mvwaddch(win_nowPlaying, 1, 2 + i, i < filled ? '=' : ' ');
		}
		mvwaddch(win_nowPlaying, 1, 2 + barWidth, ']');
	}
	wrefresh(win_nowPlaying);
}

int dirVisibleRows(void) {
	return getmaxy(win_dir) - 2;
}

void drawControls(void) {
	werase(win_controls);
	mvwprintw(win_controls, 0, 1,
	          "Up/Down: Select  Enter: Open folder/Play  Backspace: Up  p: Play folder");
	mvwprintw(win_controls, 1, 1,
	          "Space: Pause  n: Next  s: Shuffle  +/-: Volume  q: Quit");
	wrefresh(win_controls);
}
