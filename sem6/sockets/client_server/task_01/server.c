#include <stdlib.h>
#include <sys/socket.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>

#define SOCK_NAME "./server.soc"
#define BUFF_SIZE 128

int flag = 1;

void handler(int sig_num) {
    printf("signal resived %d\n", sig_num);
    flag = 0;
}

int main() {
    int socket_fd, bytes;
    socklen_t addrlen;
    struct sockaddr server_addr, client_addr;
    char buff[BUFF_SIZE];
    if (signal(SIGINT, handler) == SIG_ERR) {
        perror("signal");
        exit(1);
    }
    socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (socket_fd < 0) {
        perror("socket");
        exit(1);
    }
    addrlen = sizeof(struct sockaddr);
    server_addr.sa_family = AF_UNIX;
    strncpy(server_addr.sa_data, SOCK_NAME, sizeof(server_addr.sa_data));
    if (bind(socket_fd, &server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }
    while (flag) {
        bytes = recvfrom(socket_fd, buff, BUFF_SIZE, 0, &client_addr, &addrlen);
        if (bytes < 0) {
            perror("recvfrom");
            exit(1);
        }
        buff[bytes] = '\0';
        printf("read message: %s\n", buff);
    }
    unlink(SOCK_NAME);
    exit(0);
}
