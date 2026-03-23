#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>

#define SERVER_IP "127.0.0.1"
#define PORT 8080

int main() {
    struct sockaddr_in server_addr, from_addr;
    srand(time(NULL));
    char type;
    char buf[64];

    socklen_t from_len = sizeof(from_addr);

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);

    for (int i = 0; i < 400; i++) {
        int sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockfd < 0) {
            perror("socket");
        } else if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
            perror("connect");
            close(sockfd);
        } else {
            if (i % 3 == 0)
                type = 'p';
            else
                type = 'c';

            if (send(sockfd, &type, 1, 0) == -1) {
                perror("send");
            } else {
                if (type == 'p') {
                    int bytes_received = recvfrom(sockfd, buf, sizeof(buf), 0, (struct sockaddr *)&from_addr, &from_len);
                    if (bytes_received == -1) {
                        perror("recvfrom");
                    } else if (strcmp(buf, "OK") == 0) {
                        printf("Client: Sent 'p', received : OK\n");
                    } else {
                        printf("Client: Sent 'p', received error\n");
                    }
                } else {
                    int bytes_received = recvfrom(sockfd, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&from_addr, &from_len);
                    if (bytes_received == -1) {
                        perror("recvfrom");
                    } else if (strcmp(buf, "OK") == 0) {
                        printf("Client: Sent 'c', received : OK\n");
                    } else {
                        printf("Client: Sent 'c', received error\n");
                    }
                }
            }
            usleep(500);
            close(sockfd);
        }
    }

    return 0;
}
