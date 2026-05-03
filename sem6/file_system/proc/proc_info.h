#ifndef PROC_INFO_H
#define PROC_INFO_H

#include <dirent.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PATH_LEN 1024
#define BUF_SIZE 4096

void print_page(unsigned long long address, unsigned long long data, FILE *out);
void print_pagemap(const char *proc, FILE *out);
void print_maps(const char *proc, FILE *out);
void print_stat(const char *proc, FILE *out);
void print_task(const char *proc, FILE *out);
void print_cmdline(const char *proc);
void print_fd(const char *proc);
void print_cwd(const char *proc, FILE *out);
void print_environ(const char *proc, FILE *out);
void print_exe(const char *proc, FILE *out);
void print_root(const char *proc, FILE *out);
void print_io(const char *proc, FILE *out);
void print_comm(const char *proc, FILE *out);

#endif
