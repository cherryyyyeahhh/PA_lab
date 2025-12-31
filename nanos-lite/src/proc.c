#include "am.h"
#include "common_2.h"
#include <proc.h>
#define MAX_NR_PROC 4

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;

void switch_boot_pcb() { current = &pcb_boot; }

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite with arg '%p' for the %dth time!",
        (uintptr_t)arg, j);
    j++;
    yield();
  }
}

void schedule(Context *prev) {
  // current->cp = prev;
  // current = (current == &pcb[0] ? &pcb[1] : &pcb[0]);
  // return current->cp;
  return;
}

void context_kload(PCB *p, void (*entry)(void *), void *arg) {
  Area kstack = {.start = p->stack, .end = p + 1};
  p->cp = kcontext(kstack, entry, arg);
}

void init_proc() {
  /*
  switch_boot_pcb();

  naive_uload(NULL, "/bin/bmp-test");
  */
  Log("Initializing processes...");
  switch_boot_pcb();
  context_kload(&pcb[0], hello_fun, (void *)1L);
  //   context_kload(&pcb[1], hello_fun, (void *)2L);
  // context_uload(&pcb[0], "/bin/hello", NULL, NULL);
  // char *const argv[] = {"/bin/exec-test", "5", NULL};
  char *const argv[] = {"/bin/dummy", NULL};
  char *const envp[] = {NULL};
  Log("1");
  context_uload(&pcb[1], "/bin/dummy", argv, envp);
  Log("2");
}

void execve(const char *filename, char *const argv[], char *const envp[]) {
  context_uload(current, filename, argv, envp);
  switch_boot_pcb();
  yield();
}
