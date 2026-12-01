#include "io.h"
#include "pit.h"

#define PIT_BASE_FREQUENCY 1193182
#define PIT_HZ 100   // must match whatever you pass to PITInit()

volatile unsigned int pit_ticks = 0;

extern "C" void PITInit(unsigned int frequency) {
    unsigned int divisor = PIT_BASE_FREQUENCY / frequency;

    outb(0x43, 0x36);
    outb(0x40, divisor & 0xFF);
    outb(0x40, (divisor >> 8) & 0xFF);
}

extern "C" void Sleep(unsigned int ms) {
    unsigned int target_ticks = pit_ticks + (ms * PIT_HZ) / 1000;

    while (pit_ticks < target_ticks) {
        __asm__ volatile("hlt");
    }
}