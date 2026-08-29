#include <stdio.h>
#include <sys/stat.h>
#include <pthread.h>

static void info(const char *tag)
{
    struct stat st;
    stat("result.txt", &st);
    fprintf(stdout, "%-20s inode=%ld size=%ld\n", tag, st.st_ino, st.st_size);
}

static void *writer(void *fs)
{
    for (char c = 'b'; c <= 'z'; c += 2) {
        fprintf((FILE *)fs, "%c", c);
        info("thread 1 fprintf:");
    }
    return NULL;
}

int main(void)
{
    FILE *fs1 = fopen("result.txt", "w");
    info("fopen fs1:");
    FILE *fs2 = fopen("result.txt", "w");
    info("fopen fs2:");

    pthread_t t;
    if (pthread_create(&t, NULL, writer, fs2))
    {
        perror("pthread_create");
        return 1;
    }

    for (char c = 'a'; c <= 'z'; c += 2) {
        fprintf(fs1, "%c", c);
        info("thread 0 fprintf:");
    }

    if (pthread_join(t, NULL) != 0)
    {
        perror("pthread_join");
        return 1;
    }

    fclose(fs1);
    info("fclose fs1:");
    fclose(fs2);
    info("fclose fs2:");
    return 0;
}
