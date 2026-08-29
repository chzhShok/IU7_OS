#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/stat.h>
#include <pthread.h>
#include <stdint.h>

static void info(const char *tag, int i)
{
    struct stat st;
    stat("result.txt", &st);
    fprintf(stdout, "%s %d: inode=%ld size=%ld\n", tag, i, (long)st.st_ino, (long)st.st_size);
}

static void *writer(void *p)
{
    int fd = (int)(intptr_t)p;

    for (char c = 'a'; c <= 'z'; c++)
        if (c % 2 == 1)
        {
            write(fd, &c, 1);
            info("thread", 1);
        }

    return NULL;
}

int main(void)
{
    int fd1 = open("result.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    int fd2 = open("result.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    pthread_t thread;

    info("open fd", 0);
    info("open fd", 1);

    if (pthread_create(&thread, NULL, writer, (void *)(intptr_t)fd2))
    {
        perror("pthread_create");
        return 1;
    }

    for (char c = 'a'; c <= 'z'; c++)
        if (c % 2 == 0)
        {
            write(fd1, &c, 1);
            info("thread", 0);
        }

    if (pthread_join(thread, NULL) != 0)
    {
        perror("pthread_join");
        return 1;
    }

    close(fd1);
    info("close fd", 0);
    close(fd2);
    info("close fd", 1);
    return 0;
}
