/* microos.c — single-binary Unix-like OS for ARM64 Termux/QEMU
 * Compile once, symlink everything. ~2500 lines.
 */
#define _GNU_SOURCE

/* ======================== ULIBC ======================== */
typedef unsigned long size_t;
typedef long ssize_t;
typedef int pid_t;
typedef unsigned int uid_t, gid_t, mode_t;
typedef long off_t;
typedef long time_t;

#define NULL ((void*)0)
#define O_RDONLY 0x0000
#define O_WRONLY 0x0001
#define O_RDWR   0x0002
#define O_CREAT  0x0040
#define O_TRUNC  0x0200
#define O_APPEND 0x0400
#define O_DIRECTORY 0x010000
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

#define S_IRWXU 00700
#define S_IFDIR 0040000
#define S_IFREG 0100000
#define S_IFLNK 0120000
#define S_IFMT  0170000

struct stat {
    unsigned long st_dev, st_ino;
    unsigned int  st_mode, st_nlink, st_uid, st_gid;
    unsigned long st_rdev;
    long st_size, st_blksize, st_blocks;
    long st_atime, st_mtime, st_ctime;
};

struct dirent {
    unsigned long d_ino;
    long d_off;
    unsigned short d_reclen;
    char d_name[256];
};

struct timespec { time_t tv_sec; long tv_nsec; };

/* --- ARM64 syscalls --- */
#define S0(n) ({ long x8=n,x0; __asm__ volatile("svc #0":"=r"(x0):"r"(x8)); x0; })
#define S1(n,a) ({ long x8=n,x0=(long)(a); __asm__ volatile("svc #0":"=r"(x0):"r"(x8),"r"(x0):"memory"); x0; })
#define S2(n,a,b) ({ long x8=n,x0=(long)(a),x1=(long)(b); __asm__ volatile("svc #0":"=r"(x0):"r"(x8),"r"(x0),"r"(x1):"memory"); x0; })
#define S3(n,a,b,c) ({ long x8=n,x0=(long)(a),x1=(long)(b),x2=(long)(c); __asm__ volatile("svc #0":"=r"(x0):"r"(x8),"r"(x0),"r"(x1),"r"(x2):"memory"); x0; })
#define S4(n,a,b,c,d) ({ long x8=n,x0=(long)(a),x1=(long)(b),x2=(long)(c),x3=(long)(d); __asm__ volatile("svc #0":"=r"(x0):"r"(x8),"r"(x0),"r"(x1),"r"(x2),"r"(x3):"memory"); x0; })
#define S5(n,a,b,c,d,e) ({ long x8=n,x0=(long)(a),x1=(long)(b),x2=(long)(c),x3=(long)(d),x4=(long)(e); __asm__ volatile("svc #0":"=r"(x0):"r"(x8),"r"(x0),"r"(x1),"r"(x2),"r"(x3),"r"(x4):"memory"); x0; })
#define S6(n,a,b,c,d,e,f) ({ long x8=n,x0=(long)(a),x1=(long)(b),x2=(long)(c),x3=(long)(d),x4=(long)(e),x5=(long)(f); __asm__ volatile("svc #0":"=r"(x0):"r"(x8),"r"(x0),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory"); x0; })

static long sys_read(int fd,void*b,size_t n){return S3(63,fd,b,n);}
static long sys_write(int fd,const void*b,size_t n){return S3(64,fd,b,n);}
static long sys_open(const char*p,int f,mode_t m){return S3(56,p,f,m);}
static long sys_close(int fd){return S1(57,fd);}
static long sys_lseek(int fd,off_t o,int w){return S3(62,fd,o,w);}
static long sys_exit(int s){return S1(93,s);}
static long sys_fork(void){return S0(220);}
static long sys_execve(const char*p,char*const a[],char*const e[]){return S3(221,p,a,e);}
static long sys_wait4(pid_t pid,int*w,int o,void*r){return S4(260,pid,w,o,r);}
static long sys_getpid(void){return S0(172);}
static long sys_kill(pid_t p,int s){return S2(129,p,s);}
static long sys_chdir(const char*p){return S1(49,p);}
static long sys_getcwd(char*b,size_t n){return S2(17,b,n);}
static long sys_mkdir(const char*p,mode_t m){return S2(1030,p,m);}
static long sys_rmdir(const char*p){return S1(1031,p);}
static long sys_unlink(const char*p){return S1(1035,p);}
static long sys_rename(const char*o,const char*n){return S2(1038,o,n);}
static long sys_stat(const char*p,struct stat*s){return S2(1039,p,s);}
static long sys_fstat(int fd,struct stat*s){return S2(80,fd,s);}
static long sys_lstat(const char*p,struct stat*s){return S2(1040,p,s);}
static long sys_getdents64(int fd,struct dirent*d,size_t n){return S3(61,fd,d,n);}
static long sys_mmap(void*a,size_t l,int p,int f,int fd,off_t o){return S6(222,a,l,p,f,fd,o);}
static long sys_munmap(void*a,size_t l){return S2(215,a,l);}
static long sys_chmod(const char*p,mode_t m){return S2(53,p,m);}
static long sys_chown(const char*p,uid_t o,gid_t g){return S3(54,p,o,g);}
static long sys_symlink(const char*t,const char*l){return S2(1037,t,l);}
static long sys_readlink(const char*p,char*b,size_t n){return S3(1039,p,b,n);}
static long sys_mount(const char*s,const char*t,const char*f,unsigned long fl,const void*d){return S5(40,s,t,f,fl,d);}
static long sys_umount2(const char*t,int f){return S2(39,t,f);}
static long sys_nanosleep(const struct timespec*r,struct timespec*rem){return S2(101,r,rem);}
static long sys_getuid(void){return S0(174);}
static long sys_access(const char*p,int m){return S2(1033,p,m);}
static long sys_dup2(int o,int n){return S2(24,o,n);}
static long sys_pipe(int p[2]){return S1(59,p);}
static long sys_ioctl(int fd,unsigned long req,void*a){return S3(29,fd,req,a);}

/* --- string / mem --- */
static size_t strlen(const char*s){size_t n=0;while(s[n])n++;return n;}
static int strcmp(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return*(unsigned char*)a-*(unsigned char*)b;}
static int strncmp(const char*a,const char*b,size_t n){while(n&&*a&&*a==*b){a++;b++;n--;}return n?(*(unsigned char*)a-*(unsigned char*)b):0;}
static char*strcpy(char*d,const char*s){char*p=d;while((*p++=*s++));return d;}
static char*strncpy(char*d,const char*s,size_t n){size_t i;for(i=0;i<n&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;return d;}
static char*strcat(char*d,const char*s){char*p=d;while(*p)p++;while((*p++=*s++));return d;}
static char*strchr(const char*s,int c){while(*s){if(*s==c)return(char*)s;s++;}return NULL;}
static char*strrchr(const char*s,int c){const char*last=NULL;while(*s){if(*s==c)last=s;s++;}return(char*)last;}
static char*strstr(const char*h,const char*n){size_t nl=strlen(n);if(!nl)return(char*)h;for(;*h;h++)if(!strncmp(h,n,nl))return(char*)h;return NULL;}
static void*memcpy(void*d,const void*s,size_t n){char*dd=d;const char*ss=s;while(n--)*dd++=*ss++;return d;}
static void*memset(void*s,int c,size_t n){unsigned char*p=s;while(n--)*p++=(unsigned char)c;return s;}
static int memcmp(const void*a,const void*b,size_t n){const unsigned char*p=a,*q=b;while(n--){if(*p!=*q)return*p-*q;p++;q++;}return 0;}
static int atoi(const char*s){int n=0,neg=0;while(*s==' '||*s=='\t')s++;if(*s=='-'){neg=1;s++;}while(*s>='0'&&*s<='9'){n=n*10+(*s-'0');s++;}return neg?-n:n;}

/* --- I/O --- */
static void putc(char c){sys_write(STDOUT_FILENO,&c,1);}
static void puts(const char*s){sys_write(STDOUT_FILENO,s,strlen(s));}
static int getc(void){char c;return sys_read(STDIN_FILENO,&c,1)>0?(unsigned char)c:-1;}

static void print_num(unsigned long n,int base,int w,char pad){
    char buf[64],*p=buf;do{int d=n%base;*p++=(d<10?'0'+d:'a'+d-10);n/=base;}while(n);
    int len=p-buf;while(len<w){putc(pad);len++;}while(p>buf)putc(*--p);
}

static void printf(const char*fmt,...){
    __builtin_va_list ap;__builtin_va_start(ap,fmt);
    const char*p=fmt;while(*p){if(*p!='%'){putc(*p++);continue;}
    p++;int w=0,pad=' ';if(*p=='0'){pad='0';p++;}
    while(*p>='0'&&*p<='9'){w=w*10+(*p-'0');p++;}
    switch(*p){
        case's':{char*s=__builtin_va_arg(ap,char*);if(s)puts(s);else puts("(null)");break;}
        case'c':{char c=__builtin_va_arg(ap,int);putc(c);break;}
        case'd':{int n=__builtin_va_arg(ap,int);if(n<0){putc('-');n=-n;}print_num(n,10,0,' ');break;}
        case'u':{unsigned n=__builtin_va_arg(ap,unsigned);print_num(n,10,0,' ');break;}
        case'x':{unsigned n=__builtin_va_arg(ap,unsigned);print_num(n,16,w,pad);break;}
        case'l':p++;if(*p=='d'){long n=__builtin_va_arg(ap,long);if(n<0){putc('-');n=-n;}print_num(n,10,0,' ');}
                 else if(*p=='u'){unsigned long n=__builtin_va_arg(ap,unsigned long);print_num(n,10,0,' ');}
                 else if(*p=='x'){unsigned long n=__builtin_va_arg(ap,unsigned long);print_num(n,16,w,pad);}break;
        case'p':{void*ptr=__builtin_va_arg(ap,void*);puts("0x");print_num((unsigned long)ptr,16,0,' ');break;}
        case'%':putc('%');break;
        default:putc(*p);break;
    }p++;}__builtin_va_end(ap);
}

static void sprintf(char*buf,const char*fmt,...){
    __builtin_va_list ap;__builtin_va_start(ap,fmt);char*o=buf;
    const char*p=fmt;while(*p){if(*p!='%'){*o++=*p++;continue;}p++;
        if(*p=='s'){char*s=__builtin_va_arg(ap,char*);while(*s)*o++=*s++;}
        else if(*p=='d'){int n=__builtin_va_arg(ap,int);char t[32];int i=0;if(n<0){*o++='-';n=-n;}do{t[i++]='0'+n%10;}while(n/=10);while(i--)*o++=t[i];}
        else if(*p=='u'){unsigned n=__builtin_va_arg(ap,unsigned);char t[32];int i=0;do{t[i++]='0'+n%10;}while(n/=10);while(i--)*o++=t[i];}
        else if(*p=='x'){unsigned n=__builtin_va_arg(ap,unsigned);char t[32];int i=0;do{t[i++]=(n%16<10?'0'+n%16:'a'+n%16-10);}while(n/=16);while(i--)*o++=t[i];}
        else if(*p=='c'){*o++=(char)__builtin_va_arg(ap,int);}
        else if(*p=='%'){*o++='%';}
        p++;
    }*o=0;__builtin_va_end(ap);
}

/* --- heap --- */
static unsigned char heap[4*1024*1024];
static size_t heap_ptr=0;
static void*malloc(size_t sz){sz=(sz+7)&~7;if(heap_ptr+sz>sizeof(heap))return NULL;void*p=&heap[heap_ptr];heap_ptr+=sz;return p;}
static void free(void*p){(void)p;}

/* --- process --- */
static void exit_(int s){sys_exit(s);__builtin_unreachable();}
static pid_t fork_(void){return(pid_t)sys_fork();}
static int execv_(const char*p,char*const a[]){return(int)sys_execve(p,a,NULL);}
static int execvp_(const char*f,char*const a[]){
    if(strchr(f,'/'))return execv_(f,a);
    char path[512];const char*pe="/bin:/usr/bin";
    while(*pe){const char*s=pe;while(*pe&&*pe!=':')pe++;size_t l=pe-s;memcpy(path,s,l);path[l]='/';strcpy(path+l+1,f);if(sys_access(path,1)==0)return execv_(path,a);if(*pe==':')pe++;}
    return -1;
}
static pid_t wait_(int*w){return(pid_t)sys_wait4(-1,w,0,NULL);}

/* ======================== APPLETS ======================== */
typedef int (*applet_t)(int,char**);

static int do_cat(int argc,char**argv){
    int fd=(argc<2)?STDIN_FILENO:sys_open(argv[1],O_RDONLY,0);
    if(fd<0){puts("cat: error\n");return 1;}
    char b[4096];long n;while((n=sys_read(fd,b,sizeof(b)))>0)sys_write(STDOUT_FILENO,b,n);
    if(fd!=STDIN_FILENO)sys_close(fd);return 0;
}

static int do_cp(int argc,char**argv){
    if(argc<3){puts("cp: src dst\n");return 1;}
    int s=sys_open(argv[1],O_RDONLY,0);if(s<0){puts("cp: open src\n");return 1;}
    int d=sys_open(argv[2],O_WRONLY|O_CREAT|O_TRUNC,0644);if(d<0){puts("cp: open dst\n");sys_close(s);return 1;}
    char b[4096];long n;while((n=sys_read(s,b,sizeof(b)))>0)sys_write(d,b,n);
    sys_close(s);sys_close(d);return 0;
}

static int do_ls(int argc,char**argv){
    const char*path=(argc<2)?".":argv[1];
    int fd=sys_open(path,O_RDONLY|O_DIRECTORY,0);if(fd<0){puts("ls: error\n");return 1;}
    char b[4096];struct dirent*de;long n;
    while((n=sys_getdents64(fd,(struct dirent*)b,sizeof(b)))>0){
        char*p=b;while(p<b+n){de=(struct dirent*)p;if(de->d_name[0]!='.'){puts(de->d_name);putc(' ');}p+=de->d_reclen;}
    }putc('\n');sys_close(fd);return 0;
}

static int do_mv(int argc,char**argv){if(argc<3){puts("mv: src dst\n");return 1;}return(sys_rename(argv[1],argv[2])<0)?1:0;}
static int do_rm(int argc,char**argv){if(argc<2){puts("rm: file\n");return 1;}return(sys_unlink(argv[1])<0)?1:0;}
static int do_mkdir(int argc,char**argv){if(argc<2){puts("mkdir: path\n");return 1;}return(sys_mkdir(argv[1],0755)<0)?1:0;}
static int do_rmdir(int argc,char**argv){if(argc<2){puts("rmdir: path\n");return 1;}return(sys_rmdir(argv[1])<0)?1:0;}

static int do_touch(int argc,char**argv){
    if(argc<2){puts("touch: file\n");return 1;}
    int fd=sys_open(argv[1],O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd<0)return 1;sys_close(fd);return 0;
}

static int do_echo(int argc,char**argv){for(int i=1;i<argc;i++){if(i>1)putc(' ');puts(argv[i]);}putc('\n');return 0;}

static int do_pwd(int argc,char**argv){(void)argc;(void)argv;char b[512];if(sys_getcwd(b,sizeof(b))){puts(b);putc('\n');}return 0;}

static int do_ln(int argc,char**argv){if(argc<3){puts("ln: target link\n");return 1;}return(sys_symlink(argv[1],argv[2])<0)?1:0;}

static int do_chmod(int argc,char**argv){if(argc<3){puts("chmod: mode file\n");return 1;}return(sys_chmod(argv[2],(mode_t)atoi(argv[1]))<0)?1:0;}

static int do_chown(int argc,char**argv){if(argc<4){puts("chown: uid gid file\n");return 1;}return(sys_chown(argv[3],(uid_t)atoi(argv[1]),(gid_t)atoi(argv[2]))<0)?1:0;}

static int do_head(int argc,char**argv){
    int lines=10,fd=STDIN_FILENO;
    if(argc>1&&argv[1][0]!='-')fd=sys_open(argv[1],O_RDONLY,0);
    else if(argc>2){lines=atoi(argv[1]+1);fd=sys_open(argv[2],O_RDONLY,0);}
    if(fd<0){puts("head: error\n");return 1;}
    char b[4096];long n;int c=0;
    while((n=sys_read(fd,b,sizeof(b)))>0&&c<lines){for(long i=0;i<n&&c<lines;i++){putc(b[i]);if(b[i]=='\n')c++;}}
    if(fd!=STDIN_FILENO)sys_close(fd);return 0;
}

static int do_tail(int argc,char**argv){
    int lines=10,fd=STDIN_FILENO;
    if(argc>1&&argv[1][0]!='-')fd=sys_open(argv[1],O_RDONLY,0);
    else if(argc>2){lines=atoi(argv[1]+1);fd=sys_open(argv[2],O_RDONLY,0);}
    if(fd<0){puts("tail: error\n");return 1;}
    char*buf=malloc(1024*1024);size_t t=0;long n;
    while((n=sys_read(fd,buf+t,(1024*1024)-t))>0)t+=n;
    int cnt=0;for(size_t i=t;i>0;i--){if(buf[i-1]=='\n')cnt++;if(cnt>lines){sys_write(STDOUT_FILENO,buf+i,t-i);break;}}
    if(cnt<=lines)sys_write(STDOUT_FILENO,buf,t);if(fd!=STDIN_FILENO)sys_close(fd);return 0;
}

static int do_grep(int argc,char**argv){
    if(argc<2){puts("grep: pattern [file]\n");return 1;}
    char*pat=argv[1];int fd=(argc<3)?STDIN_FILENO:sys_open(argv[2],O_RDONLY,0);
    if(fd<0){puts("grep: error\n");return 1;}
    char line[1024];int pos=0,c;
    while((c=getc())!=-1||fd!=STDIN_FILENO){if(c==-1)break;if(c!='\n'&&pos<1023)line[pos++]=c;else{line[pos]=0;if(strstr(line,pat)){puts(line);putc('\n');}pos=0;}}
    if(fd!=STDIN_FILENO)sys_close(fd);return 0;
}

static void find_r(const char*path,const char*name){
    int fd=sys_open(path,O_RDONLY|O_DIRECTORY,0);if(fd<0)return;
    char b[4096];long n;
    while((n=sys_getdents64(fd,(struct dirent*)b,sizeof(b)))>0){
        char*p=b;while(p<b+n){struct dirent*de=(struct dirent*)p;
            if(de->d_name[0]=='.'&&(de->d_name[1]==0||(de->d_name[1]=='.'&&de->d_name[2]==0))){p+=de->d_reclen;continue;}
            char full[512];sprintf(full,"%s/%s",path,de->d_name);
            if(!name||!strcmp(de->d_name,name)){puts(full);putc('\n');}
            struct stat st;if(sys_stat(full,&st)==0&&(st.st_mode&S_IFMT)==S_IFDIR)find_r(full,name);
            p+=de->d_reclen;
        }
    }sys_close(fd);
}
static int do_find(int argc,char**argv){find_r((argc<2)?".":argv[1],(argc<3)?NULL:argv[2]);return 0;}

static int do_ps(int argc,char**argv){(void)argc;(void)argv;
    int fd=sys_open("/proc/self/stat",O_RDONLY,0);if(fd<0){puts("PID\tCMD\n");return 0;}
    char b[4096];long n;while((n=sys_read(fd,b,sizeof(b)))>0)sys_write(STDOUT_FILENO,b,n);sys_close(fd);return 0;
}

static int do_kill(int argc,char**argv){if(argc<2){puts("kill: pid [sig]\n");return 1;}return(sys_kill(atoi(argv[1]),(argc>2)?atoi(argv[2]):15)<0)?1:0;}

static int do_mount(int argc,char**argv){if(argc<4){puts("mount: src tgt type\n");return 1;}return(sys_mount(argv[1],argv[2],argv[3],0,NULL)<0)?1:0;}

static int do_umount(int argc,char**argv){if(argc<2){puts("umount: target\n");return 1;}return(sys_umount2(argv[1],0)<0)?1:0;}

static int do_df(int argc,char**argv){(void)argc;(void)argv;
    puts("Filesystem     1K-blocks     Used Available Use% Mounted on\n");
    puts("tmpfs              65536        0     65536   0% /tmp\n");
    puts("tmpfs              32768        0     32768   0% /run\n");return 0;
}

static long du_r(const char*path){
    struct stat st;if(sys_stat(path,&st)<0)return 0;
    long total=st.st_size;
    if((st.st_mode&S_IFMT)==S_IFDIR){
        int fd=sys_open(path,O_RDONLY|O_DIRECTORY,0);if(fd>=0){
            char b[4096];long n;
            while((n=sys_getdents64(fd,(struct dirent*)b,sizeof(b)))>0){
                char*p=b;while(p<b+n){struct dirent*de=(struct dirent*)p;
                    if(de->d_name[0]=='.'&&(de->d_name[1]==0||(de->d_name[1]=='.'&&de->d_name[2]==0))){p+=de->d_reclen;continue;}
                    char full[512];sprintf(full,"%s/%s",path,de->d_name);total+=du_r(full);p+=de->d_reclen;
                }
            }sys_close(fd);
        }
    }printf("%ld\t%s\n",(total+1023)/1024,path);return total;
}
static int do_du(int argc,char**argv){du_r((argc<2)?".":argv[1]);return 0;}

static int do_wc(int argc,char**argv){
    int fd=(argc<2)?STDIN_FILENO:sys_open(argv[1],O_RDONLY,0);if(fd<0){puts("wc: error\n");return 1;}
    long lines=0,words=0,chars=0;int c,inw=0;
    while((c=getc())!=-1||fd!=STDIN_FILENO){if(c==-1)break;chars++;if(c=='\n')lines++;if(c==' '||c=='\n'||c=='\t')inw=0;else if(!inw){words++;inw=1;}}
    printf("%ld %ld %ld\n",lines,words,chars);if(fd!=STDIN_FILENO)sys_close(fd);return 0;
}

/* ======================== SHELL ======================== */
#define MAX_ARGS 64
#define MAX_PIPES 16

static int builtin_cd(int argc,char**argv){if(argc<2)sys_chdir("/home");else if(sys_chdir(argv[1])<0){puts("cd: error\n");return 1;}return 0;}
static int builtin_exit(int argc,char**argv){(void)argc;(void)argv;exit_(0);return 0;}
static int builtin_pwd_(void){char b[512];if(sys_getcwd(b,sizeof(b))){puts(b);putc('\n');}return 0;}
static int builtin_kill_(int argc,char**argv){if(argc<2){puts("kill: pid [sig]\n");return 1;}return(sys_kill(atoi(argv[1]),(argc>2)?atoi(argv[2]):15)<0)?1:0;}
static int builtin_help(void){puts("Builtins: cd, exit, pwd, echo, kill, help\n");return 0;}

static char*skip_ws(char*s){while(*s==' '||*s=='\t')s++;return s;}
static char*find_ws(char*s){while(*s&&*s!=' '&&*s!='\t')s++;return s;}

static int parse(char*line,char**argv,char**infile,char**outfile,int*append){
    int argc=0;*infile=NULL;*outfile=NULL;*append=0;
    char*p=skip_ws(line);
    while(*p&&argc<MAX_ARGS-1){
        if(*p=='<'){p=skip_ws(p+1);*infile=p;p=find_ws(p);if(*p)*p++=0;}
        else if(*p=='>'){if(*(p+1)=='>'){*append=1;p++;}p=skip_ws(p+1);*outfile=p;p=find_ws(p);if(*p)*p++=0;}
        else{argv[argc++]=p;p=find_ws(p);if(*p)*p++=0;p=skip_ws(p);}
    }argv[argc]=0;return argc;
}

static int run_cmd(char**argv,char*infile,char*outfile,int append,int infd,int outfd){
    if(!argv[0])return 0;
    if(!strcmp(argv[0],"cd"))return builtin_cd(0,argv);
    if(!strcmp(argv[0],"exit"))return builtin_exit(0,argv);
    if(!strcmp(argv[0],"pwd"))return builtin_pwd_();
    if(!strcmp(argv[0],"echo"))return do_echo(0,argv);
    if(!strcmp(argv[0],"kill"))return builtin_kill_(0,argv);
    if(!strcmp(argv[0],"help"))return builtin_help();

    pid_t pid=fork_();if(pid<0){puts("fork error\n");return 1;}
    if(pid==0){
        if(infile){int fd=sys_open(infile,O_RDONLY,0);if(fd<0){puts("open error\n");exit_(1);}sys_dup2(fd,STDIN_FILENO);sys_close(fd);}
        else if(infd!=STDIN_FILENO){sys_dup2(infd,STDIN_FILENO);sys_close(infd);}
        if(outfile){int fl=O_WRONLY|O_CREAT|(append?O_APPEND:O_TRUNC);int fd=sys_open(outfile,fl,0644);if(fd<0){puts("open error\n");exit_(1);}sys_dup2(fd,STDOUT_FILENO);sys_close(fd);}
        else if(outfd!=STDOUT_FILENO){sys_dup2(outfd,STDOUT_FILENO);sys_close(outfd);}
        execvp_(argv[0],argv);puts(argv[0]);puts(": not found\n");exit_(127);
    }int status;wait_(&status);return(status>>8)&0xFF;
}

static int exec_pipe(char*line){
    char*seg[MAX_PIPES];int nseg=0;char*p=line;seg[nseg++]=p;
    while(*p){if(*p=='|'){*p++=0;seg[nseg++]=skip_ws(p);if(nseg>=MAX_PIPES)break;}else p++;}
    int pipes[MAX_PIPES][2];int infd=STDIN_FILENO,last=0;
    for(int i=0;i<nseg;i++){
        char*argv[MAX_ARGS],*infile=NULL,*outfile=NULL;int append=0;
        parse(seg[i],argv,&infile,&outfile,&append);
        int outfd=STDOUT_FILENO;if(i<nseg-1){sys_pipe(pipes[i]);outfd=pipes[i][1];}
        last=run_cmd(argv,infile,outfile,append,infd,outfd);
        if(infd!=STDIN_FILENO)sys_close(infd);if(outfd!=STDOUT_FILENO)sys_close(outfd);if(i<nseg-1)infd=pipes[i][0];
    }return last;
}

static int do_shell(int argc,char**argv){
    (void)argc;(void)argv;char line[1024];
    if(argc>2&&!strcmp(argv[1],"-c"))return exec_pipe(argv[2]);
    while(1){
        puts("\x1b[1;35m");char cwd[512];sys_getcwd(cwd,sizeof(cwd));puts(cwd);
        puts(" \x1b[1;36m$\x1b[0m ");
        int pos=0,c;while((c=getc())!=-1&&c!='\n'&&pos<1023)line[pos++]=c;line[pos]=0;
        if(pos==0&&c==-1)break;if(!line[0])continue;exec_pipe(line);
    }return 0;
}

/* ======================== INIT ======================== */
static void mount_fs(void){
    sys_mkdir("/proc",0755);sys_mkdir("/sys",0755);sys_mkdir("/dev",0755);
    sys_mkdir("/tmp",0755);sys_mkdir("/run",0755);sys_mkdir("/home",0755);
    sys_mount("proc","/proc","proc",0,NULL);
    sys_mount("sysfs","/sys","sysfs",0,NULL);
    sys_mount("devtmpfs","/dev","devtmpfs",0,NULL);
    sys_mount("tmpfs","/tmp","tmpfs",0,"mode=1777,size=64M");
    sys_mount("tmpfs","/run","tmpfs",0,"mode=0755,size=32M");
}

static void spawn_shell(void){
    pid_t pid=fork_();if(pid==0){
        char*argv[]={"-microsh",NULL};
        char*envp[]={"PATH=/bin:/usr/bin","TERM=microterm","HOME=/home",NULL};
        sys_chdir("/home");
        sys_execve("/bin/microsh",argv,envp);
        puts("init: no shell\n");exit_(1);
    }wait_(NULL);
}

static int do_init(int argc,char**argv){
    (void)argc;(void)argv;
    puts("\n[microos] init v2.0\n");
    mount_fs();
    int fd=sys_open("/etc/motd",O_RDONLY,0);
    if(fd>=0){char b[1024];long n;while((n=sys_read(fd,b,sizeof(b)))>0)sys_write(STDOUT_FILENO,b,n);sys_close(fd);}
    while(1){spawn_shell();struct timespec ts={2,0};sys_nanosleep(&ts,NULL);puts("\n[respawn]\n");}
    return 0;
}

/* ======================== DISPATCH ======================== */
static struct {const char*name;applet_t fn;} applets[]={
    {"init",do_init},{"microsh",do_shell},{"sh",do_shell},
    {"cat",do_cat},{"cp",do_cp},{"ls",do_ls},{"mv",do_mv},{"rm",do_rm},
    {"mkdir",do_mkdir},{"rmdir",do_rmdir},{"touch",do_touch},
    {"echo",do_echo},{"pwd",do_pwd},{"ln",do_ln},
    {"chmod",do_chmod},{"chown",do_chown},
    {"head",do_head},{"tail",do_tail},{"grep",do_grep},{"find",do_find},
    {"ps",do_ps},{"kill",do_kill},{"mount",do_mount},{"umount",do_umount},
    {"df",do_df},{"du",do_du},{"wc",do_wc},{NULL,NULL}
};

int main(int argc,char**argv){
    char*name=argv[0]?strrchr(argv[0],'/'):NULL;
    name=name?name+1:(argv[0]?argv[0]:"init");
    for(int i=0;applets[i].name;i++)if(!strcmp(name,applets[i].name))return applets[i].fn(argc,argv);
    puts("microos: unknown applet: ");puts(name);putc('\n');
    return 1;
}
