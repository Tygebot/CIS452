#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/resource.h>

#define MAX_LINE 1024
#define MAX_ARGS 64

int main() {
    char line[MAX_LINE];
    char *args[MAX_ARGS];
    char *token;
    int argc;

    while (1) {
        printf("mysh> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            break; // EOF (Ctrl+D)
        }
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, "quit") == 0) {
            break;
        }

        //Tokenize
        argc = 0;
        token = strtok(line, " ");
        while (token != NULL && argc < MAX_ARGS - 1) {
            args[argc++] = token;
            token = strtok(NULL, " ");
        }
        args[argc] = NULL;

        if (argc == 0) {
            continue;
        }

        //Forkin time
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            continue;
        }
        else if (pid == 0) {
            //Child
            execvp(args[0], args);
            perror("exec failed");
            exit(1);
        }
        else {
            //Parent
            int status;
            struct rusage usage;

            if (wait4(pid, &status, 0, &usage) == -1) {
                perror("wait4 failed");
                continue;
            }

            //resource usage
            printf("Child PID %d finished.\n", pid);
            if (WIFEXITED(status)) {
                printf("  Exit status: %d\n", WEXITSTATUS(status));
            } else if (WIFSIGNALED(status)) {
                printf("  Killed by signal: %d\n", WTERMSIG(status));
            }

            printf("  User CPU time: %ld.%06ld sec\n",
                   usage.ru_utime.tv_sec, usage.ru_utime.tv_usec);
            printf("  Involuntary context switches: %ld\n",
                   usage.ru_nivcsw);
        }
    }

    printf("Exiting shell.\n");
    return 0;
}

