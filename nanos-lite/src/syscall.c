#include "syscall.h"
#include <common_2.h>
#include <fs.h>
static int sys_write(int fd, void *buf, size_t len);
static int sys_brk();
static int sys_open(const char *path, int flags, int mode);
static size_t sys_read(int fd, void *buf, size_t len);
static size_t sys_close(int fd);
static size_t sys_lseek(int fd, size_t offset, int whence);

void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;
  // printf("\n");
  // printf("strace: syscall %d called at pc = %x with args [%d  %d  %d]\n",
  // a[0],
  //       c->mepc, a[1], a[2], a[3]); //利用fd文件名strace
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
      c->GPRx = fs_write((int)a[1], (void *)a[2], (size_t)a[3]);
    }
    break;
  case SYS_brk:
    c->GPRx = sys_brk();
    break;
  case SYS_open:
    c->GPRx = sys_open((const char *)a[1], (int)a[2], (int)a[3]);
    break;
  case SYS_read:
    c->GPRx = sys_read((int)a[1], (void *)a[2], (size_t)a[3]);
    break;
  case SYS_close:
    c->GPRx = sys_close((int)a[1]);
    break;
  case SYS_lseek:
    c->GPRx = sys_lseek((int)a[1], (size_t)a[2], (int)a[3]);
    break;
  default:
    panic("Unhandled syscall ID = %d", a[0]);
    break;
  }
  char *name = fs_name((int)a[1]);
  printf("%s", name);
}

static int sys_write(int fd, void *buf, size_t len) {
  int ret = 0;
  for (size_t i = 0; i < len; i++) {
    putch(((char *)buf)[i]);
    ret++;
  }
  return ret;
}
static size_t sys_read(int fd, void *buf, size_t len) {
  return fs_read(fd, buf, len);
}
static int sys_open(const char *path, int flags, int mode) {
  return fs_open(path, flags, mode);
}
static size_t sys_lseek(int fd, size_t offset, int whence) {
  return fs_lseek(fd, offset, whence);
}
static size_t sys_close(int fd) { return fs_close(fd); }
static int sys_brk() { return 0; }
