#include "klib.h"
#include <common_2.h>
#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
#define MULTIPROGRAM_YIELD() yield()
#else
#define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) [AM_KEY_##key] = #key,
/*
static int screen_w = 0;
static int screen_h = 0;
static int canvas_ready = 0;
*/
static int canvas_width = 0;
static int canvas_height = 0;
static int canvas_x = 0;
static int canvas_y = 0;
static int canvas_ready = 0;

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
  printf("111\n");
  if (canvas_ready) {
    const char *s = "mmap ok";
    size_t l = strlen(s);
    size_t p = 0;
    for (; p < l && p <= len; p++)
      ((char *)buf)[p] = s[p];
    canvas_ready = false;
    return p;
  }
  AM_INPUT_KEYBRD_T ev = io_read(AM_INPUT_KEYBRD);
  if (ev.keycode == 0)
    return 0;
  size_t l1 = strlen(keyname[ev.keycode]);
  if (len >= l1 + 3) {
    if (ev.keydown) {
      sprintf((char *)buf, "kd %s", keyname[ev.keycode]);
    } else {
      sprintf((char *)buf, "ku %s", keyname[ev.keycode]);
    }
    return l1 + 3;
  } else {
    size_t l2 = len - 3;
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
/*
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
  canvas_ready = 1;
  return i;
}
*/
/*size_t events_read(void *buf, size_t offset, size_t len) {
  if (canvas_ready) {
    const char *s = "mmap ok";
    size_t l = strlen(s);
    size_t p = 0;
    for (; p < l && p <= len; p++)
      ((char *)buf)[p] = s[p];
    canvas_ready = false;
    return p;
  }

  AM_INPUT_KEYBRD_T e = io_read(AM_INPUT_KEYBRD);
  if (e.keycode == 0)
    return 0;

  char buffer[3] = {[0] = 'k', [2] = ' '};
  if (e.keydown)
    buffer[1] = 'd';
  else
    buffer[1] = 'u';

  size_t p = 0;
  for (int i = 0; i < 3 && p < len; i++, p++)
    ((char *)buf)[p] = buffer[i];

  size_t l = strlen(keyname[e.keycode]);
  for (int i = 0; i < l && p < len; i++, p++)
    ((char *)buf)[p] = keyname[e.keycode][i];
  if (p < len)
    ((char *)buf)[p++] = '\n';
  if (p < len)
    ((char *)buf)[p++] = 0;

  return p;
} // todo*/

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T config = io_read(AM_GPU_CONFIG);
  char buffer[32];
  sprintf(buffer, "%d %d", config.width, config.height);
  int p = 0;
  for (; p < len && buffer[p] != '\0'; p++)
    ((char *)buf)[p] = buffer[p];
  return p;
}

size_t fb_write(const void *buf, size_t offset, size_t len) {
  int x = (offset / 4) % canvas_width;
  int y = (offset / 4) / canvas_width;
  int count = len / 4;
  int i = 0;
  for (; i < count; i++) {
    io_write(AM_GPU_FBDRAW, canvas_x + x, canvas_y + y, &((uint32_t *)buf)[i],
             1, 1, false);
    x++;
    y += (x == canvas_width);
    x %= canvas_width;
  }
  io_write(AM_GPU_FBDRAW, 0, 0, NULL, 0, 0, true);
  return i * 4;
} // todo

size_t fbctl_write(const void *buf, size_t offset, size_t len) {
  int width = 0;
  int height = 0;
  int i = 0;
  const char *s = buf;
  for (; i < len && s[i] != ' '; i++) {
    width = width * 10 + s[i] - '0';
  }
  i++;
  for (; i < len && s[i] != '\0'; i++) {
    height = height * 10 + s[i] - '0';
  }
  canvas_width = width;
  canvas_height = height;
  canvas_ready = true;

  AM_GPU_CONFIG_T c = io_read(AM_GPU_CONFIG);
  canvas_x = (c.width - width) / 2;
  canvas_y = (c.height - height) / 2;
  return i;
}

void init_device() {
  Log("Initializing devices...");
  ioe_init();
}
/* 未实现的音频相关函数
size_t sbctl_write(const void *buf, size_t offset, size_t len) {
  if (len < 12)
    return 0;
  uint32_t freq = *((uint32_t *)buf + 0);
  uint32_t channels = *((uint32_t *)buf + 1);
  uint32_t samples = *((uint32_t *)buf + 2);
  io_write(AM_AUDIO_CTRL, freq, channels, samples);
  return 12;
}
size_t sbctl_read(void *buf, size_t offset, size_t len) {
  return io_read(AM_AUDIO_CONFIG).bufsize - io_read(AM_AUDIO_STATUS).count;
}
size_t sb_write(const void *buf, size_t offset, size_t len) {
  Area audio_buf;
  audio_buf.start = (void *)buf;
  audio_buf.end = (void *)buf + len;
  io_write(AM_AUDIO_PLAY, audio_buf);
  return len;
}*/
