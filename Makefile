# ==========================================
# Cataclysm OS Build System
# ==========================================

ASM = nasm
ASM_FLAGS = -IBoot/ -f bin
QEMU = qemu-system-i386

# C++ Toolchain Config
CXX = g++
LD = ld
CXX_FLAGS = -m32 -ffreestanding -fno-pic -fno-pie -fno-exceptions -fno-rtti -fno-use-cxa-atexit -nostdlib -fno-builtin -Wall -Wextra -ISystem/ -ISystem/Drivers/ -ISystem/IDT/ -ISystem/Memory

BOOT_DIR = Boot
SYS_DIR = System
BUILD_DIR = Build
DISK_DIR = Disk

STAGE1 = $(BOOT_DIR)/cbmstage1.asm
STAGE2 = $(BOOT_DIR)/cbmstage2.asm

STAGE1_BIN = $(BUILD_DIR)/cbmstage1.bin
STAGE2_BIN = $(BUILD_DIR)/cbmstage2.bin

# Kernel Source Files
ENTRY_ASM  = $(SYS_DIR)/entry.asm
ISR_ASM    = $(SYS_DIR)/IDT/isr.asm
KERNEL_CPP = $(SYS_DIR)/ckernel.cpp
IDT_CPP    = $(SYS_DIR)/IDT/idt.cpp
PIT_CPP    = $(SYS_DIR)/Drivers/pit.cpp
KEY_CPP    = $(SYS_DIR)/Drivers/keyboard.cpp

ENTRY_OBJ  = $(BUILD_DIR)/entry.o
ISR_OBJ    = $(BUILD_DIR)/isr.o
KERNEL_OBJ = $(BUILD_DIR)/ckernel.o
IDT_OBJ    = $(BUILD_DIR)/idt.o
PIT_OBJ    = $(BUILD_DIR)/pit.o
KEY_OBJ    = $(BUILD_DIR)/keyboard.o
# Linker scripts
LINKER_RMODE = linker_rmode.ld
LINKER_PMODE = linker_pmode.ld

# Two separately-linked flat binaries, concatenated into the final kernel image
ENTRY_BIN  = $(BUILD_DIR)/entry.bin
PMODE_BIN  = $(BUILD_DIR)/pmode_kernel.bin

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
# Kernel Compilation
#----------------------------------------------------------

$(ENTRY_OBJ): $(ENTRY_ASM) | dirs
	$(ASM) -I$(SYS_DIR)/ -I$(BOOT_DIR)/ -f elf32 $< -o $@

$(ISR_OBJ): $(ISR_ASM) | dirs
	$(ASM) -I$(SYS_DIR)/ -f elf32 $< -o $@

$(KERNEL_OBJ): $(KERNEL_CPP) | dirs
	$(CXX) $(CXX_FLAGS) -c $< -o $@

$(IDT_OBJ): $(IDT_CPP) | dirs
	$(CXX) $(CXX_FLAGS) -c $< -o $@

$(PIT_OBJ): $(PIT_CPP) | dirs
	$(CXX) $(CXX_FLAGS) -c $< -o $@

$(KEY_OBJ): $(KEY_CPP) | dirs
	$(CXX) $(CXX_FLAGS) -c $< -o $@

#----------------------------------------------------------
# Kernel Linking (two stages: real-mode stub @ 0x0, pmode kernel @ 0x10000)
#----------------------------------------------------------

$(ENTRY_BIN): $(ENTRY_OBJ) $(LINKER_RMODE)
	$(LD) -m elf_i386 -T $(LINKER_RMODE) -Map=$(BUILD_DIR)/rmode.map $(ENTRY_OBJ) -o $@
	truncate -s 4096 $@

$(PMODE_BIN): $(KERNEL_OBJ) $(ISR_OBJ) $(IDT_OBJ) $(PIT_OBJ) $(KEY_OBJ) $(LINKER_PMODE)
	$(LD) -m elf_i386 -T $(LINKER_PMODE) -Map=$(BUILD_DIR)/pmode.map $(KERNEL_OBJ) $(ISR_OBJ) $(IDT_OBJ) $(PIT_OBJ) $(KEY_OBJ) -o $@

$(KERNEL_BIN): $(ENTRY_BIN) $(PMODE_BIN)
	cat $(ENTRY_BIN) $(PMODE_BIN) > $@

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

runname: $(IMAGE)
	$(QEMU) -name CataclysmOS -drive format=raw,file=$(IMAGE)

clean_disk:
	rm -rf $(DISK_DIR)

clean:
	rm -rf $(BUILD_DIR)

shell:
	g++ Tools/cfs.cpp -o catadiskshell

.PHONY: all dirs run clean clean_disk shell