#include "lib.h"
#include <sys/utsname.h>
#include <sys/sysinfo.h>

int applet_uname(int argc, char **argv) {
    struct utsname u;
    if (uname(&u) < 0) { bb_perror_msg("uname"); return 1; }

    int all = 0;
    int opt;
    while ((opt = getopt(argc, argv, "a")) != -1) {
        if (opt == 'a') all = 1;
    }

    if (all || argc == 1) {
        printf("%s %s %s %s %s\n", u.sysname, u.nodename, u.release, u.version, u.machine);
    } else {
        printf("%s\n", u.sysname);
    }
    return 0;
}

int applet_hostname(int argc, char **argv) {
    if (argc > 1) {
        if (sethostname(argv[1], strlen(argv[1])) < 0) {
            bb_perror_msg("hostname"); return 1;
        }
    } else {
        char buf[256];
        if (gethostname(buf, sizeof(buf)) < 0) { bb_perror_msg("hostname"); return 1; }
        printf("%s\n", buf);
    }
    return 0;
}

int applet_id(int argc, char **argv) {
    uid_t uid = getuid();
    gid_t gid = getgid();

    struct passwd *pw = getpwuid(uid);
    struct group *gr = getgrgid(gid);

    printf("uid=%u(%s) gid=%u(%s) groups=", uid, pw ? pw->pw_name : "?", gid, gr ? gr->gr_name : "?");

    int ngroups = 0;
    gid_t groups[64];
    if (getgroups(64, groups) >= 0) {
        ngroups = getgroups(64, groups);
        for (int i = 0; i < ngroups; i++) {
            if (i > 0) printf(",");
            struct group *g = getgrgid(groups[i]);
            printf("%u(%s)", groups[i], g ? g->gr_name : "?");
        }
    }
    printf("\n");
    return 0;
}

int applet_whoami(int argc, char **argv) {
    uid_t uid = getuid();
    struct passwd *pw = getpwuid(uid);
    printf("%s\n", pw ? pw->pw_name : "?");
    return 0;
}

int applet_date(int argc, char **argv) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);

    if (argc > 1 && argv[1][0] == '+') {
        char buf[256];
        strftime(buf, sizeof(buf), argv[1] + 1, tm);
        printf("%s\n", buf);
    } else if (argc > 1) {
        struct tm newtm = {0};
        sscanf(argv[1], "%d-%d-%d %d:%d:%d", &newtm.tm_year, &newtm.tm_mon, &newtm.tm_mday,
               &newtm.tm_hour, &newtm.tm_min, &newtm.tm_sec);
        newtm.tm_year -= 1900;
        newtm.tm_mon -= 1;
        time_t newt = mktime(&newtm);
        struct timeval tv = {newt, 0};
        settimeofday(&tv, NULL);
    } else {
        char buf[256];
        strftime(buf, sizeof(buf), "%a %b %e %H:%M:%S %Z %Y", tm);
        printf("%s\n", buf);
    }
    return 0;
}

int applet_cal(int argc, char **argv) {
    int month = 0, year = 0;
    time_t t = time(NULL);
    struct tm *now = localtime(&t);

    if (argc == 2) {
        year = atoi(argv[1]);
    } else if (argc >= 3) {
        month = atoi(argv[1]);
        year = atoi(argv[2]);
    } else {
        month = now->tm_mon + 1;
        year = now->tm_year + 1900;
    }

    if (year < 100) year += 2000;

    struct tm first = {.tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = 1};
    mktime(&first);

    int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) days_in_month[1] = 29;

    printf("     %04d-%02d\n", year, month);
    printf("Su Mo Tu We Th Fr Sa\n");

    for (int i = 0; i < first.tm_wday; i++) printf("   ");
    for (int d = 1; d <= days_in_month[month-1]; d++) {
        printf("%2d ", d);
        if ((first.tm_wday + d - 1) % 7 == 6) printf("\n");
    }
    printf("\n");
    return 0;
}

int applet_seq(int argc, char **argv) {
    double first = 1, inc = 1, last = 1;
    if (argc == 2) last = atof(argv[1]);
    else if (argc == 3) { first = atof(argv[1]); last = atof(argv[2]); }
    else if (argc >= 4) { first = atof(argv[1]); inc = atof(argv[2]); last = atof(argv[3]); }

    for (double i = first; (inc > 0) ? (i <= last) : (i >= last); i += inc) {
        printf("%g\n", i);
    }
    return 0;
}

int applet_env(int argc, char **argv) {
    int clear_env = 0;
    int opt;
    while ((opt = getopt(argc, argv, "i")) != -1) {
        if (opt == 'i') clear_env = 1;
    }
    if (clear_env) {
        char *keep[] = {"PATH", "TERM", "HOME", "USER", "SHELL", "LANG", "PWD"};
        for (size_t i = 0; i < sizeof(keep)/sizeof(keep[0]); i++) {
            char *v = getenv(keep[i]);
            if (v) setenv(keep[i], v, 1);
        }
    }

    for (int i = optind; i < argc; i++) {
        char *eq = strchr(argv[i], '=');
        if (eq) {
            *eq = '\0';
            setenv(argv[i], eq + 1, 1);
            *eq = '=';
        } else {
            execvp(argv[i], argv + i);
            bb_perror_msg("env: %s", argv[i]);
            return 1;
        }
    }

    extern char **environ;
    for (char **e = environ; *e; e++) printf("%s\n", *e);
    return 0;
}

int applet_clear(int argc, char **argv) {
    printf("\033[H\033[J");
    return 0;
}

int applet_dmesg(int argc, char **argv) {
    int fd = open("/dev/kmsg", O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        fd = open("/proc/kmsg", O_RDONLY | O_NONBLOCK);
    }
    if (fd < 0) { bb_perror_msg("dmesg"); return 1; }

    char buf[8192];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        write(STDOUT_FILENO, buf, n);
    }
    close(fd);
    return 0;
}

int applet_logname(int argc, char **argv) {
    char *login = getlogin();
    printf("%s\n", login ? login : "?");
    return 0;
}

int applet_groups(int argc, char **argv) {
    uid_t uid = (argc > 1) ? atoi(argv[1]) : getuid();
    struct passwd *pw = getpwuid(uid);
    if (!pw) { bb_error_msg("groups: unknown user"); return 1; }

    gid_t groups[64];
    int ng = 64;
    if (getgrouplist(pw->pw_name, pw->pw_gid, groups, &ng) < 0) {
        ng = getgroups(64, groups);
    }

    for (int i = 0; i < ng; i++) {
        if (i > 0) printf(" ");
        struct group *gr = getgrgid(groups[i]);
        printf("%s", gr ? gr->gr_name : "?");
    }
    printf("\n");
    return 0;
}

/* Bionic has no utmp - stub these */
int applet_users(int argc, char **argv) {
    DIR *d = opendir("/proc");
    if (!d) { bb_perror_msg("users"); return 1; }
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (!isdigit(ent->d_name[0])) continue;
        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/status", ent->d_name);
        FILE *fp = fopen(path, "r");
        if (!fp) continue;
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "Uid:", 4) == 0) {
                int uid; sscanf(line, "Uid: %d", &uid);
                struct passwd *pw = getpwuid(uid);
                if (pw) printf("%s ", pw->pw_name);
                break;
            }
        }
        fclose(fp);
    }
    closedir(d);
    printf("\n");
    return 0;
}

int applet_who(int argc, char **argv) {
    printf("USER     TTY      LOGIN@\n");
    printf("?        ?        ?\n");
    return 0;
}

int applet_w(int argc, char **argv) {
    printf("USER     TTY      LOGIN@   IDLE   WHAT\n");
    printf("?        ?        ?        ?      ?\n");
    return 0;
}

int applet_last(int argc, char **argv) {
    printf("last: no utmp support on Bionic\n");
    return 0;
}

int applet_mesg(int argc, char **argv) {
    char *tty = ttyname(STDIN_FILENO);
    if (!tty) { bb_error_msg("mesg: not a tty"); return 1; }
    struct stat st;
    if (stat(tty, &st) < 0) { bb_perror_msg("mesg: %s", tty); return 1; }
    if (argc > 1) {
        if (argv[1][0] == 'y') chmod(tty, st.st_mode | S_IWGRP);
        else chmod(tty, st.st_mode & ~S_IWGRP);
    }
    if (stat(tty, &st) < 0) { bb_perror_msg("mesg: %s", tty); return 1; }
    printf("is %s\n", (st.st_mode & S_IWGRP) ? "y" : "n");
    return 0;
}

int applet_wall(int argc, char **argv) {
    DIR *d = opendir("/dev/pts");
    if (!d) { bb_perror_msg("wall"); return 1; }
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (ent->d_name[0] == '.') continue;
        char tty[256];
        snprintf(tty, sizeof(tty), "/dev/pts/%s", ent->d_name);
        int fd = open(tty, O_WRONLY | O_NOCTTY);
        if (fd >= 0) {
            char *login = getlogin();
            dprintf(fd, "Broadcast message from %s\n\n", login ? login : "?");
            for (int i = 1; i < argc; i++) dprintf(fd, "%s ", argv[i]);
            dprintf(fd, "\n");
            close(fd);
        }
    }
    closedir(d);
    return 0;
}

int applet_write(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("write: missing operand"); return 1; }
    char tty[256];
    snprintf(tty, sizeof(tty), "/dev/%s", argv[2]);
    int fd = open(tty, O_WRONLY | O_NOCTTY);
    if (fd < 0) { bb_perror_msg("write: %s", tty); return 1; }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, stdin) > 0) {
        write(fd, line, strlen(line));
    }
    free(line);
    close(fd);
    return 0;
}

int applet_su(int argc, char **argv) {
    const char *user = "root";
    int login_shell = 0;
    int opt;
    while ((opt = getopt(argc, argv, "-")) != -1) {
        if (opt == '-') login_shell = 1;
    }
    if (optind < argc) user = argv[optind];

    struct passwd *pw = getpwnam(user);
    if (!pw) { bb_error_msg("su: unknown user %s", user); return 1; }

    if (setgid(pw->pw_gid) < 0 || setuid(pw->pw_uid) < 0) {
        bb_perror_msg("su"); return 1;
    }

    if (login_shell) {
        setenv("HOME", pw->pw_dir, 1);
        setenv("SHELL", pw->pw_shell, 1);
        setenv("USER", pw->pw_name, 1);
        chdir(pw->pw_dir);
    }

    char *shell = pw->pw_shell;
    if (!shell || !*shell) shell = "/bin/sh";
    execl(shell, login_shell ? "-" : basename(shell), NULL);
    bb_perror_msg("su: %s", shell);
    return 1;
}

int applet_sudo(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("sudo: missing command"); return 1; }
    setuid(0);
    setgid(0);
    execvp(argv[1], argv + 1);
    bb_perror_msg("sudo: %s", argv[1]);
    return 1;
}

int applet_chroot(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("chroot: missing operand"); return 1; }
    if (chroot(argv[1]) < 0) { bb_perror_msg("chroot: %s", argv[1]); return 1; }
    if (chdir("/") < 0) { bb_perror_msg("chroot: chdir /"); return 1; }
    if (argc > 2) {
        execvp(argv[2], argv + 2);
        bb_perror_msg("chroot: %s", argv[2]);
        return 1;
    }
    return 0;
}

int applet_nohup(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("nohup: missing command"); return 1; }
    signal(SIGHUP, SIG_IGN);
    int fd = open("/dev/null", O_RDONLY);
    if (fd >= 0) { dup2(fd, STDIN_FILENO); close(fd); }
    fd = open("nohup.out", O_WRONLY | O_CREAT | O_APPEND, 0666);
    if (fd >= 0) { dup2(fd, STDOUT_FILENO); dup2(fd, STDERR_FILENO); close(fd); }
    execvp(argv[1], argv + 1);
    bb_perror_msg("nohup: %s", argv[1]);
    return 1;
}

int applet_setsid(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("setsid: missing command"); return 1; }
    if (setsid() < 0) bb_perror_msg("setsid");
    execvp(argv[1], argv + 1);
    bb_perror_msg("setsid: %s", argv[1]);
    return 1;
}

int applet_setuidgid(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("setuidgid: missing operand"); return 1; }
    struct passwd *pw = getpwnam(argv[1]);
    if (!pw) { bb_error_msg("setuidgid: unknown user %s", argv[1]); return 1; }
    setgid(pw->pw_gid);
    setuid(pw->pw_uid);
    execvp(argv[2], argv + 2);
    bb_perror_msg("setuidgid: %s", argv[2]);
    return 1;
}

int applet_chpst(int argc, char **argv) {
    const char *user = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "u:")) != -1) {
        if (opt == 'u') user = optarg;
    }
    if (optind >= argc) { bb_error_msg("chpst: missing command"); return 1; }
    if (user) {
        struct passwd *pw = getpwnam(user);
        if (pw) { setgid(pw->pw_gid); setuid(pw->pw_uid); }
    }
    execvp(argv[optind], argv + optind);
    bb_perror_msg("chpst: %s", argv[optind]);
    return 1;
}

int applet_runsv(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("runsv: missing directory"); return 1; }
    chdir(argv[1]);
    while (1) {
        int pid = fork();
        if (pid == 0) {
            execlp("sh", "run", NULL);
            exit(1);
        }
        int status;
        waitpid(pid, &status, 0);
        sleep(1);
    }
    return 0;
}

int applet_runsvdir(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("runsvdir: missing directory"); return 1; }
    while (1) {
        DIR *d = opendir(argv[1]);
        if (!d) { sleep(5); continue; }
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            if (ent->d_name[0] == '.') continue;
            char path[PATH_MAX];
            snprintf(path, sizeof(path), "%s/%s/run", argv[1], ent->d_name);
            if (access(path, X_OK) == 0) {
                /* Simple: just check if runsv is running */
            }
        }
        closedir(d);
        sleep(5);
    }
    return 0;
}

int applet_sv(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("sv: missing operand"); return 1; }
    const char *cmd = argv[1];
    const char *service = argv[2];
    char path[PATH_MAX];

    if (strcmp(cmd, "start") == 0) {
        snprintf(path, sizeof(path), "%s/run", service);
        if (access(path, X_OK) == 0) {
            pid_t pid = fork();
            if (pid == 0) { execl(path, "run", NULL); exit(1); }
        }
    } else if (strcmp(cmd, "stop") == 0) {
        snprintf(path, sizeof(path), "%s/supervise/pid", service);
        FILE *fp = fopen(path, "r");
        if (fp) { int pid; fscanf(fp, "%d", &pid); kill(pid, SIGTERM); fclose(fp); }
    } else if (strcmp(cmd, "status") == 0) {
        snprintf(path, sizeof(path), "%s/supervise/pid", service);
        if (access(path, F_OK) == 0) printf("run: %s: (pid unknown) running\n", service);
        else printf("down: %s: 0s, normally up\n", service);
    }
    return 0;
}
