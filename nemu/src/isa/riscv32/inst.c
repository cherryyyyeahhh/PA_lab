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

#include "isa.h"
#include "local-include/reg.h"
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/ifetch.h>
#include <ftrace.h>
#include <stdlib.h>

#define R(i) gpr(i)
#define Mr vaddr_read
#define Mw vaddr_write
#define Cr csr_read
#define Cw csr_write

enum {
  TYPE_I,
  TYPE_U,
  TYPE_S,
  TYPE_N, // none
  TYPE_J,
  TYPE_R,
  TYPE_B,
};

#define src1R()                                                                \
  do {                                                                         \
    *src1 = R(rs1);                                                            \
  } while (0)
#define src2R()                                                                \
  do {                                                                         \
    *src2 = R(rs2);                                                            \
  } while (0)
#define immI()                                                                 \
  do {                                                                         \
    *imm = SEXT(BITS(i, 31, 20), 12);                                          \
  } while (0)
#define immU()                                                                 \
  do {                                                                         \
    *imm = SEXT(BITS(i, 31, 12), 20) << 12;                                    \
  } while (0)
#define immS()                                                                 \
  do {                                                                         \
    *imm = SEXT(BITS(i, 31, 25) << 5 | BITS(i, 11, 7), 12);                    \
  } while (0)
#define immJ()                                                                     \
  do {                                                                             \
    *imm = ((BITS(i, 31, 31) << 20)) | ((BITS(i, 19, 12) << 12)) |                 \
           (BITS(i, 20, 20) << 11) | (BITS(i, 30, 21) << 1);                       \
    *imm = SEXT(*imm, 21); /* 对21位立即数整体符号扩展 maybe Question*/ \
  } while (0)
/*
#define imjB()                                                                 \
  do {                                                                         \
    *imm = (SEXT(BITS(i, 31, 31), 1) << 12) | (SEXT(BITS(i, 7, 7), 1) << 11) | \
           (BITS(i, 30, 25) << 5) | (BITS(i, 11, 8) << 1);                     \
  } while (0)
*/
#define immB()                                                                 \
  do {                                                                         \
    *imm = SEXT((BITS(i, 31, 31) << 12) | (BITS(i, 30, 25) << 5) |             \
                    (BITS(i, 11, 8) << 1) | (BITS(i, 7, 7) << 11),             \
                13);                                                           \
  } while (0)

static bool rs1_is_x0 = false;

static void decode_operand(Decode *s, int *rd, word_t *src1, word_t *src2,
                           word_t *imm, int type) {
  uint32_t i = s->isa.inst;
  int rs1 = BITS(i, 19, 15);
  int rs2 = BITS(i, 24, 20);
  rs1_is_x0 = (rs1 == 0);
  *rd = BITS(i, 11, 7);
  switch (type) {
  case TYPE_I:
    src1R();
    immI();
    break;
  case TYPE_U:
    immU();
    break;
  case TYPE_S:
    src1R();
    src2R();
    immS();
    break;
  case TYPE_J:
    immJ();
    break;
  case TYPE_R:
    src1R();
    src2R();
    break;
  case TYPE_B:
    src1R();
    src2R();
    immB();
    break;
  case TYPE_N:
    break;
  default:
    panic("unsupported type = %d", type);
  }
} // 进一步译码 译码结果将记录到函数参数rd, src1,
  // src2和imm中,它们分别代表目的操作数的寄存器号码, 两个源操作数和立即数.

int call_depth = 0;
const char *find_func_name(vaddr_t addr) {
  for (int i = 0; i < nr_func; i++) {
    if (addr >= func_table[i].addr &&
        addr < func_table[i].addr + func_table[i].size) {
      return func_table[i].name;
    }
  }
  return NULL;
}
void handle_call(vaddr_t pc, vaddr_t target) {
  const char *name = find_func_name(target);
  if (!name)
    name = "???";
  for (int i = 0; i < call_depth; i++)
    ftrace_write("  ");
  ftrace_write("0x%08x: call [%s@0x%08x]\n", pc, name, target);
  call_depth++;
}
void handle_ret(vaddr_t pc) {
  assert(call_depth > 0);
  const char *name = find_func_name(pc);
  if (!name)
    name = "???";
  for (int i = 0; i < call_depth; i++)
    ftrace_write("  ");
  ftrace_write("0x%08x: ret [%s]\n", pc, name);
  call_depth--;
}
void ftrace_on_exec(int func, Decode *s) {
  if (func == 0)
    return;
  if (func == 1) {
    handle_call(s->pc, s->dnpc);
  } else if (func == 2) {
    if (s->dnpc == cpu.gpr[1]) {
      handle_ret(s->pc);
    } else {
      handle_call(s->pc, s->dnpc);
    }
  }
}

static int decode_exec(Decode *s) {
  // fuck ftrace
  // int func = 0;
  //
  s->dnpc = s->snpc;

#define INSTPAT_INST(s) ((s)->isa.inst)
#define INSTPAT_MATCH(s, name, type, ... /* execute body */)                   \
  {                                                                            \
    int rd = 0;                                                                \
    word_t src1 = 0, src2 = 0, imm = 0;                                        \
    decode_operand(s, &rd, &src1, &src2, &imm, concat(TYPE_, type));           \
    __VA_ARGS__;                                                               \
  }
  INSTPAT_START();

  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak, N,
          NEMUTRAP(s->pc, R(10))); // R(10) is $a0
  INSTPAT("0000000 00000 00000 000 00000 11100 11", ecall, N,
          NEMUINTR(s->pc, R(17))); // R(17) is $a7
  INSTPAT("0011000 00010 00000 000 00000 11100 11", mret, I, {
    s->dnpc = cpu.csr[CSR_MEPC] + 4;
    cpu.pc = cpu.csr[CSR_MEPC];
  });
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu, I,
          R(rd) = Mr(src1 + imm, 1));
  INSTPAT("??????? ????? ????? ??? ????? 00101 11", auipc, U,
          R(rd) = s->pc + imm);

  INSTPAT("??????? ????? ????? ??? ????? 11011 11", jal, J, R(rd) = s->snpc,
          s->dnpc = s->pc + imm;); //, func = 1 用于ftrace但是先不管
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", jalr, I,
          s->dnpc = (src1 + imm) & ~1,
          R(rd) = s->snpc); //,func = 2 用于ftrace但是先不管
  INSTPAT("??????? ????? ????? 110 ????? 11000 11", bltu, B,
          if (src1 < src2) s->dnpc = s->snpc + imm - 4);
  INSTPAT("??????? ????? ????? 111 ????? 11000 11", bgeu, B,
          if (src1 >= src2) s->dnpc = s->snpc + imm - 4);

  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb, S,
          Mw(src1 + imm, 1, src2));
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh, S,
          Mw(src1 + imm, 2, src2));
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", sw, S,
          Mw(src1 + imm, 4, src2));

  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi, I,
          R(rd) = src1 + imm); // li
  INSTPAT("??????? ????? ????? 010 ????? 00100 11", slti, I,
          R(rd) = ((int32_t)src1 < (int32_t)imm));
  INSTPAT("??????? ????? ????? 011 ????? 00100 11", sltiu, I,
          R(rd) = (src1 < imm)); // seqz
  INSTPAT("??????? ????? ????? ??? ????? 01101 11", lui, U,
          R(rd) = imm); // li
  INSTPAT("??????? ????? ????? 000 ????? 00000 11", lb, I,
          R(rd) = (int32_t)(int8_t)Mr(src1 + imm, 1););
  INSTPAT("??????? ????? ????? 001 ????? 00000 11", lh, I,
          R(rd) = (int32_t)(int16_t)Mr(src1 + imm, 2););
  INSTPAT("??????? ????? ????? 010 ????? 00000 11", lw, I,
          R(rd) = Mr(src1 + imm, 4));
  INSTPAT("??????? ????? ????? 101 ????? 00000 11", lhu, I,
          R(rd) = Mr(src1 + imm, 2)); // 1111

  INSTPAT("0000000 ????? ????? 000 ????? 01100 11", add, R,
          R(rd) = src1 + src2);
  INSTPAT("0100000 ????? ????? 000 ????? 01100 11", sub, R,
          R(rd) = src1 - src2);
  INSTPAT("0000000 ????? ????? 001 ????? 01100 11", sll, R,
          R(rd) = src1 << (src2 & 0x1f));
  INSTPAT("0000000 ????? ????? 010 ????? 01100 11", slt, R,
          R(rd) = ((int32_t)src1 < (int32_t)src2));

  INSTPAT("??????? ????? ????? 001 ????? 11000 11", bne, B,
          if (src1 != src2) s->dnpc = s->snpc + imm - 4); // bnez
  INSTPAT("??????? ????? ????? 000 ????? 11000 11", beq, B,
          if (src1 == src2) s->dnpc = s->snpc + imm - 4); // beqz
  INSTPAT("??????? ????? ????? 100 ????? 11000 11", blt, B,
          if ((int32_t)src1 < (int32_t)src2) s->dnpc = s->snpc + imm - 4);
  INSTPAT("??????? ????? ????? 101 ????? 11000 11", bge, B,
          if ((int32_t)src1 >= (int32_t)src2) s->dnpc = s->snpc + imm - 4);

  INSTPAT("0000000 ????? ????? 011 ????? 01100 11", sltu, R,
          R(rd) = (src1 < src2));
  INSTPAT("??????? ????? ????? 011 ????? 00100 11", sltiu, I,
          R(rd) = (src1 < imm)); // seqz1111
  INSTPAT("??????? ????? ????? 100 ????? 00100 11", xori, I,
          R(rd) = src1 ^ imm); // xori
  INSTPAT("??????? ????? ????? 110 ????? 00100 11", ori, I, R(rd) = src1 | imm);
  INSTPAT("??????? ????? ????? 111 ????? 00100 11", andi, I,
          R(rd) = src1 & imm);

  INSTPAT("0000000 ????? ????? 100 ????? 01100 11", xor, R,
          R(rd) = src1 ^ src2);
  INSTPAT("0000000 ????? ????? 101 ????? 01100 11", srl, R,
          R(rd) = src1 >> (src2 & 0x1f)); // srl 111111111
  INSTPAT("0100000 ????? ????? 101 ????? 01100 11", sra, R,
          R(rd) = (int32_t)src1 >> (src2 & 0x1f)); // 1111111
  INSTPAT("0000000 ????? ????? 110 ????? 01100 11", or, R, R(rd) = src1 | src2);
  INSTPAT("0000000 ????? ????? 111 ????? 01100 11", and, R,
          R(rd) = src1 & src2);

  INSTPAT("0100000 ????? ????? 101 ????? 00100 11", srai, I,
          R(rd) = (int32_t)src1 >> (imm & 0x1f));

  INSTPAT("0000000 ????? ????? 101 ????? 00100 11", srli, I,
          R(rd) = src1 >>
                  imm); // srli 好像有问题 中文文档有点迷惑的问题，其他无所谓
  INSTPAT("0000000 ????? ????? 001 ????? 00100 11", slli, I,
          R(rd) = src1 << (imm & 0x1f)); // 1111

  INSTPAT("0000001 ????? ????? 000 ????? 01100 11", mul, R,
          R(rd) = (int32_t)src1 * (int32_t)src2);
  INSTPAT("0000001 ????? ????? 001 ????? 01100 11", mulh, R,
          R(rd) = (int64_t)(int32_t)src1 * (int64_t)(int32_t)src2 >> 32);

  INSTPAT("0000001 ????? ????? 011 ????? 01100 11", mulhu, R,
          R(rd) =
              (uint64_t)(uint32_t)src1 * (uint64_t)(uint32_t)src2 >> 32); // 111

  // div (signed)
  INSTPAT("0000001 ????? ????? 100 ????? 01100 11", div, R, {
    int32_t a = (int32_t)src1;
    int32_t b = (int32_t)src2;
    if (b == 0) {
      R(rd) = -1; // 除数=0，结果=-1
    } else if (a == INT32_MIN && b == -1) {
      R(rd) = INT32_MIN; // 溢出情况
    } else {
      R(rd) = a / b;
    }
  });

  // divu (unsigned)
  INSTPAT("0000001 ????? ????? 101 ????? 01100 11", divu, R, {
    uint32_t a = (uint32_t)src1;
    uint32_t b = (uint32_t)src2;
    if (b == 0) {
      R(rd) = 0xFFFFFFFFu; // 除数=0，结果=全1
    } else {
      R(rd) = a / b;
    }
  });

  // rem (signed remainder)
  INSTPAT("0000001 ????? ????? 110 ????? 01100 11", rem, R, {
    int32_t a = (int32_t)src1;
    int32_t b = (int32_t)src2;
    if (b == 0) {
      R(rd) = a; // 除数=0，结果=被除数
    } else if (a == INT32_MIN && b == -1) {
      R(rd) = 0; // 特殊情况
    } else {
      R(rd) = a % b;
    }
  });

  // remu (unsigned remainder)
  INSTPAT("0000001 ????? ????? 111 ????? 01100 11", remu, R, {
    uint32_t a = (uint32_t)src1;
    uint32_t b = (uint32_t)src2;
    if (b == 0) {
      R(rd) = a; // 除数=0，结果=被除数
    } else {
      R(rd) = a % b;
    }
  });

  INSTPAT("??????? ????? ????? 010 ????? 11100 11", csrrs, I, {
    word_t t = Cr(imm & 0xfff);
    R(rd) = t;
    if (!rs1_is_x0)
      Cw(imm & 0xfff, t | src1);
  });
  INSTPAT("?????? ????? ????? 001 ????? 11100 11", csrrw, I, {
    word_t t = Cr(imm & 0xfff);
    R(rd) = t;
    if (!rs1_is_x0)
      Cw(imm & 0xfff, src1);
  });
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv, N, INV(s->pc));
  INSTPAT_END();
  R(0) = 0; // reset $zero to 0
#ifdef CONFIG_FTRACE
  ftrace_on_exec(func, s);
#endif
  return 0;
} // 进行的是译码相关的操作

int isa_exec_once(Decode *s) {
  s->isa.inst = inst_fetch(
      &s->snpc,
      4); // inst_fetch()(在nemu/include/cpu/ifetch.h中定义)专门负责取指令
  return decode_exec(s); // 进行的是译码相关的操作
}
