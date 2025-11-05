

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

// Prototype (khai báo) cho freerange_buddy
void freerange_buddy(void *pa_start, void *pa_end);

extern char end[]; // Ký hiệu cuối code kernel từ linker

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem_stub; // Đặt tên là kmem_stub để tránh xung đột

//
// HÀM INIT (Đổi tên từ kinit)
//
void
buddy_init()
{
  initlock(&kmem_stub.lock, "kmem_stub");
  freerange_buddy((void*)PGROUNDUP((uint64)end), (void*)PHYSTOP);
  printf("Buddy allocator initialized.\n");
}

//
// HÀM FREERANGE (Đổi tên từ freerange)
//
void
freerange_buddy(void *pa_start, void *pa_end)
{
  char *p = (char*)pa_start;
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    buddy_free(p); // Gọi buddy_free (phiên bản stub)
}

//
// HÀM FREE (Đổi tên từ kfree)
//
void
buddy_free(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE != 0) || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("buddy_free (stub)");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem_stub.lock);
  r->next = kmem_stub.freelist;
  kmem_stub.freelist = r;
  release(&kmem_stub.lock);
}

//
//
void*
buddy_alloc(int size) // Chúng ta có tham số 'size', nhưng sẽ lờ nó đi
{
  
  struct run *r;

  acquire(&kmem_stub.lock);
  r = kmem_stub.freelist;
  if(r)
    kmem_stub.freelist = r->next;
  release(&kmem_stub.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}
