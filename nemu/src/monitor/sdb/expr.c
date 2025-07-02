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
#include <assert.h> //我也不知道动了谁的蛋糕，几把头文件突然没有了
// #include <cassert>
#include <isa.h>
#include <memory/paddr.h>
#include <stdio.h> // Required for sprintf
/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>

enum {
  TK_NOTYPE = 256,
  TK_EQ,
  TK_NEQ,
  TK_AND,
  /* TODO: Add more token types */
  TK_NUM,
  TK_PLUS,
  TK_MINUS,
  TK_MUL,
  TK_DIV,
  TK_LP,
  TK_RP,
  DEREF,  // 是*但是是取值的意思
  TK_REG, // register names (e.g., $eax)
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

    /* TODO: Add more rules.
     * Pay attention to the precedence level of different rules.
     */
    {" +", TK_NOTYPE},                     // spaces
    {"\\+", TK_PLUS},                      // plus
    {"\\-", TK_MINUS},                     // minus
    {"\\*", TK_MUL},                       // multiply
    {"\\/", TK_DIV},                       // divide
    {"\\(", TK_LP},                        // left paren
    {"\\)", TK_RP},                        // right paren
    {"0x[0-9a-fA-F]+", TK_NUM},            // hexadecimal number
    {"[0-9]+", TK_NUM},                    // decimal number
    {"\\$[a-zA-Z_][a-zA-Z0-9_]*", TK_REG}, // register names (e.g., $eax)
    {"==", TK_EQ},                         // equal
    {"!=", TK_NEQ},                        // not equal
    {"&&", TK_AND},                        // logical AND
                                           //<= !=还没写
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[32] __attribute__((used)) = {};
static int nr_token __attribute__((used)) = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 &&
          pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s", i,
            rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */
        if (rules[i].token_type == TK_NOTYPE) {
          break;
          // do nothing
        } else {
          if (substr_len >= sizeof(tokens[nr_token].str)) {
            printf("Token string too long\n");
            assert(0);
          }
          if (nr_token >= 32) {
            printf("Too many tokens\n");
            assert(0);
          }
          tokens[nr_token].type = rules[i].token_type;
          strncpy(tokens[nr_token].str, substr_start, substr_len);
          tokens[nr_token].str[substr_len] = '\0'; // Null-terminate the string
          nr_token++;
          break;
        }

        /*      switch (rules[i].token_type) {

                default:
                  TODO();
                }

                break;
        */
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

int precedence(int type) {
  switch (type) {
  case TK_EQ:
  case TK_NEQ:
    return 1; // == !=
  case TK_AND:
    return 2;
  case TK_PLUS:
  case TK_MINUS:
    return 3; // + -
  case TK_MUL:
  case TK_DIV:
  case DEREF:
    return 4; // * /
  default:
    return 100; // 不可比较的token
  }
}

static int find_main_op(int p, int q) {
  int op = -1, level = 0;
  int min_prec = 100; // 初始值设为足够大
  for (int i = p; i <= q; i++) {
    /*if (tokens[i].type == DEREF) {
      op = i;
      break;
    }*/
    if (tokens[i].type == TK_LP)
      level++;
    else if (tokens[i].type == TK_RP)
      level--;
    else if (level == 0 &&
             (tokens[i].type == TK_PLUS || tokens[i].type == TK_MINUS ||
              tokens[i].type == TK_MUL || tokens[i].type == TK_DIV ||
              tokens[i].type == TK_EQ || tokens[i].type == TK_NEQ ||
              tokens[i].type == TK_AND || tokens[i].type == DEREF)) {
      int cur_prec = precedence(tokens[i].type);
      if (cur_prec <= min_prec) {
        min_prec = cur_prec;
        op = i;
      }
    }
  }
  return op;
}

static int eval(int p, int q) {
  if (p > q) {
    printf("Error: p > q in eval\n");
    assert(0);
  }
  if (p == q) {
    int val = 0;
    if (strncmp(tokens[p].str, "0x", 2) == 0)
      sscanf(tokens[p].str, "%x", &val);
    else
      sscanf(tokens[p].str, "%d", &val);
    return val;
  } else if (tokens[p].type == TK_LP && tokens[q].type == TK_RP) {
    /* The expression is surrounded by a matched pair of parentheses.
     * If that is the case, just throw away the parentheses.
     */
    return eval(p + 1, q - 1);
  } else if (tokens[p].type == DEREF) {
    /*p = p + 1;
          paddr_t addr;
          sscanf(tokens[p].str, "%x", &addr);
          word_t val = paddr_read(addr, 4);
          sprintf(tokens[p].str, "%d", val);
          */
    int addr = eval(p + 1, p + 1);
    int temp = paddr_read(addr, 4);
    sprintf(tokens[p + 1].str, "%d", temp);
    return eval(p + 1, q);
    /*word_t addr = eval(p + 1, q);
    return paddr_read(addr, 4);*/
  } else {
    int op = find_main_op(p, q);
    int val1 = eval(p, op - 1);
    int val2 = eval(op + 1, q);

    switch (tokens[op].type) {
    case TK_PLUS:
      return val1 + val2;
    case TK_MINUS:
      return val1 - val2;
    case TK_MUL:
      return val1 * val2;
    case TK_DIV:
      return val1 / val2;
    case TK_EQ:
      return val1 == val2;
    case TK_NEQ:
      return val1 != val2;
    case TK_AND:
      return val1 && val2;
    default:
      assert(0);
    }
  }
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
  /* TODO: Insert codes to evaluate the expression. */
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == TK_MUL &&
        (i == 0 || tokens[i - 1].type == TK_LP ||
         tokens[i - 1].type == TK_PLUS || tokens[i - 1].type == TK_MINUS ||
         tokens[i - 1].type == TK_MUL || tokens[i - 1].type == TK_DIV ||
         tokens[i - 1].type == TK_EQ || tokens[i - 1].type == TK_LP)) {
      tokens[i].type = DEREF;
    } // 资本你赢了
    else if (tokens[i].type == TK_REG) {
      bool reg_success = false;
      int temp = isa_reg_str2val(tokens[i].str, &reg_success);
      sprintf(tokens[i].str, "%d", temp);
      tokens[i].type =
          TK_NUM; // 将寄存器名转换为数字(寄存器是$0识别的时候出了点问题）
    }
  }
  return eval(0, nr_token - 1);
  TODO();
  return 0;
}
