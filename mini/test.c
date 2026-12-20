#define main handheld
#include "pocket.c"
#undef main
#include <assert.h>
int main(void){reset();assert(n==(MODEL?1:8));scale=32;box(b[0],0);assert(nf==3);if(!MODEL){play(0,0,.016,0);assert(grounded);play(0,0,.016,1);assert(py>0);px=b[1].x;pz=b[1].z;py=b[1].y+b[1].h;v=0;play(0,0,.016,0);assert(score==1);play(0,0,.016,4);assert(n==9);play(0,0,.016,2);assert(n==8);}assert(save());return 0;}
