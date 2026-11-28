---
id: troubleshooting
title: Troubleshooting and known limits
description: Resolve connection, timing, preview, compiler and help problems.
section: Help
previous: welcome
next:
order: 15
revision: 97ce5d99bec7
---

# Troubleshooting and known limits {#troubleshooting-and-known-limits}

## No session {#no-session}
**Check:** is the process 64-bit, using a supported D3D11/12 path, with CyGPUInspectorRS actually loaded by ReShade’s full add-on build? The standalone alone is not a producer.

**Remedy:** inspect `ReShade.log`, correct the add-on location and refresh Connections with F5. Try [the no-game demo](doc:installation#try-without-a-game) to isolate a game-loading problem.

**Success:** the intended process/device appears, Connect succeeds and the frame counter advances. If the demo works but the game does not, investigate that game’s ReShade compatibility.

## No timings or missing events {#no-timings-or-missing-events}
**Check:** read the tracking level, timeline ruler, dropped-event counters and timestamp capacity in Status. Command-count bars are not milliseconds; measurements arrive after a delay.

**Remedy:** choose Pass Timing or a suitable focus, wait for complete frames, and reduce the observation scope if counters report losses. See [GPU timings](doc:timeline#interpret-intervals).

**Success:** valid intervals have a known frequency and timing marks. Unknown values remain unknown. Event buffers drop data rather than blocking the game; dependencies derived from partial events remain incomplete.

## Black/unavailable preview {#black-unavailable-preview}
**Check:** confirm a live session, an existing selected resource, the same GPU adapter and a supported format/state. A normal saved offline frame contains no pixels.

**Remedy:** return to the live session, try a supported texture and adjust channel, range and depth/reverse-Z settings. For saved pixels, use [deep buffer export](doc:resources#save-the-right-representation).

**Success:** a compatible live texture displays, or the exported PNG/DDS opens separately. A failed deep-buffer export does not invalidate every other file; check its individual status.

## Compilation or replacement refused {#compilation-or-replacement-refused}
**Check:** read the first compiler diagnostic and compatibility differences. Verify entry point, stage/profile, resource signatures and compiler availability in Tools.

**Remedy:** correct the reported mismatch and keep the supplied DXC DLL pair together for SM6/DXIL signing. [Compile first](doc:hlsl#compile-first), then apply explicitly in a live session.

**Success:** compilation succeeds, the replacement is accepted and the intended scene is checked in the game. Use Restore to roll back an applied replacement; editor Undo only changes source text.

## AI / MCP unavailable {#ai-mcp-unavailable}
**Check:** distinguish the [built-in assistant](doc:ai#connect-a-provider) from [external MCP](doc:mcp). Verify CLI login or API endpoint/model, and that a selected local API service is running. API keys are session-only.

**Remedy:** for MCP, start the standalone, free the single proxy connection and inspect the host’s permission level/refusal log. For a pending shader job, query its status later instead of starting overlapping requests.

**Success:** the provider connection check completes or the external client lists host tools. Then request one read-only inspection. A connection check alone does not prove model generation works.

## Help missing or partly translated {#help-missing-or-partly-translated}
**Check:** confirm `Documentation/Documentation.html` and its complete `DocData/` directory are beside the application executable. If search finds nothing, clear its content/language filters.

**Remedy:** restore the complete matching Documentation folder, then open the HTML directly in a modern browser. Select English or Français in the reader, independently of application language. Missing images leave the article usable.

**Success:** the selected page, its illustrations and internal links open locally in either complete edition. The working directory is irrelevant. If F1 fails but direct opening works, the files are readable and the failure concerns launching the browser.

## Fundamental limits {#fundamental-limits}
No frame replay, pixel history, shader stepping or original HLSL recovery. Pass names are inferred/user-provided; descriptor information and multi-list timings have explicit limits. Bounded histories and capture sizes are intentional. Consult [the full limits reference](doc:ref-limitations) before diagnosing unsupported behaviour as data loss.


## Illustrations {#illustrations}

### Choose the right capture {#figure-0}

Live observation, a saved single frame and deep buffer export serve different purposes; none replays a frame.

```diagram
{"type":"flow","title":"Choose the right capture","nodes":[{"id":"live","label":"Live history","x":0,"y":0,"width":280},{"id":"saved","label":"Saved single frame","x":300,"y":0,"width":280},{"id":"deep","label":"Deep command state","x":600,"y":0,"width":280},{"id":"bounded","label":"Bounded observations","x":0,"y":160,"width":280},{"id":"offline","label":"Offline, no live pixels","x":300,"y":160,"width":280},{"id":"export","label":"Separate PNG / DDS export","x":600,"y":160,"width":280}],"edges":[{"from":"live","to":"bounded"},{"from":"saved","to":"offline"},{"from":"deep","to":"export"}],"description":"Choose live history for recent observations, a saved frame for offline analysis, or deep capture for command state and separately exported pixels."}
```

### Two independent permission controls {#figure-1}

Built-in assistant modes and external MCP access profiles are independent. Controlled MCP profiles additionally use a host permission level. The standalone enforces both paths.

```diagram
{"type":"flow","title":"Two independent permission controls","nodes":[{"id":"assistant","label":"Assistant: Auto / Ask / Full","x":0,"y":0,"width":280},{"id":"host","label":"Standalone permission checks","x":320,"y":0,"width":280},{"id":"mcp","label":"MCP access profile","x":640,"y":0,"width":280},{"id":"provider","label":"CLI / API provider","x":0,"y":160,"width":280},{"id":"actions","label":"Permitted game / file actions","x":320,"y":160,"width":280}],"edges":[{"from":"assistant","to":"host"},{"from":"mcp","to":"host"},{"from":"assistant","to":"provider"},{"from":"host","to":"actions"}],"description":"Assistant modes and MCP access profiles are independent. Controlled MCP profiles additionally use a permission level. The standalone enforces both paths."}
```
