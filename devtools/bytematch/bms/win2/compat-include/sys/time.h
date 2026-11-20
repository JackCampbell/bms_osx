/* Measurement shim for MSVC 2013: gameui/BlackMesa/BlackMesaBasePanel.cpp includes <sys/time.h>
 * and calls gettimeofday(). Request patch win-r2-basemod-getsystemtime.patch asks bms-gameui-basemod
 * to guard it with #ifdef WIN32 / GetSystemTime. */
#pragma once
#ifndef _WIN2_COMPAT_SYS_TIME_H
#define _WIN2_COMPAT_SYS_TIME_H
#include <windows.h>
#ifndef _TIMEVAL_DEFINED
#define _TIMEVAL_DEFINED
struct timeval {
    long tv_sec;
    long tv_usec;
};
#endif
static __forceinline int gettimeofday(struct timeval *tv, void *tz)
{
    (void)tz;
    SYSTEMTIME st;
    GetSystemTime(&st);
    tv->tv_sec = 0;
    tv->tv_usec = (long)st.wMilliseconds * 1000L;
    return 0;
}
#endif
