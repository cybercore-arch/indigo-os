CFLAGS = -std=gnu11 -O2 -Wall -Wextra -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
         -m64 -march=x86-64 -mno-80387 -mno-mmx -mno-sse -mno-sse2 -mno-red-zone -mcmodel=kernel \
         -Ivendor/limine
SRC = $(wildcard kernel/*.c)
ASM = $(wildcard kernel/*.S)
OBJ = $(SRC:kernel/%.c=build/%.o) $(ASM:kernel/%.S=build/%.o)
LIMINE = build/limine

all: indigo.iso

build/%.o: kernel/%.c $(wildcard kernel/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: kernel/%.S
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/indigo.elf: $(OBJ) boot/linker.ld
	$(LD) -nostdlib -static -z max-page-size=0x1000 -T boot/linker.ld $(OBJ) -o $@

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
	$(CC) -g -Wall -Wextra -fsanitize=address,undefined -Ikernel tests/fs_test.c kernel/fs.c kernel/fs_disk.c kernel/fs_history.c -o build/fs_test
	build/fs_test

clean:
	rm -rf build indigo.iso

.PHONY: all clean test
