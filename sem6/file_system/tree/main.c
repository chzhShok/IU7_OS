#define _DEFAULT_SOURCE

#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define FTW_F 1
#define FTW_D 2
#define FTW_DNR 3
#define FTW_NS 4

static char *fullpath;
static size_t pathlen;

typedef int Myfunc(const char *, int, int);

int myfunc(const char *pathname, int type, int depth)
{
    const char *name = strrchr(pathname, '/');
    name = name ? name + 1 : pathname;

    for (int i = 0; i < depth - 1; i++)
        printf("|   ");
    if (depth > 0)
        printf("|-- ");

    printf("%s\n", name);

    switch (type)
    {
        case FTW_DNR:
            fprintf(stderr, "закрыт доступ к каталогу %s\n", pathname);
            break;
        case FTW_NS:
            fprintf(stderr, "ошибка вызова функции stat для %s\n", pathname);
            break;
        default:
            break;
    }
    return 0;
}

int dopath(Myfunc *func, int depth)
{
    struct stat statbuf;
    struct dirent *dirp;
    DIR *dp;
    int ret, flag = 1;
    size_t n;

    if (lstat(fullpath, &statbuf) < 0)
        return (func(fullpath, FTW_NS, depth));
    if (S_ISDIR(statbuf.st_mode) == 0)
        return (func(fullpath, FTW_F, depth));

    if ((ret = func(fullpath, FTW_D, depth)))
        return ret;

    n = strlen(fullpath);
    if (n + NAME_MAX + 2 > pathlen) {
        pathlen *= 2;
        if ((fullpath = realloc(fullpath, pathlen)) == NULL) {
            perror("realloc");
            exit(1);
        }
    }
    fullpath[n++] = '/';
    fullpath[n] = 0;

    if ((dp = opendir(fullpath)) == NULL)
        return (func(fullpath, FTW_DNR, depth));

    if (chdir(fullpath) == -1) {
        perror("chdir");
        exit(1);
    }

    while (flag && (dirp = readdir(dp))) {
        if (strcmp(dirp->d_name, ".") && strcmp(dirp->d_name, "..")) {
            strcpy(fullpath, dirp->d_name);
            ret = dopath(func, depth + 1);
            if (ret) {
                flag = 0;
            }
        }
    }

    if (chdir("..") == -1) {
        perror("chdir");
        exit(1);
    }
    if (closedir(dp) == -1) {
        perror("closedir");
        exit(1);
    }
    return ret;
}

int myftw(char *pathname, Myfunc *func)
{
    fullpath = malloc(PATH_MAX);
    if (fullpath == NULL) {
        perror("malloc");
        exit(1);
    }
    pathlen = PATH_MAX;

    if (pathlen <= strlen(pathname)) {
        pathlen = strlen(pathname) * 2;
        if ((fullpath = realloc(fullpath, pathlen)) == NULL) {
            perror("realloc");
            exit(1);
        }
    }
    strcpy(fullpath, pathname);
    return dopath(func, 0);
}

int main(int argc, char *argv[])
{
    int ret;
    if (argc != 2) {
        fprintf(stderr, "Использование: %s <каталог>\n", argv[0]);
        exit(1);
    }

    printf("%s", argv[1]);
    ret = myftw(argv[1], myfunc);
    free(fullpath);
    exit(ret);
}
