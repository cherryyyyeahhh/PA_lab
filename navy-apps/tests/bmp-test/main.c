#include <BMP.h>
#include <NDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main() {
  NDL_Init(0);
  int w, h;
  printf("11\n");
  void *bmp = BMP_Load("/share/pictures/projectn.bmp", &w, &h);
  assert(bmp);
  printf("111\n");
  NDL_OpenCanvas(&w, &h);
  printf("222\n");
  NDL_DrawRect(bmp, 0, 0, w, h); // 这里开始有问题
  printf("333");
  free(bmp);
  NDL_Quit();
  printf("Test ends! Spinning...\n");
  while (1)
    ;
  return 0;
}
