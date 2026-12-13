import sys,pathlib
def read(f):
 return {s.split()[1]:int(s.split()[0],16) for s in open(f) if s.strip()}
old=read('stock.crc')
new=read(sys.argv[1])
missing=sorted(old.keys()-new.keys())
changed=sorted(k for k in old.keys() & new.keys() if old[k]!=new[k])
print('stock',len(old),'new',len(new),'missing',len(missing),'changed',len(changed))
for k in missing[:25]:print('missing',k)
for k in changed[:25]:print('diff',k,hex(old[k]),hex(new[k]))
sys.exit(bool(missing or changed))
