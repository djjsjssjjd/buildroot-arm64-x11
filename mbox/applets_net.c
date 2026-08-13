#include "lib.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/select.h>
#include <fcntl.h>
#include <signal.h>

int applet_wget(int argc, char **argv) {
    const char *url = NULL;
    const char *outfile = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "O:")) != -1) {
        if (opt == 'O') outfile = optarg;
    }
    if (optind >= argc) { bb_error_msg("wget: missing URL"); return 1; }
    url = argv[optind];

    /* Parse URL */
    char host[256] = "";
    char path[256] = "/";
    int port = 80;

    if (strncmp(url, "http://", 7) == 0) url += 7;

    char *slash = strchr(url, '/');
    if (slash) { *slash = '\0'; strcpy(path, slash + 1); *slash = '/'; }

    char *colon = strchr(url, ':');
    if (colon) { *colon = '\0'; port = atoi(colon + 1); }

    strcpy(host, url);

    struct hostent *he = gethostbyname(host);
    if (!he) { bb_error_msg("wget: unknown host %s", host); return 1; }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { bb_perror_msg("wget: socket"); return 1; }

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    memcpy(&addr.sin_addr, he->h_addr, he->h_length);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        bb_perror_msg("wget: connect");
        close(sock);
        return 1;
    }

    dprintf(sock, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: mbox/1.0\r\nConnection: close\r\n\r\n", path, host);

    int fd = STDOUT_FILENO;
    if (outfile) {
        fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (fd < 0) { bb_perror_msg("wget: %s", outfile); close(sock); return 1; }
    }

    char buf[4096];
    ssize_t n;
    int header = 1;
    while ((n = read(sock, buf, sizeof(buf))) > 0) {
        if (header) {
            char *end = memmem(buf, n, "\r\n\r\n", 4);
            if (end) {
                end += 4;
                write(fd, end, n - (end - buf));
                header = 0;
            }
        } else {
            write(fd, buf, n);
        }
    }

    close(sock);
    if (fd != STDOUT_FILENO) close(fd);
    return 0;
}

int applet_nc(int argc, char **argv) {
    int listen_mode = 0;
    int port = 0;
    int opt;
    while ((opt = getopt(argc, argv, "lp:")) != -1) {
        switch (opt) {
            case 'l': listen_mode = 1; break;
            case 'p': port = atoi(optarg); break;
        }
    }

    if (listen_mode) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        int yes = 1;
        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

        struct sockaddr_in addr = {0};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = INADDR_ANY;

        bind(sock, (struct sockaddr*)&addr, sizeof(addr));
        listen(sock, 1);

        struct sockaddr_in client;
        socklen_t len = sizeof(client);
        int csock = accept(sock, (struct sockaddr*)&client, &len);

        char buf[4096];
        fd_set fds;
        while (1) {
            FD_ZERO(&fds);
            FD_SET(STDIN_FILENO, &fds);
            FD_SET(csock, &fds);
            select(csock + 1, &fds, NULL, NULL, NULL);

            if (FD_ISSET(STDIN_FILENO, &fds)) {
                ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
                if (n <= 0) break;
                write(csock, buf, n);
            }
            if (FD_ISSET(csock, &fds)) {
                ssize_t n = read(csock, buf, sizeof(buf));
                if (n <= 0) break;
                write(STDOUT_FILENO, buf, n);
            }
        }
        close(csock);
        close(sock);
    } else {
        if (optind + 2 > argc) { bb_error_msg("nc: missing host/port"); return 1; }
        const char *host = argv[optind];
        port = atoi(argv[optind + 1]);

        struct hostent *he = gethostbyname(host);
        if (!he) { bb_error_msg("nc: unknown host %s", host); return 1; }

        int sock = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in addr = {0};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        memcpy(&addr.sin_addr, he->h_addr, he->h_length);

        if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            bb_perror_msg("nc: connect");
            close(sock);
            return 1;
        }

        char buf[4096];
        fd_set fds;
        while (1) {
            FD_ZERO(&fds);
            FD_SET(STDIN_FILENO, &fds);
            FD_SET(sock, &fds);
            select(sock + 1, &fds, NULL, NULL, NULL);

            if (FD_ISSET(STDIN_FILENO, &fds)) {
                ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
                if (n <= 0) break;
                write(sock, buf, n);
            }
            if (FD_ISSET(sock, &fds)) {
                ssize_t n = read(sock, buf, sizeof(buf));
                if (n <= 0) break;
                write(STDOUT_FILENO, buf, n);
            }
        }
        close(sock);
    }
    return 0;
}

/* Simple tar implementation */
#define TAR_BLOCK 512

struct tar_header {
    char name[100];
    char mode[8];
    char uid[8];
    char gid[8];
    char size[12];
    char mtime[12];
    char checksum[8];
    char type;
    char linkname[100];
    char magic[6];
    char version[2];
    char uname[32];
    char gname[32];
    char devmajor[8];
    char devminor[8];
    char prefix[155];
    char pad[12];
};

static unsigned long tar_octal(const char *s, size_t n) {
    unsigned long val = 0;
    for (size_t i = 0; i < n && s[i] >= '0' && s[i] <= '7'; i++)
        val = val * 8 + (s[i] - '0');
    return val;
}

static void tar_set_octal(char *s, size_t n, unsigned long val) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%0*lo", (int)n - 1, val);
    memcpy(s, buf, n - 1);
    s[n - 1] = ' ';
}

static int tar_checksum(struct tar_header *h) {
    memset(h->checksum, ' ', sizeof(h->checksum));
    unsigned sum = 0;
    for (size_t i = 0; i < sizeof(*h); i++)
        sum += ((unsigned char*)h)[i];
    tar_set_octal(h->checksum, sizeof(h->checksum), sum);
    return sum;
}

int applet_tar(int argc, char **argv) {
    int create = 0, extract = 0, list = 0, gzip = 0;
    const char *file = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "cxtf:z")) != -1) {
        switch (opt) {
            case 'c': create = 1; break;
            case 'x': extract = 1; break;
            case 't': list = 1; break;
            case 'f': file = optarg; break;
            case 'z': gzip = 1; break;
        }
    }

    if (!create && !extract && !list) { bb_error_msg("tar: must specify -c, -x, or -t"); return 1; }
    if (!file) { bb_error_msg("tar: -f required"); return 1; }
    if (gzip) { bb_error_msg("tar: gzip not supported"); return 1; }

    if (create) {
        FILE *fp = fopen(file, "wb");
        if (!fp) { bb_perror_msg("tar: %s", file); return 1; }

        for (int i = optind; i < argc; i++) {
            struct stat st;
            if (stat(argv[i], &st) < 0) continue;

            struct tar_header h = {0};
            strncpy(h.name, argv[i], sizeof(h.name) - 1);
            tar_set_octal(h.mode, sizeof(h.mode), st.st_mode & 0777);
            tar_set_octal(h.uid, sizeof(h.uid), st.st_uid);
            tar_set_octal(h.gid, sizeof(h.gid), st.st_gid);
            tar_set_octal(h.size, sizeof(h.size), S_ISDIR(st.st_mode) ? 0 : st.st_size);
            tar_set_octal(h.mtime, sizeof(h.mtime), st.st_mtime);
            h.type = S_ISDIR(st.st_mode) ? '5' : '0';
            memcpy(h.magic, "ustar", 6);
            tar_checksum(&h);

            fwrite(&h, sizeof(h), 1, fp);

            if (S_ISREG(st.st_mode) && st.st_size > 0) {
                FILE *in = fopen(argv[i], "rb");
                if (in) {
                    char buf[TAR_BLOCK];
                    size_t n, total = 0;
                    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
                        if (n < sizeof(buf)) memset(buf + n, 0, sizeof(buf) - n);
                        fwrite(buf, sizeof(buf), 1, fp);
                        total += n;
                    }
                    fclose(in);
                }
            }
        }

        char zero[TAR_BLOCK] = {0};
        fwrite(zero, sizeof(zero), 1, fp);
        fwrite(zero, sizeof(zero), 1, fp);
        fclose(fp);
    } else if (extract || list) {
        FILE *fp = fopen(file, "rb");
        if (!fp) { bb_perror_msg("tar: %s", file); return 1; }

        while (1) {
            struct tar_header h;
            if (fread(&h, sizeof(h), 1, fp) != 1) break;
            if (h.name[0] == '\0') break;

            unsigned long size = tar_octal(h.size, sizeof(h.size));
            unsigned long mode = tar_octal(h.mode, sizeof(h.mode));

            if (list) {
                printf("%c%c%c%c%c%c%c%c%c%c %s/%s %10lu %s\n",
                       h.type == '5' ? 'd' : '-',
                       (mode & 0400) ? 'r' : '-', (mode & 0200) ? 'w' : '-', (mode & 0100) ? 'x' : '-',
                       (mode & 0040) ? 'r' : '-', (mode & 0020) ? 'w' : '-', (mode & 0010) ? 'x' : '-',
                       (mode & 0004) ? 'r' : '-', (mode & 0002) ? 'w' : '-', (mode & 0001) ? 'x' : '-',
                       h.uname, h.gname, size, h.name);
            } else if (extract) {
                if (h.type == '5') {
                    mkdir(h.name, mode);
                } else {
                    FILE *out = fopen(h.name, "wb");
                    if (out) {
                        char buf[TAR_BLOCK];
                        size_t remain = size;
                        while (remain > 0) {
                            size_t n = fread(buf, 1, sizeof(buf), fp);
                            if (n == 0) break;
                            size_t w = (remain < n) ? remain : n;
                            fwrite(buf, 1, w, out);
                            remain -= w;
                        }
                        fclose(out);
                        chmod(h.name, mode);
                    }
                    /* Skip padding blocks */
                    size_t blocks = (size + TAR_BLOCK - 1) / TAR_BLOCK;
                    size_t padded = blocks * TAR_BLOCK;
                    if (padded > size) {
                        size_t skip = padded - size;
                        fseek(fp, skip, SEEK_CUR);
                    }
                }
            } else {
                size_t blocks = (size + TAR_BLOCK - 1) / TAR_BLOCK;
                fseek(fp, blocks * TAR_BLOCK, SEEK_CUR);
            }
        }
        fclose(fp);
    }
    return 0;
}

int applet_gzip(int argc, char **argv) {
    bb_error_msg("gzip: stub - use external gzip");
    return 1;
}

int applet_gunzip(int argc, char **argv) {
    bb_error_msg("gunzip: stub - use external gunzip");
    return 1;
}

int applet_bzip2(int argc, char **argv) {
    bb_error_msg("bzip2: stub");
    return 1;
}

int applet_bunzip2(int argc, char **argv) {
    bb_error_msg("bunzip2: stub");
    return 1;
}

int applet_zip(int argc, char **argv) {
    bb_error_msg("zip: stub");
    return 1;
}

int applet_unzip(int argc, char **argv) {
    bb_error_msg("unzip: stub");
    return 1;
}

int applet_cpio(int argc, char **argv) {
    bb_error_msg("cpio: stub");
    return 1;
}

int applet_ar(int argc, char **argv) {
    bb_error_msg("ar: stub");
    return 1;
}
