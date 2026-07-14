# ==========================================
# Cataclysm OS Build System
# ==========================================

ASM = nasm
ASM_FLAGS = -IBoot/ -f bin
QEMU = qemu-system-i386

BOOT_DIR = Boot
BUILD_DIR = Build
DISK_DIR = Disk

STAGE1 = $(BOOT_DIR)/cbmstage1.asm
STAGE2 = $(BOOT_DIR)/cbmstage2.asm

STAGE1_BIN = $(BUILD_DIR)/cbmstage1.bin
STAGE2_BIN = $(BUILD_DIR)/cbmstage2.bin

IMAGE = $(DISK_DIR)/Cataclysm.img

all: $(IMAGE)

dirs:
	mkdir -p $(BUILD_DIR)
	mkdir -p $(DISK_DIR)

$(STAGE1_BIN): $(STAGE1) | dirs
	$(ASM) $(ASM_FLAGS) $< -o $@

$(STAGE2_BIN): $(STAGE2) | dirs
	$(ASM) $(ASM_FLAGS) $< -o $@

$(IMAGE): $(STAGE1_BIN) $(STAGE2_BIN)
	dd if=/dev/zero of=$(IMAGE) bs=1M count=16
	dd if=$(STAGE1_BIN) of=$(IMAGE) conv=notrunc
	dd if=$(STAGE2_BIN) of=$(IMAGE) bs=512 count=31 seek=1 conv=notrunc

run: $(IMAGE)
	$(QEMU) -drive format=raw,file=$(IMAGE)

clean_disk:
	rm -rf $(DISK_DIR)

clean:
	rm -rf $(BUILD_DIR)

shell:
	g++ Tools/cfs.cpp -o catadiskshell

.PHONY: all dirs run clean