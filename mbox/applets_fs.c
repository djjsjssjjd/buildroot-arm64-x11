#include "lib.h"
#include <sys/statfs.h>
#include <sys/vfs.h>

int applet_df(int argc, char **argv) {
    int human = 0;
    int opt;
    while ((opt = getopt(argc, argv, "h")) != -1) {
        if (opt == 'h') human = 1;
    }

    printf("Filesystem     1K-blocks     Used Available Use%% Mounted on\n");

    FILE *fp = fopen("/proc/mounts", "r");
    if (!fp) fp = fopen("/proc/self/mounts", "r");
    if (!fp) { bb_perror_msg("df: /proc/mounts"); return 1; }

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        char dev[256], dir[256], type[64];
        sscanf(line, "%255s %255s %63s", dev, dir, type);

        struct statfs st;
        if (statfs(dir, &st) < 0) continue;

        unsigned long total = st.f_blocks * st.f_bsize / 1024;
        unsigned long free = st.f_bfree * st.f_bsize / 1024;
        unsigned long avail = st.f_bavail * st.f_bsize / 1024;
        unsigned long used = total - free;
        int pct = total ? (used * 100 / total) : 0;

        if (human) {
            char tbuf[16], ubuf[16], abuf[16];
            if (total > 1024*1024) { snprintf(tbuf, sizeof(tbuf), "%luG", total/1024/1024); }
            else if (total > 1024) { snprintf(tbuf, sizeof(tbuf), "%luM", total/1024); }
            else { snprintf(tbuf, sizeof(tbuf), "%luK", total); }
            if (used > 1024*1024) { snprintf(ubuf, sizeof(ubuf), "%luG", used/1024/1024); }
            else if (used > 1024) { snprintf(ubuf, sizeof(ubuf), "%luM", used/1024); }
            else { snprintf(ubuf, sizeof(ubuf), "%luK", used); }
            if (avail > 1024*1024) { snprintf(abuf, sizeof(abuf), "%luG", avail/1024/1024); }
            else if (avail > 1024) { snprintf(abuf, sizeof(abuf), "%luM", avail/1024); }
            else { snprintf(abuf, sizeof(abuf), "%luK", avail); }
            printf("%-14s %6s %6s %6s %3d%% %s\n", dev, tbuf, ubuf, abuf, pct, dir);
        } else {
            printf("%-14s %10lu %8lu %8lu %3d%% %s\n", dev, total, used, avail, pct, dir);
        }
    }
    fclose(fp);
    return 0;
}

static off_t du_size(const char *path, int summarize) {
    struct stat st;
    if (lstat(path, &st) < 0) return 0;

    off_t total = st.st_blocks * 512;
    if (S_ISDIR(st.st_mode)) {
        DIR *d = opendir(path);
        if (!d) return total;
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
            char sub[PATH_MAX];
            snprintf(sub, sizeof(sub), "%s/%s", path, ent->d_name);
            total += du_size(sub, 0);
        }
        closedir(d);
    }
    return total;
}

int applet_du(int argc, char **argv) {
    int summarize = 0, human = 0;
    int opt;
    while ((opt = getopt(argc, argv, "sh")) != -1) {
        if (opt == 's') summarize = 1;
        if (opt == 'h') human = 1;
    }

    if (optind >= argc) {
        off_t sz = du_size(".", summarize);
        if (human) {
            if (sz > 1024*1024) printf("%.1fG\t.\n", sz / (1024.0*1024));
            else if (sz > 1024) printf("%.1fM\t.\n", sz / 1024.0);
            else printf("%.1fK\t.\n", sz / 1.0);
        } else {
            printf("%lu\t.\n", (unsigned long)(sz / 1024));
        }
        return 0;
    }

    for (int i = optind; i < argc; i++) {
        off_t sz = du_size(argv[i], summarize);
        if (human) {
            if (sz > 1024*1024) printf("%.1fG\t%s\n", sz / (1024.0*1024), argv[i]);
            else if (sz > 1024) printf("%.1fM\t%s\n", sz / 1024.0, argv[i]);
            else printf("%.1fK\t%s\n", sz / 1.0, argv[i]);
        } else {
            printf("%lu\t%s\n", (unsigned long)(sz / 1024), argv[i]);
        }
    }
    return 0;
}

int applet_mount(int argc, char **argv) {
    const char *type = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "t:")) != -1) {
        if (opt == 't') type = optarg;
    }

    if (optind + 2 > argc) {
        /* Show mounts */
        FILE *fp = fopen("/proc/mounts", "r");
        if (!fp) fp = fopen("/proc/self/mounts", "r");
        if (!fp) { bb_perror_msg("mount"); return 1; }
        char line[512];
        while (fgets(line, sizeof(line), fp)) printf("%s", line);
        fclose(fp);
        return 0;
    }

    const char *dev = argv[optind];
    const char *dir = argv[optind + 1];
    unsigned long flags = MS_NOSUID | MS_NODEV;
    if (mount(dev, dir, type, flags, NULL) < 0) {
        bb_perror_msg("mount: %s -> %s", dev, dir);
        return 1;
    }
    return 0;
}

int applet_umount(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("umount: missing operand"); return 1; }
    for (int i = 1; i < argc; i++) {
        if (umount(argv[i]) < 0) bb_perror_msg("umount: %s", argv[i]);
    }
    return 0;
}

int applet_find(int argc, char **argv) {
    const char *dir = ".";
    const char *name = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "name:")) != -1) {
        if (opt == 'n') name = optarg;
    }
    if (optind < argc) dir = argv[optind];

    DIR *d = opendir(dir);
    if (!d) { bb_perror_msg("find: %s", dir); return 1; }

    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;

        char path[PATH_MAX];
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);

        if (!name || strstr(ent->d_name, name)) {
            printf("%s\n", path);
        }

        struct stat st;
        if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
            char *args[] = {"find", path, "-name", name, NULL};
            if (name) applet_find(4, args);
            else {
                char *args2[] = {"find", path, NULL};
                applet_find(2, args2);
            }
        }
    }
    closedir(d);
    return 0;
}

int applet_which(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("which: missing operand"); return 1; }
    char *path = getenv("PATH");
    if (!path) path = "/bin:/usr/bin:/usr/local/bin";

    for (int i = 1; i < argc; i++) {
        char *p = xstrdup(path);
        char *dir = strtok(p, ":");
        int found = 0;
        while (dir) {
            char full[PATH_MAX];
            snprintf(full, sizeof(full), "%s/%s", dir, argv[i]);
            if (access(full, X_OK) == 0) {
                printf("%s\n", full);
                found = 1;
                break;
            }
            dir = strtok(NULL, ":");
        }
        free(p);
        if (!found) printf("which: no %s in (%s)\n", argv[i], path);
    }
    return 0;
}

int applet_xargs(int argc, char **argv) {
    const char *cmd = "echo";
    char *cmd_args[64] = {0};
    int cmd_argc = 0;

    if (argc > 1) {
        cmd = argv[1];
        for (int i = 1; i < argc && i < 63; i++) {
            cmd_args[cmd_argc++] = argv[i];
        }
    } else {
        cmd_args[cmd_argc++] = (char*)cmd;
    }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, stdin) > 0) {
        if (line[strlen(line)-1] == '\n') line[strlen(line)-1] = '\0';

        pid_t pid = fork();
        if (pid == 0) {
            cmd_args[cmd_argc] = line;
            cmd_args[cmd_argc + 1] = NULL;
            execvp(cmd, cmd_args);
            exit(1);
        } else if (pid > 0) {
            int status;
            waitpid(pid, &status, 0);
        }
    }
    free(line);
    return 0;
}
