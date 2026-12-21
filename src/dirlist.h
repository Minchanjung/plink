#ifndef DIRLIST_H
#define DIRLIST_H

typedef struct {
	char **names;
	char **paths;
	int count;
} MusicList;

int scan_directory(const char *path, MusicList *list);
void free_music_list(MusicList *list);

#endif
