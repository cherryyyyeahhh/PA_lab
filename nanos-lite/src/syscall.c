#include "syscall.h"
#include <common_2.h>
void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;

  switch (a[0]) {
  default:
    panic("Unhandled syscall ID = %d", a[0]);
    // printf("Unhandled syscall ID = %d\n", a[0]);
    break;
  }
}
