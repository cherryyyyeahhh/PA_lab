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

// #include "watchpoint.h"
#include "sdb.h"
#include <assert.h>

#define NR_WP 32

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  /* TODO: Add more members if necessary */
  int value;     // Store the value to be watched
  char expr[64]; // Store the expression to be watched
} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
} // 初始化

/* TODO: Implement the functionality of watchpoint */

WP *new_wp(char *e) {
  if (free_ == NULL) {
    printf("No more watchpoints available.\n");
    assert(0);
  }
  WP *wp = free_;
  free_ = free_->next;
  wp->next = head;
  head = wp; // 1111
  strcpy(wp->expr, e);
  bool success = false;
  wp->value = expr(e, &success);
  return wp;
} // 创建新的监视点
void free_wp(WP *wp) {
  if (wp == NULL) {
    return;
  }
  if (head == wp) {
    head = wp->next;
  } else {
    WP *prev = head;
    while (prev != NULL && prev->next != wp) {
      prev = prev->next;
    }
    if (prev != NULL) {
      prev->next = wp->next;
    }
  }
  wp->next = free_;
  free_ = wp;
} // 释放监视点
WP *find_wp_by_no(int no) {
  for (WP *p = head; p != NULL; p = p->next) {
    if (p->NO == no) {
      return p;
    }
  }
  return NULL;
} // 通过编号查找监视点地址，进而释放
void display_watchpoints() {
  if (head == NULL) {
    printf("No watchpoints set.\n");
    return;
  }
  printf("Watchpoints:\n");
  for (WP *p = head; p != NULL; p = p->next) {
    printf("Watchpoint %d  Address %s  Value  %d\n", p->NO, p->expr, p->value);
  }
} // info w中 显示监视点信息
bool check_watchpoints() {
  int flag = 0;
  for (WP *p = head; p != NULL; p = p->next) {
    bool success = false;
    int current_value = expr(p->expr, &success);
    if (current_value != p->value) {
      printf("Watchpoint %d expr: %s changed from %d to %d\n", p->NO, p->expr,
             p->value, current_value);
      p->value = current_value; // Update the value
      flag = 1;                 // A watchpoint was triggered
    }
  }
  return flag; // No watchpoints were triggered
}
