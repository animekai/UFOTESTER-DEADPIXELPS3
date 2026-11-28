#include "log.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

namespace tf {

static const char *LOG_PATH = "/dev_hdd0/test_fixers_ps3.log";
static char currentPkg[160] = "PKG_DESCONOCIDO";

static void timestamp(char *out, size_t n)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm tmv;
    time_t sec = (time_t)tv.tv_sec;
    localtime_r(&sec, &tmv);
    char base[64];
    strftime(base, sizeof(base), "%Y-%m-%d %H:%M:%S", &tmv);
    sprintf(out, "%s.%03d", base, (int)(tv.tv_usec / 1000));
}

void logInit(const char *pkgName, const char *title)
{
    strncpy(currentPkg, pkgName ? pkgName : "PKG_DESCONOCIDO", sizeof(currentPkg) - 1);
    currentPkg[sizeof(currentPkg) - 1] = 0;

    FILE *f = fopen(LOG_PATH, "w");
    if (!f) return;
    char ts[48];
    timestamp(ts, sizeof(ts));
    fprintf(f, "[%s] === INICIO: %s ===\n", ts, title ? title : "UFO TESTER & DEAD PIXEL PS3");
    fprintf(f, "[%s] PKG EN EJECUCION: %s\n", ts, currentPkg);
    fclose(f);
}

void logLine(const char *fmt, ...)
{
    char msg[768];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(msg, fmt, ap);
    va_end(ap);

    char ts[48];
    timestamp(ts, sizeof(ts));
    FILE *f = fopen(LOG_PATH, "a");
    if (!f) return;
    fprintf(f, "[%s] %s\n", ts, msg);
    fclose(f);
}

void logHeartbeat(const char *phase, int pageIndex, int targetFps,
                  int realFps, int totalFlips)
{
    logLine("[HEARTBEAT] fase=%s pagina=%d objetivo=%d real=%d flips=%d PKG=%s",
            phase ? phase : "?", pageIndex + 1, targetFps, realFps, totalFlips,
            currentPkg);
}

} // namespace tf
