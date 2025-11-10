#include "../../libs/libndl/include/NDL.h"
#include <stdio.h>
#include <sys/time.h>
int main() {
  for (int i = 0; i < 5; i++) {
    long long start_time = NDL_GetTicks();
    printf("Current time: %ld seconds\n", start_time / 1000000);
    long long target_time = start_time + 5000000;
    while (1) {
      long long current_time = NDL_GetTicks();
      if (current_time >= target_time) {
        break;
      }
    }
  }
  return 0;
}
