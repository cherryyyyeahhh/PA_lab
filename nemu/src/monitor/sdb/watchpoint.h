#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "sdb.h"
#include <common.h> // 提供 word_t 等定义，NEMU 工程中一般需要
// 设置监视点池大小
#define NR_WP 32

// 监视点结构体
typedef struct watchpoint {
  int NO;                  // 编号
  struct watchpoint *next; // 用于组织链表

} WP;

// 导出变量
extern WP wp_pool[NR_WP];

// 链表头指针
extern WP *head;  // 使用中的监视点
extern WP *free_; // 空闲的监视点

// 函数接口
void init_wp_pool();
WP *new_wp(char *expr);
void free_wp(WP *wp);
WP *find_wp_by_no(int no);
void display_watchpoints();
bool check_watchpoints();

#endif // __WATCHPOINT_H__
