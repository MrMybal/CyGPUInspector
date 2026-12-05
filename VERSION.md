# CyGPUInspector 0.5.4

[Français](VERSION.fr.md) · [README](README.md) · [Release](https://github.com/MrMybal/CyGPUInspector/releases/tag/v0.5.4)

**Alpha — experimental · Windows x64 · 5 December 2026.**

## Downloads

- [Offline Windows installer](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/CyGPUInspector-0.5.4-win-x64-setup.exe).
- [Complete autonomous portable ZIP](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/CyGPUInspector-0.5.4-win-x64-portable.zip).
- [Offline English/French manual](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/CyGPUInspector-Documentation-0.5.4.zip).
- [SHA-256 checksums](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/SHA256SUMS.txt).

## Changes

CyMCPSDK 0.8.0 supplies categorized discovery of all 111 operations, native paginated grep over retained results, embedded QuickJS orchestration and a documentation index. Code Mode and the index are enabled by default. The guide and full CyDoc manual are read only on demand; the local manual follows a relocated portable copy. Policies, schemas, cancellation and ownership remain enforced for each API inside a script. `mcp-full` preserves the old stdio catalogue.

`MCP/config.json` beside the executable controls the defaults. `code_mode:false` disables execution and `documentation.enabled:false` disables the index. `CYGI_MCP_CONFIG` selects another file; `CYGI_MCP_CODE_MODE=0` overrides execution. No Node.js or helper process runs JavaScript. CyInsight remains opt-in and records static metadata only.

Native binaries and the bilingual manual are built locally. The package retains the official CyInstaller 0.1.1 engine used by the preceding release. Existing Unreal 5.3/5.8 wrappers are included with the newly compiled capture add-on. Publication uses no GitHub Actions or workflows.

## Updating

The complete portable and offline installer preserve declared settings/data and application identity. From a GitHub-mode 0.5.3 installation, use Help > Check for updates or its updater. Save work before applying. Verification remains HTTPS plus SHA-256 in GitHub mode; no new signing authority or data locations are introduced. Earlier legacy/experimental signed installations retain the migration rules in [the integration guide](Docs/CyInstaller.md).

## Limits

The application remains Windows/ReShade/DirectX only. Its SDK integration boundary is tested on Linux and Android; the GUI is not ported. Reconstructed HLSL/pass names remain hypotheses, and original shader source is not recovered. Tests use synthetic GPU sessions and a local AI API; external Codex/Claude accounts are not exercised.
