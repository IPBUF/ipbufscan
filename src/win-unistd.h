/*
 * Windows compatibility header
 * Provides empty definitions for POSIX functions that don't exist on Windows
 */

#ifndef _WIN_UNISTD_H
#define _WIN_UNISTD_H

#ifdef _WIN32

/* Sleep function - use Sleep() from Windows.h */
#define sleep(x) Sleep((x) * 1000)

/* usleep - Windows doesn't have this, use Sleep with milliseconds */
#ifndef usleep
#define usleep(x) Sleep((x) / 1000)
#endif

/* getpid is already in Windows */
#include <process.h>

/* access function is _access on Windows */
#include <io.h>
#ifndef F_OK
#define F_OK 0
#endif
#ifndef X_OK
#define X_OK 1
#endif
#ifndef W_OK
#define W_OK 2
#endif
#ifndef R_OK
#define R_OK 4
#endif

/* ssize_t - Windows uses SSIZE_T */
#include <BaseTsd.h>
typedef SSIZE_T ssize_t;

/* Close on *nix vs _close on Windows */
#ifndef close
#define close _close
#endif

#else
/* Non-Windows: just include the real unistd.h */
#include "win-unistd.h"
#endif

#endif /* _WIN_UNISTD_H */
