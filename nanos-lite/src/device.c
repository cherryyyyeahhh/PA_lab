#include <common_2.h>
#include <dlfcn.h>
#include <stdio.h>

#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
#define MULTIPROGRAM_YIELD() yield()
#else
#define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) [AM_KEY_##key] = #key,

static const char *keyname[256]
    __attribute__((used)) = {[AM_KEY_NONE] = "NONE", AM_KEYS(NAME)};

size_t serial_write(const void *buf, size_t offset, size_t len) {
  int ret = 0;
  for (size_t i = 0; i < len; i++) {
    putch(((char *)buf)[i]);
    ret++;
  }
  return ret;
}

size_t events_read(void *buf, size_t offset, size_t len) {
  AM_INPUT_KEYBRD_T ev = io_read(AM_INPUT_KEYBRD);
  if (ev.keycode == AM_KEY_NONE)
    return 0;
  char *name = (char *)keyname[ev.keycode];
  size_t l1 = strlen(name);
  if (len >= l1 + 4) {
    if (ev.keydown) {
      sprintf((char *)buf, "kd %s\n", name);
    } else {
      sprintf((char *)buf, "ku %s\n", name);
    }
    return 1;
  } else {
    size_t l2 = len - 4;
    char real_name[l2];
    for (size_t i = 0; i < l2; i++) {
      real_name[i] = name[i];
    }
    if (ev.keydown) {
      sprintf((char *)buf, "kd %s\n", real_name);
    } else {
      sprintf((char *)buf, "ku %s\n", real_name);
    }
    return 1;
  }
}
size_t dispinfo_read(void *buf, size_t offset, size_t len) { return 0; }

size_t fb_write(const void *buf, size_t offset, size_t len) { return 0; }

void init_device() {
  Log("Initializing devices...");
  ioe_init();
}
