"""Build the D3D11 runtime shaders locally using the Windows system compiler."""
from pathlib import Path
import ctypes as c
base = Path(__file__).resolve().parent
src = base / 'effects'
out = base / 'shaders'
p=c.c_void_p;uint=c.c_uint
d3d=c.WinDLL('d3dcompiler_47.dll', winmode=0x800)
d3d.D3DCompileFromFile.argtypes=[c.c_wchar_p,p,p,c.c_char_p,c.c_char_p,uint,uint,c.POINTER(p),c.POINTER(p)]
d3d.D3DCompileFromFile.restype=c.c_long
def data(blob):
    if not blob:return b''
    methods=c.cast(blob,c.POINTER(c.POINTER(p))).contents
    start=c.WINFUNCTYPE(p,p)(methods[3])(blob)
    length=c.WINFUNCTYPE(c.c_size_t,p)(methods[4])(blob)
    arr=c.string_at(start,length)
    c.WINFUNCTYPE(uint,p)(methods[2])(blob)
    return arr
def compile_file(name,entries,debug=False):
    file=src/name
    ok=True
    for title in entries:
        shader=p();message=p()
        stage=b'cs_5_0'if title.endswith('CS')else b'vs_5_0'if title.endswith('VS')else b'ps_5_0'
        flags=2048|(4 if debug else 1<<15)
        rc=d3d.D3DCompileFromFile(str(file),None,p(1),title.encode(),stage,flags,0,c.byref(shader),c.byref(message))
        error=data(message).decode('utf8','replace').rstrip('\0\n')
        result=data(shader)
        if rc!=0:
            print(title,hex(rc&0xffffffff),error[:1240]);ok=False;break
        if error:(out/(title+'.warnings')).write_text(error,'utf8')
        dest=out/(title+'.cso')
        if not dest.exists() or dest.read_bytes()!=result:dest.write_bytes(result)
        print(title,len(result),flush=True)
    return ok

if __name__=='__main__':
    out.mkdir(exist_ok=True)

    if not compile_file('skyprobe.hlsl',['SkyProbeCS']):raise SystemExit(1)
    if not compile_file('draw.hlsl',['FullVS','LandVS','ShadowVS','MaskPS','LandPS','CoveragePS','CoveredPS','aoPS','LightPS','VolumetricPS','PolishPS','SheetPS','PassageSky','PassageLand','PassagePS','SprayPS']):raise SystemExit(1)
    if not compile_file('post.hlsl',['TemporalPS','BloomPS','FinalPS','MeasurePS']):raise SystemExit(1)
