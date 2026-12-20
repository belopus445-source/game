#define MODEL 1
#define main handheld_main
#include "main.c"
#undef main
#include <assert.h>
int main(void){eye=vec(0,0,0);right=vec(1,0,0);up=vec(0,1,0);forward=vec(0,0,1);tri(vec(-1,-1,3),vec(1,-1,3),vec(0,1,3),0x112233);tri(vec(-1,-1,5),vec(1,-1,5),vec(0,1,5),0x998877);assert(pix[H/2*W+W/2]==0xff112233);assert(project(vec(1,0,3)).x>project(vec(1,0,5)).x);}
