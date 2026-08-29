#include <stdio.h>
#include <fcntl.h>
#include <pthread.h>

static void *reader(void *fs)
{
    char c;
    while (fscanf((FILE *)fs, "%c", &c) == 1)
        fprintf(stdout, "%c", c);
    return NULL;
}

int main(void)
{
    int fd = open("alphabet.txt", O_RDONLY);
    FILE *fs1 = fdopen(fd, "r");
    char buf1[20];
    setvbuf(fs1, buf1, _IOFBF, 20);
    FILE *fs2 = fdopen(fd, "r");
    char buf2[20];
    setvbuf(fs2, buf2, _IOFBF, 20);
    pthread_t thread;
    char c;
    if (pthread_create(&thread, NULL, reader, fs2))
    {
        perror("pthread_create");
        return 1;
    }
    while (fscanf(fs1, "%c", &c) == 1)
        fprintf(stdout, "%c", c);
    if (pthread_join(thread, NULL) != 0)
    {
        perror("pthread_join\n");
        return 1;
    }
    fclose(fs1);
    fclose(fs2);
    return 0;
}
