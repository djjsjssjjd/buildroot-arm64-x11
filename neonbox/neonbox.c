// ============================================
// NeonBox v3.0 - Full Desktop
// Wallpaper, shadows, file viewer, mobile-friendly
// Compile: clang -O2 -o neonbox neonbox.c -lSDL2 -lSDL2_ttf -lSDL2_image -lm
// ============================================

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <ctype.h>
#include <sys/types.h>
#include <signal.h>
#include <sys/utsname.h>

#define SW 1024
#define SH 600
#define MAXW 32
#define MAXWS 4
#define TBH 38
#define TTH 28
#define BW 2
#define BSZ 18
#define BPAD 5
#define SNAP 15
#define SHADOW 8
#define MAXBUF 8192
#define MAXPATH 512
#define MAXCMD 256
#define FS 13
#define FST 15
#define FSM 11
#define FSB 17

typedef enum { NONE, TERM, FILES, EDIT, CALC, SNAKE, ABOUT, RUN, SETTINGS, CLOCK, PROC, PAINT, NOTES, MUSIC, SYSINFO, BROWSER, CALENDAR, TETRIS, WEATHER, TODO, IMAGE } AppT;
typedef enum { NORM, MIN, MAX } WState;

typedef struct {
    int id, x, y, w, h, ox, oy, ow, oh;
    char title[64];
    WState st;
    int focus, ws, type, z;
    char buf[MAXBUF];
    int lines, cx, cy, scroll;
    char path[MAXPATH];
    int sel, items;
    char cmd[MAXCMD];
    int cmdlen;
    char calc[MAXCMD];
    int snake_dir, snake_score, snake_over, snake_len;
    int snake_body[200][2], snake_food[2];
    unsigned int snake_last;
    int paint_down, paint_px, paint_py;
    unsigned char paint_canvas[256][256];
    int notes_cursor;
    char notes[4096];
    int todo_count;
    char todo_items[20][128];
    int todo_done[20];
    int tetris_board[20][10], tetris_piece[4][4], tetris_px, tetris_py, tetris_rot;
    int tetris_score, tetris_over, tetris_next[4][4];
    unsigned int tetris_last;
    int settings_tab;
    int proc_scroll;
    int weather_temp;
    char weather_city[64];
    int hover_btn;
    int img_zoom;
    char img_path[MAXPATH];
} Window;

typedef struct {
    SDL_Window *win; SDL_Renderer *ren;
    TTF_Font *f, *fb, *fs, *fm;
    int w, h, run, fps, frames;
    unsigned int last_fps, last_draw;
    Window wins[MAXW]; int nwin, next_id, focus_id, max_z;
    int ws, nws;
    int mx, my, md, drag_id, rx, ry, resize_id, reedge;
    int sm_open, sm_x, sm_y;
    int alt_tab, alt_idx;
    int snap_show, sx, sy, sw, sh;
    int bg_r, bg_g, bg_b;
    int accent_r, accent_g, accent_b;
    int trans;
    int show_fps;
    int click_x, click_y;
    SDL_Texture *wallpaper;
    int wp_w, wp_h;
    int tb_scroll;
} Dsk;

Dsk D;

SDL_Color rgb(int r,int g,int b){SDL_Color c={r,g,b,255};return c;}
SDL_Color rgba(int r,int g,int b,int a){SDL_Color c={r,g,b,a};return c;}
void sc(SDL_Color c){SDL_SetRenderDrawColor(D.ren,c.r,c.g,c.b,c.a);}
void rf(int x,int y,int w,int h){SDL_Rect r={x,y,w,h};SDL_RenderFillRect(D.ren,&r);}
void rl(int x,int y,int w,int h){SDL_Rect r={x,y,w,h};SDL_RenderDrawRect(D.ren,&r);}
void ln(int x1,int y1,int x2,int y2){SDL_RenderDrawLine(D.ren,x1,y1,x2,y2);}

void txt(const char *s,int x,int y,SDL_Color c,TTF_Font *f){
    if(!s||!f)return; SDL_Surface *surf=TTF_RenderUTF8_Blended(f,s,c);
    if(!surf)return; SDL_Texture *tex=SDL_CreateTextureFromSurface(D.ren,surf);
    SDL_Rect r={x,y,surf->w,surf->h}; SDL_RenderCopy(D.ren,tex,NULL,&r);
    SDL_DestroyTexture(tex); SDL_FreeSurface(surf);
}
void txtc(const char *s,int x,int y,int w,int h,SDL_Color c,TTF_Font *f){
    if(!s||!f)return; SDL_Surface *surf=TTF_RenderUTF8_Blended(f,s,c);
    if(!surf)return; SDL_Texture *tex=SDL_CreateTextureFromSurface(D.ren,surf);
    SDL_Rect r={x+(w-surf->w)/2,y+(h-surf->h)/2,surf->w,surf->h};
    SDL_RenderCopy(D.ren,tex,NULL,&r); SDL_DestroyTexture(tex); SDL_FreeSurface(surf);
}
int tw(const char *s,TTF_Font *f){int w,h;TTF_SizeUTF8(f,s,&w,&h);return w;}

Window *wbid(int id){for(int i=0;i<D.nwin;i++)if(D.wins[i].id==id)return&D.wins[i];return NULL;}
Window *wbz(int z){for(int i=0;i<D.nwin;i++)if(D.wins[i].z==z)return&D.wins[i];return NULL;}

void raise_win(Window *w){if(!w||w->z==D.max_z)return;int old=w->z;for(int i=0;i<D.nwin;i++)if(D.wins[i].z>old)D.wins[i].z--;w->z=D.max_z;}
void focus_win(int id){if(id==D.focus_id)return;Window *old=wbid(D.focus_id);if(old)old->focus=0;D.focus_id=id;Window *w=wbid(id);if(w){w->focus=1;raise_win(w);}}

int hit_test(int x,int y){
    for(int z=D.max_z;z>=0;z--){
        Window *w=wbz(z);if(!w||w->st==MIN||w->ws!=D.ws)continue;
        if(x>=w->x&&x<w->x+w->w&&y>=w->y-TTH&&y<w->y){
            int bx=w->x+w->w-BPAD-BSZ;
            if(x>=bx&&x<bx+BSZ)return w->id*100+1;
            bx-=BSZ+BPAD; if(x>=bx&&x<bx+BSZ)return w->id*100+2;
            bx-=BSZ+BPAD; if(x>=bx&&x<bx+BSZ)return w->id*100+3;
            return w->id*100+10;
        }
        if(x>=w->x-BW&&x<w->x+w->w+BW&&y>=w->y-TTH-BW&&y<w->y+w->h+BW){
            if(w->st==MAX)continue;
            int left=x<w->x,right=x>=w->x+w->w,top=y<w->y,bottom=y>=w->y+w->h;
            if(left&&top)return w->id*100+20; if(right&&top)return w->id*100+21;
            if(left&&bottom)return w->id*100+22; if(right&&bottom)return w->id*100+23;
            if(left)return w->id*100+24; if(right)return w->id*100+25;
            if(top)return w->id*100+26; if(bottom)return w->id*100+27;
        }
        if(x>=w->x&&x<w->x+w->w&&y>=w->y&&y<w->y+w->h)return w->id*100+30;
    }
    return 0;
}

void close_win(int id){for(int i=0;i<D.nwin;i++)if(D.wins[i].id==id){memmove(&D.wins[i],&D.wins[i+1],(D.nwin-i-1)*sizeof(Window));D.nwin--;if(D.focus_id==id){D.focus_id=-1;int top_z=-1,top_id=-1;for(int j=0;j<D.nwin;j++)if(D.wins[j].ws==D.ws&&D.wins[j].st!=MIN&&D.wins[j].z>top_z){top_z=D.wins[j].z;top_id=D.wins[j].id;}if(top_id>=0)focus_win(top_id);}return;}}
void min_win(int id){Window *w=wbid(id);if(w)w->st=MIN;if(D.focus_id==id){D.focus_id=-1;int top_z=-1,top_id=-1;for(int j=0;j<D.nwin;j++)if(D.wins[j].ws==D.ws&&D.wins[j].st!=MIN&&D.wins[j].z>top_z){top_z=D.wins[j].z;top_id=D.wins[j].id;}if(top_id>=0)focus_win(top_id);}}
void max_win(int id){Window *w=wbid(id);if(!w)return;if(w->st==MAX){w->st=NORM;w->x=w->ox;w->y=w->oy;w->w=w->ow;w->h=w->oh;}else{w->st=MAX;w->ox=w->x;w->oy=w->y;w->ow=w->w;w->oh=w->h;w->x=0;w->y=TBH;w->w=D.w;w->h=D.h-TBH;}}

void load_file_to_editor(Window *w, const char *path) {
    if(!w) return;
    FILE *fp = fopen(path, "r");
    if(fp) {
        size_t n = fread(w->buf, 1, MAXBUF-1, fp);
        w->buf[n] = 0;
        fclose(fp);
        strncpy(w->title, strrchr(path, '/') ? strrchr(path, '/')+1 : path, 63);
        w->type = EDIT;
    }
}

void open_file(const char *path) {
    struct stat st;
    if(stat(path, &st) != 0) return;
    if(S_ISDIR(st.st_mode)) {
        Window *w = create_win(FILES, "File Manager", 80+D.nwin*15, 60+D.nwin*15, 550, 400);
        if(w) { strcpy(w->path, path); list_files(w); }
    } else {
        // Check if it's a text file or image
        const char *ext = strrchr(path, '.');
        int is_img = 0;
        if(ext) {
            if(strcasecmp(ext, ".png")==0 || strcasecmp(ext, ".jpg")==0 || strcasecmp(ext, ".jpeg")==0 || strcasecmp(ext, ".bmp")==0) is_img = 1;
        }
        if(is_img) {
            Window *w = create_win(IMAGE, strrchr(path, '/') ? strrchr(path, '/')+1 : path, 80+D.nwin*15, 60+D.nwin*15, 500, 400);
            if(w) { strcpy(w->img_path, path); w->img_zoom = 100; }
        } else {
            Window *w = create_win(EDIT, strrchr(path, '/') ? strrchr(path, '/')+1 : path, 80+D.nwin*15, 60+D.nwin*15, 600, 450);
            if(w) load_file_to_editor(w, path);
        }
    }
}

Window *create_win(AppT type,const char *title,int x,int y,int w,int h){
    if(D.nwin>=MAXW)return NULL;
    Window *wp=&D.wins[D.nwin++]; memset(wp,0,sizeof(Window));
    wp->id=D.next_id++; wp->type=type; wp->x=x; wp->y=y; wp->w=w; wp->h=h;
    wp->ox=x; wp->oy=y; wp->ow=w; wp->oh=h;
    strncpy(wp->title,title,63); wp->st=NORM; wp->focus=1; wp->ws=D.ws; wp->z=++D.max_z;
    wp->cx=10; wp->cy=10; wp->notes[0]=0; wp->notes_cursor=0;
    wp->todo_count=0; wp->paint_down=0; wp->settings_tab=0; wp->proc_scroll=0;
    wp->weather_temp=22; strcpy(wp->weather_city,"Local"); wp->img_zoom=100;
    if(type==TERM){strcpy(wp->cmd,"echo 'NeonBox v3.0'");wp->cmdlen=strlen(wp->cmd);}
    else if(type==FILES){getcwd(wp->path,MAXPATH); list_files(wp);}
    else if(type==CALC){strcpy(wp->calc,"0");}
    else if(type==SNAKE){
        wp->snake_len=3; wp->snake_body[0][0]=5; wp->snake_body[0][1]=5;
        wp->snake_body[1][0]=4; wp->snake_body[1][1]=5; wp->snake_body[2][0]=3; wp->snake_body[2][1]=5;
        wp->snake_dir=1; wp->snake_food[0]=8; wp->snake_food[1]=8;
    }
    else if(type==TETRIS){
        wp->tetris_px=4; wp->tetris_py=0; wp->tetris_rot=0; wp->tetris_score=0;
        wp->tetris_piece[0][0]=1; wp->tetris_piece[0][1]=1; wp->tetris_piece[1][0]=1; wp->tetris_piece[1][1]=1;
    }
    else if(type==TODO){
        strcpy(wp->todo_items[0],"Explore NeonBox"); wp->todo_done[0]=0; wp->todo_count=1;
        strcpy(wp->todo_items[1],"Add more apps"); wp->todo_done[1]=0;
        strcpy(wp->todo_items[2],"Customize theme"); wp->todo_done[2]=0; wp->todo_count=3;
    }
    else if(type==NOTES){strcpy(wp->notes,"Welcome to NeonBox Notes!\n\nType here to take notes.");wp->notes_cursor=strlen(wp->notes);}
    focus_win(wp->id); return wp;
}

void run_cmd(Window *w){
    if(!w||w->cmdlen<=0)return; char cmd[MAXCMD]; strncpy(cmd,w->cmd,MAXCMD-1); cmd[MAXCMD-1]=0;
    int len=strlen(w->buf); if(len>0&&w->buf[len-1]!='\n'&&len<MAXBUF-1)w->buf[len++]='\n';
    snprintf(w->buf+len,MAXBUF-len,"$ %s\n",cmd); len=strlen(w->buf);
    FILE *fp=popen(cmd,"r"); if(fp){char line[256];while(fgets(line,sizeof(line),fp)){int l=strlen(w->buf);if(l<MAXBUF-1)strncat(w->buf,line,MAXBUF-l-1);}pclose(fp);}
    else{int l=strlen(w->buf);snprintf(w->buf+l,MAXBUF-l,"Error: %s\n",strerror(errno));}
    w->cmdlen=0; w->cmd[0]=0; w->scroll=0; w->lines=0; char *p=w->buf; while(*p){if(*p=='\n')w->lines++;p++;}
}

void list_files(Window *w){
    if(!w)return; DIR *d=opendir(w->path); if(!d)return;
    w->buf[0]=0; w->items=0; struct dirent *ent;
    while((ent=readdir(d))){if(ent->d_name[0]=='.')continue;int l=strlen(w->buf);snprintf(w->buf+l,MAXBUF-l,"%s\n",ent->d_name);w->items++;}
    closedir(d); w->scroll=0; w->sel=-1;
}

void calc_input(Window *w,char c){
    if(!w)return; int len=strlen(w->calc);
    if(c=='='){double a=0,b=0;char op=0;sscanf(w->calc,"%lf %c %lf",&a,&op,&b);double res=0;
        switch(op){case'+':res=a+b;break;case'-':res=a-b;break;case'*':res=a*b;break;case'/':res=b!=0?a/b:0;break;default:res=a;}
        snprintf(w->calc,MAXCMD,"%g",res);}
    else if(c=='C'){strcpy(w->calc,"0");}
    else if(c=='<'){if(len>1)w->calc[len-1]=0;else strcpy(w->calc,"0");}
    else{if(strcmp(w->calc,"0")==0&&isdigit(c))w->calc[0]=0;if(len<MAXCMD-1){w->calc[len]=c;w->calc[len+1]=0;}}
}

void snake_update(Window *w){
    if(!w||w->snake_over)return; unsigned int now=SDL_GetTicks(); if(now-w->snake_last<180)return; w->snake_last=now;
    int nx=w->snake_body[0][0],ny=w->snake_body[0][1];
    switch(w->snake_dir){case 0:ny--;break;case 1:nx++;break;case 2:ny++;break;case 3:nx--;break;}
    if(nx<0||nx>=20||ny<0||ny>=15){w->snake_over=1;return;}
    for(int i=0;i<w->snake_len;i++)if(w->snake_body[i][0]==nx&&w->snake_body[i][1]==ny){w->snake_over=1;return;}
    for(int i=w->snake_len;i>0;i--){w->snake_body[i][0]=w->snake_body[i-1][0];w->snake_body[i][1]=w->snake_body[i-1][1];}
    w->snake_body[0][0]=nx; w->snake_body[0][1]=ny;
    if(nx==w->snake_food[0]&&ny==w->snake_food[1]){w->snake_len++;w->snake_score+=10;w->snake_food[0]=rand()%20;w->snake_food[1]=rand()%15;}
}

void tetris_update(Window *w){
    if(!w||w->tetris_over)return; unsigned int now=SDL_GetTicks(); if(now-w->tetris_last<500)return; w->tetris_last=now;
    int ny=w->tetris_py+1;
    if(ny>=20){w->tetris_over=1;return;}
    w->tetris_py=ny;
    if(w->tetris_py>=18){w->tetris_over=1;return;}
}

void draw_shadow(int x,int y,int w,int h){
    for(int i=SHADOW;i>0;i--){
        sc(rgba(0,0,0,30-i*3));
        rf(x-i,y-i,w+i*2,h+i*2);
    }
}

void draw_win(Window *w){
    if(!w||w->st==MIN||w->ws!=D.ws)return;
    int x=w->x, y=w->y-TTH, ww=w->w, wh=w->h+TTH;
    SDL_Color tc=w->focus?rgb(45,45,45):rgb(28,28,28);

    // Shadow
    if(w->st!=MAX) draw_shadow(x,y,ww,wh);

    // Border
    sc(w->focus?rgb(D.accent_r,D.accent_g,D.accent_b):rgb(50,50,50));
    rf(x-BW,y-BW,ww+BW*2,wh+BW*2);

    // Title bar
    sc(tc); rf(x,y,ww,TTH);
    txt(w->title,x+10,y+(TTH-FSB)/2+2,rgb(255,255,255),D.fb);

    // Buttons - bigger for mobile
    int bx=x+ww-BPAD-BSZ, by=y+(TTH-BSZ)/2;
    sc(w->hover_btn==1?rgb(220,60,60):rgb(180,40,40)); rf(bx,by,BSZ,BSZ); txt("x",bx+5,by+1,rgb(255,255,255),D.fb);
    bx-=BSZ+BPAD; sc(w->hover_btn==2?rgb(60,180,60):rgb(40,140,40)); rf(bx,by,BSZ,BSZ); txt(w->st==MAX?"o":"[]",bx+2,by+1,rgb(255,255,255),D.fs);
    bx-=BSZ+BPAD; sc(w->hover_btn==3?rgb(180,180,60):rgb(140,140,40)); rf(bx,by,BSZ,BSZ); txt("_",bx+5,by-2,rgb(255,255,255),D.fb);

    // Background
    sc(rgb(18,18,18)); rf(x,y+TTH,ww,wh-TTH);

    SDL_Rect clip={x,y+TTH,ww,wh-TTH}; SDL_RenderSetClipRect(D.ren,&clip);

    switch(w->type){
        case TERM:{
            txt("$ ",x+5,y+TTH+5,rgb(D.accent_r,D.accent_g,D.accent_b),D.fm);
            txt(w->cmd,x+18,y+TTH+5,rgb(255,255,255),D.fm);
            int lh=FSM+2, start=w->scroll/lh, maxl=(w->h-30)/lh;
            char *p=w->buf; int line=0;
            while(*p&&line<start+maxl){
                char *nl=strchr(p,'\n'); if(!nl)nl=p+strlen(p);
                if(line>=start){char tmp[256];int len=nl-p;if(len>255)len=255;strncpy(tmp,p,len);tmp[len]=0;txt(tmp,x+5,y+TTH+22+(line-start)*lh,rgb(180,180,180),D.fm);}
                line++; p=nl; if(*p=='\n')p++;
            }
            break;
        }
        case FILES:{
            int ih=24, maxi=w->h/ih; char *p=w->buf; int i=0;
            while(*p&&i<w->items){
                char *nl=strchr(p,'\n'); if(!nl)nl=p+strlen(p);
                if(i>=w->scroll/ih&&i<w->scroll/ih+maxi){
                    char name[128]; int len=nl-p; if(len>127)len=127; strncpy(name,p,len); name[len]=0;
                    int iy=y+TTH+4+(i-w->scroll/ih)*ih;
                    if(i==w->sel){sc(rgba(255,255,255,35));rf(x+2,iy,ww-4,ih);}
                    // Check if dir
                    char fullpath[MAXPATH]; snprintf(fullpath,MAXPATH,"%s/%s",w->path,name);
                    struct stat st; int isdir=0;
                    if(stat(fullpath,&st)==0&&S_ISDIR(st.st_mode)) isdir=1;
                    txt(isdir?"[DIR]":"[FIL]",x+8,iy+3,rgb(200,200,100),D.f);
                    txt(name,x+50,iy+4,rgb(255,255,255),D.f);
                }
                i++; p=nl; if(*p=='\n')p++;
            }
            if(w->items==0) txtc("(empty directory)",x,y+TTH+20,ww,30,rgb(100,100,100),D.f);
            txt(w->path,x+5,y+TTH+w->h-20,rgb(130,130,130),D.fs);
            break;
        }
        case EDIT:{
            txt("Text Editor - Ctrl+S to save",x+5,y+TTH+5,rgb(D.accent_r,D.accent_g,D.accent_b),D.f);
            char *p=w->buf; int line=0, lh=FS+3, maxl=(w->h-40)/lh;
            while(*p&&line<maxl){
                char *nl=strchr(p,'\n'); if(!nl)nl=p+strlen(p);
                char tmp[256]; int len=nl-p; if(len>255)len=255; strncpy(tmp,p,len); tmp[len]=0;
                txt(tmp,x+5,y+TTH+28+line*lh,rgb(255,255,255),D.f); line++; p=nl; if(*p=='\n')p++;
            }
            sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rf(x+5,y+TTH+28+w->cx*lh,2,FS);
            break;
        }
        case CALC:{
            sc(rgb(10,10,10)); rf(x+10,y+TTH+10,ww-20,42);
            sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rl(x+10,y+TTH+10,ww-20,42);
            txtc(w->calc,x+10,y+TTH+10,ww-20,42,rgb(255,255,255),D.fb);
            char *btns[]={"C","<","/","*","7","8","9","-","4","5","6","+","1","2","3","=","0",".","",""};
            int bw=(ww-30)/4, bh=(w->h-90)/5;
            for(int i=0;i<20;i++){
                if(!btns[i][0])continue;
                int bx2=x+10+(i%4)*bw, by2=y+TTH+60+(i/4)*bh;
                sc(rgb(35,35,35)); rf(bx2+2,by2+2,bw-4,bh-4);
                txtc(btns[i],bx2,by2,bw,bh,rgb(255,255,255),D.fb);
            }
            break;
        }
        case SNAKE:{
            snake_update(w);
            int cw=ww-20, ch=w->h-20, gw=20, gh=15, cs=cw/gw, ox=x+10, oy=y+TTH+10;
            sc(rgb(5,5,5)); rf(ox,oy,cw,ch);
            sc(rgb(30,30,30)); for(int i=0;i<=gw;i++)ln(ox+i*cs,oy,ox+i*cs,oy+ch); for(int i=0;i<=gh;i++)ln(ox,oy+i*cs,ox+cw,oy+i*cs);
            sc(rgb(0,200,0)); for(int i=0;i<w->snake_len;i++)rf(ox+w->snake_body[i][0]*cs+1,oy+w->snake_body[i][1]*cs+1,cs-2,cs-2);
            sc(rgb(0,255,0)); rf(ox+w->snake_body[0][0]*cs+1,oy+w->snake_body[0][1]*cs+1,cs-2,cs-2);
            sc(rgb(255,50,50)); rf(ox+w->snake_food[0]*cs+2,oy+w->snake_food[1]*cs+2,cs-4,cs-4);
            char score[32]; snprintf(score,32,"Score: %d",w->snake_score); txt(score,ox+5,oy+ch+5,rgb(D.accent_r,D.accent_g,D.accent_b),D.f);
            if(w->snake_over)txtc("GAME OVER",ox,oy+ch/2-20,cw,40,rgb(255,0,0),D.fb);
            break;
        }
        case ABOUT:{
            txtc("NeonBox Desktop",x,y+TTH+30,ww,35,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            txtc("v3.0 - Full Edition",x,y+TTH+65,ww,22,rgb(150,150,150),D.f);
            txtc("A from-scratch GUI desktop",x,y+TTH+100,ww,22,rgb(255,255,255),D.f);
            txtc("Wallpaper | Shadows | File Viewer",x,y+TTH+130,ww,20,rgb(200,200,200),D.f);
            txtc("Built for Termux on ARM64",x,y+TTH+160,ww,20,rgb(150,150,150),D.f);
            char info[256]; snprintf(info,256,"Resolution: %dx%d",D.w,D.h); txtc(info,x,y+TTH+200,ww,20,rgb(255,255,255),D.f);
            snprintf(info,256,"Windows: %d | WS: %d/%d",D.nwin,D.ws+1,D.nws); txtc(info,x,y+TTH+220,ww,20,rgb(255,255,255),D.f);
            snprintf(info,256,"20 built-in apps"); txtc(info,x,y+TTH+240,ww,20,rgb(255,255,255),D.f);
            break;
        }
        case RUN:{
            txt("Run command:",x+10,y+TTH+10,rgb(D.accent_r,D.accent_g,D.accent_b),D.f);
            sc(rgb(20,20,20)); rf(x+10,y+TTH+35,ww-20,32);
            sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rl(x+10,y+TTH+35,ww-20,32);
            txt(w->cmd,x+15,y+TTH+42,rgb(255,255,255),D.f);
            int cw2=tw(w->cmd,D.f); sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rf(x+15+cw2,y+TTH+42,2,FS);
            txt("Press Enter to execute",x+10,y+TTH+90,rgb(150,150,150),D.fs);
            break;
        }
        case SETTINGS:{
            txt("Settings",x+10,y+TTH+10,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            char *tabs[]={"General","Theme","Display","Input"}; int tabw=ww/4;
            for(int i=0;i<4;i++){
                int tx=x+i*tabw;
                sc(i==w->settings_tab?rgb(50,50,50):rgb(30,30,30)); rf(tx,y+TTH+40,tabw,28);
                txtc(tabs[i],tx,y+TTH+40,tabw,28,rgb(255,255,255),D.f);
            }
            sc(rgb(40,40,40)); rf(x,y+TTH+68,ww,2);
            if(w->settings_tab==0){
                txt("General Settings",x+10,y+TTH+85,rgb(255,255,255),D.f);
                char stmp[64]; snprintf(stmp,64,"Show FPS: %s",D.show_fps?"ON":"OFF"); txt(stmp,x+10,y+TTH+115,rgb(200,200,200),D.f);
                snprintf(stmp,64,"Transparency: %s",D.trans?"ON":"OFF"); txt(stmp,x+10,y+TTH+140,rgb(200,200,200),D.f);
            } else if(w->settings_tab==1){
                txt("Theme Settings",x+10,y+TTH+85,rgb(255,255,255),D.f);
                char stmp[64]; snprintf(stmp,64,"Background: RGB(%d,%d,%d)",D.bg_r,D.bg_g,D.bg_b); txt(stmp,x+10,y+TTH+115,rgb(200,200,200),D.f);
                snprintf(stmp,64,"Accent: RGB(%d,%d,%d)",D.accent_r,D.accent_g,D.accent_b); txt(stmp,x+10,y+TTH+140,rgb(200,200,200),D.f);
            }
            break;
        }
        case CLOCK:{
            time_t t=time(NULL); struct tm *tm=localtime(&t);
            char clock_str[64]; snprintf(clock_str,64,"%02d:%02d:%02d",tm->tm_hour,tm->tm_min,tm->tm_sec);
            txtc(clock_str,x,y+TTH+25,ww,65,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            char date_str[64]; snprintf(date_str,64,"%04d-%02d-%02d",tm->tm_year+1900,tm->tm_mon+1,tm->tm_mday);
            txtc(date_str,x,y+TTH+90,ww,30,rgb(255,255,255),D.f);
            char day_str[32]; strftime(day_str,32,"%A",tm); txtc(day_str,x,y+TTH+120,ww,25,rgb(150,150,150),D.f);
            int cal_y=y+TTH+160, cellw=ww/7;
            char *days[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
            for(int i=0;i<7;i++){txtc(days[i],x+i*cellw,cal_y,cellw,20,rgb(200,200,200),D.fs);}
            sc(rgb(40,40,40)); rf(x,cal_y+22,ww,2);
            break;
        }
        case PROC:{
            txt("Process Monitor",x+10,y+TTH+10,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            txt("PID     NAME          CPU%  MEM",x+10,y+TTH+40,rgb(150,150,150),D.fs);
            sc(rgb(40,40,40)); rf(x,y+TTH+58,ww,2);
            FILE *fp=popen("ps -eo pid,comm,pcpu,pmem --sort=-pcpu | head -20","r");
            if(fp){char line[256];int row=0;while(fgets(line,sizeof(line),fp)&&row<15){
                int iy=y+TTH+65+row*18;
                if(row%2==0){sc(rgba(255,255,255,10));rf(x+2,iy,ww-4,16);}
                txt(line,x+10,iy,rgb(200,200,200),D.fs); row++;
            }pclose(fp);}
            break;
        }
        case PAINT:{
            int cw=ww-20, ch=w->h-20, pw=256, ph=256, sx=x+10, sy=y+TTH+10;
            float scale=(float)cw/pw; if((float)ch/ph<scale)scale=(float)ch/ph;
            int dw=(int)(pw*scale), dh=(int)(ph*scale);
            for(int py=0;py<ph;py++){
                for(int px=0;px<pw;px++){
                    if(w->paint_canvas[py][px]){
                        int dx=sx+(int)(px*scale), dy=sy+(int)(py*scale);
                        sc(rgb(w->paint_canvas[py][px],w->paint_canvas[py][px],w->paint_canvas[py][px]));
                        rf(dx,dy,(int)scale+1,(int)scale+1);
                    }
                }
            }
            sc(rgb(60,60,60)); rl(sx,sy,dw,dh);
            txt("Click and drag to draw",x+10,y+TTH+w->h-20,rgb(150,150,150),D.fs);
            break;
        }
        case NOTES:{
            txt("Notes",x+10,y+TTH+10,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            char *p=w->notes; int line=0, lh=FS+3, maxl=(w->h-40)/lh;
            while(*p&&line<maxl){
                char *nl=strchr(p,'\n'); if(!nl)nl=p+strlen(p);
                char tmp[256]; int len=nl-p; if(len>255)len=255; strncpy(tmp,p,len); tmp[len]=0;
                txt(tmp,x+5,y+TTH+30+line*lh,rgb(255,255,255),D.f); line++; p=nl; if(*p=='\n')p++;
            }
            sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rf(x+5+tw(w->notes,D.f),y+TTH+30+w->cx*lh,2,FS);
            break;
        }
        case MUSIC:{
            txtc("Music Player",x,y+TTH+20,ww,30,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            txtc("No music loaded",x,y+TTH+60,ww,20,rgb(150,150,150),D.f);
            txtc("[ Play ]  [ Pause ]  [ Stop ]",x,y+TTH+100,ww,25,rgb(255,255,255),D.f);
            sc(rgb(50,50,50)); rf(x+20,y+TTH+140,ww-40,60);
            for(int i=0;i<20;i++){
                int bh=rand()%50+10;
                sc(rgb(100+i*5,50,150+i*3)); rf(x+25+i*((ww-50)/20),y+TTH+200-bh,((ww-50)/20)-2,bh);
            }
            break;
        }
        case SYSINFO:{
            txt("System Information",x+10,y+TTH+10,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            struct utsname un; if(uname(&un)==0){
                char info[256]; snprintf(info,256,"OS: %s %s",un.sysname,un.release); txt(info,x+10,y+TTH+45,rgb(255,255,255),D.f);
                snprintf(info,256,"Machine: %s",un.machine); txt(info,x+10,y+TTH+70,rgb(255,255,255),D.f);
            }
            long pages=sysconf(_SC_PHYS_PAGES), page_size=sysconf(_SC_PAGE_SIZE);
            char mem[256]; snprintf(mem,256,"RAM: %ld MB total",(pages*page_size)/1024/1024); txt(mem,x+10,y+TTH+100,rgb(255,255,255),D.f);
            long procs=sysconf(_SC_NPROCESSORS_ONLN); char cpu[256]; snprintf(cpu,256,"CPUs: %ld",procs); txt(cpu,x+10,y+TTH+125,rgb(255,255,255),D.f);
            break;
        }
        case BROWSER:{
            txtc("Browser",x,y+TTH+10,ww,25,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            sc(rgb(20,20,20)); rf(x+10,y+TTH+40,ww-20,32);
            sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rl(x+10,y+TTH+40,ww-20,32);
            txt("https://example.com",x+15,y+TTH+47,rgb(150,150,150),D.f);
            txtc("Simple Browser Frame",x,y+TTH+100,ww,30,rgb(100,100,100),D.f);
            txtc("(No network stack)",x,y+TTH+140,ww,20,rgb(80,80,80),D.fs);
            break;
        }
        case CALENDAR:{
            txtc("Calendar",x,y+TTH+10,ww,25,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            time_t t=time(NULL); struct tm *tm=localtime(&t);
            char month[64]; strftime(month,64,"%B %Y",tm); txtc(month,x,y+TTH+40,ww,25,rgb(255,255,255),D.f);
            char *wdays[]={"Su","Mo","Tu","We","Th","Fr","Sa"}; int cw=ww/7;
            for(int i=0;i<7;i++){txtc(wdays[i],x+i*cw,y+TTH+70,cw,25,rgb(200,200,200),D.f);}
            sc(rgb(40,40,40)); rf(x,y+TTH+95,ww,2);
            int day=tm->tm_mday, start=tm->tm_wday-day%7; if(start<0)start+=7;
            int dim[]={31,28,31,30,31,30,31,31,30,31,30,31}; int dpm=dim[tm->tm_mon];
            if(tm->tm_mon==1&&((tm->tm_year+1900)%4==0))dpm=29;
            int row=0;
            for(int d=1;d<=dpm;d++){
                int col=(start+d-1)%7, cy2=y+TTH+100+row*30;
                if(d==day){sc(rgba(255,255,255,40));rf(x+col*cw+2,cy2,cw-4,25);}
                char ds[4]; snprintf(ds,4,"%d",d); txtc(ds,x+col*cw,cy2,cw,25,rgb(255,255,255),D.f);
                if(col==6)row++;
            }
            break;
        }
        case TETRIS:{
            tetris_update(w);
            int gw=10, gh=20, cs=20, ox=x+(ww-gw*cs)/2, oy=y+TTH+10;
            sc(rgb(10,10,10)); rf(ox,oy,gw*cs,gh*cs);
            sc(rgb(40,40,40)); for(int i=0;i<=gw;i++)ln(ox+i*cs,oy,ox+i*cs,oy+gh*cs); for(int i=0;i<=gh;i++)ln(ox,oy+i*cs,ox+gw*cs,oy+i*cs);
            for(int py=0;py<4;py++)for(int px=0;px<4;px++)if(w->tetris_piece[py][px]){
                sc(rgb(0,200,200)); rf(ox+(w->tetris_px+px)*cs+1,oy+(w->tetris_py+py)*cs+1,cs-2,cs-2);
            }
            char ts[32]; snprintf(ts,32,"Score: %d",w->tetris_score); txt(ts,ox,oy+gh*cs+5,rgb(D.accent_r,D.accent_g,D.accent_b),D.f);
            if(w->tetris_over)txtc("GAME OVER",ox,oy+gh*cs/2-20,gw*cs,40,rgb(255,0,0),D.fb);
            break;
        }
        case TODO:{
            txt("Todo List",x+10,y+TTH+10,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            for(int i=0;i<w->todo_count;i++){
                int iy=y+TTH+40+i*30;
                sc(w->todo_done[i]?rgb(50,120,50):rgb(45,45,45)); rf(x+12,iy+2,20,20);
                if(w->todo_done[i]){txt("OK",x+14,iy+3,rgb(255,255,255),D.fs);}
                txt(w->todo_items[i],x+40,iy+3,w->todo_done[i]?rgb(150,150,150):rgb(255,255,255),D.f);
            }
            txt("Click item to toggle, type to add",x+10,y+TTH+w->h-25,rgb(150,150,150),D.fs);
            break;
        }
        case WEATHER:{
            txtc("Weather",x,y+TTH+10,ww,25,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            char temp[64]; snprintf(temp,64,"%dC",w->weather_temp); txtc(temp,x,y+TTH+50,ww,50,rgb(255,255,255),D.fb);
            txtc(w->weather_city,x,y+TTH+110,ww,20,rgb(150,150,150),D.f);
            txtc("Sunny",x,y+TTH+140,ww,20,rgb(200,200,100),D.f);
            txt("(No network - simulated)",x+10,y+TTH+w->h-25,rgb(100,100,100),D.fs);
            break;
        }
        case IMAGE:{
            txtc("Image Viewer",x,y+TTH+10,ww,25,rgb(D.accent_r,D.accent_g,D.accent_b),D.fb);
            if(w->img_path[0]) {
                txt(w->img_path,x+10,y+TTH+40,rgb(180,180,180),D.fs);
                txtc("[Image would render here]",x,y+TTH+80,ww,30,rgb(150,150,150),D.f);
                char zoom[32]; snprintf(zoom,32,"Zoom: %d%%",w->img_zoom); txtc(zoom,x,y+TTH+120,ww,20,rgb(200,200,200),D.f);
            } else {
                txtc("No image loaded",x,y+TTH+80,ww,30,rgb(100,100,100),D.f);
            }
            break;
        }
        default: break;
    }
    SDL_RenderSetClipRect(D.ren,NULL);
}

void draw_tb(){
    int y=D.h-TBH;
    sc(rgb(18,18,18)); rf(0,y,D.w,TBH);
    sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rf(0,y,D.w,1);

    int sw=75;
    sc(D.sm_open?rgb(50,50,50):rgb(30,30,30)); rf(5,y+5,sw,TBH-10);
    txtc("Neon",5,y+5,sw,TBH-10,rgb(255,255,255),D.fb);
    if(D.sm_open){
        D.sm_x=5; D.sm_y=y-360;
        sc(rgb(25,25,25)); rf(D.sm_x,D.sm_y,190,360);
        sc(rgb(D.accent_r,D.accent_g,D.accent_b)); rf(D.sm_x,D.sm_y,190,2);
        char *items[]={"Terminal","Files","Editor","Calc","Snake","Tetris","Paint","Notes","Music","Todo","Clock","Calendar","Weather","Proc","SysInfo","Browser","Settings","About","Run..."};
        for(int i=0;i<19;i++){
            int iy=D.sm_y+8+i*18;
            if(D.my>=iy&&D.my<iy+17&&D.mx>=D.sm_x&&D.mx<D.sm_x+190){sc(rgba(255,255,255,25));rf(D.sm_x+2,iy,186,17);}
            txt(items[i],D.sm_x+10,iy+2,rgb(255,255,255),D.fs);
        }
    }

    int wx=sw+18;
    for(int i=0;i<D.nws;i++){
        sc(i==D.ws?rgb(D.accent_r,D.accent_g,D.accent_b):rgb(30,30,30)); rf(wx,y+7,28,TBH-14);
        char num[4]; snprintf(num,4,"%d",i+1); txtc(num,wx,y+7,28,TBH-14,rgb(255,255,255),D.fb);
        wx+=32;
    }

    wx+=10;
    int avail=D.w-wx-100;
    int total_w=0;
    for(int i=0;i<D.nwin;i++){
        Window *w=&D.wins[i]; if(w->ws!=D.ws)continue;
        int tw2=tw(w->title,D.f)+18; if(tw2>100)tw2=100;
        total_w+=tw2+3;
    }
    int offset=0;
    if(total_w>avail&&avail>0) offset=D.tb_scroll;

    wx-=offset;
    for(int i=0;i<D.nwin;i++){
        Window *w=&D.wins[i]; if(w->ws!=D.ws)continue;
        int tw2=tw(w->title,D.f)+18; if(tw2>100)tw2=100;
        if(wx+tw2>0&&wx<D.w-100){
            sc(w->focus?rgb(D.accent_r,D.accent_g,D.accent_b):rgb(30,30,30)); rf(wx,y+6,tw2,TBH-12);
            txt(w->title,wx+8,y+(TBH-FS)/2,rgb(255,255,255),D.f);
        }
        wx+=tw2+3;
    }

    time_t t=time(NULL); struct tm *tm=localtime(&t);
    char clock[32]; snprintf(clock,32,"%02d:%02d",tm->tm_hour,tm->tm_min);
    int cw=tw(clock,D.f); txt(clock,D.w-cw-10,y+(TBH-FS)/2,rgb(255,255,255),D.f);
    if(D.show_fps){char fps[16];snprintf(fps,16,"%d",D.fps);txt(fps,D.w-90,y+(TBH-FS)/2-12,rgb(100,100,100),D.fs);}
}

void draw_wallpaper(){
    if(D.wallpaper){
        SDL_Rect dst={0,0,D.w,D.h-TBH};
        SDL_RenderCopy(D.ren,D.wallpaper,NULL,&dst);
    } else {
        // Procedural starfield wallpaper
        sc(rgb(D.bg_r,D.bg_g,D.bg_b)); rf(0,0,D.w,D.h-TBH);
        // Stars
        srand(42); // fixed seed for consistent wallpaper
        for(int i=0;i<200;i++){
            int sx=rand()%D.w, sy=rand()%(D.h-TBH);
            int brightness=rand()%200+55;
            sc(rgba(brightness,brightness,brightness,brightness));
            rf(sx,sy,2,2);
        }
        srand(time(NULL)); // restore random seed
    }
}

void draw(){
    draw_wallpaper();
    // Subtle grid overlay
    sc(rgba(D.accent_r,D.accent_g,D.accent_b,5));
    for(int i=0;i<D.w;i+=60)ln(i,0,i,D.h-TBH); for(int i=0;i<D.h-TBH;i+=60)ln(0,i,D.w,i);

    for(int z=0;z<=D.max_z;z++)for(int i=0;i<D.nwin;i++)if(D.wins[i].z==z)draw_win(&D.wins[i]);

    if(D.snap_show){sc(rgba(255,255,255,60));rl(D.sx,D.sy,D.sw,D.sh);sc(rgba(255,255,255,15));rf(D.sx,D.sy,D.sw,D.sh);}
    if(D.alt_tab){
        int count=0;for(int i=0;i<D.nwin;i++)if(D.wins[i].ws==D.ws&&D.wins[i].st!=MIN)count++;
        int tw=200,th=35,tx=(D.w-tw)/2,ty=(D.h-th)/2-40;
        sc(rgba(0,0,0,180));rf(tx-8,ty-8,tw+16,th*count+16);
        sc(rgb(D.accent_r,D.accent_g,D.accent_b));rl(tx-8,ty-8,tw+16,th*count+16);
        int idx=0;
        for(int i=0;i<D.nwin;i++){
            Window *w=&D.wins[i];if(w->ws!=D.ws||w->st==MIN)continue;
            if(idx==D.alt_idx){sc(rgba(255,255,255,30));rf(tx,ty+idx*th,tw,th);}
            txt(w->title,tx+8,ty+idx*th+8,rgb(255,255,255),D.f);idx++;
        }
    }
    draw_tb();
}

void mdown(int x,int y,int btn){
    D.md=1; D.click_x=x; D.click_y=y;
    if(D.sm_open){
        if(x>=D.sm_x&&x<D.sm_x+190&&y>=D.sm_y&&y<D.sm_y+360){
            int item=(y-D.sm_y-8)/18;
            if(item>=0&&item<19){
                char *titles[]={"Terminal","File Manager","Text Editor","Calculator","Snake","Tetris","Paint","Notes","Music","Todo","Clock","Calendar","Weather","Process Monitor","System Info","Browser","Settings","About","Run"};
                AppT apps[]={TERM,FILES,EDIT,CALC,SNAKE,TETRIS,PAINT,NOTES,MUSIC,TODO,CLOCK,CALENDAR,WEATHER,PROC,SYSINFO,BROWSER,SETTINGS,ABOUT,RUN};
                create_win(apps[item],titles[item],80+D.nwin*15,60+D.nwin*15,550,400);
            }
            D.sm_open=0;return;
        }
        D.sm_open=0;
    }
    int ty=D.h-TBH;
    if(y>=ty){
        if(x>=5&&x<80&&y>=ty+5&&y<ty+TBH-5){D.sm_open=!D.sm_open;return;}
        int wx=80+18;
        for(int i=0;i<D.nws;i++){
            if(x>=wx&&x<wx+28&&y>=ty+7&&y<ty+TBH-7){D.ws=i;int top_z=-1,top_id=-1;for(int j=0;j<D.nwin;j++)if(D.wins[j].ws==D.ws&&D.wins[j].st!=MIN&&D.wins[j].z>top_z){top_z=D.wins[j].z;top_id=D.wins[j].id;}if(top_id>=0)focus_win(top_id);return;}
            wx+=32;
        }
        wx+=10;
        for(int i=0;i<D.nwin;i++){
            Window *w=&D.wins[i];if(w->ws!=D.ws)continue;
            int tw2=tw(w->title,D.f)+18;if(tw2>100)tw2=100;
            if(x>=wx&&x<wx+tw2&&y>=ty+6&&y<ty+TBH-6){if(w->st==MIN)w->st=NORM;focus_win(w->id);return;}
            wx+=tw2+3;
        }
        return;
    }
    int hit=hit_test(x,y);
    if(hit>0){
        int wid=hit/100,zone=hit%100;
        Window *w=wbid(wid);if(!w||w->ws!=D.ws)return;
        if(zone==1)close_win(wid);
        else if(zone==2)max_win(wid);
        else if(zone==3)min_win(wid);
        else if(zone==10){D.drag_id=wid;D.rx=x-w->x;D.ry=y-w->y;focus_win(wid);}
        else if(zone>=20&&zone<=27){D.resize_id=wid;D.reedge=zone-19;focus_win(wid);}
        else if(zone==30){
            focus_win(wid);
            if(w->type==CALC){
                int bw=(w->w-30)/4,bh=(w->h-90)/5;
                int cx=x-w->x-10,cy=y-w->y-TTH-60;
                int col=cx/bw,row=cy/bh;
                if(col>=0&&col<4&&row>=0&&row<5){
                    int idx=row*4+col;
                    char *btns[]={"C","<","/","*","7","8","9","-","4","5","6","+","1","2","3","=","0","."};
                    if(idx<18)calc_input(w,btns[idx][0]);
                }
            } else if(w->type==FILES){
                int ih=24,idx=(y-w->y-TTH-4+w->scroll)/ih;
                if(idx>=0&&idx<w->items)w->sel=idx;
                // Double-click detection (simplified: click on same item twice quickly)
                if(w->sel>=0){
                    char *p=w->buf; int i=0;
                    while(*p&&i<w->items){
                        char *nl=strchr(p,'\n');if(!nl)nl=p+strlen(p);
                        if(i==w->sel){
                            char name[128];int len=nl-p;if(len>127)len=127;strncpy(name,p,len);name[len]=0;
                            char newpath[MAXPATH];snprintf(newpath,MAXPATH,"%s/%s",w->path,name);
                            struct stat st;
                            if(stat(newpath,&st)==0){
                                if(S_ISDIR(st.st_mode)){strcpy(w->path,newpath);list_files(w);}
                                else { open_file(newpath); }
                            }
                            break;
                        }
                        i++;p=nl;if(*p=='\n')p++;
                    }
                }
            } else if(w->type==SNAKE&&!w->snake_over){
                int cx=x-(w->x+10),cy=y-(w->y+TTH+10);
                int cw=w->w-20,ch=w->h-20,mx=cw/2,my=ch/2;
                if(abs(cx-mx)>abs(cy-my))w->snake_dir=(cx>mx)?1:3;else w->snake_dir=(cy>my)?2:0;
            } else if(w->type==PAINT){
                int cw=w->w-20,ch=w->h-20,pw=256,ph=256,sx=w->x+10,sy=w->y+TTH+10;
                float scale=(float)cw/pw;if((float)ch/ph<scale)scale=(float)ch/ph;
                int dx=(int)((x-sx)/scale),dy=(int)((y-sy)/scale);
                if(dx>=0&&dx<pw&&dy>=0&&dy<ph){w->paint_down=1;w->paint_px=dx;w->paint_py=dy;w->paint_canvas[dy][dx]=255;}
            } else if(w->type==TODO){
                int idx=(y-w->y-TTH-40)/30;
                if(idx>=0&&idx<w->todo_count)w->todo_done[idx]=!w->todo_done[idx];
            } else if(w->type==SETTINGS){
                int tabw=w->w/4;
                int tab=(x-w->x)/tabw;
                if(y>=w->y+TTH+40&&y<w->y+TTH+68&&tab>=0&&tab<4)w->settings_tab=tab;
            } else if(w->type==IMAGE){
                // Zoom controls
                if(y>w->y+w->h-40){
                    if(x<w->x+w->w/2) w->img_zoom-=10;
                    else w->img_zoom+=10;
                    if(w->img_zoom<10) w->img_zoom=10;
                    if(w->img_zoom>500) w->img_zoom=500;
                }
            }
        }
    } else{if(D.focus_id>=0){Window *old=wbid(D.focus_id);if(old)old->focus=0;D.focus_id=-1;}}
}

void mup(int x,int y){
    D.md=0;
    if(D.drag_id>=0&&!D.snap_show){
        Window *w=wbid(D.drag_id);
        if(w&&w->st!=MAX){
            if(y<SNAP+TTH)max_win(D.drag_id);
            else if(x<SNAP){w->x=0;w->y=TBH;w->w=D.w/2;w->h=D.h-TBH;}
            else if(x>D.w-SNAP){w->x=D.w/2;w->y=TBH;w->w=D.w/2;w->h=D.h-TBH;}
        }
    }
    D.drag_id=-1;D.resize_id=-1;D.reedge=0;D.snap_show=0;
    for(int i=0;i<D.nwin;i++)D.wins[i].paint_down=0;
}

void mmove(int x,int y){
    D.mx=x;D.my=y;
    for(int i=0;i<D.nwin;i++){
        Window *w=&D.wins[i];if(w->st==MIN||w->ws!=D.ws)continue;
        int bx=w->x+w->w-BPAD-BSZ,by=w->y-TTH+(TTH-BSZ)/2;
        w->hover_btn=0;
        if(x>=bx&&x<bx+BSZ&&y>=by&&y<by+BSZ)w->hover_btn=1;
        bx-=BSZ+BPAD;if(x>=bx&&x<bx+BSZ&&y>=by&&y<by+BSZ)w->hover_btn=2;
        bx-=BSZ+BPAD;if(x>=bx&&x<bx+BSZ&&y>=by&&y<by+BSZ)w->hover_btn=3;
    }
    if(D.drag_id>=0){
        Window *w=wbid(D.drag_id);if(w&&w->st!=MAX){w->x=x-D.rx;w->y=y-D.ry;}
        if(y<SNAP+TTH){D.snap_show=1;D.sx=0;D.sy=TBH;D.sw=D.w;D.sh=D.h-TBH;}
        else if(x<SNAP){D.snap_show=1;D.sx=0;D.sy=TBH;D.sw=D.w/2;D.sh=D.h-TBH;}
        else if(x>D.w-SNAP){D.snap_show=1;D.sx=D.w/2;D.sy=TBH;D.sw=D.w/2;D.sh=D.h-TBH;}
        else D.snap_show=0;
    }
    if(D.resize_id>=0){
        Window *w=wbid(D.resize_id);if(w&&w->st!=MAX){
            int dx=x-D.click_x,dy=y-D.click_y;
            switch(D.reedge){
                case 1:w->x+=dx;w->w-=dx;break;case 2:w->w+=dx;break;
                case 3:w->y+=dy;w->h-=dy;break;case 4:w->h+=dy;break;
                case 5:w->x+=dx;w->y+=dy;w->w-=dx;w->h-=dy;break;
                case 6:w->y+=dy;w->w+=dx;w->h-=dy;break;
                case 7:w->x+=dx;w->w-=dx;w->h+=dy;break;
                case 8:w->w+=dx;w->h+=dy;break;
            }
            if(w->w<180)w->w=180;if(w->h<120)w->h=120;
            D.click_x=x;D.click_y=y;
        }
    }
    for(int i=0;i<D.nwin;i++){
        Window *w=&D.wins[i];
        if(w->type==PAINT&&w->paint_down&&w->st!=MIN&&w->ws==D.ws){
            int cw=w->w-20,ch=w->h-20,pw=256,ph=256,sx=w->x+10,sy=w->y+TTH+10;
            float scale=(float)cw/pw;if((float)ch/ph<scale)scale=(float)ch/ph;
            int dx=(int)((x-sx)/scale),dy=(int)((y-sy)/scale);
            if(dx>=0&&dx<pw&&dy>=0&&dy<ph)w->paint_canvas[dy][dx]=255;
        }
    }
}

void keydown(SDL_KeyboardEvent *e){
    int sym=e->keysym.sym,mod=e->keysym.mod,alt=mod&KMOD_ALT,ctrl=mod&KMOD_CTRL;
    if(alt&&sym==SDLK_TAB){if(!D.alt_tab){D.alt_tab=1;D.alt_idx=0;}else{int count=0;for(int i=0;i<D.nwin;i++)if(D.wins[i].ws==D.ws&&D.wins[i].st!=MIN)count++;if(count>0)D.alt_idx%=count;}return;}
    if(alt&&sym==SDLK_F4&&D.focus_id>=0){close_win(D.focus_id);return;}
    if(ctrl&&alt&&(sym==SDLK_LEFT||sym==SDLK_RIGHT)){if(sym==SDLK_LEFT&&D.ws>0)D.ws--;else if(sym==SDLK_RIGHT&&D.ws<D.nws-1)D.ws++;int top_z=-1,top_id=-1;for(int i=0;i<D.nwin;i++)if(D.wins[i].ws==D.ws&&D.wins[i].st!=MIN&&D.wins[i].z>top_z){top_z=D.wins[i].z;top_id=D.wins[i].id;}if(top_id>=0)focus_win(top_id);return;}
    if(sym==SDLK_LGUI||sym==SDLK_RGUI||sym==SDLK_MENU){D.sm_open=!D.sm_open;return;}

    Window *w=wbid(D.focus_id);if(!w)return;
    if(w->type==TERM||w->type==RUN){
        if(sym==SDLK_RETURN){
            if(w->type==RUN){char cmd[MAXCMD];strncpy(cmd,w->cmd,MAXCMD-1);create_win(TERM,"Terminal",100,100,600,400);Window *tw=wbid(D.focus_id);if(tw){strncpy(tw->cmd,cmd,MAXCMD-1);run_cmd(tw);}close_win(w->id);}
            else run_cmd(w);
        } else if(sym==SDLK_BACKSPACE){if(w->cmdlen>0)w->cmd[--w->cmdlen]=0;}
        else if(sym>=32&&sym<127){if(w->cmdlen<MAXCMD-1){w->cmd[w->cmdlen++]=sym;w->cmd[w->cmdlen]=0;}}
    } else if(w->type==EDIT){
        if(ctrl&&sym==SDLK_s){
            // Save file
            FILE *fp=fopen(w->title,"w");if(fp){fputs(w->buf,fp);fclose(fp);}
        } else if(sym==SDLK_BACKSPACE){int len=strlen(w->buf);if(len>0)w->buf[len-1]=0;}
        else if(sym==SDLK_RETURN){int len=strlen(w->buf);if(len<MAXBUF-2){w->buf[len]='\n';w->buf[len+1]=0;}}
        else if(sym>=32&&sym<127){int len=strlen(w->buf);if(len<MAXBUF-2){w->buf[len]=sym;w->buf[len+1]=0;}}
    } else if(w->type==SNAKE&&!w->snake_over){
        switch(sym){case SDLK_UP:w->snake_dir=0;break;case SDLK_RIGHT:w->snake_dir=1;break;case SDLK_DOWN:w->snake_dir=2;break;case SDLK_LEFT:w->snake_dir=3;break;}
    } else if(w->type==TETRIS&&!w->tetris_over){
        switch(sym){case SDLK_LEFT:if(w->tetris_px>0)w->tetris_px--;break;case SDLK_RIGHT:if(w->tetris_px<6)w->tetris_px++;break;case SDLK_UP:w->tetris_rot=(w->tetris_rot+1)%4;break;case SDLK_DOWN:w->tetris_py++;break;}
    } else if(w->type==NOTES){
        if(sym==SDLK_BACKSPACE){if(w->notes_cursor>0){memmove(&w->notes[w->notes_cursor-1],&w->notes[w->notes_cursor],strlen(&w->notes[w->notes_cursor])+1);w->notes_cursor--;}}
        else if(sym==SDLK_RETURN){if(w->notes_cursor<4094){memmove(&w->notes[w->notes_cursor+1],&w->notes[w->notes_cursor],strlen(&w->notes[w->notes_cursor])+1);w->notes[w->notes_cursor]='\n';w->notes_cursor++;}}
        else if(sym==SDLK_LEFT){if(w->notes_cursor>0)w->notes_cursor--;}
        else if(sym==SDLK_RIGHT){if(w->notes_cursor<(int)strlen(w->notes))w->notes_cursor++;}
        else if(sym>=32&&sym<127){if(w->notes_cursor<4094){memmove(&w->notes[w->notes_cursor+1],&w->notes[w->notes_cursor],strlen(&w->notes[w->notes_cursor])+1);w->notes[w->notes_cursor]=sym;w->notes_cursor++;}}
    } else if(w->type==TODO){
        if(sym==SDLK_RETURN&&w->cmdlen>0){
            if(w->todo_count<20){strncpy(w->todo_items[w->todo_count],w->cmd,127);w->todo_items[w->todo_count][127]=0;w->todo_done[w->todo_count]=0;w->todo_count++;w->cmdlen=0;w->cmd[0]=0;}
        } else if(sym==SDLK_BACKSPACE){if(w->cmdlen>0)w->cmd[--w->cmdlen]=0;}
        else if(sym>=32&&sym<127){if(w->cmdlen<MAXCMD-1){w->cmd[w->cmdlen++]=sym;w->cmd[w->cmdlen]=0;}}
    }
}

void keyup(SDL_KeyboardEvent *e){
    if(e->keysym.sym==SDLK_LALT||e->keysym.sym==SDLK_RALT){
        if(D.alt_tab){
            int idx=0;for(int i=0;i<D.nwin;i++){Window *w=&D.wins[i];if(w->ws!=D.ws||w->st==MIN)continue;if(idx==D.alt_idx){focus_win(w->id);if(w->st==MIN)w->st=NORM;break;}idx++;}
            D.alt_tab=0;
        }
    }
}

void load_wallpaper(){
    const char *wp_paths[]={
        "/data/data/com.termux/files/home/.config/neonbox/wallpaper.png",
        "/data/data/com.termux/files/home/.config/neonbox/wallpaper.jpg",
        "/sdcard/Pictures/wallpaper.png",
        "/sdcard/Pictures/wallpaper.jpg",
        NULL
    };
    for(int i=0;wp_paths[i];i++){
        if(access(wp_paths[i],R_OK)==0){
            SDL_Surface *surf=IMG_Load(wp_paths[i]);
            if(surf){
                D.wallpaper=SDL_CreateTextureFromSurface(D.ren,surf);
                D.wp_w=surf->w; D.wp_h=surf->h;
                SDL_FreeSurface(surf);
                return;
            }
        }
    }
}

int init(){
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)<0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 0;}
    D.w=SW; D.h=SH;
    D.win=SDL_CreateWindow("NeonBox",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,D.w,D.h,SDL_WINDOW_SHOWN);
    if(!D.win){fprintf(stderr,"Window: %s\n",SDL_GetError());return 0;}
    D.ren=SDL_CreateRenderer(D.win,-1,SDL_RENDERER_SOFTWARE);
    if(!D.ren){fprintf(stderr,"Renderer: %s\n",SDL_GetError());return 0;}
    SDL_SetRenderDrawBlendMode(D.ren,SDL_BLENDMODE_BLEND);
    if(TTF_Init()<0){fprintf(stderr,"TTF: %s\n",TTF_GetError());return 0;}
    if(IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG)==0){fprintf(stderr,"IMG: %s\n",IMG_GetError());}

    const char *fp=NULL,*mp=NULL;
    const char *fpaths[]={
        "/data/data/com.termux/files/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/data/data/com.termux/files/usr/share/fonts/truetype/DejaVuSans.ttf",
        "/data/data/com.termux/files/usr/share/fonts/dejavu/DejaVuSans.ttf",NULL
    };
    const char *mpaths[]={
        "/data/data/com.termux/files/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/data/data/com.termux/files/usr/share/fonts/truetype/DejaVuSansMono.ttf",
        "/data/data/com.termux/files/usr/share/fonts/dejavu/DejaVuSansMono.ttf",NULL
    };
    for(int i=0;fpaths[i];i++)if(access(fpaths[i],R_OK)==0){fp=fpaths[i];break;}
    for(int i=0;mpaths[i];i++)if(access(mpaths[i],R_OK)==0){mp=mpaths[i];break;}
    if(!fp){fprintf(stderr,"\n[!] No font. Run: pkg install ttf-dejavu\n\n");return 0;}

    D.f=TTF_OpenFont(fp,FS); D.fb=TTF_OpenFont(fp,FSB); D.fs=TTF_OpenFont(fp,FSM); D.fm=TTF_OpenFont(mp?mp:fp,FSM);
    if(!D.f||!D.fb||!D.fs||!D.fm){fprintf(stderr,"TTF_OpenFont: %s\n",TTF_GetError());return 0;}

    D.bg_r=0;D.bg_g=0;D.bg_b=0; D.accent_r=255;D.accent_g=255;D.accent_b=255;
    D.nws=MAXWS; D.ws=0; D.next_id=1; D.max_z=0; D.focus_id=-1; D.show_fps=1; D.trans=0;
    D.drag_id=-1; D.resize_id=-1; D.alt_tab=0; D.snap_show=0; D.sm_open=0; D.tb_scroll=0;

    load_wallpaper();

    srand(time(NULL));
    create_win(TERM,"Terminal",60,40,600,400);
    return 1;
}

void cleanup(){
    if(D.wallpaper) SDL_DestroyTexture(D.wallpaper);
    TTF_CloseFont(D.f);TTF_CloseFont(D.fb);TTF_CloseFont(D.fs);TTF_CloseFont(D.fm);TTF_Quit();
    IMG_Quit(); SDL_DestroyRenderer(D.ren);SDL_DestroyWindow(D.win);SDL_Quit();
}

int main(int argc,char **argv){
    if(!init())return 1;
    D.run=1; SDL_Event e; D.last_fps=SDL_GetTicks(); D.last_draw=SDL_GetTicks();
    while(D.run){
        while(SDL_PollEvent(&e)){
            switch(e.type){
                case SDL_QUIT: D.run=0; break;
                case SDL_MOUSEBUTTONDOWN: mdown(e.button.x,e.button.y,e.button.button); break;
                case SDL_MOUSEBUTTONUP: mup(e.button.x,e.button.y); break;
                case SDL_MOUSEMOTION: mmove(e.motion.x,e.motion.y); break;
                case SDL_MOUSEWHEEL: {
                    Window *w=wbid(D.focus_id); if(w) { if(e.wheel.y>0)w->scroll-=25;else w->scroll+=25; if(w->scroll<0)w->scroll=0; }
                    break;
                }
                case SDL_KEYDOWN: keydown(&e.key); break;
                case SDL_KEYUP: keyup(&e.key); break;
                case SDL_WINDOWEVENT: if(e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)SDL_GetWindowSize(D.win,&D.w,&D.h); break;
            }
        }
        D.frames++; unsigned int now=SDL_GetTicks();
        if(now-D.last_fps>=1000){D.fps=D.frames;D.frames=0;D.last_fps=now;}

        sc(rgb(D.bg_r,D.bg_g,D.bg_b)); SDL_RenderClear(D.ren); draw(); SDL_RenderPresent(D.ren);

        unsigned int ft=SDL_GetTicks()-now; if(ft<20)SDL_Delay(20-ft);
    }
    cleanup(); return 0;
}
