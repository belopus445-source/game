"""Read JNI descriptors from DEX method/prototype tables (no disassembly)."""
import sys,zipfile,struct
with zipfile.ZipFile(sys.argv[1]) as apk:
 for name in apk.namelist():
  if not name.startswith('classes') or not name.endswith('.dex'): continue
  data=apk.read(name)
  def u32(i): return struct.unpack_from('<I',data,i)[0]
  def u16(i): return struct.unpack_from('<H',data,i)[0]
  def string(i):
   p=u32(u32(60)+4*i)
   while data[p]&128:p+=1
   p+=1;return data[p:data.index(0,p)].decode('ascii','replace')
  types=[string(u32(u32(68)+4*i)) for i in range(u32(64))];owner='Lcom/kumobius/android/NativeInterface;'
  if owner not in types:continue
  idx=types.index(owner)
  for i in range(u32(88)):
   p=u32(92)+8*i
   if u16(p)!=idx:continue
   method=string(u32(p+4));proto=u32(76)+12*u16(p+2);args=u32(proto+8)
   if method.startswith('Native'):print('::notice::'+method+'('+(''.join(types[u16(args+4+2*j)] for j in range(u32(args))) if args else '')+')'+types[u32(proto+4)])
