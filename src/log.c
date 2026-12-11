#include "../include/log.h"
#include <stdarg.h>
#include <time.h>

typedef enum
{
  LOG_INFO,
  LOG_WARN,
  LOG_ERROR,
  LOG_TRACE,
} LogLevel;

static FILE* log_file = NULL;

void log_init(FILE* file)
{
  log_file = file;
}

static const char* log_level_str(LogLevel level)
{
  switch (level)
  {
  case LOG_INFO:
    return "INFO";
  case LOG_WARN:
    return "WARN";
  case LOG_ERROR:
    return "ERROR";
  case LOG_TRACE:
    return "TRACE";
  }
  return "UNKNOWN";
}

static void log_write(LogLevel level, const char* fmt, va_list args)
{
  if (!log_file)
  {
    return;
  }
  time_t now = time(NULL);
  struct tm* tm_ptr = localtime(&now);
  char timestamp[64];
  strftime(timestamp, sizeof timestamp, "%Y-%m-%d %H:%M:%S", tm_ptr);
  fprintf(log_file, "%s %s - ", timestamp, log_level_str(level));
  vfprintf(log_file, fmt, args);
  fprintf(log_file, "\n");
  fflush(log_file);
}

void log_info(const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_write(LOG_INFO, fmt, args);
  va_end(args);
}

void log_warn(const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_write(LOG_WARN, fmt, args);
  va_end(args);
}

void log_error(const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_write(LOG_ERROR, fmt, args);
  va_end(args);
}

void log_trace(const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_write(LOG_TRACE, fmt, args);
  va_end(args);
}