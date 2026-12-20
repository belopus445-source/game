/* Exercise the real rules without an SDL display. */
#define main game_main
#include "../src/main.c"
#undef main
#include <assert.h>
int main(void){blocksNew();for(int i=1;i<8;i++)board[i][0]=board[0][i]=1;bx=by=slot=0;tray[0]=0;place();assert(points==41 && !board[0][1] && !board[1][0]);
 memset(board,0,sizeof board);tray[slot]=1;bx=7;assert(!fits(1,bx,0));int old=points;place();assert(points==old);
 for(int y=0;y<8;y++)for(int x=0;x<8;x++)board[y][x]=(x+y)%2;tray[0]=0;tray[1]=tray[2]=1;slot=bx=by=0;place();assert(over);return 0;}
