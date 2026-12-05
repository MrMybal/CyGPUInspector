# Changelog

## [0.5.4] - 2026-12-05
<!-- cyinstaller: severity=recommended -->

- Integrate CyMCPSDK 0.8.0 with categorized discovery and native paginated result grep.
- Enable embedded Code Mode and the on-demand documentation index by default, with explicit opt-outs.
- Ship the verified CyInstaller 0.1.1 engine already used by the preceding release.
- Add optional embedded Code Mode, lazy documentation resources and application-owned CyInsight sessions.
- Preserve legacy full discovery with mcp-full, policies and cancellation; connect Claude through native MCP.
- Validate the portable integration on Windows, Linux and Android and the application over HTTP and stdio.

## [0.5.3] - 2026-11-28
<!-- cyinstaller: severity=recommended -->

- Ship Windows x64 offline setup and autonomous portable distributions using CyInstaller 0.1.0 (410d520).
- Correct the default installation folder to CyGPUInspector while retaining custom destinations and existing installed locations; repack without changing the 0.5.3 application binaries.
- Verify updates through the configured GitHub repository, HTTPS and SHA-256 without a signing key.
- Keep portable settings and data under App/, with independent updates, relocation, startup confirmation and rollback.
- Preserve managed installation paths, graceful document saving and the updated-from relaunch argument.
- Update CyUI to 1.3.0, CyMCPSDK to 0.7.5 and CyDoc to 0.2.0 with complete English/French guided documentation.

## [0.5.2] - 2026-11-26
<!-- cyinstaller: severity=recommended -->

- Fix the IPC startup/reconnection race while respecting connection deadlines.
- Integrate CyInstaller startup confirmation, update commands and graceful shutdown.
- Preserve portable operation and store managed-installation data outside program files.
- Build CyMCPSDK 0.7.5 at revision 35d2d4f with public local MCP discovery.

## [0.5.1] - 2026-11-26
<!-- cyinstaller: severity=optional -->

- Configurable local MCP access profiles and the existing GPU inspection tools.
