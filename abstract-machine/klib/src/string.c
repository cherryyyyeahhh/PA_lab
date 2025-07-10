#include <klib-macros.h>
#include <klib.h>
#include <stdint.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  size_t len = 0;
  while (*s != '\0') {
    s++;
    len++;
  }
  return len;
  panic("Not implemented");
}

char *strcpy(char *dst, const char *src) {
  char *original_dst = dst; // 保存原始的dst指针
  while (*src != '\0') {
    *dst++ = *src++;
  }
  *dst = '\0';
  return original_dst; // 返回原始的dst指针
  panic("Not implemented");
}

char *strncpy(char *dst, const char *src, size_t n) {
  size_t i;
  for (i = 0; i < n && src[i] != '\0'; i++) {
    dst[i] = src[i];
  }
  for (; i < n; i++) {
    dst[i] = '\0';
  }
  return dst;
  panic("Not implemented");
}

char *strcat(char *dst, const char *src) {
  size_t len = strlen(dst);
  size_t i;
  for (i = 0; src[i] != '\0'; i++) {
    dst[len + i] = src[i];
  }
  dst[len + i] = '\0';
  return dst;
  panic("Not implemented");
}

int strcmp(const char *s1, const char *s2) {
  while (*s1 && *s2 && (*s1 == *s2)) {
    s1++;
    s2++;
  }
  if (*s1 != *s2) {
    return (unsigned char)*s1 - (unsigned char)*s2;
  }
  panic("Not implemented");
}

int strncmp(const char *s1, const char *s2, size_t n) {
  if (n == 0)
    return 0;
  while (n > 0 && *s1 != '\0' && *s2 != '\0' && (*s1 == *s2)) {
    s1++;
    s2++;
    n--;
  }
  if (n == 0)
    return 0;
  return (unsigned char)*s1 - (unsigned char)*s2;
  panic("Not implemented");
}

void *memset(void *s, int c, size_t n) {
  size_t i;
  char *ptr = s;
  for (i = 0; i < n; i++) {
    ptr[i] = (char)c;
  }
  return s;
  panic("Not implemented");
}

void *memmove(void *dst, const void *src, size_t n) {
  unsigned char *d = dst;
  const unsigned char *s = src;

  if (d < s) {
    for (size_t i = 0; i < n; i++) {
      d[i] = s[i];
    }
  } else if (d > s) {
    for (size_t i = n; i > 0; i--) {
      d[i - 1] = s[i - 1];
    }
  }
  return dst;
  panic("Not implemented");
}

void *memcpy(void *out, const void *in, size_t n) {
  size_t i;
  const char *src = in;
  char *dst = out;
  for (i = 0; i < n; i++) {
    dst[i] = src[i];
  }
  return out;
  panic("Not implemented");
}

int memcmp(const void *s1, const void *s2, size_t n) {
  const unsigned char *p1 = s1;
  const unsigned char *p2 = s2;
  while (n-- > 0) {
    if (*p1 != *p2) {
      return *p1 - *p2;
    }
    p1++;
    p2++;
  }
  return 0;
  panic("Not implemented");
}

#endif
