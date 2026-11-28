---
id: welcome
title: Start here
description: Start a first inspection and find the right guide for your task.
section: User guide / Getting started
previous:
next: installation
order: 0
revision: 92dcff5eaa10
---

# Start here {#start-here}

CyGPUInspector inspects live or saved GPU frames, shaders, resources and timings. ReShade is the capture agent inside a supported game; the standalone performs analysis outside it. The Windows x64 application supports the implemented Direct3D 11/12 workflows. Vulkan and OpenGL are not supported by this product yet.

## Your first task {#your-first-task}
Start with [the no-game demo](doc:installation#try-without-a-game), then follow **Next** through the workspace, capture choices, timings, dependencies, resources and saved frames. The goal is to explain one pass and reopen its evidence without a game or provider account.

Choose another route when you already know your task:

| Your goal | Start here | Continue with |
| --- | --- | --- |
| Inspect a frame | [Install and try the demo](doc:installation) | [Timings](doc:timeline), [dependencies](doc:graph), [resources](doc:resources) |
| Change a shader | [Find and decompile](doc:shaders) | [Compile and restore](doc:hlsl), then [profiles](doc:profiles) and [mods](doc:mods) |
| Ask an assistant or automate | [Built-in assistant](doc:ai) | [External MCP](doc:mcp) and [application operations](doc:automation) |
| Capture an Unreal viewport | [Unreal plugin](doc:unreal) | [Choose a capture](doc:capture) |
| Resolve a failure | [Troubleshooting](doc:troubleshooting) | The check and remedy for your symptom |

For a real game, ReShade loads the capture add-on; the standalone connects to that producer. The [data-flow diagram](doc:welcome#figure-1) explains each component.

## How to use this guide {#how-to-use-this-guide}
F1 opens help for the active application view; Help > User guide opens this home page. The bundled CyDoc 0.2.0 reader opens in your browser through a local file URL. Select Français in its header to change the manual language independently of application preferences.

Use the topic tree and breadcrumb to locate a page. **Previous/Next** follows the page’s learning path, independently of the tree. Search or Ctrl+K finds text, code and API names; a result can open the matching section directly. Clear content/language filters when a search seems too narrow. **Reading mode** hides desktop navigation; on a narrow screen, expand the page outline above the article.

**My space** holds bookmarks and notes. Reading positions and personal data use local browser storage when available; export notes before closing if storage is unavailable. Images have zoom and annotations. Diagrams offer enlargement and a text alternative; the frame-graph example also offers a searchable text view. Enlargement stays inside the reader window, with Escape to close it. Touch controls remain available.

## Understand the evidence {#understand-the-evidence}
The screenshots are genuine application renders using synthetic demo data. Pass names may be derived or user-assigned, HLSL is reconstructed, and timing intervals have limits. Neither live nor deep capture replays the frame. Read [limits and troubleshooting](doc:troubleshooting) before drawing conclusions.

The User guide covers operation; Technical reference contains the full bundled architecture, protocol and feature documents. All help content is local. External web links are opened only when you deliberately click them and may require Internet access.


## Illustrations {#illustrations}

### Frame inspection {#figure-0}

Actual application render with synthetic demo data. Select a pass, shader or event to correlate the views.

```image
{"id":"figure-0","src":"assets/media/overview-en.png","alt":"Frame inspection","controls":"minimal"}
```

### Where the data goes {#figure-1}

ReShade loads the observer. The standalone owns analysis, files and permission decisions.

```diagram
{"type":"flow","title":"Where the data goes","nodes":[{"id":"game","label":"Game + ReShade","x":0,"y":0,"width":280},{"id":"transport","label":"Shared memory / pipes","x":300,"y":0,"width":280},{"id":"app","label":"Standalone analysis","x":600,"y":0,"width":280},{"id":"files","label":"Captures / profiles / mods","x":600,"y":160,"width":280},{"id":"ai","label":"AI provider / MCP agent","x":300,"y":160,"width":280}],"edges":[{"from":"game","to":"transport","label":"observations"},{"from":"transport","to":"app","label":"inspection"},{"from":"app","to":"files","label":"save"},{"from":"ai","to":"app","label":"permitted tools"}],"description":"The game is observed through ReShade. Shared memory and pipes carry records to the standalone, which saves analysis and mediates assistant requests."}
```
