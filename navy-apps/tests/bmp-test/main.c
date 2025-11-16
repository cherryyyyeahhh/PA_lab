#include <BMP.h>
#include <NDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main() {
  NDL_Init(0);
  int w, h, w1, h1;
  void *bmp = BMP_Load("/share/pictures/projectn.bmp", &w, &h);
  assert(bmp);
  NDL_OpenCanvas(&w1, &h1);
  NDL_DrawRect(bmp, 0, 0, w1, h1);
  free(bmp);
  NDL_Quit();
  printf("Test ends! Spinning...\n");
  while (1)
    ;
  return 0;
}
