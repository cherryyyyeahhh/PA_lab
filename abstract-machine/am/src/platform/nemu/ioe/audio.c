#include <am.h>
#include <klib.h>
#include <nemu.h>

#define AUDIO_FREQ_ADDR (AUDIO_ADDR + 0x00)
#define AUDIO_CHANNELS_ADDR (AUDIO_ADDR + 0x04)
#define AUDIO_SAMPLES_ADDR (AUDIO_ADDR + 0x08)
#define AUDIO_SBUF_SIZE_ADDR (AUDIO_ADDR + 0x0c)
#define AUDIO_INIT_ADDR (AUDIO_ADDR + 0x10)
#define AUDIO_COUNT_ADDR (AUDIO_ADDR + 0x14)

void __am_audio_init() {}

void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) {
  cfg->present = true;
  cfg->bufsize = *(uint32_t *)AUDIO_SBUF_SIZE_ADDR;
  printf("bufssize=%d", cfg->bufsize);
}

void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) {
  outl(AUDIO_FREQ_ADDR, ctrl->freq);
  outl(AUDIO_CHANNELS_ADDR, ctrl->channels);
  outl(AUDIO_SAMPLES_ADDR, ctrl->samples);
  *(uint32_t *)AUDIO_INIT_ADDR = 1;
}

void __am_audio_status(AM_AUDIO_STATUS_T *stat) {
  stat->count = *(uint32_t *)AUDIO_COUNT_ADDR;
}
void __am_audio_play(AM_AUDIO_PLAY_T *ctl) { // 完成缓冲区写入判断
  printf("play1");
  uint32_t len = ctl->buf.end - ctl->buf.start;
  uint32_t bufsize = inl(AUDIO_SBUF_SIZE_ADDR);
  uint32_t left = bufsize - *(uint32_t *)AUDIO_COUNT_ADDR; // 剩余可用空间
  printf("left=%d,bufsize=%d", left, bufsize);
  while (left < len) {
    uint32_t count = *(uint32_t *)AUDIO_COUNT_ADDR;
    left = bufsize - count;
  }
  uint8_t *dst = (uint8_t *)AUDIO_SBUF_ADDR;
  uint8_t *src = (uint8_t *)ctl->buf.start;
  memcpy(dst, src, len);
  printf("play2");
}
