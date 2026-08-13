#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libgen.h>
#include "lib.h"

/* Applet declarations */
#define APPLET(name) extern int applet_##name(int argc, char **argv)

APPLET(cat); APPLET(cp); APPLET(mv); APPLET(rm); APPLET(ln);
APPLET(ls); APPLET(mkdir); APPLET(rmdir); APPLET(touch); APPLET(chmod);
APPLET(chown); APPLET(echo); APPLET(printf); APPLET(yes); APPLET(test);
APPLET(dd); APPLET(basename); APPLET(dirname); APPLET(readlink); APPLET(realpath);
APPLET(stat); APPLET(sync); APPLET(truncate); APPLET(install); APPLET(md5sum);
APPLET(sha256sum); APPLET(grep); APPLET(head); APPLET(tail); APPLET(wc);
APPLET(sort); APPLET(uniq); APPLET(cut); APPLET(tr); APPLET(sed);
APPLET(awk); APPLET(diff); APPLET(cmp); APPLET(rev); APPLET(tac);
APPLET(nl); APPLET(od); APPLET(hexdump); APPLET(ps); APPLET(kill);
APPLET(killall); APPLET(sleep); APPLET(nice); APPLET(uptime); APPLET(free);
APPLET(watch); APPLET(uname); APPLET(hostname); APPLET(id); APPLET(whoami);
APPLET(date); APPLET(cal); APPLET(seq); APPLET(env); APPLET(clear);
APPLET(dmesg); APPLET(df); APPLET(du); APPLET(mount); APPLET(umount);
APPLET(find); APPLET(which); APPLET(xargs); APPLET(sh); APPLET(cd);
APPLET(pwd); APPLET(umask); APPLET(tee); APPLET(halt); APPLET(reboot);
APPLET(poweroff); APPLET(mkfifo); APPLET(mknod); APPLET(mktemp); APPLET(true);
APPLET(false); APPLET(logname); APPLET(groups); APPLET(users); APPLET(who);
APPLET(w); APPLET(last); APPLET(mesg); APPLET(wall); APPLET(write);
APPLET(su); APPLET(sudo); APPLET(chroot); APPLET(nohup); APPLET(setsid);
APPLET(setuidgid); APPLET(chpst); APPLET(runsv); APPLET(runsvdir); APPLET(sv);
APPLET(wget); APPLET(nc); APPLET(tar); APPLET(gzip); APPLET(gunzip);
APPLET(bzip2); APPLET(bunzip2); APPLET(zip); APPLET(unzip); APPLET(cpio);
APPLET(ar); APPLET(base64); APPLET(uudecode); APPLET(uuencode); APPLET(lzop);
APPLET(lzcat); APPLET(zcat); APPLET(bzcat); APPLET(dc); APPLET(bc);
APPLET(factor); APPLET(shuf); APPLET(expand); APPLET(unexpand); APPLET(fold);
APPLET(fmt); APPLET(join); APPLET(paste); APPLET(split); APPLET(csplit);
APPLET(strings); APPLET(sum); APPLET(cksum); APPLET(comm); APPLET(tsort);
APPLET(tty); APPLET(stty); APPLET(reset); APPLET(clear); APPLET(reset);
APPLET(reset); APPLET(reset); APPLET(reset); APPLET(reset); APPLET(reset);

/* Applet table */
typedef struct {
    const char *name;
    int (*func)(int argc, char **argv);
    const char *usage;
} applet_t;

static applet_t applets[] = {
    {"cat", applet_cat, "cat [FILE]..."},
    {"cp", applet_cp, "cp [-r] SOURCE DEST"},
    {"mv", applet_mv, "mv SOURCE DEST"},
    {"rm", applet_rm, "rm [-rf] FILE..."},
    {"ln", applet_ln, "ln [-s] TARGET LINK"},
    {"ls", applet_ls, "ls [-la] [FILE]..."},
    {"mkdir", applet_mkdir, "mkdir [-p] DIR..."},
    {"rmdir", applet_rmdir, "rmdir DIR..."},
    {"touch", applet_touch, "touch FILE..."},
    {"chmod", applet_chmod, "chmod MODE FILE..."},
    {"chown", applet_chown, "chown OWNER FILE..."},
    {"echo", applet_echo, "echo [STRING]..."},
    {"printf", applet_printf, "printf FORMAT [ARG]..."},
    {"yes", applet_yes, "yes [STRING]"},
    {"test", applet_test, "test EXPRESSION"},
    {"dd", applet_dd, "dd [if=FILE] [of=FILE] [bs=N] [count=N]"},
    {"basename", applet_basename, "basename PATH [SUFFIX]"},
    {"dirname", applet_dirname, "dirname PATH"},
    {"readlink", applet_readlink, "readlink [-f] FILE"},
    {"realpath", applet_realpath, "realpath FILE..."},
    {"stat", applet_stat, "stat FILE..."},
    {"sync", applet_sync, "sync"},
    {"truncate", applet_truncate, "truncate [-s SIZE] FILE..."},
    {"install", applet_install, "install [-m MODE] SOURCE DEST"},
    {"md5sum", applet_md5sum, "md5sum FILE..."},
    {"sha256sum", applet_sha256sum, "sha256sum FILE..."},
    {"grep", applet_grep, "grep PATTERN [FILE]..."},
    {"head", applet_head, "head [-n N] [FILE]..."},
    {"tail", applet_tail, "tail [-n N] [FILE]..."},
    {"wc", applet_wc, "wc [-lwc] [FILE]..."},
    {"sort", applet_sort, "sort [FILE]..."},
    {"uniq", applet_uniq, "uniq [FILE]..."},
    {"cut", applet_cut, "cut [-d DELIM] [-f FIELDS] [FILE]..."},
    {"tr", applet_tr, "tr SET1 [SET2]"},
    {"sed", applet_sed, "sed [-i] 's/old/new/g' [FILE]..."},
    {"awk", applet_awk, "awk 'PATTERN {ACTION}' [FILE]..."},
    {"diff", applet_diff, "diff FILE1 FILE2"},
    {"cmp", applet_cmp, "cmp FILE1 FILE2"},
    {"rev", applet_rev, "rev [FILE]..."},
    {"tac", applet_tac, "tac [FILE]..."},
    {"nl", applet_nl, "nl [FILE]..."},
    {"od", applet_od, "od [-A x] [-t x1] [FILE]..."},
    {"hexdump", applet_hexdump, "hexdump [-C] [FILE]..."},
    {"ps", applet_ps, "ps"},
    {"kill", applet_kill, "kill [-9] PID..."},
    {"killall", applet_killall, "killall NAME..."},
    {"sleep", applet_sleep, "sleep N"},
    {"nice", applet_nice, "nice [-n N] COMMAND"},
    {"uptime", applet_uptime, "uptime"},
    {"free", applet_free, "free"},
    {"watch", applet_watch, "watch [-n N] COMMAND"},
    {"uname", applet_uname, "uname [-a]"},
    {"hostname", applet_hostname, "hostname [NAME]"},
    {"id", applet_id, "id [USER]"},
    {"whoami", applet_whoami, "whoami"},
    {"date", applet_date, "date [+FORMAT]"},
    {"cal", applet_cal, "cal [[MONTH] YEAR]"},
    {"seq", applet_seq, "seq [FIRST] [INC] LAST"},
    {"env", applet_env, "env [-i] [NAME=VALUE]... [COMMAND]"},
    {"clear", applet_clear, "clear"},
    {"dmesg", applet_dmesg, "dmesg"},
    {"df", applet_df, "df [-h] [FILE]..."},
    {"du", applet_du, "du [-sh] [FILE]..."},
    {"mount", applet_mount, "mount [-t TYPE] DEVICE DIR"},
    {"umount", applet_umount, "umount DIR..."},
    {"find", applet_find, "find [DIR] [-name PATTERN]"},
    {"which", applet_which, "which COMMAND..."},
    {"xargs", applet_xargs, "xargs [COMMAND]..."},
    {"sh", applet_sh, "sh [-c COMMAND]"},
    {"cd", applet_cd, "cd DIR"},
    {"pwd", applet_pwd, "pwd"},
    {"umask", applet_umask, "umask [MODE]"},
    {"tee", applet_tee, "tee [-a] FILE..."},
    {"halt", applet_halt, "halt"},
    {"reboot", applet_reboot, "reboot"},
    {"poweroff", applet_poweroff, "poweroff"},
    {"mkfifo", applet_mkfifo, "mkfifo PATH..."},
    {"mknod", applet_mknod, "mknod NAME TYPE [MAJOR MINOR]"},
    {"mktemp", applet_mktemp, "mktemp [-d] [TEMPLATE]"},
    {"true", applet_true, "true"},
    {"false", applet_false, "false"},
    {"logname", applet_logname, "logname"},
    {"groups", applet_groups, "groups [USER]"},
    {"users", applet_users, "users"},
    {"who", applet_who, "who"},
    {"w", applet_w, "w"},
    {"last", applet_last, "last"},
    {"mesg", applet_mesg, "mesg [y|n]"},
    {"wall", applet_wall, "wall [MESSAGE]"},
    {"write", applet_write, "write USER TTY"},
    {"su", applet_su, "su [-] [USER]"},
    {"sudo", applet_sudo, "sudo COMMAND"},
    {"chroot", applet_chroot, "chroot DIR [COMMAND]..."},
    {"nohup", applet_nohup, "nohup COMMAND"},
    {"setsid", applet_setsid, "setsid COMMAND"},
    {"setuidgid", applet_setuidgid, "setuidgid USER COMMAND"},
    {"chpst", applet_chpst, "chpst [-u USER] COMMAND"},
    {"runsv", applet_runsv, "runsv DIR"},
    {"runsvdir", applet_runsvdir, "runsvdir DIR"},
    {"sv", applet_sv, "sv COMMAND SERVICE"},
    {"wget", applet_wget, "wget [-O FILE] URL"},
    {"nc", applet_nc, "nc [-l] [-p PORT] [HOST] [PORT]"},
    {"tar", applet_tar, "tar [-c|-x] [-f FILE] [-z] [FILE]..."},
    {"gzip", applet_gzip, "gzip [-d] [FILE]..."},
    {"gunzip", applet_gunzip, "gunzip [FILE]..."},
    {"bzip2", applet_bzip2, "bzip2 [-d] [FILE]..."},
    {"bunzip2", applet_bunzip2, "bunzip2 [FILE]..."},
    {"zip", applet_zip, "zip FILE ZIPFILE..."},
    {"unzip", applet_unzip, "unzip FILE"},
    {"cpio", applet_cpio, "cpio [-i|-o]"},
    {"ar", applet_ar, "ar [-r|-x|-t] ARCHIVE [FILE]..."},
    {"base64", applet_base64, "base64 [-d] [FILE]..."},
    {"uudecode", applet_uudecode, "uudecode [FILE]..."},
    {"uuencode", applet_uuencode, "uuencode [FILE] NAME"},
    {"lzop", applet_lzop, "lzop [-d] [FILE]..."},
    {"lzcat", applet_lzcat, "lzcat [FILE]..."},
    {"zcat", applet_zcat, "zcat [FILE]..."},
    {"bzcat", applet_bzcat, "bzcat [FILE]..."},
    {"dc", applet_dc, "dc"},
    {"bc", applet_bc, "bc [FILE]..."},
    {"factor", applet_factor, "factor [NUMBER]..."},
    {"shuf", applet_shuf, "shuf [FILE]..."},
    {"expand", applet_expand, "expand [-t N] [FILE]..."},
    {"unexpand", applet_unexpand, "unexpand [-t N] [FILE]..."},
    {"fold", applet_fold, "fold [-w N] [FILE]..."},
    {"fmt", applet_fmt, "fmt [-w N] [FILE]..."},
    {"join", applet_join, "join [-1 N] [-2 N] FILE1 FILE2"},
    {"paste", applet_paste, "paste [-d DELIM] [FILE]..."},
    {"split", applet_split, "split [-l N] [FILE [PREFIX]]"},
    {"csplit", applet_csplit, "csplit FILE PATTERN..."},
    {"strings", applet_strings, "strings [-n N] [FILE]..."},
    {"sum", applet_sum, "sum [FILE]..."},
    {"cksum", applet_cksum, "cksum [FILE]..."},
    {"comm", applet_comm, "comm [-123] FILE1 FILE2"},
    {"tsort", applet_tsort, "tsort [FILE]..."},
    {"tty", applet_tty, "tty"},
    {"stty", applet_stty, "stty [SETTING]..."},
    {"reset", applet_reset, "reset"},
    {NULL, NULL, NULL}
};

int main(int argc, char **argv) {
    char *name = basename(argv[0]);

    /* If called as mbox or mbox-static, shift args */
    if (strcmp(name, "mbox") == 0 || strcmp(name, "mbox-static") == 0 ||
        strcmp(name, "busybox") == 0 || strcmp(name, "bb") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Usage: %s APPLET [ARGS]...\n", argv[0]);
            fprintf(stderr, "\nAvailable applets:\n");
            for (applet_t *a = applets; a->name; a++) {
                fprintf(stderr, "  %-12s %s\n", a->name, a->usage);
            }
            return 1;
        }
        name = argv[1];
        argv++;
        argc--;
    }

    for (applet_t *a = applets; a->name; a++) {
        if (strcmp(name, a->name) == 0) {
            return a->func(argc, argv);
        }
    }

    fprintf(stderr, "%s: applet not found\n", name);
    return 127;
}
