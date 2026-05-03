#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define SERVER_PORT 8080
#define BUF_SIZE    100
#define MAX_EVENTS  120

#define SE 0
#define SF 1
#define P  -1
#define V  1

static char buffer[BUF_SIZE];

#define LOG_FILE "multiplex_server.txt"

struct sembuf start_produce = {SE, P, IPC_NOWAIT | SEM_UNDO};
struct sembuf stop_produce = {SF, V, 0};
struct sembuf start_consume = {SF, P, IPC_NOWAIT | SEM_UNDO};
struct sembuf stop_consume = {SE, V, 0};

char producer(int fd, char letter, int *i, int semfd)
{
    if (semop(semfd, &start_produce, 1) == -1) {
        if (errno == EAGAIN) {
            char err = 'e';
            if (send(fd, &err, 1, 0) < 0) {
                perror("send");
            }
        } else {
            perror("semop");
        }
        return letter;
    }
    buffer[*i] = letter;
    *i = (*i + 1) % BUF_SIZE;
    printf("[Producer] put '%c'\n", letter);
    if (letter == 'z') {
        letter = 'a';
    } else {
        letter++;
    }
    if (semop(semfd, &stop_produce, 1) == -1) {
        perror("semop\n");
        printf("errno : %d\n", errno);
        return letter;
    }
    if (send(fd, "OK", 2, 0) < 0) {
        perror("send");
        return letter;
    }
    return letter;
}

void consumer(int fd, int *j, int semfd)
{
    if (semop(semfd, &start_consume, 1) == -1) {
        if (errno == EAGAIN) {
            char err = 'e';
            if (send(fd, &err, 1, 0) < 0) {
                perror("send");
            }
        } else {
            perror("semop");
        }
        return;
    }
    char resp;
    resp = buffer[*j];
    *j = (*j + 1) % BUF_SIZE;
    if (semop(semfd, &stop_consume, 1) == -1) {
        perror("semop\n");
        printf("errno : %d\n", errno);
        return;
    }
    if (send(fd, "OK", 2, 0) < 0) {
        perror("send");
        return;
    }
    printf("[Consumer] got '%c'\n", resp);
}

char client_service(int fd, char letter, int *i, int *j, int semfd, FILE *log_file)
{
    struct timespec time_start;
    clock_gettime(CLOCK_MONOTONIC, &time_start);
    char req[2];
    ssize_t n = recv(fd, req, 1, MSG_PEEK);
    if (n <= 0) {
        perror("recv");
        close(fd);
        return letter;
    }
    char op = req[0];
    if (op == 'p') {
        if (recv(fd, req, 1, 0) != 1) {
            close(fd);
            return letter;
        }
        letter = producer(fd, letter, i, semfd);
    } else if (op == 'c') {
        if (recv(fd, req, 1, 0) != 1) {
            close(fd);
            return letter;
        }
        consumer(fd, j, semfd);
    } else {
        (void)recv(fd, req, 1, 0);
        if (send(fd, "e", 1, 0) < 0) {
            perror("send");
        }
    }
    struct timespec time_end;
    clock_gettime(CLOCK_MONOTONIC, &time_end);
    long long elapsed_ns = (time_end.tv_sec - time_start.tv_sec) * 1000000000LL + (time_end.tv_nsec - time_start.tv_nsec);
    fprintf(log_file, "%lld\n", elapsed_ns);
    fflush(log_file);
    close(fd);
    return letter;
}

int main(void)
{
    struct sockaddr_in server_addr, client_addr;
    struct epoll_event ev, events[MAX_EVENTS];
    socklen_t client_len = sizeof(client_addr);
    int opt = 1;
    int i = 0, j = 0;
    char letter = 'a';
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd == -1) {
        perror("socket");
        exit(1);
    }
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        exit(1);
    }
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);
    if (bind(listen_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind");
        exit(1);
    }
    if (listen(listen_fd, 50) == -1) {
        perror("listen");
        exit(1);
    }
    int semfd = semget(200, 2, IPC_CREAT | S_IRWXU | S_IRWXG | S_IRWXO);
    if (semfd == -1) {
        perror("semget");
        exit(1);
    }
    if (semctl(semfd, SE, SETVAL, BUF_SIZE) == -1) {
        perror("semctl");
        exit(1);
    }
    if (semctl(semfd, SF, SETVAL, 0) == -1) {
        perror("semctl");
        exit(1);
    }
    int epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        perror("epoll_create1");
        exit(1);
    }
    ev.events = EPOLLIN;
    ev.data.fd = listen_fd;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, listen_fd, &ev) == -1) {
        perror("epoll_ctl");
        exit(1);
    }
    FILE *log_file = fopen(LOG_FILE, "w");
    if (!log_file) {
        perror("fopen");
        exit(1);
    }

    for(;;) {
        int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            perror("epoll_wait");
            break;
        }
        for (int k = 0; k < nfds; k++) {
            if (events[k].data.fd == listen_fd) {
                int conn_fd = accept(listen_fd, (struct sockaddr*)&client_addr, &client_len);
                if (conn_fd == -1) {
                    perror("accept");
                    exit(1);
                }
                const int conn_flags = fcntl(conn_fd, F_GETFL, 0);
                if (conn_flags != -1) {
                    fcntl(conn_fd, F_SETFL, conn_flags | O_NONBLOCK);
                }
                ev.events = EPOLLIN | EPOLLET;
                ev.data.fd = conn_fd;
                if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, conn_fd, &ev) == -1) {
                    perror("epoll_ctl");
                    close(conn_fd);
                    exit(1);
                }
            } else {
                letter = client_service(events[k].data.fd, letter, &i, &j, semfd, log_file);
            }
        }
    }
    close(epoll_fd);
    fclose(log_file);
    if (semctl(semfd, 0, IPC_RMID) == -1) {
        perror("semctl");
        exit(1);
    }
    return 0;
}
