#ifndef __PROCESS_H
#define __PROCESS_H

#include "ipc_impl.h"

void child_process_work(IPCContext *ctx);
void parent_process_work(IPCContext *ctx, int num_children);

#endif
