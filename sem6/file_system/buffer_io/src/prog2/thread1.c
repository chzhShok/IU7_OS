#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <stdint.h>

static void *reader(void *p)
{
    int fd = (int)(intptr_t)p;
    char c;

    while (read(fd, &c, 1) == 1)
        write(STDOUT_FILENO, &c, 1);
    return NULL;
}

int main(void)
{
    int fd1 = open("alphabet.txt", O_RDONLY);
    int fd2 = open("alphabet.txt", O_RDONLY);
    char c;
    pthread_t thread;

    if (pthread_create(&thread, NULL, reader, (void *)(intptr_t)fd2))
    {
        perror("pthread_create");
        return 1;
    }
    while (read(fd1, &c, 1) == 1)
        write(STDOUT_FILENO, &c, 1);
    if (pthread_join(thread, NULL) != 0)
    {
        perror("pthread_join");
        return 1;
    }
    close(fd1);
    close(fd2);
    return 0;
}
