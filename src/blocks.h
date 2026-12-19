/* Pocket Blocks: native, fixed-orientation placement puzzle. */
static const unsigned shapes[]={1,3,7,15,17,273,4369,51,119,19,35,49,50,39,114,54,99,23,113};
static int board[8][8],tray[3],slot,bx,by,points,streak,over,playingBlocks;
static unsigned palette[]={0x49c8ff,0xffaf42,0xa77aff,0xfb6484,0x6bd980,0x598cff};
static void deal(void){for(int i=0;i<3;i++)tray[i]=rand()%(sizeof shapes/sizeof *shapes);slot=0;}
static int fits(int piece,int x,int y){if(piece<0)return 0;for(int i=0;i<16;i++)if(shapes[piece]&(1u<<i)){int a=x+i%4,b=y+i/4;if(a>=8||b>=8||board[b][a])return 0;}return 1;}
static void blocksNew(void){memset(board,0,sizeof board);points=streak=over=0;bx=by=2;deal();}
static void cycle(int dir){do{slot=(slot+dir+3)%3;}while(tray[slot]<0);}
static void place(void){int p=tray[slot];if(!fits(p,bx,by))return;
 for(int i=0;i<16;i++)if(shapes[p]&(1u<<i)){board[by+i/4][bx+i%4]=1+p%6;points++;}
 unsigned rows=0,cols=0;int lines=0;
 for(int k=0;k<8;k++){int r=1,c=1;for(int j=0;j<8;j++){r&=!!board[k][j];c&=!!board[j][k];}rows|=r<<k;cols|=c<<k;lines+=r+c;}
 for(int y=0;y<8;y++)for(int x=0;x<8;x++)if((rows&(1<<y))||(cols&(1<<x)))board[y][x]=0;
 if(lines)points+=10*lines*lines*++streak;else streak=0;
 tray[slot]=-1;if(tray[0]+tray[1]+tray[2]==-3)deal();else cycle(1);
 over=1;for(int k=0;k<3;k++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)if(fits(tray[k],x,y))over=0;
}
static void tile(int x,int y,int size,unsigned c){ink(c);rect(x,y,size-2,size-2);ink((c>>1)&0x7f7f7f);rect(x+2,y+size-6,size-4,4);ink(0xd1e3ff);rect(x+3,y+2,size-9,2);}
static void blocksDraw(void){ink(0x17264b);RenderClear(ren);ink(0x8eeaff);text(24,20,"POCKET BLOCKS",4);char buf[40];snprintf(buf,sizeof buf,"SCORE %d",points);ink(0xffcf75);text(390,25,buf,2);
 for(int y=0;y<8;y++)for(int x=0;x<8;x++){int a=30+44*x,b=62+44*y;ink(0x25395f);rect(a,b,42,42);if(board[y][x])tile(a,b,44,palette[board[y][x]-1]);}
 int ok=fits(tray[slot],bx,by);for(int i=0;i<16;i++)if(shapes[tray[slot]]&(1u<<i)){int x=bx+i%4,y=by+i/4;if(x<8&&y<8){ink(ok?0x8cf3bc:0xff697a);SDL_Rect r={30+x*44+3,62+y*44+3,36,36};line(r.x,r.y,r.x+35,r.y);line(r.x,r.y,r.x,r.y+35);line(r.x+35,r.y,r.x+35,r.y+35);line(r.x,r.y+35,r.x+35,r.y+35);}}
 for(int k=0;k<3;k++){ink(k==slot?0x375b87:0x203254);rect(410,62+116*k,195,108);if(tray[k]>=0)for(int i=0;i<16;i++)if(shapes[tray[k]]&(1u<<i))tile(448+22*(i%4),71+116*k+22*(i/4),22,palette[tray[k]%6]);}
 ink(0xcbdcff);text(25,442,"DPAD MOVE   L/R PICK   A PLACE   START MENU",2);if(over){ink(0x111d37);rect(64,190,300,76);ink(0xffcf75);text(80,202,"NO MOVES",4);text(80,244,"A NEW GAME",2);}RenderPresent(ren);}
