#include <am.h>
#include <klib.h>
#include <nemu.h>

static AddrSpace kas = {};
static void *(*pgalloc_usr)(int) = NULL;
static void (*pgfree_usr)(void *) = NULL;
static int vme_enable = 0;

static Area segments[] = { // Kernel memory mappings
    NEMU_PADDR_SPACE};

#define USER_SPACE RANGE(0x40000000, 0x80000000)

static inline void set_satp(void *pdir) {
  uintptr_t mode = 1ul << (__riscv_xlen - 1);
  asm volatile("csrw satp, %0" : : "r"(mode | ((uintptr_t)pdir >> 12)));
}

static inline uintptr_t get_satp() {
  uintptr_t satp;
  asm volatile("csrr %0, satp" : "=r"(satp));
  return satp << 12;
}

bool vme_init(void *(*pgalloc_f)(int), void (*pgfree_f)(void *)) {
  pgalloc_usr = pgalloc_f;
  pgfree_usr = pgfree_f;

  kas.ptr = pgalloc_f(PGSIZE); // 这里分配了一页作为页目录

  int i;
  for (i = 0; i < LENGTH(segments); i++) {
    void *va = segments[i].start;
    for (; va < segments[i].end; va += PGSIZE) {
      map(&kas, va, va, 0);
    }
  }

  set_satp(kas.ptr); // 传入页目录地址，开启分页
  vme_enable = 1;

  return true;
}

void protect(AddrSpace *as) {
  PTE *updir = (PTE *)(pgalloc_usr(PGSIZE));
  as->ptr = updir;
  as->area = USER_SPACE;
  as->pgsize = PGSIZE;
  // map kernel space
  memcpy(updir, kas.ptr, PGSIZE);
}

void unprotect(AddrSpace *as) {}

void __am_get_cur_as(Context *c) {
  c->pdir = (vme_enable ? (void *)get_satp() : NULL);
}

void __am_switch(Context *c) {
  if (vme_enable && c->pdir != NULL) {
    set_satp(c->pdir);
  }
}

void map(AddrSpace *as, void *va, void *pa, int prot) {
  PTE *pdir = (PTE *)as->ptr;
  uint32_t vpn1 = ((uint32_t)va >> 22) & 0x3FF; // 高 10 位
  uint32_t vpn0 = ((uint32_t)va >> 12) & 0x3FF; // 低 10 位
  if (!(pdir[vpn1] & PTE_V)) {
    pdir[vpn1] =
        ((uintptr_t)(pgalloc_usr(PGSIZE)) >> 12 << 10) |
        PTE_V; // 分配页表。相较于单级页表，可以按需分配，而不用一次性分配大块内存
  }
  PTE *ptab = (PTE *)((pdir[vpn1] >> 10) << 12);
  ptab[vpn0] =
      ((uintptr_t)pa >> 12 << 10) | PTE_V | PTE_R | PTE_W | PTE_X | PTE_U;
}

Context *ucontext(AddrSpace *as, Area kstack, void *entry) {
  Context *c = (Context *)(kstack.end - sizeof(Context));
  memset(c, 0, sizeof(Context));
  c->mepc = (uintptr_t)entry - 4;
  c->mstatus = 0x1800;
  c->pdir = as->ptr;
  return c;
}
