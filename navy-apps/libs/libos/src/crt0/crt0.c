#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[], char *envp[]);
extern char **environ;
void call_main(uintptr_t *args) {
  char *empty[] = {NULL};
  environ = empty;
  int argc = args[0];
  char **argv = (char **)(args + 1);
  printf("argc = %d\n", argc);
  printf("%s\n", argv[0]);
  char **envp = (char **)(args + 1 + argc + 1);
  exit(main(argc, argv, envp));
  assert(0);
}
