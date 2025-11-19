#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

#include "ipc.h"
#include "ipc_impl.h"
#include "process.h"
#include "utils.h"

int main(int argc, char *argv[])
{
    int num_children = 0;
    for (int i = 1; i + 1 < argc; i++)
    {
        if (strcmp(argv[i], "-p") == 0)
        {
            num_children = atoi(argv[i + 1]);
            break;
        }
    }
    if (num_children <= 0 || num_children > MAX_PROCESS_ID)
        return 1;

    open_log_files();

    IPCContext ctx;
    init_ipc_context(&ctx, PARENT_ID, (local_id)(num_children + 1));
    setup_pipes(&ctx);

    for (int i = 1; i <= num_children; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            ctx.local_id = (local_id)i;
            close_unused_pipes(&ctx);
            child_process_work(&ctx);
            close_log_files();
            exit(0);
        }
        else if (pid < 0)
        {
            close_log_files();
            return 1;
        }
    }

    close_unused_pipes(&ctx);
    parent_process_work(&ctx, num_children);

    close_log_files();
    return 0;
}
