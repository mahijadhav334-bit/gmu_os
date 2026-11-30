CC = gcc
LD = ld

BUILD = build
KERNEL = $(BUILD)/gmuos64.elf

CFLAGS = -std=gnu11 -O2 -Wall -Wextra \
         -ffreestanding -fno-stack-protector \
         -fno-pic -fno-pie -m64 \
         -mcmodel=kernel -mno-red-zone \
         -mno-mmx -mno-sse -mno-sse2

LDFLAGS = -m elf_x86_64 -nostdlib -static \
          -z max-page-size=0x1000 \
          -T kernel/linker.ld

OBJECTS = $(BUILD)/string.o \
          $(BUILD)/main.o \
          $(BUILD)/idt.o \
          $(BUILD)/interrupt.o \
          $(BUILD)/timer.o \
          $(BUILD)/isr_stubs.o \
          $(BUILD)/speaker.o \
          $(BUILD)/app_manager.o \
          $(BUILD)/fs.o \
          $(BUILD)/file_manager.o \
          $(BUILD)/editor.o \
          $(BUILD)/shooter.o \
          $(BUILD)/piano.o \
          $(BUILD)/cpumon.o \
          $(BUILD)/cursor_options.o \
          $(BUILD)/framebuffer.o \
          $(BUILD)/draw.o \
          $(BUILD)/desktop.o \
          $(BUILD)/font.o \
          $(BUILD)/keyboard.o \
          $(BUILD)/ps2.o \
          $(BUILD)/mouse.o \
          $(BUILD)/shell.o

.PHONY: all clean

all: $(KERNEL)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/string.o: kernel/core/string.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/main.o: kernel/core/main.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/framebuffer.o: kernel/drivers/video/framebuffer.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/draw.o: kernel/graphics/draw.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/desktop.o: kernel/graphics/desktop.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/font.o: kernel/graphics/font.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/keyboard.o: kernel/drivers/input/keyboard.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/ps2.o: kernel/drivers/input/ps2.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/mouse.o: kernel/drivers/input/mouse.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/speaker.o: kernel/drivers/audio/speaker.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/app_manager.o: applications/app_manager.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/fs.o: kernel/fs/fs.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/shell.o: shell/shell.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/file_manager.o: applications/file_manager/file_manager.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/editor.o: applications/editor/editor.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/idt.o: kernel/arch/x86_64/interrupts/idt.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/isr_stubs.o: kernel/arch/x86_64/interrupts/isr_stubs.S | $(BUILD)
	$(CC) -m64 -ffreestanding -fno-pic -fno-pie -c $< -o $@

$(BUILD)/interrupt.o: kernel/arch/x86_64/interrupts/interrupt.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/timer.o: kernel/arch/x86_64/interrupts/timer.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/shooter.o: applications/games/shooter/shooter.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/piano.o: applications/music/piano.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/cpumon.o: applications/cpumon/cpumon.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(BUILD)/cursor_options.o: applications/cursor/cursor_options.c | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

$(KERNEL): $(OBJECTS) kernel/linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)

clean:
	rm -rf $(BUILD)
