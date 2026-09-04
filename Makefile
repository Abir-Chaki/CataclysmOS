# ==========================================
# Cataclysm OS Build System
# ==========================================

ASM = nasm
ASM_FLAGS = -IBoot/ -f bin
QEMU = qemu-system-i386

# C++ Toolchain Config
CXX = g++
LD = ld
CXX_FLAGS = -m32 -ffreestanding -fno-pic -fno-pie -fno-exceptions -fno-rtti -fno-use-cxa-atexit -nostdlib -fno-builtin -Wall -Wextra -ISystem/
LD_FLAGS = -m elf_i386 -T linker.ld

BOOT_DIR = Boot
SYS_DIR = System
BUILD_DIR = Build
DISK_DIR = Disk

STAGE1 = $(BOOT_DIR)/cbmstage1.asm
STAGE2 = $(BOOT_DIR)/cbmstage2.asm

STAGE1_BIN = $(BUILD_DIR)/cbmstage1.bin
STAGE2_BIN = $(BUILD_DIR)/cbmstage2.bin

# Kernel Source Files
ENTRY_ASM = $(SYS_DIR)/entry.asm
KERNEL_CPP = $(SYS_DIR)/ckernel.cpp

ENTRY_OBJ = $(BUILD_DIR)/entry.o
KERNEL_OBJ = $(BUILD_DIR)/ckernel.o
KERNEL_BIN = $(BUILD_DIR)/ckernel.cxe

IMAGE = $(DISK_DIR)/Cataclysm.img

all: $(IMAGE)

dirs:
	mkdir -p $(BUILD_DIR)
	mkdir -p $(DISK_DIR)

$(STAGE1_BIN): $(STAGE1) | dirs
	$(ASM) $(ASM_FLAGS) $< -o $@

$(STAGE2_BIN): $(STAGE2) | dirs
	$(ASM) $(ASM_FLAGS) $< -o $@

#----------------------------------------------------------
# Kernel Compilation & Linking
#----------------------------------------------------------

$(ENTRY_OBJ): $(ENTRY_ASM) | dirs
	$(ASM) -I$(SYS_DIR)/ -I$(BOOT_DIR)/ -f elf32 $< -o $@

$(KERNEL_OBJ): $(KERNEL_CPP) | dirs
	$(CXX) $(CXX_FLAGS) -c $< -o $@

$(KERNEL_BIN): $(ENTRY_OBJ) $(KERNEL_OBJ) linker.ld
	$(LD) $(LD_FLAGS) $(ENTRY_OBJ) $(KERNEL_OBJ) -o $@

#----------------------------------------------------------
# Disk & Shell
#----------------------------------------------------------

$(IMAGE): $(STAGE1_BIN) $(STAGE2_BIN) $(KERNEL_BIN)
	dd if=/dev/zero of=$(IMAGE) bs=1M count=16
	dd if=$(STAGE1_BIN) of=$(IMAGE) conv=notrunc
	dd if=$(STAGE2_BIN) of=$(IMAGE) bs=512 count=31 seek=1 conv=notrunc
	./catadiskshell Disk/Cataclysm.img -s build.cataclysm

run: $(IMAGE)
	$(QEMU) -drive format=raw,file=$(IMAGE)

clean_disk:
	rm -rf $(DISK_DIR)

clean:
	rm -rf $(BUILD_DIR)

shell:
	g++ Tools/cfs.cpp -o catadiskshell

.PHONY: all dirs run clean clean_disk shell