#pragma once
// debug.h: messages for the Serial Monitor (115200 baud).
//
//   LOG_INFO("SD mounted, %d files", count);
//
// Never log passwords. Errors and warnings are always printed. Change LOG_LEVEL to see more or less.

#include <Arduino.h>

#define LOG_LEVEL_ERROR   1
#define LOG_LEVEL_WARN    2
#define LOG_LEVEL_INFO    3
#define LOG_LEVEL_DEBUG   4

#ifndef LOG_LEVEL
  #define LOG_LEVEL LOG_LEVEL_INFO
#endif

#define LOG_AT(level, mark, fmt, ...) \
    do { if (LOG_LEVEL >= (level)) Serial.printf("[" mark "] " fmt "\n", ##__VA_ARGS__); } while (0)

#define LOG_ERROR(fmt, ...) LOG_AT(LOG_LEVEL_ERROR, "ERR", fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  LOG_AT(LOG_LEVEL_WARN,  "WRN", fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)  LOG_AT(LOG_LEVEL_INFO,  "INF", fmt, ##__VA_ARGS__)
#define LOG_DEBUG(fmt, ...) LOG_AT(LOG_LEVEL_DEBUG, "DBG", fmt, ##__VA_ARGS__)
