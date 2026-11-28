"""Exercise the real application's autonomous portable updates and per-copy storage."""
import argparse,json,os,pathlib,shutil,subprocess,time,zipfile
ROOT=pathlib.Path(__file__).resolve().parents[1]

def run(args):
    work=args.runtime.resolve();work.mkdir(parents=True,exist_ok=False)
    env=dict(os.environ,CYI_SANDBOX=str(work/'sandbox'),CYI_RELEASES_DIR=str(work/'releases'),CYI_TEST_NO_ELEVATION='1')
    checks=[];app=None
    def check(ok,label):
        if not ok:raise AssertionError(label)
        checks.append(label);print('PASS:',label,flush=True)
    def engine(executable,*parts,expected=(0,)):
        proc=subprocess.run([str(executable),*map(str,parts)],env=env,capture_output=True,timeout=900)
        result={}
        for line in proc.stdout.decode('utf-8',errors='replace').splitlines():
            try:
                value=json.loads(line)
                if value.get('type')=='result':result=value
            except ValueError:pass
        if expected is not None and proc.returncode not in expected:raise AssertionError((parts,proc.returncode,result,proc.stderr))
        return proc.returncode,result
    def extract(file,directory):
        with zipfile.ZipFile(file) as archive:
            for name in archive.namelist():assert (directory/name).resolve().is_relative_to(directory.resolve())
            archive.extractall(directory)
    def settings(directory,label):
        appdir=directory/'App';(appdir/'Captures').mkdir(exist_ok=True)
        (appdir/'Captures/user-frame.txt').write_text(label,encoding='utf-8')
        (appdir/'CyGPUInspectorApp.settings.json').write_text(json.dumps({'language':'fr','unrelated':label,'mcp':{'enabled':False,'access_profile':'free','profile_explicit':True,'port':41879}}),encoding='utf-8')
    def invoke(directory,name,arguments=None,ready=False):
        proc=subprocess.run([str(directory/'App/CyGPUInspectorMCP.exe'),'invoke',name,json.dumps(arguments or {})],env=env,capture_output=True,timeout=8)
        if ready and proc.returncode:return None
        if proc.returncode:raise AssertionError((name,proc.returncode,proc.stdout,proc.stderr))
        return json.loads(proc.stdout)['result']
    def wait(predicate,label):
        deadline=time.monotonic()+180
        while time.monotonic()<deadline:
            value=predicate()
            if value:return value
            time.sleep(.1)
        raise AssertionError('Timeout: '+label)
    def receipt(directory):return json.loads((directory/'_cyinstall/app-install.json').read_text(encoding='utf-8'))
    def verify_data(directory,label):
        return (directory/'App/Captures/user-frame.txt').read_text() == label and json.loads((directory/'App/CyGPUInspectorApp.settings.json').read_text())['unrelated']==label
    try:
        for version,source in [('0.5.2',args.baseline),('0.5.3',args.release)]:
            shutil.copytree(source,work/f'releases/MrMybal/CyGPUInspector/v{version}')
        first=work/'portable A épreuve';second=work/'portable B';installed=work/'managed installation'
        extract(args.baseline/'CyGPUInspector-0.5.2-win-x64-portable.zip',first)
        extract(args.baseline/'CyGPUInspector-0.5.2-win-x64-portable.zip',second)
        settings(first,'first');settings(second,'second')
        engine(args.baseline/'CyGPUInspector-0.5.2-win-x64-setup.exe','--silent','--dir',installed)
        installed_before=(installed/'_cyinstall/app-install.json').read_bytes()
        moved=work/'moved portable A';first.rename(moved);first=moved
        local=first/'_cyinstall/cyinstall.exe'
        engine(local,'--json','verify')
        check(receipt(first)['portable'] and receipt(first)['install_dir']=='.','moved portable retains engine-generated relative state')
        app=subprocess.Popen([str(first/'App/CyGPUInspectorApp.exe'),'--check-updates'],env=env,cwd=work)
        state=wait(lambda:invoke(first,'get_application_state',ready=True),'portable application started')
        check(state['version']=='0.5.2' and state['updates']['managed'],'real portable application enables its own CyInstaller adapter')
        def checked_by_application():
            status=invoke(first,'get_application_state')['updates']
            return status if not status['busy'] and status['status']!='CyInstaller is ready.' and 'error' not in status['status'].lower() else None
        wait(checked_by_application,'application manual check uses the local engine')
        # Graceful closure uses the same host operation as the assistant/CLI, saving its work.
        editor=invoke(first,'get_editor_state')
        text='float4 main() : SV_Target { return float4(0,1,0,1); }'
        invoke(first,'set_editor_text',{'hlsl':text,'profile':'ps_5_0','expected_sha256':editor['sha256']})
        invoke(first,'request_exit');app.wait(timeout=120);app=None
        check(any(text in p.read_text(encoding='utf-8',errors='replace') for p in (first/'App/Automation').glob('*.hlsl')),'portable graceful close backs up the actual edited HLSL inside this copy')
        # A damaged portable payload must not modify either copy.
        payload=work/'releases/MrMybal/CyGPUInspector/v0.5.3/CyGPUInspector-0.5.3-win-x64-portable-payload.zip'
        length=payload.stat().st_size
        with payload.open('ab') as changed:changed.write(b'altered')
        try:
            code,_=engine(local,'--json','update','--download-only',expected=None)
            check(code==4 and receipt(first)['version']=='0.5.2','portable updater rejects a modified payload before applying anything')
        finally:
            with payload.open('r+b') as original:original.truncate(length)
        engine(local,'--json','update','--download-only',expected=(102,))
        engine(local,'--json','update','--apply','--relaunch')
        updated=wait(lambda:invoke(first,'get_application_state',ready=True),'updated portable application relaunched')
        check(updated['version']=='0.5.3' and updated['updated_from']=='0.5.2','portable update starts the newly compiled application with updated-from')
        wait(lambda:not list((first/'_cyinstall/state').rglob('startup.json')),'portable startup confirmation')
        check(verify_data(first,'first') and verify_data(second,'second') and receipt(second)['version']=='0.5.2' and (installed/'_cyinstall/app-install.json').read_bytes()==installed_before,'portable update preserves data and leaves another portable and managed install unchanged')
        invoke(first,'request_exit');wait(lambda:not invoke(first,'get_application_state',ready=True),'updated portable closed')
        moved=work/'moved again'
        # The MCP pipe closes before renderer/SDK teardown releases the process's working directory.
        def move_after_exit():
            try:first.rename(moved);return True
            except PermissionError as error:
                if error.winerror!=32:raise
                return False
        wait(move_after_exit,'updated portable process releases its folder')
        first=moved;local=first/'_cyinstall/cyinstall.exe'
        engine(local,'--json','rollback')
        check(receipt(first)['version']=='0.5.2' and verify_data(first,'first'),'rollback works after a second move and preserves this copy’s data')
        app=subprocess.Popen([str(first/'App/CyGPUInspectorApp.exe')],env=env,cwd=work)
        state=wait(lambda:invoke(first,'get_application_state',ready=True),'rolled-back application')
        check(state['version']=='0.5.2' and state['language']=='fr','rolled-back real application opens its retained configuration')
        invoke(first,'request_exit');app.wait(timeout=120);app=None
        engine(installed/'_cyinstall/cyinstall.exe','--json','uninstall','--clean','--keep','config,data','--yes')
        (work/'results.json').write_text(json.dumps({'passed':True,'checks':checks},indent=2),encoding='utf-8')
    finally:
        if app and app.poll() is None:
            try:invoke(first,'request_exit');app.wait(timeout=10)
            except Exception:app.terminate();app.wait(timeout=10)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ['runtime','baseline','release']:parser.add_argument('--'+name,type=pathlib.Path,required=True)
    run(parser.parse_args())
