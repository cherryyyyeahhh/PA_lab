#include <stdio.h>
#include <sys/time.h>
int main() {
  struct timeval tv;
  for (int i = 0; i < 10; i++) {
    // 调用 gettimeofday 系统调用获取当前时间
    gettimeofday(&tv, NULL);
    printf("Current time: %ld seconds\n", tv.tv_sec);
    struct timeval start, now;
    gettimeofday(&start, NULL);
    long long target_time = start.tv_sec * 1000000 + start.tv_usec + 5000000;
    while (1) {
      gettimeofday(&now, NULL);
      long long current_time = now.tv_sec * 1000000 + now.tv_usec;
      if (current_time >= target_time) {
        break;
      }
    }
  }
  return 0;
}
