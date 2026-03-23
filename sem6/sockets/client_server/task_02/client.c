#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SERVER_SOCK_NAME  "./server.soc"
#define BUF_SIZE 128

int main() {
    int socket_fd, bytes;
    struct sockaddr server_addr, client_addr;
    socklen_t addrlen;
    char buf[BUF_SIZE], client_sock_name[BUF_SIZE];
    sprintf(client_sock_name, "./%d.soc", getpid());
    socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (socket_fd == -1) {
        perror("socket");
        exit(1);
    }
    client_addr.sa_family = AF_UNIX;
    strncpy(client_addr.sa_data, client_sock_name, sizeof(client_addr.sa_data));
    if (bind(socket_fd, &client_addr, sizeof(client_addr)) == -1) {
        perror("bind");
        exit(1);
    }
    server_addr.sa_family = AF_UNIX;
    strncpy(server_addr.sa_data, SERVER_SOCK_NAME, sizeof(server_addr.sa_data));
    snprintf(buf, sizeof(buf), "%d", getpid());
    printf("send PID: %s\n", buf);
    if (sendto(socket_fd, buf, strlen(buf), 0, &server_addr, sizeof(server_addr)) == -1) {
        perror("sendto");
        exit(1);
    }
    addrlen = sizeof(struct sockaddr);
    bytes = recvfrom(socket_fd, buf, sizeof(buf) - 1, 0, &server_addr, &addrlen);
    if (bytes < 0) {
        perror("recvfrom");
        exit(1);
    }
    buf[bytes] = '\0';
    printf("received time: %s\n", buf);
    close(socket_fd);
    exit(0);
}
