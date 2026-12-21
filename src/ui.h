#ifndef UI_H
#define UI_H

#include "dirlist.h"
#include "player.h"

void initCurses(void);
void drawUi(void);
void destroyUi(void);

void drawHeader(int volume);
void drawDir(const MusicList *list, int selected, int scroll);
void drawPlaylist(const char *dirPath, int shuffle);
void drawNowPlaying(const char *name, PlayerState state, double progress);
void drawControls(void);

int dirVisibleRows(void);

#endif
