/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include "debug.h"
#include <SDL2/SDL.h>
#include <common.h>
#include <device/map.h>

enum {
  reg_freq,
  reg_channels,
  reg_samples,
  reg_sbuf_size, // 缓冲区大小
  reg_init,
  reg_count,
  nr_reg
};

static uint8_t *sbuf = NULL;        // 流缓冲区 等待写入音频设备
static uint32_t *audio_base = NULL; // 指向音频寄存器的基地址

static uint8_t temp_buf[CONFIG_SB_SIZE]; // 中转缓冲区
static uint32_t temp_buf_len = 0;
static uint32_t temp_head = 0;
static uint32_t temp_tail = 0;

static SDL_AudioSpec s = {};

static void set_count(uint32_t count) {
  temp_buf_len = count;
  audio_base[reg_count] = count;
}

static void audio_callback(void *userdata, uint8_t *stream, int len) {
  int i = 0;
  if (temp_buf_len >= len) {
    for (i = 0; i < len; i++) {
      stream[i] = temp_buf[(temp_head + i) % CONFIG_SB_SIZE];
    }
    temp_head = (temp_head + len) % CONFIG_SB_SIZE;
    set_count(temp_buf_len - len);
  } else if (temp_buf_len > 0) {
    for (i = 0; i < temp_buf_len; i++) {
      stream[i] = temp_buf[(temp_head + i) % CONFIG_SB_SIZE];
    }
    for (; i < len; i++) {
      stream[i] = 0;
    }
    temp_head = (temp_head + temp_buf_len) % CONFIG_SB_SIZE;
    set_count(0);
  } else {
    for (i = 0; i < len; i++) {
      stream[i] = 0;
    }
  }
}

static void audio_io_handler(uint32_t offset, int len, bool is_write) {
  // printf("yes");
  int reg = offset / 4;
  if (reg == reg_init && is_write && audio_base[reg_init] == 1) {
    s.format =
        AUDIO_S16SYS; // 假设系统中音频数据的格式总是使用16位有符号数来表示
    s.userdata = NULL; // 不使用

    s.freq = audio_base[reg_freq];
    s.channels = audio_base[reg_channels];
    s.samples = audio_base[reg_samples];
    s.callback = audio_callback;

    SDL_InitSubSystem(SDL_INIT_AUDIO);
    SDL_OpenAudio(&s, NULL);
    SDL_PauseAudio(0);
  }
}

static void audio_sbuf_io_handler(uint32_t offset, int len, bool is_write) {
  // 创建一个中转缓冲区 AM_AUDIO_PLAY, AM声卡播放寄存器, 可将[buf.start,
  // buf.end)这个内容在nemu的体现就是写入sbuf返回offset和len
  assert(is_write);
  assert(offset + len <= CONFIG_SB_SIZE);
  memcpy(temp_buf + temp_tail, sbuf + offset, len);
  temp_tail = (temp_tail + len) % CONFIG_SB_SIZE;
  set_count(temp_buf_len + len);
}

void init_audio() {
  uint32_t space_size = sizeof(uint32_t) * nr_reg;
  audio_base = (uint32_t *)new_space(space_size);
  audio_base[reg_sbuf_size] = CONFIG_SB_SIZE;
#ifdef CONFIG_HAS_PORT_IO
  add_pio_map("audio", CONFIG_AUDIO_CTL_PORT, audio_base, space_size,
              audio_io_handler);
#else
  add_mmio_map(
      "audio", CONFIG_AUDIO_CTL_MMIO, audio_base, space_size,
      audio_io_handler); // 对audio数据寄存器的读写会调用audio_io_handler
#endif

  sbuf = (uint8_t *)new_space(
      CONFIG_SB_SIZE); // 对音频缓冲区的读写应该调用缓冲区处理函数

  set_count(0);
  add_mmio_map("audio-sbuf", CONFIG_SB_ADDR, sbuf, CONFIG_SB_SIZE,
               audio_sbuf_io_handler);
}
