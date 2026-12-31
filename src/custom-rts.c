/* Copyright © 2015-2025 Pascal JEAN, All rights reserved.
 *
 * mbpoll is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * mbpoll is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with mbpoll.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifdef MBPOLL_GPIO_RTS
#include <piduino/Arduino.h>
#include <stdio.h>
#include "custom-rts.h"

// -----------------------------------------------------------------------------
static int _num = -1;


// -----------------------------------------------------------------------------
int
init_custom_rts (int num, int act) {
  
  _num = num;
  pinMode (_num, OUTPUT);
  /* The line is free: RTS is on with -R, off with -F */
  set_custom_rts (NULL, !act);
  return 0;
}

// -----------------------------------------------------------------------------
void
set_custom_rts (modbus_t *ctx, int on) {

  /* RTS is active low, as the signal of a serial port: with -R, the pin is high
     when sending; with -F, it is low */
  digitalWrite (_num, on ? LOW : HIGH);
}
// -----------------------------------------------------------------------------
#endif /* MBPOLL_GPIO_RTS defined */

typedef int _make_iso_compilers_happy;
/* ========================================================================== */
