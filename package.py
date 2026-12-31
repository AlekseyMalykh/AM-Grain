"""Package the verified ARM64 effect and a separate standalone source tree."""
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
out = root / 'dist'
out.mkdir(exist_ok=True)
prefix = 'AM-Grain-0.4.0'
library = root / 'build/am-grain-arm64.so'
elf = library.read_bytes()
if elf[:6] != b'\x7fELF\x02\x01' or elf[16:20] != b'\x03\x00\xb7\x00':
    raise ValueError('Expected an ELF64 AArch64 shared library')
target = 'VST2 Plugins/Am MOD - VST - AM Grain 0.4.0/VST/' + library.name
binary = out / (prefix + '-mpc-arm64.zip')
source = out / (prefix + '-source.zip')
with ZipFile(binary, 'w', ZIP_DEFLATED) as z:
    z.write(library, target)
    z.write(root / 'README.ru.md', prefix + '.ru.md')
    for frame in ('region.png','drift.png'):
        z.write(root / 'docs/screens' / frame, 'docs/screens/' + frame)
    z.write(root / 'include/LICENSE-sample-plugin-sdk.txt', 'LICENSE-sample-plugin-sdk.txt')
    z.write(root / 'THIRD_PARTY.md', 'THIRD_PARTY.md')
with ZipFile(source, 'w', ZIP_DEFLATED) as z:
    for folder in ('src', 'include', 'tests', 'docs', 'samplemods'):
        for f in sorted((root / folder).rglob('*')):
            if f.is_file():
                z.write(f, prefix + '/' + f.relative_to(root).as_posix())
    for name in ('README.md','README.ru.md','THIRD_PARTY.md','Makefile','package.py',
                 'build.sh','check-project.sh','check-sanitized.sh','verify-final.sh','.gitignore','.gitattributes'):
        z.write(root / name, prefix + '/' + name)
for path in (binary, source):
    with ZipFile(path) as z:
        assert not z.testzip()
        if path == binary:
            assert z.read(target) == elf
        else:
            assert not any(n.endswith('.so') for n in z.namelist())
(out / 'SHA256SUMS').write_text(''.join(sha256(f.read_bytes()).hexdigest() + '  ' +
    f.name + '\n' for f in (binary, source)), encoding='ascii')
print((out / 'SHA256SUMS').read_text())
