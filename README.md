# CataclysmOS

![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)


CataclysmOS is a hobby operating system written from scratch in x86 Assembly (16-bit Real Mode). It features a custom multi-stage bootloader, its own file system, and eventually its own kernel, drivers, and userland applications.

The primary goal of this project is to learn operating system development by building every major component from scratch.

---

## Current Status

### Cataclysm Boot Manager (CBM)

The Cataclysm Boot Manager currently supports:

- LBA disk access (INT 13h Extensions)
- Multi-stage bootloader
- Cataclysm File System (CFS)
- Mounting the root directory
- Directory traversal
- Loading files
- Parsing `boot.ini`
- Configurable kernel selection

Current boot sequence:

```text
=============== Cataclysm Boot Manager V1.0 ===============
Mounting Root Directory as Drive A. . . OK
Reading Drive A. . . OK
Locating A:\System. . . OK
Entering A:\System. . . OK
Locating A:\System\boot.ini. . . OK
Parsing A:\System\boot.ini. . . OK
Locating A:\System\ckernel.cxe. . . OK
Loading A:\System\ckernel.cxe. . . OK
Starting CataclysmOS
```
After these messages the screen clears and shows:

```text
=== CATACLYSM OS v1.0 ===
SystemStartup() initialized successfully
VGA Console driver running in 32-bit Protected Mode.
```

The IDT is currently under development.

---

## Project Structure

```text
CataclysmOS/
│
├── Boot/
│   ├── cbmstage1.asm
│   ├── cbmstage2.asm
│   ├── boot.asm
│   ├── cfs.asm
│   ├── console.asm
│   ├── disk.asm
│   ├── memory.asm
│   └── strings.asm
│
├── System/
│   ├── ckernel.cxe
│   ├── entry.asm
│   └── pmode.asm
│
├── Tools/
│   ├── cfs.cpp
│   └── cfs.hpp
│
├── Disk/
│
├── Build/
│
├── Makefile
├── README.md
└── LICENSE
```

---

## Cataclysm File System (CFS)

CataclysmOS uses a custom file system called **Cataclysm File System (CFS)**.

Current features include:

- 512-byte sectors
- Fixed-size directory entries
- Root directory
- Subdirectories
- Files with extensions
- System and hidden attributes
- Simple on-disk layout
- Designed specifically for CataclysmOS

---

## CataDiskShell

CataDiskShell is the utility used to create and manage CFS disk images.

Current features:

- Format CFS volumes
- Navigate directories
- Create directories
- Create files
- Edit text files
- Prepare bootable CataclysmOS disk images

---

## Boot Configuration

The boot manager reads its configuration from:

```text
A:\System\boot.ini
```

Example:

```ini
[boot]
kernel=ckernel.cxe
```

---

## Roadmap

### Boot Manager

- ✅ Stage 1 Bootloader
- ✅ Stage 2 Bootloader
- ✅ LBA Support
- ✅ Cataclysm File System
- ✅ Directory Navigation
- ✅ File Loading
- ✅ boot.ini Parsing
- ✅ Kernel Loading
- ✅ Protected Mode Transition

### Operating System

- ⏳ IDT
- ⏳ Remapping PIC
- ⏳ System Timer
- ⏳ Keyboard Input
- ⏳ Text Console
- ⏳ More!

---

## Building

### Requirements

- NASM
- GNU Make
- QEMU
- GCC
- LD

### Build CataclysmOS

```bash
make
```

### Create a Disk Image

```bash
catadiskshell Cataclysm.img
```

Inside **CataDiskShell**, run:

```text
format
cd System
edit boot.ini
```

Enter the following:

```ini
[boot]
kernel=ckernel.cxe
```

Save and exit:

```text
:wq
exit
```

### Run

```bash
make run
```

---

## Goals

CataclysmOS is built primarily as an educational operating system project.

Unlike many hobby OS projects that build on existing kernels, CataclysmOS is being developed completely from scratch, including:

- Bootloader
- File System
- Kernel
- Drivers
- Applications
- Development Tools

The long-term goal is to create a complete operating system capable of booting, managing hardware, running applications, and providing a graphical user interface.

---

## License

This project is licensed under the GPLv3 License.

---

## Author

**Abir Chaki**

Started in **2026**.