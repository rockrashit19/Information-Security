#include "utils.h"
#include "common.h"
#include <stdarg.h>

FILE *events_log_file = NULL;
FILE *pipes_log_file = NULL;

void open_log_files(void)
{
    events_log_file = fopen(events_log, "a");
    pipes_log_file = fopen(pipes_log, "a");
}

void close_log_files(void)
{
    if (events_log_file)
    {
        fclose(events_log_file);
        events_log_file = NULL;
    }
    if (pipes_log_file)
    {
        fclose(pipes_log_file);
        pipes_log_file = NULL;
    }
}

void log_event(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    if (events_log_file)
    {
        va_start(args, format);
        vfprintf(events_log_file, format, args);
        va_end(args);
        fflush(events_log_file);
    }
}
