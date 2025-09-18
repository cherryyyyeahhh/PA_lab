#include <am.h>
#include <nemu.h>
#include <stdint.h>

void __am_timer_init() {}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  /*
  uint64_t lo_now = inl(RTC_ADDR);
  uint64_t hi_now = inl(RTC_ADDR + 4);
  uint64_t now_us = (hi_now << 32) | lo_now;
  uptime->us = now_us;*/
  uptime->us = (uint64_t)(*(uint32_t *)RTC_ADDR) +
               ((uint64_t) * (((uint32_t *)RTC_ADDR) + 1) << 32);
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  rtc->second = 0;
  rtc->minute = 0;
  rtc->hour = 0;
  rtc->day = 0;
  rtc->month = 0;
  rtc->year = 1900;
}
