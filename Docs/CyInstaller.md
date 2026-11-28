# CyInstaller integration

CyGPUInspector 0.5.3 uses the published Windows x64 CyInstaller 0.1.0 engine at revision `410d520f2f7298f61f8046b27d1e7ce0f338a37a`. `.cyinstaller/UPSTREAM.json` pins the release archive and both executable hashes. The permanent application ID remains `mrmybal.cygpuinspector`, and the public distribution repository remains `MrMybal/CyGPUInspector`.

## Verification and transition

The application manifest explicitly selects `signing.mode: github`. CyInstaller uses the configured repository, HTTPS and SHA-256. This mode has no Ed25519 release signature or Authenticode signature; generation uses no key. Never embed a GitHub token in the program. Private distribution repositories would require manual authenticated downloads; runtime discovery/downloads require publicly readable assets.

Published 0.5.1-and-earlier releases were legacy portable archives, without CyInstaller trust state. The unpublished local 0.5.2 experiment selected Ed25519. A signed/root installation must not be updated in place to GitHub mode: the engine refuses that downgrade. Keep it intact, install into a new empty directory, and copy configuration/data with an independent backup. Existing managed paths remain `%APPDATA%/Cyberalien/CyGPUInspector` and `%LOCALAPPDATA%/CyGPUInspector`.

## Portable layout and data

CyInstaller produces the complete `*-portable.zip`, its updater-only `*-portable-payload.zip`, a root `CyInstallerUpdate.exe`, `_cyinstall/portable.json`, relative receipts and the local CLI/UI. The program validates the marker, identity and path boundaries before using portable state; it never manufactures receipts. Move the entire closed copy, never just App/.

The application retains the established `App/` storage layout. `portable.preserve` names the two settings/layout files and each user-data directory individually: Database, Games, Captures, Images, Mods, Automation and AssistantHistory. It deliberately does not preserve all of App/, so binaries remain replaceable. CyInstaller’s reserved `UserData/config`, `data`, `cache`, `logs` paths remain local to the copy; application data uses the explicit preserved App paths instead of relocating older user files. Optional native assistant history becomes local to App/AssistantHistory in a managed portable; managed/development copies retain the existing Local AppData location.

For a legacy portable, extract the new archive separately, back up and copy only those settings/data paths, then launch it. For migration into a managed setup:

```powershell
python Tools/migrate_portable_data.py --source C:/Tools/CyGPUInspector/App --installation C:/Tools/CyGPUInspector-Managed --backup C:/Backups/CyGPUInspector-before-migration
```

The copy-only helper keeps the source and makes an independent backup; existing destination files win. Do not transfer executable or updater state. Normal uninstall, or `uninstall --clean --keep config,data --yes`, retains declared personal data. Independently located projects are outside the payload.

## Lifecycle

`Integration/InstallerService` is the single adapter for startup, confirmation, automatic/manual check and the update window. It invokes this installation/copy’s `_cyinstall/cyinstall.exe` and matching UI by argument arrays. There is no PATH fallback or application-side downloader. Manual checks omit `--auto`; automatic checks retain the engine’s interval and preferences. The last JSON result is parsed and errors remain errors. Codes 0/100/102 and the startup 103 rollback relay are handled.

Help > Check for updates, Help > Open update window, `--check-updates` and `--updates` use the adapter. Opening/dismissing the update window keeps the application usable. Accepted updates request normal closure; the app saves drafts/conversation, flushes background writers, and refuses closure when active changes still require export/clear. Relaunch accepts `--cy-updated-from`. Startup confirmation follows successful initialization/rendering, with one-version rollback managed by CyInstaller.

## Local packaging

Read the pinned CyInstaller integration/migration guide before changing the manifest. Download the official release archive and SHA256SUMS, verify its GitHub asset digest and checksum before execution, then use the extracted CLI/UI pair:

```powershell
python Tools/package_cyinstaller.py --engine PATH/TO/cyinstall.exe --engine-source PATH/TO/CyInstaller --plugin-builds PATH/TO/Unreal --dxc PATH/TO/DXC --output build/release-0.5.3
```

The script rejects engine hashes differing from UPSTREAM, requires explicit GitHub mode, checks source/changelog versions and creates a complete native staging payload with demos, Unreal wrappers, DXC, translations, notices and the full generated CyDoc reader. CyInstaller builds the setups, portable archives, update payload, engine, application manifest, update.json and SHA256SUMS. Publish all files from release/ together. User-facing download links target the complete portable archive, not its payload. Later compatible releases can use `--previous PATH/TO/update.json`; never use the unpublished Ed25519 document as the predecessor of this GitHub-mode chain.

Tests and release-control records stay under ignored build directories, outside the human manual and deliverables. Builds and publication are local; the documentation workflow is manual-only and is not dispatched by packaging or pushing.
