#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>

#include "dirlist.h"

typedef struct {
	char *name;
	char *path;
} Entry;

static int has_mp3_ext(const char *name) {
	size_t len = strlen(name);
	return len > 4 && strcasecmp(name + len - 4, ".mp3") == 0;
}

static int cmp_entries(const void *a, const void *b) {
	const Entry *ea = a;
	const Entry *eb = b;
	return strcasecmp(ea->name, eb->name);
}

int scan_directory(const char *path, MusicList *list) {
	DIR *dir = opendir(path);
	if (!dir) return -1;

	int capacity = 16;
	int count = 0;
	Entry *entries = malloc(capacity * sizeof(Entry));

	struct dirent *dent;
	while ((dent = readdir(dir)) != NULL) {
		if (!has_mp3_ext(dent->d_name)) continue;

		if (count == capacity) {
			capacity *= 2;
			entries = realloc(entries, capacity * sizeof(Entry));
		}

		char fullpath[4096];
		snprintf(fullpath, sizeof(fullpath), "%s/%s", path, dent->d_name);

		entries[count].name = strdup(dent->d_name);
		entries[count].path = strdup(fullpath);
		count++;
	}
	closedir(dir);

	qsort(entries, count, sizeof(Entry), cmp_entries);

	list->names = malloc(count * sizeof(char *));
	list->paths = malloc(count * sizeof(char *));
	list->count = count;
	for (int i = 0; i < count; i++) {
		list->names[i] = entries[i].name;
		list->paths[i] = entries[i].path;
	}
	free(entries);

	return 0;
}

void free_music_list(MusicList *list) {
	for (int i = 0; i < list->count; i++) {
		free(list->names[i]);
		free(list->paths[i]);
	}
	free(list->names);
	free(list->paths);
	list->names = NULL;
	list->paths = NULL;
	list->count = 0;
}
