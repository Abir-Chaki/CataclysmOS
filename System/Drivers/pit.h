#ifndef PIT_H
#define PIT_H

extern "C" void PITInit(unsigned int frequency);
extern volatile unsigned int pit_ticks;
extern "C" void Sleep(unsigned int ms);

#endif