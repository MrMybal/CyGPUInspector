# CyGPUInspector 0.5.3

[Français](VERSION.fr.md) · [README](README.md) · [Release](https://github.com/MrMybal/CyGPUInspector/releases/tag/v0.5.3)

**Alpha — experimental · Windows x64 · 28 November 2026.**

## Distributions

- [Offline Windows installer](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/CyGPUInspector-0.5.3-win-x64-setup.exe).
- [Complete autonomous portable ZIP](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/CyGPUInspector-0.5.3-win-x64-portable.zip).
- [Offline English/French manual](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/CyGPUInspector-Documentation-0.5.3.zip).
- [SHA-256 checksums](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/SHA256SUMS.txt).

## Changes

Packaging correction, 29 November 2026: the proposed installation folder is `CyGPUInspector`, with the same personal Programs parent and a custom-folder choice. Application binaries and version remain 0.5.3. Existing installations stay in their recorded folder; optional controlled uninstall/reinstall with preserved data is described in the installation guide.

CyInstaller 0.1.0 at `410d520` supplies installation and updates for both distributions. Help > Check for updates and Help > Open update window use the engine inside that copy’s `_cyinstall/`. The portable retains the App/Addons/TestWithoutAGame/Unreal layout, stays autonomous after moving the whole folder, and preserves its settings, database, profiles, captures, images, mods, automation backups and optional history under App/.

Updates use `signing.mode: github`: the configured public repository, HTTPS and SHA-256 integrity checks. No Ed25519 release signature or Authenticode signature is supplied. Save work before accepting an update. The app closes normally, restarts with `--cy-updated-from` when requested, confirms healthy startup and supports the engine’s one-version rollback.

The release also includes the IPC startup/reconnection fix, CyMCPSDK 0.7.5 (`35d2d4f`), CyUI 1.3.0 (`1e9ed1f`) and CyDoc 0.2.0 (`9837f81`). The bilingual manual keeps its 49 topics per language and existing addresses, with guided paths, clearer troubleshooting and accessible diagrams/graphs. The original 0.5.3 release built the native app, companion and add-ons and reused existing Unreal wrappers; the packaging correction reuses all of those compiled binaries.

## Upgrading

From 0.5.1 or earlier, extract the new portable into a separate directory and copy only user settings/data from the old App/ with a backup. Do not copy old binaries or updater state. A local experimental Ed25519 0.5.2 installation cannot adopt GitHub mode through a normal update: use a fresh separate installation and the copy-only data migration described in [the integration guide](Docs/CyInstaller.md). Preserve the original until the new copy works. Managed configuration/data locations remain unchanged.

## Limits and help

Windows x64 and supported D3D11/12 workflows only; no Linux, Vulkan or OpenGL application build. No frame replay, pixel history, shader stepping or original HLSL recovery. ReShade must be accepted by the game. Timings, reconstructed passes and AI interpretations depend on the available evidence. Online update checks require access to the public assets; offline reading and analysis do not.

See [troubleshooting](https://mrmybal.github.io/CyGPUInspector/manual/Documentation.html#/en/troubleshooting), [full limits](https://mrmybal.github.io/CyGPUInspector/manual/Documentation.html#/en/ref-limitations) and the [issue tracker](https://github.com/MrMybal/CyGPUInspector/issues). GitHub Pages remains a separate manual deployment; use the bundled/downloadable current reader.
