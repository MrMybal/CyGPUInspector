# CyGPUInspector agent guide

CyGPUInspector 0.5.4 enables embedded Code Mode and the documentation index by
default. Guide and manual content is loaded only when requested.

CyGPUInspector observes a ReShade game session or a saved capture. IDs must come
from the current application. Decompiled HLSL and pass names are reconstructions
with confidence, never original game source or names.

1. Call `cy_tools_search({view:"categories"})` to see domains and function counts.
2. Search with `category` and optional `query`, preserving both when following
   `nextCursor`. All 111 functions remain accessible as `category.original_name`.
3. Load the required schema with `cy_tools_describe({name:"shaders.inspect_shader"})`.
4. Call `cy_tools_call({name:"shaders.inspect_shader",arguments:{shader_id:7}})`
   using an ID actually returned by the application.

Useful domains include `sessions`, `frames`, `shaders`, `resources`, `captures`,
`profiles`, `editor`, `preview`, `layout`, `mods`, `assistant` and `application`.
Search descriptions to find prerequisites and recovery procedures. Mutations need
an explicitly requested target and the application's access grant. Read current
state and preserve revision checks and recovery backups. No tool can grant itself
permissions or retrieve provider credentials.

Large results use private expiring resources. Read their manifest and follow
`firstUri`/`nextUri`. To reduce a command result before receiving it, provide
`grep:{text:"error",ignore_case:true,limit:20,context_lines:1}` in `cy_tools_call`.
Keep `resource.uri` and page with `cy_resources_grep` using that URI, every original
grep option and `nextCursor`. Never rerun a mutation to recover a missing result.
Filtering is native and literal; no external executable is required.

If the optional `cy_tools_execute` exists, its `code` is an async JavaScript body:

```js
const state = await tools.call('application.get_application_state', {});
const diagnostics = await tools.call('application.get_diagnostics', {});
return {state: state.result, diagnostics: diagnostics.result};
```

Return only useful fields. Each native call keeps the same policy, schema,
approval, budget and cancellation. A script failure does not undo completed
actions. The interpreter is embedded; it exposes no Node.js, shell, filesystem or
network capability. Without Code Mode, use separate `cy_tools_call` requests.

If configured, `cy_tools_search({view:"documentation"})` returns links to this
guide and the application manual. Only entries with `readable:true` can be read
through `cy_resources_read`. A CyDoc, HTML, PDF, OpenAPI or custom link is metadata;
the index never downloads or converts it.

The legacy full stdio connection uses `mcp-full`; its names remain unprefixed.
Codex app-server receives dynamic tools. Claude uses native MCP to an authenticated
temporary loopback server whose lifetime is the assistant turn.
