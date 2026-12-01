#include "io.h"
#include "console.h"
#include "pit.h"
#include "keyboard.h"

extern "C" {
    // Exact register frame pushed by isr.asm
    struct Registers {
        unsigned int ds;
        unsigned int edi, esi, ebp, esp, ebx, edx, ecx, eax;
        unsigned int int_no, err_code;
        unsigned int eip, cs, eflags, useresp, ss;
    };

    // ISR stubs declared in isr.asm
    extern void isr0();  extern void isr1();  extern void isr2();  extern void isr3();
    extern void isr4();  extern void isr5();  extern void isr6();  extern void isr7();
    extern void isr8();  extern void isr9();  extern void isr10(); extern void isr11();
    extern void isr12(); extern void isr13(); extern void isr14(); extern void isr15();
    extern void isr16(); extern void isr17(); extern void isr18(); extern void isr19();
    extern void isr20(); extern void isr21(); extern void isr22(); extern void isr23();
    extern void isr24(); extern void isr25(); extern void isr26(); extern void isr27();
    extern void isr28(); extern void isr29(); extern void isr30(); extern void isr31();

    extern void irq0();  extern void irq1();  extern void irq2();  extern void irq3();
    extern void irq4();  extern void irq5();  extern void irq6();  extern void irq7();
    extern void irq8();  extern void irq9();  extern void irq10(); extern void irq11();
    extern void irq12(); extern void irq13(); extern void irq14(); extern void irq15();
}

struct IDTEntry {
    unsigned short base_low;
    unsigned short sel;
    unsigned char  always0;
    unsigned char  flags;
    unsigned short base_high;
} __attribute__((packed));

struct IDTPtr {
    unsigned short limit;
    unsigned int   base;
} __attribute__((packed));

// Global static instances allocated in BSS section
static IDTEntry idt[256];
static IDTPtr   idtp;

// Populate individual gate entry
void SetIDTGate(int num, unsigned int base, unsigned short sel, unsigned char flags) {
    idt[num].base_low  = (base & 0xFFFF);
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].sel       = sel;      // Must be 0x08 (Code Segment)
    idt[num].always0   = 0;
    idt[num].flags     = flags;    // Must be 0x8E for Ring 0 Interrupt Gates
}

// Remap PIC offsets so IRQs start at vector 32 (0x20) instead of colliding with CPU exceptions
void RemapPIC() {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    io_wait();
    outb(0x21, 0x20); // Master PIC vector offset 0x20
    outb(0xA1, 0x28); // Slave PIC vector offset 0x28
    io_wait();
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    io_wait();
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    io_wait();
    outb(0x21, 0x00); // Unmask interrupts
    outb(0xA1, 0x00);
}

extern "C" void IDTInit() {
    idtp.limit = (sizeof(IDTEntry) * 256) - 1;
    idtp.base  = (unsigned int)&idt;

    RemapPIC();

    // Assigned individually (not as an initializer list) to avoid GCC lowering
    // this into a rep-movsl/memcpy-style bulk copy, which pulls in an
    // unresolved helper in this -nostdlib -fno-builtin build.
    unsigned int isrs[32];
    isrs[0]  = (unsigned int)isr0;   isrs[1]  = (unsigned int)isr1;
    isrs[2]  = (unsigned int)isr2;   isrs[3]  = (unsigned int)isr3;
    isrs[4]  = (unsigned int)isr4;   isrs[5]  = (unsigned int)isr5;
    isrs[6]  = (unsigned int)isr6;   isrs[7]  = (unsigned int)isr7;
    isrs[8]  = (unsigned int)isr8;   isrs[9]  = (unsigned int)isr9;
    isrs[10] = (unsigned int)isr10;  isrs[11] = (unsigned int)isr11;
    isrs[12] = (unsigned int)isr12;  isrs[13] = (unsigned int)isr13;
    isrs[14] = (unsigned int)isr14;  isrs[15] = (unsigned int)isr15;
    isrs[16] = (unsigned int)isr16;  isrs[17] = (unsigned int)isr17;
    isrs[18] = (unsigned int)isr18;  isrs[19] = (unsigned int)isr19;
    isrs[20] = (unsigned int)isr20;  isrs[21] = (unsigned int)isr21;
    isrs[22] = (unsigned int)isr22;  isrs[23] = (unsigned int)isr23;
    isrs[24] = (unsigned int)isr24;  isrs[25] = (unsigned int)isr25;
    isrs[26] = (unsigned int)isr26;  isrs[27] = (unsigned int)isr27;
    isrs[28] = (unsigned int)isr28;  isrs[29] = (unsigned int)isr29;
    isrs[30] = (unsigned int)isr30;  isrs[31] = (unsigned int)isr31;

    for (int i = 0; i < 32; i++) {
        SetIDTGate(i, isrs[i], 0x08, 0x8E);
    }

    unsigned int irqs[16];
    irqs[0]  = (unsigned int)irq0;   irqs[1]  = (unsigned int)irq1;
    irqs[2]  = (unsigned int)irq2;   irqs[3]  = (unsigned int)irq3;
    irqs[4]  = (unsigned int)irq4;   irqs[5]  = (unsigned int)irq5;
    irqs[6]  = (unsigned int)irq6;   irqs[7]  = (unsigned int)irq7;
    irqs[8]  = (unsigned int)irq8;   irqs[9]  = (unsigned int)irq9;
    irqs[10] = (unsigned int)irq10;  irqs[11] = (unsigned int)irq11;
    irqs[12] = (unsigned int)irq12;  irqs[13] = (unsigned int)irq13;
    irqs[14] = (unsigned int)irq14;  irqs[15] = (unsigned int)irq15;

    for (int i = 0; i < 16; i++) {
        SetIDTGate(32 + i, irqs[i], 0x08, 0x8E);
    }

    __asm__ volatile("lidt %0" : : "m"(idtp));
}

static const char* exception_messages[] = {
    "Division By Zero", "Debug", "Non Maskable Interrupt", "Breakpoint",
    "Into Detected Overflow", "Out of Bounds", "Invalid Opcode", "No Coprocessor",
    "Double Fault", "Coprocessor Segment Overrun", "Bad TSS", "Segment Not Present",
    "Stack Fault", "General Protection Fault", "Page Fault", "Unknown Interrupt",
    "Coprocessor Fault", "Alignment Check", "Machine Check", "SIMD Floating-Point Exception",
    "Virtualization Exception", "Control Flow Protection Exception", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Security Exception", "Reserved"
};

// CataclysmOS Blue Screen of Death Panic Handler
void BugCheck(Registers* regs) {
    Console::Clear(0x1F);

    Console::PrintColor(":(\n", 0x1F);
    Console::PrintColor("Your device ran into an error and has been halted\n\n", 0x1F);
    Console::PrintColor("*** STOP - ", 0x1F);

    if (regs->int_no < 32) {
        Console::PrintColor(exception_messages[regs->int_no], 0x1F);
    } else {
        Console::PrintColor("Unknown Exception", 0x1F);
    }

    while (1) {
        __asm__ volatile("cli; hlt");
    }
}

// C-linkage handler called from isr.asm (receives pointer to stack frame)
// C-linkage handler called from isr.asm (receives pointer to stack frame)
extern "C" void isr_handler(Registers* regs) {
    if (regs->int_no < 32) {
        // CPU exception (divide-by-zero, GPF, page fault, etc.) — unrecoverable for now
        BugCheck(regs);
        return;
    }

    if (regs->int_no == 32) {
        pit_ticks++;
        //Console::Print("Tick\n");
    }
    if (regs->int_no == 33) {
        unsigned char scancode = inb(0x60);

        KeyboardHandler(scancode);
    }

    if (regs->int_no >= 40) {
        outb(0xA0, 0x20);
    }
    outb(0x20, 0x20);
}