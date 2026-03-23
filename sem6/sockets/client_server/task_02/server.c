#define _GNU_SOURCE
#include <stdlib.h>
#include <sys/socket.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

#define SOCK_NAME "./server.soc"
#define BUF_SIZE 128

int flag = 1;

void handler(int sig_num) {
    printf("signal received %d\n", sig_num);
    flag = 0;
}

int main() {
    int socket_fd, bytes;
    socklen_t addrlen;
    struct sockaddr server_addr, client_addr;
    char buff[BUF_SIZE];
    struct timespec ts;
    long long ns;
    if (signal(SIGINT, handler) == SIG_ERR) {
        perror("signal");
        exit(1);
    }
    socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (socket_fd == -1) {
        perror("socket");
        exit(1);
    }
    addrlen = sizeof(struct sockaddr);
    server_addr.sa_family = AF_UNIX;
    strncpy(server_addr.sa_data, SOCK_NAME, sizeof(server_addr.sa_data));

    if (bind(socket_fd, &server_addr, sizeof(server_addr)) == -1) {
        perror("bind");
        exit(1);
    }
    while (flag) {
        addrlen = sizeof(struct sockaddr);
        bytes = recvfrom(socket_fd, buff, sizeof(buff) - 1, 0, &client_addr, &addrlen);
        if (bytes < 0) {
            perror("recvfrom");
            exit(1);
        }
        buff[bytes] = '\0';
        printf("received PID: %s\n", buff);

        if (clock_gettime(CLOCK_MONOTONIC_RAW, &ts) == -1) {
            perror("clock_gettime");
            exit(1);
        }
        ns = (long long)ts.tv_nsec + 1e9 * ts.tv_sec;
        snprintf(buff, sizeof(buff), "%lld", ns);

        if (sendto(socket_fd, buff, strlen(buff), 0, &client_addr, addrlen) == -1) {
            perror("sendto");
            exit(1);
        }
        printf("sent time: %s\n", buff);
    }
    unlink(SOCK_NAME);
    close(socket_fd);
    exit(0);
}
