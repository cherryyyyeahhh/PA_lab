#include <NDL.h>
#include <SDL.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define keyname(k) #k,

static const char *keyname[] = {"NONE", _KEYS(keyname)};

int SDL_PushEvent(SDL_Event *ev) { return 0; }

int SDL_PollEvent(SDL_Event *event) {
  char buf[64];
  char type[32], arg[32];
  int ret = NDL_PollEvent(buf, sizeof(buf));
  if (ret == 0)
    return 0;
  sscanf(buf, "%s %s", type, arg);
  if (strcmp(type, "mmap") == 0)
    event->type = SDL_USEREVENT;
  if (type[1] == 'd') {
    event->type = SDL_KEYDOWN;
  } else if (type[1] == 'u') {
    event->type = SDL_KEYUP;
  } else {
    assert("unknown event type");
  }
  for (int i = 0; i < sizeof(keyname) / sizeof(keyname[0]); i++) {
    if (strcmp(arg, keyname[i]) == 0) {
      event->key.keysym.sym = i;
      printf("Yes\n");
      return 1;
    }
  }
  printf("0k?\n");
  return 0;
}
/*
int SDL_WaitEvent(SDL_Event *event) {
  while (1) {
    char buf[64];
    char type[32], arg[32];
    if (NDL_PollEvent(buf, sizeof(buf))) {
      sscanf(buf, "%s %s", type, arg);
      if (type[1] == 'd') {
        event->type = SDL_KEYDOWN;
      } else if (type[1] == 'u') {
        event->type = SDL_KEYUP;
      } else {
        assert("unknown event type");
      }
      for (int i = 0; i < sizeof(keyname) / sizeof(keyname[0]); i++) {
        if (strcmp(arg, keyname[i]) == 0) {
          event->key.keysym.sym = i;
          return 1;
        }
      }
    }
  }
}


int SDL_PollEvent(SDL_Event *event) {
  char buffer[16];
  int r = read(3, buffer, sizeof(buffer));
  if (r == 0)
    return 0;

  char type[6], arg[12];
  sscanf(buffer, "%s %s", type, arg);
  if (strcmp(type, "mmap") == 0) {
    event->type = SDL_USEREVENT;
  } else if (strcmp(type, "kd") == 0 || strcmp(type, "ku") == 0) {
    if (type[1] == 'u')
      event->type = SDL_KEYUP;
    else if (type[1] == 'd')
      event->type = SDL_KEYDOWN;
    for (int i = 0; i < SDLK_COUNT; i++) {
      if (strcmp(arg, keyname[i]) == 0) {
        event->key.keysym.sym = i;
        break;
      }
    }
  }
  return 1;
}
*/

int SDL_WaitEvent(SDL_Event *event) {
  char buffer[16];
  while (read(3, buffer, sizeof(buffer)) == 0)
    ;

  char type[6], arg[12];
  sscanf(buffer, "%s %s", type, arg);
  if (strcmp(type, "mmap") == 0) {
    event->type = SDL_USEREVENT;
  } else if (strcmp(type, "kd") == 0 || strcmp(type, "ku") == 0) {
    if (type[1] == 'u')
      event->type = SDL_KEYUP;
    else if (type[1] == 'd')
      event->type = SDL_KEYDOWN;
    for (int i = 0; i < SDLK_COUNT; i++) {
      if (strcmp(arg, keyname[i]) == 0) {
        event->key.keysym.sym = i;
        break;
      }
    }
  }
  return 1;
}

int SDL_PeepEvents(SDL_Event *ev, int numevents, int action, uint32_t mask) {
  return 0;
}

uint8_t *SDL_GetKeyState(int *numkeys) { return NULL; }
