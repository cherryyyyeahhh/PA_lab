#include "syscall.h"
#include <common_2.h>
void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;
  // printf("\n");
  // printf("strace: syscall %d called at pc = %x with args [%d  %d  %d]\n",
  // a[0],c->mepc, a[1], a[2], a[3]);
  switch (a[0]) {
  case SYS_exit:
    halt(a[0]);
    break;
  case SYS_yield:
    yield();
    c->GPRx = 0;
    break;
  case SYS_write:
    if (a[1] == 1 || a[1] == 2) {
      c->GPRx = sys_write((int)a[1], (void *)a[2], (size_t)a[3]);
    } else {
      panic("Only stdout/stderr are supported now!");
    }
    break;
  case SYS_brk:
    c->GPRx = sys_brk();
    break;
  default:
    panic("Unhandled syscall ID = %d", a[0]);
    break;
  }
}

int sys_write(int fd, void *buf, size_t len) {
  int ret = 0;
  for (size_t i = 0; i < len; i++) {
    putch(((char *)buf)[i]);
    ret++;
  }
  return ret;
}

int sys_brk() { return 0; }
