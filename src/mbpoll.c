/* Copyright (c) 2015-2025 Pascal JEAN, All rights reserved.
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
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
#include <getopt.h>
#include <signal.h>
#include <float.h>
#include <math.h>
#include <inttypes.h>
#include <limits.h>
#include <modbus.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#if defined (__unix__) || (defined (__APPLE__) && defined (__MACH__))
#include <unistd.h>
#include <sys/time.h>
#endif
#ifdef _WIN32
#include <windows.h>
#endif
#include "serial.h"
#include "custom-rts.h"
#include "version-git.h"
#include "mbpoll-config.h"
#include "mbpoll.h"
#include "chipio.h"

/* constants ================================================================ */
#define AUTHORS "Pascal JEAN"
#define WEBSITE "https://github.com/epsilonrt/mbpoll"

/* conditionals ============================================================= */
#if defined(__GNUC__) && __SIZEOF_FLOAT__ != 4 && !defined (__STDC_IEC_559__)
# error it seems that this platform does not conform to the IEEE-754 standard !
# define MBPOLL_FLOAT_DISABLE
#endif

/* macros =================================================================== */
#define BASENAME(f) (f)

#if defined (__unix__) || (defined (__APPLE__) && defined (__MACH__))
# include <libgen.h>
# undef BASENAME
# define BASENAME(f) basename(f)
#endif

#ifndef NDEBUG
#define PDEBUG(fmt,...) printf("%s:%d: %s(): " fmt, BASENAME(__FILE__), __LINE__, __func__, ##__VA_ARGS__)
#else
#define PDEBUG(...)  if (ctx.bIsVerbose) printf(__VA_ARGS__)
#endif

#ifndef MIN
#define MIN(a,b) (((a)<(b))?(a):(b))
#endif
#ifndef MAX
#define MAX(a,b) (((a)>(b))?(a):(b))
#endif

/* types ==================================================================== */



/* macros =================================================================== */
#define SIZEOF_ILIST(list) (sizeof(list)/sizeof(int))
/*
 * The data pointer is of type void*, the macros below
 * cast data access based on their format
 */
#define DUINT8(p,i) ((uint8_t *)(p))[i]
#define DUINT16(p,i) ((uint16_t *)(p))[i]
/* The two registers of the 32-bit value i, see lGetLong() */
#define PREGS32(p,i) (&DUINT16(p, 2 * (i)))

/* constants ================================================================ */
static const char * sModeList[] = {
  "RTU",
  "TCP"
};
static const int iModeList[] = {
  eModeRtu,
  eModeTcp
};
static const char * sParityList[] = {
  "even",
  "odd",
  "none"
};
static const int iParityList[] = {
  SERIAL_PARITY_EVEN,
  SERIAL_PARITY_ODD,
  SERIAL_PARITY_NONE
};
static const char * sDatabitsList[] = {
  "8",
  "7"
};
static const int iDatabitsList[] = {
  SERIAL_DATABIT_8,
  SERIAL_DATABIT_7
};
static const char * sStopbitsList[] = {
  "1",
  "2"
};
static const int iStopbitsList[] = {
  SERIAL_STOPBIT_ONE,
  SERIAL_STOPBIT_TWO
};
#ifdef MBPOLL_FLOAT_DISABLE
static const char * sFormatList[] = {
  "int16",
  "hex",
  "string",
  "int"
};
static const int iFormatList[] = {
  eFormatInt16,
  eFormatHex,
  eFormatString,
  eFormatInt
};
#else
static const char * sFormatList[] = {
  "int16",
  "hex",
  "string",
  "int",
  "float"
};
static const int iFormatList[] = {
  eFormatInt16,
  eFormatHex,
  eFormatString,
  eFormatInt,
  eFormatFloat
};
#endif
static const char * sFunctionList[] = {
  "discrete output (coil)",
  "discrete input",
  "input register",
  "output (holding) register"
};
static const int iFunctionList[] = {
  eFuncCoil,
  eFuncDiscreteInput,
  eFuncInputReg,
  eFuncHoldingReg
};

static const char sModeStr[] = "mode";
static const char sSlaveAddrStr[] = "slave address";
static const char sRtuParityStr[] = "rtu parity";
static const char sRtuStopbitsStr[] = "rtu stop bits";
static const char sRtuDatabitsStr[] = "rtu data bits";
static const char sRtuBaudrateStr[] = "rtu baudrate";
static const char sTcpPortStr[] = "tcp port";
static const char sTimeoutStr[] = "timeout";
static const char sPollRateStr[] = "poll rate";
static const char sFunctionStr[] = "function";
static const char sFormatStr[] = "format";
static const char sNumOfValuesStr[] = "number of values";
static const char sStartRefStr[] = "start reference";
static const char sDataStr[] = "data";
static const char sUnknownStr[] = "unknown";
static const char sIntStr[] = "32-bit integer";
static const char sFloatStr[] = "32-bit float";
static const char sWordStr[] = "16-bit register";
static const char sLittleEndianStr[] = "(little endian)";
static const char sBigEndianStr[] = "(big endian)";
static char * progname;

#ifdef MBPOLL_GPIO_RTS
static const char sRtsPinStr[] = "RTS pin";
#endif

/* structures =============================================================== */

/* private variables ======================================================== */

static volatile sig_atomic_t g_bExitSignal = 0;

static xMbPollContext ctx = {
  // Parameters
  .eMode = DEFAULT_MODE,
  .eFunction = DEFAULT_FUNCTION,
  .eFormat = eFormatDec,
  .piSlaveAddr = NULL,
  .iSlaveCount = -1,
  .piStartRef = NULL,
  .iStartCount = -1,
  .iCount = DEFAULT_NUMOFVALUES,
  .iPollRate = DEFAULT_POLLRATE,
  .dTimeout = DEFAULT_TIMEOUT,
  .sTcpPort = DEFAULT_TCP_PORT,
  .sDevice = NULL,
  .xRtu = {
    .baud = DEFAULT_RTU_BAUDRATE,
    .dbits = DEFAULT_RTU_DATABITS,
    .sbits = DEFAULT_RTU_STOPBITS,
    .parity = DEFAULT_RTU_PARITY,
    .flow = SERIAL_FLOW_NONE
  },
  .bIsVerbose = false,
  .bIsPolling = true,
  .bIsReportSlaveID = false,
  .iRtuMode = MODBUS_RTU_RTS_NONE,
  .bIsWrite = true,
  .bIsDefaultMode = true,
  .iPduOffset = 1,
  .bWriteSingleAsMany = false,
  .bIsChipIo = false,
  .bIsBigEndian = false,
  .bIsQuiet = false,
  .bPrintHex = false,
  .bEnableMaxSlaveQuirk = false,
  .bEnableReplyToBroadcastQuirk = false,
#ifdef MBPOLL_GPIO_RTS
  .iRtsPin = -1,
#endif

  // Working variables
  .xBus = NULL,
  .pvData = NULL
};

#ifdef USE_CHIPIO
// -----------------------------------------------------------------------------
#include <chipio/serial.h>
#include <sysio/rpi.h>

/* private variables ======================================================== */
// Parameters
static int iChipIoSlaveAddr = DEFAULT_CHIPIO_SLAVEADDR;
static int iChipIoIrqPin    = DEFAULT_CHIPIO_IRQPIN;
//static bool  bIsChipIo = false;

// Working variables
static xChipIo * xChip;
static xChipIoSerial * xChipSerial;

/* constants ================================================================ */
static const char sChipIoSlaveAddrStr[] = "chipio slave address";
static const char sChipIoIrqPinStr[] = "chipio irq pin";
// additional options -i and -n for chipio
static const char * short_options = "m:a:r:c:t:1l:o:p:b:d:s:P:u0WRhVvwBqi:n:xQX";

#else /* USE_CHIPIO == 0 */
/* constants ================================================================ */
#ifdef MBPOLL_GPIO_RTS
static const char * short_options = "m:a:r:c:t:1l:o:p:b:d:s:P:u0WR::F::hVvwBqxQX";
#else
static const char * short_options = "m:a:r:c:t:1l:o:p:b:d:s:P:u0WRFhVvwBqxQX";
#endif
// -----------------------------------------------------------------------------
#endif /* USE_CHIPIO == 0 */

/* private functions ======================================================== */
static void parse_args (int argc, char **argv);
void vAllocate (xMbPollContext * ctx);
void vPrintReadValues (int iAddr, int iCount, xMbPollContext * ctx);
void vPrintConfig (const xMbPollContext * ctx);
void vPrintCommunicationSetup (const xMbPollContext * ctx);
void vReportSlaveID (const xMbPollContext * ctx);
void vHello (void);
void vVersion (void);
void vWarranty (void);
void vUsage (FILE *stream, int exit_msg);
void vCheckEnum (const char * sName, int iElmt, const int * iList, int iSize);
void vCheckIntRange (const char * sName, int i, int min, int max);
void vCheckDoubleRange (const char * sName, double d, double min, double max);
int iGetInt (const char * sName, const char * sNum, int iBase);
double dGetDouble (const char * sName, const char * sNum);
int iGetEnum (const char * sName, char * sElmt, const char ** psStrList,
              const int * iList, int iSize);
const char * sEnumToStr (int iElmt, const int * iList,
                         const char ** psStrList, int iSize);
const char * sFunctionToStr (eFunctions eFunction);
const char * sModeToStr (eModes eMode);
void vCleanup (void);
void vSigIntHandler (int sig);
static void mb_delay (unsigned long d);
static unsigned long mb_now (void);
static void vRequestFailed (int iError);
static void vDiscardLateResponse (void);
static void vSetWriteTimeout (int iNbReg);
static bool bIsBroadcastDone (int iRet);

#if defined (__unix__) || (defined (__APPLE__) && defined (__MACH__))
// Portage des fonctions Microsoft
// -----------------------------------------------------------------------------
static char *
_strlwr (char * str) {
  char * p = str;

  while (*p) {
    *p = tolower (*p);
    p++;
  }
  return str;
}
#else
// Portage des fonctions POSIX ou GNU

// -----------------------------------------------------------------------------
// posix
#define strcasecmp _stricmp

// -----------------------------------------------------------------------------
// posix
static char *
basename (char * path) {
  static char fname[_MAX_FNAME];
  _splitpath (path, NULL, NULL, fname, NULL);

  return fname;
}

// -----------------------------------------------------------------------------
// posix
static char *
strcasestr (const char *haystack, const char *needle) {
  size_t nlen = strlen (needle);
  size_t hlen = strlen (haystack) - nlen + 1;
  size_t i;

  for (i = 0; i < hlen; i++) {
    size_t j;
    for (j = 0; j < nlen; j++) {
      unsigned char c1 = haystack[i + j];
      unsigned char c2 = needle[j];
      if (toupper (c1) != toupper (c2)) {
        goto next;
      }
    }
    return (char *) haystack + i;
next:
    ;
  }
  return NULL;
}

#endif


/* main ===================================================================== */

int
main (int argc, char **argv) {
  int iRet = 0;
  int i;

  parse_args (argc, argv);

  // End of parameter value verification and context creation
  switch (ctx.eMode) {
    case eModeRtu: {
      // Allow slave address 0 when MAX_SLAVE quirk is enabled (per -Q/-X options)
      int iMinAddr = ctx.bEnableMaxSlaveQuirk ? 0 : RTU_SLAVEADDR_MIN;
      for (i = 0; i < ctx.iSlaveCount; i++) {
        vCheckIntRange (sSlaveAddrStr, ctx.piSlaveAddr[i],
                        iMinAddr, SLAVEADDR_MAX);
      }
      const char * sPort = ctx.sDevice;
#ifdef _WIN32
      char sPortName[64];
      sPort = sWindowsPortName (ctx.sDevice, sPortName, sizeof (sPortName));
#endif
      ctx.xBus = modbus_new_rtu (sPort, ctx.xRtu.baud, ctx.xRtu.parity,
                                 ctx.xRtu.dbits, ctx.xRtu.sbits);
      break;
    }

    case eModeTcp: {
      // Apply consistent quirk logic for symmetry (TCP_SLAVEADDR_MIN is already 0)
      int iMinAddr = ctx.bEnableMaxSlaveQuirk ? 0 : TCP_SLAVEADDR_MIN;
      for (i = 0; i < ctx.iSlaveCount; i++) {
        vCheckIntRange (sSlaveAddrStr, ctx.piSlaveAddr[i],
                        iMinAddr, SLAVEADDR_MAX);
      }
      ctx.xBus = modbus_new_tcp_pi (ctx.sDevice, ctx.sTcpPort);
      break;
    }

    default:
      break;
  }

  if (ctx.xBus == NULL) {

    vIoErrorExit ("Unable to create the libmodbus context");
  }
  modbus_set_debug (ctx.xBus, ctx.bIsVerbose);

  // Enable libmodbus quirks if requested
  if (ctx.bEnableMaxSlaveQuirk || ctx.bEnableReplyToBroadcastQuirk) {
    int iQuirks = 0;
    if (ctx.bEnableMaxSlaveQuirk) {
      iQuirks |= MODBUS_QUIRK_MAX_SLAVE;
    }
    if (ctx.bEnableReplyToBroadcastQuirk) {
      iQuirks |= MODBUS_QUIRK_REPLY_TO_BROADCAST;
    }
    if (modbus_enable_quirks (ctx.xBus, iQuirks) != 0) {
      vIoErrorExit ("Unable to enable quirk(s): %s", modbus_strerror (errno));
    }
  }

  if (false == ctx.bIsQuiet) {
    vHello();
  }

  if ( (ctx.iRtuMode != MODBUS_RTU_RTS_NONE) && (ctx.eMode == eModeRtu) &&
       !ctx.bIsChipIo) {

#ifdef MBPOLL_GPIO_RTS
    if (ctx.iRtsPin >= 0) {
      double t = 11 / (double) ctx.xRtu.baud / 2 * 1e6; // delay 1/2 car

      if (init_custom_rts (ctx.iRtsPin, ctx.iRtuMode == MODBUS_RTU_RTS_UP) != 0) {

        vIoErrorExit ("Unable to set GPIO RTS pin: %d", ctx.iRtsPin);
      }
      modbus_rtu_set_custom_rts (ctx.xBus, set_custom_rts);
      modbus_rtu_set_rts_delay (ctx.xBus, (int) t);
    }
#endif
    modbus_rtu_set_serial_mode (ctx.xBus, MODBUS_RTU_RS485);
    modbus_rtu_set_rts (ctx.xBus, ctx.iRtuMode);
  }

  // TCP uses the response timeout for the connection handshake as well.
  uint32_t  sec, usec;
#ifdef DEBUG

  modbus_get_byte_timeout (ctx.xBus, &sec, &usec);
  PDEBUG ("Get byte timeout: %d s, %d us\n", sec, usec);
#endif
  sec = (uint32_t) ctx.dTimeout;
  usec = (uint32_t) ( (ctx.dTimeout - sec) * 1E6);
  modbus_set_response_timeout (ctx.xBus, sec, usec);
  PDEBUG ("Set response timeout to %"PRIu32" sec, %"PRIu32" us\n", sec, usec);


  // Connection au bus
  errno = 0;
  if (modbus_connect (ctx.xBus) == -1) {
    int iError = errno;
#ifdef _WIN32
    // Before any other call, which could replace the error of Windows
    DWORD ulError = GetLastError();
    if ( (iError == 0) && (ctx.eMode == eModeRtu)) {
      // libmodbus does not set errno when it cannot open a serial port of Windows
      iError = iWindowsPortErrno (ulError);
    }
#endif

    if (false == ctx.bIsQuiet) {
      // The settings, default values included, help to find the reason
      vPrintCommunicationSetup (&ctx);
      fflush (stdout);
    }
    modbus_free (ctx.xBus);
    vIoErrorExit ("Connection failed: %s", modbus_strerror (iError));
  }


  /*
   * Prevents the slave from interpreting the 40us pulse created by the driver
   * when opening the port as a start bit.
   */
  if (ctx.eMode == eModeRtu) {

    /*
     * A USB adapter also gives, up to 16 ms after the opening, bytes that it saw
     * on the line while the port was closed. They would be taken for the start of
     * the first response: Invalid CRC.
     */
    mb_delay (30);
    modbus_flush (ctx.xBus);
  }
  else {

    mb_delay (20);
  }

  // vSigIntHandler() intercepte le CTRL+C
  signal (SIGINT, vSigIntHandler);

  if (ctx.bIsReportSlaveID) {

    vReportSlaveID (&ctx);
  }
  else {
    int iNbReg, iStartReg;
    // Affichage complet de la configuration
    if (false == ctx.bIsQuiet) {
      vPrintConfig (&ctx);
    }

    // int32 et float utilisent 2 registres 16 bits
    iNbReg = ( (ctx.eFormat == eFormatInt) || (ctx.eFormat == eFormatFloat)) ?
             ctx.iCount * 2 : ctx.iCount;

    // Start of polling loop
    do {
      if (g_bExitSignal) {
        break;
      }

      if (ctx.bIsWrite) {

        // libmodbus uses PDU addresses!
        iStartReg = ctx.piStartRef[0] - ctx.iPduOffset;

        iRet = modbus_set_slave (ctx.xBus, ctx.piSlaveAddr[0]);
        if (iRet != 0) {
          vIoErrorExit ("Setting slave address failed: %s",
                        modbus_strerror (errno));
        }
        ctx.iTxCount++;
        vSetWriteTimeout (iNbReg);

        // Write ------------------------------------------------------------
        switch (ctx.eFunction) {

          case eFuncCoil:
            if (iNbReg == 1) {

              // Write single bit
              iRet = modbus_write_bit (ctx.xBus, iStartReg,
                                       DUINT8 (ctx.pvData, 0));
            }
            else {

              iRet = modbus_write_bits (ctx.xBus, iStartReg, iNbReg,
                                        ctx.pvData);
            }
            break;

          case eFuncHoldingReg:
            if (iNbReg == 1 && (!ctx.bWriteSingleAsMany)) {

              // Write single register
              iRet = modbus_write_register (ctx.xBus, iStartReg,
                                            DUINT16 (ctx.pvData, 0));
            }
            else {

              iRet =  modbus_write_registers (ctx.xBus, iStartReg, iNbReg,
                                              ctx.pvData);
            }
            break;

          default: // Impossible, value has been verified, prevents gcc warning
            break;
        }
        if (iRet == iNbReg || bIsBroadcastDone (iRet)) {

          ctx.iRxCount++;
          printf ("Written %d references.\n", ctx.iCount);
        }
        else {
          if (!g_bExitSignal) {
            ctx.iErrorCount++;
            fprintf (stderr, "Write %s failed: %s\n",
                     sFunctionToStr (ctx.eFunction), modbus_strerror (errno));
          }
        }
        // End write --------------------------------------------------------
      }
      else {
        int i;

        // Read -------------------------------------------------------------
        for (i = 0; i < ctx.iSlaveCount; i++) {
          if (g_bExitSignal) {
            break;
          }

          if (modbus_get_slave (ctx.xBus) != ctx.piSlaveAddr[i]) {
            iRet = modbus_set_slave (ctx.xBus, ctx.piSlaveAddr[i]);
            if (iRet != 0) {
              vIoErrorExit ("Setting slave address failed: %s",
                            modbus_strerror (errno));
            }
          }
          ctx.iTxCount++;

          printf ("-- Polling slave %d...", ctx.piSlaveAddr[i]);
          if (ctx.bIsPolling) {

            printf (" Ctrl-C to stop)\n");
          }
          else {

            putchar ('\n');
          }

          // Optimized batch reading
          // Buffer size: Max 2000 bits (2000 bytes) or 125 regs (250 bytes)
          // Using uint16_t array for alignment (2048 bytes total)
          uint16_t batch_buffer[1024];
          void *original_pvData = ctx.pvData;
          int j = 0;

          while (j < ctx.iStartCount) {
            if (g_bExitSignal) {
              break;
            }

            int k;
            int start_addr = ctx.piStartRef[j];
            int unit_size_regs = iNbReg;
            int max_count;
            bool is_bits = (ctx.eFunction == eFuncCoil || ctx.eFunction == eFuncDiscreteInput);

            if (is_bits) {
              max_count = 2000; // Max bits per request
            }
            else {
              max_count = 125; // Max registers per request
            }

            // Identify contiguous batch
            // Check for potential overflow before arithmetic
            if (start_addr > INT_MAX - unit_size_regs) {
              vSyntaxErrorExit ("Start reference %d too large for batch calculation", start_addr);
            }
            int expected_next_addr = start_addr + unit_size_regs;
            k = j + 1;
            while (k < ctx.iStartCount) {
              int next_addr = ctx.piStartRef[k];
              // Strict contiguity check (no gaps)
              if (next_addr != expected_next_addr) {
                break;
              }
              // Check for overflow before max count calculation
              if (next_addr > INT_MAX - unit_size_regs) {
                break; // Avoid overflow, stop batch here
              }
              // Check max count limit
              if ((next_addr + unit_size_regs - start_addr) > max_count) {
                break;
              }
              // Check for overflow before next iteration
              if (next_addr > INT_MAX - unit_size_regs) {
                break;
              }
              expected_next_addr = next_addr + unit_size_regs;
              k++;
            }

            // Perform batched read
            // Number of Modbus units (bits or registers) to read
            // Safe: k >= 1, and we've checked for overflow above
            int read_qty = ctx.piStartRef[k - 1] + unit_size_regs - start_addr;

            // Validate read_qty is within expected bounds
            if (read_qty <= 0 || read_qty > max_count) {
              vIoErrorExit ("Internal error: calculated read quantity %d out of bounds [1, %d]",
                            read_qty, max_count);
            }
            iStartReg = start_addr - ctx.iPduOffset;
            vDiscardLateResponse ();

            switch (ctx.eFunction) {
              case eFuncDiscreteInput:
                iRet = modbus_read_input_bits (ctx.xBus, iStartReg, read_qty,
                                               (uint8_t *) batch_buffer);
                break;

              case eFuncCoil:
                iRet = modbus_read_bits (ctx.xBus, iStartReg, read_qty,
                                         (uint8_t *) batch_buffer);
                break;

              case eFuncInputReg:
                iRet = modbus_read_input_registers (ctx.xBus, iStartReg, read_qty,
                                                    batch_buffer);
                break;

              case eFuncHoldingReg:
                iRet = modbus_read_registers (ctx.xBus, iStartReg, read_qty,
                                              batch_buffer);
                break;

              default:
                iRet = -1;
                break;
            }

            if (iRet == read_qty) {
              ctx.iRxCount++;
              // Iterate and print individual values
              int m;
              for (m = j; m < k; m++) {
                int offset_units = ctx.piStartRef[m] - start_addr;
                // Validate offset is within buffer bounds
                if (offset_units < 0 || offset_units >= read_qty) {
                  vIoErrorExit ("Internal error: batch offset %d out of bounds [0, %d)",
                                offset_units, read_qty);
                }
                if (is_bits) {
                  ctx.pvData = ((uint8_t *) batch_buffer) + offset_units;
                }
                else {
                  ctx.pvData = batch_buffer + offset_units;
                }
                vPrintReadValues (ctx.piStartRef[m], ctx.iCount, &ctx);
              }
              // After printing all register values for this poll.
              fflush (stdout);
            }
            else {
              // On failure, we report error.
              // Note: This fails the whole batch.
              // We could fallback to single reads, but for now we report error.
              const int iError = errno;
              vRequestFailed (iError);
              if (!g_bExitSignal) {
                ctx.iErrorCount++;
                fprintf (stderr, "Read %s failed: %s\n",
                         sFunctionToStr (ctx.eFunction),
                         modbus_strerror (iError));
                fflush (stderr);
              }
            }
            // Advance
            j = k;
          }
          ctx.pvData = original_pvData;

          if (ctx.bIsPolling && !g_bExitSignal) {

            mb_delay (ctx.iPollRate);
          }
        }
        // End read ---------------------------------------------------------
      }
    }
    while (ctx.bIsPolling && !g_bExitSignal);
  }

  vCleanup ();
  return (ctx.iErrorCount == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}


/* private functions ======================================================== */

// -----------------------------------------------------------------------------
void
vPrintReadValues (int iAddr, int iCount, xMbPollContext * ctx) {
  char sFloat[32];
  int i;
  for (i = 0; i < iCount; i++) {

    // Print address in hex or decimal format
    // Using separate printf calls to avoid UB from %X with signed int
    if (ctx->bPrintHex) {
      printf ("[0x%04X]: \t", (unsigned int)iAddr);
    } else {
      printf ("[%d]: \t", iAddr);
    }

    switch (ctx->eFormat) {

      case eFormatBin:
        printf ("%c", (DUINT8 (ctx->pvData, i) != FALSE) ? '1' : '0');
        iAddr++;
        break;

      case eFormatDec: {
        uint16_t v = DUINT16 (ctx->pvData, i);
        if (v & 0x8000) {

          printf ("%u (%d)", v, (int) (int16_t) v);
        }
        else {

          printf ("%u", v);
        }
        iAddr++;

      }
      break;

      case eFormatInt16:
        printf ("%d", (int) (int16_t) (DUINT16 (ctx->pvData, i)));
        iAddr++;
        break;

      case eFormatHex:
        printf ("0x%04X", DUINT16 (ctx->pvData, i));
        iAddr++;
        break;

      case eFormatString:
        printf ("%c%c", (char) ((int) (DUINT16 (ctx->pvData, i) / 256)), (char) (DUINT16 (ctx->pvData, i) % 256));
        iAddr++;
        break;

      case eFormatInt:
        printf ("%d", lGetLong (PREGS32 (ctx->pvData, i), ctx->bIsBigEndian));
        iAddr += 2;
        break;

      case eFormatFloat:
        printf ("%s", sFloatToStr (fGetFloat (PREGS32 (ctx->pvData, i), ctx->bIsBigEndian),
                                   sFloat, sizeof (sFloat)));
        iAddr += 2;
        break;

      default:  // Impossible normalement
        break;
    }
    putchar ('\n');
  }
}

// -----------------------------------------------------------------------------
void
vReportSlaveID (const xMbPollContext * ctx) {
  uint8_t ucReport[256];
  int iRet;

  iRet = modbus_set_slave (ctx->xBus, ctx->piSlaveAddr[0]);
  if (iRet != 0) {
    vIoErrorExit ("Setting slave address failed: %s",
                  modbus_strerror (errno));
  }
  // Display configuration
  printf ("Protocol configuration: ModBus %s\n", sModeList[ctx->eMode]);
  printf ("Slave configuration...: address = %d, report slave id\n",
          ctx->piSlaveAddr[0]);

  vPrintCommunicationSetup (ctx);

  iRet = modbus_report_slave_id (ctx->xBus, 256, ucReport);

  if (iRet < 0) {

    fprintf (stderr, "Report slave ID failed(%d): %s\n", iRet,
             modbus_strerror (errno));
  }
  else {

    if (iRet > 1) {
      int iLen = iRet - 2;

      printf (
        "Length: %d\n"
        "Id    : 0x%02X\n"
        "Status: %s\n"
        , iRet
        , ucReport[0]
        , (ucReport[1]) ? "On" : "Off"
      );

      if (iLen > 0) {
        int i;
        printf ("Data  : ");
        for (i = 2; i < (iLen + 2); i++) {

          if (isprint (ucReport[i])) {

            putchar (ucReport[i]);
          }
          else {

            printf ("\\%02X", ucReport[i]);
          }
        }
        putchar ('\n');
      }
    }
    else {

      fprintf (stderr, "no data available\n");
    }
  }
}

// -----------------------------------------------------------------------------
void
vPrintCommunicationSetup (const xMbPollContext * ctx) {

  if (ctx->eMode == eModeRtu) {
#ifndef USE_CHIPIO
// -----------------------------------------------------------------------------
    const char sAddStr[] = "";
#else /* USE_CHIPIO defined */
// -----------------------------------------------------------------------------
    const char * sAddStr;
    if (ctx->bIsChipIo) {
      sAddStr = " via ChipIo serial port";
    }
    else {

      sAddStr = "";
    }
// -----------------------------------------------------------------------------
#endif /* USE_CHIPIO defined */

    printf ("Communication.........: %s%s, %s\n"
            "                        t/o %.2f s, poll rate %d ms\n"
            , ctx->sDevice
            , sAddStr
            , sSerialAttrToStr (&ctx->xRtu)
            , ctx->dTimeout
            , ctx->iPollRate);
  }
  else {

    printf ("Communication.........: %s, port %s, t/o %.2f s, poll rate %d ms\n"
            , ctx->sDevice
            , ctx->sTcpPort
            , ctx->dTimeout
            , ctx->iPollRate);
  }
}

// -----------------------------------------------------------------------------
void
vPrintConfig (const xMbPollContext * ctx) {

  // Affichage de la configuration
  printf ("Protocol configuration: ModBus %s\n", sModeList[ctx->eMode]);
  printf ("Slave configuration...: address = ");
  vPrintIntList (ctx->piSlaveAddr, ctx->iSlaveCount);
  if (ctx->iStartCount > 1) {
    printf ("\n                        start reference = ");
    vPrintIntList (ctx->piStartRef, ctx->iStartCount);
    printf ("\n");
  }
  else {
    printf ("\n                        start reference = %d, count = %d\n",
            ctx->piStartRef[0], ctx->iCount);
  }
  vPrintCommunicationSetup (ctx);
  printf ("Data type.............: ");
  switch (ctx->eFunction) {

    case eFuncDiscreteInput:
      printf ("discrete input\n");
      break;

    case eFuncCoil:
      printf ("discrete output (coil)\n");
      break;

    case eFuncInputReg:
      if (ctx->eFormat == eFormatInt) {
        printf ("%s %s", sIntStr, ctx->bIsBigEndian ? sBigEndianStr : sLittleEndianStr);
      }
      else if (ctx->eFormat == eFormatFloat) {
        printf ("%s %s", sFloatStr, ctx->bIsBigEndian ? sBigEndianStr : sLittleEndianStr);
      }
      else {
        printf ("%s", sWordStr);
      }
      printf (", input register table\n");
      break;

    case eFuncHoldingReg:
      if (ctx->eFormat == eFormatInt) {
        printf ("%s %s", sIntStr, ctx->bIsBigEndian ? sBigEndianStr : sLittleEndianStr);
      }
      else if (ctx->eFormat == eFormatFloat) {
        printf ("%s %s", sFloatStr, ctx->bIsBigEndian ? sBigEndianStr : sLittleEndianStr);
      }
      else {
        printf ("%s", sWordStr);
      }
      printf (", output (holding) register table\n");
      break;

    default: // Impossible, value has been verified, prevents gcc warning
      break;
  }
  putchar ('\n');
}

// -----------------------------------------------------------------------------
// Memory allocation for data to write or read
// Includes overflow protection for size calculations
void
vAllocate (xMbPollContext * ctx) {

  size_t ulDataSize = ctx->iCount;
  switch (ctx->eFunction) {

    case eFuncCoil:
    case eFuncDiscreteInput:
      // 1 bit is stored in one byte
      break;

    case eFuncInputReg:
    case eFuncHoldingReg:
      if ( (ctx->eFormat == eFormatInt) || (ctx->eFormat == eFormatFloat)) {
        // 32-bit registers: check for overflow before multiplication
        if (ulDataSize > SIZE_MAX / 4) {
          vIoErrorExit ("Data buffer size overflow (count=%zu, multiplier=4)", ulDataSize);
        }
        ulDataSize *= 4;
      }
      else {
        // 16-bit registers: check for overflow before multiplication
        if (ulDataSize > SIZE_MAX / 2) {
          vIoErrorExit ("Data buffer size overflow (count=%zu, multiplier=2)", ulDataSize);
        }
        ulDataSize *= 2;
      }
      break;

    default: // Impossible, value has been verified, prevents gcc warning
      break;
  }
  ctx->pvData = calloc (1, ulDataSize);
  if (ctx->pvData == NULL) {
    vIoErrorExit ("Memory allocation failed for data buffer");
  }
}

// -----------------------------------------------------------------------------
void
vCleanup (void) {

  if ( (ctx.bIsPolling) && (!ctx.bIsWrite)) {

    printf ("--- %s poll statistics ---\n"
            "%d frames transmitted, %d received, %d errors, %.1f%% frame loss\n",
            ctx.sDevice,
            ctx.iTxCount,
            ctx.iRxCount,
            ctx.iErrorCount,
            (double) (ctx.iTxCount - ctx.iRxCount) * 100.0 /
            (double) ctx.iTxCount);
  }

  free (ctx.pvData);
  free (ctx.piSlaveAddr);
  free (ctx.piStartRef);
  // NULL check for modbus context - modbus_close/free don't handle NULL
  if (ctx.xBus != NULL) {
    modbus_close (ctx.xBus);
    modbus_free (ctx.xBus);
  }
  vChipIoClose(&ctx);

  if (g_bExitSignal == SIGINT) {
    printf ("\neverything was closed.\nHave a nice day !\n");
  }
  else {
    putchar ('\n');
  }
  fflush (stdout);
}

// -----------------------------------------------------------------------------
void
vSigIntHandler (int sig) {
  g_bExitSignal = sig;
}

// -----------------------------------------------------------------------------
void
vFailureExit (bool bHelp, const char *format, ...) {
  va_list va;

  va_start (va, format);
  fprintf (stderr, "%s: ", progname);
  vfprintf (stderr, format, va);
  if (bHelp) {
    fprintf (stderr, " ! Try -h for help.\n");
  }
  else {
    fprintf (stderr, ".\n");
  }
  va_end (va);
  fflush (stderr);
  free (ctx.pvData);
  free (ctx.piSlaveAddr);
  free (ctx.piStartRef);
  exit (EXIT_FAILURE);
}

// -----------------------------------------------------------------------------
void
vVersion (void)  {
  printf ("%s\n", VERSION_SHORT);
  exit (EXIT_SUCCESS);
}

// -----------------------------------------------------------------------------
void
vWarranty (void) {
  printf (
    "Copyright (c) 2015-2025 %s, All rights reserved.\n\n"

    " mbpoll is free software: you can redistribute it and/or modify\n"
    " it under the terms of the GNU General Public License as published by\n"
    " the Free Software Foundation, either version 3 of the License, or\n"
    " (at your option) any later version.\n\n"

    " mbpoll is distributed in the hope that it will be useful,\n"
    " but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
    " MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n"
    " GNU General Public License for more details.\n\n"

    " You should have received a copy of the GNU General Public License\n"
    " along with mbpoll. If not, see <http://www.gnu.org/licenses/>.\n",
    AUTHORS);
  exit (EXIT_SUCCESS);
}

// -----------------------------------------------------------------------------
void
vHello (void) {
  printf ("mbpoll %s - ModBus(R) Master Simulator\n",
          VERSION_SHORT);
  printf ("Copyright (c) 2015-2025 %s, %s\n", AUTHORS, WEBSITE);
  printf ("This program comes with ABSOLUTELY NO WARRANTY.\n");
  printf ("This is free software, and you are welcome to redistribute it\n");
  printf ("under certain conditions; type 'mbpoll -w' for details.\n\n");
}

// -----------------------------------------------------------------------------
void
vUsage (FILE * stream, int exit_msg) {
  char * sMyName =  basename (progname);
  fprintf (stream,
           "usage : %s [ options ] device|host [ writevalues... ] [ options ]\n\n"
           , sMyName);

  fprintf (stream,
          //-----------------------------------------------------------------------------
           "ModBus(R) Master Simulator.\n"
           " Allows to read and write in ModBus slave registers connected by\n"
           " serial (RTU only) or TCP.\n\n"

           "Arguments :\n"
           "  device        Serial port when using ModBus RTU protocol\n"
           "                  COM1, COM2 ...              on Windows\n"
           "                  /dev/ttyS0, /dev/ttyS1 ...  on Linux\n"
           "                  /dev/ser1, /dev/ser2 ...    on QNX\n"
#ifdef USE_CHIPIO
// -----------------------------------------------------------------------------
           "                I2c bus when using ModBus RTU via ChipIo serial port\n"
           "                  /dev/i2c-0, /dev/i2c-1 ...  on Linux\n"
// -----------------------------------------------------------------------------
#endif /* USE_CHIPIO defined */
           "  host          Host name or dotted IP address when using ModBus/TCP protocol\n"
           "  writevalues   List of values to be written, from the reference given by -r.\n"
//          01234567890123456789012345678901234567890123456789012345678901234567890123456789
           "                If none specified (default) %s reads data.\n"
           "                If negative numbers are provided, it will precede the list of\n"
           "                data to be written by two dashes ('--'). for example :\n"
           "                %s -t4:int /dev/ttyUSB0 -- 123 -1568 8974 -12\n"
           , sMyName
           , sMyName);

  fprintf (stream,
//          01234567890123456789012345678901234567890123456789012345678901234567890123456789
           "General options : \n"
           "  -m #          mode (rtu or tcp, %s is default)\n"
           "                Without -m, a name that contains com, tty or ser is a serial\n"
           "                port: give -m tcp for a host such as server1, and -m rtu for a\n"
           "                port such as /dev/cu.usbmodem1\n"
           "  -a #          Slave address (%d-%d for rtu, %d-%d for tcp, %d is default)\n"
           "                for reading, it is possible to give an address list\n"
           "                separated by commas or colons, for example :\n"
           "                -a 32,33,34,36:40 read [32,33,34,36,37,38,39,40]\n"
           "                248 to 255 need -Q, as 0 for rtu: it writes to all the slaves,\n"
           "                without any response (broadcast)\n"
           "  -r #          Start reference (%d is default)\n"
           "                for reading, it is possible to give a reference list\n"
           "                separated by commas or colons\n"
           "                The first reference is 1: -r 10 is the address 9 of the ModBus\n"
           "                protocol. If the manual of your device gives addresses that\n"
           "                start at 0, add -0\n"
           "  -c #          Number of values to read (%d-%d, %d is default)\n"
           "                %d at most for 32-bit values, ignored with a list of references\n"
           "  -u            Read the description of the type, the current status, and other\n"
           "                information specific to a remote device (RTU only)\n"
           "  -t 0          Discrete output (coil) data type (binary 0 or 1)\n"
           "  -t 1          Discrete input data type (binary 0 or 1)\n"
           "  -t 3          16-bit input register data type\n"
           "  -t 3:int16    16-bit input register data type with signed int display\n"
           "  -t 3:hex      16-bit input register data type with hex display\n"
           "  -t 3:string   16-bit input register data type with string (char) display\n"
           "  -t 3:int      32-bit integer data type in input register table\n"
#ifndef MBPOLL_FLOAT_DISABLE
           "  -t 3:float    32-bit float data type in input register table\n"
#endif
           "  -t 4          16-bit output (holding) register data type (default)\n"
           "  -t 4:int16    16-bit output (holding) register data type with signed int display\n"
           "  -t 4:hex      16-bit output (holding) register data type with hex display\n"
           "  -t 4:string   16-bit output (holding) register data type with string (char) display\n"
           "  -t 4:int      32-bit integer data type in output (holding) register table\n"
#ifndef MBPOLL_FLOAT_DISABLE
           "  -t 4:float    32-bit float data type in output (holding) register table\n"
#endif
           "  -0            First reference is 0 (PDU addressing) instead of 1\n"
           "  -W            Use function 16 (0x10) to write a single register, not 6\n"
           "  -B            Big endian word order for 32-bit integer and float\n"
           "  -1            Poll only once, otherwise every poll rate interval\n"
           "  -l #          Poll rate in ms (%d or more, %d is default)\n"
           "  -o #          Time-out in seconds (%.2f - %.2f, %.2f s is default)\n"
           "  -q            Quiet mode.  Minimum output only\n"
           "  -x            Print address (reference) in hexadecimal format\n"
           "  -Q            Enable MAX_SLAVE quirk (accept the slave addresses 0 to 255)\n"
           "  -X            Enable REPLY_TO_BROADCAST quirk (expect a response to a write\n"
           "                request to the address 0)\n"
           "Options for ModBus / TCP : \n"
           "  -p #          TCP port number (%s is default)\n"
           "Options for ModBus RTU : \n"
           "  -b #          Baudrate (%d-%d, %d is default)\n"
           "  -d #          Databits (7 or 8, %s for RTU)\n"
           "  -s #          Stopbits (1 or 2, %s is default)\n"
           "  -P #          Parity (none, even, odd, %s is default)\n"
           "                ModBus requires 2 stop bits without parity (-P none -s 2). Many\n"
           "                devices use only one: -P none alone gives 1 stop bit\n"
#ifdef MBPOLL_GPIO_RTS
           "  -R [#]        RS-485 mode (/RTS on (0) after sending, high when sending)\n"
           "                 Optional parameter for the GPIO RTS pin number, without space:\n"
           "                 piduino iNo number given by 'pido readall', not the GPIO\n"
           "                 number (GPIO4 is -R7 on a Raspberry Pi)\n"
           "  -F [#]        RS-485 mode (/RTS on (0) when sending, high after sending)\n"
           "                 Optional parameter for the GPIO RTS pin number, as for -R\n"
#else
           "  -R            RS-485 mode (/RTS on (0) after sending)\n"
           "  -F            RS-485 mode (/RTS on (0) when sending)\n"
#endif
#ifdef USE_CHIPIO
// -----------------------------------------------------------------------------
           "Options for ModBus RTU for ChipIo serial port : \n"
           "  -i #          I2c slave address (0x%02X-0x%02X, 0x%02X is default)\n"
           "  -n #          Irq pin number of GPIO (%d is default)\n"
// -----------------------------------------------------------------------------
#endif /* USE_CHIPIO defined */
           "\n"
           "  -h            Print this help summary page\n"
           "  -V            Print version and exit\n"
           "  -w            Print the warranty and exit\n"
           "  -v            Verbose mode.  Causes %s to print debugging messages about\n"
           "                its progress.  This is helpful in debugging connection...\n"
           , sModeToStr (DEFAULT_MODE)
           , RTU_SLAVEADDR_MIN
           , SLAVEADDR_MAX
           , TCP_SLAVEADDR_MIN
           , SLAVEADDR_MAX
           , DEFAULT_SLAVEADDR
           , DEFAULT_STARTREF
           , NUMOFVALUES_MIN
           , NUMOFVALUES_MAX
           , DEFAULT_NUMOFVALUES
           , NUMOFVALUES_MAX / 2
           , POLLRATE_MIN
           , DEFAULT_POLLRATE
           , TIMEOUT_MIN
           , TIMEOUT_MAX
           , DEFAULT_TIMEOUT
           , DEFAULT_TCP_PORT
           , RTU_BAUDRATE_MIN
           , RTU_BAUDRATE_MAX
           , DEFAULT_RTU_BAUDRATE
           , sSerialDataBitsToStr (DEFAULT_RTU_DATABITS)
           , sSerialStopBitsToStr (DEFAULT_RTU_STOPBITS)
           , sSerialParityToStr (DEFAULT_RTU_PARITY)
#ifdef USE_CHIPIO
// -----------------------------------------------------------------------------
           , CHIPIO_SLAVEADDR_MIN
           , CHIPIO_SLAVEADDR_MAX
           , DEFAULT_CHIPIO_SLAVEADDR
           , DEFAULT_CHIPIO_IRQPIN
// -----------------------------------------------------------------------------
#endif /* USE_CHIPIO defined */
           , sMyName);
  exit (exit_msg);
}

// -----------------------------------------------------------------------------
void
vCheckEnum (const char * sName, int iElmt, const int * iList, int iSize) {
  int i;
  for (i = 0; i < iSize; i++) {

    if (iElmt == iList[i]) {

      return;
    }
  }
  vSyntaxErrorExit ("Illegal %s: %d", sName, iElmt);
}

// -----------------------------------------------------------------------------
void
vCheckIntRange (const char * sName, int i, int min, int max) {

  if ( (i < min) || (i > max)) {

    vSyntaxErrorExit ("%s out of range (%d)", sName, i);
  }
}

// -----------------------------------------------------------------------------
void
vCheckDoubleRange (const char * sName, double d, double min, double max) {

  if ( (d < min) || (d > max)) {

    vSyntaxErrorExit ("%s out of range (%g)", sName, d);
  }
}

// -----------------------------------------------------------------------------
int
iGetEnum (const char * sName, char * sElmt, const char ** psStrList,
          const int * iList, int iSize) {
  int i;
  for (i = 0; i < iSize; i++) {

    if (strcasecmp (sElmt, psStrList[i]) == 0) {

      PDEBUG ("Set %s=%s\n", sName, _strlwr (sElmt));
      return iList[i];
    }
  }
  vSyntaxErrorExit ("Illegal %s: %s", sName, sElmt);
  return -1;
}

// -----------------------------------------------------------------------------
const char *
sEnumToStr (int iElmt, const int * iList, const char ** psStrList, int iSize) {
  int i;

  for (i = 0; i < iSize;) {
    if (iElmt == iList[i]) {
      return psStrList[i];
    }
    i++;
  }
  return sUnknownStr;
}

// -----------------------------------------------------------------------------
const char *
sModeToStr (eModes eMode) {

  return sEnumToStr (eMode, iModeList, sModeList, SIZEOF_ILIST (iModeList));
}

// -----------------------------------------------------------------------------
const char *
sFunctionToStr (eFunctions eFunction) {

  return sEnumToStr (eFunction, iFunctionList, sFunctionList,
                     SIZEOF_ILIST (iFunctionList));
}

// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
int
iGetInt (const char * name, const char * num, int base) {
  char * endptr;

  errno = 0;
  long lval = strtol (num, &endptr, base);

  if (endptr == num) {
    vSyntaxErrorExit ("Illegal %s value: %s", name, num);
  }

  // Check for strtol overflow/underflow
  if (errno == ERANGE || lval > INT_MAX || lval < INT_MIN) {
    vSyntaxErrorExit ("%s value out of range: %s", name, num);
  }

  PDEBUG ("Set %s=%d\n", name, (int)lval);
  return (int)lval;
}

// -----------------------------------------------------------------------------
double
dGetDouble (const char * name, const char * num) {
  char * endptr;

  errno = 0;
  double d = strtod (num, &endptr);

  if (endptr == num) {
    vSyntaxErrorExit ("Illegal %s value: %s", name, num);
  }

  // Check for strtod overflow/underflow
  if (errno == ERANGE || !isfinite(d)) {
    vSyntaxErrorExit ("%s value out of range: %s", name, num);
  }

  PDEBUG ("Set %s=%g\n", name, d);
  return d;
}

// -----------------------------------------------------------------------------
static void
mb_delay (unsigned long d) {

  if (d) {
#if defined (__unix__) || (defined (__APPLE__) && defined (__MACH__))
    struct timespec dt;

    dt.tv_nsec = (d % 1000UL) * 1000000UL;
    dt.tv_sec  = d / 1000UL;
    nanosleep (&dt, NULL);
#else
    Sleep (d);
#endif
  }
}

// -----------------------------------------------------------------------------
// Time in ms, only used for differences
static unsigned long
mb_now (void) {
#if defined (__unix__) || (defined (__APPLE__) && defined (__MACH__))
  struct timespec t;

  clock_gettime (CLOCK_MONOTONIC, &t);
  return (unsigned long) t.tv_sec * 1000UL + t.tv_nsec / 1000000UL;
#else
  return GetTickCount ();
#endif
}

// -----------------------------------------------------------------------------
// A slave may answer after the time-out. Without any precaution, this response is
// taken for that of the next request, and so on: each value is then printed for
// another register, without any error.

static unsigned long ulFailureTime; // when the last request failed
static unsigned long ulQuietTime;   // time given to its response, 0 if none is expected

// To be called with the error of each request that failed
static void
vRequestFailed (int iError) {

  if (iError >= EMBXILFUN && iError <= EMBXGTAR) {
    return; // exception: it is a response
  }
  ulFailureTime = mb_now ();
  // After a wrong CRC, the response is there, or about to be complete
  ulQuietTime = (iError == EMBBADCRC) ? 20 : MIN (1000, (unsigned long) (ctx.dTimeout * 1E3));
  ulQuietTime = MAX (20, ulQuietTime);
}

// To be called before each request: waits for the rest of this time, then discards
// what was received.
static void
vDiscardLateResponse (void) {

  if (ulQuietTime) {
    unsigned long ulElapsed = mb_now () - ulFailureTime;

    if (ulElapsed < ulQuietTime) {
      mb_delay (ulQuietTime - ulElapsed);
    }
    modbus_flush (ctx.xBus);
    ulQuietTime = 0;
  }
}

// -----------------------------------------------------------------------------
// The slaves of a serial line execute a write request to the address 0 (broadcast)
// without any response. With -X, one is expected.
static bool
bIsBroadcast (void) {

  return ctx.eMode == eModeRtu && ctx.bIsWrite && ctx.piSlaveAddr[0] == 0 &&
         !ctx.bEnableReplyToBroadcastQuirk;
}

// -----------------------------------------------------------------------------
// After a broadcast, only waits for the end of the transmission, then for the time
// given to the slaves to execute the request: 200 ms in the specification.
static void
vSetWriteTimeout (int iNbReg) {

  if (bIsBroadcast ()) {
    double d = (9 + 2 * iNbReg) * 11.0 / ctx.xRtu.baud + MIN (0.2, ctx.dTimeout);
    uint32_t sec = (uint32_t) d;

    modbus_set_response_timeout (ctx.xBus, sec, (uint32_t) ( (d - sec) * 1E6));
  }
}

// -----------------------------------------------------------------------------
// The request has been sent, whatever is received. Some devices respond in spite of
// the specification, with their own address or several at once: it is not an error.
static bool
bIsBroadcastDone (int iRet) {

  return iRet == -1 && bIsBroadcast () &&
         (errno == ETIMEDOUT || errno == EMBBADDATA || errno == EMBBADCRC ||
          errno == EMBBADSLAVE);
}
/* ========================================================================== */

/* -------------------------------------------------------------------------- */
static void
parse_args (int argc, char **argv) {
  int iNextOption;
  char * p;
  int i;

  progname = argv[0];

  do  {

    iNextOption = getopt (argc, argv, short_options);
    opterr = 0;
    switch (iNextOption) {

      case 'v':
        ctx.bIsVerbose = true;
        PDEBUG ("debug enabled\n");
        break;

      case 'm':
        ctx.eMode = iGetEnum (sModeStr, optarg, sModeList,
                              iModeList, SIZEOF_ILIST (iModeList));
        ctx.bIsDefaultMode = false;
        break;

      case 'a':
        ctx.piSlaveAddr = iGetIntList (sSlaveAddrStr, optarg, &ctx.iSlaveCount);
        // Verification depends on mode
        break;

      case 'r':
        ctx.piStartRef = iGetIntList (sStartRefStr, optarg, &ctx.iStartCount);
        break;

      case 'c':
        ctx.iCount = iGetInt (sNumOfValuesStr, optarg, 0);
        vCheckIntRange (sNumOfValuesStr, ctx.iCount,
                        NUMOFVALUES_MIN, NUMOFVALUES_MAX);
        ctx.bIsWrite = false;
        break;

      case 't':
        ctx.eFunction = iGetInt (sFunctionStr, optarg, 0);
        vCheckEnum (sFunctionStr, ctx.eFunction,
                    iFunctionList, SIZEOF_ILIST (iFunctionList));
        p = optarg + strcspn (optarg, ":");
        if (p == optarg || !isxdigit ( (unsigned char) p[-1]) ||
            strspn (optarg, "0123456789xXabcdefABCDEF") != (size_t) (p - optarg)) {
          vSyntaxErrorExit ("Illegal %s: %s", sFunctionStr, optarg);
        }
        if (*p) {
          ctx.eFormat = iGetEnum (sFormatStr, p + 1, sFormatList, iFormatList,
                                  SIZEOF_ILIST (iFormatList));
        }
        break;

      case 'u':
        ctx.bIsReportSlaveID = true;
        break;

      case '1':
        ctx.bIsPolling = false;
        break;

      case 'B':
        ctx.bIsBigEndian = true;
        break;

      case 'R':
        ctx.iRtuMode = MODBUS_RTU_RTS_DOWN;
#ifdef MBPOLL_GPIO_RTS
        if (optarg) {
          ctx.iRtsPin = iGetInt (sRtsPinStr, optarg, 10);
        }
#endif
        break;

      case 'F':
        ctx.iRtuMode = MODBUS_RTU_RTS_UP;
#ifdef MBPOLL_GPIO_RTS
        if (optarg) {
          ctx.iRtsPin = iGetInt (sRtsPinStr, optarg, 10);
        }
#endif
        break;

      case '0':
        ctx.iPduOffset = 0;
        break;

      case 'W':
        ctx.bWriteSingleAsMany = true;
        break;

      case 'l':
        ctx.iPollRate = iGetInt (sPollRateStr, optarg, 0);
        if (ctx.iPollRate < POLLRATE_MIN) {

          vSyntaxErrorExit ("Illegal %s: %d", sPollRateStr, ctx.iPollRate);
        }
        break;

      case 'o':
        ctx.dTimeout = dGetDouble (sTimeoutStr, optarg);
        vCheckDoubleRange (sTimeoutStr, ctx.dTimeout, TIMEOUT_MIN, TIMEOUT_MAX);
        break;

      case 'q':
        ctx.bIsQuiet = true;
        break;

      case 'x':
        ctx.bPrintHex = true;
        break;

      case 'Q':
        ctx.bEnableMaxSlaveQuirk = true;
        break;

      case 'X':
        ctx.bEnableReplyToBroadcastQuirk = true;
        break;

        // TCP -----------------------------------------------------------------
      case 'p':
        ctx.sTcpPort = optarg;
        break;

        // RTU -----------------------------------------------------------------
      case 'b':
        ctx.xRtu.baud = iGetInt (sRtuBaudrateStr, optarg, 0);
        vCheckIntRange (sRtuBaudrateStr, ctx.xRtu.baud, RTU_BAUDRATE_MIN,
                        RTU_BAUDRATE_MAX);
        break;
      case 'd':
        ctx.xRtu.dbits = iGetEnum (sRtuDatabitsStr, optarg, sDatabitsList,
                                   iDatabitsList, SIZEOF_ILIST (iDatabitsList));
        break;
      case 's':
        ctx.xRtu.sbits = iGetEnum (sRtuStopbitsStr, optarg, sStopbitsList,
                                   iStopbitsList, SIZEOF_ILIST (iStopbitsList));
        break;
      case 'P':
        ctx.xRtu.parity = iGetEnum (sRtuParityStr, optarg, sParityList,
                                    iParityList, SIZEOF_ILIST (iParityList));
        break;

#ifdef USE_CHIPIO
// -----------------------------------------------------------------------------
        // ChipIo --------------------------------------------------------------
      case 'i':
        iChipIoSlaveAddr = iGetInt (sChipIoSlaveAddrStr, optarg, 0);
        vCheckIntRange (sChipIoSlaveAddrStr, iChipIoSlaveAddr,
                        CHIPIO_SLAVEADDR_MIN, CHIPIO_SLAVEADDR_MAX);
        ctx.bIsChipIo = true;
        break;

      case 'n':
        iChipIoIrqPin = iGetInt (sChipIoIrqPinStr, optarg, 0);
        ctx.bIsChipIo = true;
        break;
// -----------------------------------------------------------------------------
#endif /* USE_CHIPIO defined */

        // Misc. ---------------------------------------------------------------
      case 'h':
        vUsage (stdout, EXIT_SUCCESS);
        break;

      case 'V':
        vVersion();
        break;

      case 'w':
        vWarranty();
        break;

      case '?': /* An invalid option has been used */
        vSyntaxErrorExit ("Unrecognized option or missing option parameter");
        break;
    }
  }
  while (iNextOption != -1);

  if (ctx.iStartCount == -1) {
    ctx.piStartRef = malloc (sizeof (int));
    if (ctx.piStartRef == NULL) {
      vIoErrorExit ("Memory allocation failed for start reference");
    }
    ctx.piStartRef[0] = DEFAULT_STARTREF;
    ctx.iStartCount = 1;
  }

  if (ctx.iPduOffset) {
    for (i = 0; i < ctx.iStartCount; i++) {
      vCheckIntRange (sStartRefStr, ctx.piStartRef[i],
                      STARTREF_MIN, STARTREF_MAX);
    }
  }
  else {
    for (i = 0; i < ctx.iStartCount; i++) {
      vCheckIntRange (sStartRefStr, ctx.piStartRef[i],
                      STARTREF_MIN - 1, STARTREF_MAX - 1);
    }
  }

  // ignore iCount > 1 if start ref list contains more then one value
  if ((ctx.iStartCount > 1) && (ctx.iCount > 1)) {
    ctx.iCount = 1;
  }

  // Coils and Discrete inputs are always binary
  if ( (ctx.eFunction == eFuncCoil) || (ctx.eFunction == eFuncDiscreteInput)) {

    ctx.eFormat = eFormatBin;
  }

  // Read serial port or host
  if (optind == argc) {

    vSyntaxErrorExit ("device or host parameter missing");
  }
  ctx.sDevice = argv[optind];

  // On macOS and BSD, getopt() stops at the device: the two dashes that precede the
  // negative values are still there
  if ( (optind + 1 < argc) && (strcmp (argv[optind + 1], "--") == 0)) {
    optind++;
  }

  if ( (strcasestr (ctx.sDevice, "com") || strcasestr (ctx.sDevice, "tty") ||
        strcasestr (ctx.sDevice, "ser")) && ctx.bIsDefaultMode) {

    // Default mode for serial port
    ctx.eMode = eModeRtu;
    PDEBUG ("Set mode to RTU for serial port\n");
  }
#ifdef USE_CHIPIO
// -----------------------------------------------------------------------------
  else if ( (strcasestr (ctx.sDevice, "i2c") && ctx.bIsDefaultMode) ||
            ctx.bIsChipIo) {

    // Ouverture de la liaison i2c vers le chipio
    xChip = xChipIoOpen (ctx.sDevice, iChipIoSlaveAddr);
    if (xChip) {
      xDin xChipIrqPin = { .num = iChipIoIrqPin, .act = true,
                           .pull = ePullOff
                         };
      // Create virtual serial port
      xChipSerial = xChipIoSerialNew (xChip, &xChipIrqPin);
      if (xChipSerial) {

        // The virtual serial port will be used by libmodbus as a normal port
        ctx.sDevice = sChipIoSerialPortName (xChipSerial);
        if (iChipIoSerialSetAttr (xChipSerial, &ctx.xRtu) != 0) {

          vIoErrorExit ("Unable to set-up serial chipio port");
        }
      }
      else {

        vIoErrorExit ("serial chipio port failure");
      }
    }
    else {

      vIoErrorExit ("chipio not found");
    }

    ctx.eMode = eModeRtu;
    ctx.bIsChipIo = true;
    PDEBUG ("Set mode to RTU for chipio serial port\n");
  }
// -----------------------------------------------------------------------------
#endif /* USE_CHIPIO defined */
  PDEBUG ("Set device=%s\n", ctx.sDevice);

  if ( (ctx.bIsReportSlaveID) && (ctx.eMode != eModeRtu)) {

    vSyntaxErrorExit ("-u is available only in RTU mode");
  }

  if (! ctx.bIsReportSlaveID) {

    // Calculate number of data to write
    int iNbToWrite = MAX (0, argc - optind - 1);
    if (iNbToWrite) {
      if (!ctx.bIsWrite) {

        // -c option provided for reading with data to write!
        vSyntaxErrorExit ("-c parameter must not be specified for writing");
      }
      ctx.bIsPolling = false;
      ctx.iCount = iNbToWrite;
      PDEBUG ("%d write data have been found\n", iNbToWrite);
    }
    else {
      ctx.bIsWrite = false;
    }

    if (!ctx.bIsWrite && ctx.iCount > NUMOFVALUES_MAX / 2 &&
        (ctx.eFormat == eFormatInt || ctx.eFormat == eFormatFloat)) {
      // Each value takes 2 registers
      vSyntaxErrorExit ("%s out of range (%d), %d at most for 32-bit values",
                        sNumOfValuesStr, ctx.iCount, NUMOFVALUES_MAX / 2);
    }

    // Allocate necessary memory
    vAllocate (&ctx);

    // Retrieve data to write from command line
    if (iNbToWrite) {
      int iValue, i = 0, arg;
      double dValue;

      for (arg = optind + 1; arg < argc; arg++, i++) {

        switch (ctx.eFunction) {

          case eFuncDiscreteInput:
          case eFuncInputReg:
            vSyntaxErrorExit ("Unable to write read-only element");
            break;

          case eFuncCoil:
            // 1 octets contient 8 coils
            iValue = iGetInt (sDataStr, argv[arg], 10);
            vCheckIntRange (sDataStr, iValue, 0, 1);
            DUINT8 (ctx.pvData, i) = (uint8_t) iValue;
            PDEBUG ("Byte[%d]=%d\n", i, DUINT8 (ctx.pvData, i));
            break;
            break;

          case eFuncHoldingReg:
            if (ctx.eFormat == eFormatInt) {
              vSetLong (PREGS32 (ctx.pvData, i), iGetInt (sDataStr, argv[arg], 10), ctx.bIsBigEndian);
              PDEBUG ("Int[%d]=%"PRId32"\n", i, lGetLong (PREGS32 (ctx.pvData, i), ctx.bIsBigEndian));
            }
            else if (ctx.eFormat == eFormatFloat) {
              dValue = dGetDouble (sDataStr, argv[arg]);
              PDEBUG ("%g,%g\n", FLT_MIN, FLT_MAX);
              vCheckDoubleRange (sDataStr, dValue, -FLT_MAX, FLT_MAX);
              vSetFloat (PREGS32 (ctx.pvData, i), (float) dValue, ctx.bIsBigEndian);
              PDEBUG ("Float[%d]=%g\n", i, fGetFloat (PREGS32 (ctx.pvData, i), ctx.bIsBigEndian));
            }
            else if (ctx.eFormat == eFormatString) {
                vSyntaxErrorExit ("You can use string format only for output");
            }
            else if (ctx.eFormat == eFormatInt16) {
              iValue = iGetInt (sDataStr, argv[arg], 0);
              vCheckIntRange (sDataStr, iValue, INT16_MIN, INT16_MAX);
              DUINT16 (ctx.pvData, i) = (uint16_t) iValue;
              PDEBUG ("Word[%d]=0x%X\n", i, DUINT16 (ctx.pvData, i));
            }
            else {
              iValue = iGetInt (sDataStr, argv[arg], 0);
              vCheckIntRange (sDataStr, iValue, 0, UINT16_MAX);
              DUINT16 (ctx.pvData, i) = (uint16_t) iValue;
              PDEBUG ("Word[%d]=0x%X\n", i, DUINT16 (ctx.pvData, i));
            }
            break;

          default: // Impossible, value has been verified, prevents gcc warning
            break;
        }
      }
    }
  }

  if ( (ctx.iSlaveCount > 1) && ( (ctx.bIsWrite) || (ctx.bIsReportSlaveID))) {
    vSyntaxErrorExit ("You can give a slave address list only for reading");
  }

  if ( (ctx.iStartCount > 1) && (ctx.bIsWrite) ) {
    vSyntaxErrorExit ("You can give a start ref list only for reading");
  }

  if (ctx.iSlaveCount == -1) {

    ctx.piSlaveAddr = malloc (sizeof (int));
    if (ctx.piSlaveAddr == NULL) {
      vIoErrorExit ("Memory allocation failed for slave address");
    }
    ctx.piSlaveAddr[0] = DEFAULT_SLAVEADDR;
    ctx.iSlaveCount = 1;
  }
}
