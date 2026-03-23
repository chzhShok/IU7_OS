#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SOCK_NAME "./server.soc"
#define BUFF_SIZE 128

int main()
{
    int socket_fd;
    struct sockaddr server_addr;
    char buf[BUFF_SIZE];
    socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (socket_fd < 0) {
        perror("socket");
        exit(1);
    }
    server_addr.sa_family = AF_UNIX;
    strncpy(server_addr.sa_data, SOCK_NAME, sizeof(server_addr.sa_data));
    sprintf(buf, "%d", getpid());
    printf("send: %s\n", buf);
    if (sendto(socket_fd, buf, strlen(buf), 0, &server_addr, sizeof(server_addr)) == -1) {
        perror("sendto");
        exit(1);
    }
    close(socket_fd);
    exit(0);
}
