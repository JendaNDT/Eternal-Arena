"""Make a portable directory, checksum index and a ZIP, verified after extraction."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def package(archive, engine, source, output, label):
    # Compare before copying anything. The UAT archive is a build product,
    # not an independent reference for a file copied from the installed engine.
    shipped = archive / 'EternalArena/Binaries/Win64/DML/x64/DirectML.dll'
    installed = engine / 'Source/ThirdParty/DirectML/bin/Win64/DirectML.dll'
    if digest(shipped) != digest(installed):
        raise ValueError('DirectML.dll differs from the engine used to build the game')
    if (archive / 'EternalArena/Binaries/Win64/EternalArena-Win64-Shipping.exe').exists():
        for redist in (archive / 'Engine/Extras/Redist/en-us').glob('*'):
            if redist.is_file() and digest(redist) != digest(engine / 'Extras/Redist/en-us' / redist.name):
                raise ValueError(f'Prerequisite differs from engine: {redist.name}')
    if not label.isascii() or not label.replace('-', '').replace('.', '').isalnum():
        raise ValueError('Use a filename with ASCII letters, digits, dots and hyphens')
    if output.is_relative_to(archive):
        raise ValueError('Choose an output directory outside the archive')
    output.mkdir(parents=True, exist_ok=False)
    windows = output / 'Windows'
    shutil.copytree(archive, windows, ignore=shutil.ignore_patterns(
        '*.pdb', '*.log', 'Manifest_*', 'Saved', '*.dmp', '*.utrace'))

    def verify(path, report, *options):
        subprocess.run([sys.executable, '-B', Path(__file__).with_name('Test-Handoff.py'),
                        path, archive, report, '--source', source, *options], check=True)

    manifest = output / 'Manifest.json'
    verify(windows, manifest, '--make-index')
    # Keep repeat packaging of one UAT archive stable. Only this generated
    # index would get the time of the verification run instead of the build.
    stamp = (windows / 'EternalArena.exe').stat().st_mtime
    os.utime(windows / 'Soubory.json', (stamp, stamp))
    target = output / (label + '.zip')
    with zipfile.ZipFile(target, 'x', zipfile.ZIP_DEFLATED, compresslevel=5) as z:
        for path in sorted(windows.rglob('*')):
            if path.is_file():
                z.write(path, path.relative_to(output))
    with tempfile.TemporaryDirectory(dir=output) as temp:
        check = Path(temp) / 'check.json'
        with zipfile.ZipFile(target) as z:
            z.extractall(temp)
        verify(Path(temp) / 'Windows', check)
        if check.read_bytes() != manifest.read_bytes():
            raise ValueError('ZIP inventory mismatch')
    checksum = digest(target)
    (output / 'Windows.sha256').write_text(checksum + '  ' + target.name + '\n', encoding='utf-8')
    print(target.name, target.stat().st_size, checksum)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path, help='UAT Windows folder including the launchers and manifests')
    parser.add_argument('engine', type=Path, help='Engine directory used for this build')
    parser.add_argument('output', type=Path, help='New directory')
    parser.add_argument('--source', type=Path, default=Path(__file__).resolve().parents[1],
                        help='Clean build checkout at the exact compiled revision')
    parser.add_argument('--label', default='Eternal-Arena-Windows')
    args = parser.parse_args()
    package(args.archive.resolve(), args.engine.resolve(), args.source.resolve(),
            args.output.resolve(), args.label)
