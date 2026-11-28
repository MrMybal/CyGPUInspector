# Documentation toolchain

The human manual is authored in `manual/en/` and `manual/fr/`. Both editions are required; English is the original and default. Keep page IDs and explicit anchors identical across locales. `assets/` contains product-owned media and original license notices. `api/` contains reviewed neutral API declarations and their translations, imported with CyDoc's public API. No source-file index is distributed.

CyDoc 0.2.0 is pinned at revision `9837f815cdaa67e3206f68e15d04f4700f040dbf` in `vendor/ORIGIN.json`. Its archive was built from that checkout with `npm ci` and `npm pack`; it is not fetched from the npm registry. The image and graph modules are enabled. The graph explains an authored dependency example; static SVG diagrams require no module. No Three.js dependency is installed in this application toolchain.

From the repository root, with Node.js 22+:

```sh
npm --prefix .CyDocBuild ci
npm --prefix .CyDocBuild run check
node .CyDocBuild/check.mjs Documentation
npm --prefix .CyDocBuild test
```

The direct reader is `Documentation/Documentation.html`. Its local resources are in `Documentation/DocData/`; `Documentation/DocAI.md` is a separate agent sidecar. Neither this workspace nor its dependencies are distributed. Do not edit generated files. `check` also regenerates the export.

The manual retains its 49 topic IDs and existing explicit anchors. Root section paths group getting started, capture/inspection, shaders/mods, and assistance/automation; troubleshooting is directly available under Help. `parent` controls the tree and breadcrumb. Explicit `previous`/`next` metadata controls each learning path independently; an empty endpoint prevents a tutorial from jumping into an unrelated reference. Public API imports return to `api-overview`. Keep those destinations identical in both editions.

CyDoc 0.2.0 compiles section search offsets, step results/recovery links and diagram text alternatives. The custom bootstrap keeps the existing Nord default and `cygpuinspector-manual` reading-data namespace while bundling the public 0.2.0 viewer. Image and graph scripts load locally on demand. Do not introduce ESM-only browser scripts, remote resources or `fetch()` for file-origin assets.

For a future CyDoc upgrade, read the pinned package's `ai/README.md`, `UPDATE.md`, `INTEGRATION.md`, `AUTHORING.md` and public declarations. Build an archive from the verified commit, update `package.json`/lockfile and all CyDoc provenance copies, then regenerate. `vendor/ORIGIN.json` names and hashes the archive; the build also checks the installed package version. Preserve routes and compare both editions before updating translation revisions.

An English body edit requires review of the French counterpart. Set `revision` on the English page and `sourceRevision` on the French page to the first 12 hexadecimal characters of SHA-256 of the English body (after its frontmatter, with LF line endings). The build checks this pair so an unnoticed English edit cannot publish a stale translation. Metadata-only descriptions/titles must also be translated and reviewed.

CMake invokes `build.mjs --output bin/<configuration>/Documentation`. The release packager regenerates this output and verifies every delivered file and source hash in both the staged tree and ZIP. It does not package authoring inputs or internal reports.

The Pages workflow calls `node website/build.mjs` with the same compiler. It publishes the
complete showcase in `build/showcase/site/` and the full reader under `manual/`.
The root `Documentation.html` alias and old root manual fragments remain compatible.
Only the final public site is uploaded; offline application exports keep their existing layout.

The standalone hosted-reader export remains available for development checks:

```sh
npm --prefix .CyDocBuild run build:pages
npm --prefix .CyDocBuild run check:export
```

Those standalone commands generate `.CyDocBuild/internal/pages/site/`; that directory is not
the Pages deployment input. For the complete deployed site, use `node website/build.mjs`
and `node website/verify.mjs`. Deployment requires an explicit manual `workflow_dispatch`; pushes and local builds do not deploy.
Do not dispatch it when GitHub Actions execution is not authorized. The current release bundles
the updated offline manual even when Pages remains on its previous deployment.

`internal/` is ignored by Git and outside content roots. Keep private notes, previous outputs, upstream checkouts, screenshots and test results there. Native entry-point diagnostics: `python .CyDocBuild/tests/native.py --documentation-dir Documentation --output .CyDocBuild/internal/native-<unique-name>`. This uses the existing application binary in `bin/Release` with the current export, in an isolated directory and without browser launch. Packaging regression checks: `python -m unittest discover -s Tests -p test_package_release.py`.
