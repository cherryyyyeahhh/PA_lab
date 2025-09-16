#include <am.h>
#include <nemu.h>
#include <stdint.h>

static uint64_t boot_us = 0;

void __am_timer_init() {
  uint64_t hi = inl(RTC_ADDR);
  uint64_t lo = inl(RTC_ADDR + 4);
  boot_us = (hi << 32) | lo;
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  uint64_t hi_now = inl(RTC_ADDR);
  uint64_t lo_now = inl(RTC_ADDR + 4);
  uint64_t now_us = (hi_now << 32) | lo_now;
  uptime->us = (now_us - boot_us) / 1000000;
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  rtc->second = 0;
  rtc->minute = 0;
  rtc->hour = 0;
  rtc->day = 0;
  rtc->month = 0;
  rtc->year = 1900;
}
