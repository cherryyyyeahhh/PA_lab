#include <SDL.h>
#include <nterm.h>
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>

char handle_key(SDL_Event *ev);

static void sh_printf(const char *format, ...) {
  static char buf[256] = {};
  va_list ap;
  va_start(ap, format);
  int len = vsnprintf(buf, 256, format, ap);
  va_end(ap);
  term->write(buf, len);
}

static void sh_banner() {
  sh_printf("Built-in Shell in NTerm (NJU Terminal)\n\n");
}

static void sh_prompt() { sh_printf("sh> "); }
/*
static void sh_handle_cmd(const char *cmd) {
  if (cmd == nullptr || cmd[0] == '\0')
    return;
  // 这里简单去掉换行
  char prog[128];
  strncpy(prog, cmd, sizeof(prog));
  prog[sizeof(prog) - 1] = '\0';
  if (prog[strlen(prog) - 1] == '\n') {
    prog[strlen(prog) - 1] = '\0';
  }
  if (strcmp(prog, "exit") == 0) {
    sh_printf("Bye!\n");
    exit(0);
  }
  execve(prog, NULL, NULL);
}
*/
static void sh_handle_cmd(const char *cmd) {
  if (cmd == NULL || cmd[0] == '\0')
    return;
  char buf[256];
  strncpy(buf, cmd, sizeof(buf));
  buf[sizeof(buf) - 1] = '\0';
  size_t len = strlen(buf);
  if (len > 0 && buf[len - 1] == '\n') {
    buf[len - 1] = '\0';
  }
  if (strcmp(buf, "exit") == 0) {
    sh_printf("Bye!\n");
    exit(0);
  }
  char *argv[16];
  int argc = 0;
  char *p = buf;
  while (*p && argc < 15) {
    while (*p == ' ')
      p++;
    if (*p == '\0')
      break;
    argv[argc++] = p;
    while (*p && *p != ' ')
      p++;
    if (*p == ' ') {
      *p = '\0';
      p++;
    }
  }
  argv[argc] = NULL;
  if (argc == 0)
    return;
  /*char fullpath[128];
  const char prefix[] = "/bin/";
  strcpy(fullpath, prefix);
  strcat(fullpath, argv[0]);
  argv[0] = fullpath;
  execve(argv[0], argv, NULL);
  */
  printf("at nterm try to execvp %s\n", argv[0]);
  execvp(argv[0], argv);
  sh_printf("Command not found: %s\n", argv[0]);
}

void builtin_sh_run() {
  sh_banner();
  sh_prompt();

  while (1) {
    SDL_Event ev;
    if (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_KEYUP || ev.type == SDL_KEYDOWN) {
        const char *res = term->keypress(handle_key(&ev));
        if (res) {
          sh_handle_cmd(res);
          sh_prompt();
        }
      }
    }
    refresh_terminal();
  }
}
