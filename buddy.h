
void            buddy_init(void);
void* buddy_alloc(int size);
void            buddy_free(void* p);

void            freerange_buddy(void *pa_start, void *pa_end);
