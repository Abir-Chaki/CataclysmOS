#include "keyboard.h"
#include "console.h"

static bool shift_held = false;

static const char scancode_ascii[] = {
    0,   27,  '0','2','3','4','5','6','7','8','9','1','-','=','\b',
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
        return;
    }

    if (scancode < sizeof(scancode_ascii)) {
        char c = shift_held ? scancode_ascii_shift[scancode] : scancode_ascii[scancode];
        if (c != 0) {
            Console::HandleKey(c);

            outb(0x3D4, 0x0A);
            unsigned char curstate = inb(0x3D5);
            //Console::PrintHex(curstate, 0x4F);
            //Console::Print(" ");
        }
    }
}