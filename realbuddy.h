#ifndef BUDDY_H
#define BUDDY_H

void buddy_init(void);
void* buddy_alloc(int size);
void buddy_free(void* p);

#endif
