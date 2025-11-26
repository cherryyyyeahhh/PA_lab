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

static uintptr_t loader(PCB *pcb, const char *filename) {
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
  for (size_t i = 0; i < phnum; i++) {
    if (ph[i].p_type == PT_LOAD) {
      void *va = (void *)(ph[i].p_vaddr);
      size_t memsz = ph[i].p_memsz;
      size_t filesz = ph[i].p_filesz;
      size_t offset = ph[i].p_offset;
      fs_lseek(fd, offset, SEEK_SET);
      fs_read(fd, va, filesz);
      memset(va + filesz, 0, memsz - filesz);
    }
  }
  return entry;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %p", (void *)entry);
  ((void (*)())entry)();
}
void context_uload(PCB *p, const char *filename) {
  uintptr_t entry = loader(p, filename);
  Area kstack = {.start = p->stack, .end = p + 1};
  p->cp = ucontext(NULL, kstack, (void *)entry);
  p->cp->GPRx = (unsigned int)heap.start;
}
/*
void context_uload2(PCB *p, const char *filename, char *const argv[],
                    char *const envp[]) {
  uintptr_t entry = loader(p, filename);
  Area kstack = {.start = p->stack, .end = p + 1};
  p->cp = ucontext(NULL, kstack, (void *)entry);
  p->cp->GPRx = (unsigned int)heap.start;
  char **p_argv = (char **)heap.start;
  char **p_envp;
  int argc = 0;
  while (argv[argc] != NULL) {
    p_argv[argc + 1] = argv[argc];
    argc++;
  }
  p_argv[0] = (char *)argc;
  p_envp = p_argv + argc + 1;
  int envc = 0;
  while (envp[envc] != NULL) {
    p_envp[envc] = envp[envc];
    envc++;
  }
}
*/
