AM_SRCS := platform/nemu/trm.c \
           platform/nemu/ioe/ioe.c \
           platform/nemu/ioe/timer.c \
           platform/nemu/ioe/input.c \
           platform/nemu/ioe/gpu.c \
           platform/nemu/ioe/audio.c \
           platform/nemu/ioe/disk.c \
           platform/nemu/mpe.c

CFLAGS    += -fdata-sections -ffunction-sections
CFLAGS    += -I$(AM_HOME)/am/src/platform/nemu/include
LDSCRIPTS += $(AM_HOME)/scripts/linker.ld
LDFLAGS   += --defsym=_pmem_start=0x80000000 --defsym=_entry_offset=0x0
LDFLAGS   += --gc-sections -e _start
NEMUFLAGS += -l $(shell dirname $(IMAGE).elf)/nemu-log.txt \
             -m $(shell dirname $(IMAGE).elf)/mtrace.txt  \
             -D $(shell dirname $(IMAGE).elf)/dtrace.txt \
             -e $(shell dirname $(IMAGE).elf)/etrace.txt \
             -s $(shell dirname $(IMAGE).elf)/strace.txt

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

insert-arg: image
	@python $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"

image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin


# 如果传入 FTRACE_ELF，就追加 -f 选项
ifeq ($(FTRACE_ELF),)
  ARGS := -b $(NEMUFLAGS)
else
  ARGS := -b -f $(FTRACE_ELF) $(NEMUFLAGS)
endif

#make ARCH=riscv32-nemu ALL=recursion FTRACE_ELF=~/ics2024/am-kernels/tests/cpu-tests/build/recursion-riscv32-nemu.elf run

# 正式运行命令
run: insert-arg
	$(MAKE) -C $(NEMU_HOME) ISA=$(ISA) run ARGS="$(ARGS)" IMG=$(IMAGE).bin


#run: insert-arg
# $(MAKE) -C $(NEMU_HOME) ISA=$(ISA) run ARGS="-b  $(NEMUFLAGS)" IMG=$(IMAGE).bin
#增加了-b用于自动启动fuck



gdb: insert-arg
	$(MAKE) -C $(NEMU_HOME) ISA=$(ISA) gdb ARGS="$(NEMUFLAGS)" IMG=$(IMAGE).bin

.PHONY: insert-arg
