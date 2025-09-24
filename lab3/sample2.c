#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define READ 0
#define WRITE 1

int main() {
    int fd[2];
    int pipeCreationResult;
    int pid;

    char myStringOutput[] = "This a test!";
    char myStringInput[50];

    pipeCreationResult = pipe(fd);
    if (pipeCreationResult < 0) {
        perror("Failed pipe creation\n");
        exit(1);
    }
    pid = fork();
    if (pid < 0) {
        perror("Fork failed");
        exit(1);
    }

    if (pid == 0) {
        close(fd[READ]);
        write(fd[WRITE], myStringOutput, strlen(myStringOutput) + 1);
        printf("Child wrote [%s]\n", myStringOutput);

        close(fd[WRITE]);
    } else {
        close(fd[WRITE]);
        int numBytes = read(fd[READ], myStringInput, sizeof(myStringInput));
        printf("Parent received [%s] (%d bytes)\n", myStringInput, numBytes);

        close(fd[READ]);
    }

    return 0;
}

