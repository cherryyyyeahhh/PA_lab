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

#include "monitor/sdb/sdb.h"
#include <common.h>
#include <stdbool.h>
void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();

int main(int argc, char *argv[]) {
  /* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif

  /*  FILE *fp = fopen("expressions.txt", "r");
    if (fp == NULL) {
      perror("Failed to open expressions.txt");
      return 1;
    }
    char line[65536];
    int total = 0, correct = 0;
    while (fgets(line, sizeof(line), fp)) {
      char *newline = strchr(line, '\n');
      if (newline)
        *newline = '\0'; // 去除换行
      if (strlen(line) == 0)
        continue;
      unsigned expected;
      char expr_buf[65536];
      int n = sscanf(line, "%u %[^\n]", &expected, expr_buf);
      if (n != 2) {
        printf("Invalid line: %s\n", line);
        continue;
      }

      bool success = true;
      unsigned result = expr(expr_buf, &success);
      if (!success) {
        printf("Eval failed for: %s\n", expr_buf);
        continue;
      }

      printf("Expr: %-40s | Expected: %-10u | Got: %-10u | %s\n", expr_buf,
             expected, result, (expected == result ? "✔️ OK" : "❌ MISMATCH"));

      total++;
      if (expected == result)
        correct++;
    }

    fclose(fp);

    printf("\nSummary: %d / %d correct\n", correct, total);

    return (correct == total) ? 0 : 1;
  */
  /* Start engine. */
  engine_start();

  return is_exit_status_bad(); // finish pa1
}
