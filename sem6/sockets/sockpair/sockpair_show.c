#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define CHILD_COUNT 3

char *messages[] = {
    "aa", 
    "bbbb",
    "ccccccc", 
};

int main(void) {
    char buf[64];
    pid_t child_pid[CHILD_COUNT];
    int sockfd[2];
    const char *msg_child = "OK";
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockfd) == -1) {
        perror("socketpair error");
        exit(1);
    }
    for (size_t i = 0; i < CHILD_COUNT; i++) {
        if ((child_pid[i] = fork()) == -1) {
            perror("сan't fork\n");
            exit(1);
        }
        if (child_pid[i] == 0) {
            close(sockfd[1]);
            write(sockfd[0], messages[i], strlen(messages[i]) + 1);
            printf("child %d send: %s\n", getpid(), messages[i]);
            close(sockfd[1]);
            read(sockfd[0], buf, sizeof(buf) + 1);
            printf("child %d received: %s\n", getpid(), buf);
            exit(0);
        }
        close(sockfd[0]);
        read(sockfd[1], buf, sizeof(buf) + 1);
        printf("parent recieve: %s from child %d\n", buf, child_pid[i]);        
        close(sockfd[0]);
        write(sockfd[1], buf, strlen(buf) + 1);
        printf("parent send: %s\n", buf);
    }
    for (size_t i = 0; i < CHILD_COUNT; i++) {
        int status;
        waitpid(child_pid[i], &status, 0);
        if (WIFEXITED(status)) {
            printf("child %d exited with code %d\n", child_pid[i], WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("child %d received signal %d\n", child_pid[i], WTERMSIG(status));
        } else if (WIFSTOPPED(status)) {
            printf("child %d received signal %d\n", child_pid[i], WSTOPSIG(status));
        }
    }
    exit(0);
}
