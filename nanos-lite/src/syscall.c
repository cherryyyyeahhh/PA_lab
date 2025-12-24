#include "syscall.h"
#include "am.h"
#include "proc.h"
#include <common_2.h>
#include <fs.h>
#include <stdint.h>
struct timeval {
  long tv_sec;
  long tv_usec;
};
static int sys_write(int fd, void *buf, size_t len);
static int sys_brk();
static int sys_open(const char *path, int flags, int mode);
static size_t sys_read(int fd, void *buf, size_t len);
static size_t sys_close(int fd);
static size_t sys_lseek(int fd, size_t offset, int whence);
static int sys_gettimeofday(struct timeval *tv);
static int sys_ioe_read(int reg, void *buf);
static int sys_ioe_write(int reg, void *buf);
static int sys_execve(const char *path, char *const argv[], char *const envp[]);

void strace_printf(int a0, int a1, int a2, int a3, Context *c);

void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;
  // strace_printf(a[0], a[1], a[2], a[3], c);
  switch (a[0]) {
  case SYS_exit:
    halt(0);
    // c->GPRx = sys_execve("/bin/nterm", NULL, NULL);
    break;
  case SYS_yield:
    yield();
    c->GPRx = 0;
    break;
  case SYS_write:
    c->GPRx = sys_write((int)a[1], (void *)a[2], (size_t)a[3]);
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
  case SYS_gettimeofday:
    c->GPRx = sys_gettimeofday((struct timeval *)a[1]);
    break;
  case SYS_ioe_read:
    c->GPRx = sys_ioe_read(a[1], (void *)a[2]);
    break;
  case SYS_ioe_write:
    c->GPRx = sys_ioe_write(a[1], (void *)a[2]);
    break;
  case SYS_execve:
    if (fs_open((const char *)a[1], (int)a[2], (int)a[3]) == -1) {
      c->GPRx = -2;
      break;
    }
    c->GPRx = sys_execve((const char *)a[1], (char **)a[2], (char **)a[3]);
    break;
  default:
    panic("Unhandled syscall ID = %d", a[0]);
    break;
  }
}

static int sys_write(int fd, void *buf, size_t len) {
  return fs_write(fd, buf, len);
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
static int sys_gettimeofday(struct timeval *restrict tv) {
  uint64_t time = io_read(AM_TIMER_UPTIME).us;
  tv->tv_sec = time / 1000000;
  tv->tv_usec = time % 1000000;
  return 0;
}
static int sys_ioe_read(int reg, void *buf) {
  ioe_read(reg, buf);
  return 0;
}
static int sys_ioe_write(int reg, void *buf) {
  ioe_write(reg, buf);
  return 0;
}
static int sys_execve(const char *path, char *const argv[],
                      char *const envp[]) {
  execve(path, argv, envp);
  return 0;
}

static size_t sys_close(int fd) { return fs_close(fd); }
static int sys_brk() { return 0; }

void strace_printf(int a0, int a1, int a2, int a3, Context *c) {
  char *name = fs_name((int)a1);
  printf("strace: syscall %d called at pc = %x with args [%d  %d  %d] %s\n", a0,
         c->mepc, a1, a2, a3, name); // 利用fd文件名strace
}
