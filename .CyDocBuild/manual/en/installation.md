---
id: installation
title: Installation and first connection
description: Choose an installed or portable copy, try the demo and connect a supported game.
section: User guide / Getting started
previous: welcome
next: navigation
order: 1
parent: welcome
revision: 757c2ffd5208
---

# Installation and first connection {#installation-and-first-connection}

## Windows installer {#windows-installer}

Run the Windows x64 offline setup. It proposes a folder named `CyGPUInspector` in your personal Programs directory. Choose another writable folder in the installer if needed; protected locations require the appropriate permissions. The installer does not require Program Files. The application and uninstall entry are both named `CyGPUInspector`.

A fresh installation refuses a nonempty destination. Back up its data and follow the old installation's verified uninstall/migration procedure before starting setup again. Do not overwrite an unidentified folder or add an installer suffix to work around this refusal.

### Existing installations {#existing-installations}

Version 0.5.4 is a new application update with rebuilt native binaries and is offered to compatible 0.5.3 installations. The earlier 0.5.3 packaging correction retained the same application version. An existing GitHub-mode installation, including one under the earlier `CyGPUInspector-Managed` default, continues to work there. Repair and update use its recorded location; changing the default does not move it. Do not rename an installed folder or edit its receipts/registry. A same-version repack is not offered as a newer application version.

Moving to the normal folder is optional. To do so safely:

1. Close the application and save your work. Make an independent backup outside both installation folders of `%APPDATA%/Cyberalien/CyGPUInspector`, `%LOCALAPPDATA%/CyGPUInspector` and any external projects.
2. From the old installation, run its own `_cyinstall/cyinstall.exe uninstall --clean --keep config,data --yes`. This uses the supported uninstaller while retaining configuration and data.
3. Verify that the intended destination is available, then run the corrected setup. It reuses the same application identity, user scope, GitHub trust policy and existing data locations. Check your settings and files before discarding the backup.

For an installation with a different trust policy, follow the transition instructions under [Updating safely](doc:installation#updating-safely) instead of replacing its trust state.

## Portable package {#portable-package}
Extract the entire Windows x64 release ZIP to a writable folder. Keep App, Addons, TestWithoutAGame, Unreal and the notices together. Launch App/CyGPUInspectorApp.exe. Keep App/Documentation beside the executable: it contains this guide, both languages and all illustrations. Reading needs a modern browser, with no web server, embedded browser runtime, Node.js or online login.

## Try without a game {#try-without-a-game}
**Goal:** connect to a synthetic frame, inspect a pass, then save it for offline analysis. **Prerequisites:** the complete Windows x64 portable package in a writable folder and no other demo already running. No game, ReShade installation or AI provider is needed.

```steps
{"items":[{"title":"Start the demo","body":"Run `TestWithoutAGame/Demo.cmd` from the extracted package.","result":"A synthetic producer starts and the application connects to `FakeGame.exe`. Frames appear in the timeline.","troubleshooting":"If no frames appear, check [No session](doc:troubleshooting#no-session). The standalone alone does not produce frames."},{"title":"Inspect one pass","body":"Open the Frame timeline and select a pass. Follow the selection into Details, Shaders and Frame events; use [the workspace guide](doc:navigation) to find a hidden panel.","result":"The panels show the selected pass’s identifiers and related commands or shaders. The data is synthetic; it does not establish performance in a real game.","troubleshooting":"Check the session status and [timing guidance](doc:troubleshooting#no-timings-or-missing-events) if measurements are unavailable."},{"title":"Save and reopen","body":"Use File > Save frame to disk. Open the saved entry in Captures and follow [the offline guide](doc:offline#reopen-offline).","result":"The status reads OFFLINE CAPTURE. The frame and used shaders remain inspectable; live texture preview and replacement are unavailable."},{"title":"Finish","body":"Close the application and the demo producer’s console.","result":"Both programs stop. The saved capture remains in the application’s capture directory."}]}
```

`TestWithoutAGame/RunTests.cmd` runs the included native diagnostic suites; it does not establish real-game compatibility.

## Connect a real game {#connect-a-real-game}
1. Install ReShade’s build with full add-on support using the game’s normal supported installation procedure.
2. Place Addons/CyGPUInspectorRS.addon64 next to the game’s ReShade installation, in its add-on search location.
3. Start the game and confirm in ReShade that the add-on loaded. It is ReShade that loads it.
4. Open the standalone, refresh Connections with F5 and select Connect for the intended process/device.
5. Choose a [tracking level](doc:capture), then wait for complete frames and delayed timing results.

Several sessions can be listed. Verify the executable, process ID, API and adapter instead of choosing by position. A stopped session can leave its last frame visible; check the status strip before expecting live controls to work.

## Updating safely {#updating-safely}

For installed and autonomous portable copies, use **Help > Check for updates** or **Help > Open update window**. The local `_cyinstall/` engine selects and verifies the release. Opening the window keeps the application running; accepting an update requests normal closure. Save your work and export or clear active modifications if closure is refused. CyInstaller relaunches the updated application when requested, and keeps one previous version for rollback. Startup confirmation follows successful initialization.

The portable ZIP keeps the original package layout: `App/`, `Addons/`, `TestWithoutAGame/`, `Unreal/` and notices. Keep its root `_cyinstall/` and `CyInstallerUpdate.exe`. Move the entire directory while closed. Settings/layout and Database, Games, Captures, Images, Mods, Automation and optional AssistantHistory remain under `App/`; updates and rollback preserve these individual locations without making the executable folder immutable. Two extracted copies and a managed installation have independent updater state.

The GitHub verification mode uses the configured public repository, HTTPS and SHA-256; it does not provide an Ed25519 or Authenticode signature. A modified payload is rejected. Online checks need Internet access; an error is not an up-to-date result. Use the offline setup or a complete verified portable ZIP if online access is unavailable.

For legacy 0.5.1-and-earlier portable archives, first extract the new archive into a separate directory. Back up and copy only the two settings/layout files and user-data directories from the old `App/`; keep the source until the new copy works. Do not overwrite the new engine or binaries. A local experimental Ed25519 installation cannot switch to GitHub mode by ordinary update: install into a fresh separate directory and copy user data with a backup instead. Existing managed configuration/data paths remain unchanged.

For Unreal, follow [the plugin guide](doc:unreal).

## Illustrations {#illustrations}

### Where the data goes {#figure-0}

ReShade loads the observer. The standalone owns analysis, files and permission decisions.

```diagram
{"type":"flow","title":"Where the data goes","nodes":[{"id":"game","label":"Game + ReShade","x":0,"y":0,"width":280},{"id":"transport","label":"Shared memory / pipes","x":300,"y":0,"width":280},{"id":"app","label":"Standalone analysis","x":600,"y":0,"width":280},{"id":"files","label":"Captures / profiles / mods","x":600,"y":160,"width":280},{"id":"ai","label":"AI provider / MCP agent","x":300,"y":160,"width":280}],"edges":[{"from":"game","to":"transport","label":"observations"},{"from":"transport","to":"app","label":"inspection"},{"from":"app","to":"files","label":"save"},{"from":"ai","to":"app","label":"permitted tools"}],"description":"The game is observed through ReShade. Shared memory and pipes carry records to the standalone, which saves analysis and mediates assistant requests."}
```
