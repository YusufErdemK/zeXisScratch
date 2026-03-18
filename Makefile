PROJECT := zexisos
BUILD_DIR := build
ISO_DIR := $(BUILD_DIR)/iso
KERNEL_ELF := $(BUILD_DIR)/kernel.elf
ISO := $(BUILD_DIR)/$(PROJECT).iso
NASM := nasm
CC := gcc
LD := ld
CFLAGS := -m32 -ffreestanding -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables \
          -O2 -Wall -Wextra -Wno-unused-parameter -nostdlib -nostartfiles -nodefaultlibs \
          -Ikernel/include -Igraphics/include -Idrivers/include -Iui/include -I.
LDFLAGS := -m elf_i386 -T linker.ld

ASM_SRCS := boot/boot.asm kernel/isr_stubs.s

C_SRCS := \
	kernel/kernel.c \
	kernel/mb2.c \
	kernel/serial.c \
	kernel/vga.c \
	kernel/idt.c \
	graphics/fb.c \
	graphics/text.c \
	graphics/font8x8.c \
	graphics/primitives.c \
	graphics/gradient.c \
	drivers/mouse_ps2.c \
	drivers/keyboard.c \
	ui/menu_bar.c \
	ui/dock.c \
	ui/window.c \
	ui/terminal.c

ASM_OBJS := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(filter %.asm,$(ASM_SRCS))) \
            $(patsubst %.s,$(BUILD_DIR)/%.o,$(filter %.s,$(ASM_SRCS)))
C_OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS))

.PHONY: all clean iso run dirs check kernel

all: $(ISO)

check:
	@command -v $(NASM) >/dev/null || (echo "nasm not found" && exit 1)
	@command -v $(CC) >/dev/null || (echo "gcc not found" && exit 1)
	@command -v $(LD) >/dev/null || (echo "ld not found" && exit 1)
	@command -v grub-mkrescue >/dev/null || (echo "grub-mkrescue not found" && exit 1)
	@command -v xorriso >/dev/null || (echo "xorriso not found (grub-mkrescue needs it)" && exit 1)
	@echo "Toolchain OK."

dirs:
	@mkdir -p $(BUILD_DIR)/boot $(BUILD_DIR)/kernel $(BUILD_DIR)/graphics $(BUILD_DIR)/drivers $(BUILD_DIR)/ui
	@mkdir -p $(ISO_DIR)/boot/grub

$(BUILD_DIR)/%.o: %.asm | dirs
	$(NASM) -f elf32 $< -o $@

$(BUILD_DIR)/%.o: %.s | dirs
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.c | dirs
	$(CC) $(CFLAGS) -c $< -o $@

kernel: $(KERNEL_ELF)

$(KERNEL_ELF): $(ASM_OBJS) $(C_OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(ASM_OBJS) $(C_OBJS)

iso: $(ISO)

$(ISO): check $(KERNEL_ELF) boot/grub.cfg
	@cp $(KERNEL_ELF) $(ISO_DIR)/boot/kernel.elf
	@cp boot/grub.cfg $(ISO_DIR)/boot/grub/grub.cfg
	@grub-mkrescue -o $@ $(ISO_DIR) >/dev/null
	@echo "Built ISO: $(ISO)"

run: $(ISO)
	@mkdir -p .cursor
	qemu-system-i386 -cdrom $(ISO) -serial file:$(CURDIR)/.cursor/debug.log

clean:
	rm -rf $(BUILD_DIR)