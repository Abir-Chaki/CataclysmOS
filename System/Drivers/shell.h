#ifndef SHELL_H
#define SHELL_H

#include "io.h"
#include "console.h"
#include "pit.h"
#include "heap.h"

// ============================================================================
// Command table
// ============================================================================

// Must match the frequency passed to PITInit() in SystemStartup().
static const unsigned int SHELL_TICK_HZ = 100;

static const int SHELL_MAX_ARGS = 8;

// Shown by `ver` and `about`. Bump these as the OS grows.
static const char* const OS_NAME    = "CataclysmOS";
static const char* const OS_VERSION = "1.2";

typedef void (*CommandHandler)(int argc, char** argv);
static void CmdMemmap(int argc, char** argv);
static void ShellPrintDec(unsigned int value);

struct Command {
    const char*    name;
    const char*    help;
    CommandHandler handler;
};

// Handlers are declared up front so the table can reference them; `help`
// needs the table, so the table lives between the declarations and the bodies.
static void CmdHelp(int argc, char** argv);
static void CmdVer(int argc, char** argv);
static void CmdAbout(int argc, char** argv);
static void CmdCls(int argc, char** argv);
static void CmdEcho(int argc, char** argv);
static void CmdTicks(int argc, char** argv);
static void CmdReboot(int argc, char** argv);
static void CmdMeminfo(int argc, char** argv);
// One entry of the table entry.asm leaves at 0x504 (BIOS INT 15h/E820 format).
struct BiosMemEntry {
    unsigned int baseLo, baseHi;
    unsigned int lengthLo, lengthHi;
    unsigned int type;
    unsigned int flags;
};

static void CmdMemmap(int argc, char** argv) {
    (void)argc; (void)argv;

    const unsigned char* base = (const unsigned char*)0x500;
    unsigned int count = *(const unsigned int*)base;
    const BiosMemEntry* entries = (const BiosMemEntry*)(base + 4);

    if (count == 0) {
        Console::Print("The BIOS did not provide a memory map.\n");
        return;
    }
    if (count > 64) count = 64;

    Console::Print("Base               Length             Type\n");

    unsigned int usableKB = 0;
    for (unsigned int i = 0; i < count; i++) {
        const BiosMemEntry& e = entries[i];

        Console::Print("0x");
        Console::PrintHex32(e.baseHi);
        Console::PrintHex32(e.baseLo);
        Console::Print(" 0x");
        Console::PrintHex32(e.lengthHi);
        Console::PrintHex32(e.lengthLo);
        Console::Print(" ");

        switch (e.type) {
            case 1:  Console::Print("usable");           break;
            case 2:  Console::Print("reserved");         break;
            case 3:  Console::Print("ACPI reclaimable"); break;
            case 4:  Console::Print("ACPI NVS");         break;
            case 5:  Console::Print("bad memory");       break;
            default: Console::Print("unknown");          break;
        }
        Console::Print("\n");

        if (e.type == 1) {
            usableKB += (e.lengthHi << 22) | (e.lengthLo >> 10);   // length / 1024
        }
    }

    Console::Print("Usable RAM: ");
    ShellPrintDec(usableKB);
    Console::Print(" KB\n");
}
static void CmdMeminfo(int argc, char** argv) {
    (void)argc; (void)argv;
    Console::Print("Physical: ");
    ShellPrintDec(PmmFreeFrames() * 4);
    Console::Print(" KB free of ");
    ShellPrintDec(PmmTotalFrames() * 4);
    Console::Print(" KB\n");
    Console::Print("Heap:     ");
    ShellPrintDec(HeapUsedBytes());
    Console::Print(" bytes used, ");
    ShellPrintDec((g_heapEnd - HEAP_START) / 1024);
    Console::Print(" KB mapped\n");
}

static const Command g_commands[] = {
    { "help",   "List available commands",       CmdHelp   },
    { "ver",    "Show the OS version",           CmdVer    },
    { "about",  "About CataclysmOS",             CmdAbout  },
    { "cls",    "Clear the screen",              CmdCls    },
    { "echo",   "Print its arguments",           CmdEcho   },
    { "ticks",  "Show PIT ticks and uptime",     CmdTicks  },
    { "reboot", "Restart the computer",          CmdReboot },
    { "memmap", "Show the BIOS memory map",      CmdMemmap },
    { "meminfo", "Show memory usage",             CmdMeminfo },
};

static const int g_commandCount = sizeof(g_commands) / sizeof(g_commands[0]);

// ============================================================================
// Small helpers
// ============================================================================

static bool ShellStrEq(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return false;
        a++; b++;
    }
    return *a == *b;
}

static int ShellStrLen(const char* s) {
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

static void ShellPrintDec(unsigned int value) {
    char buf[11];                   // max 10 digits for a 32-bit value + NUL
    int i = 10;
    buf[i] = '\0';
    if (value == 0) {
        buf[--i] = '0';
    }
    while (value > 0) {
        buf[--i] = (char)('0' + (value % 10));
        value /= 10;
    }
    Console::Print(&buf[i]);
}

// ============================================================================
// Command implementations
// ============================================================================

static void CmdHelp(int argc, char** argv) {
    (void)argc; (void)argv;
    Console::Print("Available commands:\n");
    for (int i = 0; i < g_commandCount; i++) {
        Console::Print("  ");
        Console::Print(g_commands[i].name);
        for (int pad = ShellStrLen(g_commands[i].name); pad < 8; pad++) {
            Console::Print(" ");
        }
        Console::Print("- ");
        Console::Print(g_commands[i].help);
        Console::Print("\n");
    }
}

static void CmdVer(int argc, char** argv) {
    (void)argc; (void)argv;
    Console::Print(OS_NAME);
    Console::Print(" version ");
    Console::Print(OS_VERSION);
    Console::Print(" (built ");
    Console::Print(__DATE__);
    Console::Print(")\n");
}

static void CmdAbout(int argc, char** argv) {
    (void)argc; (void)argv;
    Console::Print(OS_NAME);
    Console::Print(" ");
    Console::Print(OS_VERSION);
    Console::Print("\n");
    Console::Print("A from-scratch x86 32-bit operating system, written in\n");
    Console::Print("assembly and C++.\n\n");
    Console::Print("Components:\n");
    Console::Print("  - Two-stage bootloader\n");
    Console::Print("  - CFS (Cataclysm File System)\n");
    Console::Print("  - Protected-mode C++ kernel\n");
    Console::Print("  - IDT/ISR interrupt handling\n");
    Console::Print("  - PIT timer, PS/2 keyboard, VGA text console\n");
}

static void CmdCls(int argc, char** argv) {
    (void)argc; (void)argv;
    Console::Clear(0x07);           // keep a non-black foreground or the cursor vanishes
}

static void CmdEcho(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) Console::Print(" ");
        Console::Print(argv[i]);
    }
    Console::Print("\n");
}

static void CmdTicks(int argc, char** argv) {
    (void)argc; (void)argv;
    unsigned int t = pit_ticks;     // single volatile read
    unsigned int secs = t / SHELL_TICK_HZ;
    unsigned int frac = (t % SHELL_TICK_HZ) * 100 / SHELL_TICK_HZ;   // hundredths

    ShellPrintDec(t);
    Console::Print(" ticks (");
    ShellPrintDec(secs);
    Console::Print(".");
    if (frac < 10) Console::Print("0");
    ShellPrintDec(frac);
    Console::Print("s uptime)\n");
}

static void CmdReboot(int argc, char** argv) {
    (void)argc; (void)argv;
    Console::Print("Rebooting...\n");

    __asm__ volatile("cli");

    // Ask the PS/2 controller to pulse the CPU reset line.
    for (int tries = 0; tries < 100000; tries++) {
        if (!(inb(0x64) & 0x02)) break;     // wait for input buffer to be empty
    }
    outb(0x64, 0xFE);

    // If the reset didn't happen, stop instead of running on in a half-state.
    Console::Print("Reboot failed - system halted.\n");
    while (1) {
        __asm__ volatile("hlt");
    }
}

// ============================================================================
// Shell
// ============================================================================

// Prompt format: A:/System>
class Shell {
private:
    static const int MAX_LINE = 128;
    static const int MAX_PATH = 64;

    char line[MAX_LINE];
    int  length;

    char drive;              // current drive letter, e.g. 'A'
    char path[MAX_PATH];     // current directory, always starts with '/'

    void Prompt() {
        char driveStr[3] = { drive, ':', 0 };
        Console::Print(driveStr);   // "A:"
        Console::Print(path);       // "/System"
        Console::Print("> ");       // space before user input
        length = 0;
    }

    // Splits `input` in place on spaces: each separator becomes '\0' and argv
    // points into the same buffer. No quoting support yet.
    int Tokenize(char* input, char** argv) {
        int argc = 0;
        char* p = input;
        while (*p != '\0' && argc < SHELL_MAX_ARGS) {
            while (*p == ' ') p++;              // skip leading spaces
            if (*p == '\0') break;
            argv[argc++] = p;                   // start of a token
            while (*p != '\0' && *p != ' ') p++;
            if (*p == ' ') {
                *p = '\0';                      // terminate token
                p++;
            }
        }
        return argc;
    }

    void Execute(char* input) {
        char* argv[SHELL_MAX_ARGS];
        int argc = Tokenize(input, argv);
        if (argc == 0) {
            return;                             // empty line
        }

        for (int i = 0; i < g_commandCount; i++) {
            if (ShellStrEq(argv[0], g_commands[i].name)) {
                g_commands[i].handler(argc, argv);
                return;
            }
        }

        Console::Print("Unknown command: ");
        Console::Print(argv[0]);
        Console::Print("\nType 'help' for a list of commands.\n");
    }

public:
    void Init() {
        length = 0;
        drive = 'A';
        SetPath("/System");
        Prompt();
    }

    // Bounded copy; a future `cd` will call this once CFS can resolve directories.
    void SetPath(const char* newPath) {
        int i = 0;
        while (newPath[i] != '\0' && i < MAX_PATH - 1) {
            path[i] = newPath[i];
            i++;
        }
        path[i] = '\0';
    }

    // Feed one character from the keyboard queue.
    void HandleChar(char c) {
        if (c == '\n') {
            Console::Print("\n");
            line[length] = '\0';
            Execute(line);
            Prompt();
            return;
        }

        if (c == '\b') {
            if (length > 0) {           // never erase the prompt itself
                length--;
                Console::HandleKey('\b');
            }
            return;
        }

        if (c >= 32 && c <= 126 && length < MAX_LINE - 1) {
            line[length++] = c;
            Console::HandleKey(c);      // echo
        }
        // Everything else (tab, esc, ...) is ignored for now.
    }
};

#endif