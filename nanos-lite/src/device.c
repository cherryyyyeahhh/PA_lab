#include "klib.h"
#include <common_2.h>
#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
#define MULTIPROGRAM_YIELD() yield()
#else
#define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) [AM_KEY_##key] = #key,

static int screen_w = 0;
static int screen_h = 0;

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
    return l1 + 4;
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
    return len;
  }
}

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T config = io_read(AM_GPU_CONFIG);
  char temp[64];
  sprintf(temp, "%d %d", config.width, config.height);
  int i = 0;
  for (; i < len && temp[i] != '\0'; i++) {
    ((char *)buf)[i] = temp[i];
  }
  return i;
}

size_t fb_write(const void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T c = io_read(AM_GPU_CONFIG);
  int x_ = (c.width - screen_w) / 2;
  int y_ = (c.height - screen_h) / 2;
  int x = offset % screen_w;
  int y = offset / screen_w;
  int count = len;
  int i = 0;
  for (; i < count; i++) {
    io_write(AM_GPU_FBDRAW, x_ + x, y_ + y, &(((uint32_t *)buf)[i]), 1, 1,
             false);
    x++;
    y = y + x / screen_w;
    x = x % screen_w;
  }
  io_write(AM_GPU_FBDRAW, 0, 0, NULL, 0, 0, true);
  return i;
}

size_t fbctl_write(const void *buf, size_t offset, size_t len) {
  int i = 0;
  const char *p = buf;
  for (; p[i] != ' '; i++) {
    screen_w = screen_w * 10 + p[i] - '0';
  }
  i++;
  for (; i < len && p[i] != '\0'; i++) {
    screen_h = screen_h * 10 + p[i] - '0';
  }
  return i;
}
void init_device() {
  Log("Initializing devices...");
  ioe_init();
}
