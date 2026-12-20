#include "SDL.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <glob.h>
#include <ctype.h>
#include <unistd.h>
#include <math.h>
#include <string.h>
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
static void scan(void){if(pad&&!GameControllerGetAttached(pad)){GameControllerClose(pad);pad=NULL;}for(int i=0;!pad&&i<NumJoysticks();i++)pad=GameControllerOpen(i);}
static int btn(int i){return pad&&GameControllerGetButton(pad,i);}
#define HIT(i) (hit&(1<<(i)))
// MODEL=1: solid modeller. MODEL=0: block playground.
typedef struct {float x,y,z,w,h,d,a;int color;} Box;
static Box b[128];static int n,sel,tool,score;static float px,py,pz,v,cam=.72f,ox,oz,scale;static int grounded,coins;static unsigned colors[]={0x68cdd6,0xffac52,0xf87181,0x9fc76c,0xae90e8,0xe4cb95};
static float cap(float x,float a,float z){return fmaxf(a,fminf(z,x));}
static void add(float x,float y,float z,float w,float h,float d,int c){if(n<128)b[n++]=(Box){x,y,z,w,h,d,0,c};}
static void reset(void){n=sel=coins=score=0;px=py=pz=v=0;if(MODEL)add(0,0,0,2,2,2,0);else{add(0,-1,0,7,1,7,3);for(int i=1;i<=7;i++)add(i*3,(i%3)*.55f-1,(i%2)*2,2.5,1,2.5,i%6);}}
static void vertices(Box q,float p[8][3]){for(int i=0;i<8;i++){float x=(i&1?.5f:-.5f)*q.w,z=(i&2?.5f:-.5f)*q.d;p[i][0]=q.x+x*cosf(q.a)-z*sinf(q.a);p[i][1]=q.y+(i&4?q.h:0);p[i][2]=q.z+x*sinf(q.a)+z*cosf(q.a);}}
static int faces[6][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};
static int save(void){FILE*f=fopen("scene.tmp","wb");if(!f)return 0;int ok=fwrite(&n,sizeof n,1,f)==1&&fwrite(b,sizeof *b,n,f)==(size_t)n;if(fclose(f)||!ok||rename("scene.tmp","scene.dat"))return 0;if(!MODEL)return 1;f=fopen("model.obj.tmp","w");if(!f)return 0;for(int j=0;j<n;j++){float p[8][3];vertices(b[j],p);fprintf(f,"o Block%d\n",j);for(int i=0;i<8;i++)fprintf(f,"v %.4f %.4f %.4f\n",p[i][0],p[i][1],p[i][2]);for(int i=0;i<6;i++)fprintf(f,"f %d %d %d %d\n",8*j+1+faces[i][0],8*j+1+faces[i][1],8*j+1+faces[i][2],8*j+1+faces[i][3]);}ok=!ferror(f);return !fclose(f)&&ok&&!rename("model.obj.tmp","model.obj");}
typedef struct{int x[4],y[4];float depth;unsigned col;int outline;} Face;static Face mesh[840];static int nf;
static void box(Box q,int selected){float p[8][3];vertices(q,p);for(int k=0;k<6;k++){Face f={0};for(int j=0;j<4;j++){float *u=p[faces[k][j]],x=u[0]-ox,z=u[2]-oz,t=x*sinf(cam)+z*cosf(cam);f.x[j]=320+scale*(x*cosf(cam)-z*sinf(cam));f.y[j]=260+scale*(.48f*t-.88f*u[1]);f.depth+=.88f*t+.48f*u[1];}int cross=(f.x[1]-f.x[0])*(f.y[2]-f.y[0])-(f.x[2]-f.x[0])*(f.y[1]-f.y[0]);if(cross>=0)continue;unsigned c=colors[q.color];float light=k==1?1:k>=4?.83f:.65f;f.col=((int)((c>>16)*light)<<16)|((int)(((c>>8)&255)*light)<<8)|(int)((c&255)*light);f.outline=selected;mesh[nf++]=f;}}
static int cmp(const void*a,const void*b2){float x=((Face*)a)->depth-((Face*)b2)->depth;return (x>0)-(x<0);}
static void paint(Face f){int lo=480,hi=0;for(int i=0;i<4;i++){if(f.y[i]<lo)lo=f.y[i];if(f.y[i]>hi)hi=f.y[i];}ink(f.col);for(int y=fmaxf(0,lo);y<fminf(480,hi);y++){int l=99999,r=-99999;for(int j=0;j<4;j++){int k=(j+1)%4;if((f.y[j]>y)==(f.y[k]>y))continue;int x=f.x[j]+(y-f.y[j])*(f.x[k]-f.x[j])/(f.y[k]-f.y[j]);if(x<l)l=x;if(x>r)r=x;}if(l<=r)line(l,y,r,y);}ink(f.outline?0xffffff:0x213345);for(int i=0;i<4;i++)line(f.x[i],f.y[i],f.x[(i+1)%4],f.y[(i+1)%4]);}
static int on(float x,float z,Box q){return fabsf(x-q.x)<q.w/2+.16f&&fabsf(z-q.z)<q.d/2+.16f;}
static void play(float dx,float dz,float dt,int hit){px+=dx*dt*4;pz+=dz*dt*4;if(HIT(0)&&grounded)v=6.5f;float old=py;v-=14*dt;py+=v*dt;grounded=0;for(int i=0;i<n;i++){float top=b[i].y+b[i].h;if(on(px,pz,b[i])&&v<=0&&old>=top-.02f&&py<=top){py=top;v=0;grounded=1;if(i>=1&&i<=7&&!(coins&(1<<i))){coins|=1<<i;score++;}}}if(py< -5){px=pz=py=v=0;}if(HIT(2))add(roundf(px)+1,floorf(py)-1,roundf(pz),1,1,1,1);if(HIT(1)&&n>8)n--;}
int main(void){reset();FILE*f=fopen("scene.dat","rb");if(f){int m;if(fread(&m,sizeof m,1,f)&&m>=(MODEL?1:8)&&m<=128&&fread(b,sizeof *b,m,f)==(size_t)m)n=m;else reset();fclose(f);}void*lib=dlopen("libSDL2-2.0.so.0",RTLD_NOW);if(!lib)return 1;
#define LOAD(s) if(!(s=dlsym(lib,"SDL_" #s)))return 1;
API(LOAD) if(Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)return 1;SDL_Window*w=CreateWindow(MODEL?"Pocket Mesh":"Brick Run",0,0,640,480,SDL_WINDOW_FULLSCREEN_DESKTOP);if(!w)return 1;ren=CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED);if(!ren)ren=CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);if(!ren)return 1;RenderSetLogicalSize(ren,640,480);scan();int prev=0;Uint32 last=GetTicks();for(;;){SDL_Event e;while(PollEvent(&e)){if(e.type==SDL_QUIT)goto done;if(e.type==SDL_CONTROLLERDEVICEADDED||e.type==SDL_CONTROLLERDEVICEREMOVED)scan();}Uint32 now=GetTicks();float dt=cap((now-last)*.001f,0,.05f);last=now;int cur=0;for(int i=0;i<15;i++)if(btn(i))cur|=1<<i;float ax=pad?GameControllerGetAxis(pad,0)/32768.f:0,az=pad?GameControllerGetAxis(pad,1)/32768.f:0;if(ax<-.5)cur|=1<<13;if(ax>.5)cur|=1<<14;if(az<-.5)cur|=1<<11;if(az>.5)cur|=1<<12;int hit=cur&~prev;prev=cur;if(HIT(6))break;int dx=!!HIT(14)-!!HIT(13),dz=!!HIT(12)-!!HIT(11),lr=!!HIT(10)-!!HIT(9);Box*q=b+sel;if(MODEL){if(HIT(0)&&n<128){b[n]=*q;b[n].x=cap(q->x+1,-12,12);sel=n++;}else if(HIT(1)&&n>1){b[sel]=b[--n];sel=0;}else if(HIT(3))sel=(sel+1)%n;else if(HIT(2))tool=(tool+1)%4;else if(tool==0){q->x=cap(q->x+dx,-12,12);q->z=cap(q->z+dz,-12,12);q->y=cap(q->y+lr,-5,10);}else if(tool==1){q->w=cap(q->w+dx*.5,.5,8);q->d=cap(q->d+dz*.5,.5,8);q->h=cap(q->h+lr*.5,.5,8);}else if(tool==2){q->a+=dx*.2618f;q->color=(q->color+6+dz)%6;}else cam+=dx*.2618f;ox=b[sel].x;oz=b[sel].z;scale=24;}else{float sx=!!(cur&(1<<14))-!!(cur&(1<<13)),sz=!!(cur&(1<<12))-!!(cur&(1<<11));play(sx*cosf(cam)+sz*sinf(cam),-sx*sinf(cam)+sz*cosf(cam),dt,hit);ox=px;oz=pz;scale=32;}
 nf=0;for(int i=0;i<n;i++)box(b[i],MODEL&&i==sel);if(!MODEL){box((Box){px,py,pz,.6,.85,.45,0,0},0);box((Box){px,py+.85,pz,.5,.5,.5,0,5},0);for(int i=1;i<=7;i++)if(!(coins&(1<<i)))box((Box){b[i].x,b[i].y+1.25f,b[i].z,.3,.3,.3,now*.002f,1},0);}ink(0x182738);RenderClear(ren);qsort(mesh,nf,sizeof *mesh,cmp);for(int i=0;i<nf;i++)paint(mesh[i]);ink(0x0d1624);rect(0,0,640,54);rect(0,421,640,59);ink(0x89e5d6);text(14,10,MODEL?"POCKET MESH":"BRICK RUN",3);char msg[64];if(MODEL)snprintf(msg,64,"%s / PART %d OF %d",(char*[]){"MOVE","SIZE","TURN AND COLOR","CAMERA"}[tool],sel+1,n);else snprintf(msg,64,score==7?"COURSE COMPLETE":"GOLD %d / 7",score);text(14,34,msg,2);ink(0xffcf95);text(14,430,MODEL?(char*[]){"PAD MOVE    L/R HEIGHT","PAD WIDTH/DEPTH    L/R HEIGHT","LEFT/RIGHT TURN    UP/DOWN COLOR","LEFT/RIGHT ORBIT"}[tool]:"PAD MOVE    A JUMP    X BUILD AT WORLD X/1    B UNDO",2);text(14,455,MODEL?"A COPY  B DELETE  X TOOL  Y NEXT  START SAVE/EXIT":"LAND ON ALL GOLD PLATFORMS    START SAVE/EXIT",2);RenderPresent(ren);Delay(16);}done:;int ok=save();Quit();return !ok;}
