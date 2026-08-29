#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/stat.h>

static void info(const char *tag)
{
    struct stat st;
    stat("result.txt", &st);
    fprintf(stdout, "%-11s inode=%ld size=%ld\n", tag, st.st_ino, st.st_size);
}

int main(void)
{
    int fd1 = open("result.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    info("open fd1:");
    int fd2 = open("result.txt", O_WRONLY | O_CREAT, 0644);
    info("open fd2:");

    for (char c = 'a'; c <= 'z'; c++)
    {
        if (c % 2)
            write(fd1, &c, 1);
        else
            write(fd2, &c, 1);
        info("write:");
    }

    close(fd1);
    info("close fd1:");
    close(fd2);
    info("close fd2:");
    return 0;
}
