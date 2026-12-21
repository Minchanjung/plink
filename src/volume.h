#ifndef VOLUME_H
#define VOLUME_H

int volume_init(void);
void volume_cleanup(void);

int volume_get(void);
int volume_set(int percent);
int volume_change(int delta_percent);

#endif
