#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>
#include <ctype.h>
#include <errno.h>
#include "utils.h"

#ifdef DEBUG
#define PDEBUG(fmt,...) printf("utils.c:%d: %s(): " fmt, __LINE__, __FUNCTION__, ##__VA_ARGS__)
#else
#define PDEBUG(...)
#endif

// -----------------------------------------------------------------------------
// Weak implementation of vFailureExit for standalone compilation.
// When linked with mbpoll.c, the stronger definition there takes precedence.
// This enables utils.c to be compiled and tested independently.
// -----------------------------------------------------------------------------
#ifndef SKIP_FAILURE_EXIT
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
void
vFailureExit (bool bHelp, const char *format, ...) {
  va_list va;
  va_start (va, format);
  fprintf (stderr, "utils: ");
  vfprintf (stderr, format, va);
  if (bHelp) {
    fprintf (stderr, " ! (syntax error)\n");
  }
  else {
    fprintf (stderr, ".\n");
  }
  va_end (va);
  fflush (stderr);
  exit (EXIT_FAILURE);
}
#endif

// -----------------------------------------------------------------------------
int *
iGetIntList (const char * name, const char * sList, int * iLen) {
  // 12,3,5:9,45

  int * iList = NULL;
  int i, iFirst = 0, iCount = 0;
  bool bIsLast = false;
  const char * p = sList;
  char * endptr;

  PDEBUG ("iGetIntList(%s)\n", sList);

  // Count and verify the integer list
  while (*p) {

    i = strtol (p, &endptr, 0);
    if (endptr == p) {

      vSyntaxErrorExit ("Illegal %s value: %s", name, p);
    }
    p = endptr;
    PDEBUG ("Integer found: %d\n", i);

    if (*p == ':') {

      // i is the first of a range first:last
      if (bIsLast) {
        // Cannot have 2 ':' in a row!
        vSyntaxErrorExit ("Illegal %s delimiter: '%c'", name, *p);
      }
      PDEBUG ("Is First\n");
      iFirst = i;
      bIsLast = true;
    }
    else if ( (*p == ',') || (*p == 0)) {

      if (bIsLast) {
        int iRange, iLast;

        // i is the last of a range first:last
        iLast = MAX (iFirst, i);
        iFirst = MIN (iFirst, i);
        iRange = iLast - iFirst + 1;
        PDEBUG ("Is Last, add %d items\n", iRange);
        iCount += iRange;
        bIsLast = false;
      }
      else {

        iCount++;
      }
    }
    else {

      vSyntaxErrorExit ("Illegal %s delimiter: '%c'", name, *p);
    }

    if (*p) {

      p++; // Skip the delimiter
    }
    PDEBUG ("iCount=%d\n", iCount);
  }

  if (iCount > 0) {
    int iIndex = 0;

    // Allocation
    if ((size_t)iCount > SIZE_MAX / sizeof(int)) {
      vIoErrorExit ("Memory allocation size overflow for %s list", name);
    }
    iList = calloc (iCount, sizeof (int));
    if (iList == NULL) {
      vIoErrorExit ("Memory allocation failed for %s list", name);
    }

    // Assignment
    p = sList;
    while (*p) {

      i = strtol (p, &endptr, 0);
      p = endptr;

      if (*p == ':') {

        // i is the first of a range first:last
        iFirst = i;
        bIsLast = true;
      }
      else if ( (*p == ',') || (*p == 0)) {

        if (bIsLast) {

          // i is the last of a range first:last
          int iLast = MAX (iFirst, i);
          iFirst = MIN (iFirst, i);

          for (i = iFirst; i <= iLast; i++) {

            iList[iIndex++] = i;
          }
          bIsLast = false;
        }
        else {

          iList[iIndex++] = i;
        }
      }

      if (*p) {

        p++; // Skip the delimiter
      }
    }
#ifdef DEBUG
    // Removed dependency on ctx.bIsVerbose
    // if (ctx.bIsVerbose) {
    //   vPrintIntList (iList, iCount);
    //   putchar ('\n');
    // }
#endif
  }
  *iLen = iCount;
  return iList;
}

// -----------------------------------------------------------------------------
void
vPrintIntList (int * iList, int iLen) {
  int i;
  putchar ('[');
  for (i = 0; i < iLen; i++) {
    printf ("%d", iList[i]);
    if (i != (iLen - 1)) {
      putchar (',');
    }
    else {
      putchar (']');
    }
  }
}

// -----------------------------------------------------------------------------
int32_t
lGetLong (const uint16_t * pusRegs, bool bIsBigEndian) {
  const uint32_t ulHigh = pusRegs[bIsBigEndian ? 0 : 1];
  const uint32_t ulLow = pusRegs[bIsBigEndian ? 1 : 0];

  return (int32_t) ( (ulHigh << 16) | ulLow);
}

// -----------------------------------------------------------------------------
void
vSetLong (uint16_t * pusRegs, int32_t l, bool bIsBigEndian) {
  const uint32_t ul = (uint32_t) l;

  pusRegs[bIsBigEndian ? 0 : 1] = (uint16_t) (ul >> 16);
  pusRegs[bIsBigEndian ? 1 : 0] = (uint16_t) (ul & 0xFFFF);
}

// -----------------------------------------------------------------------------
float
fGetFloat (const uint16_t * pusRegs, bool bIsBigEndian) {
  const int32_t l = lGetLong (pusRegs, bIsBigEndian);
  float f;

  memcpy (&f, &l, sizeof (f));
  return f;
}

// -----------------------------------------------------------------------------
void
vSetFloat (uint16_t * pusRegs, float f, bool bIsBigEndian) {
  int32_t l;

  memcpy (&l, &f, sizeof (l));
  vSetLong (pusRegs, l, bIsBigEndian);
}

// -----------------------------------------------------------------------------
const char *
sFloatToStr (float f, char * sBuf, size_t size) {
  int iDigits;

  // 6 digits are often enough, 9 always are
  for (iDigits = 6; iDigits <= 9; iDigits++) {

    snprintf (sBuf, size, "%.*g", iDigits, f);
    if (strtof (sBuf, NULL) == f) {
      break;
    }
  }
  return sBuf;
}

// -----------------------------------------------------------------------------
const char *
sWindowsPortName (const char * sPort, char * sBuf, size_t size) {
  const char * p = sPort + 3;

  if (strlen (sPort) < 5 || toupper ( (unsigned char) sPort[0]) != 'C' ||
      toupper ( (unsigned char) sPort[1]) != 'O' ||
      toupper ( (unsigned char) sPort[2]) != 'M') {
    return sPort;
  }
  while (isdigit ( (unsigned char) *p)) {
    p++;
  }
  if (*p != '\0') {
    return sPort;
  }
  snprintf (sBuf, size, "\\\\.\\%s", sPort);
  return sBuf;
}

// -----------------------------------------------------------------------------
int
iWindowsPortErrno (unsigned long ulError) {
  // The numbers of winerror.h, so that this function is tested on every system
  switch (ulError) {
    case 2:   // ERROR_FILE_NOT_FOUND
    case 3:   // ERROR_PATH_NOT_FOUND
      return ENOENT;
    case 5:   // ERROR_ACCESS_DENIED, most often used by another program
    case 32:  // ERROR_SHARING_VIOLATION
      return EACCES;
    case 87:  // ERROR_INVALID_PARAMETER
      return EINVAL;
    default:
      return EIO;
  }
}
