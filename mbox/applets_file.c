#include "lib.h"
#include <sys/sendfile.h>
#include <utime.h>
#include <getopt.h>

int applet_cat(int argc, char **argv) {
    int fd;
    char buf[8192];
    ssize_t n;
    if (argc <= 1) {
        while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0)
            write(STDOUT_FILENO, buf, n);
        return 0;
    }
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-") == 0) {
            fd = STDIN_FILENO;
        } else {
            fd = open(argv[i], O_RDONLY);
            if (fd < 0) { bb_perror_msg("cat: %s", argv[i]); continue; }
        }
        while ((n = read(fd, buf, sizeof(buf))) > 0)
            write(STDOUT_FILENO, buf, n);
        if (fd != STDIN_FILENO) close(fd);
    }
    return 0;
}

int applet_cp(int argc, char **argv) {
    int recursive = 0, preserve = 0;
    int opt;
    while ((opt = getopt(argc, argv, "rp")) != -1) {
        switch (opt) {
            case 'r': recursive = 1; break;
            case 'p': preserve = 1; break;
        }
    }
    if (optind + 2 > argc) { bb_error_msg("cp: missing operand"); return 1; }
    const char *src = argv[optind];
    const char *dst = argv[optind + 1];

    struct stat st;
    if (stat(src, &st) < 0) { bb_perror_msg("cp: %s", src); return 1; }

    if (S_ISDIR(st.st_mode) && !recursive) {
        bb_error_msg("cp: -r not specified; omitting directory '%s'", src);
        return 1;
    }

    if (recursive) {
        copy_recursive(src, dst);
    } else {
        copy_file(src, dst);
    }

    if (preserve) {
        struct stat st2;
        if (stat(src, &st2) == 0) {
            struct utimbuf ut = {st2.st_atime, st2.st_mtime};
            utime(dst, &ut);
            chmod(dst, st2.st_mode);
            chown(dst, st2.st_uid, st2.st_gid);
        }
    }
    return 0;
}

int applet_mv(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("mv: missing operand"); return 1; }
    if (rename(argv[1], argv[2]) < 0) {
        if (errno == EXDEV) {
            copy_file(argv[1], argv[2]);
            unlink(argv[1]);
        } else {
            bb_perror_msg("mv: %s -> %s", argv[1], argv[2]);
            return 1;
        }
    }
    return 0;
}

int applet_rm(int argc, char **argv) {
    int recursive = 0, force = 0;
    int opt;
    while ((opt = getopt(argc, argv, "rf")) != -1) {
        switch (opt) {
            case 'r': recursive = 1; break;
            case 'f': force = 1; break;
        }
    }
    if (optind >= argc) { bb_error_msg("rm: missing operand"); return 1; }
    for (int i = optind; i < argc; i++) {
        struct stat st;
        if (stat(argv[i], &st) < 0) {
            if (!force) bb_perror_msg("rm: %s", argv[i]);
            continue;
        }
        if (S_ISDIR(st.st_mode)) {
            if (!recursive) { bb_error_msg("rm: cannot remove '%s': Is a directory", argv[i]); continue; }
            remove_recursive(argv[i]);
        } else {
            if (unlink(argv[i]) < 0 && !force) bb_perror_msg("rm: %s", argv[i]);
        }
    }
    return 0;
}

int applet_ln(int argc, char **argv) {
    int symbolic = 0;
    int opt;
    while ((opt = getopt(argc, argv, "s")) != -1) {
        if (opt == 's') symbolic = 1;
    }
    if (optind + 2 > argc) { bb_error_msg("ln: missing operand"); return 1; }
    if (symbolic) {
        if (symlink(argv[optind], argv[optind + 1]) < 0) { bb_perror_msg("ln: %s", argv[optind + 1]); return 1; }
    } else {
        if (link(argv[optind], argv[optind + 1]) < 0) { bb_perror_msg("ln: %s", argv[optind + 1]); return 1; }
    }
    return 0;
}

int applet_ls(int argc, char **argv) {
    int all = 0, longfmt = 0, human = 0;
    int opt;
    while ((opt = getopt(argc, argv, "lah")) != -1) {
        switch (opt) {
            case 'a': all = 1; break;
            case 'l': longfmt = 1; break;
            case 'h': human = 1; break;
        }
    }

    const char *dir = (optind < argc) ? argv[optind] : ".";
    DIR *d = opendir(dir);
    if (!d) { bb_perror_msg("ls: %s", dir); return 1; }

    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (!all && ent->d_name[0] == '.') continue;

        if (!longfmt) {
            printf("%s\n", ent->d_name);
            continue;
        }

        char path[PATH_MAX];
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);
        struct stat st;
        if (lstat(path, &st) < 0) continue;

        char mode[11] = "----------";
        if (S_ISDIR(st.st_mode)) mode[0] = 'd';
        else if (S_ISLNK(st.st_mode)) mode[0] = 'l';
        else if (S_ISCHR(st.st_mode)) mode[0] = 'c';
        else if (S_ISBLK(st.st_mode)) mode[0] = 'b';
        else if (S_ISFIFO(st.st_mode)) mode[0] = 'p';
        else if (S_ISSOCK(st.st_mode)) mode[0] = 's';

        if (st.st_mode & S_IRUSR) mode[1] = 'r';
        if (st.st_mode & S_IWUSR) mode[2] = 'w';
        if (st.st_mode & S_IXUSR) mode[3] = 'x';
        if (st.st_mode & S_IRGRP) mode[4] = 'r';
        if (st.st_mode & S_IWGRP) mode[5] = 'w';
        if (st.st_mode & S_IXGRP) mode[6] = 'x';
        if (st.st_mode & S_IROTH) mode[7] = 'r';
        if (st.st_mode & S_IWOTH) mode[8] = 'w';
        if (st.st_mode & S_IXOTH) mode[9] = 'x';

        struct tm *tm = localtime(&st.st_mtime);
        char timebuf[20];
        strftime(timebuf, sizeof(timebuf), "%b %d %H:%M", tm);

        char sizebuf[32];
        if (human && st.st_size > 1024) {
            if (st.st_size > 1024*1024*1024)
                snprintf(sizebuf, sizeof(sizebuf), "%.1fG", st.st_size / (1024.0*1024*1024));
            else if (st.st_size > 1024*1024)
                snprintf(sizebuf, sizeof(sizebuf), "%.1fM", st.st_size / (1024.0*1024));
            else
                snprintf(sizebuf, sizeof(sizebuf), "%.1fK", st.st_size / 1024.0);
        } else {
            snprintf(sizebuf, sizeof(sizebuf), "%lld", (long long)st.st_size);
        }

        /* Bionic static: getpwuid may return NULL */
        struct passwd *pw = getpwuid(st.st_uid);
        struct group *gr = getgrgid(st.st_gid);
        printf("%s %2ld %-8s %-8s %10s %s %s", mode, (long)st.st_nlink,
               pw ? pw->pw_name : "?", gr ? gr->gr_name : "?",
               sizebuf, timebuf, ent->d_name);
        if (S_ISLNK(st.st_mode)) {
            char linkbuf[PATH_MAX];
            ssize_t n = readlink(path, linkbuf, sizeof(linkbuf) - 1);
            if (n > 0) { linkbuf[n] = '\0'; printf(" -> %s", linkbuf); }
        }
        printf("\n");
    }
    closedir(d);
    return 0;
}

int applet_mkdir(int argc, char **argv) {
    int parents = 0;
    int opt;
    while ((opt = getopt(argc, argv, "p")) != -1) {
        if (opt == 'p') parents = 1;
    }
    if (optind >= argc) { bb_error_msg("mkdir: missing operand"); return 1; }
    for (int i = optind; i < argc; i++) {
        if (parents) mkdir_p(argv[i], 0755);
        else if (mkdir(argv[i], 0755) < 0) bb_perror_msg("mkdir: %s", argv[i]);
    }
    return 0;
}

int applet_rmdir(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("rmdir: missing operand"); return 1; }
    for (int i = 1; i < argc; i++) {
        if (rmdir(argv[i]) < 0) bb_perror_msg("rmdir: %s", argv[i]);
    }
    return 0;
}

int applet_touch(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("touch: missing operand"); return 1; }
    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_WRONLY | O_CREAT | O_NOCTTY | O_NONBLOCK, 0666);
        if (fd < 0) { bb_perror_msg("touch: %s", argv[i]); continue; }
        close(fd);
        struct utimbuf ut = {time(NULL), time(NULL)};
        utime(argv[i], &ut);
    }
    return 0;
}

int applet_chmod(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("chmod: missing operand"); return 1; }
    mode_t mode = strtol(argv[1], NULL, 8);
    for (int i = 2; i < argc; i++) {
        if (chmod(argv[i], mode) < 0) bb_perror_msg("chmod: %s", argv[i]);
    }
    return 0;
}

int applet_chown(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("chown: missing operand"); return 1; }
    uid_t uid = 0;
    gid_t gid = 0;
    char *colon = strchr(argv[1], ':');
    if (colon) {
        *colon = '\0';
        struct passwd *pw = getpwnam(argv[1]);
        struct group *gr = getgrnam(colon + 1);
        uid = pw ? pw->pw_uid : atoi(argv[1]);
        gid = gr ? gr->gr_gid : atoi(colon + 1);
    } else {
        struct passwd *pw = getpwnam(argv[1]);
        uid = pw ? pw->pw_uid : atoi(argv[1]);
    }
    for (int i = 2; i < argc; i++) {
        if (chown(argv[i], uid, gid) < 0) bb_perror_msg("chown: %s", argv[i]);
    }
    return 0;
}

int applet_echo(int argc, char **argv) {
    int newline = 1;
    int i = 1;
    if (i < argc && strcmp(argv[i], "-n") == 0) { newline = 0; i++; }
    for (; i < argc; i++) {
        if (i > 1) printf(" ");
        printf("%s", argv[i]);
    }
    if (newline) printf("\n");
    return 0;
}

int applet_printf(int argc, char **argv) {
    if (argc < 2) return 0;
    /* Simple printf - just pass through for now */
    printf(argv[1], argv[2]);
    for (int i = 3; i < argc; i++) printf(" %s", argv[i]);
    printf("\n");
    return 0;
}

int applet_yes(int argc, char **argv) {
    const char *s = (argc > 1) ? argv[1] : "y";
    while (1) printf("%s\n", s);
    return 0;
}

int applet_test(int argc, char **argv) {
    if (argc < 2) return 1;
    if (strcmp(argv[1], "-") == 0) argv[1] = argv[2], argc--;

    if (argc == 3) {
        if (strcmp(argv[1], "-e") == 0) return access(argv[2], F_OK) != 0;
        if (strcmp(argv[1], "-f") == 0) { struct stat st; return stat(argv[2], &st) != 0 || !S_ISREG(st.st_mode); }
        if (strcmp(argv[1], "-d") == 0) { struct stat st; return stat(argv[2], &st) != 0 || !S_ISDIR(st.st_mode); }
        if (strcmp(argv[1], "-L") == 0) { struct stat st; return lstat(argv[2], &st) != 0 || !S_ISLNK(st.st_mode); }
        if (strcmp(argv[1], "-r") == 0) return access(argv[2], R_OK) != 0;
        if (strcmp(argv[1], "-w") == 0) return access(argv[2], W_OK) != 0;
        if (strcmp(argv[1], "-x") == 0) return access(argv[2], X_OK) != 0;
        if (strcmp(argv[1], "-s") == 0) { struct stat st; return stat(argv[2], &st) != 0 || st.st_size == 0; }
        if (strcmp(argv[1], "-z") == 0) return strlen(argv[2]) != 0;
        if (strcmp(argv[1], "-n") == 0) return strlen(argv[2]) == 0;
    }
    if (argc == 4) {
        if (strcmp(argv[2], "=") == 0) return strcmp(argv[1], argv[3]) != 0;
        if (strcmp(argv[2], "!=") == 0) return strcmp(argv[1], argv[3]) == 0;
        if (strcmp(argv[2], "-eq") == 0) return atoi(argv[1]) != atoi(argv[3]);
        if (strcmp(argv[2], "-ne") == 0) return atoi(argv[1]) == atoi(argv[3]);
        if (strcmp(argv[2], "-lt") == 0) return atoi(argv[1]) >= atoi(argv[3]);
        if (strcmp(argv[2], "-le") == 0) return atoi(argv[1]) > atoi(argv[3]);
        if (strcmp(argv[2], "-gt") == 0) return atoi(argv[1]) <= atoi(argv[3]);
        if (strcmp(argv[2], "-ge") == 0) return atoi(argv[1]) < atoi(argv[3]);
    }
    return 1;
}

int applet_dd(int argc, char **argv) {
    const char *ifile = "/dev/stdin";
    const char *ofile = "/dev/stdout";
    size_t bs = 512;
    size_t count = 0;

    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "if=", 3) == 0) ifile = argv[i] + 3;
        else if (strncmp(argv[i], "of=", 3) == 0) ofile = argv[i] + 3;
        else if (strncmp(argv[i], "bs=", 3) == 0) bs = atoi(argv[i] + 3);
        else if (strncmp(argv[i], "count=", 6) == 0) count = atoi(argv[i] + 6);
    }

    int fd1 = strcmp(ifile, "-") == 0 ? STDIN_FILENO : open(ifile, O_RDONLY);
    int fd2 = strcmp(ofile, "-") == 0 ? STDOUT_FILENO : open(ofile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd1 < 0) { bb_perror_msg("dd: %s", ifile); return 1; }
    if (fd2 < 0) { bb_perror_msg("dd: %s", ofile); return 1; }

    char *buf = xmalloc(bs);
    size_t nread = 0, nwritten = 0, blocks = 0;
    ssize_t n;
    while ((n = read(fd1, buf, bs)) > 0) {
        if (write(fd2, buf, n) != n) { bb_perror_msg("dd: write"); break; }
        nread += n;
        nwritten += n;
        blocks++;
        if (count > 0 && blocks >= count) break;
    }
    free(buf);
    if (fd1 != STDIN_FILENO) close(fd1);
    if (fd2 != STDOUT_FILENO) close(fd2);
    fprintf(stderr, "%zu+%zu records in\n%zu+%zu records out\n", blocks, 0, blocks, 0);
    return 0;
}

int applet_basename(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("basename: missing operand"); return 1; }
    char *base = basename(argv[1]);
    if (argc > 2) {
        size_t bl = strlen(base), sl = strlen(argv[2]);
        if (bl >= sl && strcmp(base + bl - sl, argv[2]) == 0)
            base[bl - sl] = '\0';
    }
    printf("%s\n", base);
    return 0;
}

int applet_dirname(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("dirname: missing operand"); return 1; }
    char *dir = dirname(argv[1]);
    printf("%s\n", dir);
    return 0;
}

int applet_readlink(int argc, char **argv) {
    int canonical = 0;
    int opt;
    while ((opt = getopt(argc, argv, "f")) != -1) {
        if (opt == 'f') canonical = 1;
    }
    if (optind >= argc) { bb_error_msg("readlink: missing operand"); return 1; }
    char buf[PATH_MAX];
    if (canonical) {
        if (!realpath(argv[optind], buf)) { bb_perror_msg("readlink: %s", argv[optind]); return 1; }
    } else {
        ssize_t n = readlink(argv[optind], buf, sizeof(buf) - 1);
        if (n < 0) { bb_perror_msg("readlink: %s", argv[optind]); return 1; }
        buf[n] = '\0';
    }
    printf("%s\n", buf);
    return 0;
}

int applet_realpath(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("realpath: missing operand"); return 1; }
    for (int i = 1; i < argc; i++) {
        char buf[PATH_MAX];
        if (!realpath(argv[i], buf)) { bb_perror_msg("realpath: %s", argv[i]); continue; }
        printf("%s\n", buf);
    }
    return 0;
}

int applet_stat(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("stat: missing operand"); return 1; }
    for (int i = 1; i < argc; i++) {
        struct stat st;
        if (stat(argv[i], &st) < 0) { bb_perror_msg("stat: %s", argv[i]); continue; }
        printf("  File: %s\n", argv[i]);
        printf("  Size: %lld\tBlocks: %lld\tIO Block: %ld\n", 
               (long long)st.st_size, (long long)st.st_blocks, (long)st.st_blksize);
        printf("Device: %lxh/%lud\tInode: %llu\tLinks: %lu\n",
               (unsigned long)st.st_dev, (unsigned long)st.st_dev, (unsigned long long)st.st_ino, (unsigned long)st.st_nlink);
        printf("Access: (%04o/%s)\tUid: (%u/%s)\tGid: (%u/%s)\n",
               st.st_mode & 07777, "?", st.st_uid, "?", st.st_gid, "?");
        printf("Access: %s", ctime(&st.st_atime));
        printf("Modify: %s", ctime(&st.st_mtime));
        printf("Change: %s", ctime(&st.st_ctime));
    }
    return 0;
}

int applet_sync(int argc, char **argv) {
    sync();
    return 0;
}

int applet_truncate(int argc, char **argv) {
    off_t size = 0;
    int opt;
    while ((opt = getopt(argc, argv, "s:")) != -1) {
        if (opt == 's') size = atol(optarg);
    }
    if (optind >= argc) { bb_error_msg("truncate: missing operand"); return 1; }
    for (int i = optind; i < argc; i++) {
        if (truncate(argv[i], size) < 0) bb_perror_msg("truncate: %s", argv[i]);
    }
    return 0;
}

int applet_install(int argc, char **argv) {
    mode_t mode = 0755;
    int opt;
    while ((opt = getopt(argc, argv, "m:")) != -1) {
        if (opt == 'm') mode = strtol(optarg, NULL, 8);
    }
    if (optind + 2 > argc) { bb_error_msg("install: missing operand"); return 1; }
    copy_file(argv[optind], argv[optind + 1]);
    chmod(argv[optind + 1], mode);
    return 0;
}

int applet_md5sum(int argc, char **argv) {
    if (argc < 2) {
        bb_error_msg("md5sum: missing operand"); return 1;
    }
    for (int i = 1; i < argc; i++) {
        unsigned char hash[16];
        md5sum(argv[i], hash);
        for (int j = 0; j < 16; j++) printf("%02x", hash[j]);
        printf("  %s\n", argv[i]);
    }
    return 0;
}

int applet_sha256sum(int argc, char **argv) {
    if (argc < 2) {
        bb_error_msg("sha256sum: missing operand"); return 1;
    }
    for (int i = 1; i < argc; i++) {
        unsigned char hash[32];
        sha256sum(argv[i], hash);
        for (int j = 0; j < 32; j++) printf("%02x", hash[j]);
        printf("  %s\n", argv[i]);
    }
    return 0;
}
