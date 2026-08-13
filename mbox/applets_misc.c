#include "lib.h"
#include <sys/reboot.h>

int applet_halt(int argc, char **argv) {
    sync();
    reboot(RB_HALT_SYSTEM);
    return 0;
}

int applet_reboot(int argc, char **argv) {
    sync();
    reboot(RB_AUTOBOOT);
    return 0;
}

int applet_poweroff(int argc, char **argv) {
    sync();
    reboot(RB_POWER_OFF);
    return 0;
}

int applet_mkfifo(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("mkfifo: missing operand"); return 1; }
    for (int i = 1; i < argc; i++) {
        if (mkfifo(argv[i], 0666) < 0) bb_perror_msg("mkfifo: %s", argv[i]);
    }
    return 0;
}

int applet_mknod(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("mknod: missing operand"); return 1; }
    mode_t mode = 0666;
    dev_t dev = 0;
    if (argc > 4) {
        int major = atoi(argv[3]);
        int minor = atoi(argv[4]);
        dev = makedev(major, minor);
    }

    int type = 0;
    if (argv[2][0] == 'b') type = S_IFBLK;
    else if (argv[2][0] == 'c' || argv[2][0] == 'u') type = S_IFCHR;
    else if (argv[2][0] == 'p') type = S_IFIFO;

    if (mknod(argv[1], mode | type, dev) < 0) {
        bb_perror_msg("mknod: %s", argv[1]);
        return 1;
    }
    return 0;
}

int applet_mktemp(int argc, char **argv) {
    int dir = 0;
    int opt;
    while ((opt = getopt(argc, argv, "d")) != -1) {
        if (opt == 'd') dir = 1;
    }

    const char *template = (optind < argc) ? argv[optind] : "/tmp/tmp.XXXXXX";
    char *t = xstrdup(template);

    if (dir) {
        if (!mkdtemp(t)) { bb_perror_msg("mktemp"); free(t); return 1; }
    } else {
        int fd = mkstemp(t);
        if (fd < 0) { bb_perror_msg("mktemp"); free(t); return 1; }
        close(fd);
    }
    printf("%s\n", t);
    free(t);
    return 0;
}

int applet_true(int argc, char **argv) { return 0; }
int applet_false(int argc, char **argv) { return 1; }

int applet_base64(int argc, char **argv) {
    int decode = 0;
    int opt;
    while ((opt = getopt(argc, argv, "d")) != -1) {
        if (opt == 'd') decode = 1;
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("base64: %s", argv[optind]); return 1; }

    static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    if (!decode) {
        unsigned char buf[3];
        size_t n;
        int col = 0;
        while ((n = fread(buf, 1, 3, fp)) > 0) {
            unsigned int val = buf[0] << 16;
            if (n > 1) val |= buf[1] << 8;
            if (n > 2) val |= buf[2];
            putchar(b64[(val >> 18) & 63]);
            putchar(b64[(val >> 12) & 63]);
            putchar(n > 1 ? b64[(val >> 6) & 63] : '=');
            putchar(n > 2 ? b64[val & 63] : '=');
            if ((col += 4) >= 76) { putchar('\n'); col = 0; }
        }
        if (col) putchar('\n');
    } else {
        /* Simple decode stub */
        int c;
        while ((c = fgetc(fp)) != EOF) {
            if (c == '=') break;
        }
    }
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_uudecode(int argc, char **argv) {
    bb_error_msg("uudecode: stub");
    return 1;
}

int applet_uuencode(int argc, char **argv) {
    bb_error_msg("uuencode: stub");
    return 1;
}

int applet_lzop(int argc, char **argv) {
    bb_error_msg("lzop: stub");
    return 1;
}

int applet_lzcat(int argc, char **argv) {
    bb_error_msg("lzcat: stub");
    return 1;
}

int applet_zcat(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("zcat: missing file"); return 1; }
    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) { bb_perror_msg("zcat: %s", argv[1]); return 1; }

    unsigned char magic[2];
    if (read(fd, magic, 2) != 2 || magic[0] != 0x1f || magic[1] != 0x8b) {
        bb_error_msg("zcat: %s: not gzip", argv[1]);
        close(fd);
        return 1;
    }
    bb_error_msg("zcat: gzip decompression not implemented");
    close(fd);
    return 1;
}

int applet_bzcat(int argc, char **argv) {
    bb_error_msg("bzcat: stub");
    return 1;
}

int applet_dc(int argc, char **argv) {
    bb_error_msg("dc: stub");
    return 1;
}

int applet_bc(int argc, char **argv) {
    bb_error_msg("bc: stub");
    return 1;
}

int applet_factor(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("factor: missing operand"); return 1; }
    for (int i = 1; i < argc; i++) {
        unsigned long long n = strtoull(argv[i], NULL, 0);
        printf("%llu:", n);
        for (unsigned long long p = 2; p * p <= n; p++) {
            while (n % p == 0) { printf(" %llu", p); n /= p; }
        }
        if (n > 1) printf(" %llu", n);
        printf("\n");
    }
    return 0;
}

int applet_shuf(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("shuf: %s", argv[1]); return 1; }

    char **lines = NULL;
    size_t nlines = 0, cap = 0;
    char *line = NULL;
    size_t len = 0;

    while (getline(&line, &len, fp) > 0) {
        if (nlines >= cap) {
            cap = cap ? cap * 2 : 64;
            lines = xrealloc(lines, cap * sizeof(char*));
        }
        lines[nlines++] = xstrdup(line);
    }
    free(line);
    if (fp != stdin) fclose(fp);

    srand(time(NULL));
    for (size_t i = nlines - 1; i > 0; i--) {
        size_t j = rand() % (i + 1);
        char *tmp = lines[i]; lines[i] = lines[j]; lines[j] = tmp;
    }

    for (size_t i = 0; i < nlines; i++) {
        printf("%s", lines[i]);
        free(lines[i]);
    }
    free(lines);
    return 0;
}

int applet_expand(int argc, char **argv) {
    int tabstop = 8;
    int opt;
    while ((opt = getopt(argc, argv, "t:")) != -1) {
        if (opt == 't') tabstop = atoi(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("expand: %s", argv[optind]); return 1; }

    int c, col = 0;
    while ((c = fgetc(fp)) != EOF) {
        if (c == '\t') {
            int spaces = tabstop - (col % tabstop);
            while (spaces--) { putchar(' '); col++; }
        } else {
            putchar(c);
            col++;
            if (c == '\n') col = 0;
        }
    }
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_unexpand(int argc, char **argv) {
    int tabstop = 8;
    int opt;
    while ((opt = getopt(argc, argv, "t:")) != -1) {
        if (opt == 't') tabstop = atoi(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("unexpand: %s", argv[optind]); return 1; }

    int c, col = 0, spaces = 0;
    while ((c = fgetc(fp)) != EOF) {
        if (c == ' ') {
            spaces++;
            col++;
            if (col % tabstop == 0) { putchar('\t'); spaces = 0; }
        } else {
            while (spaces--) putchar(' ');
            spaces = 0;
            putchar(c);
            col++;
            if (c == '\n') col = 0;
        }
    }
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_fold(int argc, char **argv) {
    int width = 80;
    int opt;
    while ((opt = getopt(argc, argv, "w:")) != -1) {
        if (opt == 'w') width = atoi(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("fold: %s", argv[optind]); return 1; }

    int c, col = 0;
    while ((c = fgetc(fp)) != EOF) {
        if (c == '\n') col = 0;
        else if (col >= width) { putchar('\n'); col = 0; }
        putchar(c);
        col++;
    }
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_fmt(int argc, char **argv) {
    int width = 75;
    int opt;
    while ((opt = getopt(argc, argv, "w:")) != -1) {
        if (opt == 'w') width = atoi(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("fmt: %s", argv[optind]); return 1; }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, fp) > 0) {
        if (line[strlen(line)-1] == '\n') line[strlen(line)-1] = '\0';
        char *p = line;
        while (*p) {
            int n = strlen(p);
            if (n > width) {
                char *sp = p + width;
                while (sp > p && !isspace(*sp)) sp--;
                if (sp == p) sp = p + width;
                printf("%.*s\n", (int)(sp - p), p);
                p = sp;
                while (isspace(*p)) p++;
            } else {
                printf("%s\n", p);
                break;
            }
        }
    }
    free(line);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_join(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("join: missing operand"); return 1; }
    bb_error_msg("join: stub");
    return 1;
}

int applet_paste(int argc, char **argv) {
    char delim = '\t';
    int opt;
    while ((opt = getopt(argc, argv, "d:")) != -1) {
        if (opt == 'd') delim = optarg[0];
    }

    if (optind >= argc) { bb_error_msg("paste: missing operand"); return 1; }

    int nfiles = argc - optind;
    FILE **fps = xmalloc(nfiles * sizeof(FILE*));
    for (int i = 0; i < nfiles; i++) {
        fps[i] = fopen(argv[optind + i], "r");
        if (!fps[i]) { bb_perror_msg("paste: %s", argv[optind + i]); }
    }

    while (1) {
        int done = 1;
        for (int i = 0; i < nfiles; i++) {
            if (i > 0) putchar(delim);
            if (!fps[i]) continue;
            char *line = NULL;
            size_t len = 0;
            if (getline(&line, &len, fps[i]) > 0) {
                if (line[strlen(line)-1] == '\n') line[strlen(line)-1] = '\0';
                printf("%s", line);
                done = 0;
            }
            free(line);
        }
        if (done) break;
        printf("\n");
    }

    for (int i = 0; i < nfiles; i++) if (fps[i]) fclose(fps[i]);
    free(fps);
    return 0;
}

int applet_split(int argc, char **argv) {
    long lines = 1000;
    int opt;
    while ((opt = getopt(argc, argv, "l:")) != -1) {
        if (opt == 'l') lines = atol(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("split: %s", argv[optind]); return 1; }

    const char *prefix = (optind + 1 < argc) ? argv[optind + 1] : "x";

    char *line = NULL;
    size_t len = 0;
    long count = 0;
    int fileno = 0;
    FILE *out = NULL;

    while (getline(&line, &len, fp) > 0) {
        if (count % lines == 0) {
            if (out) fclose(out);
            char fname[32];
            snprintf(fname, sizeof(fname), "%s%02d", prefix, fileno++);
            out = fopen(fname, "w");
        }
        fputs(line, out);
        count++;
    }

    free(line);
    if (out) fclose(out);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_csplit(int argc, char **argv) {
    bb_error_msg("csplit: stub");
    return 1;
}

int applet_strings(int argc, char **argv) {
    int minlen = 4;
    int opt;
    while ((opt = getopt(argc, argv, "n:")) != -1) {
        if (opt == 'n') minlen = atoi(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("strings: %s", argv[optind]); return 1; }

    int c;
    char buf[256];
    int pos = 0;
    while ((c = fgetc(fp)) != EOF) {
        if (isprint(c) || c == '\t' || c == '\n') {
            if (pos < sizeof(buf) - 1) buf[pos++] = c;
        } else {
            if (pos >= minlen) {
                buf[pos] = '\0';
                printf("%s\n", buf);
            }
            pos = 0;
        }
    }
    if (pos >= minlen) {
        buf[pos] = '\0';
        printf("%s\n", buf);
    }
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_sum(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("sum: %s", argv[1]); return 1; }

    unsigned long sum = 0;
    size_t blocks = 0;
    char buf[1024];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        for (size_t i = 0; i < n; i++) sum += (unsigned char)buf[i];
        blocks++;
    }
    printf("%lu %lu\n", sum % 65536, blocks);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_cksum(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("cksum: %s", argv[1]); return 1; }

    uint32_t crc = 0;
    int c;
    size_t len = 0;
    while ((c = fgetc(fp)) != EOF) {
        crc ^= (c << 8);
        for (int i = 0; i < 8; i++) {
            crc = (crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0);
        }
        len++;
    }
    printf("%u %zu\n", crc, len);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_comm(int argc, char **argv) {
    int suppress[3] = {0, 0, 0};
    int opt;
    while ((opt = getopt(argc, argv, "123")) != -1) {
        if (opt == '1') suppress[0] = 1;
        if (opt == '2') suppress[1] = 1;
        if (opt == '3') suppress[2] = 1;
    }
    if (optind + 2 > argc) { bb_error_msg("comm: missing operand"); return 1; }

    FILE *f1 = fopen(argv[optind], "r");
    FILE *f2 = fopen(argv[optind + 1], "r");
    if (!f1) { bb_perror_msg("comm: %s", argv[optind]); return 1; }
    if (!f2) { bb_perror_msg("comm: %s", argv[optind + 1]); fclose(f1); return 1; }

    char *l1 = NULL, *l2 = NULL;
    size_t n1 = 0, n2 = 0;
    ssize_t r1 = 0, r2 = 0;

    while ((r1 = getline(&l1, &n1, f1)) > 0 || (r2 = getline(&l2, &n2, f2)) > 0) {
        if (r1 > 0 && l1[r1-1] == '\n') l1[r1-1] = '\0';
        if (r2 > 0 && l2[r2-1] == '\n') l2[r2-1] = '\0';

        int cmp = (r1 <= 0) ? 1 : (r2 <= 0) ? -1 : strcmp(l1, l2);

        if (cmp == 0) {
            if (!suppress[2]) printf("\t\t%s\n", l1);
            r1 = r2 = 0;
        } else if (cmp < 0) {
            if (!suppress[0]) printf("%s\n", l1);
            r1 = 0;
        } else {
            if (!suppress[1]) printf("\t%s\n", l2);
            r2 = 0;
        }
    }

    free(l1); free(l2);
    fclose(f1); fclose(f2);
    return 0;
}

int applet_tsort(int argc, char **argv) {
    bb_error_msg("tsort: stub");
    return 1;
}

int applet_tty(int argc, char **argv) {
    char *t = ttyname(STDIN_FILENO);
    printf("%s\n", t ? t : "not a tty");
    return t ? 0 : 1;
}

int applet_stty(int argc, char **argv) {
    struct termios t;
    if (tcgetattr(STDIN_FILENO, &t) < 0) { bb_perror_msg("stty"); return 1; }

    printf("speed %d baud;\n", cfgetospeed(&t));
    printf("%s", (t.c_lflag & ECHO) ? "echo " : "-echo ");
    printf("%s", (t.c_lflag & ICANON) ? "icanon " : "-icanon ");
    printf("%s", (t.c_lflag & ISIG) ? "isig " : "-isig ");
    printf("\n");
    return 0;
}

int applet_reset(int argc, char **argv) {
    struct termios t;
    tcgetattr(STDIN_FILENO, &t);
    t.c_lflag |= ICANON | ECHO | ISIG;
    t.c_iflag |= ICRNL;
    t.c_oflag |= OPOST;
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    printf("\033c");
    return 0;
}
