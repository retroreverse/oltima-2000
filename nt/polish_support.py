"""Bounded source-only helpers for the NT polish audit; never display source bodies."""
from pathlib import Path
import hashlib,re,struct
from polish_csplit import split,tokens
H=Path(__file__).resolve().parent

def signature(text):
    return hashlib.sha256(''.join(text[a:b] for k,a,b in tokens(text) if k not in ('ws','comment')).encode('latin1')).hexdigest()

def mapped_addresses():
    from match import object_sides
    b=(H/'ref/DIAOLT.DLL').read_bytes();pe=struct.unpack_from('<I',b,60)[0];base=struct.unpack_from('<I',b,pe+52)[0]
    text=(H/'diaolt.MAP').read_text()
    public={m[2]:base+0x1000+int(m[1],16) for m in re.finditer(r'(?m)^\s*0001:([\dA-Fa-f]+)\s+(?:Idle\s+)?_(\w+)\s*$',text)}
    result={}
    for f in sorted((H/'SRC').glob('*.C')):
        funcs=[it[2] for it in split(f.read_text('latin1')) if it[0]=='func' and it[2]!='empty_unused_routine']
        sides=object_sides(f.stem);assert len(sides)==len(funcs),'object function count'
        start=int(re.search(r'0001:([\dA-Fa-f]+)\s+[\dA-Fa-f]+ C=CODE.*?M='+f.name+r'\s',text)[1],16)
        cursor=base+0x1000+start
        for name,side in zip(funcs,sides):
            if ':static+' in side.name:assert cursor==base+0x1000+start+int(side.name.split('+')[1],16),'static function address'
            else:assert side.name.split(':')[1]=='_'+name and public[name]==cursor,'public function address'
            result[name]=cursor;cursor+=len(side.masked)
    return result
