#include <stdio.h>
#include <fcntl.h>

int main(void)
{
    int fd = open("alphabet.txt", O_RDONLY);
    FILE *fs1 = fdopen(fd, "r");
    char buf1[20];
    setvbuf(fs1, buf1, _IOFBF, 20);
    FILE *fs2 = fdopen(fd, "r");
    char buf2[20];
    setvbuf(fs2, buf2, _IOFBF, 20);
    int flag1 = 1, flag2 = 1;
    while (flag1 == 1 || flag2 == 1)
    {
        char c;
        flag1 = fscanf(fs1, "%c", &c);
        if (flag1 == 1)
            fprintf(stdout, "%c", c);
        flag2 = fscanf(fs2, "%c", &c);
        if (flag2 == 1)
            fprintf(stdout, "%c", c);
    }
    fprintf(stdout, "\n");
    return 0;
}
