"""Exercise the real CyInstaller engine and application in an isolated local sandbox."""
import argparse,ctypes,hashlib,importlib.util,json,os,pathlib,re,shutil,subprocess,time
from ctypes import wintypes
ROOT=pathlib.Path(__file__).resolve().parents[1]
APP_ID='mrmybal.cygpuinspector'

def run(args):
    work=args.runtime.resolve();work.mkdir(parents=True,exist_ok=False)
    sandbox=work/'sandbox';releases=work/'releases';installation=work/'installation'
    env=dict(os.environ,CYI_SANDBOX=str(sandbox),CYI_RELEASES_DIR=str(releases),CYI_TEST_NO_ELEVATION='1')
    checks=[];apps=[]
    def check(ok,label):
        if not ok:raise AssertionError(label)
        checks.append(label);print('PASS:',label,flush=True)
    def invoke(executable,*arguments,expected=(0,)):
        proc=subprocess.run([str(executable),*map(str,arguments)],env=env,capture_output=True,timeout=240)
        output=proc.stdout.decode('utf-8',errors='replace');events=[]
        for line in output.splitlines():
            try:events.append(json.loads(line))
            except ValueError:pass
        result=next((e for e in reversed(events) if e.get('type')=='result'),{})
        with (work/'engine-events.jsonl').open('a',encoding='utf-8') as log:
            log.write(json.dumps({'command':list(map(str,arguments)),'code':proc.returncode,'events':events})+'\n')
        if expected is not None and proc.returncode not in expected:
            raise AssertionError((arguments,proc.returncode,output,proc.stderr.decode(errors='replace')))
        return proc.returncode,result
    def wait(predicate,label,timeout=90):
        end=time.monotonic()+timeout
        while time.monotonic()<end:
            value=predicate()
            if value:return value
            time.sleep(.05)
        raise AssertionError('Timeout: '+label)
    user32=ctypes.WinDLL('user32',use_last_error=True);kernel32=ctypes.WinDLL('kernel32',use_last_error=True)
    kernel32.OpenProcess.argtypes=[wintypes.DWORD,wintypes.BOOL,wintypes.DWORD];kernel32.OpenProcess.restype=wintypes.HANDLE
    kernel32.QueryFullProcessImageNameW.argtypes=[wintypes.HANDLE,wintypes.DWORD,wintypes.LPWSTR,ctypes.POINTER(wintypes.DWORD)]
    kernel32.CloseHandle.argtypes=[wintypes.HANDLE]
    nt=ctypes.WinDLL('ntdll')
    nt.NtQueryInformationProcess.argtypes=[wintypes.HANDLE,ctypes.c_uint,ctypes.c_void_p,wintypes.ULONG,ctypes.POINTER(wintypes.ULONG)]
    class UnicodeString(ctypes.Structure):
        _fields_=[('length',wintypes.USHORT),('maximum',wintypes.USHORT),('buffer',ctypes.c_void_p)]
    def command_line(process):
        needed=wintypes.ULONG()
        nt.NtQueryInformationProcess(process,60,None,0,ctypes.byref(needed))
        if not needed.value or needed.value>1024*1024:return ''
        buffer=ctypes.create_string_buffer(needed.value)
        if nt.NtQueryInformationProcess(process,60,buffer,len(buffer),ctypes.byref(needed))!=0:return ''
        value=UnicodeString.from_buffer(buffer)
        return ctypes.wstring_at(value.buffer,value.length//2) if value.buffer else ''
    user32.GetWindowThreadProcessId.argtypes=[wintypes.HWND,ctypes.POINTER(wintypes.DWORD)]
    user32.PostMessageW.argtypes=[wintypes.HWND,wintypes.UINT,wintypes.WPARAM,wintypes.LPARAM]
    callback_type=ctypes.WINFUNCTYPE(wintypes.BOOL,wintypes.HWND,wintypes.LPARAM)
    def windows(executable):
        result=[];wanted=str(pathlib.Path(executable).resolve()).casefold()
        @callback_type
        def visit(hwnd,_):
            pid=wintypes.DWORD();user32.GetWindowThreadProcessId(hwnd,ctypes.byref(pid))
            process=kernel32.OpenProcess(0x1000,False,pid.value)
            if process:
                buffer=ctypes.create_unicode_buffer(32768);size=wintypes.DWORD(len(buffer))
                if kernel32.QueryFullProcessImageNameW(process,0,buffer,ctypes.byref(size)):
                    image=pathlib.Path(buffer.value).resolve()
                    matches=str(image).casefold()==wanted
                    if image.name.casefold()=='cyinstall-ui.exe' and pathlib.Path(executable).name=='cyinstall-ui.exe':
                        arguments=command_line(process)
                        matches=matches or ('--app '+APP_ID in arguments and any(
                            re.search(r'--wait-pid\s+'+str(app.pid)+r'(\s|$)',arguments) for app in apps))
                    if matches:result.append((hwnd,pid.value))
                kernel32.CloseHandle(process)
            return True
        user32.EnumWindows(visit,0);return result
    executable=installation/'App/CyGPUInspectorApp.exe';cli=installation/'App/CyGPUInspectorMCP.exe'
    engine=installation/'_cyinstall/cyinstall.exe';ui=installation/'_cyinstall/cyinstall-ui.exe'
    def dismiss_ui():
        # CyInstaller defers title-bar close while its initial check is running.
        # Retry the normal close request once that work finishes; never kill the UI.
        def dismissed():
            found=windows(ui)
            for hwnd,_ in found:user32.PostMessageW(hwnd,0x10,0,0)
            return not found
        wait(dismissed,'update/rollback window dismissed',timeout=45)
    def state():
        proc=subprocess.run([str(cli),'invoke','get_application_state','{}'],env=env,capture_output=True,timeout=8)
        return json.loads(proc.stdout).get('result') if proc.returncode==0 else None
    def launch(*extra):
        app=subprocess.Popen([str(executable),*extra],env=env,cwd=installation);apps.append(app)
        return app,wait(state,'application control pipe after renderer initialization')
    def close(app):
        for hwnd,_ in windows(executable):user32.PostMessageW(hwnd,0x10,0,0)
        app.wait(timeout=30)
        check(app.returncode==0,'WM_CLOSE saves work and exits normally')
    def receipt():return json.loads((installation/'_cyinstall/app-install.json').read_text(encoding='utf-8'))
    def pending():return list(sandbox.rglob('startup.json'))
    try:
        for version,source in [('0.5.2',args.baseline),('0.5.3',args.release)]:
            shutil.copytree(source,releases/f'MrMybal/CyGPUInspector/v{version}')
        setup1=releases/'MrMybal/CyGPUInspector/v0.5.2/CyGPUInspector-0.5.2-win-x64-setup.exe'
        occupied=work/'occupied';occupied.mkdir();(occupied/'keep.txt').write_text('keep',encoding='utf-8')
        code,_=invoke(setup1,'--silent','--dir',occupied,expected=None)
        check(code!=0 and (occupied/'keep.txt').read_text()=='keep','occupied destination refused before existing data is touched')
        invoke(setup1,'--silent','--dir',installation)
        check(engine.is_file() and ui.is_file() and receipt()['version']=='0.5.2','offline setup creates a real installation, engine and receipt')
        config=pathlib.Path(receipt()['paths']['config']);data=pathlib.Path(receipt()['paths']['data'])
        check(not config.is_relative_to(installation) and not data.is_relative_to(installation),'managed configuration and data live outside replaced program files')
        portable=work/'portable/App';portable.mkdir(parents=True)
        preferences={'language':'fr','unrelated':{'preserve':True},'mcp':{'access_profile':'free','profile_explicit':True,'enabled':False,'port':41879}}
        (portable/'CyGPUInspectorApp.settings.json').write_text(json.dumps(preferences),encoding='utf-8')
        (portable/'Captures').mkdir();(portable/'Captures/user-frame.txt').write_text('user capture',encoding='utf-8')
        (portable/'Captures/conflict.txt').write_text('portable version',encoding='utf-8')
        (data/'Captures').mkdir(parents=True);(data/'Captures/conflict.txt').write_text('existing managed version',encoding='utf-8')
        spec=importlib.util.spec_from_file_location('migration',ROOT/'Tools/migrate_portable_data.py')
        migration=importlib.util.module_from_spec(spec);spec.loader.exec_module(migration)
        migration.migrate(portable,installation,work/'independent-backup')
        check(json.loads((config/'CyGPUInspectorApp.settings.json').read_text())==preferences and
              (work/'independent-backup/CyGPUInspectorApp.settings.json').read_bytes()==(portable/'CyGPUInspectorApp.settings.json').read_bytes(),
              'portable preferences copied with an independent restorable backup and unchanged source')
        check((data/'Captures/conflict.txt').read_text()=='existing managed version','migration keeps pre-existing destination data on conflict')
        invoke(engine,'--json','verify')
        _,result=invoke(engine,'--json','check',expected=(100,))
        check(result.get('latest_version')=='0.5.3','engine chooses the newer GitHub-verified release')
        payload=releases/'MrMybal/CyGPUInspector/v0.5.3/CyGPUInspector-0.5.3-win-x64.zip'
        original_size=payload.stat().st_size
        with payload.open('ab') as changed:changed.write(b'altered')
        try:
            code,_=invoke(engine,'--json','update','--download-only',expected=None)
            check(code==4 and receipt()['version']=='0.5.2','invalid GitHub payload is refused without changing the installation')
        finally:
            with payload.open('r+b') as restored:restored.truncate(original_size)
        invoke(engine,'--json','update','--download-only',expected=(102,))
        check(receipt()['version']=='0.5.2','download-only leaves the installed version intact')
        invoke(engine,'--json','update','--apply','--relaunch')
        updated=wait(state,'application relaunched by CyInstaller')
        check(updated['version']=='0.5.3' and updated['updated_from']=='0.5.2' and updated['updates']['managed'],
              'engine applies and relaunches the real application with --cy-updated-from')
        wait(lambda:not pending(),'healthy application confirms startup')
        check(receipt()['version']=='0.5.3' and not pending(),'application confirms only after successful initialization/rendering')
        check(updated['language']=='fr' and (data/'Captures/user-frame.txt').read_text()=='user capture' and
              json.loads((config/'CyGPUInspectorApp.settings.json').read_text())['unrelated']==preferences['unrelated'],
              'real preferences, explicit MCP profile and user data survive the update')
        # This process was launched by the engine. Close it by normal window messages only.
        updated_processes=[]
        for hwnd,pid in windows(executable):
            handle=kernel32.OpenProcess(0x100000,False,pid)
            if handle:updated_processes.append(handle)
            user32.PostMessageW(hwnd,0x10,0,0)
        wait(lambda:not windows(executable),'updated application exits normally')
        kernel32.WaitForSingleObject.argtypes=[wintypes.HANDLE,wintypes.DWORD]
        for handle in updated_processes:
            try:check(kernel32.WaitForSingleObject(handle,35000)==0,'updated application process finishes before another launch')
            finally:kernel32.CloseHandle(handle)
        check(any((data/'Automation').glob('*conversation-before-exit*')),'update close path backs up the real conversation')
        app,_=launch('--updates')
        wait(lambda:windows(ui),'installed update window')
        time.sleep(.5)
        check(state()['updates']['busy'],'adapter tracks the relocated update window and prevents concurrent updates')
        dismiss_ui()
        check(app.poll() is None and receipt()['version']=='0.5.3','dismissing the update window keeps the application usable')
        close(app)
        invoke(engine,'--json','rollback')
        check(receipt()['version']=='0.5.2' and (data/'Captures/user-frame.txt').exists(),'real engine rollback restores the preceding version and retains user data')
        app,restored=launch()
        check(restored['version']=='0.5.2' and restored['language']=='fr','rolled-back application opens its preserved configuration')
        close(app)
        invoke(engine,'--json','update','--apply')
        for _ in range(3):invoke(engine,'--json','startup')
        invoke(engine,'--json','startup',expected=(103,))
        app=subprocess.Popen([str(executable)],env=env,cwd=installation);apps.append(app)
        wait(lambda:windows(ui),'startup rollback relay')
        app.wait(timeout=35)
        check(app.returncode==0,'startup code 103 opens the installed rollback UI and closes the application cleanly')
        dismiss_ui()
        invoke(engine,'--json','confirm')
        project=work/'user-project.hlsl';project.write_text('// user project',encoding='utf-8')
        invoke(engine,'--json','uninstall','--clean','--keep','config,data','--yes')
        check((config/'CyGPUInspectorApp.settings.json').exists() and (data/'Captures/user-frame.txt').exists() and project.exists(),
              'uninstall retains configuration, captures, independent backup and external projects')
        (work/'results.json').write_text(json.dumps({'passed':True,'checks':checks},indent=2)+'\n',encoding='utf-8')
    finally:
        for binary in [ui,executable]:
            for hwnd,_ in windows(binary):user32.PostMessageW(hwnd,0x10,0,0)
        for app in apps:
            if app.poll() is None:
                try:app.wait(timeout=8)
                except subprocess.TimeoutExpired:app.terminate();app.wait(timeout=8)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime',type=pathlib.Path,required=True)
    parser.add_argument('--baseline',type=pathlib.Path,required=True)
    parser.add_argument('--release',type=pathlib.Path,required=True)
    run(parser.parse_args())
