"""Check real engine offline errors/cache and saved editor work, including paths with spaces."""
import argparse,json,os,pathlib,shutil,subprocess,time
ROOT=pathlib.Path(__file__).resolve().parents[1]

def run(args):
    work=args.runtime.resolve();work.mkdir(parents=True,exist_ok=False)
    release=args.release.resolve();releases=work/'release source';offline=work/'offline source'
    shutil.copytree(release,releases/'MrMybal/CyGPUInspector/v0.5.3')
    env=dict(os.environ,CYI_SANDBOX=str(work/'sandbox'),CYI_RELEASES_DIR=str(releases),CYI_TEST_NO_ELEVATION='1')
    installation=work/'managed installation';app=None;checks=[]
    def check(value,label):
        if not value:raise AssertionError(label)
        checks.append(label);print('PASS:',label,flush=True)
    def engine(executable,*arguments,expected=0):
        proc=subprocess.run([str(executable),*map(str,arguments)],env=env,capture_output=True,timeout=180)
        result={}
        for line in proc.stdout.decode('utf-8',errors='replace').splitlines():
            try:
                event=json.loads(line)
                if event.get('type')=='result':result=event
            except ValueError:pass
        if proc.returncode!=expected:raise AssertionError((arguments,proc.returncode,result,proc.stderr))
        return result
    def move_source(from_path,to_path):
        if from_path.resolve().parent!=work or to_path.resolve().parent!=work:raise ValueError('Source move escaped test workspace')
        from_path.rename(to_path)
    def call(name,arguments=None,ready=False):
        proc=subprocess.run([str(installation/'App/CyGPUInspectorMCP.exe'),'invoke',name,json.dumps(arguments or {})],env=env,capture_output=True,timeout=8)
        if ready and proc.returncode:return None
        if proc.returncode:raise AssertionError((name,proc.returncode,proc.stdout,proc.stderr))
        return json.loads(proc.stdout)['result']
    def wait(predicate,label):
        deadline=time.monotonic()+90
        while time.monotonic()<deadline:
            value=predicate()
            if value:return value
            time.sleep(.05)
        raise AssertionError('Timeout: '+label)
    try:
        engine(args.engine,'--json','install','--manifest',ROOT/'.cyinstaller/cyinstaller.json',
            '--payload',release/'CyGPUInspector-0.5.3-win-x64.zip','--version','0.5.3','--dir',installation)
        installed=installation/'_cyinstall/cyinstall.exe'
        record=json.loads((installation/'_cyinstall/app-install.json').read_text(encoding='utf-8'))
        config=pathlib.Path(record['paths']['config']);data=pathlib.Path(record['paths']['data'])
        config.mkdir(parents=True,exist_ok=True)
        (config/'CyGPUInspectorApp.settings.json').write_text(json.dumps({'mcp':{'enabled':False,'access_profile':'free','port':41879}}),encoding='utf-8')
        move_source(releases,offline)
        result=engine(installed,'--json','check',expected=5)
        check(result.get('status')=='error','uncached offline check returns an error, not up to date')
        app=subprocess.Popen([str(installation/'App/CyGPUInspectorApp.exe'),'--check-updates'],env=env,cwd=work)
        wait(lambda:call('get_application_state',ready=True),'application started from a path with spaces')
        def error_state():
            state=call('get_application_state')
            return state if 'CyInstaller error (5)' in state['updates']['status'] and not state['updates']['busy'] else None
        state=wait(error_state,'engine failure reported by the real adapter')
        check(state['updates']['managed'],'adapter preserves offline errors and handles nested installation paths with spaces')
        before=call('get_editor_state');text='float4 main() : SV_Target { return float4(0,1,0,1); }'
        call('set_editor_text',{'hlsl':text,'profile':'ps_5_0','expected_sha256':before['sha256']})
        call('request_exit');app.wait(timeout=30)
        check(app.returncode==0 and any(text in path.read_text(encoding='utf-8',errors='replace') for path in (data/'Automation').glob('*.hlsl')),
              'graceful application exit preserves the real edited HLSL in a recoverable backup')
        move_source(offline,releases)
        engine(installed,'--json','check')
        move_source(releases,offline)
        result=engine(installed,'--json','check')
        check(result.get('offline') is True and result.get('cached') is True,'verified cached metadata remains explicitly marked offline')
        move_source(offline,releases)
        engine(installed,'--json','uninstall','--clean','--keep','config,data','--yes')
        check((config/'CyGPUInspectorApp.settings.json').exists(),'offline validation cleanup retains user configuration')
        (work/'results.json').write_text(json.dumps({'passed':True,'checks':checks},indent=2)+'\n',encoding='utf-8')
    finally:
        if app and app.poll() is None:
            try:call('request_exit');app.wait(timeout=10)
            except Exception:app.terminate();app.wait(timeout=8)
        if offline.exists() and not releases.exists():move_source(offline,releases)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime',type=pathlib.Path,required=True)
    parser.add_argument('--release',type=pathlib.Path,required=True)
    parser.add_argument('--engine',type=pathlib.Path,default=ROOT.parent/'CyInstaller/build/bin/Release/cyinstall.exe')
    run(parser.parse_args())
