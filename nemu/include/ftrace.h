#ifndef __FTRACE_H__
#define __FTRACE_H__

#include <common.h>
#define MAX_FUNC 1024

typedef struct {
  char name[64];
  uint32_t addr;
  uint32_t size;
} FuncInfo;
extern FuncInfo func_table[MAX_FUNC];
extern int nr_func;

// 提取 ELF 函数的初始化函数
void init_elf_funcs(const char *elf_file);

// 在地址中查找函数名
const char *find_func_name(vaddr_t addr);

#endif
