#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>

#define MSG_BUF 256 //max message size

struct packet {
    int dest;     /* destination node id; -2 = empty */
    int len;      /* length of text */
    char text[MSG_BUF];
};

static volatile sig_atomic_t running = 1;

ssize_t readn(int fd, void *buf, size_t n) {
    size_t left = n;
    char *p = buf;
    while (left > 0) {
        ssize_t r = read(fd, p, left);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (r == 0) return (ssize_t)(n - left); /* EOF */
        left -= r;
        p += r;
    }
    return (ssize_t)n;
}

ssize_t writen(int fd, const void *buf, size_t n) {
    size_t left = n;
    const char *p = buf;
    while (left > 0) {
        ssize_t w = write(fd, p, left);
        if (w <= 0) {
            if (w < 0 && errno == EINTR) continue;
            return -1;
        }
        left -= w;
        p += w;
    }
    return (ssize_t)n;
}

void termHandler(int signo) {
    (void)signo;
    running = 0;
}

int main(void) {
    int k;
    printf("Enter number of nodes k (>=2): ");
    if (scanf("%d", &k) != 1 || k < 2) {
        fprintf(stderr, "Invalid k. Must be integer >= 2.\n");
        return 1;
    }
    /* consume leftover newline */
    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    int (*pipes)[2] = malloc(sizeof(int[2]) * k);
    if (!pipes) { perror("malloc"); return 1; }

    int i, j;
    for (i = 0; i < k; ++i) {
        if (pipe(pipes[i]) < 0) { perror("pipe"); return 1; }
    }

    pid_t *childPids = calloc(k, sizeof(pid_t));
    if (!childPids) { perror("calloc"); return 1; }

    for (i = 1; i < k; ++i) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return 1; }
        if (pid == 0) {
            int nodeId = i;

            for (j = 0; j < k; ++j) {
                if (j == (nodeId - 1 + k) % k) {
                    close(pipes[j][1]);
                } else if (j == nodeId) {
                    close(pipes[j][0]);
                } else {
                    close(pipes[j][0]); close(pipes[j][1]);
                }
            }
            int readFd = pipes[(nodeId - 1 + k) % k][0];
            int writeFd = pipes[nodeId][1];

            signal(SIGTERM, termHandler);

            printf("Node %d created (pid=%d).\n", nodeId, getpid());

            while (running) {
                struct packet pkt;
                ssize_t r = readn(readFd, &pkt, sizeof(pkt));
                if (r <= 0) break;

                printf("Node %d: received apple. (dest=%d)\n", nodeId, pkt.dest);
                if (pkt.dest == nodeId) {
                    pkt.text[pkt.len < MSG_BUF ? pkt.len : MSG_BUF-1] = '\0';
                    printf("Node %d: *** message for me: '%s' ***\n", nodeId, pkt.text);
                    pkt.dest = -2;
                    pkt.len = 0;
                }
                if (writen(writeFd, &pkt, sizeof(pkt)) < 0) break;
                printf("Node %d: forwarded apple to node %d.\n", nodeId, (nodeId + 1) % k);
            }

            close(readFd); close(writeFd);
            printf("Node %d exiting.\n", nodeId);
            exit(0);
        }
        childPids[i] = pid;
    }

    int nodeId = 0;
    for (j = 0; j < k; ++j) {
        if (j == (nodeId - 1 + k) % k) {
            close(pipes[j][1]);
        } else if (j == nodeId) {
            close(pipes[j][0]);
        } else {
            close(pipes[j][0]); close(pipes[j][1]);
        }
    }
    int readFd = pipes[(nodeId - 1 + k) % k][0];
    int writeFd = pipes[nodeId][1];

    signal(SIGINT, termHandler);

    printf("Parent (node 0) ready.\n");

    while (running) {
        char input[MSG_BUF];
        int dest;
        printf("\nEnter destination node id (0..%d) or -1 to quit: ", k-1);
        fflush(stdout);
        if (fgets(input, sizeof(input), stdin) == NULL) break;
        if (sscanf(input, "%d", &dest) != 1) continue;
        if (dest == -1) break;
        if (dest < 0 || dest >= k) {
            printf("Invalid destination.\n");
            continue;
        }
        printf("Enter message: ");
        if (fgets(input, sizeof(input), stdin) == NULL) break;
        size_t sl = strlen(input);
        if (sl && input[sl-1] == '\n') input[sl-1] = '\0';

        struct packet pkt;
        pkt.dest = dest;
        pkt.len = (int)strlen(input);
        strncpy(pkt.text, input, MSG_BUF-1);
        pkt.text[MSG_BUF-1] = '\0';

        printf("Parent (0): sending message to node %d: '%s'\n", dest, pkt.text);
        if (writen(writeFd, &pkt, sizeof(pkt)) < 0) break;

        struct packet ret;
        ssize_t r = readn(readFd, &ret, sizeof(ret));
        if (r <= 0) break;
        printf("Parent (0): apple returned.\n");
    }

    printf("Parent: shutting down.\n");
    for (i = 1; i < k; ++i) {
        if (childPids[i] > 0) kill(childPids[i], SIGTERM);
    }
    for (i = 1; i < k; ++i) {
        if (childPids[i] > 0) waitpid(childPids[i], NULL, 0);
    }

    close(readFd); close(writeFd);
    free(pipes); free(childPids);
    return 0;
}

