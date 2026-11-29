"""Verify same-version packaging fixes using real setups and isolated application data."""
import argparse,json,os,pathlib,shutil,subprocess,time,zipfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
APP_ID='mrmybal.cygpuinspector'
KEY=r'Software\CyInstaller-Sandbox\HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall'+chr(92)+APP_ID

def run(args):
    work=args.runtime.resolve();work.mkdir(parents=True,exist_ok=False)
    release=args.release.resolve();baseline=args.baseline.resolve()
    shutil.copytree(release,work/'releases/MrMybal/CyGPUInspector/v0.5.3')
    checks=[]
    def check(ok,label):
        if not ok:raise AssertionError(label)
        checks.append(label);print('PASS:',label,flush=True)
    def environment(label):
        return dict(os.environ,CYI_SANDBOX=str(work/label),CYI_RELEASES_DIR=str(work/'releases'),CYI_TEST_NO_ELEVATION='1')
    def engine(executable,env,*arguments,expected=(0,)):
        process=subprocess.run([str(executable),*map(str,arguments)],env=env,capture_output=True,timeout=900)
        result={}
        for line in process.stdout.decode('utf-8',errors='replace').splitlines():
            try:
                event=json.loads(line)
                if event.get('type')=='result':result=event
            except ValueError:pass
        if process.returncode not in expected:raise AssertionError((arguments,process.returncode,result,process.stderr))
        return process.returncode,result
    def receipt(folder):return json.loads((folder/'_cyinstall/app-install.json').read_text(encoding='utf-8'))
    def locations(folder):
        item=receipt(folder);return pathlib.Path(item['paths']['config']),pathlib.Path(item['paths']['data'])
    def preferences(config,label):
        config.mkdir(parents=True,exist_ok=True)
        (config/'CyGPUInspectorApp.settings.json').write_text(json.dumps({'language':'fr','repack_marker':label,'assistant':{'remember_history':False},'mcp':{'enabled':False,'access_profile':'free','profile_explicit':True,'port':41879}}),encoding='utf-8')
    def launch(folder,env,label):
        cli=folder/'App/CyGPUInspectorMCP.exe'
        def call(name,ready=False):
            p=subprocess.run([str(cli),'invoke',name,'{}'],env=env,capture_output=True,timeout=15)
            if p.returncode and ready:return None
            if p.returncode:raise AssertionError((name,p.returncode,p.stderr))
            return json.loads(p.stdout)['result']
        app=subprocess.Popen([str(folder/'App/CyGPUInspectorApp.exe'),'--check-updates'],env=env,cwd=work)
        try:
            deadline=time.monotonic()+180;state=None
            while time.monotonic()<deadline:
                state=call('get_application_state',True)
                if state:break
                time.sleep(.1)
            check(state and state['version']=='0.5.3' and state['language']=='fr' and state['updates']['managed'],label+' starts the actual unchanged application and reads its settings')
            call('request_exit');app.wait(timeout=120)
            check(app.returncode==0,label+' closes normally')
        finally:
            if app.poll() is None:
                try:call('request_exit');app.wait(timeout=120)
                except Exception:app.terminate();app.wait(timeout=20)
    def integrations(folder,env,label):
        import winreg
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER,KEY,0,winreg.KEY_READ|winreg.KEY_WOW64_64KEY) as key:
            name=winreg.QueryValueEx(key,'DisplayName')[0];path=winreg.QueryValueEx(key,'InstallLocation')[0]
        links=list((pathlib.Path(env['CYI_SANDBOX'])/'StartMenu').rglob('*.lnk'))
        check(name=='CyGPUInspector' and pathlib.Path(path).resolve()==folder.resolve() and len(links)==1 and links[0].stem=='CyGPUInspector',label+' uses the real product name in uninstall and Start menu entries')
        linkenv=dict(env,CYGI_TEST_SHORTCUT=str(links[0]))
        command='[Console]::OutputEncoding=New-Object System.Text.UTF8Encoding($false); $shell=New-Object -ComObject WScript.Shell; $shell.CreateShortcut($env:CYGI_TEST_SHORTCUT).TargetPath'
        p=subprocess.run(['powershell.exe','-NoProfile','-Command',command],env=linkenv,capture_output=True,text=True,encoding='utf-8',timeout=60)
        check(p.returncode==0 and pathlib.Path(p.stdout.strip()).resolve()==(folder/'App/CyGPUInspectorApp.exe').resolve(),label+' shortcut targets the selected installation')
    def uninstall(folder,env,config,data,label):
        engine(folder/'_cyinstall/cyinstall.exe',env,'--json','uninstall','--clean','--keep','config,data','--yes')
        check((config/'CyGPUInspectorApp.settings.json').exists() and (data/'Captures/repack-user.txt').read_text()==label,label+' uninstall preserves configuration and captures')
    def seed(folder,label):
        config,data=locations(folder);preferences(config,label)
        (data/'Captures').mkdir(parents=True,exist_ok=True);(data/'Captures/repack-user.txt').write_text(label)
        return config,data

    setup=release/'CyGPUInspector-0.5.3-win-x64-setup.exe'
    # Normal destination: no --dir is passed, so this exercises the proposed default.
    env=environment('default sandbox');folder=pathlib.Path(env['CYI_SANDBOX'])/'LocalAppData/Programs/CyGPUInspector'
    engine(setup,env,'--silent')
    check(pathlib.Path(receipt(folder)['install_dir']).resolve()==folder.resolve() and not (folder.parent/'CyGPUInspector-Managed').exists(),'fresh default is the existing personal Programs parent plus CyGPUInspector')
    config,data=seed(folder,'default');integrations(folder,env,'default');launch(folder,env,'default');uninstall(folder,env,config,data,'default')

    env=environment('custom sandbox');folder=work/'chosen location é # space/CyGPUInspector'
    engine(setup,env,'--silent','--dir',folder)
    config,data=seed(folder,'custom');integrations(folder,env,'custom');launch(folder,env,'custom')
    _,result=engine(folder/'_cyinstall/cyinstall.exe',env,'--json','update','--apply')
    check(result.get('status')=='up_to_date' and pathlib.Path(receipt(folder)['install_dir']).resolve()==folder.resolve(),'same-version update respects the custom location')
    uninstall(folder,env,config,data,'custom')

    # The old release must remain repairable from the corrected release assets.
    env=environment('existing sandbox');programs=pathlib.Path(env['CYI_SANDBOX'])/'LocalAppData/Programs'
    old=programs/'CyGPUInspector-Managed';canonical=programs/'CyGPUInspector'
    engine(baseline/'CyGPUInspector-0.5.3-win-x64-setup.exe',env,'--silent')
    config,data=seed(old,'existing');backup=work/'independent data backup'
    shutil.copytree(config,backup/'config');shutil.copytree(data,backup/'data')
    engine(setup,env,'--silent',expected=(18,))
    check(pathlib.Path(receipt(old)['install_dir']).resolve()==old.resolve() and not canonical.exists(),'corrected same-version setup leaves an existing suffixed installation in place')
    (old/'README.md').write_text('damaged fixture')
    engine(old/'_cyinstall/cyinstall.exe',env,'--json','repair','--full')
    check((old/'README.md').read_bytes()!=(b'damaged fixture') and pathlib.Path(receipt(old)['install_dir']).resolve()==old.resolve(),'original 0.5.3 receipt repairs against the preserved payload without relocation')
    _,result=engine(old/'_cyinstall/cyinstall.exe',env,'--json','update','--apply')
    check(result.get('status')=='up_to_date' and not canonical.exists(),'normal update does not fabricate a relocation or a new application version')
    uninstall(old,env,config,data,'existing')
    engine(setup,env,'--silent')
    check(pathlib.Path(receipt(canonical)['install_dir']).resolve()==canonical.resolve() and locations(canonical)==(config,data),'supported uninstall/reinstall uses the canonical folder and existing data paths')
    launch(canonical,env,'relocated');uninstall(canonical,env,config,data,'existing')
    check((backup/'data/Captures/repack-user.txt').read_text()=='existing','independent migration backup remains intact')

    env=environment('occupied sandbox');canonical=pathlib.Path(env['CYI_SANDBOX'])/'LocalAppData/Programs/CyGPUInspector'
    canonical.mkdir(parents=True);(canonical/'keep.txt').write_text('untouched')
    engine(setup,env,'--silent',expected=(2,))
    check((canonical/'keep.txt').read_text()=='untouched' and not (canonical.parent/'CyGPUInspector-Managed').exists() and not (canonical.parent/'CyGPUInspector-CyInstaller').exists(),'occupied default is refused without overwriting data or inventing a suffix')

    first=work/'portable A';second=work/'portable B'
    for destination in [first,second]:
        with zipfile.ZipFile(release/'CyGPUInspector-0.5.3-win-x64-portable.zip') as z:
            for name in z.namelist():assert (destination/name).resolve().is_relative_to(destination.resolve())
            z.extractall(destination)
    second_before=(second/'_cyinstall/app-install.json').read_bytes();moved=work/'portable moved';first.rename(moved);first=moved
    item=receipt(first);manifest=json.loads((first/'_cyinstall/cyinstaller.json').read_text())
    check(item['portable'] and item['install_dir']=='.' and manifest['install']['default_dir']['user']=='{programs}/{app.name}' and manifest['install']['allow_custom_dir'],'portable uses corrected metadata and retains its engine-generated movable state')
    env=environment('portable sandbox');preferences(first/'App','portable')
    launch(first,env,'portable')
    check((second/'_cyinstall/app-install.json').read_bytes()==second_before,'second portable copy remains unchanged')
    (work/'results.json').write_text(json.dumps({'passed':True,'application_version':'0.5.3','checks':checks},indent=2),encoding='utf-8')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ['runtime','release','baseline']:parser.add_argument('--'+name,type=pathlib.Path,required=True)
    run(parser.parse_args())
