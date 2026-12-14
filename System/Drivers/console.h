#ifndef CONSOLE_H
#define CONSOLE_H

#include "io.h"

class Console {
private:
    static const int WIDTH = 80;
    static const int HEIGHT = 25;
    static int cursorX;
    static int cursorY;

    static void UpdateHardwareCursor() {
        unsigned short position = (cursorY * WIDTH) + cursorX;

        outb(0x3D4, 0x0F);                      // CRTC register 0x0F = cursor location low byte
        io_wait();
        outb(0x3D5, (unsigned char)(position & 0xFF));

        outb(0x3D4, 0x0E);                      // CRTC register 0x0E = cursor location high byte
        io_wait();
        outb(0x3D5, (unsigned char)((position >> 8) & 0xFF));
    }

    static void Scroll() {
        volatile unsigned short* vga = (volatile unsigned short*)0xB8000;

        // Move lines 1..24 up by 1 line
        for (int y = 0; y < HEIGHT - 1; y++) {
            for (int x = 0; x < WIDTH; x++) {
                vga[y * WIDTH + x] = vga[(y + 1) * WIDTH + x];
            }
        }

        // Clear the bottom line
        unsigned short blank = (unsigned short)' ' | (0x07 << 8);
        for (int x = 0; x < WIDTH; x++) {
            vga[(HEIGHT - 1) * WIDTH + x] = blank;
        }

        cursorY = HEIGHT - 1;
        UpdateHardwareCursor();
    }

public:
    static void EnableCursor(unsigned char start_scanline = 14, unsigned char end_scanline = 15) { // BUGBUG
        outb(0x3D4, 0x0A);                      // cursor start register
        io_wait();
        outb(0x3D5, (inb(0x3D5) & 0xC0) | start_scanline);

        outb(0x3D4, 0x0B);                      // cursor end register
        io_wait();
        outb(0x3D5, (inb(0x3D5) & 0xE0) | end_scanline);
    }

    static void Clear(unsigned char color = 0x07) {  
        volatile unsigned short* vga = (volatile unsigned short*)0xB8000;
        unsigned short blank = (unsigned short)' ' | ((unsigned short)color << 8);

        for (int i = 0; i < WIDTH * HEIGHT; i++) {
            vga[i] = blank;
        }

        cursorX = 0;
        cursorY = 0;
        UpdateHardwareCursor();
    }

    static void PrintColor(const char text[], unsigned char color) {
        volatile unsigned short* vga = (volatile unsigned short*)0xB8000;

        for (int i = 0; text[i] != '\0'; i++) {
            char c = text[i];

            if (c == '\n') {
                cursorX = 0;
                cursorY++;
            } else if (c == '\r') {
                cursorX = 0;
            } else {
                int offset = (cursorY * WIDTH) + cursorX;
                vga[offset] = (unsigned short)c | ((unsigned short)color << 8);
                cursorX++;
                UpdateHardwareCursor();
            }

            // Handle line wrapping
            if (cursorX >= WIDTH) {
                cursorX = 0;
                cursorY++;
            }

            // Handle vertical scrolling
            if (cursorY >= HEIGHT) {
                Scroll();
            }
        }

        UpdateHardwareCursor();
    }

    static void Print(const char text[]) {
        PrintColor(text, 0x07); // Default light gray on black
    }

    static void PrintHex(unsigned char value, unsigned char color = 0x07) {
        static const char hexDigits[] = "0123456789ABCDEF";
        char buf[5] = { '0', 'x', hexDigits[(value >> 4) & 0xF], hexDigits[value & 0xF], 0 };
        PrintColor(buf, color);
    }

    static void PrintHex16(unsigned short value, unsigned char color = 0x07) {
        static const char hexDigits[] = "0123456789ABCDEF";
        char buf[7] = {
            '0', 'x',
            hexDigits[(value >> 12) & 0xF],
            hexDigits[(value >> 8) & 0xF],
            hexDigits[(value >> 4) & 0xF],
            hexDigits[value & 0xF],
            0
        };
        PrintColor(buf, color);
    }
    static void PrintHex32(unsigned int value) {
        static const char digits[] = "0123456789ABCDEF";
        char buf[9];
        for (int i = 0; i < 8; i++) {
            buf[i] = digits[(value >> (28 - 4 * i)) & 0xF];
        }
        buf[8] = '\0';
        Print(buf);
    }

    static void HandleKey(char c) {
        if (c == '\b') {
            if (cursorX > 0) {
                cursorX--;
            } else if (cursorY > 0) {
                cursorY--;
                cursorX = WIDTH - 1;
            }
            volatile unsigned short* vga = (volatile unsigned short*)0xB8000;
            int offset = (cursorY * WIDTH) + cursorX;
            vga[offset] = (unsigned short)' ' | ((unsigned short)0x07 << 8);
            UpdateHardwareCursor();
            return;
        }

        if (c == '\t') {
            int spaces = 4 - (cursorX % 4);
            for (int i = 0; i < spaces; i++) {
                PrintColor(" ", 0x07);
            }
            return;
        }

        char buf[2] = { c, 0 };
        Print(buf);
    }
};

#endif