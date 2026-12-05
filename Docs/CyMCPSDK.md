# CyMCPSDK 0.8.0 integration

The default source snapshot in `ThirdParty/CyMCPSDK` is the published `v0.8.0`
commit `ba03f643fd8173f9aae4e0b1b0e9c313300fe3a5`. SDK files match upstream;
`UPSTREAM.json` records the host selection. `CYGI_CYMCPSDK_SOURCE_DIR` can select
another source checkout. Core, Platform, Http, MCP and AI are built from source.
Local and ChatUI remain disabled: the host owns its conversation panel and uses
existing model services. CodeMode is enabled in the default build; Insight remains an independent optional module.

## Discovery and compatibility

HTTP and default stdio (`mcp`, no argument, or `mcp-compact`) expose six tools in
the shipped build. The five base tools are:
`cy_tools_search`, `cy_tools_describe`, `cy_tools_call`, `cy_resources_read` and
`cy_resources_grep`. Code Mode adds `cy_tools_execute`; disabling it retains the five base tools.

`ToolExposure` projects all 111 original operations into consistent categories:
`sessions`, `frames`, `shaders`, `resources`, `captures`, `profiles`, `editor`,
`preview`, `layout`, `mods`, `assistant`, `application`. Names retain the original
suffix, for example `shaders.inspect_shader`. Their complete descriptions remain
searchable. Category discovery reports counts without executing application work
or loading full schemas into the agent context.

```json
{"name":"cy_tools_search","arguments":{"view":"categories"}}
{"name":"cy_tools_search","arguments":{"category":"shaders","query":"disassembly"}}
{"name":"cy_tools_describe","arguments":{"name":"shaders.inspect_shader"}}
{"name":"cy_tools_call","arguments":{"name":"shaders.inspect_shader","arguments":{"shader_id":7}}}
```

IDs in examples must be replaced with current application IDs. Follow `nextCursor`
with identical search filters. Load only the schemas needed for the next operation.
`mcp-full` preserves the old 111-operation unprefixed stdio interface. Terminal
`list`, `describe`, `invoke` and `invoke-file` retain their original names and
behavior; gateway operations and categorized names are also accepted by `invoke`.

```powershell
.\CyGPUInspectorMCP.exe list
.\CyGPUInspectorMCP.exe describe inspect_shader
.\CyGPUInspectorMCP.exe invoke get_session '{}'
.\CyGPUInspectorMCP.exe invoke cy_tools_search '{"view":"categories"}'
```

Result pagination needs a persistent MCP connection: separate one-shot `invoke`
processes do not share retained state. Exit 0 means success, 1 application refusal,
2 invalid usage/schema/transport. There is no automatic replay of failed mutations.

## Native result filtering

```json
{"name":"cy_tools_call","arguments":{"name":"application.get_diagnostics","arguments":{},"grep":{"text":"error","ignore_case":true,"limit":20,"context_lines":1}}}
```

The SDK executes the operation once, retains its complete result privately and
returns matching lines with context and a `resource.uri`. Continue using
`cy_resources_grep` with this URI, every original grep option and `nextCursor`.
Never call the original operation again just to retrieve another page. The filter
runs in Core, before transmission, with no external `grep`, ripgrep or subprocess.
Application envelopes are searched as pretty-printed JSON; embedded shader strings
keep their escaped newlines. Matching is literal, with optional ASCII case folding; limits are 1–100 matches
and 0–5 context lines. Filters are validated before the command executes.

Large unfiltered results use manifests and bounded chunks: follow `firstUri` and
`nextUri`. Results belong to `CallContext::principal`; expiry is an error, never a
request to retry. Defaults: five-minute TTL, 64 MiB total, 128 retained results,
32 KiB chunks, no disk spooling. Settings apply to HTTP, companion and assistant:
`CYGI_MCP_RESULT_TTL_MS`, `CYGI_MCP_RESULT_BYTES`, `CYGI_MCP_CHUNK_BYTES`.
The companion retains its independent `CYGI_MCP_CACHE_TTL_MS` (30000 by default).
Live calls and mutations are never cached.

## Optional embedded Code Mode

The default build uses `CYMCP_BUILD_CODE_MODE=ON`. Use `-DCYMCP_BUILD_CODE_MODE=OFF` for a build without the interpreter. The operations library links
`CyMCP::CodeMode`; QuickJS-NG 0.18.0 is compiled statically from SDK-pinned commit
`d7215b0ad3fc2c562e8317fd9bca058fd4863804`. Set `CYMCP_QUICKJS_SOURCE_DIR` for
an offline source checkout. Execution is enabled by default when compiled. Set `CYGI_MCP_CODE_MODE=0` or
`code_mode:false` in the host JSON configuration to opt out.
The companion's `mcp-code` mode explicitly enables it as well. A request to enable
Code Mode in a binary built without the module fails with `Unsupported`.

```json
{"name":"cy_tools_execute","arguments":{"code":"const state=await tools.call('application.get_application_state',{}); const diag=await tools.call('application.get_diagnostics',{}); return {state:state.result,diagnostics:diag.result};"}}
```

The response contains only `result` and the completed native `calls` count, or a
private retained result envelope. Intermediate results stay in the application.
`tools.call(name,args,{grep:{...}})` filters natively before transfer into the VM.
JavaScript runs inside the host, with no Node.js, shell, helper process, native
module loader, filesystem or network API. Node.js is used only to generate the
existing CyDoc manual at build time.

SDK defaults remain: fresh VM per execution, 64 MiB VM memory, 256 KiB stack,
5-second active execution budget, 1 MiB source, 16 MiB per JSON transfer and one
native worker per execution. Tool waits do not consume the active JS budget.
Policies, schemas, principal and cancellation are propagated. Script errors do
not roll back or replay completed application changes. Without Code Mode, the
five-tool gateway provides all operations through separate calls.

## Optional documentation

The application automatically reads `MCP/config.json` beside its executable.
Set `CYGI_MCP_CONFIG` to select another host JSON file before starting the process.
[The example](examples/mcp-sdk080.json) is copied to `MCP/mcp-sdk080.json` beside
the executables, together with `AgentGuide.md` and this reference. Restart the
endpoint after changing configuration. The shipped index is enabled by default;
`documentation.enabled:false` disables it. Documents are still loaded only on demand.

```powershell
$env:CYGI_MCP_CONFIG = (Resolve-Path .\MCP\config.json)
$env:CYGI_MCP_CODE_MODE = '1'  # optional, requires the compiled module
```

`documentation.enabled:true` requires nonempty `entries`. Each entry accepts
`id`, `title`, `uri`, `kind` (`ai` or `app`), `format`, `mime_type`, `description`,
`language` and `version`. Optional `reader_file` and `reader_fragment` select a
local CyDoc reader when present; its file URI is computed and percent-encoded after
relocation, otherwise the configured `uri` remains the fallback. The SDK accepts CyDoc, Markdown, HTML, PDF, OpenAPI and
custom format labels without interpreting them. URI routes and language are kept.
For offline CyDoc links use a percent-encoded `file:///.../Documentation.html#/fr/mcp`.

`cy_tools_search({view:"documentation",kind:"ai"})` returns metadata only.
Links and bodies are absent from bootstrap definitions. No web link is fetched.
Only the explicit optional `resource_file` field registers an agent-readable text
snapshot at the entry's URI. Relative files resolve against the configuration file.
Registration stats the file; the body is loaded lazily at first authorized read,
then remains immutable for the endpoint lifetime. The file limit is 8 MiB.
`readable:true` entries support `cy_resources_read` and native resource grep.
External CyDoc/PDF/custom-reader links without a resource report `readable:false`.
They require a suitable client reader; the index alone cannot download them.

## Providers, access and ownership

Codex app-server receives dynamic gateway tools. Compatible HTTP APIs receive the
same gateway through native function calls. The assistant retains its existing
`deferred_tools=false` full-catalogue option unless Code Mode or documentation
explicitly selects a gateway. Claude Code receives only the native
MCP configuration of an authenticated temporary loopback endpoint for that turn;
its adapter is never given unsupported dynamic host tools. Built-in CLI shell tools
and external setting sources remain disabled. No fallback route is silently chosen.
External CLI agents can configure the application's persistent MCP endpoint directly.

The original operation registry remains authoritative for input/output schemas,
read-only annotations and policy. Category wrappers invoke that registry using the
original names and unchanged CallContext. The standalone's Free / Local controlled /
Token only / Protected profiles, `/v1` authentication and public discovery metadata
remain intact. Tokens are never persisted or returned by application tools.
The UI thread still executes application work. Stop cancels MCP requests before
joining HTTP workers and releasing gateways, resources and application state.

Assistant Auto/Ask/Full budgets and approval callbacks apply to every native API,
including each API inside a script. Native assistant calls are serialized to retain
those budgets with concurrent MCP requests. Existing private history, context-byte
settings, checkpoints and cancellation remain available; successful actions are
never replayed after cancellation or restore.

## Optional CyInsight

`CYMCP_ENABLE_INSIGHT=ON` uses the SDK's shared `CyInsightLib::CyInsightLib` runtime,
version 0.1.1 at `bc844721f2c1be0d037cc506be4f7d0d921329a4`. The application and
companion each own one session per process, declared before worker-owning objects.
They join and destroy those objects before the session ends. No session is created
inside an add-on DLL, static destructor or SDK library.

Set `CYGI_TRACE_FILE` to an explicitly chosen UTF-8 output path to capture; its parent
must exist. With no path, no trace file is opened. Capture failure reports a fixed
message and does not stop the application. Scope names are static; arguments,
scripts, links, queries, credentials, conversation and result bodies are never added
to traces. The optional `CYGI_MCP_METRICS_FILE` retains metadata-only SDK timings.
`FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB` selects an explicit local source checkout;
`CYMCP_INSIGHT_FETCH=OFF` permits a preinstalled compatible shared package.
The build and packaging copy the one common Windows DLL and MIT notices. When
tracing is disabled, macros do not evaluate their arguments or require its runtime.

## Platforms and verification

CyGPUInspector itself remains Windows x64 only: ReShade and DirectX are required.
The new integration layer depends only on portable SDK Core/CodeMode. Its separate
`Tests/PortableSdk` build exercises the same host registry, categories, resources,
documentation and Code Mode on Windows, Linux and Android without claiming to port
the DirectX application. Use NDK 26+ / API 26+ for Android.

```powershell
cmake -S . -B build/Native-Release -DCMAKE_BUILD_TYPE=Release -DCYMCP_BUILD_CODE_MODE=ON
cmake --build build/Native-Release --parallel
ctest --test-dir build/Native-Release --output-on-failure --parallel 6
cmake -S Tests/PortableSdk -B build/sdk-off -DCYMCP_BUILD_CODE_MODE=OFF
cmake --build build/sdk-off --parallel
ctest --test-dir build/sdk-off --output-on-failure --parallel 6
```

Portable tests also run upstream Core/resource/documentation/CodeMode/Insight suites.
Host tests cover every function, category counts and paging, schema/policy rejection,
contextual grep paging without mutation replay, private ownership, lazy documents,
Code Mode chains and failure after mutation, cancellation, full chunk recovery and
expiry. Live GUI acceptance tests run sequentially because they own the legacy fixed
application pipe. They accept `--bin` for an isolated build output directory.
See `Sdk080Validation.md` for the actual local verification results and limitations.
