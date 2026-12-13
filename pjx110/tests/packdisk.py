"""Export nonzero pages of a newly formatted local 36 GiB sparse image."""
import sys,os,struct,errno
from pathlib import Path
p=Path(sys.argv[1])
assert p.is_file()and not p.is_symlink()and p.stat().st_size==36*1024**3
with p.open('rb')as f,open('disk','wb')as out:
 offset=0;n=0
 while True:
  try:i=os.lseek(f.fileno(),offset,os.SEEK_DATA)
  except OSError as e:
   if e.errno!=errno.ENXIO:raise
   break
  offset=os.lseek(f.fileno(),i,os.SEEK_HOLE)
  assert i%4096==0 and offset%4096==0
  while i<offset:
   d=os.pread(f.fileno(),4096,i)
   assert len(d)==4096
   if d!=bytes(4096):
    out.write(struct.pack('<Q',i));out.write(d);n+=1
   i+=4096
 for o in [1024,5120]:
  d=os.pread(f.fileno(),3072,o)
  assert struct.unpack_from('<I',d)[0]==0xf2f52010
  z=struct.unpack_from('<I',d,2180)[0]
  assert z&0x2009==0x2009 and not(z&0x800)
  print('magic valid, features',hex(z),'block count',struct.unpack_from('<Q',d,36)[0])
 print(n,'nonempty blocks')
