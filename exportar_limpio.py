"""Crea una copia ZIP limpia. No modifica los archivos originales.
Uso: py -3 exportar_limpio.py --optimizar-png
"""
import argparse, struct, zlib, zipfile
from pathlib import Path
SIGNATURE = b'\x89PNG\r\n\x1a\n'

def chunk(tag, payload):
    return struct.pack('>I', len(payload)) + tag + payload + struct.pack('>I', zlib.crc32(tag + payload) & 0xffffffff)

def recompress_png(data):
    if not data.startswith(SIGNATURE): return data
    try:
        pos=8; parts=[]; indices=[]
        while pos<len(data):
            n=struct.unpack_from('>I',data,pos)[0]; end=pos+12+n
            if end>len(data): return data
            tag=data[pos+4:pos+8]
            if tag==b'IDAT': indices.append(len(parts))
            parts.append((tag,data[pos+8:pos+8+n],data[pos:end]));pos=end
        if not indices or indices!=list(range(indices[0],indices[-1]+1)): return data
        old=b''.join(parts[i][1] for i in indices); raw=zlib.decompress(old)
        better=zlib.compress(raw,9)
        if len(better)>=len(old) or zlib.decompress(better)!=raw: return data
        result=SIGNATURE+b''.join(p[2] for p in parts[:indices[0]])+chunk(b'IDAT',better)+b''.join(p[2] for p in parts[indices[-1]+1:])
        return result if len(result)<len(data) else data
    except (ValueError,struct.error,zlib.error): return data

def main():
    parser=argparse.ArgumentParser(description='Crear un ZIP limpio sin tocar originales')
    parser.add_argument('--optimizar-png',action='store_true');parser.add_argument('--output',type=Path)
    args=parser.parse_args();root=Path(__file__).resolve().parent
    output=(args.output or root.parent/'RiftFighters_P12_Limpio.zip').resolve()
    excluded={'.git','.qtcreator','.idea','.vscode','__pycache__','CMakeFiles'}
    def include(p):
        return not any(part in excluded or part.lower().startswith(('build','cmake-build-')) for part in p.relative_to(root).parts) and not p.is_symlink() and p.resolve()!=output and p.suffix.lower() not in {'.zip','.rcc','.exe','.obj','.o','.user','.pyc'}
    paths=[p for p in sorted(root.rglob('*')) if include(p)];saved=changed=0
    with zipfile.ZipFile(output,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
        for p in paths:
            name=(Path('RiftFighters')/p.relative_to(root)).as_posix()
            if p.is_dir(): archive.writestr(name+'/',b'');continue
            if not p.is_file(): continue
            if args.optimizar_png and p.suffix.lower()=='.png':
                before=p.read_bytes();after=recompress_png(before);saved+=len(before)-len(after);changed+=int(len(after)<len(before));archive.writestr(name,after)
            else: archive.write(p,name)
    print(f'ZIP: {output}\nTamano: {output.stat().st_size/2**20:.1f} MiB\nPNG reducidos: {changed}; ahorro interno: {saved/2**20:.1f} MiB')
if __name__=='__main__': main()
