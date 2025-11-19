#include "process.h"
#include "pa1.h"
#include "utils.h"
#include "ipc.h"
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <string.h>

void child_process_work(IPCContext *ctx)
{
    char buf[256];
    Message m;

    snprintf(buf, sizeof(buf), log_started_fmt, ctx->local_id, getpid(), getppid());
    log_event("%s", buf);
    m.s_header.s_magic = MESSAGE_MAGIC;
    m.s_header.s_type = STARTED;
    m.s_header.s_local_time = 0;
    m.s_header.s_payload_len = (uint16_t)strlen(buf);
    memcpy(m.s_payload, buf, m.s_header.s_payload_len);
    send_multicast(ctx, &m);

    for (local_id j = 1; j < ctx->process_count; j++)
    {
        if (j == ctx->local_id)
            continue;
        receive(ctx, j, &m);
    }
    log_event(log_received_all_started_fmt, ctx->local_id);

    snprintf(buf, sizeof(buf), log_done_fmt, ctx->local_id);
    log_event("%s", buf);
    m.s_header.s_magic = MESSAGE_MAGIC;
    m.s_header.s_type = DONE;
    m.s_header.s_local_time = 0;
    m.s_header.s_payload_len = (uint16_t)strlen(buf);
    memcpy(m.s_payload, buf, m.s_header.s_payload_len);
    send_multicast(ctx, &m);

    for (local_id j = 1; j < ctx->process_count; j++)
    {
        if (j == ctx->local_id)
            continue;
        receive(ctx, j, &m);
    }
    log_event(log_received_all_done_fmt, ctx->local_id);
}

void parent_process_work(IPCContext *ctx, int num_children)
{
    Message m;

    for (local_id j = 1; j <= num_children; j++)
    {
        receive(ctx, j, &m);
    }
    log_event(log_received_all_started_fmt, ctx->local_id);

    for (local_id j = 1; j <= num_children; j++)
    {
        receive(ctx, j, &m);
    }
    log_event(log_received_all_done_fmt, ctx->local_id);

    for (int i = 0; i < num_children; i++)
    {
        wait(NULL);
    }
}
