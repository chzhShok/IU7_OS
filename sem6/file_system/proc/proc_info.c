#define _DEFAULT_SOURCE

#include "proc_info.h"

#include <errno.h>
#include <stddef.h>

void print_cmdline(const char *proc) 
{
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/cmdline", proc);
    FILE *f = fopen(path, "r");
    if (!f) 
    {
        perror(path);
        return;
    }
    printf("cmdline: \n");
    int c;
    while ((c = fgetc(f)) != EOF) 
    {
        if (c == '\0')
            putchar('\n');
        else
            putchar(c);
    }
    printf("\n");
    fclose(f);
}

void print_fd(const char *proc) 
{
    char dir_path[PATH_LEN];
    struct dirent *dir;
    char fd_path[PATH_LEN];
    char buf[BUF_SIZE];
    snprintf(dir_path, sizeof(dir_path), "/proc/%s/fd", proc);
    DIR *d = opendir(dir_path);
    if (!d) 
    {
        perror(dir_path);
        return;
    }
    printf("fd: \n");
    while ((dir = readdir(d)) != NULL) 
    {
        if (strcmp(dir->d_name, ".") == 0 || strcmp(dir->d_name, "..") == 0)
            continue;
        snprintf(fd_path, sizeof(fd_path), "/proc/%s/fd/%s", proc, dir->d_name);        
        ssize_t len = readlink(fd_path, buf, sizeof(buf) - 1);
        if (len < 0) 
        {
            perror("failed to read link");
            continue;
        }
        buf[len] = '\0';
        printf("%s -> %s\n", dir->d_name, buf);
    }
    printf("\n");
    closedir(d);
}

void print_page(unsigned long long address, unsigned long long data, FILE *out)
{
    fprintf(out, "0x%-15llx : %-10llx %-10ld %-10ld %-10ld %-10ld\n", address, data & (((unsigned long long)1 << 55) - 1),
            (long)((data >> 55) & 1), (long)((data >> 61) & 1), (long)((data >> 62) & 1),
            (long)((data >> 63) & 1));
}

static long page_size(void)
{
    static long ps;
    if (ps == 0)
        ps = sysconf(_SC_PAGE_SIZE);
    return ps;
}

void print_pagemap(const char *proc, FILE *out)
{
    fprintf(out, "PAGEMAP\n");
    fprintf(out, "     addr         pfn    soft-dirty  file/shared  swapped     present\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/maps", proc);
    FILE *maps = fopen(path, "r");
    if (!maps)
    {
        perror(path);
        return;
    }
    snprintf(path, sizeof(path), "/proc/%s/pagemap", proc);
    int pm_fd = open(path, O_RDONLY);
    if (pm_fd < 0)
    {
        perror(path);
        fclose(maps);
        return;
    }

    long ps = page_size();
    char line[BUF_SIZE];

    while (fgets(line, sizeof(line), maps))
    {
        unsigned long start;
        unsigned long end;
        if (sscanf(line, "%lx-%lx", &start, &end) != 2)
            continue;

        for (uint64_t a = start; (unsigned long)a < end; a += (uint64_t)ps)
        {
            uint64_t data;
            uint64_t index = (a / (uint64_t)ps) * sizeof(data);
            ssize_t r = pread(pm_fd, &data, sizeof(data), (off_t)index);
            if (r != (ssize_t)sizeof(data))
                continue;
            print_page(a, data, out);
        }
    }

    fclose(maps);
    close(pm_fd);
}

void print_maps(const char *proc, FILE *out)
{
    fprintf(out, "MAPS\n");
    fprintf(out, "address                    n_pages  perms offset    dev    inode                       pathname\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/maps", proc);
    FILE *maps = fopen(path, "r");
    if (!maps)
    {
        perror(path);
        return;
    }
    char line[BUF_SIZE];
    while (fgets(line, sizeof(line), maps))
    {
        char line_copy[BUF_SIZE];
        strncpy(line_copy, line, sizeof(line_copy));
        line_copy[sizeof(line_copy) - 1] = '\0';
        char *addresses = strtok(line_copy, " ");
        if (!addresses)
        {
            fputs(line, out);
            continue;
        }
        char *perms = strtok(NULL, " ");
        char *offset = strtok(NULL, " ");
        char *dev = strtok(NULL, " ");
        char *inode = strtok(NULL, " ");
        char *pathname = strtok(NULL, "\n");
        char addr_save[BUF_SIZE];
        strncpy(addr_save, addresses, sizeof(addr_save));
        addr_save[sizeof(addr_save) - 1] = '\0';
        char *start_str = strtok(addr_save, "-");
        char *end_str = strtok(NULL, "-");
        if (start_str && end_str && perms && offset && dev && inode)
        {
            uint64_t start = strtoul(start_str, NULL, 16);
            uint64_t end = strtoul(end_str, NULL, 16);
            uint64_t n_pages = (end - start) / (uint64_t)page_size();
            fprintf(out, "%s-%s  %-7lu  %s  %s  %s  %s  %s\n", start_str, end_str, (unsigned long)n_pages, perms, offset, dev, inode, pathname ? pathname : "");
        }
        else
            fputs(line, out);
    }

    fclose(maps);
    fprintf(out, "\n");
}

void print_stat(const char *proc, FILE *out)
{
    fprintf(out, "STAT\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/stat", proc);
    FILE *statf = fopen(path, "r");
    if (!statf)
    {
        perror(path);
        return;
    }

    char buf[BUF_SIZE * 2];
    size_t n = fread(buf, 1, sizeof(buf), statf);
    fclose(statf);
    if (n == 0)
        return;
    buf[n] = '\0';

    char *headers[] = {"pid", "comm", "state", "ppid", "pgrp", "session", "tty_nr", "tpgid", "flags", "minflt", "cminflt", "majflt", "cmajflt", "utime", "stime", "cutime", "cstime", "priority", "nice", "num_threads", "itrealvalue", "starttime", "vsize", "rss", "rsslim", "startcode", "endcode", "startstack", "kstkesp", "kstkeip", "signal", "blocked", "sigignore", "sigcatch", "wchan", "nswap", "cnswap", "exit_signal", "processor", "rt_priority", "policy", "delayacct_blkio_ticks", "guest_time", "cguest_time", "start_data", "end_data", "start_brk", "arg_start", "arg_end", "env_start", "env_end", "exit_code"};

    char *row = strtok(buf, "\n");
    if (!row)
        return;

    char *tok = strtok(row, " ");
    size_t i = 0;
    while (tok && i < sizeof(headers) / sizeof(headers[0]))
    {
        fprintf(out, "%s  %s", headers[i], tok);
        if (strcmp(headers[i], "vsize") == 0)
        {
            unsigned long vsize_bytes = strtoul(tok, NULL, 10);
            fprintf(out, " (%.2f MB)", vsize_bytes / (1024.0 * 1024.0));
        }
        else if (strcmp(headers[i], "rss") == 0)
        {
            unsigned long rss_pages = strtoul(tok, NULL, 10);
            fprintf(out, " (%.2f MB)", (rss_pages * (unsigned long)page_size()) / (1024.0 * 1024.0));
        }
        fprintf(out, "\n");
        tok = strtok(NULL, " ");
        i++;
    }
    fprintf(out, "\n");
}

void print_task(const char *proc, FILE *out)
{
    fprintf(out, "TASK\n");
    char dir_path[PATH_LEN];
    snprintf(dir_path, sizeof(dir_path), "/proc/%s/task/", proc);
    DIR *d = opendir(dir_path);
    if (!d)
    {
        perror(dir_path);
        return;
    }
    struct dirent *dir;
    while ((dir = readdir(d)) != NULL)
    {
        if (strcmp(dir->d_name, ".") == 0 || strcmp(dir->d_name, "..") == 0)
            continue;
        fprintf(out, "%s\n", dir->d_name);
    }
    closedir(d);
    fprintf(out, "\n");
}

void print_cwd(const char *proc, FILE *out)
{
    fprintf(out, "CWD\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/cwd", proc);
    char buf[BUF_SIZE];
    ssize_t len = readlink(path, buf, sizeof(buf) - 1);
    if (len < 0)
    {
        perror("error reading cwd link");
        return;
    }
    buf[len] = '\0';
    fprintf(out, "%s\n", buf);
    fprintf(out, "\n");
}

void print_environ(const char *proc, FILE *out)
{
    fprintf(out, "ENVIRON\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/environ", proc);
    FILE *f = fopen(path, "r");
    if (!f)
    {
        perror(path);
        return;
    }
    static char buf[BUF_SIZE];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    if (n == 0)
        return;
    for (size_t i = 0; i < n; i++)
    {
        if (buf[i] == '\0')
            buf[i] = '\n';
    }
    buf[n] = '\0';
    fputs(buf, out);
    fprintf(out, "\n");
}

void print_exe(const char *proc, FILE *out)
{
    fprintf(out, "EXE\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/exe", proc);
    char buf[BUF_SIZE];
    ssize_t len = readlink(path, buf, sizeof(buf) - 1);
    if (len < 0)
    {
        perror("error reading exe link");
        return;
    }
    buf[len] = '\0';
    fprintf(out, "%s\n", buf);
    fprintf(out, "\n");
}

void print_root(const char *proc, FILE *out)
{
    fprintf(out, "ROOT\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/root", proc);
    char buf[BUF_SIZE];
    ssize_t len = readlink(path, buf, sizeof(buf) - 1);
    if (len < 0)
    {
        perror("error reading root link");
        return;
    }
    buf[len] = '\0';
    fprintf(out, "%s\n", buf);
    fprintf(out, "\n");
}

void print_io(const char *proc, FILE *out)
{
    fprintf(out, "IO\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/io", proc);
    FILE *f = fopen(path, "r");
    if (!f)
    {
        perror(path);
        return;
    }
    char buf[BUF_SIZE];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        fwrite(buf, 1, n, out);
    fclose(f);
    fprintf(out, "\n");
}

void print_comm(const char *proc, FILE *out)
{
    fprintf(out, "COMM\n");
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "/proc/%s/comm", proc);
    FILE *f = fopen(path, "r");
    if (!f)
    {
        perror(path);
        return;
    }
    char buf[BUF_SIZE];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        fwrite(buf, 1, n, out);
    fclose(f);
    fprintf(out, "\n");
}
