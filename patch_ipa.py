"""Patch only the supplied BOZ 1.3.5 executable; retain all game assets. Python 3.9+."""
import argparse, hashlib, pathlib, struct, zipfile, shutil, sys
EXE='Payload/blackops.app/blackops'
LIB='Payload/blackops.app/Frameworks/BOZController.dylib'
INSTALL=b'@executable_path/Frameworks/BOZController.dylib\0'
EXPECTED='2e540aed3f666079bdeb51d6372fe0449bbc51ead0443f1527c7ca0def0e4930'
def patch_exe(b):
    if hashlib.sha256(b).hexdigest()!=EXPECTED: raise ValueError('Wrong executable: this patch is for the exact uploaded v1.3.5 IPA.')
    magic,num=struct.unpack_from('>II',b); assert magic==0xcafebabe
    for i in range(num):
        cpu,sub,off,size,align=struct.unpack_from('>IIIII',b,8+i*20)
        if cpu==0x100000c: break
    else: raise ValueError('ARM64 slice missing')
    assert struct.unpack_from('<I',b,off)[0]==0xfeedfacf
    n,s=struct.unpack_from('<II',b,off+16); end=off+32+s
    cmdsize=(24+len(INSTALL)+7)&~7
    cmd=struct.pack('<IIIIII',0xc,cmdsize,24,0,0,0)+INSTALL
    cmd=cmd.ljust(cmdsize,b'\0')
    assert end+cmdsize<=off+0x4000 and not any(b[end:end+cmdsize]),'No safe load-command padding'
    out=bytearray(b);out[end:end+cmdsize]=cmd;struct.pack_into('<II',out,off+16,n+1,s+cmdsize)
    return bytes(out)
def validate_dylib(b):
    if len(b)<32: raise ValueError('Missing dylib')
    magic,cpu,sub,kind,n,s,flags,res=struct.unpack_from('<IIIIIIII',b)
    if (magic,cpu,kind)!=(0xfeedfacf,0x100000c,6): raise ValueError('Bridge is not an ARM64 Mach-O dylib')
    pos=32; ios=False; name=False
    for _ in range(n):
        cmd,sz=struct.unpack_from('<II',b,pos)
        if sz<8 or pos+sz>32+s: raise ValueError('Bad dylib load command')
        if cmd==0x32 and struct.unpack_from('<I',b,pos+8)[0]==2: ios=True
        if cmd==0x25: ios=True
        if cmd==0xd:
            start=struct.unpack_from('<I',b,pos+8)[0];name=b[pos+start:pos+sz].split(b'\0')[0]==INSTALL[:-1]
        pos+=sz
    if not ios or not name: raise ValueError('Bridge has wrong platform or install name')
def patch_ipa(src,lib,out):
    if src.resolve()==out.resolve() or out.exists(): raise ValueError('Choose a new output filename; original is never overwritten.')
    dylib=lib.read_bytes();validate_dylib(dylib)
    with zipfile.ZipFile(src) as zi:
        patched=patch_exe(zi.read(EXE))
        if LIB in zi.namelist(): raise ValueError('Bridge already present')
        try:
            with zipfile.ZipFile(out,'x',allowZip64=True) as zo:
                for ent in zi.infolist():
                    if ent.filename==EXE: zo.writestr(ent,patched)
                    elif ent.is_dir(): zo.writestr(ent,b'')
                    else:
                        with zi.open(ent) as r,zo.open(ent,'w',force_zip64=False) as w: shutil.copyfileobj(r,w,1024*1024)
                ent=zipfile.ZipInfo(LIB);ent.create_system=3;ent.external_attr=0o100755<<16;ent.compress_type=zipfile.ZIP_DEFLATED;zo.writestr(ent,dylib)
            with zipfile.ZipFile(out) as z:
                if z.testzip(): raise ValueError('Output ZIP failed CRC check')
        except Exception:
            out.unlink(missing_ok=True);raise
    print('Created:',out,'\nUnsigned modification: re-sign using SideStore. Original IPA unchanged.')
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('ipa',nargs='?',type=pathlib.Path);p.add_argument('--dylib',type=pathlib.Path,default=pathlib.Path(__file__).resolve().with_name('BOZController.dylib'));p.add_argument('--output',type=pathlib.Path);a=p.parse_args()
    src=a.ipa
    if src is None:
        import tkinter as tk
        from tkinter import filedialog
        root=tk.Tk();root.withdraw();selected=filedialog.askopenfilename(title='Select original BOZ v1.3.5 IPA',filetypes=[('iOS app','*.ipa')]);root.destroy()
        if not selected:return
        src=pathlib.Path(selected)
    out=a.output or src.with_name('BOZ-v1.3.5-PS4-unsigned.ipa');patch_ipa(src,a.dylib,out)
if __name__=='__main__':
    try:main()
    except Exception as e:print('ERROR:',e,file=sys.stderr);sys.exit(1)
