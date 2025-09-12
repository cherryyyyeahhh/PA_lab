#include <am.h>
// #include <cstdarg>
#include <klib-macros.h>
#include <klib.h>
#include <stdarg.h>
#include <stdio.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  char buffer[1024]; // 假设输出不会超过1024字符
  char *traverse = (char *)fmt;
  int i = 0; // 用于追踪写入位置

  while (*traverse) {
    if (*traverse != '%') {
      buffer[i++] = *traverse++;
    } else {
      traverse++;             // 跳过'%'
      if (*traverse == 'd') { // 整数
        int num = va_arg(args, int);
        int start_index = i;
        // 简单地将数字转为字符串（未处理负数和0的情况）
        do {
          buffer[i++] = num % 10 + '0';
          num /= 10;
        } while (num > 0);
        // 反转数字字符
        for (int j = start_index, k = i - 1; j < k; j++, k--) {
          char temp = buffer[j];
          buffer[j] = buffer[k];
          buffer[k] = temp;
        }
        traverse++;
      } else if (*traverse == 's') { // 字符串
        char *s = va_arg(args, char *);
        while (*s) {
          buffer[i++] = *s++;
        }
        traverse++;
      } else {
        // 对于其他格式说明符，直接复制
        buffer[i++] = *traverse++;
      }
    }
  }
  va_end(args);
  buffer[i] = '\0'; // 添加字符串结束符
  // 输出到控制台
  for (int j = 0; j < i; j++) {
    putch(buffer[j]);
  }
  return i;
  panic("Not implemented");
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  panic("Not implemented");
}

int sprintf(char *out, const char *fmt, ...) {
  va_list args;
  int i = 0; // 用于追踪写入位置
  char *traverse = (char *)fmt;

  va_start(args, fmt);

  while (*traverse) {
    if (*traverse != '%') {
      out[i++] = *traverse++;
    } else {
      traverse++;             // 跳过'%'
      if (*traverse == 'd') { // 整数
        int num = va_arg(args, int);
        int start_index = i;
        // 简单地将数字转为字符串（未处理负数和0的情况）
        do {
          out[i++] = num % 10 + '0';
          num /= 10;
        } while (num > 0);
        // 反转数字字符
        for (int j = start_index, k = i - 1; j < k; j++, k--) {
          char temp = out[j];
          out[j] = out[k];
          out[k] = temp;
        }
        traverse++;
      } else if (*traverse == 's') { // 字符串
        char *s = va_arg(args, char *);
        while (*s) {
          out[i++] = *s++;
        }
        traverse++;
      } else {
        // 对于其他格式说明符，直接复制
        out[i++] = *traverse++;
      }
    }
  }

  out[i] = '\0'; // 添加字符串结束符

  va_end(args);
  return i;
  panic("Not implemented");
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  panic("Not implemented");
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  panic("Not implemented");
}

#endif
