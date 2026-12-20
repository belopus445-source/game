#include "SDL.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <glob.h>
#include <ctype.h>
#include <unistd.h>
#include "world.h"
/* Resolve the firmware's SDL2 at startup; no interpreter or extra runtime. */
#define API(X) X(Init) X(GetError) X(Quit) X(CreateWindow) X(CreateRenderer) X(RenderSetLogicalSize) X(SetRenderDrawColor) X(RenderDrawLine) X(RenderFillRect) X(RenderClear) X(RenderPresent) X(PollEvent) X(NumJoysticks) X(GameControllerOpen) X(GameControllerClose) X(GameControllerGetAttached) X(GameControllerGetButton) X(GameControllerGetAxis) X(GetKeyboardState) X(GetTicks) X(Delay)
#define DECL(n) static __typeof__(&SDL_##n) n;
API(DECL)
static SDL_Renderer *ren;static int kind,paused;static SDL_GameController *pad;
static void ink(unsigned c){SetRenderDrawColor(ren,c>>16,c>>8,c,255);}
static void rect(int x,int y,int w,int h){SDL_Rect r={x,y,w,h};RenderFillRect(ren,&r);}
#define line(a,b,c,d) RenderDrawLine(ren,a,b,c,d)
static void disc(int x,int y,int r){for(int i=-r;i<=r;i++){int d=sqrtf(r*r-i*i);line(x-d,y+i,x+d,y+i);}}
static void text(int x,int y,const char *s,int k){const char *abc="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/-",*font="2527565656344436555674647746443455355755722271115255655444475775557775255526564425573656553421672222555575555255575552555522271247755572622771247712175571174617746577111175757757171124400070";
 for(;*s;s++,x+=4*k){const char *c=strchr(abc,*s);if(!c)continue;for(int j=0;j<5;j++)for(int i=0;i<3;i++)if((font[5*(c-abc)+j]-'0')&(4>>i))rect(x+i*k,y+j*k,k,k);}}
static void render(void){ink(0x0e1822);RenderClear(ren);ink(0x182935);for(int x=0;x<640;x+=24)line(x,56,x,427);for(int y=66;y<427;y+=24)line(0,y,640,y);
 for(int i=0;i<4;i++){int x=stage[i][0],y=stage[i][1],w=stage[i][2];ink(0x223642);rect(x,y,w,12);ink(0x47636f);line(x,y,x+w,y);ink(0xffb750);for(int j=x+4;j<x+w-8;j+=24)line(j,y+8,j+4,y+4);}
 int count=0;for(int i=0;i<32;i++){Body *b=bodies+i;if(!b->n)continue;count++;
 if(!b->kind)for(int j=0;j<b->l-1;j++){Point a=b->p[b->links[j].a],c=b->p[b->links[j].b];ink(0x6693a2);for(int k=-3;k<=3;k++)line(a.x+k,a.y,c.x+k,c.y);}
 for(int j=0;j<b->n;j++){Point p=b->p[j];ink(0x16242f);disc(p.x+2,p.y+3,p.r);ink(b->kind==1?0xc67c3c:b->kind?0x20a199:0xa8cdde);disc(p.x,p.y,p.r);ink(b->kind==1?0xffb750:0x72f7c5);disc(p.x-2,p.y-3,p.r/3);}
 if(b->kind==1)for(int j=0;j<4;j++)line(b->p[j].x,b->p[j].y,b->p[(j+1)%4].x,b->p[(j+1)%4].y);
 if(b->pin>=0){ink(0xffb750);rect(b->ax-2,b->ay-2,5,5);}}
 ink(held?0xffb750:0x72f7c5);line(cx-10,cy,cx-3,cy);line(cx+3,cy,cx+10,cy);line(cx,cy-10,cx,cy-3);line(cx,cy+3,cx,cy+10);
 ink(0x16242f);rect(0,0,640,55);rect(0,441,640,39);ink(0x72f7c5);text(14,9,"SHIFT LAB",4);ink(0xa8cdde);text(15,37,"DYNAMICS / 02",2);char msg[40];snprintf(msg,sizeof msg,"L / R   %s",(const char*[]){"DUMMY","CRATE","ORB"}[kind]);text(280,13,msg,2);snprintf(msg,sizeof msg,"LOAD %d/32",count);text(280,33,msg,2);ink(0xffb750);text(470,13,paused?"PAUSED":"LIVE",2);text(470,33,(const char*[]){"G NORMAL","G LOW","G ZERO"}[gravity],2);ink(0xa8cdde);text(16,455,"A SPAWN    B HOLD    X DELETE    Y PIN    START MENU",2);RenderPresent(ren);}
/* Other titles appear only when an actual port launcher exists on the card. */
#include "blocks.h"
#include <time.h>
static glob_t ports; static const char *paths[256]; static int games=2;
// Tools bundle has its own catalogue; never execute arbitrary Tools scripts.
static int shelf;
static void library(void){
 shelf=getenv("R36S_COLLECTION")!=NULL;
 if(shelf){static const char *items[]={"../Geometry Dash.sh","../Wall Kickers.sh","../Mesh Workshop.sh","../Motion Lab.sh","../Pocket Mesh.sh","../Brick Run.sh"};for(int i=0;i<6;i++)paths[games++]=items[i];return;}
 if(!glob("../*.sh",0,NULL,&ports))for(size_t i=0;i<ports.gl_pathc&&games<256;i++){
 const char *p=ports.gl_pathv[i];if(strcmp(p,"../Shift Lab.sh"))paths[games++]=p;
 }}
static void menu(int page,int selected){
 ink(0x0e1822);RenderClear(ren);ink(0x72f7c5);text(42,45,page==1?"GAME LIBRARY":(playingBlocks?"POCKET BLOCKS / MENU":"SHIFT LAB / MENU"),4);
 const int total=page==1?games+1:3;int first=selected<7?0:selected-6;
 for(int i=first;i<total&&i<first+7;i++){int y=108+(i-first)*43;char title[58];const char *label;
 if(page==2)label=(const char*[]){"RESUME","GAME LIBRARY","EXIT TO ARKOS"}[i];
 else if(i==games)label="EXIT TO ARKOS";else if(i==0)label="SHIFT LAB";
 else if(i==1)label="POCKET BLOCKS";
 else {const char *name=strrchr(paths[i],'/')+1;size_t len=strlen(name)-3;if(len>=sizeof title)len=sizeof title-1;
 for(size_t k=0;k<len;k++){unsigned char c=name[k];title[k]=isalnum(c)?toupper(c):' ';}title[len]=0;label=title;}
 ink(i==selected?0x28574f:0x16242f);rect(40,y,560,34);ink(i==selected?0x72f7c5:0xa8cdde);text(56,y+11,label,2);
 }ink(0xffb750);text(42,438,"DPAD SELECT    A OPEN",2);RenderPresent(ren);
}
static void scan(void){if(pad&&!GameControllerGetAttached(pad)){GameControllerClose(pad);pad=NULL;}for(int i=0;!pad&&i<NumJoysticks();i++)pad=GameControllerOpen(i);}
static int btn(int i){return pad&&GameControllerGetButton(pad,i);}
#define HIT(i) (hit&(1<<(i)))
int main(int argc,char **argv){void *lib=dlopen("libSDL2-2.0.so.0",RTLD_NOW);if(!lib){fprintf(stderr,"%s\n",dlerror());return 1;}
#define LOAD(n) if(!(n=dlsym(lib,"SDL_" #n))){fprintf(stderr,"%s\n",dlerror());return 1;}
 API(LOAD)
 if(Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)goto fail;
 SDL_Window *win=CreateWindow("Shift Lab",0,0,640,480,argc>1&&!strcmp(argv[1],"--window")?0:SDL_WINDOW_FULLSCREEN_DESKTOP);if(!win)goto fail;
 ren=CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);if(!ren)ren=CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);if(!ren)goto fail;RenderSetLogicalSize(ren,640,480);scan();
 spawn(0,114,255);spawn(1,500,240);spawn(2,320,180);spawn(1,258,352);Uint32 last=GetTicks();float acc=0;int prev=0,page=1,sel=0;library();srand((unsigned)time(NULL));blocksNew();
 for(;;){SDL_Event ev;while(PollEvent(&ev)){if(ev.type==SDL_QUIT)goto done;if(ev.type==SDL_CONTROLLERDEVICEADDED||ev.type==SDL_CONTROLLERDEVICEREMOVED)scan();}
 Uint32 now=GetTicks();float dt=clamp((now-last)*.001f,0,.08f);last=now;const Uint8 *key=GetKeyboardState(NULL);float dx=pad?GameControllerGetAxis(pad,0)/32768.f:0,dy=pad?GameControllerGetAxis(pad,1)/32768.f:0;
 if(!page&&!playingBlocks){cx=clamp(cx+dt*210*((fabsf(dx)>.16f?dx:0)+(key[79]||btn(14))-(key[80]||btn(13))),20,620);cy=clamp(cy+dt*210*((fabsf(dy)>.16f?dy:0)+(key[81]||btn(12))-(key[82]||btn(11))),75,415);}
 int cur=0,keys[]={29,27,6,25,42,0,40,0,0,20,8};for(int i=0;i<11;i++)if(key[keys[i]]||btn(i))cur|=1<<i;if(key[82]||btn(11)||dy<-.55f)cur|=1<<11;if(key[81]||btn(12)||dy>.55f)cur|=1<<12;if(key[41])cur|=1<<13;
 if(key[80]||btn(13)||dx<-.55f)cur|=1<<14;if(key[79]||btn(14)||dx>.55f)cur|=1<<15;
 int hit=cur&~prev;prev=cur;
 if(page){int total=page==1?games+1:3;sel=(sel+total+!!HIT(12)-!!HIT(11))%total;
 if(page==2&&(HIT(1)||HIT(6)||HIT(13)))page=0;
 else if(HIT(0)||HIT(6)){if(sel==total-1)goto done;
 if(page==1&&sel<2){playingBlocks=sel;page=0;}else if(!sel)page=0;else if(page==2){page=1;sel=0;}else{if(shelf){Quit();return 40+sel-2;}const char *script=paths[sel]+3;Quit();if(chdir(".."))return 1;execl("/bin/bash","bash",script,(char*)NULL);perror(script);return 1;}}
 if(page)menu(page,sel);else if(playingBlocks)blocksDraw();else render();Delay(16);continue;}
 if(HIT(6)||HIT(13)){page=2;sel=0;held=NULL;continue;}
 if(playingBlocks){if(over){if(HIT(0))blocksNew();}else{
 bx=clamp(bx+!!HIT(15)-!!HIT(14),0,7);by=clamp(by+!!HIT(12)-!!HIT(11),0,7);
 if(HIT(9))cycle(-1);if(HIT(10))cycle(1);if(HIT(0))place();}blocksDraw();Delay(16);continue;}
 if(HIT(4))gravity=(gravity+1)%3;kind=(kind+3+!!HIT(10)-!!HIT(9))%3;
 Body *b=NULL;int idx=0;float best=38*38;for(int i=0;i<32;i++)for(int j=0;j<bodies[i].n;j++){Point p=bodies[i].p[j];float x=p.x-cx,y=p.y-cy,d=x*x+y*y;if(d<best){best=d;b=bodies+i;idx=j;}}
 if(HIT(0))spawn(kind,cx,cy);if(HIT(1)&&b)held=b->p+idx;if(!(cur&2))held=NULL;if(HIT(3)&&b){b->pin=b->pin>=0?-1:idx;b->ax=b->p[idx].x;b->ay=b->p[idx].y;}if(HIT(2)&&b){held=NULL;b->n=0;}
 acc+=dt;while(acc>=1.f/60){if(!paused)tick();acc-=1.f/60;}render();Uint32 elapsed=GetTicks()-now;if(elapsed<16)Delay(16-elapsed);}
 done:if(pad)GameControllerClose(pad);Quit();return 0;
 fail:fprintf(stderr,"SDL: %s\n",GetError());Quit();return 1;}
