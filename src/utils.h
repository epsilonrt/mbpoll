#ifndef _MBPOLL_UTILS_H_
#define _MBPOLL_UTILS_H_

#include <stdbool.h>

#ifndef MIN
#define MIN(a,b) (((a)<(b))?(a):(b))
#endif
#ifndef MAX
#define MAX(a,b) (((a)>(b))?(a):(b))
#endif

void vFailureExit (bool bHelp, const char *format, ...);

#define vSyntaxErrorExit(fmt,...) vFailureExit(true,fmt,##__VA_ARGS__)
#define vIoErrorExit(fmt,...) vFailureExit(false,fmt,##__VA_ARGS__)

int * iGetIntList (const char * name, const char * sList, int * iLen);
void vPrintIntList (int * iList, int iLen);

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Reads a 32-bit integer in two registers, whatever the byte order of the host.
 *
 * @param pusRegs The two registers, in the order of their addresses.
 * @param bIsBigEndian If true, the first register holds the most significant word,
 *                     otherwise the least significant one.
 * @return The 32-bit integer.
 */
int32_t lGetLong (const uint16_t * pusRegs, bool bIsBigEndian);

/**
 * @brief Writes a 32-bit integer in two registers, see lGetLong().
 */
void vSetLong (uint16_t * pusRegs, int32_t l, bool bIsBigEndian);

/**
 * @brief Reads a 32-bit float in two registers, see lGetLong().
 */
float fGetFloat (const uint16_t * pusRegs, bool bIsBigEndian);

/**
 * @brief Writes a 32-bit float in two registers, see lGetLong().
 */
void vSetFloat (uint16_t * pusRegs, float f, bool bIsBigEndian);

/**
 * @brief Writes a float with all its significant digits, and no useless one.
 *
 * @param f The float to write.
 * @param sBuf Buffer that receives the text.
 * @param size Size of the buffer, 16 is enough.
 * @return sBuf
 */
const char * sFloatToStr (float f, char * sBuf, size_t size);

/**
 * @brief Gives the name that Windows needs to open a serial port.
 *
 * Windows only opens the ports above COM9 with the prefix \\\\.\\
 *
 * @param sPort The name given by the user, COM12 for example.
 * @param sBuf Buffer that receives the name with its prefix.
 * @param size Size of the buffer.
 * @return sPort if it needs no prefix, sBuf otherwise.
 */
const char * sWindowsPortName (const char * sPort, char * sBuf, size_t size);

/**
 * @brief Gives the value of errno for a serial port that Windows cannot open.
 *
 * libmodbus does not set errno in this case: the error would be "No error".
 *
 * @param ulError The error given by GetLastError().
 * @return Value of errno, EIO if the error is not known.
 */
int iWindowsPortErrno (unsigned long ulError);

#endif /* _MBPOLL_UTILS_H_ */
