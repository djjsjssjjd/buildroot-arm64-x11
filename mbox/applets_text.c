#include "lib.h"
#include <regex.h>

int applet_grep(int argc, char **argv) {
    int invert = 0, count = 0, quiet = 0;
    int opt;
    while ((opt = getopt(argc, argv, "vcq")) != -1) {
        switch (opt) {
            case 'v': invert = 1; break;
            case 'c': count = 1; break;
            case 'q': quiet = 1; break;
        }
    }
    if (optind >= argc) { bb_error_msg("grep: missing pattern"); return 1; }
    const char *pattern = argv[optind++];

    regex_t re;
    if (regcomp(&re, pattern, REG_EXTENDED | REG_NOSUB) != 0) {
        bb_error_msg("grep: invalid pattern"); return 1;
    }

    int nfiles = argc - optind;
    int total_matches = 0;

    for (int i = optind; i < argc || (i == optind && nfiles == 0); i++) {
        FILE *fp = (nfiles == 0) ? stdin : fopen(argv[i], "r");
        if (!fp) { bb_perror_msg("grep: %s", argv[i]); continue; }

        char *line = NULL;
        size_t len = 0;
        ssize_t n;
        int lineno = 0, matches = 0;

        while ((n = getline(&line, &len, fp)) > 0) {
            lineno++;
            if (line[n-1] == '\n') line[n-1] = '\0';
            int match = regexec(&re, line, 0, NULL, 0) == 0;
            if (invert) match = !match;
            if (match) {
                matches++;
                if (!count && !quiet) {
                    if (nfiles > 1) printf("%s:", argv[i]);
                    printf("%s\n", line);
                }
            }
        }
        free(line);
        if (nfiles > 0) fclose(fp);

        if (count && !quiet) {
            if (nfiles > 1) printf("%s:", argv[i]);
            printf("%d\n", matches);
        }
        total_matches += matches;
    }

    regfree(&re);
    return (total_matches == 0) ? 1 : 0;
}

int applet_head(int argc, char **argv) {
    long nlines = 10;
    int opt;
    while ((opt = getopt(argc, argv, "n:")) != -1) {
        if (opt == 'n') nlines = atol(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("head: %s", argv[optind]); return 1; }

    char *line = NULL;
    size_t len = 0;
    long count = 0;
    while (count < nlines && getline(&line, &len, fp) > 0) {
        printf("%s", line);
        count++;
    }
    free(line);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_tail(int argc, char **argv) {
    long nlines = 10;
    int opt;
    while ((opt = getopt(argc, argv, "n:")) != -1) {
        if (opt == 'n') nlines = atol(optarg);
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("tail: %s", argv[optind]); return 1; }

    char **ring = xmalloc(nlines * sizeof(char*));
    size_t *lens = xmalloc(nlines * sizeof(size_t));
    int idx = 0, filled = 0;

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, fp) > 0) {
        if (ring[idx]) free(ring[idx]);
        ring[idx] = xstrdup(line);
        lens[idx] = len;
        idx = (idx + 1) % nlines;
        if (idx == 0) filled = 1;
    }
    free(line);

    int start = filled ? idx : 0;
    int count = filled ? nlines : idx;
    for (int i = 0; i < count; i++) {
        int j = (start + i) % nlines;
        printf("%s", ring[j]);
        free(ring[j]);
    }
    free(ring);
    free(lens);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_wc(int argc, char **argv) {
    int lines = 0, words = 0, chars = 0;
    int opt;
    int show_lines = 1, show_words = 1, show_chars = 1;
    while ((opt = getopt(argc, argv, "lwc")) != -1) {
        switch (opt) {
            case 'l': show_words = show_chars = 0; break;
            case 'w': show_lines = show_chars = 0; break;
            case 'c': show_lines = show_words = 0; break;
        }
    }
    if (optind >= argc) {
        FILE *fp = stdin;
        int c, in_word = 0;
        while ((c = fgetc(fp)) != EOF) {
            chars++;
            if (c == '\n') lines++;
            if (isspace(c)) in_word = 0;
            else if (!in_word) { in_word = 1; words++; }
        }
        if (show_lines) printf("%d ", lines);
        if (show_words) printf("%d ", words);
        if (show_chars) printf("%d ", chars);
        printf("\n");
        return 0;
    }
    for (int i = optind; i < argc; i++) {
        FILE *fp = fopen(argv[i], "r");
        if (!fp) { bb_perror_msg("wc: %s", argv[i]); continue; }
        int l = 0, w = 0, c = 0, in_word = 0, ch;
        while ((ch = fgetc(fp)) != EOF) {
            c++;
            if (ch == '\n') l++;
            if (isspace(ch)) in_word = 0;
            else if (!in_word) { in_word = 1; w++; }
        }
        fclose(fp);
        if (show_lines) printf("%d ", l);
        if (show_words) printf("%d ", w);
        if (show_chars) printf("%d ", c);
        printf("%s\n", argv[i]);
    }
    return 0;
}

static int cmp_lines(const void *a, const void *b) {
    return strcmp(*(const char**)a, *(const char**)b);
}

int applet_sort(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("sort: %s", argv[1]); return 1; }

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

    qsort(lines, nlines, sizeof(char*), cmp_lines);

    for (size_t i = 0; i < nlines; i++) {
        printf("%s", lines[i]);
        free(lines[i]);
    }
    free(lines);
    return 0;
}

int applet_uniq(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("uniq: %s", argv[1]); return 1; }

    char *prev = NULL;
    size_t plen = 0;
    char *line = NULL;
    size_t len = 0;

    while (getline(&line, &len, fp) > 0) {
        if (!prev || strcmp(line, prev) != 0) {
            printf("%s", line);
            if (prev) free(prev);
            prev = xstrdup(line);
        }
    }
    free(line);
    if (prev) free(prev);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_cut(int argc, char **argv) {
    char delim = '\t';
    char *fields = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "d:f:")) != -1) {
        switch (opt) {
            case 'd': delim = optarg[0]; break;
            case 'f': fields = optarg; break;
        }
    }
    if (!fields) { bb_error_msg("cut: -f required"); return 1; }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("cut: %s", argv[optind]); return 1; }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, fp) > 0) {
        if (line[strlen(line)-1] == '\n') line[strlen(line)-1] = '\0';

        char *tok = line;
        int field = 1;
        int first = 1;
        char *f = xstrdup(fields);
        char *save;
        for (char *tok2 = strtok_r(f, ",", &save); tok2; tok2 = strtok_r(NULL, ",", &save)) {
            int start = atoi(tok2), end = start;
            char *dash = strchr(tok2, '-');
            if (dash) { *dash = '\0'; start = atoi(tok2); end = atoi(dash+1); if (end == 0) end = 999; }

            char *tmp = xstrdup(line);
            char *t = tmp;
            int fnum = 1;
            while (t) {
                char *next = strchr(t, delim);
                if (next) *next++ = '\0';
                if (fnum >= start && fnum <= end) {
                    if (!first) printf("%c", delim);
                    printf("%s", t);
                    first = 0;
                }
                t = next;
                fnum++;
            }
            free(tmp);
        }
        free(f);
        printf("\n");
    }
    free(line);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_tr(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("tr: missing operand"); return 1; }
    const char *set1 = argv[1];
    const char *set2 = (argc > 3) ? argv[2] : "";

    char map[256];
    for (int i = 0; i < 256; i++) map[i] = i;

    size_t l1 = strlen(set1), l2 = strlen(set2);
    for (size_t i = 0; i < l1 && i < l2; i++) {
        map[(unsigned char)set1[i]] = set2[i];
    }

    int c;
    while ((c = getchar()) != EOF) {
        putchar(map[(unsigned char)c]);
    }
    return 0;
}

int applet_sed(int argc, char **argv) {
    int in_place = 0;
    int opt;
    while ((opt = getopt(argc, argv, "i")) != -1) {
        if (opt == 'i') in_place = 1;
    }
    if (optind >= argc) { bb_error_msg("sed: missing script"); return 1; }
    const char *script = argv[optind++];

    /* Very simple sed: only handles s/old/new/g and s/old/new/ */
    if (script[0] != 's' || script[1] != '/') { bb_error_msg("sed: unsupported script"); return 1; }

    char delim = script[1];
    char *rest = xstrdup(script + 2);
    char *old = strtok(rest, &delim);
    char *new = strtok(NULL, &delim);
    char *flags = strtok(NULL, &delim);
    int global = (flags && strchr(flags, 'g'));

    if (!old || !new) { bb_error_msg("sed: invalid script"); free(rest); return 1; }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r+") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("sed: %s", argv[optind]); free(rest); return 1; }

    FILE *out = stdout;
    if (in_place && fp != stdin) {
        char tmpname[PATH_MAX];
        snprintf(tmpname, sizeof(tmpname), "%s.sedtmp", argv[optind]);
        out = fopen(tmpname, "w");
    }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, fp) > 0) {
        char *p = line;
        while ((p = strstr(p, old)) != NULL) {
            *p = '\0';
            fprintf(out, "%s%s", line, new);
            p += strlen(old);
            line = p;
            if (!global) break;
        }
        fprintf(out, "%s", line);
    }
    free(line);

    if (in_place && fp != stdin) {
        fclose(out);
        fclose(fp);
        char tmpname[PATH_MAX];
        snprintf(tmpname, sizeof(tmpname), "%s.sedtmp", argv[optind]);
        rename(tmpname, argv[optind]);
    } else if (fp != stdin) {
        fclose(fp);
    }
    free(rest);
    return 0;
}

int applet_awk(int argc, char **argv) {
    if (argc < 2) { bb_error_msg("awk: missing program"); return 1; }
    const char *prog = argv[1];
    FILE *fp = (argc > 2) ? fopen(argv[2], "r") : stdin;
    if (!fp && argc > 2) { bb_perror_msg("awk: %s", argv[2]); return 1; }

    /* Very minimal awk: supports {print $1}, {print}, $1 == "val" */
    int print_field = 0, print_all = 0, has_cond = 0;
    char cond_field[32] = "", cond_val[256] = "";

    if (strstr(prog, "{print}")) print_all = 1;
    else if (strstr(prog, "{print $0}")) print_all = 1;
    else {
        char *p = strstr(prog, "{print $");
        if (p) print_field = atoi(p + 8);
    }

    char *c = strstr(prog, "$");
    if (c && strstr(c, "==")) {
        has_cond = 1;
        sscanf(c, "$%31s == %255s", cond_field, cond_val);
        char *q = strchr(cond_val, '\"');
        if (q) { memmove(cond_val, q+1, strlen(q)); q = strchr(cond_val, '\"'); if (q) *q = '\0'; }
    }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, fp) > 0) {
        if (line[strlen(line)-1] == '\n') line[strlen(line)-1] = '\0';

        if (has_cond) {
            char *fields[32] = {0};
            char *tmp = xstrdup(line);
            int nf = 0;
            char *t = tmp, *save;
            while ((fields[nf] = strtok_r(t, " \t", &save)) && nf < 31) { t = NULL; nf++; }
            int fnum = atoi(cond_field);
            if (fnum > 0 && fnum <= nf && strcmp(fields[fnum-1], cond_val) != 0) { free(tmp); continue; }
            free(tmp);
        }

        if (print_all) {
            printf("%s\n", line);
        } else if (print_field > 0) {
            char *tmp = xstrdup(line);
            char *t = tmp, *save;
            int f = 1;
            while (f < print_field && (t = strtok_r(t, " \t", &save))) { t = NULL; f++; }
            char *field = strtok_r(t, " \t", &save);
            if (field) printf("%s\n", field);
            free(tmp);
        }
    }
    free(line);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_diff(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("diff: missing operand"); return 1; }
    FILE *f1 = fopen(argv[1], "r");
    FILE *f2 = fopen(argv[2], "r");
    if (!f1) { bb_perror_msg("diff: %s", argv[1]); return 1; }
    if (!f2) { bb_perror_msg("diff: %s", argv[2]); fclose(f1); return 1; }

    char *l1 = NULL, *l2 = NULL;
    size_t n1 = 0, n2 = 0;
    int line = 1, diff = 0;

    while (1) {
        ssize_t r1 = getline(&l1, &n1, f1);
        ssize_t r2 = getline(&l2, &n2, f2);
        if (r1 < 0 && r2 < 0) break;
        if (r1 < 0) { printf("+%d: %s", line, l2); diff = 1; }
        else if (r2 < 0) { printf("-%d: %s", line, l1); diff = 1; }
        else if (strcmp(l1, l2) != 0) { printf("%dc%d\n< %s\n---\n> %s\n", line, line, l1, l2); diff = 1; }
        line++;
    }

    free(l1); free(l2);
    fclose(f1); fclose(f2);
    return diff;
}

int applet_cmp(int argc, char **argv) {
    if (argc < 3) { bb_error_msg("cmp: missing operand"); return 1; }
    int fd1 = open(argv[1], O_RDONLY);
    int fd2 = open(argv[2], O_RDONLY);
    if (fd1 < 0) { bb_perror_msg("cmp: %s", argv[1]); return 1; }
    if (fd2 < 0) { bb_perror_msg("cmp: %s", argv[2]); close(fd1); return 1; }

    char b1[4096], b2[4096];
    ssize_t n1, n2;
    off_t pos = 0;
    while ((n1 = read(fd1, b1, sizeof(b1))) > 0 && (n2 = read(fd2, b2, sizeof(b2))) > 0) {
        ssize_t n = (n1 < n2) ? n1 : n2;
        for (ssize_t i = 0; i < n; i++) {
            if (b1[i] != b2[i]) {
                printf("%s %s differ: byte %lld, line %lld\n", argv[1], argv[2], (long long)(pos + i + 1), (long long)1);
                close(fd1); close(fd2);
                return 1;
            }
        }
        pos += n;
        if (n1 != n2) {
            printf("cmp: EOF on %s\n", (n1 < n2) ? argv[1] : argv[2]);
            close(fd1); close(fd2);
            return 1;
        }
    }
    close(fd1); close(fd2);
    return 0;
}

int applet_rev(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("rev: %s", argv[1]); return 1; }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, fp) > 0) {
        size_t n = strlen(line);
        if (n > 0 && line[n-1] == '\n') n--;
        for (size_t i = n; i > 0; i--) putchar(line[i-1]);
        printf("\n");
    }
    free(line);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_tac(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("tac: %s", argv[1]); return 1; }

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

    for (ssize_t i = nlines - 1; i >= 0; i--) {
        printf("%s", lines[i]);
        free(lines[i]);
    }
    free(lines);
    return 0;
}

int applet_nl(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "r") : stdin;
    if (!fp && argc > 1) { bb_perror_msg("nl: %s", argv[1]); return 1; }

    int n = 1;
    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, fp) > 0) {
        printf("%6d  %s", n++, line);
    }
    free(line);
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_od(int argc, char **argv) {
    const char *fmt = "o";
    int opt;
    while ((opt = getopt(argc, argv, "A:t:")) != -1) {
        if (opt == 't') fmt = optarg;
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("od: %s", argv[optind]); return 1; }

    unsigned char buf[16];
    size_t off = 0;
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        printf("%07zx ", off);
        for (size_t i = 0; i < n; i++) {
            if (fmt[0] == 'x') printf(" %02x", buf[i]);
            else if (fmt[0] == 'c') printf(" %3c", isprint(buf[i]) ? buf[i] : '.');
            else printf(" %04o", buf[i]);
        }
        printf("\n");
        off += n;
    }
    if (fp != stdin) fclose(fp);
    return 0;
}

int applet_hexdump(int argc, char **argv) {
    int canonical = 0;
    int opt;
    while ((opt = getopt(argc, argv, "C")) != -1) {
        if (opt == 'C') canonical = 1;
    }

    FILE *fp = (optind < argc) ? fopen(argv[optind], "r") : stdin;
    if (!fp && optind < argc) { bb_perror_msg("hexdump: %s", argv[optind]); return 1; }

    unsigned char buf[16];
    size_t off = 0;
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        printf("%08zx  ", off);
        for (size_t i = 0; i < 16; i++) {
            if (i < n) printf("%02x ", buf[i]);
            else printf("   ");
            if (i == 7) printf(" ");
        }
        if (canonical) {
            printf(" |");
            for (size_t i = 0; i < n; i++) {
                printf("%c", isprint(buf[i]) ? buf[i] : '.');
            }
            printf("|");
        }
        printf("\n");
        off += n;
    }
    if (fp != stdin) fclose(fp);
    return 0;
}
