# Generate a small standard AMD64 COFF object for Win32 import tables.
import struct as s, pathlib, sys
def build(dlls,out):
    sections=[]; syms=[]
    def section(name): 
        sections.append((name,bytearray(),[])); return len(sections)
    desc=section('.idata$2'); ilt=section('.idata$4'); iat=section('.idata$5'); hints=section('.idata$6'); anchor=section('.data')
    def data(i):return sections[i-1][1]
    def sym(name,i,off):
        syms.append((name,i,off)); return len(syms)-1
    def loc(i,name):return sym(name,i,len(data(i)))
    def ref(i,j,typ=3,sz=4):
        sections[i-1][2].append((len(data(i)),j,typ));data(i).extend(b'\0'*sz)
    for dll, funcs in dlls.items():
        dllname=loc(hints,'dll_'+dll);data(hints).extend(dll.encode()+b'\0')
        while len(data(hints))%2:data(hints).append(0)
        a=loc(ilt,'ilt_'+dll); b=loc(iat,'iat_'+dll)
        ref(desc,a);data(desc).extend(b'\0'*8);ref(desc,dllname);ref(desc,b)
        for f in funcs:
            h=loc(hints,'hint_'+f);data(hints).extend(b'\0\0'+f.encode()+b'\0')
            while len(data(hints))%2:data(hints).append(0)
            ref(ilt,h,sz=8);loc(iat,'__imp_'+f);ref(iat,h,sz=8)
        data(ilt).extend(b'\0'*8);data(iat).extend(b'\0'*8)
    # Relocated pointer gives loader a standard base-relocation entry for ASLR.
    loc(anchor,'pe_reloc_anchor');ref(anchor, a,typ=1,sz=8)
    strtab=bytearray(b'\0'*4)
    def sn(n):
        b=n.encode()
        if len(b)<=8:return b.ljust(8,b'\0')
        o=len(strtab);strtab.extend(b+b'\0');return s.pack('<II',0,o)
    headers=bytearray(); body=bytearray(); pos=20+40*len(sections)
    for name,d,rs in sections:
        raw=pos+len(body);body.extend(d);rel=pos+len(body)
        for r in rs:body.extend(s.pack('<IIH',*r))
        headers.extend(s.pack('<8sIIIIIIHHI',name.encode(),0,0,len(d),raw,rel if rs else 0,0,len(rs),0,0xc0300040))
    so=pos+len(body)
    table=b''.join(s.pack('<8sIhHBB',sn(n),v,i,0,2,0) for n,i,v in syms);s.pack_into('<I',strtab,0,len(strtab))
    pathlib.Path(out).write_bytes(s.pack('<HHIIIHH',0x8664,len(sections),0,so,len(syms),0,0)+headers+body+table+strtab)
if __name__=='__main__': build({'KERNEL32.dll':['ExitProcess']},sys.argv[1])
