#ifndef DIRLIST_H
#define DIRLIST_H

typedef struct {
	char **names;
	char **paths;
	int *is_dir;
	int count;
} MusicList;

/*
 * Scan a directory for mp3 files. If include_dirs is non-zero, subdirectories
 * (and a ".." entry, unless at "/") are included too, listed before files.
 */
int scan_directory(const char *path, MusicList *list, int include_dirs);
void free_music_list(MusicList *list);

/* Index of the entry with the given path, or -1. */
int find_path(const MusicList *list, const char *path);

#endif
