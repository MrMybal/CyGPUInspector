# CyMCPSDK integration

CyGPUInspector builds CyMCPSDK **0.7.5**, source revision
`35d2d4fd85982d3d0ba278594e85fa37f325b4f2`, from source. `CYGI_CYMCPSDK_SOURCE_DIR` can select a local checkout; the default is the identical
pinned snapshot in `ThirdParty/CyMCPSDK`. No prebuilt SDK library is used.
The vendored headers and sources are byte-identical to that revision.
Targets: Core, Platform, Http, MCP, AI. Local is unnecessary: existing local model services use
HTTP; no engine, model downloader or GPU runtime is bundled. The host retains its existing chat panel and Conversation integration, including streamed text
and cancellation. CyUI 1.3.0 now provides `TranscriptSource`/`messageComposer`; adopting the
SDK ChatUI renderer remains separate work from this dependency migration.
CyToolsCore is absent; there are no CyToolsCore jobs or databases to migrate.
The Unreal capture plugin continues to use the existing capture add-on ABI, not an AI SDK.

## Operations and permissions

`Integration/Operations.cpp` builds the same 111-operation registry for the application,
conversation tool path and companion. Descriptions and input properties come from the existing
`McpTools.hpp` inventory; required IDs and HLSL are validated before dispatch. Outputs use
`{ok,result}` or `{ok:false,error}`; each result retains the existing domain structure.
The UI thread executes all application handlers. Existing shader job annotations, profiles,
captures and settings remain compatible. Expensive analysis can still return a pending result.

All existing shader, resource, frame, timeline, capture and comparison operations are exposed.
Application/workspace automation now covers connections, captures, layout, appearance, previews,
notes, the HLSL editor, mods, profiles and assistant controls. See the complete
[automation inventory and recovery rules](Automation.md). Provider credentials and permission
grants remain exclusively user-controlled.
The assistant retains Automatic/Ask/Full budgets and explicit approval callbacks. CLI and MCP
both use the access profile; only controlled profiles restrict operations to a host permission level.
An MCP/CLI caller cannot raise that level through an operation.

## CLI and instance selection

The existing executable remains a stdio MCP server with no arguments. New commands:

```powershell
.\CyGPUInspectorMCP.exe --help
.\CyGPUInspectorMCP.exe list
.\CyGPUInspectorMCP.exe describe inspect_shader
.\CyGPUInspectorMCP.exe invoke get_session '{}'
.\CyGPUInspectorMCP.exe invoke list_shaders '{"limit":3}'
.\CyGPUInspectorMCP.exe invoke-file inspect_shader args.json
```

`args.json` contains, for example, `{"shader_id":2}`. `list` and `describe` work without the GUI.
`invoke` requires the running standalone with a connected producer or an open capture. It calls
the fixed local named pipe, not a separately loaded or empty session. Only one companion may
hold this legacy application pipe at a time. Choose the game using existing `--connect=<pid>`;
when several producers exist, `--connect` refuses to guess. There is no standalone headless
capture loader in this integration. Existing startup flags remain available unchanged.

Stdout is JSON for discovery/invocation, stderr carries diagnostics. Exit 0 = success,
1 = business refusal/failure, 2 = usage, schema, transport or connection failure. No automatic
retries of mutations. The application defaults to Free. For controlled scripted access without an explicit profile,
launch the host with `--mcp-permission=debug-control` or `--mcp-permission=shader-modification`;
`--mcp-permission=read-only` selects controlled read access. An explicitly saved profile takes priority. This grant lasts for that process
and can be changed in its MCP panel. A proxy argument cannot grant host permissions.

## MCP transport and results

```json
{"mcpServers":{"CyGPUInspector":{"command":"C:/Tools/CyGPUInspector/App/CyGPUInspectorMCP.exe","args":["mcp"]}}}
```

Full discovery is the default. SDK legacy initialization supports `2025-11-25` and
`2025-06-18`; modern discovery is `2026-07-28`. Clients using only `2024-11-05` must update.
The standalone additionally exposes loopback HTTP through the selected access profile.
Stdio keeps the existing Windows pipe transport; HTTP authentication is provided by the SDK.

Use `mcp-compact` instead of `mcp` for `cy_tools_search`, `cy_tools_describe`, `cy_tools_call`,
`cy_resources_read` and `cy_resources_grep`. Follow the returned manifest/chunk URIs until
`nextUri` is absent; a preview is not the whole result. Results are private to the SDK context,
retained in memory for five minutes, up to 128 results / 64 MiB, in 32 KiB chunks. Expiration
is an error, never permission to replay an operation. Complete full discovery remains available
in a separate `mcp` connection. No arbitrary filesystem/ripgrep root is exposed.

Each host setting is independent: `CYGI_MCP_CACHE_TTL_MS` (default 30000),
`CYGI_MCP_RESULT_TTL_MS` (300000), `CYGI_MCP_RESULT_BYTES` (67108864) and
`CYGI_MCP_CHUNK_BYTES` (32768). Invalid/out-of-range values fail before serving.
Discovery has the SDK's 30-second private TTL. Live tool calls are always executed; mutations
are never cached. No subscriptions are needed for the fixed tool catalogue and immutable result
snapshots. No change-feed subscriptions are configured. Disk spooling is off because this
integration transfers shader/text summaries rather than capture buffers or GPU images.
Set `CYGI_MCP_METRICS_FILE` to an explicitly chosen private JSONL path to enable SDK timings,
byte counts and status metadata. It is off by default and excludes arguments, result contents,
conversation text and credentials. Keep it outside the source tree.

## Conversations

Codex uses native app-server dynamic tools; compatible HTTP APIs use streamed function calls.
Claude Code uses the SDK provider with the existing bounded JSON tool loop: its transport does
not expose the same dynamic-tool interface. Shell tools are disabled for Codex, sandbox remains
read-only, native approvals are denied, and external user MCP configuration is not delegated.
Claude's built-in tools and setting sources are disabled for this host path. Existing login
is still resolved by each CLI. Keys remain in memory; HTTPS is required except on loopback.

Connection settings independently control on-demand discovery and API context bytes (0 means
unlimited). API ContextWindow keeps full checkpoint history and complete tool exchanges while
projecting a smaller model context; it does not summarize. Native agents keep their own context
management. The transcript is no longer evicted after 32 messages. Optional **Remember
conversations on this computer** stores private SDK checkpoints under the current user’s Local AppData in
`CyGPUInspector/AssistantHistory/`, keyed by provider/model/endpoint hash, without credentials. It is off by
default. New conversation resets the active checkpoint. Native restoration requests the exact
session and fails rather than silently replacing it; canceled/failed turns are not replayed.
Shader jobs remain independent one-shot conversations, and their durable annotations stay in
the application's existing database. Attachments and external MCP forwarding are not added:
shader input already comes from the selected frame, and unrelated application tools are not
needed by this inspector. Existing provider/model selection stays explicit.

## Build and delivery

Use the application's normal CMake build with Visual Studio 2022 x64. SDK targets require
C++20; the capture core/add-ons retain their separate build boundary. No prebuilt SDK is used.
libcurl 8.23.0 is also compiled as a static library with Windows Schannel for HTTPS.
`cmake/Curl.cmake` prefers the SDK sibling source cache or `CYGI_CURL_SOURCE_DIR`;
otherwise it downloads the pinned curl source ZIP and verifies SHA-256. No curl DLL is required.
`Tools/package_release.py` copies and validates the complete SDK/dependency licenses and
provenance in the actual archive. Private histories, configuration and logs are never copied.
The normal CyDoc generation includes the EN/FR command guide and preserves offline use.

## Local HTTP access profiles

The standalone's MCP panel enables/disables local HTTP, displays and copies its address, selects
Free / Local controlled / Token only / Protected, and copies or rotates the session token.
The default endpoint is `http://127.0.0.1:41823/mcp`. Free uses `LocalAccessProfile::free`,
a separate `LocalMcpEndpoint::handler` and `Policy::allow_all()` for all 111 operations on `/mcp`.
The ordinary `/v1` route always retains Bearer authentication, including in Free.
Schema validation and business prerequisites remain active. HTTP workers enqueue work to the UI thread.
Stopping or changing the server cancels pending work before releasing application state.

Preferences are merged under `mcp`: `access_profile` (`free`, `local_controlled`, `token_only`,
`protected`), `enabled`, `port` and `permission`. Explicit profiles are retained; missing profiles
migrate to Free except legacy explicit permission choices, which retain controlled access.
`profile_explicit=false` records an automatic migration rather than a user choice. Unrecognized
profiles are preserved with HTTP disabled. Tokens are generated per application session and never
written into preferences or returned by tools. Protected requires both a token and host permission;
Token only requires the token but allows all registered operations. The existing stdio/CLI transport
uses the profile's operation controls, while token authentication belongs to HTTP.

The existing HTTP server publishes `GET /.well-known/cymcp` without credentials in every
enabled profile. The exact fields are `protocol: "mcp"`, `path: "/mcp"`,
`name: "CyGPUInspector"`, `version: "0.7.5"` (the MCP serverInfo version), and
`requiresToken` derived from the active profile. Responses are `Cache-Control: no-store`
and contain no tokens, arguments or tool catalogue. Disabling local HTTP removes the listener
and the advertisement. Profile changes restart the server, updating discovery and authentication
together. The application does not scan ports; CyMCPHub owns port discovery and calls the SDK
`probe_local_mcp` to identify both Free and protected instances.

Build from a local SDK checkout:

```powershell
cmake -S . -B build/Native-Release -DCMAKE_BUILD_TYPE=Release -DCYGI_CYMCPSDK_SOURCE_DIR=ThirdParty/CyMCPSDK
cmake --build build/Native-Release --target CyGPUInspectorApp CyGPUInspectorMCP CyGPUInspectorLocalMcpTests
ctest --test-dir build/Native-Release --output-on-failure
python Tests/test_local_mcp_live.py --runtime build/local-mcp-live --hub C:/Tools/CyMCPHubMcp.exe
python Tests/test_automation_live.py --runtime build/automation-live
```

Run the local acceptance tests sequentially: they own the application's fixed companion pipe.
They use isolated runtime copies and a synthetic provider, without paid AI accounts or GitHub workflows.

### Initial local validation of 0.7.5

- Full Release build: application, companion, SDK Core/Platform/Http/MCP/AI and static curl.
- All 61 vendored SDK source/provenance files except the host's `UPSTREAM.json` match the local
  checkout byte for byte at `35d2d4fd85982d3d0ba278594e85fa37f325b4f2`.
- CTest: 7/7 passed. The first run could not attach the IPC control pipe; a complete rerun
  passed without changing IPC code. MCP tests cover valid/invalid tokens, all four policies,
  exact public metadata, `probe_local_mcp`, `/v1` authentication and schema rejection.
- Real application MCP acceptance: 57 checks passed, including URL-only SDK calls, CLI reads
  and writes, retained preferences, disabled/unknown profiles and protected advertisements.
- CyMCPHub's actual port scan identified Free as `verified` and Protected as
  `authentication_required`, both named CyGPUInspector with server version 0.7.5.
- Real application automation: 27 checks passed, including HLSL compilation, shader changes,
  capture round trips, preview export, chat tool calls, streaming cancellation and recovery.
- Delivery notices/manual regression tests: 13 passed. No GitHub workflow was used.

Validation used the synthetic producer and a loopback AI API. A running game and external
provider accounts were not exercised. The IPC startup failure was subsequently reproduced
with a delayed endpoint and fixed in 0.5.2; see [CyInstaller and stability validation](CyInstaller.md).
