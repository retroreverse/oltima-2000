"""Check NT source preservation, address coverage, compiler offsets and whole-DLL identity.

--compiler measures every record/field using the production BCC32 configuration.
--self-test verifies that token, annotation, branch and byte-run mutations fail.
Diagnostics are aggregate only; no protected source or table contents are printed.
"""
from pathlib import Path
import hashlib,json,re,struct,sys
from polish_csplit import split,tokens
from polish_support import signature,mapped_addresses
H=Path(__file__).resolve().parent
SHA='13aa4e569af3bf7312cbdb02d733a7fda4fe5e18b09e245358802b4f6e18b50e'

def source_check(text,expected,addresses):
    assert signature(text)==expected,'source token preservation'
    code=' '.join(text[a:b] for k,a,b in tokens(text) if k not in ('ws','comment','str','chr'))
    assert not re.search(r'\b(?:asm|__asm|__emit__)\b',code),'inline assembly'
    assert not re.search(r'\b0x[\da-fA-F]{2}\s*,\s*0x[\da-fA-F]{2}\s*,\s*0x[\da-fA-F]{2}\b',code),'raw bytes'
    for k,a,b in tokens(text):
        if k=='word' and text[a:b]=='goto':assert '(sic)' in text[b:text.find('\n',b)],'unexplained goto'
    count=omitted=0;items=split(text)
    for i,it in enumerate(items):
        if it[0]!='func':continue
        name=it[2];before=items[i-1][1]
        if name=='empty_unused_routine':
            assert re.search(r'Original address: none \(unused static; omitted by BCC32 in NT\)\.\s*\*/\s*$',before),'omitted-static annotation'
            omitted+=1
        else:
            assert re.search(r'Original address: 0x'+f'{addresses[name]:08X}'+r'\.\s*\*/\s*$',before),'function VA annotation'
            count+=1
    return count,omitted

def header_check(text,layout):
    count=0
    for m in re.finditer(r'(?m)^struct (\w+)\s*\{(.*?)^};',text,re.S):
        for field,value in layout[m[1]].items():
            if field=='$size':continue
            pat=r'(?m)^([^\n;]*\b'+re.escape(field)+r'\b[^\n;]*;)([^\n]*)'
            match=re.search(pat,m[2]);assert match,'field missing'
            if field=='onHoldText':
                prefix=m[2][:match.start()]
                assert re.search(r'NT \+0x'+f'{value:02X}'+r'; \(sic\) Keep onHoldText, trial and key: BCC32 heap layout\. \*/\s*$',prefix),'heap-layout annotation'
                assert 'char onHoldText[150];' in match[1],'onHoldText declaration'
            else:
                assert re.search(r'\+0x'+f'{value:02X}'+r'\b',match[2]),'NT field offset'
            if field.startswith('unk_'):
                assert '(sic) unread in DIAOLT.DLL' in m[2][:match.start()].splitlines()[-1],'unread-field annotation'
            count+=1
    assert count==232,'field coverage'
    return count

def compiler_check(layout):
    import borland
    from config import BC,BC_SYS,CFLAGS,SDK_INCLUDE,SRC
    from omf import OMF
    keys=[];expr=[]
    for record,fields in layout.items():
        for field in fields:
            keys.append((record,field));expr.append('sizeof(struct '+record+')' if field=='$size' else 'offsetof(struct '+record+', '+field+')')
    probe=SRC/'POLISH_LAYOUT.C'
    assert not probe.exists(),'probe file already exists'
    try:
        probe.write_text('#include <stddef.h>\n#include "gcomm.h"\n#include "majorbbs.h"\n#include "oltima.h"\nunsigned long polish_layout[] = {\n'+',\n'.join(expr)+'\n};\n')
        borland.bcc32(SRC,[probe.name],H/'OBJ',CFLAGS,['.',SDK_INCLUDE,BC/'INCLUDE',BC_SYS],'LAYOUT.LOG')
        obj=OMF(H/'OBJ/POLISH_LAYOUT.obj');seg,off=obj.pubs['_polish_layout'];data=obj.segs[seg]['data'][off:off+len(keys)*4]
        values=struct.unpack('<'+'I'*len(keys),data)
        assert all(layout[record][field]==value for (record,field),value in zip(keys,values)),'compiler layout mismatch'
    finally:probe.unlink(missing_ok=True)
    print('Compiler layout audit: 23 record sizes and 232 field offsets passed')

def self_test(header,layout):
    good='/* Read the value. Original address: 0x00401120. */\nvoid example(void) { return; }\n'
    expected=signature(good);addresses={'example':0x401120}
    assert source_check(good,expected,addresses)==(1,0)
    cases=[(good.replace('return;','return 1;'),expected), (good.replace('0x00401120','0x00401121'),expected)]
    for old,new in [('return;','goto exit;'),('return;','__emit__(1);'),('return;','int a[]={0x01,0x02,0x03};')]:
        mutant=good.replace(old,new);cases.append((mutant,signature(mutant)))
    for mutant,stamp in cases:
        try:source_check(mutant,stamp,addresses)
        except AssertionError:continue
        raise AssertionError('source audit mutation escaped')
    try:header_check(header.replace('/* +0x00','/* +0xFF',1),layout)
    except AssertionError:pass
    else:raise AssertionError('offset mutation escaped')
    print('Audit self-tests: 6 rejection classes passed')

def main():
    baseline=json.loads((H/'polish-baseline.json').read_text());addresses=mapped_addresses()
    assert addresses==json.loads((H/'function-addresses-nt.json').read_text()),'address manifest changed'
    count=omitted=gotos=0
    for f in sorted((H/'SRC').glob('*.C')):
        text=f.read_text('latin1');a,b=source_check(text,baseline[f.name]['tokens_sha256'],addresses);count+=a;omitted+=b
        gotos+=sum(k=='word' and text[a:b]=='goto' for k,a,b in tokens(text))
    assert count==273 and omitted==1,'function coverage'
    header=(H/'SRC/OLTIMA.H').read_text('latin1');assert signature(header)==baseline['OLTIMA.H']['tokens_sha256'],'header declarations changed'
    layout=json.loads((H/'layout-nt.json').read_text());fields=header_check(header,layout)
    if '--self-test' in sys.argv:self_test(header,layout)
    if '--compiler' in sys.argv:compiler_check(layout)
    a=(H/'diaolt.DLL').read_bytes();b=(H/'ref/DIAOLT.DLL').read_bytes()
    assert len(a)==163840 and a==b and hashlib.sha256(a).hexdigest()==SHA,'DLL identity failed'
    print(f'PASS: onHoldText and all source tokens preserved; {gotos} gotos; {count}/273 NT VAs plus {omitted} omitted static; {fields} field offsets; exact SHA-256 {SHA}')
if __name__=='__main__':main()
