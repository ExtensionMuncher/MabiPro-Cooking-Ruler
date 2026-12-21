# Convert GCC ELF64 objects into COFF, fixing relocation semantics explicitly.
import struct as s, subprocess, pathlib, sys
def unpack(fmt,b,o): return s.unpack_from('<'+fmt,b,o)
def convert(src,dst):
    b=pathlib.Path(src).read_bytes()
    shoff=unpack('Q',b,40)[0]; shsize,shnum,shstr=unpack('HHH',b,58)
    sh=[unpack('IIQQQQIIQQ',b,shoff+i*shsize) for i in range(shnum)]
    st=sh[shstr]; strings=b[st[4]:st[4]+st[5]]
    def cstr(st,o): return st[o:st.index(b'\0',o)].decode()
    names=[cstr(strings,x[0]) for x in sh]
    subprocess.run(['objcopy','-O','pe-x86-64',src,dst],check=True)
    c=bytearray(pathlib.Path(dst).read_bytes()); _,count,_,symoff,nsym,opt,_=unpack('HHIIIHH',c,0)
    coffstr=c[symoff+nsym*18:]
    offsets={}; coff_sections={}; coff_symbols={}; section_symbols={}
    for i in range(count):
        o=20+opt+i*40; name=bytes(c[o:o+8]).rstrip(b'\0').decode()
        if name.startswith('/'):name=cstr(coffstr,int(name[1:]))
        _,_,size,raw,rel,_,nrel,_,_=unpack('IIIIIIHHI',c,o+8)
        offsets[name]=(raw,rel,nrel); coff_sections[name]=i+1
    i=0
    while i<nsym:
        o=symoff+i*18
        n=c[o:o+8]
        name=cstr(coffstr,unpack('I',n,4)[0]) if n[:4]==b'\0'*4 else bytes(n).rstrip(b'\0').decode()
        value,sec,typ,cls,aux=unpack('IhHBB',c,o+8)
        coff_symbols[(name,sec,value)]=i
        if sec>0 and cls in (2,3):section_symbols.setdefault(sec,(i,value))
        i+=1+aux
    for n,x in enumerate(sh):
        if x[1]!=4: continue # SHT_RELA
        target=names[x[7]]; raw,rel,nrel=offsets[target]
        elfsym=sh[x[6]]; est=sh[elfsym[6]]; namestr=b[est[4]:est[4]+est[5]]
        entries={unpack('QQq',b,k)[0]:unpack('QQq',b,k)[1:] for k in range(x[4],x[4]+x[5],x[9])}
        assert nrel==len(entries),(target,nrel,len(entries))
        for k in range(nrel):
            ro=rel+k*10; raddr,_,_=unpack('IIH',c,ro); info,addend=entries[raddr]; kind=info&0xffffffff
            en,ei,eo,es,ev,esize=unpack('IBBHQQ',b,elfsym[4]+(info>>32)*elfsym[9])
            if ei&15==3: # STT_SECTION: BFD objcopy loses unnamed section symbols.
                index,base=section_symbols[coff_sections[names[es]]];addend-=base
            else:
                section=0 if es==0 else coff_sections[names[es]]
                index=coff_symbols[(cstr(namestr,en),section,ev)]
            s.pack_into('<I',c,ro+4,index)
            if kind in (2,4): typ=4; value=addend+4; fmt='i' # REL32, relative to end of operand
            elif kind==1: typ=1; value=addend; fmt='q'
            elif kind in (10,11): typ=2; value=addend; fmt='i'
            else: raise ValueError((target,kind,raddr))
            s.pack_into('<H',c,ro+8,typ); s.pack_into('<'+fmt,c,raw+raddr,value)
    pathlib.Path(dst).write_bytes(c)
if __name__=='__main__':convert(*sys.argv[1:])
