"""Local acceptance: real application, persistent HTTP/stdio, no AI account.
Run after building with CYMCP_BUILD_CODE_MODE=ON. Does not use GitHub workflows.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import time
import urllib.request


def run(binary, runtime, compiled_code_mode=True, defaults=False):
    runtime = runtime.resolve()
    runtime.mkdir(parents=True, exist_ok=False)
    checks = []

    def check(value, label):
        if not value:
            raise AssertionError(label)
        checks.append(label)
        print('PASS:', label, flush=True)

    for mode in ([compiled_code_mode] if defaults else ([False, True] if compiled_code_mode else [False])):
        folder = runtime / ('code' if mode else 'plain')
        folder.mkdir()
        for name in ['CyGPUInspectorApp.exe', 'CyGPUInspectorMCP.exe', 'CyInsightLib.dll']:
            if (binary / name).exists():
                shutil.copy2(binary / name, folder / name)
        shutil.copytree(binary / 'Lang', folder / 'Lang')
        if defaults:
            shutil.copytree(binary / 'MCP', folder / 'MCP')
            for name in ['AgentGuide.md','CyMCPSDK.md']:
                shutil.copy2(binary / name, folder / name)
            shutil.copytree(binary / 'Documentation', folder / 'Documentation')
        (folder / 'guide.md').write_text('Agent guide: SDK080 retained results.', encoding='utf-8')
        config = {'code_mode': mode, 'documentation': {'enabled': True, 'entries': [
            {'id': 'ai-guide', 'title': 'Agent guide', 'uri': 'cygi://docs/ai',
             'kind': 'ai', 'format': 'markdown', 'resource_file': 'guide.md'},
            {'id': 'manual', 'title': 'Complete manual', 'uri': 'https://example.test/Documentation.html#/fr/mcp',
             'format': 'cydoc'}]}}
        config_file = folder / 'gateway.json'
        config_file.write_text(json.dumps(config), encoding='utf-8')
        env = dict(os.environ, CYGI_MCP_CONFIG=str(config_file), CYGI_MCP_CODE_MODE='1' if mode else '0')
        if defaults:
            env.pop('CYGI_MCP_CONFIG', None)
            env.pop('CYGI_MCP_CODE_MODE', None)
        env.pop('CYGI_TRACE_FILE', None)
        with socket.socket() as sock:
            sock.bind(('127.0.0.1', 0))
            port = sock.getsockname()[1]
        settings = {'mcp': {'enabled': True, 'port': port, 'access_profile': 'free'}}
        (folder / 'CyGPUInspectorApp.settings.json').write_text(json.dumps(settings))
        app = subprocess.Popen([str(folder / 'CyGPUInspectorApp.exe')], cwd=folder, env=env)
        companion = None
        try:
            url = f'http://127.0.0.1:{port}/mcp'
            for attempt in range(150):
                try:
                    urllib.request.urlopen(url[:-4] + '/.well-known/cymcp', timeout=1).close()
                    break
                except OSError:
                    if app.poll() is not None:
                        raise AssertionError('Application exited before HTTP startup')
                    time.sleep(.1)
            else:
                raise AssertionError('HTTP startup timeout')
            session = None
            sequence = 0

            def http(method, params):
                nonlocal session, sequence
                sequence += 1
                headers = {'Content-Type': 'application/json', 'Accept': 'application/json, text/event-stream',
                           'MCP-Protocol-Version': '2025-11-25'}
                if session:
                    headers['Mcp-Session-Id'] = session
                request = urllib.request.Request(url, data=json.dumps(
                    {'jsonrpc': '2.0', 'id': sequence, 'method': method, 'params': params}).encode(), headers=headers)
                with urllib.request.urlopen(request, timeout=15) as response:
                    session = response.headers.get('Mcp-Session-Id', session)
                    result = json.load(response)
                if 'error' in result:
                    raise AssertionError(result['error'])
                return result['result']

            companion = subprocess.Popen([str(folder / 'CyGPUInspectorMCP.exe')], cwd=folder,
                                         env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                         stderr=subprocess.PIPE, text=True, encoding='utf-8')

            def stdio(method, params):
                nonlocal sequence
                sequence += 1
                companion.stdin.write(json.dumps({'jsonrpc': '2.0', 'id': sequence,
                                                  'method': method, 'params': params}) + '\n')
                companion.stdin.flush()
                while True:
                    line = companion.stdout.readline()
                    if not line:
                        raise AssertionError('Companion closed stdout')
                    result = json.loads(line)
                    if result.get('id') == sequence:
                        if 'error' in result:
                            raise AssertionError(result['error'])
                        return result['result']

            for transport, rpc in [('http', http), ('stdio', stdio)]:
                prefix = f'{"code" if mode else "plain"}/{transport}: '
                rpc('initialize', {'protocolVersion': '2025-11-25', 'capabilities': {},
                                   'clientInfo': {'name': 'sdk080-test', 'version': '1'}})

                def tool(name, args):
                    reply = rpc('tools/call', {'name': name, 'arguments': args})
                    if reply.get('isError'):
                        raise AssertionError(reply)
                    return reply.get('structuredContent', json.loads(reply['content'][0]['text']))

                bootstrap = rpc('tools/list', {})['tools']
                check(len(bootstrap) == (6 if mode else 5), prefix + 'minimal bootstrap')
                check('cygi://docs/ai' not in json.dumps(bootstrap), prefix + 'documentation absent from bootstrap')
                check(tool('cy_tools_search', {'view': 'categories'})['total_functions'] == 111,
                      prefix + 'all categories/functions reachable')
                found = tool('cy_tools_search', {'category': 'application', 'query': 'get_application_state'})
                check(len(found['tools']) == 1, prefix + 'category-scoped search')
                tool('cy_tools_describe', {'name': 'application.get_application_state'})
                docs = tool('cy_tools_search', {'view': 'documentation'})['documentation']
                check(docs[0]['readable'] and not docs[1]['readable'], prefix + 'explicit document readability')
                if defaults:
                    check(docs[1]['uri'].startswith('file:///') and docs[1]['uri'].endswith('#/en/mcp'),
                          prefix + 'relocatable offline CyDoc link')
                guide_uri = docs[0]['uri']
                check(('CyGPUInspector' if defaults else 'SDK080') in tool('cy_resources_read', {'uri': guide_uri})['contents'][0]['text'],
                      prefix + 'lazy guide read')
                marker = 'SDK080-' + transport
                tool('cy_tools_call', {'name': 'application.set_filters',
                                      'arguments': {'shaders': marker, 'resources': marker}})
                grep = {'text': marker, 'limit': 1, 'context_lines': 1}
                page = tool('cy_tools_call', {'name': 'application.get_application_state', 'grep': grep})
                uri = page['resource']['uri']
                count = len(page['matches'])
                for _ in range(20):
                    if page['complete']:
                        break
                    page = tool('cy_resources_grep', dict(grep, uri=uri, cursor=page['nextCursor']))
                    count += len(page['matches'])
                check(page['complete'] and count >= 2, prefix + 'contextual grep paged from retained result')
                if mode:
                    result = tool('cy_tools_execute', {'input': {'filter': marker + '-chain'}, 'code':
                        "await tools.call('application.set_filters',{shaders:input.filter});"
                        "const state=await tools.call('application.get_application_state',{});"
                        "return state.result.shader_filter;"})
                    check(result == {'calls': 2, 'result': marker + '-chain'}, prefix + 'two real APIs in embedded JavaScript')
                else:
                    state = tool('cy_tools_call', {'name': 'application.get_application_state'})
                    check(state['result']['shader_filter'] == marker, prefix + 'separate API chain without Code Mode')
        finally:
            if companion:
                companion.stdin.close()
                try:
                    companion.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    companion.kill()
                    companion.wait()
            if app.poll() is None:
                app.terminate()
            app.wait(timeout=15)
    (runtime / 'results.json').write_text(json.dumps({'passed': True, 'checks': checks}, indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--bin', type=Path, required=True)
    parser.add_argument('--runtime', type=Path, required=True)
    parser.add_argument('--without-code-mode', action='store_true')
    parser.add_argument('--defaults', action='store_true', help='Verify shipped defaults without environment activation')
    args = parser.parse_args()
    run(args.bin.resolve(), args.runtime, not args.without_code_mode, args.defaults)
