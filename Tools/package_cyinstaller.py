"""Build the complete Windows setup and autonomous portable release locally."""
import argparse
import hashlib
import json
import pathlib
import re
import shutil
import subprocess
import sys
import zipfile
from package_release import source_version, validate_help

ROOT = pathlib.Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--engine', type=pathlib.Path, required=True)
    parser.add_argument('--engine-source', type=pathlib.Path, default=ROOT.parent/'CyInstaller')
    parser.add_argument('--output', type=pathlib.Path, required=True)
    parser.add_argument('--app-dir', type=pathlib.Path, help='Reuse a complete validated application payload without rebuilding it')
    parser.add_argument('--reuse-payload', type=pathlib.Path, help='Preserve the published installed ZIP byte for byte for same-version repair compatibility')
    parser.add_argument('--plugin-builds', type=pathlib.Path)
    parser.add_argument('--dxc', type=pathlib.Path)
    parser.add_argument('--bin', type=pathlib.Path, help='Directory containing the locally compiled release binaries')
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
    if manifest['app']['name'] != 'CyGPUInspector' or not manifest['install'].get('allow_custom_dir'):
        parser.error('Keep the real application name and allow the user to choose the installation folder')
    for directory in manifest['install'].get('default_dir', {}).values():
        if pathlib.PurePosixPath(directory.replace('\\', '/')).name not in {'CyGPUInspector', '{app.name}'}:
            parser.error('The default installation folder must end with the real application name')
    if args.app_dir:
        original = args.app_dir.resolve()
        if not (original/'App/CyGPUInspectorApp.exe').is_file() or (original/'_cyinstall').exists():
            parser.error('--app-dir must be a complete application payload, without installed updater state')
    elif not args.plugin_builds or not args.dxc:
        parser.error('Supply --app-dir to reuse a payload, or --plugin-builds and --dxc to assemble build outputs')
    if args.reuse_payload:
        if not args.app_dir:parser.error('--reuse-payload requires --app-dir extracted from the validated published ZIP')
        with zipfile.ZipFile(args.reuse_payload) as archive:
            archived = {entry.filename: hashlib.sha256(archive.read(entry)).hexdigest() for entry in archive.infolist() if not entry.is_dir()}
        actual = {file.relative_to(original).as_posix(): hashlib.sha256(file.read_bytes()).hexdigest() for file in original.rglob('*') if file.is_file()}
        if actual != archived:parser.error('A same-version reused payload and its application folder must match exactly, including documentation')
    version = source_version()
    declared = re.search(r'project\(CyGPUInspector\s+VERSION\s+([^\s)]+)', (ROOT/'CMakeLists.txt').read_text(encoding='utf-8-sig'))
    if not declared or declared.group(1) != version or f'## [{version}]' not in (ROOT/'CHANGELOG.md').read_text(encoding='utf-8'):
        parser.error('CMake, version header and changelog must agree')
    output = args.output.resolve()
    if output.exists(): parser.error('--output must be a new directory')
    if args.app_dir and output.is_relative_to(original):parser.error('--output must be outside the reused application folder')
    subprocess.run([str(engine),'manifest','validate',str(ROOT/'.cyinstaller/cyinstaller.json')],check=True)
    output.mkdir(parents=True)
    payload = output/'staging'/f'CyGPUInspector-{version}-win64'
    if args.app_dir:
        shutil.copytree(original, payload)
    else:
        package_args = [sys.executable,str(ROOT/'Tools/package_release.py'),'--plugin-builds',str(args.plugin_builds.resolve()),
                        '--version',version,'--output-root',str(output/'staging'),'--dxc',str(args.dxc.resolve())]
        if args.bin: package_args += ['--bin',str(args.bin.resolve())]
        subprocess.run(package_args,cwd=ROOT,check=True)
    # A same-version repack retains the previously validated export and source provenance.
    # Its content integrity is checked; current source-doc edits ship as a standalone manual.
    help_problems = validate_help(lambda name: (payload/name).read_bytes(), check_source_inputs=not bool(args.reuse_payload))
    if help_problems:raise RuntimeError('Invalid or stale documentation payload: ' + '; '.join(help_problems))
    notices = payload/'LICENCES/CyInstaller'
    shutil.copytree(args.engine_source/'licenses',notices,dirs_exist_ok=True)
    shutil.copy2(args.engine_source/'LICENSE',notices/'LICENSE.txt')
    (notices/'UPSTREAM.json').write_text(json.dumps(origin,indent=2)+'\n',encoding='utf-8')
    command = [str(engine),'--json','release','--manifest',str(ROOT/'.cyinstaller/cyinstaller.json'),
               '--changelog',str(ROOT/'CHANGELOG.md'),'--app-dir',str(payload),'--version',version,'--out',str(output/'release')]
    if args.previous: command += ['--previous',str(args.previous.resolve())]
    subprocess.run(command,cwd=ROOT,check=True)
    if args.reuse_payload:
        release = output/'release'
        installed_payload = release/f'CyGPUInspector-{version}-win-x64.zip'
        shutil.copy2(args.reuse_payload, installed_payload)
        subprocess.run([str(engine),'--json','pack','--manifest',str(ROOT/'.cyinstaller/cyinstaller.json'),
                        '--payload',str(installed_payload),'--version',version,
                        '--out',str(release/f'CyGPUInspector-{version}-win-x64-setup.exe')],cwd=ROOT,check=True)
        subprocess.run([str(engine),'--json','release-manifest','--manifest',str(ROOT/'.cyinstaller/cyinstaller.json'),
                        '--changelog',str(ROOT/'CHANGELOG.md'),'--version',version,'--assets',str(release)],cwd=ROOT,check=True)
        sums=''.join(hashlib.sha256(file.read_bytes()).hexdigest()+'  '+file.name+'\n' for file in sorted(release.iterdir()) if file.is_file() and file.name!='SHA256SUMS.txt')
        (release/'SHA256SUMS.txt').write_text(sums,encoding='ascii')
    for required in [f'CyGPUInspector-{version}-win-x64-setup.exe',f'CyGPUInspector-{version}-win-x64-portable.zip',
                     f'CyGPUInspector-{version}-win-x64-portable-payload.zip','cyinstall-win-x64.zip','cyinstaller.json','update.json','SHA256SUMS.txt']:
        if not (output/'release'/required).is_file():raise RuntimeError('Missing release asset: '+required)
    if (output/'release/update.json.sig').exists():raise RuntimeError('GitHub mode must not claim a cryptographic signature')
    print('Complete GitHub-mode release:',output/'release')

if __name__ == '__main__':
    main()
