#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SDL_malloc malloc
#define SDL_free free
#define SDL_realloc realloc

#define SDL_STBIMAGE_IMPLEMENTATION
#include "SDL_stbimage.h"

SDL_Surface *IMG_Load_RW(SDL_RWops *src, int freesrc) {
  assert(src->type == RW_TYPE_MEM);
  assert(freesrc == 0);
  return NULL;
}

SDL_Surface *IMG_Load(const char *filename) {
  FILE *f = fopen(filename, "r");
  fseek(f, 0, SEEK_END);
  size_t s = ftell(f);
  char *buffer = malloc(s);
  fseek(f, 0, SEEK_SET);
  fread(buffer, s, 1, f);
  fclose(f);
  SDL_Surface *surface = STBIMG_LoadFromMemory(buffer, s);
  free(buffer);
  return surface;
}

int IMG_isPNG(SDL_RWops *src) { return 0; }

SDL_Surface *IMG_LoadJPG_RW(SDL_RWops *src) { return IMG_Load_RW(src, 0); }

char *IMG_GetError() { return "Navy does not support IMG_GetError()"; }
