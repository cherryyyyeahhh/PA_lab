/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include <assert.h>
#include <common.h>
#include <elf.h>
#include <ftrace.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/*
void parse_elf_symbols(const char *elf_file) {
  FILE *fp = fopen(elf_file, "rb");
  if (!fp) {
    abort(0, "Failed to open ELF file: %s", elf_file);
    return;
  }

  Elf32_Ehdr ehdr;
  fread(&ehdr, sizeof(ehdr), 1, fp);

  // 读取节区头表
  Elf32_Shdr *sh_table = malloc(ehdr.e_shentsize * ehdr.e_shnum);
  fseek(fp, ehdr.e_shoff, SEEK_SET);
  fread(sh_table, ehdr.e_shentsize, ehdr.e_shnum, fp);

  // 读取节区名字符串表，用于调试（可选）
  Elf32_Shdr shstrtab = sh_table[ehdr.e_shstrndx];
  char *shstrtab_data = malloc(shstrtab.sh_size);
  fseek(fp, shstrtab.sh_offset, SEEK_SET);
  fread(shstrtab_data, shstrtab.sh_size, 1, fp);

  Elf32_Shdr symtab_hdr, strtab_hdr;
  int found_symtab = 0, found_strtab = 0;

  // 遍历查找 .symtab 和 .strtab
  for (int i = 0; i < ehdr.e_shnum; i++) {
    const char *name = shstrtab_data + sh_table[i].sh_name;
    if (strcmp(name, ".symtab") == 0) {
      symtab_hdr = sh_table[i];
      found_symtab = 1;
    } else if (strcmp(name, ".strtab") == 0) {
      strtab_hdr = sh_table[i];
      found_strtab = 1;
    }
  }

  if (!found_symtab || !found_strtab) {
    abort(0, "ELF file does not contain .symtab or .strtab sections");
    free(sh_table);
    free(shstrtab_data);
    fclose(fp);
    return;
  }

  // 读取符号表和字符串表数据
  Elf32_Sym *symtab = malloc(symtab_hdr.sh_size);
  fseek(fp, symtab_hdr.sh_offset, SEEK_SET);
  fread(symtab, symtab_hdr.sh_size, 1, fp);
  int sym_count = symtab_hdr.sh_size / sizeof(Elf32_Sym);

  char *strtab = malloc(strtab_hdr.sh_size);
  fseek(fp, strtab_hdr.sh_offset, SEEK_SET);
  fread(strtab, strtab_hdr.sh_size, 1, fp);

  // printf("Function symbols in %s:\n", elf_file);
  for (int i = 0; i < sym_count; i++) {
    if (ELF32_ST_TYPE(symtab[i].st_info) == STT_FUNC) {
      printf("  0x%08x  %s\n", symtab[i].st_value, strtab + symtab[i].st_name);
    }
  }

  free(symtab);
  free(strtab);
  free(sh_table);
  free(shstrtab_data);
  fclose(fp);
}

void init_elf_funcs(const char *elf_file) {
  FILE *fp = fopen(elf_file, "rb");
  assert(fp);

  Elf32_Ehdr ehdr;
  fread(&ehdr, 1, sizeof(ehdr), fp);
  assert(memcmp(ehdr.e_ident, ELFMAG, 4) == 0);

  Elf32_Shdr *sh_table = malloc(ehdr.e_shentsize * ehdr.e_shnum);
  fseek(fp, ehdr.e_shoff, SEEK_SET);
  fread(sh_table, ehdr.e_shentsize, ehdr.e_shnum, fp);

  Elf32_Shdr sh_str = sh_table[ehdr.e_shstrndx];
  char *sh_str_tab = malloc(sh_str.sh_size);
  fseek(fp, sh_str.sh_offset, SEEK_SET);
  fread(sh_str_tab, 1, sh_str.sh_size, fp);

  Elf32_Shdr *symtab_sh = NULL, *strtab_sh = NULL;
  for (int i = 0; i < ehdr.e_shnum; i++) {
    const char *name = sh_str_tab + sh_table[i].sh_name;
    if (strcmp(name, ".symtab") == 0)
      symtab_sh = &sh_table[i];
    if (strcmp(name, ".strtab") == 0)
      strtab_sh = &sh_table[i];
  }
  assert(symtab_sh && strtab_sh);

  Elf32_Sym *symtab = malloc(symtab_sh->sh_size);
  fseek(fp, symtab_sh->sh_offset, SEEK_SET);
  fread(symtab, 1, symtab_sh->sh_size, fp);
  int nr_sym = symtab_sh->sh_size / sizeof(Elf32_Sym);

  char *strtab = malloc(strtab_sh->sh_size);
  fseek(fp, strtab_sh->sh_offset, SEEK_SET);
  fread(strtab, 1, strtab_sh->sh_size, fp);

  for (int i = 0; i < nr_sym; i++) {
    Elf32_Sym *sym = &symtab[i];
    if (ELF32_ST_TYPE(sym->st_info) == STT_FUNC && sym->st_size > 0) {
      assert(nr_func < MAX_FUNC);
      strncpy(func_table[nr_func].name, strtab + sym->st_name,
              sizeof(func_table[nr_func].name) - 1);
      func_table[nr_func].addr = sym->st_value;
      func_table[nr_func].size = sym->st_size;
      nr_func++;
    }
  }

  printf("Loaded %d functions from ELF.\n", nr_func);

  free(sh_table);
  free(sh_str_tab);
  free(symtab);
  free(strtab);
  fclose(fp);
}
*/
#define MAX_FUNC 1024

FuncInfo func_table[MAX_FUNC];
int nr_func = 0;

void init_elf_funcs(const char *elf_file) {
  FILE *fp = fopen(elf_file, "rb");
  assert(fp);

  Elf32_Ehdr ehdr;
  if (fread(&ehdr, 1, sizeof(ehdr), fp) != sizeof(ehdr)) {
    fprintf(stderr, "Failed to read ELF header\n");
    fclose(fp);
    exit(EXIT_FAILURE);
  }
  assert(memcmp(ehdr.e_ident, ELFMAG, 4) == 0);

  Elf32_Shdr *sh_table = malloc(ehdr.e_shentsize * ehdr.e_shnum);
  if (!sh_table) {
    fprintf(stderr, "Failed to allocate section header table\n");
    fclose(fp);
    exit(EXIT_FAILURE);
  }
  fseek(fp, ehdr.e_shoff, SEEK_SET);
  if (fread(sh_table, ehdr.e_shentsize, ehdr.e_shnum, fp) != ehdr.e_shnum) {
    fprintf(stderr, "Failed to read section header table\n");
    free(sh_table);
    fclose(fp);
    exit(EXIT_FAILURE);
  }

  Elf32_Shdr sh_str = sh_table[ehdr.e_shstrndx];
  char *sh_str_tab = malloc(sh_str.sh_size);
  if (!sh_str_tab) {
    fprintf(stderr, "Failed to allocate section header string table\n");
    free(sh_table);
    fclose(fp);
    exit(EXIT_FAILURE);
  }
  fseek(fp, sh_str.sh_offset, SEEK_SET);
  if (fread(sh_str_tab, 1, sh_str.sh_size, fp) != sh_str.sh_size) {
    fprintf(stderr, "Failed to read section header string table\n");
    free(sh_str_tab);
    free(sh_table);
    fclose(fp);
    exit(EXIT_FAILURE);
  }

  Elf32_Shdr *symtab_sh = NULL, *strtab_sh = NULL;
  for (int i = 0; i < ehdr.e_shnum; i++) {
    const char *name = sh_str_tab + sh_table[i].sh_name;
    if (strcmp(name, ".symtab") == 0)
      symtab_sh = &sh_table[i];
    if (strcmp(name, ".strtab") == 0)
      strtab_sh = &sh_table[i];
  }
  assert(symtab_sh && strtab_sh);

  Elf32_Sym *symtab = malloc(symtab_sh->sh_size);
  if (!symtab) {
    fprintf(stderr, "Failed to allocate symbol table\n");
    free(sh_str_tab);
    free(sh_table);
    fclose(fp);
    exit(EXIT_FAILURE);
  }
  fseek(fp, symtab_sh->sh_offset, SEEK_SET);
  if (fread(symtab, 1, symtab_sh->sh_size, fp) != symtab_sh->sh_size) {
    fprintf(stderr, "Failed to read symbol table\n");
    free(symtab);
    free(sh_str_tab);
    free(sh_table);
    fclose(fp);
    exit(EXIT_FAILURE);
  }
  int nr_sym = symtab_sh->sh_size / sizeof(Elf32_Sym);

  char *strtab = malloc(strtab_sh->sh_size);
  if (!strtab) {
    fprintf(stderr, "Failed to allocate string table\n");
    free(symtab);
    free(sh_str_tab);
    free(sh_table);
    fclose(fp);
    exit(EXIT_FAILURE);
  }
  fseek(fp, strtab_sh->sh_offset, SEEK_SET);
  if (fread(strtab, 1, strtab_sh->sh_size, fp) != strtab_sh->sh_size) {
    fprintf(stderr, "Failed to read string table\n");
    free(strtab);
    free(symtab);
    free(sh_str_tab);
    free(sh_table);
    fclose(fp);
    exit(EXIT_FAILURE);
  }

  for (int i = 0; i < nr_sym; i++) {
    Elf32_Sym *sym = &symtab[i];
    if (ELF32_ST_TYPE(sym->st_info) == STT_FUNC && sym->st_size > 0) {
      assert(nr_func < MAX_FUNC);
      strncpy(func_table[nr_func].name, strtab + sym->st_name,
              sizeof(func_table[nr_func].name) - 1);
      func_table[nr_func].name[sizeof(func_table[nr_func].name) - 1] =
          '\0'; // 保证末尾有终止符
      func_table[nr_func].addr = sym->st_value;
      func_table[nr_func].size = sym->st_size;
      nr_func++;
    }
  }

  printf("Loaded %d functions from ELF.\n", nr_func);

  free(strtab);
  free(symtab);
  free(sh_str_tab);
  free(sh_table);
  fclose(fp);
}

extern uint64_t g_nr_guest_inst;

#ifndef CONFIG_TARGET_AM
FILE *log_fp = NULL;
void init_log(const char *log_file) {
  log_fp = stdout;
  if (log_file != NULL) {
    FILE *fp = fopen(log_file, "w");
    Assert(fp, "Can not open '%s'", log_file);
    log_fp = fp;
  }
  Log("Log is written to %s", log_file ? log_file : "stdout");
}
bool log_enable() {
  return MUXDEF(CONFIG_ITRACE,
                (g_nr_guest_inst >= CONFIG_TRACE_START) &&
                    (g_nr_guest_inst <= CONFIG_TRACE_END),
                false);
}

FILE *mtrace_fp = NULL;

void init_mtrace(const char *mtrace_file) {
  mtrace_fp = stdout;
  if (mtrace_file != NULL) {
    FILE *fp = fopen(mtrace_file, "w");
    Assert(fp, "Can not open '%s'", mtrace_file);
    mtrace_fp = fp;
  }
  Log("Mtrace is written to %s", mtrace_file ? mtrace_file : "stdout");
}
bool mtrace_enable() { return true; }

FILE *ftrace_fp = NULL;
void init_ftrace(const char *ftrace_elf_file, const char *log_file) {
  if (ftrace_elf_file != NULL) {
    Log("Ftrace is enabled with ELF file: %s", ftrace_elf_file);
    init_elf_funcs(ftrace_elf_file);
    ftrace_fp = stdout;
    if (log_file != NULL) {
      FILE *fp = fopen(log_file, "w");
      Assert(fp, "Can not open ftrace log '%s'", log_file);
      ftrace_fp = fp;
    }
    Log("Ftrace log is written to %s", log_file ? log_file : "stdout");
  } else {
    Log("Ftrace is disabled");
  }
}

FILE *dtrace_fp = NULL;
void init_dtrace(const char *dtrace_file) {
  dtrace_fp = stdout;
  if (dtrace_file != NULL) {
    FILE *fp = fopen(dtrace_file, "w");
    Assert(fp, "Can not open '%s'", dtrace_file);
    dtrace_fp = fp;
  }
  Log("Dtrace is written to %s", dtrace_file ? dtrace_file : "stdout");
}
bool dtrace_enable() { return true; }

FILE *etrace_fp = NULL;
void init_etrace(const char *etrace_file) {
  etrace_fp = stdout;
  if (etrace_file != NULL) {
    FILE *fp = fopen(etrace_file, "w");
    Assert(fp, "Can not open '%s'", etrace_file);
    etrace_fp = fp;
  }
  Log("Etrace is written to %s", etrace_file ? etrace_file : "stdout");
}
bool etrace_enable() { return true; }

FILE *strace_fp = NULL;
void init_strace(const char *strace_file) {
  strace_fp = stdout;
  if (strace_file != NULL) {
    FILE *fp = fopen(strace_file, "w");
    Assert(fp, "Can not open '%s'", strace_file);
    strace_fp = fp;
  }
  Log("Strace is written to %s", strace_file ? strace_file : "stdout");
}
bool strace_enable() { return true; }
#endif
