"""Local setup/update/portable acceptance for the release under test."""
import argparse,hashlib,json,os,pathlib,subprocess,time,zipfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
def run(args):
 work=args.runtime.resolve();work.mkdir(parents=True,exist_ok=False)
 release=args.release.resolve();source=work/'releases'/ 'MrMybal'/'CyGPUInspector'/('v'+args.version)
 source.mkdir(parents=True)
 for file in release.iterdir():
  if file.is_file():__import__('shutil').copy2(file,source/file.name)
 checks=[]
 def check(value,label):
  if not value:raise AssertionError(label)
  checks.append(label);print('PASS:',label,flush=True)
 def environment(label):return dict(os.environ,CYI_SANDBOX=str(work/('sandbox-'+label)),CYI_RELEASES_DIR=str(work/'releases'),CYI_TEST_NO_ELEVATION='1')
 def engine(exe,env,*argv,allowed=(0,)):
  p=subprocess.run([str(exe),*map(str,argv)],env=env,capture_output=True,text=True,encoding='utf-8',timeout=180)
  data={}
  for line in p.stdout.splitlines():
   try:
    event=json.loads(line)
    if event.get('type')=='result':data=event
   except ValueError:pass
  if p.returncode not in allowed:raise AssertionError((argv,p.returncode,data,p.stderr[-1000:]))
  return p.returncode,data
 def call(folder,name,arguments=None):
  p=subprocess.run([str(folder/'App/CyGPUInspectorMCP.exe'),'invoke',name,json.dumps(arguments or {})],capture_output=True,text=True,encoding='utf-8',timeout=15)
  if p.returncode:raise RuntimeError('Application not ready')
  return json.loads(p.stdout)
 def wait(fn,label):
  until=time.monotonic()+70
  while time.monotonic()<until:
   try:
    v=fn()
    if v:return v
   except (RuntimeError,OSError):pass
   time.sleep(.15)
  raise AssertionError('Timeout: '+label)
 def config_data(folder):
  record=json.loads((folder/'_cyinstall/app-install.json').read_text(encoding='utf-8'))
  paths=pathlib.Path(record['paths']['config']),pathlib.Path(record['paths']['data'])
  if not all(p.resolve().is_relative_to(work) for p in paths):raise AssertionError('Engine sandbox data paths escaped the test workspace')
  return paths
 def seed(folder,label,portable=False):
  config,data=(folder/'App',folder/'App') if portable else config_data(folder)
  config.mkdir(parents=True,exist_ok=True);data.mkdir(parents=True,exist_ok=True)
  (config/'CyGPUInspectorApp.settings.json').write_text(json.dumps({'release_test_keep':label,'mcp':{'enabled':False,'access_profile':'free','port':41827}}),encoding='utf-8')
  (data/'Captures').mkdir(exist_ok=True);(data/'Captures/release-test.txt').write_text(label)
  return config,data
 def verify_app(folder,env,label):
  app=subprocess.Popen([str(folder/'App/CyGPUInspectorApp.exe')],cwd=work,env=env)
  try:
   state=wait(lambda:call(folder,'get_application_state')['result'],'application startup')
   check(state['version']==args.version,label+': native application version')
   index=call(folder,'cy_tools_search',{'view':'documentation'})
   check(index['total_documents']==3 and next(x for x in index['documentation'] if x['kind']=='ai')['readable'],label+': default readable index')
   value=call(folder,'cy_tools_execute',{'code':"const s=await tools.call('application.get_application_state',{});await tools.call('application.get_diagnostics',{});return s.result.version;"})
   check(value=={'calls':2,'result':args.version},label+': default embedded chain of two APIs')
   wait(lambda:not list((folder/'_cyinstall/state').rglob('startup.json')),'startup confirmation')
   check(True,label+': startup confirmed')
   call(folder,'request_exit');app.wait(timeout=45);check(app.returncode==0,label+': graceful closure')
  finally:
   if app.poll() is None:app.terminate();app.wait(timeout=15)
 # Fresh offline installation in an isolated engine sandbox.
 env=environment('fresh');fresh=work/'fresh chosen location'/ 'CyGPUInspector'
 engine(release/f'CyGPUInspector-{args.version}-win-x64-setup.exe',env,'--silent','--dir',fresh)
 cfg,data=seed(fresh,'fresh');verify_app(fresh,env,'fresh setup')
 engine(fresh/'_cyinstall/cyinstall.exe',env,'--json','uninstall','--clean','--keep','config,data','--yes')
 check((data/'Captures/release-test.txt').read_text()=='fresh','fresh uninstall retains declared data')
 # Real application update from the exact published previous payload.
 env=environment('update');installed=work/'existing installation'/ 'CyGPUInspector'
 engine(args.engine,env,'--json','install','--manifest',ROOT/'.cyinstaller/cyinstaller.json','--payload',args.previous_payload,'--version',args.previous_version,'--dir',installed)
 cfg,data=seed(installed,'upgrade');old_hash=hashlib.sha256((installed/'App/CyGPUInspectorApp.exe').read_bytes()).hexdigest()
 local=installed/'_cyinstall/cyinstall.exe'
 engine(local,env,'--json','check',allowed=(0,100,102));engine(local,env,'--json','update','--download-only',allowed=(0,102))
 engine(local,env,'--json','update','--apply')
 record=json.loads((installed/'_cyinstall/app-install.json').read_text(encoding='utf-8'))
 check(record['version']==args.version,'previous release receipt advances to new version')
 check(hashlib.sha256((installed/'App/CyGPUInspectorApp.exe').read_bytes()).hexdigest()!=old_hash,'updater replaces the native binary')
 check(json.loads((cfg/'CyGPUInspectorApp.settings.json').read_text())['release_test_keep']=='upgrade' and (data/'Captures/release-test.txt').read_text()=='upgrade','update preserves settings and captures')
 verify_app(installed,env,'updated installation')
 engine(local,env,'--json','uninstall','--clean','--keep','config,data','--yes')
 # Autonomous portable, relocated before first startup.
 portable=work/'portable original'
 with zipfile.ZipFile(release/f'CyGPUInspector-{args.version}-win-x64-portable.zip') as archive:archive.extractall(portable)
 seed(portable,'portable',True);moved=work/'portable moved é #';portable.rename(moved)
 check((moved/'_cyinstall/portable.json').is_file(),'portable carries its own updater state after relocation')
 verify_app(moved,environment('portable'),'relocated portable')
 check((moved/'App/Captures/release-test.txt').read_text()=='portable','portable data remains local after relocation')
 (work/'results.json').write_text(json.dumps({'passed':True,'checks':checks,'version':args.version},indent=2),encoding='utf-8')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--release',type=pathlib.Path,required=True);p.add_argument('--engine',type=pathlib.Path,required=True);p.add_argument('--previous-payload',type=pathlib.Path,required=True);p.add_argument('--previous-version',default='0.5.3');p.add_argument('--version',default='0.5.4');p.add_argument('--runtime',type=pathlib.Path,required=True);run(p.parse_args())
