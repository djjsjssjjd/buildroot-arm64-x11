#ifndef MBOX_LIB_H
#define MBOX_LIB_H

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/sysmacros.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>
#include <ctype.h>
#include <time.h>
#include <signal.h>
#include <limits.h>
#include <stdint.h>
#include <stdarg.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <termios.h>
#include <pwd.h>
#include <grp.h>
#include <math.h>
#include <libgen.h>

/* Bionic static compatibility */
#ifdef __ANDROID__
#ifndef explicit_bzero
#define explicit_bzero(ptr, sz) memset(ptr, 0, sz)
#endif
#endif

/* Safe allocators */
void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
char *xstrdup(const char *s);
char *xstrndup(const char *s, size_t n);

/* String utils */
int starts_with(const char *s, const char *p);
int ends_with(const char *s, const char *p);
char *trim(char *s);
int xatoi(const char *s);
long xatol(const char *s);

/* File utils */
int is_dir(const char *path);
int is_file(const char *path);
int copy_file(const char *src, const char *dst);
int copy_recursive(const char *src, const char *dst);
int remove_recursive(const char *path);
off_t file_size(const char *path);
int mkdir_p(const char *path, mode_t mode);

/* I/O */
ssize_t xread(int fd, void *buf, size_t count);
ssize_t xwrite(int fd, const void *buf, size_t count);
int xopen(const char *path, int flags, mode_t mode);
void xclose(int fd);

/* Error */
void bb_error_msg(const char *fmt, ...);
void bb_perror_msg(const char *fmt, ...);
void bb_error_msg_and_die(const char *fmt, ...);
void bb_perror_msg_and_die(const char *fmt, ...);

/* Hash */
void md5sum(const char *filename, unsigned char *out);
void sha256sum(const char *filename, unsigned char *out);

#endif
