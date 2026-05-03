#define _DEFAULT_SOURCE

#include "proc_info.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Использование: %s <pid> <файл_отчёта>\n", argv[0]);
        return 1;
    }

    const char *pid = argv[1];
    char proc_path[PATH_LEN];
    snprintf(proc_path, sizeof(proc_path), "/proc/%s", pid);
    if (access(proc_path, F_OK) != 0) {
        fprintf(stderr, "access: %s\n", pid);
        return 1;
    }

    FILE *out = fopen(argv[2], "w");
    if (!out) {
        perror(argv[2]);
        return 1;
    }

    print_cmdline(pid);
    print_fd(pid);
    print_stat(pid, out);
    print_environ(pid, out);
    print_cwd(pid, out);
    print_exe(pid, out);
    print_root(pid, out);
    print_io(pid, out);
    print_comm(pid, out);
    print_maps(pid, out);
    print_task(pid, out);
    print_pagemap(pid, out);

    fclose(out);
    return 0;
}
