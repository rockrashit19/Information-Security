#ifndef __UTILS_H
#define __UTILS_H

#include "ipc.h"
#include <stdio.h>

extern FILE *events_log_file;
extern FILE *pipes_log_file;

void open_log_files(void);
void close_log_files(void);
void log_event(const char *format, ...);

#endif
