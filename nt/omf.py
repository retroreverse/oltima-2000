"""Borland OMF32 parser. Decode fixups, never merely mask them."""
from dataclasses import dataclass
from pathlib import Path
import struct
@dataclass
class Fix:
 seg:int; off:int; relative:bool; target_method:int; target:int; disp:int; frame_method:int; frame:int|None
class OMF:
 def __init__(self,path):
  self.written={}; self.groups=[]; self.raw=Path(path).read_bytes(); self.names=['']; self.segs=[None]; self.ext=['']; self.pubs={}; self.fix=[]; self.records=[]; self.functions=[]
  d=self.raw;p=0;last=None;ft={};tt={}
  while p<len(d):
   typ=d[p]; n=int.from_bytes(d[p+1:p+3],'little'); end=p+3+n
   assert n and end<=len(d),(p,typ,n)
   assert d[end-1]==0 or sum(d[p:end])%256==0,('checksum',p)
   b=d[p+3:end-1]; self.records.append((typ,b));
   assert typ in {0x80,0x88,0x96,0x98,0x99,0x9a,0x8c,0x90,0x91,0xa0,0xa1,0xa2,0xa3,0x9c,0x9d,0x8a,0x8b}, ('unsupported record',typ);  i=0; wide=4 if typ&1 else 2
   def num(w):
    nonlocal i
    v=int.from_bytes(b[i:i+w],'little'); i+=w; return v
   def idx():
    v=num(1);return ((v&127)<<8)|num(1) if v&128 else v
   def name():
    nonlocal i
    n=num(1);s=b[i:i+n].decode('latin1');i+=n;return s
   if typ==0x96:
    while i<len(b):self.names.append(name())
   elif typ in (0x98,0x99):
    a=num(1); assert a>>5; size=num(wide); sn,cl,ov=idx(),idx(),idx()
    self.segs.append({'name':self.names[sn],'class':self.names[cl],'size':size,'data':bytearray(size)})
    self.written[len(self.segs)-1]=bytearray(size)
   elif typ==0x9a:
    group_name=self.names[idx()];members=[]
    while i<len(b):
     assert num(1)==0xff;members.append(idx())
    self.groups.append((group_name,members))
   elif typ in (0x8c,0xb4):
    while i<len(b):self.ext.append(name());idx()
   elif typ in (0x90,0x91,0xb6,0xb7):
    group,seg=idx(),idx()
    if seg==0:num(2)
    while i<len(b):
     s=name();off=num(wide);idx();self.pubs[s]=(seg,off)
   elif typ in (0xa0,0xa1):
    s=idx();off=num(wide);chunk=b[i:];assert off+len(chunk)<=self.segs[s]['size'];assert not any(self.written[s][off:off+len(chunk)]);self.segs[s]['data'][off:off+len(chunk)]=chunk;self.written[s][off:off+len(chunk)]=bytes([1])*len(chunk);last=(s,off,len(chunk))
   elif typ in (0x9c,0x9d):
    while i<len(b):
     c=num(1)
     if c&128:
      loc=(c>>2)&15; off=((c&3)<<8)|num(1); assert loc==9,('unsupported fixup location',loc)
      fd=num(1)
      if fd&128:fm,fr=ft[(fd>>4)&3]
      else:
       fm=(fd>>4)&7; fr=idx() if fm<=2 else None
      if fd&8:tm,tr=tt[fd&3]
      else:tm=fd&3;tr=idx() if tm<=2 else num(2)
      disp=0 if fd&4 else num(wide)
      assert last and off+4<=last[2]
      assert fm==5 and fr is None and tm in (0,2), ('unsupported flat-image frame or target',fm,fr,tm)
      self.fix.append(Fix(last[0],last[1]+off,not bool(c&64),tm,tr,disp,fm,fr))
     else:
      method=(c>>2)&7;v=idx() if method<=2 else None
      (ft if c&64 else tt)[c&3]=(method,v)
   elif typ in (0xa2,0xa3):
    seg=idx(); off=num(wide)
    def block():
     nonlocal i
     rep=num(wide); count=num(2)
     if count: unit=b''.join(block() for _ in range(count))
     else:
      size=num(1);unit=b[i:i+size];i+=size
     return unit*rep
    chunk=b''
    while i<len(b):chunk+=block()
    assert off+len(chunk)<=self.segs[seg]['size'];self.segs[seg]['data'][off:off+len(chunk)]=chunk;self.written[seg][off:off+len(chunk)]=bytes([1])*len(chunk)
    last=None # Fixups against iterated records intentionally fail closed.
   p=end
   if typ in (0x8a,0x8b):break
  assert p==len(d),('trailing object data',p,len(d))
 def code_functions(self):
  out=[]
  for seg,s in enumerate(self.segs[1:],1):
   if s['class']!='CODE':continue
   assert all(self.written[seg]), ('code bytes missing LEDATA',seg)
   pubs=sorted((off,name) for name,(ss,off) in self.pubs.items() if ss==seg)
   for i,(off,name) in enumerate(pubs):
    end=pubs[i+1][0] if i+1<len(pubs) else s['size']
    out.append({'name':name,'seg':seg,'off':off,'size':end-off,'data':bytes(s['data'][off:end]),'fix':[f for f in self.fix if f.seg==seg and off<=f.off<end]})
  return out
