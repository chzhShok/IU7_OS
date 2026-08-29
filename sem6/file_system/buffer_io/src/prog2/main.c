#include <fcntl.h>
#include <unistd.h>

int main(void)
{
    int fd1 = open("alphabet.txt", O_RDONLY);
    int fd2 = open("alphabet.txt", O_RDONLY);
    char c;
    int flag1 = 1, flag2 = 1;
    while (flag1 == 1 || flag2 == 1)
    {
        if ((flag1 = read(fd1, &c, 1)) == 1)
            write(STDOUT_FILENO, &c, 1);
        if ((flag2 = read(fd2, &c, 1)) == 1)
            write(STDOUT_FILENO, &c, 1);
    }
    write(STDOUT_FILENO, "\n", 1);
    close(fd1);
    close(fd2);
    return 0;
}
