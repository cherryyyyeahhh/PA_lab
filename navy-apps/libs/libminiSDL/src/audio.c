#include <NDL.h>
#include <SDL.h>
/*
#include <stdint.h>
static void (*callback)(void *userdata, uint8_t *stream, int len) = NULL;
static uint32_t length_needed = 0;
static int16_t *buf = NULL;
static uint32_t start_time = 0;
static uint32_t time = 0;
void CallbackHelper() {
  uint32_t current_time = NDL_GetTicks();
  if (current_time - start_time < time) {
    return;
  }
  start_time = current_time;
  if (NDL_QueryAudio() > length_needed) {
    if (callback) {
      callback(NULL, (uint8_t *)buf, length_needed);
      NDL_PlayAudio(buf, length_needed);
    }
  }
}*/

int SDL_OpenAudio(SDL_AudioSpec *desired, SDL_AudioSpec *obtained) {
  /*NDL_OpenAudio(desired->freq, desired->channels, desired->samples);
  time = desired->samples * 1000 / desired->freq;
  start_time = NDL_GetTicks();
  obtained->freq = desired->freq;
  obtained->channels = desired->channels;
  obtained->samples = desired->samples;
  callback = desired->callback;
  length_needed = desired->samples * desired->channels * sizeof(int16_t);
  buf = malloc(length_needed);*/
  return 0;
}

void SDL_CloseAudio() {
  /*length_needed = 0;
  free(buf);*/
}

void SDL_PauseAudio(int pause_on) {}

void SDL_MixAudio(uint8_t *dst, uint8_t *src, uint32_t len, int volume) {}

SDL_AudioSpec *SDL_LoadWAV(const char *file, SDL_AudioSpec *spec,
                           uint8_t **audio_buf, uint32_t *audio_len) {
  return NULL;
}

void SDL_FreeWAV(uint8_t *audio_buf) {}

void SDL_LockAudio() {}

void SDL_UnlockAudio() {}
