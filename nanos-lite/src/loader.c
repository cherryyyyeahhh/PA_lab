#include "memory.h"
#include <proc.h>
// cnm 别改位置
#include <elf.h>
#include <fs.h>

#ifdef __LP64__
#define Elf_Ehdr Elf64_Ehdr
#define Elf_Phdr Elf64_Phdr
#else
#define Elf_Ehdr Elf32_Ehdr
#define Elf_Phdr Elf32_Phdr
#endif

#if defined(__ISA_AM_NATIVE__)
#define EXPECT_TYPE EM_X86_64
#elif defined(__ISA_X86__)
#define EXPECT_TYPE EM_386
#elif defined(__ISA_MIPS32__)
#define EXPECT_TYPE EM_MIPS
#elif defined(__ISA_RISCV32__)
#define EXPECT_TYPE EM_RISCV
#else
#error Unsupported ISA
#endif

size_t get_ramdisk_size();
size_t ramdisk_read(void *buf, size_t offset, size_t len);

static uintptr_t loader(PCB *pcb, const char *filename, AddrSpace *as) {
  /*
    size_t elf_size = get_ramdisk_size();
    uint8_t *elf_buf = (uint8_t *)malloc(elf_size);
    ramdisk_read(elf_buf, 0, elf_size);
    Elf_Ehdr *elf = (Elf_Ehdr *)elf_buf;
    assert(elf->e_ident[0] == 0x7f && elf->e_ident[1] == 'E' &&
           elf->e_ident[2] == 'L' && elf->e_ident[3] == 'F');
    if (elf->e_machine != EXPECT_TYPE) {
      panic("ELF architecture mismatch! Expect %d but got %d", EXPECT_TYPE,
            elf->e_machine);
    }
    size_t entry = elf->e_entry;
    size_t phoff = elf->e_phoff;
    size_t phnum = elf->e_phnum;
    Elf_Phdr *ph = (Elf_Phdr *)(elf_buf + phoff);
    for (size_t i = 0; i < phnum; i++) {
      if (ph[i].p_type == PT_LOAD) {
        void *va = (void *)(ph[i].p_vaddr);
        size_t memsz = ph[i].p_memsz;
        size_t filesz = ph[i].p_filesz;
        size_t offset = ph[i].p_offset;
        // load segment into memory
        memcpy(va, elf_buf + offset, filesz);
        // zero the rest bytes
        memset(va + filesz, 0, memsz - filesz);
      }
    }
    free(elf_buf);
    return entry;
    */
  printf("in loader\n");
  int fd = fs_open(filename, 0, 0);
  Elf_Ehdr elf;
  fs_read(fd, &elf, sizeof(elf));
  assert(elf.e_ident[0] == 0x7f && elf.e_ident[1] == 'E' &&
         elf.e_ident[2] == 'L' && elf.e_ident[3] == 'F');
  if (elf.e_machine != EXPECT_TYPE) {
    panic("ELF architecture mismatch! Expect %d but got %d", EXPECT_TYPE,
          elf.e_machine);
  }
  size_t entry = elf.e_entry;
  size_t phoff = elf.e_phoff;
  size_t phnum = elf.e_phnum;
  Elf_Phdr ph[phnum];
  fs_lseek(fd, phoff, SEEK_SET);
  fs_read(fd, ph, sizeof(Elf_Phdr) * phnum);
  printf("phnum=%d\n", phnum);
  for (size_t i = 0; i < phnum; i++) {
    printf("in ph loop %d\n", i);
    if (ph[i].p_type == PT_LOAD) {
      printf("load segment %d\n", i);
      void *va = (void *)(ph[i].p_vaddr);
      size_t memsz = ph[i].p_memsz;   // 段的内存大小
      size_t filesz = ph[i].p_filesz; // 段在文件中的大小
      size_t offset = ph[i].p_offset;
      fs_lseek(fd, offset, SEEK_SET);
      // 虚拟地址空间映射
      // 页面未对齐的处理
      printf("1\n");
      void *page_va = va;
      void *page_pa;
      if ((int)page_va % PGSIZE != 0) {
        page_pa = new_page(1);
        memset(page_pa, 0,
               PGSIZE); // pg_alloc会清0,但是static不能用，所以手动清0
        int unaligned_size = (int)page_va % PGSIZE;
        map(as, (void *)(page_va - unaligned_size), page_pa, 1);
        uint32_t size = PGSIZE - unaligned_size;
        size = filesz < size ? filesz : size;
        size_t r = fs_read(fd, page_pa + unaligned_size, size);
        assert(r == size);
        filesz -= size;
        memsz -= size;
        page_va += PGSIZE - unaligned_size;
      }
      // 页面对齐的部分
      printf("2\n");
      while (filesz > PGSIZE) {
        page_pa = new_page(1);
        memset(page_pa, 0, PGSIZE);
        map(as, (void *)page_va, page_pa, 1);
        size_t r = fs_read(fd, page_pa, PGSIZE);
        assert(r == PGSIZE);
        filesz -= PGSIZE;
        memsz -= PGSIZE;
        page_va += PGSIZE;
      }
      if (filesz != 0) {
        page_pa = new_page(1);
        memset(page_pa, 0, PGSIZE);
        map(as, (void *)page_va, page_pa, 1);
        size_t r = fs_read(fd, page_pa, filesz);
        assert(r == filesz);
        memsz -= filesz;
        page_va += filesz;
      }
      memsz -= PGSIZE - (int)page_va % PGSIZE;
      page_va += PGSIZE - (int)page_va % PGSIZE;
      // 剩余的部分全部清0
      printf("3\n");
      while (memsz > 0) {
        page_pa = new_page(1);
        memset(page_pa, 0, PGSIZE);
        map(as, (void *)page_va, page_pa, 1);
        size_t size = memsz > PGSIZE ? PGSIZE : memsz;
        memset(page_pa, 0, size);
        memsz -= size;
        page_va += size;
      }
      printf("4");
    }
  }
  printf("loader done\n");
  return entry;
}

void context_uload(PCB *p, const char *filename, char *const argv[],
                   char *const envp[]) {
  AddrSpace as;
  protect(&as);
  p->as = as;
  printf("1");
  uintptr_t entry = loader(p, filename, &as);
  Area kstack = {.start = p->stack, .end = p + 1};
  p->cp = ucontext(NULL, kstack, (void *)entry);
  printf("1");
  // 模拟用户栈
  for (int i = 1; i <= 8; i++) {
    printf("%d", i);
    void *page_pa = new_page(1);
    memset(page_pa, 0, PGSIZE);
    map(&as, (void *)(as.area.end - i * PGSIZE), page_pa, 1);
  }
  uintptr_t sp = (uintptr_t)as.area.end;
  printf("zzzz");
  int envc = 0;
  int argvc = 0;
  if (argv == NULL) {
    argv = (char *[]){NULL};
    printf("argv = NULL\n");
  } else {
    while (argv[argvc])
      argvc++;
  }
  if (envp == NULL) {
    envp = (char *[]){NULL};
    printf("envp = NULL\n");
  } else {
    while (envp[envc]) {
      printf("envp[%d]=%s\n", envc, envp[envc]);
      envc++;
    }
  }
  printf("argvc=%d, envc=%d\n", argvc, envc);
  char *envp_addrs[envc];
  char *argv_addrs[argvc];
  for (int i = envc - 1; i >= 0; i--) {
    size_t len = strlen(envp[i]) + 1;
    sp -= len;
    memcpy((void *)sp, envp[i], len);
    envp_addrs[i] = (char *)sp;
  }
  for (int i = argvc - 1; i >= 0; i--) {
    size_t len = strlen(argv[i]) + 1;
    sp -= len;
    memcpy((void *)sp, argv[i], len);
    argv_addrs[i] = (char *)sp;
  }
  // 对齐
  sp -= (sp % 4);
  // 放指针数组
  sp -= sizeof(char *);
  *(char **)sp = NULL;
  for (int i = envc - 1; i >= 0; i--) {
    sp -= sizeof(char *);
    *(char **)sp = envp_addrs[i];
  }
  sp -= sizeof(char *);
  *(char **)sp = NULL;
  for (int i = argvc - 1; i >= 0; i--) {
    sp -= sizeof(char *);
    *(char **)sp = argv_addrs[i];
  }
  // 放argc
  sp -= sizeof(int);
  *(int *)sp = argvc;
  p->cp->GPRx = sp;
}

/*
void context_uload(PCB *p, const char *filename) {
  uintptr_t entry = loader(p, filename);
  Area kstack = {.start = p->stack, .end = p + 1};
  p->cp = ucontext(NULL, kstack, (void *)entry);
  p->cp->GPRx = (unsigned int)heap.end;
}
*/
/*
void naive_uload(PCB *pcb, const char *filename) {
  AddrSpace as;
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %p", (void *)entry);
  ((void (*)())entry)();
}
*/
