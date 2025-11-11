#include <common_2.h>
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
  if (ev.keycode == 0)
    return 0;
  size_t l1 = strlen(keyname[ev.keycode]);
  if (len >= l1 + 4) {
    if (ev.keydown) {
      sprintf((char *)buf, "kd %s\n", keyname[ev.keycode]);
    } else {
      sprintf((char *)buf, "ku %s\n", keyname[ev.keycode]);
    }
    return 1;
  } else {
    size_t l2 = len - 4;
    char real_name[l2];
    for (size_t i = 0; i < l2; i++) {
      real_name[i] = keyname[ev.keycode][i];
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
size_t fbctl_write(const void *buf, size_t offset, size_t len) { return 0; }
void init_device() {
  Log("Initializing devices...");
  ioe_init();
}
