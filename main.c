#include <unistd.h>
#include <assert.h>
#include <stdio.h>
#include <sys/ptrace.h>
#include <linux/ptrace.h>
#include <sys/wait.h>
#include <string.h>
#include <errno.h>

#include "syscall_names.h"

int main(int argc, char **argv)
{
    assert(argc >= 2);
    int child_pid = fork();
    assert(child_pid != -1);
    if (child_pid == 0) {
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        execvp(argv[1], &argv[1]);
    } else {
        // printf("before first wait\n");
        int status;
        wait(&status);

        ptrace(PTRACE_SETOPTIONS, child_pid, NULL, PTRACE_O_TRACESYSGOOD);
        ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL);

        for (;;)
        {
            // printf("before other wait\n");
            wait(&status);
            if (WIFEXITED(status) || WIFSIGNALED(status))
                break;
            struct ptrace_syscall_info info = {};
            memset(&info, 0, sizeof(info));
            ptrace(PTRACE_GET_SYSCALL_INFO, child_pid, (void *)sizeof(info), &info);
            ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL);
            assert(info.op == PTRACE_SYSCALL_INFO_ENTRY);
            printf(
                "> %s(%llu, %llu, %llu, %llu, %llu, %llu)",
                syscall_names[info.entry.nr],
                info.entry.args[0], info.entry.args[1], info.entry.args[2],
                info.entry.args[3], info.entry.args[4], info.entry.args[5]);

            wait(&status);
            if (WIFEXITED(status) || WIFSIGNALED(status))
                break;
            memset(&info, 0, sizeof(info));
            ptrace(PTRACE_GET_SYSCALL_INFO, child_pid, (void *)sizeof(info), &info);
            ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL);
            assert(info.op ==  PTRACE_SYSCALL_INFO_EXIT);
            printf(" = %lld", info.exit.rval);
            if (info.exit.is_error)
                printf(" (%s)", strerror(-info.exit.rval));
            putchar('\n');
        }
    }

    return 0;
}
