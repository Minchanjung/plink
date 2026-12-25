#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>

#include "dirlist.h"

typedef struct {
	char *name;
	char *path;
	int is_dir;
} Entry;

static int has_mp3_ext(const char *name) {
	size_t len = strlen(name);
	return len > 4 && strcasecmp(name + len - 4, ".mp3") == 0;
}

static int cmp_entries(const void *a, const void *b) {
	const Entry *ea = a;
	const Entry *eb = b;
	/* ".." first, then directories, then files */
	int a_up = strcmp(ea->name, "../") == 0;
	int b_up = strcmp(eb->name, "../") == 0;
	if (a_up != b_up) return b_up - a_up;
	if (ea->is_dir != eb->is_dir) return eb->is_dir - ea->is_dir;
	return strcasecmp(ea->name, eb->name);
}

static void push_entry(Entry **entries, int *count, int *capacity,
                       const char *name, const char *path, int is_dir) {
	if (*count == *capacity) {
		*capacity *= 2;
		*entries = realloc(*entries, *capacity * sizeof(Entry));
	}
	(*entries)[*count].name = strdup(name);
	(*entries)[*count].path = strdup(path);
	(*entries)[*count].is_dir = is_dir;
	(*count)++;
}

static void join_path(char *out, size_t size, const char *dir, const char *name) {
	if (strcmp(dir, "/") == 0) {
		snprintf(out, size, "/%s", name);
	} else {
		snprintf(out, size, "%s/%s", dir, name);
	}
}

int scan_directory(const char *path, MusicList *list, int include_dirs) {
	DIR *dir = opendir(path);
	if (!dir) return -1;

	int capacity = 16;
	int count = 0;
	Entry *entries = malloc(capacity * sizeof(Entry));

	if (include_dirs && strcmp(path, "/") != 0) {
		char parent[4096];
		join_path(parent, sizeof(parent), path, "..");
		push_entry(&entries, &count, &capacity, "../", parent, 1);
	}

	struct dirent *dent;
	while ((dent = readdir(dir)) != NULL) {
		const char *name = dent->d_name;
		if (name[0] == '.') continue; /* skip ".", "..", and hidden entries */

		char fullpath[4096];
		join_path(fullpath, sizeof(fullpath), path, name);

		struct stat st;
		if (stat(fullpath, &st) != 0) continue;

		if (S_ISDIR(st.st_mode)) {
			if (!include_dirs) continue;
			char label[512];
			snprintf(label, sizeof(label), "%s/", name);
			push_entry(&entries, &count, &capacity, label, fullpath, 1);
		} else if (S_ISREG(st.st_mode) && has_mp3_ext(name)) {
			push_entry(&entries, &count, &capacity, name, fullpath, 0);
		}
	}
	closedir(dir);

	qsort(entries, count, sizeof(Entry), cmp_entries);

	list->names = malloc((count ? count : 1) * sizeof(char *));
	list->paths = malloc((count ? count : 1) * sizeof(char *));
	list->is_dir = malloc((count ? count : 1) * sizeof(int));
	list->count = count;
	for (int i = 0; i < count; i++) {
		list->names[i] = entries[i].name;
		list->paths[i] = entries[i].path;
		list->is_dir[i] = entries[i].is_dir;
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
	free(list->is_dir);
	list->names = NULL;
	list->paths = NULL;
	list->is_dir = NULL;
	list->count = 0;
}

int find_path(const MusicList *list, const char *path) {
	for (int i = 0; i < list->count; i++) {
		if (strcmp(list->paths[i], path) == 0) return i;
	}
	return -1;
}
