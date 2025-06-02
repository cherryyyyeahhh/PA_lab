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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// this should be enough
static char buf[65536] = {};
static char code_buf[65536 + 128] = {}; // a little larger than `buf`
static char *code_format = "#include <stdio.h>\n"
                           "int main() { "
                           "  unsigned result = %s; "
                           "  printf(\"%%u\", result); "
                           "  return 0; "
                           "}";

#define MAX_EXPR_LEN 65536
#define MAX_DEPTH 5

static char buf[MAX_EXPR_LEN];
static int buf_p = 0;
static int depth = 0;
enum {
  TOKEN_NONE,
  TOKEN_NUM,
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_OP
} last_token = TOKEN_NONE;

int choose(int n) { return rand() % n; }

void gen(char c) {
  if (buf_p < MAX_EXPR_LEN - 1) {
    buf[buf_p++] = c;
    buf[buf_p] = '\0'; // 保持字符串结束符
  }
}

void gen_str(const char *s) {
  while (*s) {
    gen(*s++);
  }
}

void gen_num() {
  char num[32];
  int val = choose(1000) + 1; // 避免生成 0
  sprintf(num, "%d", val);
  gen_str(num);
}

void gen_rand_expr();

// 包一层用于深度控制
void gen_rand_expr_limited() {
  if (depth >= MAX_DEPTH) {
    gen_num();
    return;
  }

  depth++;
  gen_rand_expr();
  depth--;
}

void gen_rand_op() {
  const char ops[] = {'+', '-', '*', '/'};
  gen(ops[choose(4)]);
}

void gen_rand_expr() {
  switch (choose(3)) {
  case 0:
    gen_num();
    break;
  case 1:
    gen('(');
    gen_rand_expr_limited();
    gen(')');
    break;
  default:
    gen_rand_expr_limited();
    gen_rand_op();
    gen_rand_expr_limited();
    break;
  }
}
// 有点问题 不能百分百生成成功
int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i++) {
    gen_rand_expr();

    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
    if (ret != 0)
      continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    int result;
    ret = fscanf(fp, "%d", &result);
    pclose(fp);

    printf("%u %s\n", result, buf);
  }
  return 0;
}
