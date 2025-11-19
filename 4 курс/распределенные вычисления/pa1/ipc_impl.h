#ifndef __IPC_IMPL_H
#define __IPC_IMPL_H

#include "ipc.h"

#define MAX_PROCESSES (MAX_PROCESS_ID + 1)

typedef struct
{
    int pipes[MAX_PROCESSES][MAX_PROCESSES][2];
    local_id local_id;
    local_id process_count;
} IPCContext;

void init_ipc_context(IPCContext *ctx, local_id id, local_id count);
void setup_pipes(IPCContext *ctx);
void close_unused_pipes(IPCContext *ctx);

#endif
