class Console {
private:
    static const int WIDTH = 80;
    static const int HEIGHT = 25;
    static int cursorX;
    static int cursorY;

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
    }

public:
    static void Clear(unsigned char color = 0x07) {
        volatile unsigned short* vga = (volatile unsigned short*)0xB8000;
        unsigned short blank = (unsigned short)' ' | ((unsigned short)color << 8);

        for (int i = 0; i < WIDTH * HEIGHT; i++) {
            vga[i] = blank;
        }

        cursorX = 0;
        cursorY = 0;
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
    }

    static void Print(const char text[]) {
        PrintColor(text, 0x07); // Default light gray on black
    }
};

// Initialize static cursor coordinates
int Console::cursorX = 0;
int Console::cursorY = 0;

extern "C" void SystemStartup() {
    Console::Clear(0x00); // Black background

    char header[] = "=== CATACLYSM OS v1.0 ===\n";
    char msg1[]   = "SystemStartup() initialized successfully.\n";
    char msg2[]   = "VGA Console driver running in 32-bit Protected Mode.\n";

    Console::PrintColor(header, 0x0B); // Light Cyan
    Console::Print(msg1);              // Light Gray
    Console::PrintColor(msg2, 0x0A);   // Light Green

    while (1) {
        __asm__ volatile("hlt");
    }
}