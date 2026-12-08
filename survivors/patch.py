#!/usr/bin/env python3
"""BPS patch generator/applier; contains no game assets."""
import hashlib,struct,zlib,sys,pathlib
SHA='d3b806453369b4b086c792eb3c05a02f00057f50'
SIZE=0x1000000
crc=lambda b:zlib.crc32(b)&0xffffffff
pack=lambda n:struct.pack('<I',n)
def enc(n):
    out=bytearray()
    while True:
        x=n&127;n>>=7
        if not n:return bytes(out+bytes([x|128]))
        out.append(x);n-=1
def dec(b,p):
    n=0;s=1
    while True:
        x=b[p];p+=1;n+=(x&127)*s
        if x&128:return n,p
        s<<=7;n+=s
def cmd(n,mode):return enc(((n-1)<<2)|mode)
def build(src,code):
    assert len(src)==SIZE and hashlib.sha1(src).hexdigest()==SHA,'Wrong source ROM'
    assert 0<len(code)<SIZE-1
    branch=pack(0xea000000|(((0x09000000-0x08000008)//4)&0xffffff))
    fill=SIZE-len(code)
    dst=branch+src[4:]+code+b'\xff'*fill
    b=b'BPS1'+enc(SIZE)+enc(2*SIZE)+enc(0)
    b+=cmd(4,1)+branch+cmd(SIZE-4,0)+cmd(len(code)+1,1)+code+b'\xff'
    # TargetCopy starts at the first FF and repeats with overlap.
    if fill>1:b+=cmd(fill-1,3)+enc((SIZE+len(code))*2)
    b+=pack(crc(src))+pack(crc(dst));b+=pack(crc(b))
    assert apply(src,b)==dst
    return b,dst
def apply(src,b):
    assert b[:4]==b'BPS1' and crc(b[:-4])==struct.unpack_from('<I',b,len(b)-4)[0]
    assert crc(src)==struct.unpack_from('<I',b,len(b)-12)[0],'Source CRC mismatch'
    ss,p=dec(b,4);ts,p=dec(b,p);ms,p=dec(b,p);p+=ms
    assert ss==len(src);out=bytearray();sr=tr=0
    while len(out)<ts:
        v,p=dec(b,p);n=(v>>2)+1;m=v&3
        if m==0:out+=src[len(out):len(out)+n]
        elif m==1:out+=b[p:p+n];p+=n
        else:
            d,p=dec(b,p);d=-(d>>1) if d&1 else d>>1
            if m==2:sr+=d;out+=src[sr:sr+n];sr+=n
            else:
                tr+=d
                assert 0<=tr<len(out)
                # repeated overlap optimized in chunks
                while n:
                    k=min(n,len(out)-tr);out+=out[tr:tr+k];tr+=k;n-=k
    assert p==len(b)-12 and len(out)==ts and crc(out)==struct.unpack_from('<I',b,len(b)-8)[0]
    return bytes(out)
if __name__=='__main__':
    action,*a=sys.argv[1:]
    if action=='build':
        src,code,out=map(pathlib.Path,a);b,dst=build(src.read_bytes(),code.read_bytes());out.write_bytes(b);print('patch bytes',len(b),'target bytes',len(dst),'target SHA1',hashlib.sha1(dst).hexdigest())
    elif action=='apply':
        src,patch,out=map(pathlib.Path,a);assert out.resolve()!=src.resolve();out.write_bytes(apply(src.read_bytes(),patch.read_bytes()));print(out)
