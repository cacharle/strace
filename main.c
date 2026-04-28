#define _GNU_SOURCE
#include <unistd.h>
#include <assert.h>
#include <stdio.h>
#include <sys/ptrace.h>
#include <linux/ptrace.h>
#include <sys/wait.h>
#include <sys/uio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <alloca.h>

#include "syscalls.h"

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
            const struct syscall_info *sinfo = &syscalls[info.entry.nr];
            printf("> %s(", sinfo->name);
            for (int i = 0; i < sinfo->nargs; i++)
            {
                switch (sinfo->args[i])
                {
                    case ARG_NONE: break;
                    case ARG_INT: printf("%d", info.entry.args[i]); break;
                    case ARG_LONG: printf("%ld", info.entry.args[i]); break;
                    case ARG_PTR:
                        if ((void*)info.entry.args[i])
                            printf("%p", (void*)info.entry.args[i]);
                        else
                            printf("%s", "NULL");
                        break;
                    case ARG_BUF: {
                        size_t max_size = 32;
                        size_t size = info.entry.args[sinfo->len_arg[i]];
                        size = size <= max_size ? size : max_size;
                        char *buf = alloca(size);
                        struct iovec local[] = {
                            {.iov_base = buf, .iov_len = size}
                        };
                        struct iovec remote[] = {
                            {.iov_base = (char*)info.entry.args[i], .iov_len = size}
                        };
                        process_vm_readv(child_pid, local, 1, remote, 1, 0);
                        printf("\"");
                        for (int j = 0; j < size; j++) {
                            if (isalnum(buf[j]))
                                printf("%c", buf[j]);
                            else
                                printf("\\%d", buf[j]);
                        }
                        printf("\"");
                        if (size > max_size)
                            printf("...");
                        // printf("%p", (void*)info.entry.args[i]); break;
                        break;
                    }
                    case ARG_STR:
                        if ((char*)info.entry.args[i]) {
                            char buf[32];
                            struct iovec local[] = {
                                {.iov_base = buf, .iov_len = 32}
                            };
                            struct iovec remote[] = {
                                {.iov_base = (char*)info.entry.args[i], .iov_len = 32}
                            };
                            process_vm_readv(child_pid, local, 1, remote, 1, 0);
                            buf[31] = '\0';
                            printf("\"%s\"", buf);
                        } else
                            printf("%s", "NULL");
                        break;
                    case ARG_FD: printf("%d", info.entry.args[i]); break;
                    case ARG_SIZE: printf("%zu", (size_t)info.entry.args[i]); break;
                    case ARG_OFF: printf("%d", info.entry.args[i]); break;
                    case ARG_MODE: printf("%o", info.entry.args[i]); break;
                    case ARG_FLAGS: printf("%d", info.entry.args[i]); break;
                    case ARG_SIGNAL: printf("%d", info.entry.args[i]); break;
                    case ARG_PID: printf("%d", info.entry.args[i]); break;
                    case ARG_UID: printf("%d", info.entry.args[i]); break;
                    case ARG_GID: printf("%d", info.entry.args[i]); break;
                }
                if (i != sinfo->nargs - 1)
                    printf(", ");
            }
            printf(")");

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
