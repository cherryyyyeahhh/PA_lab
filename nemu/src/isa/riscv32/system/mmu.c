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

#include <isa.h>
#include <memory/paddr.h>
#include <memory/vaddr.h>

paddr_t isa_mmu_translate(vaddr_t vaddr, int len, int type) {
  paddr_t paddr = vaddr;
  word_t satp = csr_read(CSR_SATP);
  int mode = (satp >> 31) & 0x1;
  if (mode == 0) {
    return vaddr; // 不开启虚拟地址
  }
  uint32_t ppn = satp & 0x3fffff;
  uint32_t offset = vaddr & 0xfff;

  uint32_t VPN[2];
  VPN[0] = (vaddr >> 12) & 0x3ff;
  VPN[1] = (vaddr >> 22) & 0x3ff;
  for (int i = 1; i >= 0; i--) {
    uint32_t pte = paddr_read(ppn * PAGE_SIZE + VPN[i] * 4, 4);
    uint32_t v = pte & 0x1;
    if (vaddr < 0x80000000) {
      printf("vadder: 0x%x\n", vaddr);
    }

    if (!v) {
      Log("Invalid: PTE=0x%08x, i=%d, vaddr=0x%08x", pte, i, vaddr);
      Log("Invalid: i=%d", i);
      panic("Invalid PTE");
    }
    ppn = pte >> 10;
    uint32_t r = (pte & 0x2) >> 1;
    uint32_t w = (pte & 0x4) >> 2;
    uint32_t x = (pte & 0x8) >> 3;
    if (r || w || x) {
      paddr = ppn * PAGE_SIZE + offset;
      // if (paddr != vaddr) {
      //   panic("paddr != vaddr"); // nemu是恒等映射所以会相等
      // }
      break;
    }
  }
  return paddr;
}
