/* Position-based solver, fixed 60 Hz tick. Slots keep grab/pin references stable. */
#include <math.h>
#include <string.h>
typedef struct { float x,y,ox,oy; int r; } Point;
typedef struct { int a,b; float length; } Link;
typedef struct { Point p[11]; Link links[11]; int kind,n,l,pin; float ax,ay; } Body;
static Body bodies[32]; static Point *held; static float cx=320,cy=210;
static const int stage[][3]={{36,318,155},{452,275,148},{235,378,120},{0,427,640}};
static int gravity;
static float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
static void link_points(Body *b,int i,int j){Point a=b->p[i],c=b->p[j];b->links[b->l++]=(Link){i,j,hypotf(a.x-c.x,a.y-c.y)};}
static const int dummy[][3]={{0,-27,9},{0,-12,6},{0,8,7},{-14,-3,5},{-22,9,5},{14,-3,5},{22,9,5},{-8,24,6},{-11,41,6},{8,24,6},{11,41,6}};
static int spawn(int kind,float x,float y){
 static const int crate[][3]={{-9,-9,10},{9,-9,10},{9,9,10},{-9,9,10},{0,0,10}},orb[][3]={{0,0,13}};
 static const int joints[][2]={{0,1},{1,2},{1,3},{3,4},{1,5},{5,6},{2,7},{7,8},{2,9},{9,10},{0,2}};
 for(int i=0;i<32;i++)if(!bodies[i].n){Body *b=&bodies[i];*b=(Body){.kind=kind,.n=kind==0?11:kind==1?5:1,.pin=-1};const int (*v)[3]=kind==0?dummy:kind==1?crate:orb;
 for(int k=0;k<b->n;k++){float a=x+v[k][0],c=y+v[k][1];b->p[k]=(Point){a,c,a,c,v[k][2]};}
 if(!kind)for(int k=0;k<11;k++)link_points(b,joints[k][0],joints[k][1]);
 if(kind==1)for(int k=1;k<5;k++)for(int j=0;j<k;j++)link_points(b,k,j);
 return i;}return -1;
}
/* Shape-matching muscles: correct relative pose, never move the centre of mass. */
static void balance(Body *b,float phase){
 float mx=0,my=0,tx=0,ty=0,wave=sinf(phase),gain=.075f;
 float x[11],y[11];
 for(int j=0;j<11;j++){
  x[j]=dummy[j][0]+(j<3?wave*1.2f:0);
  y[j]=dummy[j][1]+((j==4||j==6)?wave*(j==4?3:-3):0);
  mx+=b->p[j].x;my+=b->p[j].y;tx+=x[j];ty+=y[j];
  if(held==b->p+j||b->pin==j)gain=.026f;
 }
 mx=(mx-tx)/11;my=(my-ty)/11;
 for(int j=0;j<11;j++){b->p[j].x+=(mx+x[j]-b->p[j].x)*gain;b->p[j].y+=(my+y[j]-b->p[j].y)*gain;}
}
static void tick(void){
 for(int i=0;i<32;i++)for(int j=0;j<bodies[i].n;j++){Point *p=&bodies[i].p[j];float vx=clamp((p->x-p->ox)*.996f,-12,12),vy=clamp((p->y-p->oy)*.996f,-12,12);p->ox=p->x;p->oy=p->y;p->x+=vx;p->y+=vy+(float[]){.19f,.045f,0}[gravity];}
 static unsigned ticks; ticks++;
 for(int i=0;i<32;i++)if(bodies[i].n&&!bodies[i].kind)balance(bodies+i,(ticks%36000)*.045f+i);
 for(int pass=0;pass<4;pass++){
 int head[15][20],next[352];memset(head,-1,sizeof head);
 for(int i=0;i<32;i++){Body *b=bodies+i;if(!b->n)continue;
 for(int j=0;j<b->l;j++){Link l=b->links[j];Point *p=b->p+l.a,*q=b->p+l.b;float dx=q->x-p->x,dy=q->y-p->y,d=sqrtf(dx*dx+dy*dy);if(d>.001f){float s=.5f*(1-l.length/d);p->x+=dx*s;p->y+=dy*s;q->x-=dx*s;q->y-=dy*s;}}
 for(int j=0;j<b->n;j++){Point *p=b->p+j;int u=clamp(p->x/32,0,19),v=clamp(p->y/32,0,14);
 for(int y=v-1;y<=v+1;y++)for(int x=u-1;x<=u+1;x++)if(x>=0&&x<20&&y>=0&&y<15)for(int k=head[y][x];k>=0;k=next[k])if(k/11!=i){Point *q=&bodies[k/11].p[k%11];float dx=p->x-q->x,dy=p->y-q->y,d2=dx*dx+dy*dy,r=p->r+q->r;if(d2<r*r){if(d2<.0001f){dx=1;dy=0;d2=1;}float s=.5f*(r/sqrtf(d2)-1);p->x+=dx*s;p->y+=dy*s;q->x-=dx*s;q->y-=dy*s;}}
 next[i*11+j]=head[v][u];head[v][u]=i*11+j;p->x=clamp(p->x,9+p->r,631-p->r);float floor=427;
 for(int k=0;k<3;k++){const int *s=stage[k];if(p->x>s[0]-p->r*.4f&&p->x<s[0]+s[2]+p->r*.4f&&p->oy+p->r<=s[1]+2&&floor>s[1])floor=s[1];}
 if(p->y+p->r>=floor)p->ox+=(p->x-p->ox)*.22f;p->y=clamp(p->y,62+p->r,floor-p->r);
 }if(b->pin>=0){b->p[b->pin].x=b->ax;b->p[b->pin].y=b->ay;}}
 if(held){held->x+=(cx-held->x)*.8f;held->y+=(cy-held->y)*.8f;}
 }}
