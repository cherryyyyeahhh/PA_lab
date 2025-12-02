#include <am.h>
#include <amdev.h>
#include <fs.h>

typedef size_t (*ReadFn)(void *buf, size_t offset, size_t len);
typedef size_t (*WriteFn)(const void *buf, size_t offset, size_t len);

size_t ramdisk_read(void *buf, size_t offset, size_t len);
size_t ramdisk_write(const void *buf, size_t offset, size_t len);

size_t dispinfo_read(void *buf, size_t offset, size_t len);
size_t serial_write(const void *buf, size_t offset, size_t len);
size_t events_read(void *buf, size_t offset, size_t len);
size_t fbctl_write(const void *buf, size_t offset, size_t len);
size_t fb_write(const void *buf, size_t offset, size_t len);
// size_t sbctl_write(const void *buf, size_t offset, size_t len);
// size_t sbctl_read(void *buf, size_t offset, size_t len);
// size_t sb_write(const void *buf, size_t offset, size_t len);
typedef struct {
  char *name;
  size_t size;
  size_t disk_offset;
  ReadFn read;
  WriteFn write;
  size_t open_offset;
} Finfo;

enum {
  FD_STDIN,
  FD_STDOUT,
  FD_STDERR,
  FD_DEV_EVENT,
  FD_DEV_FBCTL,
  FD_DEV_FB,
  FB_PROC_DISPINFO
  // FD_DEV_SBCTL,
  // FD_DEV_SB
};

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
    [FD_STDIN] = {"stdin", 0, 0, invalid_read, invalid_write},
    [FD_STDOUT] = {"stdout", 0, 0, invalid_read, serial_write},
    [FD_STDERR] = {"stderr", 0, 0, invalid_read, serial_write},
    [FD_DEV_EVENT] = {"/dev/events", 0, 0, events_read, invalid_write},
    [FD_DEV_FBCTL] = {"/dev/fbctl", 0, 0, invalid_read, fbctl_write},
    [FD_DEV_FB] = {"/dev/fb", 0, 0, invalid_read, fb_write},
    [FB_PROC_DISPINFO] = {"/proc/dispinfo", 0, 0, dispinfo_read, invalid_write},
//[FD_DEV_SBCTL] = {"/dev/sbctl", 0, 0, sbctl_read, sbctl_write},
//[FD_DEV_SB] = {"/dev/sb", 0, 0, invalid_read, sb_write},
#include "files.h"
};

void init_fs() {
  // TODO: initialize the size of /dev/fb
  char buf[64];
  dispinfo_read(buf, 0, 64);
  int i = 0;
  int w = 0;
  int h = 0;
  for (; buf[i] != ' '; i++) {
    w = w * 10 + buf[i] - '0';
  }
  i++;
  for (; buf[i] != '\0'; i++) {
    h = h * 10 + buf[i] - '0';
  }
  file_table[FD_DEV_FB].size = w * h * 4;
}

int fs_open(const char *pathname, int flags, int mode) {
  for (size_t i = 0; i < sizeof(file_table) / sizeof(Finfo); i++) {
    if (strcmp(pathname, file_table[i].name) == 0) {
      file_table[i].open_offset = 0;
      return i;
    }
  }
  printf("do not find pathname: %s\n", pathname);
  panic("File %s not found!", pathname);
  return -1;
}

size_t fs_read(int fd, void *buf, size_t len) {
  Finfo *f = &file_table[fd];
  if (f->read != NULL) {
    return f->read(buf, f->open_offset, len);
  }
  size_t read_len =
      (f->open_offset + len > f->size) ? (f->size - f->open_offset) : len;
  size_t offset = f->disk_offset + f->open_offset;
  ramdisk_read(buf, offset, read_len);
  f->open_offset += read_len;
  return read_len;
}

size_t fs_write(int fd, const void *buf, size_t len) {
  Finfo *f = &file_table[fd];
  if (f->write != NULL) {
    return f->write(buf, f->open_offset, len);
  }
  if (f->size - f->open_offset == 0) {
    return 0;
  }
  size_t write_len =
      (f->open_offset + len > f->size) ? (f->size - f->open_offset) : len;
  size_t offset = f->disk_offset + f->open_offset;
  ramdisk_write(buf, offset, write_len);
  f->open_offset += write_len;
  return write_len;
}

size_t fs_lseek(int fd, size_t offset, int whence) {
  Finfo *f = &file_table[fd];
  size_t new_offset = 0;
  switch (whence) {
  case SEEK_SET:
    new_offset = offset;
    break;
  case SEEK_CUR:
    new_offset = f->open_offset + offset;
    break;
  case SEEK_END:
    new_offset = f->size + offset;
    break;
  default:
    panic("Invalid whence: %d", whence);
  }
  assert(new_offset <= f->size);
  f->open_offset = new_offset;
  return f->open_offset;
}

int fs_close(int fd) { return 0; }
char *fs_name(int fd) {
  if (fd > -1 && fd < 23) {
    return file_table[fd].name;
  } else {
    return "qqq";
  } // 具体到时候要用新增传参数a[0] 先判断系统调用类型然后再看是否需要打印文件名
}
