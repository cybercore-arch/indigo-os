COMMON_FLAGS = -std=gnu11 -O2 -Wall -Wextra -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
               -m64 -march=x86-64 -mno-80387 -mno-mmx -mno-sse -mno-sse2 -mno-red-zone \
               -fno-asynchronous-unwind-tables -Icommon
CFLAGS = $(COMMON_FLAGS) -mcmodel=kernel -Ivendor/limine -Ikernel
UFLAGS = $(COMMON_FLAGS) -Iuser
LINK = -nostdlib -static -z max-page-size=0x1000 -z noexecstack
HEADERS = $(wildcard common/*.h kernel/*.h user/*.h)
LIMINE = build/limine

PROGRAMS = mines paint notes about files settings terminal
ELF = $(PROGRAMS:%=build/user/%.elf)
SHARED = build/user/runtime.o build/user/sys.o build/user/ui.o build/user/random.o \
         build/user/common/gfx.o build/user/common/utf8.o build/user/common/libc.o \
         build/user/common/theme.o build/user/common/field.o
OBJ = $(patsubst kernel/%.c,build/kernel/%.o,$(wildcard kernel/*.c)) \
      $(patsubst common/%.c,build/common/%.o,$(wildcard common/*.c)) \
      build/kernel/isr.o build/kernel/programs.o

all: indigo.iso

build/kernel/%.o: kernel/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

build/kernel/%.o: kernel/%.S
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

build/common/%.o: common/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

build/user/%.o: user/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(UFLAGS) -c $< -o $@

build/user/common/%.o: common/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(UFLAGS) -c $< -o $@

build/user/%.elf: build/user/%.o $(SHARED) user/user.ld
	$(LD) $(LINK) -T user/user.ld $< $(SHARED) -o $@

# программы вшиваются в образ ядра
build/kernel/programs.o: $(ELF)

build/indigo.elf: $(OBJ) boot/linker.ld
	$(LD) $(LINK) -T boot/linker.ld $(OBJ) -o $@

$(LIMINE):
	git clone --depth 1 --branch v8.x-binary https://github.com/limine-bootloader/limine $(LIMINE)
	$(MAKE) -C $(LIMINE)

indigo.iso: build/indigo.elf boot/limine.conf | $(LIMINE)
	rm -rf build/iso
	mkdir -p build/iso/boot/limine build/iso/EFI/BOOT
	cp build/indigo.elf build/iso/boot/
	cp boot/limine.conf $(LIMINE)/limine-bios.sys $(LIMINE)/limine-bios-cd.bin $(LIMINE)/limine-uefi-cd.bin build/iso/boot/limine/
	cp $(LIMINE)/BOOTX64.EFI build/iso/EFI/BOOT/
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 \
		-boot-info-table --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image \
		--protective-msdos-label build/iso -o $@
	$(LIMINE)/limine bios-install $@

test:
	@mkdir -p build
	$(CC) -g -Wall -Wextra -fsanitize=address,undefined -Icommon -Ikernel tests/fs_test.c kernel/fs.c kernel/fs_disk.c kernel/fs_history.c -o build/fs_test
	build/fs_test

clean:
	rm -rf build indigo.iso

.SECONDARY:
.PHONY: all clean test
