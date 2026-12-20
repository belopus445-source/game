#include <math.h>
#include <stdio.h>
#include <string.h>
typedef struct {float x,y,z;} V;
static V vec(float x,float y,float z){return(V){x,y,z};}
static V sum(V a,V b){return vec(a.x+b.x,a.y+b.y,a.z+b.z);}static V mul(V a,float s){return vec(a.x*s,a.y*s,a.z*s);}static V sub(V a,V b){return sum(a,mul(b,-1));}static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}static V cross(V a,V b){return vec(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}static float len(V a){return sqrtf(dot(a,a));}static V unit(V a){return mul(a,1/fmaxf(.00001f,len(a)));}
#define MAXV 256
#define MAXF 256
typedef struct {int nv,nf;V p[MAXV];int f[MAXF][4];} Mesh;
static Mesh m,undo;static int canundo;
static void checkpoint(void){undo=m;canundo=1;}
static void cube(void){m=(Mesh){.nv=8,.nf=6,.f={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}}};for(int i=0;i<8;i++)m.p[i]=vec((i&1)?1:-1,(i&4)?1:-1,(i&2)?1:-1);}
static V normal(int i){int *f=m.f[i];return unit(cross(sub(m.p[f[1]],m.p[f[0]]),sub(m.p[f[2]],m.p[f[0]])));}
static int extrude(int face){if(m.nv+4>MAXV||m.nf+4>MAXF)return 0;V off=mul(normal(face),.6f);if(len(off)<.01f)return 0;checkpoint();int old[4],base=m.nv;memcpy(old,m.f[face],sizeof old);for(int j=0;j<4;j++){m.p[m.nv++]=sum(m.p[old[j]],off);m.f[face][j]=base+j;int k=(j+1)%4;int side[]={old[j],old[k],base+k,base+j};memcpy(m.f[m.nf++],side,sizeof side);}return 1;}
static int store(void){FILE*f=fopen("model.obj.tmp","w");if(!f)return 0;for(int i=0;i<m.nv;i++)fprintf(f,"v %.7g %.7g %.7g\n",m.p[i].x,m.p[i].y,m.p[i].z);for(int i=0;i<m.nf;i++)fprintf(f,"f %d %d %d %d\n",m.f[i][0]+1,m.f[i][1]+1,m.f[i][2]+1,m.f[i][3]+1);int ok=!ferror(f);return !fclose(f)&&ok&&!rename("model.obj.tmp","model.obj");}
static int load(void){Mesh a={0};FILE*f=fopen("model.obj","r");if(!f)return 0;char line[180];int ok=1;while(fgets(line,sizeof line,f)){V v;int q[4];if(sscanf(line,"v %f %f %f",&v.x,&v.y,&v.z)==3&&a.nv<MAXV&&len(v)<100){a.p[a.nv++]=v;}else if(sscanf(line,"f %d %d %d %d",q,q+1,q+2,q+3)==4&&a.nf<MAXF){for(int j=0;j<4;j++){if(q[j]<1||q[j]>a.nv)ok=0;a.f[a.nf][j]=q[j]-1;}a.nf++;}else ok=0;}fclose(f);if(!ok||!a.nv||!a.nf)return 0;m=a;return 1;}
// Position-based dynamics: equal-mass particles, optional fixed anchors,
// distance constraints, sphere contacts and six enclosing planes.
typedef struct {V p,last;float r;int fixed,group;} Ball;typedef struct {int a,b;float d;} Link;
static Ball balls[120];static Link links[360];static int nb,nl,group;static float gravity=9.8f;
static int ball(V p,float r,int fixed,int g){int i=nb++;balls[i]=(Ball){p,p,r,fixed,g};return i;}
static void linkpair(int a,int b){links[nl++]=(Link){a,b,len(sub(balls[a].p,balls[b].p))};}
static void spawn3(int kind,V p){if(nb+8>120||nl+28>360)return;int g=++group,base=nb;if(!kind){ball(p,.48,0,0);return;}if(kind==1){for(int i=0;i<8;i++){ball(sum(p,vec((i&1)?.5:-.5,(i&2)?.5:-.5,(i&4)?.5:-.5)),.21,0,g);for(int j=base;j<nb-1;j++)linkpair(j,nb-1);}}else for(int i=0;i<7;i++){ball(sum(p,vec(i*.24,-i*.43,0)),.19,i==0,0);if(i)linkpair(nb-2,nb-1);}}
static void separate(int a,int b,float d){Ball*x=balls+a,*y=balls+b;V delta=sub(y->p,x->p);float l=len(delta);int w=2-x->fixed-y->fixed;if(!w)return;V correction=mul(l>.00001f?mul(delta,1/l):vec(1,0,0),(l-d)/w);if(!x->fixed)x->p=sum(x->p,correction);if(!y->fixed)y->p=sub(y->p,correction);}
static void step(void){for(int i=0;i<nb;i++){Ball*b=balls+i;if(b->fixed)continue;V v=mul(sub(b->p,b->last),b->p.y<=b->r+.001?.968:.999);b->last=b->p;b->p=sum(b->p,sum(v,vec(0,-gravity/3600,0)));}for(int k=0;k<6;k++){for(int i=0;i<nl;i++)separate(links[i].a,links[i].b,links[i].d);for(int i=0;i<nb;i++){Ball*b=balls+i;for(int j=0;j<i;j++){Ball*a=balls+j;if(a->group&&a->group==b->group)continue;V d=sub(a->p,b->p);float r=a->r+b->r;if(dot(d,d)<r*r)separate(i,j,r);}if(!b->fixed){float s=5-b->r;b->p.x=fmaxf(-s,fminf(s,b->p.x));b->p.z=fmaxf(-s,fminf(s,b->p.z));b->p.y=fmaxf(b->r,fminf(9-b->r,b->p.y));}}}}
