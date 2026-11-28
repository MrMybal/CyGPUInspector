"""Copy portable application data to a managed install, with an independent backup.
Existing destination files win; the portable source is never deleted or modified.
"""
import argparse
import json
import pathlib
import shutil

CONFIG = ['CyGPUInspectorApp.settings.json', 'CyGPUInspectorApp.ini']
DATA = ['Database', 'Games', 'Captures', 'Images', 'Mods', 'Automation', 'AssistantHistory']

def migrate(source, installation, backup):
    source, installation, backup = (pathlib.Path(p).resolve() for p in (source,installation,backup))
    if (source/'App').is_dir(): source /= 'App'
    record = json.loads((installation/'_cyinstall/app-install.json').read_text(encoding='utf-8'))
    if record.get('app_id') != 'mrmybal.cygpuinspector': raise ValueError('Not a CyGPUInspector managed installation')
    config, data = (pathlib.Path(record['paths'][key]).resolve() for key in ('config','data'))
    if backup.exists(): raise ValueError('Choose a new independent backup directory')
    for left,right in [(backup,source),(backup,installation),(backup,config),(backup,data),(source,config),(source,data)]:
        if left.is_relative_to(right) or right.is_relative_to(left):
            raise ValueError('Source, backup and managed data paths must be separate and not nested')
    backup.mkdir(parents=True)
    copied, kept = [], []
    for names,target in [(CONFIG,config),(DATA,data)]:
        for name in names:
            original = source/name
            if not original.exists(): continue
            paths = [original] if original.is_file() else (p for p in original.rglob('*') if p.is_file())
            for item in paths:
                if item.is_symlink() or not item.resolve().is_relative_to(source):
                    raise ValueError('Linked source data requires manual review')
                relative = item.relative_to(source)
                saved = backup/relative; saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(item,saved)
                destination = target/relative
                if destination.exists(): kept.append(str(relative));continue
                destination.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(saved,destination);copied.append(str(relative))
    report = {'copied':copied,'kept_existing':kept,'source_unchanged':str(source),'config':str(config),'data':str(data)}
    (backup/'migration.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    return report

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=pathlib.Path,required=True)
    parser.add_argument('--installation',type=pathlib.Path,required=True)
    parser.add_argument('--backup',type=pathlib.Path,required=True)
    args=parser.parse_args();print(json.dumps(migrate(args.source,args.installation,args.backup),indent=2))
