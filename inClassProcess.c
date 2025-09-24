#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main() {
    pid_t currentPID = getpid();
    printf("process ID: %d\n", currentPID);

    pid_t childProcessID = fork();
    if (childProcessID < 0) {
        perror("Fork failed");
        exit(234);
    }
    
    printf("[%d] childProcessID: [%d]\n", getpid(), childProcessID);

    if (childProcessID == 0) {
        printf("child process PID is %d. Child done running.\n", getpid());
        exit(0);
    } else {
        wait(NULL);
        printf("parent process PID is %d. Parent done running.\n", getpid());
    }
    return 0;
}

