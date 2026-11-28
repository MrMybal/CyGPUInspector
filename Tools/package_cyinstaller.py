"""Build the complete Windows setup and autonomous portable release locally."""
import argparse
import hashlib
import json
import pathlib
import re
import shutil
import subprocess
import sys
from package_release import source_version

ROOT = pathlib.Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--engine', type=pathlib.Path, required=True)
    parser.add_argument('--engine-source', type=pathlib.Path, default=ROOT.parent/'CyInstaller')
    parser.add_argument('--output', type=pathlib.Path, required=True)
    parser.add_argument('--plugin-builds', type=pathlib.Path, required=True)
    parser.add_argument('--dxc', type=pathlib.Path, required=True)
    parser.add_argument('--previous', type=pathlib.Path)
    args = parser.parse_args()
    engine = args.engine.resolve()
    origin = json.loads((ROOT/'.cyinstaller/UPSTREAM.json').read_text(encoding='utf-8'))
    for name, expected in origin['executables'].items():
        file = engine.parent/name
        if not file.is_file() or hashlib.sha256(file.read_bytes()).hexdigest() != expected:
            parser.error('Use the verified published CyInstaller CLI/UI pair pinned in .cyinstaller/UPSTREAM.json')
    manifest = json.loads((ROOT/'.cyinstaller/cyinstaller.json').read_text(encoding='utf-8'))
    if manifest.get('signing') != {'mode': 'github'}:
        parser.error('This distribution explicitly uses GitHub verification without a signing key')
    version = source_version()
    declared = re.search(r'project\(CyGPUInspector\s+VERSION\s+([^\s)]+)', (ROOT/'CMakeLists.txt').read_text(encoding='utf-8-sig'))
    if not declared or declared.group(1) != version or f'## [{version}]' not in (ROOT/'CHANGELOG.md').read_text(encoding='utf-8'):
        parser.error('CMake, version header and changelog must agree')
    output = args.output.resolve()
    if output.exists(): parser.error('--output must be a new directory')
    subprocess.run([str(engine),'manifest','validate',str(ROOT/'.cyinstaller/cyinstaller.json')],check=True)
    output.mkdir(parents=True)
    package_args = [sys.executable,str(ROOT/'Tools/package_release.py'),'--plugin-builds',str(args.plugin_builds.resolve()),
                    '--version',version,'--output-root',str(output/'staging'),'--dxc',str(args.dxc.resolve())]
    subprocess.run(package_args,cwd=ROOT,check=True)
    payload = output/'staging'/f'CyGPUInspector-{version}-win64'
    notices = payload/'LICENCES/CyInstaller'
    shutil.copytree(args.engine_source/'licenses',notices,dirs_exist_ok=True)
    shutil.copy2(args.engine_source/'LICENSE',notices/'LICENSE.txt')
    (notices/'UPSTREAM.json').write_text(json.dumps(origin,indent=2)+'\n',encoding='utf-8')
    command = [str(engine),'--json','release','--manifest',str(ROOT/'.cyinstaller/cyinstaller.json'),
               '--changelog',str(ROOT/'CHANGELOG.md'),'--app-dir',str(payload),'--version',version,'--out',str(output/'release')]
    if args.previous: command += ['--previous',str(args.previous.resolve())]
    subprocess.run(command,cwd=ROOT,check=True)
    for required in [f'CyGPUInspector-{version}-win-x64-setup.exe',f'CyGPUInspector-{version}-win-x64-portable.zip',
                     f'CyGPUInspector-{version}-win-x64-portable-payload.zip','cyinstall-win-x64.zip','cyinstaller.json','update.json','SHA256SUMS.txt']:
        if not (output/'release'/required).is_file():raise RuntimeError('Missing release asset: '+required)
    if (output/'release/update.json.sig').exists():raise RuntimeError('GitHub mode must not claim a cryptographic signature')
    print('Complete GitHub-mode release:',output/'release')

if __name__ == '__main__':
    main()
