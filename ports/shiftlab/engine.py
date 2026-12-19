"""Fixed-tick position-based dynamics. Coordinates in simulation pixels."""
import math
W,H=640,480
class Node:
 def __init__(self,x,y,r): self.x=self.px=x;self.y=self.py=y;self.r=r
class Body:
 def __init__(self,kind,x,y):
  self.kind=kind;self.nodes=[];self.links=[];self.pin=None
  def node(a,b,r):self.nodes.append(Node(x+a,y+b,r))
  def link(a,b):
   p,q=self.nodes[a],self.nodes[b];self.links.append((a,b,math.hypot(p.x-q.x,p.y-q.y)))
  if kind=='DUMMY':
   for a,b,r in [(0,-27,9),(0,-12,6),(0,8,7),(-14,-3,5),(-22,9,5),(14,-3,5),(22,9,5),(-8,24,6),(-11,41,6),(8,24,6),(11,41,6)]:node(a,b,r)
   for a,b in [(0,1),(1,2),(1,3),(3,4),(1,5),(5,6),(2,7),(7,8),(2,9),(9,10),(0,2)]:link(a,b)
  elif kind=='CRATE':
   for a,b in [(-9,-9),(9,-9),(9,9),(-9,9),(0,0)]:node(a,b,10)
   for a in range(5):
    for b in range(a):link(a,b)
  else:node(0,0,13)
class World:
 def __init__(self):
  self.bodies=[];self.gravity=.19;self.stage=[(36,318,155),(452,275,148),(235,378,120)];self.hold=None
  for k,x,y in [('DUMMY',114,255),('CRATE',500,240),('ORB',320,180),('CRATE',258,352)]:self.spawn(k,x,y)
 def spawn(self,k,x,y):
  if len(self.bodies)<32:self.bodies.append(Body(k,x,y));return True
  return False
 def nearest(self,x,y):
  ds=[((n.x-x)**2+(n.y-y)**2,b,n) for b in self.bodies for n in b.nodes];d,b,n=min(ds,key=lambda t:t[0]) if ds else (1e9,None,None);return (b,n) if d<38**2 else (None,None)
 def step(self,x,y):
  for b in self.bodies:
   for n in b.nodes:
    vx=max(-12,min(12,(n.x-n.px)*.996));vy=max(-12,min(12,(n.y-n.py)*.996));n.px,n.py=n.x,n.y;n.x+=vx;n.y+=vy+self.gravity
  for _ in range(4):
   grid={}
   for b in self.bodies:
    for a,c,L in b.links:
     p,q=b.nodes[a],b.nodes[c];dx=q.x-p.x;dy=q.y-p.y;d=math.hypot(dx,dy) or .001;s=(1-L/d)*.5;p.x+=dx*s;p.y+=dy*s;q.x-=dx*s;q.y-=dy*s
    for n in b.nodes:
     i,j=int(n.x//32),int(n.y//32)
     for u in range(i-1,i+2):
      for v in range(j-1,j+2):
       for other,m in grid.get((u,v),()):
        if other is b:continue
        dx=n.x-m.x;dy=n.y-m.y;d=math.hypot(dx,dy);r=n.r+m.r
        if d<r:
         if d<.001:dx,dy,d=1,0,1
         s=(r-d)*.5/d;n.x+=dx*s;n.y+=dy*s;m.x-=dx*s;m.y-=dy*s
     grid.setdefault((i,j),[]).append((b,n))
     n.x=max(9+n.r,min(631-n.r,n.x));n.y=max(62+n.r,n.y);floor=427
     for sx,sy,sw in self.stage:
      if sx-n.r*.4<n.x<sx+sw+n.r*.4 and n.py+n.r<=sy+2:floor=min(floor,sy)
     if n.y+n.r>=floor:
      n.y=floor-n.r;n.px+=(n.x-n.px)*.22
    if b.pin:
     n,a,c=b.pin;n.x,n.y=a,c
   if self.hold:self.hold.x+=(x-self.hold.x)*.8;self.hold.y+=(y-self.hold.y)*.8
