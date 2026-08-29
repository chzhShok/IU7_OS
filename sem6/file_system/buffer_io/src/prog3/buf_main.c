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
    FILE *fs1 = fopen("result.txt", "w");
    info("fopen fs1:");
    FILE *fs2 = fopen("result.txt", "w");
    info("fopen fs2:");
    for (char c = 'a'; c <= 'z'; c++) {
        if (c % 2)
            fprintf(fs1, "%c", c);
        else
            fprintf(fs2, "%c", c);
        info("fprintf:");
    }
    fclose(fs1);
    info("fclose fs1:");
    fclose(fs2);
    info("fclose fs2:");
    return 0;
}
