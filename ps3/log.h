#ifndef TEST_FIXERS_LOG_H
#define TEST_FIXERS_LOG_H

namespace tf {

void logInit(const char *pkgName, const char *title);
void logLine(const char *fmt, ...);
void logHeartbeat(const char *phase, int pageIndex, int targetFps,
                  int realFps, int totalFlips);

} // namespace tf

#endif
