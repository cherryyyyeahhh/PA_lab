#include "syscall.h"
#include <common_2.h>
void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;
  printf("strace: syscall %d called at pc = %d\n with args [%d  %d  %d]\n",
         a[0], c->mepc, a[1], a[2], a[3]);
  switch (a[0]) {
  case SYS_exit:
    halt(a[0]);
    break;
  case SYS_yield:
    yield();
    c->GPRx = 0;
    break;
  default:
    panic("Unhandled syscall ID = %d", a[0]);
    break;
  }
}
