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

#include <device/mmio.h>
#include <isa.h>
#include <memory/host.h>
#include <memory/paddr.h>

#if defined(CONFIG_PMEM_MALLOC)
static uint8_t *pmem = NULL;
#else // CONFIG_PMEM_GARRAY
static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
#endif

uint8_t *guest_to_host(paddr_t paddr) {
  return pmem + paddr - CONFIG_MBASE;
} // 把guest(nemu) 的物理地址映射成 host 内存指针
paddr_t host_to_guest(uint8_t *haddr) {
  return haddr - pmem + CONFIG_MBASE;
} // 把 host 内存指针映射成 guest(nemu) 的物理地址

static word_t pmem_read(paddr_t addr, int len) {
  word_t ret = host_read(guest_to_host(addr), len);
  return ret;
}

static void pmem_write(paddr_t addr, int len, word_t data) {
  host_write(guest_to_host(addr), len, data);
}

static void out_of_bound(paddr_t addr) {
  panic("address = " FMT_PADDR " is out of bound of pmem [" FMT_PADDR
        ", " FMT_PADDR "] at pc = " FMT_WORD,
        addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
}

void init_mem() {
#if defined(CONFIG_PMEM_MALLOC)
  pmem = malloc(CONFIG_MSIZE);
  assert(pmem);
#endif
  IFDEF(CONFIG_MEM_RANDOM, memset(pmem, rand(), CONFIG_MSIZE));
  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT,
      PMEM_RIGHT);
}
/*
word_t paddr_read(paddr_t addr, int len) {
  if (likely(in_pmem(addr)))
    return pmem_read(addr, len);
  IFDEF(CONFIG_DEVICE, return mmio_read(addr, len));
  out_of_bound(addr);
  return 0;
}
原来的代码
void paddr_write(paddr_t addr, int len, word_t data) {
  if (likely(in_pmem(addr))) {
    pmem_write(addr, len, data);
    return;
  }
  IFDEF(CONFIG_DEVICE, mmio_write(addr, len, data); return);
  out_of_bound(addr);
}
*/
word_t paddr_read(paddr_t addr, int len) {
#ifdef CONFIG_MTRACE
  word_t mtrace_data;
#endif

  if (likely(in_pmem(addr))) {
#ifdef CONFIG_MTRACE
    mtrace_data = pmem_read(addr, len);
    mtrace_write("[pc=0x%08x] [Read] addr=0x%08x len=%d data=0x%08x\n", cpu.pc,
                 addr, len, mtrace_data);
    return mtrace_data;
#else
    return pmem_read(addr, len);
#endif
  }

#ifdef CONFIG_DEVICE
  word_t data = mmio_read(addr, len);
#ifdef CONFIG_MTRACE
  mtrace_write("[pc=0x%08x] [Read] addr=0x%08x len=%d data=0x%08x\n", cpu.pc,
               addr, len, data);
#endif
  return data;
#endif

  out_of_bound(addr);
  return 0;
}

void paddr_write(paddr_t addr, int len, word_t data) {
  if (likely(in_pmem(addr))) {
#ifdef CONFIG_MTRACE
    mtrace_write("[pc=0x%08x] [Write] addr=0x%08x len=%d data=0x%08x\n", cpu.pc,
                 addr, len, data);
#endif
    pmem_write(addr, len, data);
    return;
  }

#ifdef CONFIG_DEVICE
#ifdef CONFIG_MTRACE
  mtrace_write("[pc=0x%08x] [Write] addr=0x%08x len=%d data=0x%08x\n", cpu.pc,
               addr, len, data);
#endif
  mmio_write(addr, len, data);
  return;
#endif

  out_of_bound(addr);
}
