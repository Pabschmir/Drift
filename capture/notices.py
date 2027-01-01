"""Recreate the license inventory from the exact Cargo lockfile and active Rust toolchain."""
import hashlib,tomllib,zipfile,subprocess,os
from pathlib import Path
out=Path('notices')
registry=Path(os.getenv('CARGO_HOME',Path.home()/'.cargo'))/'registry'
rows=['# Locked dependencies','','The selected license for dual-licensed crates is MIT. The Unicode data license also applies to unicode-ident. Exact Cargo checksums are in [Cargo.lock](../Cargo.lock).','','| Package | Version | Declared license | Text |','| --- | --- | --- | --- |']
known={}
for pkg in tomllib.loads(Path('Cargo.lock').read_text())['package']:
    if 'checksum' not in pkg:continue
    name,ver=pkg['name'],pkg['version']
    d=next((registry/'src').glob('*/'+name+'-'+ver))
    tar=registry/'cache'/d.parent.name/(d.name+'.crate')
    assert hashlib.sha256(tar.read_bytes()).hexdigest()==pkg['checksum']
    license=tomllib.loads((d/'Cargo.toml').read_text(encoding='utf8'))['package']['license']
    links=[]
    for p in d.iterdir():
        if p.name.lower() not in ('license-mit','license-unicode'):continue
        raw=p.read_bytes()
        file=known.setdefault(raw,name+'-'+p.name+'.txt')
        (out/file).write_bytes(raw)
        links.append(f'[{p.name}]({file})')
    assert links,name
    rows.append(f'| {name} | {ver} | {license} | {" · ".join(links)} |')
doc=Path(subprocess.check_output(['rustc','--print','sysroot'],text=True).strip())/'share/doc/rust'
rustc=subprocess.check_output(['rustc','--version'],text=True).strip()
with zipfile.ZipFile(out/'Rust-library.zip','w',compression=zipfile.ZIP_DEFLATED) as z:
    for p in [doc/'COPYRIGHT-library.html',*sorted((doc/'licenses').glob('*.txt'))]:
        z.write(p,p.relative_to(doc))
rows+=['',f'Toolchain used for the x64 helper was {rustc}. Its [library notices and licenses](Rust-library.zip) are included intact. The archive covers the standard library and may include components absent from this helper.','',
'See [Crust](Crust-MIT.txt) and the [unaltered upstream attribution](THIRD-PARTY.md). The retained NVIDIA header notice belongs to the upstream inventory. The direct NVENC bindings are excluded here. Windows supplies the graphics, media, COM and audio APIs. No FFmpeg binary is bundled.']
(out/'DEPENDENCIES.md').write_text('\n'.join(rows)+'\n',encoding='utf8')
