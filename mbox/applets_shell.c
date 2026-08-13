#include "lib.h"
#include <sys/wait.h>
#include <sys/resource.h>

static int do_exec(char **argv, int bg) {
    pid_t pid = fork();
    if (pid < 0) { bb_perror_msg("fork"); return 1; }
    if (pid == 0) {
        setpgid(0, 0);
        execvp(argv[0], argv);
        bb_perror_msg("%s", argv[0]);
        exit(127);
    }
    if (!bg) {
        int status;
        waitpid(pid, &status, 0);
        return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    }
    printf("[%d] %d\n", 1, pid);
    return 0;
}

static int do_pipeline(char **cmds, int ncmds) {
    int pipes[2], in_fd = 0;
    pid_t pids[ncmds];

    for (int i = 0; i < ncmds; i++) {
        if (i < ncmds - 1) pipe(pipes);

        pid_t pid = fork();
        if (pid == 0) {
            if (i > 0) { dup2(in_fd, STDIN_FILENO); close(in_fd); }
            if (i < ncmds - 1) { dup2(pipes[1], STDOUT_FILENO); close(pipes[0]); close(pipes[1]); }

            /* Parse redirections */
            char *args[64];
            int nargs = 0;
            char *p = cmds[i];
            while (*p) {
                while (isspace(*p)) p++;
                if (!*p) break;
                char *start = p;
                while (*p && !isspace(*p)) p++;
                char save = *p;
                *p = '\0';

                if (strcmp(start, ">") == 0 && *p) {
                    *p = save; while (isspace(*p)) p++;
                    start = p; while (*p && !isspace(*p)) p++;
                    save = *p; *p = '\0';
                    int fd = open(start, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    dup2(fd, STDOUT_FILENO); close(fd);
                } else if (strcmp(start, ">>") == 0 && *p) {
                    *p = save; while (isspace(*p)) p++;
                    start = p; while (*p && !isspace(*p)) p++;
                    save = *p; *p = '\0';
                    int fd = open(start, O_WRONLY | O_CREAT | O_APPEND, 0644);
                    dup2(fd, STDOUT_FILENO); close(fd);
                } else if (strcmp(start, "<") == 0 && *p) {
                    *p = save; while (isspace(*p)) p++;
                    start = p; while (*p && !isspace(*p)) p++;
                    save = *p; *p = '\0';
                    int fd = open(start, O_RDONLY);
                    dup2(fd, STDIN_FILENO); close(fd);
                } else {
                    args[nargs++] = start;
                }
                *p = save;
            }
            args[nargs] = NULL;

            execvp(args[0], args);
            bb_perror_msg("%s", args[0]);
            exit(127);
        }

        pids[i] = pid;
        if (i > 0) close(in_fd);
        if (i < ncmds - 1) { close(pipes[1]); in_fd = pipes[0]; }
    }

    int status = 0;
    for (int i = 0; i < ncmds; i++) {
        int st;
        waitpid(pids[i], &st, 0);
        if (i == ncmds - 1) status = WIFEXITED(st) ? WEXITSTATUS(st) : 1;
    }
    return status;
}

int applet_sh(int argc, char **argv) {
    char *prompt = "# ";
    if (getuid() != 0) prompt = "$ ";

    if (argc > 2 && strcmp(argv[1], "-c") == 0) {
        char *cmd = xstrdup(argv[2]);
        char *p = cmd;
        char *cmds[16];
        int ncmds = 0;

        while (*p) {
            cmds[ncmds] = p;
            char *pipe = strchr(p, '|');
            if (pipe) { *pipe = '\0'; p = pipe + 1; }
            else { p += strlen(p); }
            /* Trim */
            char *end = cmds[ncmds] + strlen(cmds[ncmds]) - 1;
            while (end > cmds[ncmds] && isspace(*end)) *end-- = '\0';
            ncmds++;
        }

        if (ncmds > 1) return do_pipeline(cmds, ncmds);

        /* Single command */
        char *args[64];
        int nargs = 0;
        char *save;
        char *tok = strtok_r(cmds[0], " \t", &save);
        while (tok && nargs < 63) {
            args[nargs++] = tok;
            tok = strtok_r(NULL, " \t", &save);
        }
        args[nargs] = NULL;

        if (nargs == 0) return 0;

        /* Check builtins */
        if (strcmp(args[0], "cd") == 0) {
            if (nargs < 2) chdir(getenv("HOME") ?: "/");
            else if (chdir(args[1]) < 0) bb_perror_msg("cd: %s", args[1]);
            return 0;
        }
        if (strcmp(args[0], "exit") == 0) exit(nargs > 1 ? atoi(args[1]) : 0);
        if (strcmp(args[0], "export") == 0) {
            if (nargs < 2) { extern char **environ; for (char **e = environ; *e; e++) printf("%s\n", *e); }
            else {
                char *eq = strchr(args[1], '=');
                if (eq) { *eq = '\0'; setenv(args[1], eq+1, 1); *eq = '='; }
                else setenv(args[1], "", 1);
            }
            return 0;
        }
        if (strcmp(args[0], "pwd") == 0) {
            char buf[PATH_MAX];
            printf("%s\n", getcwd(buf, sizeof(buf)));
            return 0;
        }
        if (strcmp(args[0], "alias") == 0) return 0;
        if (strcmp(args[0], "unalias") == 0) return 0;
        if (strcmp(args[0], "source") == 0 || strcmp(args[0], ".") == 0) {
            if (nargs < 2) { bb_error_msg("source: missing file"); return 1; }
            FILE *fp = fopen(args[1], "r");
            if (!fp) { bb_perror_msg("source: %s", args[1]); return 1; }
            char *line = NULL;
            size_t len = 0;
            while (getline(&line, &len, fp) > 0) {
                if (line[0] == '#' || line[0] == '\n') continue;
                if (line[strlen(line)-1] == '\n') line[strlen(line)-1] = '\0';
                char *sargs[] = {"sh", "-c", line, NULL};
                applet_sh(3, sargs);
            }
            free(line);
            fclose(fp);
            return 0;
        }

        int bg = 0;
        if (nargs > 1 && strcmp(args[nargs-1], "&") == 0) {
            args[--nargs] = NULL;
            bg = 1;
        }

        return do_exec(args, bg);
    }

    /* Interactive shell */
    while (1) {
        printf("%s", prompt);
        fflush(stdout);

        char *line = NULL;
        size_t len = 0;
        if (getline(&line, &len, stdin) <= 0) {
            free(line);
            break;
        }
        if (line[strlen(line)-1] == '\n') line[strlen(line)-1] = '\0';
        if (line[0] == '\0' || line[0] == '#') { free(line); continue; }

        char *sargs[] = {"sh", "-c", line, NULL};
        applet_sh(3, sargs);
        free(line);
    }
    return 0;
}

int applet_cd(int argc, char **argv) {
    const char *dir = (argc > 1) ? argv[1] : getenv("HOME") ?: "/";
    if (chdir(dir) < 0) { bb_perror_msg("cd: %s", dir); return 1; }
    return 0;
}

int applet_pwd(int argc, char **argv) {
    char buf[PATH_MAX];
    if (!getcwd(buf, sizeof(buf))) { bb_perror_msg("pwd"); return 1; }
    printf("%s\n", buf);
    return 0;
}

int applet_umask(int argc, char **argv) {
    if (argc > 1) {
        mode_t mask = strtol(argv[1], NULL, 8);
        umask(mask);
    } else {
        mode_t mask = umask(0);
        umask(mask);
        printf("%04o\n", mask);
    }
    return 0;
}

int applet_tee(int argc, char **argv) {
    int append = 0;
    int opt;
    while ((opt = getopt(argc, argv, "a")) != -1) {
        if (opt == 'a') append = 1;
    }

    int nfds = 0;
    int fds[64];
    fds[nfds++] = STDOUT_FILENO;

    for (int i = optind; i < argc && nfds < 63; i++) {
        int fd = open(argv[i], O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC), 0666);
        if (fd < 0) bb_perror_msg("tee: %s", argv[i]);
        else fds[nfds++] = fd;
    }

    char buf[4096];
    ssize_t n;
    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < nfds; i++) {
            write(fds[i], buf, n);
        }
    }

    for (int i = 1; i < nfds; i++) close(fds[i]);
    return 0;
}
