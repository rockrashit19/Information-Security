#define _GNU_SOURCE
#include "ipc.h"
#include "ipc_impl.h"
#include "utils.h"
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static int read_all(int fd, void *buf, size_t n)
{
    char *p = (char *)buf;
    size_t got = 0;
    while (got < n)
    {
        ssize_t r = read(fd, p + got, n - got);
        if (r > 0)
        {
            got += (size_t)r;
            continue;
        }
        if (r == 0)
            return -1;
        return -1;
    }
    return 0;
}

static int write_all(int fd, const void *buf, size_t n)
{
    const char *p = (const char *)buf;
    size_t written = 0;
    while (written < n)
    {
        ssize_t w = write(fd, p + written, n - written);
        if (w > 0)
        {
            written += (size_t)w;
            continue;
        }
        return -1;
    }
    return 0;
}

void init_ipc_context(IPCContext *ctx, local_id id, local_id count)
{
    ctx->local_id = id;
    ctx->process_count = count;
    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        for (int j = 0; j < MAX_PROCESSES; j++)
        {
            ctx->pipes[i][j][0] = -1;
            ctx->pipes[i][j][1] = -1;
        }
    }
}

void setup_pipes(IPCContext *ctx)
{
    for (int i = 0; i < ctx->process_count; i++)
    {
        for (int j = 0; j < ctx->process_count; j++)
        {
            if (i == j)
                continue;
            if (pipe(ctx->pipes[i][j]) < 0)
            {
                perror("pipe");
                exit(1);
            }
            if (pipes_log_file)
            {
                fprintf(pipes_log_file, "Pipe %d->%d: r=%d w=%d\n",
                        i, j, ctx->pipes[i][j][0], ctx->pipes[i][j][1]);
                fflush(pipes_log_file);
            }
        }
    }
}

void close_unused_pipes(IPCContext *ctx)
{
    for (int i = 0; i < ctx->process_count; i++)
    {
        for (int j = 0; j < ctx->process_count; j++)
        {
            if (i == j)
                continue;
            if (i == ctx->local_id)
            {
                /* self -> j: keep write end; close read end */
                if (ctx->pipes[i][j][0] != -1)
                {
                    close(ctx->pipes[i][j][0]);
                    ctx->pipes[i][j][0] = -1;
                }
            }
            else if (j == ctx->local_id)
            {
                /* i -> self: keep read end; close write end */
                if (ctx->pipes[i][j][1] != -1)
                {
                    close(ctx->pipes[i][j][1]);
                    ctx->pipes[i][j][1] = -1;
                }
            }
            else
            {
                if (ctx->pipes[i][j][0] != -1)
                {
                    close(ctx->pipes[i][j][0]);
                    ctx->pipes[i][j][0] = -1;
                }
                if (ctx->pipes[i][j][1] != -1)
                {
                    close(ctx->pipes[i][j][1]);
                    ctx->pipes[i][j][1] = -1;
                }
            }
        }
    }
    /* Special rule: parent keeps write-ends to children open; already preserved by logic above */
}

int send(void *self, local_id dst, const Message *msg)
{
    IPCContext *ctx = (IPCContext *)self;
    if (dst < 0 || dst >= ctx->process_count)
        return -1;
    int fd = ctx->pipes[ctx->local_id][dst][1];
    if (fd == -1)
        return -1;
    if (write_all(fd, &msg->s_header, sizeof(MessageHeader)) != 0)
        return -1;
    if (msg->s_header.s_payload_len > 0)
    {
        if (msg->s_header.s_payload_len > MAX_PAYLOAD_LEN)
            return -1;
        if (write_all(fd, msg->s_payload, msg->s_header.s_payload_len) != 0)
            return -1;
    }
    return 0;
}

int send_multicast(void *self, const Message *msg)
{
    IPCContext *ctx = (IPCContext *)self;
    for (local_id i = 0; i < ctx->process_count; i++)
    {
        if (i == ctx->local_id)
            continue;
        if (send(self, i, msg) != 0)
            return -1;
    }
    return 0;
}

int receive(void *self, local_id from, Message *msg)
{
    IPCContext *ctx = (IPCContext *)self;
    if (from < 0 || from >= ctx->process_count)
        return -1;
    int fd = ctx->pipes[from][ctx->local_id][0];
    if (fd == -1)
        return -1;
    if (read_all(fd, &msg->s_header, sizeof(MessageHeader)) != 0)
        return -1;
    if (msg->s_header.s_magic != MESSAGE_MAGIC)
        return -1;
    if (msg->s_header.s_payload_len > 0)
    {
        if (msg->s_header.s_payload_len > MAX_PAYLOAD_LEN)
            return -1;
        if (read_all(fd, msg->s_payload, msg->s_header.s_payload_len) != 0)
            return -1;
    }
    return 0;
}

int receive_any(void *self, Message *msg)
{
    IPCContext *ctx = (IPCContext *)self;
    for (local_id i = 0; i < ctx->process_count; i++)
    {
        if (i == ctx->local_id)
            continue;
        if (receive(self, i, msg) == 0)
            return 0;
    }
    return -1;
}
