/* The part of piduino used by custom-rts.c, for test_custom_rts */
#ifndef _TEST_PIDUINO_ARDUINO_H_
#define _TEST_PIDUINO_ARDUINO_H_

#include <stdbool.h>

#define OUTPUT 1
#define LOW 0
#define HIGH 1

void pinMode (int pin, int mode);
void digitalWrite (int pin, int value);

#endif
