import ctypes as C,ctypes.util,sys,time,math,os
from engine import World
s=C.CDLL(C.util.find_library('SDL2') or 'libSDL2-2.0.so.0');I=C.c_int;P=C.c_void_p;B=C.c_char_p
def fn(name,result,*args):
 f=getattr(s,'SDL_'+name);f.restype=result;f.argtypes=args;return f
fn('Init',I,C.c_uint)(0x2020) # video + game controllers
win=fn('CreateWindow',P,B,I,I,I,I,I)(b'Shift Lab',0,0,640,480,0 if '--window' in sys.argv else 4097)
create=fn('CreateRenderer',P,P,I,I);ren=create(win,-1,2) or create(win,-1,1)
if not ren:raise RuntimeError(fn('GetError',B)())
fn('RenderSetLogicalSize',I,P,I,I)(ren,640,480);color=fn('SetRenderDrawColor',I,P,I,I,I,I);line0=fn('RenderDrawLine',I,P,I,I,I,I);rect0=fn('RenderFillRect',I,P,P);clear=fn('RenderClear',I,P);flip=fn('RenderPresent',None,P);poll=fn('PollEvent',I,P);keys=fn('GetKeyboardState',C.POINTER(C.c_ubyte),P)(None);button=fn('GameControllerGetButton',I,P,I);axis=fn('GameControllerGetAxis',C.c_short,P,I);op=fn('GameControllerOpen',P,I)
if os.getenv('SDL_GAMECONTROLLERCONFIG'):fn('GameControllerAddMapping',I,B)(os.environ['SDL_GAMECONTROLLERCONFIG'].encode())
pad=next((p for i in range(fn('NumJoysticks',I)()) if (p:=op(i))),None);event=C.create_string_buffer(64)
def ink(c):color(ren,*c,255)
def line(x,y,a,b):line0(ren,int(x),int(y),int(a),int(b))
def rect(x,y,w,h):rect0(ren,(I*4)(int(x),int(y),int(w),int(h)))
def disc(x,y,r):
 for i in range(-r,r+1):d=math.isqrt(r*r-i*i);line(x-d,y+i,x+d,y+i)
# 3x5 interface typeface
patterns='25275 65656 34443 65556 74647 74644 34553 55755 72227 11152 55655 44447 57755 57775 25552 65644 25573 65655 34216 72222 55557 55552 55575 55255 55222 71247 75557 26227 71247 71217 55711 74617 74657 71111 75757 75717 11244 00070 02020'.split();font=dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/-:',patterns))
def text(x,y,msg,k=2):
 for ch in msg:
  for j,row in enumerate(font.get(ch,'')):
   for i in range(3):
    if int(row)&(4>>i):rect(x+k*i,y+k*j,k,k)
  x+=4*k
mint=(114,247,197);gold=(255,183,80);ice=(168,205,222);dark=(22,36,47);muted=(71,99,111);world=World();x,y=320.,225.;kind=0;kinds=['DUMMY','CRATE','ORB'];paused=False;prev=set();last=time.monotonic();acc=0;exitclock=0
while True:
 while poll(event):
  if int.from_bytes(event.raw[:4],'little')==256:sys.exit()
 now=time.monotonic();dt=min(.08,now-last);last=now
 def b(i):return pad and button(pad,i)
 def ax(i):return axis(pad,i)/32768 if pad else 0
 dx=ax(0);dy=ax(1);x=max(20,min(620,x+dt*210*((dx if abs(dx)>.16 else 0)+bool(keys[79] or b(14))-bool(keys[80] or b(13)))));y=max(75,min(415,y+dt*210*((dy if abs(dy)>.16 else 0)+bool(keys[81] or b(12))-bool(keys[82] or b(11)))))
 cur={i for i,key in [(0,29),(1,27),(2,6),(3,25),(9,20),(10,8),(6,40),(4,42)] if keys[key] or b(i)};hit=cur-prev;prev=cur
 exitclock=exitclock+dt if 4 in cur and 6 in cur else 0
 if keys[41] or exitclock>.7:break
 if 6 in hit:paused=not paused
 if 4 in hit:world.gravity={.19:.045,.045:0,0:.19}[world.gravity]
 kind=(kind+(10 in hit)-(9 in hit))%3
 target,n=world.nearest(x,y)
 if 0 in hit:world.spawn(kinds[kind],x,y)
 if 1 in hit:world.hold=n
 if 1 not in cur:world.hold=None
 if 3 in hit and target:target.pin=None if target.pin else (n,n.x,n.y)
 if 2 in hit and target:world.bodies.remove(target);world.hold=None
 acc+=dt
 while acc>=1/60:
  if not paused:world.step(x,y)
  acc-=1/60
 ink((14,24,34));clear(ren);ink((24,41,53))
 for i in range(0,640,24):line(i,56,i,426)
 for j in range(66,427,24):line(0,j,640,j)
 for a,h,w in world.stage+[(0,427,640)]:
  ink((34,54,66));rect(a,h,w,12);ink(muted);line(a,h,a+w,h);ink(gold)
  for i in range(a+4,a+w-8,24):line(i,h+8,i+4,h+4)
 for body in world.bodies:
  ns=body.nodes
  if body.kind=='DUMMY':
   for a,c,_ in body.links[:-1]:
    p,q=ns[a],ns[c];ink(muted)
    for off in range(-3,4):line(p.x+off,p.y,q.x+off,q.y)
  for i,p in enumerate(ns):
   ink(dark);disc(p.x+2,p.y+3,p.r);ink((198,124,60) if body.kind=='CRATE' else ice if body.kind=='DUMMY' else (32,161,153));disc(p.x,p.y,p.r);ink(gold if body.kind=='CRATE' else mint);disc(p.x-2,p.y-3,max(2,p.r//3))
  if body.kind=='CRATE':
   ink(gold)
   for i in range(4):line(ns[i].x,ns[i].y,ns[(i+1)%4].x,ns[(i+1)%4].y)
  if body.pin:ink(gold);rect(body.pin[1]-2,body.pin[2]-2,5,5)
 ink(gold if world.hold else mint);line(x-10,y,x-3,y);line(x+3,y,x+10,y);line(x,y-10,x,y-3);line(x,y+3,x,y+10)
 ink(dark);rect(0,0,640,55);rect(0,441,640,39);ink(mint);text(14,9,'SHIFT LAB',4);ink(ice);text(15,37,'DYNAMICS / 01',2);text(280,13,'L / R   '+kinds[kind]);text(280,33,'LOAD '+str(len(world.bodies))+'/32');ink(gold);text(470,13,'PAUSED' if paused else 'LIVE');text(470,33,'G '+{.19:'NORMAL',.045:'LOW',0:'ZERO'}[world.gravity]);ink(ice);text(16,455,'A SPAWN    B HOLD    X DELETE    Y PIN    START PAUSE');flip(ren);time.sleep(max(0,1/60-(time.monotonic()-now)))
