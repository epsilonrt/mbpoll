/* Levels of the GPIO pin that replaces RTS (-R# and -F#) */
#include <stdio.h>
#include <stdlib.h>
#include <piduino/Arduino.h>
#include "custom-rts.h"

#define CHECK(cond)                                                              \
  do {                                                                           \
    if (!(cond)) {                                                               \
      fprintf (stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #cond);        \
      exit (EXIT_FAILURE);                                                       \
    }                                                                            \
  } while (0)

static int output = -1;
static int level = -1;

void pinMode (int pin, int mode) {
  if (mode == OUTPUT) {
    output = pin;
  }
}

void digitalWrite (int pin, int value) {
  CHECK (pin == output);
  level = value;
}

/* libmodbus turns RTS on before sending with MODBUS_RTU_RTS_UP, off with
   MODBUS_RTU_RTS_DOWN, and does the opposite after sending */
static void check (int mode, int sending) {
  const int up = mode == MODBUS_RTU_RTS_UP;

  level = -1;
  CHECK (init_custom_rts (11, up) == 0);
  CHECK (output == 11);
  CHECK (level == !sending); /* the driver must not send yet */
  set_custom_rts (NULL, up);
  CHECK (level == sending);
  set_custom_rts (NULL, !up);
  CHECK (level == !sending);
}

int main (void) {
  check (MODBUS_RTU_RTS_DOWN, HIGH); /* -R */
  check (MODBUS_RTU_RTS_UP, LOW);    /* -F */
  return 0;
}
