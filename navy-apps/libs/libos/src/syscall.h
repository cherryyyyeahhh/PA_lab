#ifndef __SYSCALL_H__
#define __SYSCALL_H__

enum {
  SYS_exit, // 0
  SYS_yield,
  SYS_open, // 2
  SYS_read,
  SYS_write, // 4
  SYS_kill,
  SYS_getpid, // 6
  SYS_close,
  SYS_lseek, // 8
  SYS_brk,
  SYS_fstat,
  SYS_time,
  SYS_signal,
  SYS_execve,
  SYS_fork,
  SYS_link,
  SYS_unlink,
  SYS_wait,
  SYS_times,
  SYS_gettimeofday,
  SYS_ioe_read,
  SYS_ioe_write,
};

#endif
