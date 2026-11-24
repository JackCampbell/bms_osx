/* Measurement shim for MSVC 2013: gameui/BlackMesa/BlackMesaBasePanel.cpp includes <sys/time.h>
 * and calls gettimeofday(). Avoids including <windows.h> (which defines CreateWindow macro
 * and timeval via winsock.h). Request patch win-r2-basemod-getsystemtime.patch asks
 * bms-gameui-basemod to guard this with #ifdef WIN32 / GetSystemTime. */
#pragma once
#ifndef _WIN2_COMPAT_SYS_TIME_H
#define _WIN2_COMPAT_SYS_TIME_H
struct timeval {
    long tv_sec;
    long tv_usec;
};
struct _win2_SYSTEMTIME {
    unsigned short wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};
extern "C" __declspec(dllimport) void __stdcall GetSystemTime(struct _win2_SYSTEMTIME *);
static __forceinline int gettimeofday(struct timeval *tv, void *tz)
{
    (void)tz;
    struct _win2_SYSTEMTIME st;
    GetSystemTime(&st);
    tv->tv_sec = 0;
    tv->tv_usec = (long)st.wMilliseconds * 1000L;
    return 0;
}
#endif
