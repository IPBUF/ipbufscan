/*
    safe "string" functions, like Microsoft's
    Modified for Windows/MSVC compatibility
*/

#ifndef STRCPY_S
#define STRCPY_S

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

#if defined(_MSC_VER)
#pragma warning(disable: 4133 4113 4047 4996)
#endif

#undef strcpy
#define strcpy      STRCPY_FUNCTION_IS_BAD

#undef strncpy
#define strncpy     STRNCPY_FUNCTION_IS_BAD

#undef strcat
#define strcat      STRCAT_FUNCTION_IS_BAD

#undef strncat
#define strncat     STRNCAT_FUNCTION_IS_BAD

#undef sprintf
#define sprintf     SPRINTF_FUNCTION_IS_BAD

#undef vsprintf
#define vsprintf    VSPRINTF_FUNCTION_IS_BAD

#undef strtok
#define strtok      STRTOK_FUNCTION_IS_BAD

#undef gets
#define gets        GETS_FUNCTION_IS_BAD

#undef scanf
#define scanf       SCANF_FUNCTION_IS_BAD

#undef sscanf
#define sscanf      SSCANF_FUNCTION_IS_BAD

#undef itoa
#define itoa        ITOA_FUNCTION_IS_BAD

#undef strerror
#define strerror    STRERROR_FUNCTION_IS_BAD

const char *strerror_x(int x);

#if defined(_MSC_VER)

#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#define strcasecmp     _stricmp
#define memcasecmp     _memicmp

#ifndef PRIu64
#define PRIu64 "llu"
#define PRId64 "lld"
#define PRIx64 "llx"
#endif

#elif defined(__GNUC__)

#include <inttypes.h>

#define sprintf_s      snprintf
#define vsprintf_s     vsnprintf
int memcasecmp(const void *lhs, const void *rhs, int length);
typedef int errno_t;

#if !defined(WIN32)
errno_t fopen_s(FILE **fp, const char *filename, const char *mode);
errno_t strcpy_s(char *dst, size_t sizeof_dst, const char *src);
errno_t localtime_s(struct tm* _tm, const time_t *time);
errno_t gmtime_s(struct tm* _tm, const time_t *time);
#endif

#undef strerror

#else

/* Unknown compiler - just skip the warning for MSVC */
#if !defined(_MSC_VER)
#warning unknown compiler
#endif

#endif

#endif
