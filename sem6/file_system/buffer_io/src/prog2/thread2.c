#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>

static void *reader(void *arg)
{
    int *pfd = arg;
    char c;

    while (read(*pfd, &c, 1) == 1)
        write(STDOUT_FILENO, &c, 1);

    return NULL;
}

int main(void)
{
    int fd[2] = { open("alphabet.txt", O_RDONLY), open("alphabet.txt", O_RDONLY) };
    pthread_t t[2];

    for (int i = 0; i < 2; i++) {
        if (pthread_create(&t[i], NULL, reader, &fd[i])) {
            perror("pthread_create");
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        if (pthread_join(t[i], NULL) != 0) {
            perror("pthread_join");
            return 1;
        }
    }
    close(fd[0]);
    close(fd[1]);
    return 0;
}
