#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "buddy.h"

#define MAX_ORDER 11 
#define N_PAGES ((PHYSTOP - KERNBASE) / PGSIZE)

extern char end[]; 

struct page {
  int allocated;     
  int order;         
  struct page *next; 
};

struct page pages[N_PAGES];

struct {
  struct spinlock lock;
  struct page *freelists[MAX_ORDER]; 
} kmem_buddy;

int
addr_to_index(void *pa) {
  uint64 offset = (uint64)pa - KERNBASE;
  return offset / PGSIZE;
}

void*
index_to_addr(int index) {
  return (void*)(KERNBASE + (index * PGSIZE));
}

void
buddy_init()
{
  initlock(&kmem_buddy.lock, "kmem_buddy");

  for (int i = 0; i < N_PAGES; i++) {
    pages[i].allocated = 1; 
    pages[i].order = 0;
    pages[i].next = 0;
  }

  for (int i = 0; i < MAX_ORDER; i++) {
    kmem_buddy.freelists[i] = 0;
  }

  void *p = (void*)PGROUNDUP((uint64)end);
  for(; p + PGSIZE <= (void*)PHYSTOP; p += PGSIZE) {
    buddy_free(p);
  }

  printf("Buddy allocator initialized.\n");
}

void*
buddy_alloc(int size)
{
  int order = 0;
  int req_size = PGSIZE;
  while(req_size < size && order < MAX_ORDER) {
    req_size *= 2;
    order++;
  }

  acquire(&kmem_buddy.lock);

  int k = order;
  while (k < MAX_ORDER && kmem_buddy.freelists[k] == 0) {
    k++;
  }

  if (k == MAX_ORDER) { 
    release(&kmem_buddy.lock);
    return 0;
  }

  struct page *p = kmem_buddy.freelists[k];
  kmem_buddy.freelists[k] = p->next;
  p->allocated = 1;

  while (k > order) {
    k--; 
    int idx = p - pages;
    int buddy_idx = idx + (1 << k);
    struct page *buddy = &pages[buddy_idx];

    buddy->allocated = 0;
    buddy->order = k;
    buddy->next = kmem_buddy.freelists[k];
    kmem_buddy.freelists[k] = buddy;
    
    p->order = k; 
  }
  
  release(&kmem_buddy.lock);
  
  void *pa = index_to_addr(p - pages);
  memset(pa, 5, size); 
  return pa;
}

void
buddy_free(void *pa)
{
  if(((uint64)pa % PGSIZE != 0) || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("buddy_free");

  int idx = addr_to_index(pa);
  
  acquire(&kmem_buddy.lock);
  
  if (pages[idx].allocated == 0) {
    panic("buddy_free: double free");
  }

  struct page *p = &pages[idx];
  p->allocated = 0;
  int order = p->order;

  while (order < MAX_ORDER - 1) {
    int buddy_idx = idx ^ (1 << order);
    
    if (buddy_idx >= N_PAGES) break;
    
    struct page *buddy = &pages[buddy_idx];
    
    if (buddy->allocated == 1 || buddy->order != order) {
      break; 
    }

    struct page **prev = &kmem_buddy.freelists[order];
    while (*prev != buddy) {
        prev = &(*prev)->next;
    }
    *prev = buddy->next;

    if (buddy_idx < idx) {
        p = buddy;
        idx = buddy_idx;
    }

    order++;
    p->order = order;
  }

  p->next = kmem_buddy.freelists[order];
  kmem_buddy.freelists[order] = p;

  release(&kmem_buddy.lock);
  
  memset(pa, 1, PGSIZE);
}

void
buddy_print_stats(void)
{
  printf("--- Buddy Stats ---\n");
  int total_free_pages = 0;

  acquire(&kmem_buddy.lock);
  
  for (int k = 0; k < MAX_ORDER; k++) {
    int count = 0;
    struct page *curr = kmem_buddy.freelists[k];
    while(curr) {
      count++;
      curr = curr->next;
    }
    
    int pages_in_block = (1 << k);
    total_free_pages += count * pages_in_block;
    
    if (count > 0) {
        printf("Order %d (%d KB): %d blocks\n", k, (pages_in_block * 4), count);
    }
  }
  
  release(&kmem_buddy.lock);
  printf("Total free pages: %d\n", total_free_pages);
  printf("-------------------\n");
}

// Ham in ban do bo nho truc quan
void
buddy_print_map(void)
{
  printf("--- Memory Map ---\n");
  
  acquire(&kmem_buddy.lock);
  
  // Duyet tu Order cao xuong thap
  for (int k = MAX_ORDER - 1; k >= 0; k--) {
    int size_kb = (1 << k) * 4;
    printf("Order %2d (%4d KB): ", k, size_kb);
    
    struct page *p = kmem_buddy.freelists[k];
    int count = 0;
    
    // In toi da 40 block de khong tran man hinh
    while(p && count < 40) {
      printf("[] "); 
      p = p->next;
      count++;
    }
    
    if (p) printf("..."); 
    printf("\n");
  }
  
  release(&kmem_buddy.lock);
  printf("------------------\n");
}

uint64
rand_pseudo(uint64 *seed)
{
  *seed = *seed * 6364136223846793005ULL + 1442695040888963407ULL;
  return *seed;
}

void
memtest(void)
{
  printf("memtest: starting...\n");

  const int N = 2000; 
  static void *ptrs[2000];
  uint64 seed = 1234; 

  int allocated_count = 0;

  for(int i = 0; i < N; i++){
    
    // In ban do khi chay duoc mot nua de thay su phan manh
    if (i == 1000) {
        printf("\n[Snapshot at 50%% allocation]\n");
        buddy_print_map();
    }

    int order = rand_pseudo(&seed) % 5; 
    int size = PGSIZE * (1 << order); 

    ptrs[i] = buddy_alloc(size);

    if(ptrs[i] == 0){
      break;
    }

    memset(ptrs[i], i % 255, size);
    allocated_count++;
  }

  printf("memtest: allocated %d blocks\n", allocated_count);

  for(int i = 0; i < allocated_count; i++){
    char *p = (char*)ptrs[i];
    if ((uint8)(*p) != (i % 255)) {
        panic("memtest: data corruption");
    }
    buddy_free(ptrs[i]);
  }

  printf("memtest: PASS\n");
}
