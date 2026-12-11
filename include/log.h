#ifndef LOG_H
#define LOG_H
#include <stdio.h>
void log_init(FILE* file);
void log_info(const char* fmt, ...);
void log_warn(const char* fmt, ...);
void log_error(const char* fmt, ...);
void log_trace(const char* fmt, ...);
#endif
