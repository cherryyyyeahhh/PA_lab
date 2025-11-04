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

  char buffer[2048]; // 输出缓冲区
  char *traverse = (char *)fmt;
  int i = 0; // 缓冲区下标

  while (*traverse) {
    if (*traverse != '%') {
      buffer[i++] = *traverse++;
    } else {
      traverse++; // 跳过 '%'
      // ---- 解析标志和宽度 ----
      char pad_char = ' '; // 默认空格补齐
      int width = 0;
      // 检查补零标志
      if (*traverse == '0') {
        pad_char = '0';
        traverse++;
      }
      // 解析宽度
      while (*traverse >= '0' && *traverse <= '9') {
        width = width * 10 + (*traverse - '0');
        traverse++;
      }
      // ---- 解析类型 ----
      if (*traverse == 'd') { // 整数
        int num = va_arg(args, int);
        char numbuf[32];
        int numlen = 0;
        int is_negative = 0;

        if (num == 0) {
          numbuf[numlen++] = '0';
        } else {
          if (num < 0) {
            is_negative = 1;
            num = -num;
          }
          while (num > 0) {
            numbuf[numlen++] = (num % 10) + '0';
            num /= 10;
          }
        }

        if (is_negative) {
          numbuf[numlen++] = '-';
        }

        // 反转数字（当前是倒序的）
        for (int j = 0, k = numlen - 1; j < k; j++, k--) {
          char tmp = numbuf[j];
          numbuf[j] = numbuf[k];
          numbuf[k] = tmp;
        }

        // 计算需要的补齐长度
        int padding = (width > numlen) ? (width - numlen) : 0;

        // 先补 pad_char
        for (int j = 0; j < padding; j++) {
          buffer[i++] = pad_char;
        }

        // 写入数字
        for (int j = 0; j < numlen; j++) {
          buffer[i++] = numbuf[j];
        }

        traverse++;
      } else if (*traverse == 's') { // 字符串
        char *s = va_arg(args, char *);
        while (*s) {
          buffer[i++] = *s++;
        }
        traverse++;
      } else if (*traverse == 'p') {
        void *ptr = va_arg(args, void *);
        if (ptr == NULL) {
          const char *nil = "(nil)";
          for (const char *s = nil; *s; s++)
            buffer[i++] = *s;
          traverse++;
          continue;
        }
        uintptr_t addr = (uintptr_t)ptr;
        char hexbuf[32];
        int hexlen = 0;
        while (addr > 0) {
          int digit = addr % 16;
          hexbuf[hexlen++] = (digit < 10) ? ('0' + digit) : ('a' + digit - 10);
          addr /= 16;
        }
        if (hexlen == 0)
          hexbuf[hexlen++] = '0';
        // 输出 0x 前缀
        buffer[i++] = '0';
        buffer[i++] = 'x';
        // 反转并写入
        for (int j = hexlen - 1; j >= 0; j--) {
          buffer[i++] = hexbuf[j];
        }
        traverse++;
      } else if (*traverse == 'x') {
        unsigned int num = va_arg(args, unsigned int);
        char numbuf[32];
        int numlen = 0;
        if (num == 0) {
          numbuf[numlen++] = '0';
        } else {
          while (num > 0) {
            int digit = num % 16;
            numbuf[numlen++] =
                (digit < 10) ? ('0' + digit) : ('a' + digit - 10);
            num /= 16;
          }
        }
        // 反转数字（当前是倒序的）
        for (int j = 0, k = numlen - 1; j < k; j++, k--) {
          char tmp = numbuf[j];
          numbuf[j] = numbuf[k];
          numbuf[k] = tmp;
        }
        buffer[i++] = '0';
        buffer[i++] = 'x';
        // 计算补齐宽度
        int padding = (width > numlen + 2) ? (width - numlen - 2) : 0;
        for (int j = 0; j < padding; j++) {
          buffer[i++] = pad_char;
        }
        // 写入数字
        for (int j = 0; j < numlen; j++) {
          buffer[i++] = numbuf[j];
        }
        traverse++;
      } else {
        // 其他符号，原样输出
        buffer[i++] = *traverse++;
      }
    }
  }

  va_end(args);
  buffer[i] = '\0'; // 结尾符号

  // 输出到控制台
  for (int j = 0; j < i; j++) {
    putch(buffer[j]);
  }
  return i; // 返回写入的字符数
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
