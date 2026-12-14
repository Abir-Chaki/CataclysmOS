#include "keyboard.h"

static bool shift_held = false;

// ---- Input queue (single producer: IRQ1, single consumer: main loop) ----
// Size must be a power of two so wrapping is a cheap mask.
#define KB_BUF_SIZE 64
static volatile char kb_buf[KB_BUF_SIZE];
static volatile unsigned int kb_head = 0;   // written by the ISR
static volatile unsigned int kb_tail = 0;   // written by the consumer

static void KeyboardPush(char c) {
    unsigned int next = (kb_head + 1) & (KB_BUF_SIZE - 1);
    if (next == kb_tail) {
        return; // queue full: drop the key instead of overwriting unread input
    }
    kb_buf[kb_head] = c;
    kb_head = next;
}

char KeyboardGetChar() {
    if (kb_tail == kb_head) {
        return 0;
    }
    char c = kb_buf[kb_tail];
    kb_tail = (kb_tail + 1) & (KB_BUF_SIZE - 1);
    return c;
}

// US QWERTY Set 1, key-down codes only (0x00-0x39 covers the whole main block).
static const char scancode_ascii[] = {
    0,   27,  '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,   'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,   '\\','z','x','c','v','b','n','m',',','.','/', 0,
    '*', 0,  ' '
};

static const char scancode_ascii_shift[] = {
    0,   27,  '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,   'A','S','D','F','G','H','J','K','L',':','"','~',
    0,   '|','Z','X','C','V','B','N','M','<','>','?', 0,
    '*', 0,  ' '
};

// PS/2 Set 1 scancodes for the shift keys.
#define SC_LSHIFT       0x2A
#define SC_RSHIFT       0x36
#define SC_LSHIFT_UP    0xAA
#define SC_RSHIFT_UP    0xB6

void KeyboardHandler(unsigned char scancode) {
    if (scancode == SC_LSHIFT || scancode == SC_RSHIFT) {
        shift_held = true;
        return;
    }
    if (scancode == SC_LSHIFT_UP || scancode == SC_RSHIFT_UP) {
        shift_held = false;
        return;
    }

    if (scancode & 0x80) {
        return; // other key releases — ignore for now
    }

    if (scancode < sizeof(scancode_ascii)) {
        char c = shift_held ? scancode_ascii_shift[scancode] : scancode_ascii[scancode];
        if (c != 0) {
            KeyboardPush(c);
        }
    }
}