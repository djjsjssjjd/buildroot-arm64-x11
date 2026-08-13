#include "lib.h"
#include <sys/resource.h>
#include <sys/sysinfo.h>

int applet_ps(int argc, char **argv) {
    DIR *d = opendir("/proc");
    if (!d) { bb_perror_msg("ps: /proc"); return 1; }

    printf("%6s %6s %6s %s\n", "PID", "PPID", "RSS", "CMD");
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (!isdigit(ent->d_name[0])) continue;
        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/stat", ent->d_name);
        FILE *fp = fopen(path, "r");
        if (!fp) continue;

        int pid, ppid;
        char comm[256];
        char state;
        unsigned long utime, stime, cutime, cstime, starttime;
        long rss;
        if (fscanf(fp, "%d %255s %c %d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu %lu %lu %*d %*d %*d %*d %*d %lu %ld",
                   &pid, comm, &state, &ppid, &utime, &stime, &cutime, &cstime, &starttime, &rss) >= 10) {
            comm[strlen(comm)-1] = '\0';
            memmove(comm, comm+1, strlen(comm));
            printf("%6d %6d %6ld %s\n", pid, ppid, rss * 4, comm);
        }
        fclose(fp);
    }
    closedir(d);
    return 0;
}

int applet_kill(int argc, char **argv) {
    int sig = SIGTERM;
    int opt;
    while ((opt = getopt(argc, argv, "s:")) != -1) {
        if (opt == 's') sig = atoi(optarg);
    }
    if (optind >= argc) { bb_error_msg("kill: missing operand"); return 1; }
    for (int i = optind; i < argc; i++) {
        pid_t pid = atoi(argv[i]);
        if (kill(pid, sig) < 0) bb_perror_msg("kill: %d", pid);
    }
    return 0;
}

int applet_killall(int argc, char **argv) {
    int sig = SIGTERM;
    int opt;
    while ((opt = getopt(argc, argv, "s:")) != -1) {
        if (opt == 's') sig = atoi(optarg);
    }
    if (optind >= argc) { bb_error_msg("killall: missing operand"); return 1; }

    DIR *d = opendir("/proc");
    if (!d) { bb_perror_msg("killall: /proc"); return 1; }

    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (!isdigit(ent->d_name[0])) continue;
        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/stat", ent->d_name);
        FILE *fp = fopen(path, "r");
        if (!fp) continue;

        int pid;
        char comm[256];
        if (fscanf(fp, "%d %255s", &pid, comm) == 2) {
            comm[strlen(comm)-1] = '\0';
            memmove(comm, comm+1, strlen(comm));
            for (int i = optind; i < argc; i++) {
                if (strcmp(comm, argv[i]) == 0) {
                    kill(pid, sig);
                }
            }
        }
        fclose(fp);
    }
    closedir(d);
    return 0;
}

int applet_sleep(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("sleep: missing operand"); return 1; }
    sleep(atoi(argv[1]));
    return 0;
}

int applet_nice(int argc, char **argv) {
    int inc = 10;
    int opt;
    while ((opt = getopt(argc, argv, "n:")) != -1) {
        if (opt == 'n') inc = atoi(optarg);
    }
    if (optind >= argc) { bb_error_msg("nice: missing command"); return 1; }
    if (nice(inc) < 0) bb_perror_msg("nice");
    execvp(argv[optind], argv + optind);
    bb_perror_msg("nice: %s", argv[optind]);
    return 1;
}

int applet_uptime(int argc, char **argv) {
    struct sysinfo si;
    if (sysinfo(&si) < 0) { bb_perror_msg("uptime"); return 1; }

    long mins = si.uptime / 60;
    long hours = mins / 60;
    long days = hours / 24;
    mins %= 60;
    hours %= 24;

    printf("%ld day%s, %02ld:%02ld\n", days, days != 1 ? "s" : "", hours, mins);
    return 0;
}

int applet_free(int argc, char **argv) {
    struct sysinfo si;
    if (sysinfo(&si) < 0) { bb_perror_msg("free"); return 1; }

    printf("              total        used        free      shared     buffers\n");
    printf("Mem:  %12lu %11lu %11lu %11lu %11lu\n",
           si.totalram, si.totalram - si.freeram, si.freeram, si.sharedram, si.bufferram);
    printf("Swap: %12lu %11lu %11lu\n", si.totalswap, si.totalswap - si.freeswap, si.freeswap);
    return 0;
}

int applet_watch(int argc, char **argv) {
    int interval = 2;
    int opt;
    while ((opt = getopt(argc, argv, "n:")) != -1) {
        if (opt == 'n') interval = atoi(optarg);
    }
    if (optind >= argc) { bb_error_msg("watch: missing command"); return 1; }

    while (1) {
        printf("\033[H\033[J");
        printf("Every %d.0s: %s\n\n", interval, argv[optind]);
        fflush(stdout);

        pid_t pid = fork();
        if (pid == 0) {
            execvp(argv[optind], argv + optind);
            exit(1);
        } else if (pid > 0) {
            int status;
            waitpid(pid, &status, 0);
        }
        sleep(interval);
    }
    return 0;
}
