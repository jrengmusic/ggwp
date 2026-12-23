# CLAUDE.md — ggwp

## Identity

- **Name:** ggwp — GlyphSheet Generation Workflow Protocol
- **Type:** Headless command-line tool, with no JUCE. Product name `ggwp`
- **Version:** 0.0.1 (`project-info.md`, `versionString`)
- **Stack:** C++17, JAM, CMake ≥ 3.25, Ninja
- **Modules:** the `## modules` rows of `project-info.md` (9). The help program also links the `## help modules` rows (5)
- **Root:** `/Users/jreng/Documents/Poems/dev/ggwp`
- **Sibling path:** JAM at `../jam`

## Current State

- **Last sprint:** Sprint 14 — Audit and Contract Sweep After the JUCE Cutover. Source: `carol/SPRINT-LOG.md`.
- **Active plan:** none.
- **Active ODE:** none.
- **Active debt:** none. `DEBT.md` does not exist in this project.

## Layer Order and Source

Include graph, verified from `Source/*.cpp` includes. Lower layers do not include higher layers.

| Layer | Files | Role |
|---|---|---|
| 0 (leaves) | `Manifest.{h,cpp}`, `Artwork.{h,cpp}` | Manifest document unit; artwork |
| 1 | `Sheet.{h,cpp}`, `Guides.{h,cpp}` | One-pass reconcile and SVG output; guide lines. Sheet uses Guides. Both use Manifest and Artwork |
| 2 | `Init.{h,cpp}`, `Extract.{h,cpp}` | `--init` creates the missing files and tables, then makes each sheet again; `--extract` font to sheet. Both use Manifest and Sheet. Extract also uses Artwork |
| 3 | `Build.{h,cpp}` | `--build` sheet to font, and the check of the written font; uses Manifest, Extract |
| 4 (entry) | `Main.cpp` | Option parsing; uses Build, Extract, Init |

- `Source/generated/` — generated. Do not edit.
- `Source/HELP.md` — help source text. The help program `help/HelpFrames.cpp` renders it at build time. `ggwp` embeds the frames.
- `Source/manifest.md` — the default manifest. `ggwp` embeds it.
- `test/` — the Bun suite: `lanes.ts`, `cases.ts`, `run.test.ts`, `fixture/`. It compares the files, the streams and the exit code of two binaries. `GGWP_BINARY` is the candidate. `GGWP_REFERENCE_BINARY` is the reference. The help cases compare the text of the guide with `Source/HELP.md`.

## Key Docs

| File | Purpose |
|---|---|
| `README.md` | User guide: the build chain |
| `project-info.md` | Project manifest. Source for the generated `CMakeLists.txt` |
| `cast/cmake.cast`, `cast/installer.cast`, `cast/source.cast`, `cast/spell.md`, `cast/signing.md`, `cast/identifiers.md`, `cast/text.md`, `cast/files.md`, `cast/banner.md` | CAST templates, the spell, and the data tables |
| `RELEASE.md` | Generated release notes |
| `carol/SPRINT-LOG.md` | Sprint history. Written by primaries on `log sprint` only |
| `SPEC.md`, `ARCHITECTURE.md` | Absent in this project |

## Doxygen

Project and active libraries only.

| Scope | Location |
|---|---|
| ggwp | `docs/xml/index.xml` |
| JAM | `../jam/docs/xml/index.xml` |

- Excluded: other frameworks and projects under `~/Documents/Poems/` (KANJUT, CIUM, cast, whatdbg, and others).
- No `Doxyfile` exists in this project. `docs/xml/Doxyfile.xml` is a dump from an earlier run. Regeneration commands are not recorded here.

## Build

- `CMakeLists.txt` is generated. Its header reads "DO NOT EDIT". Edit `project-info.md` and `cast/`, then run the spell.
- `cast cast/spell.md --debug` builds `Builds/Debug/ggwp`. `cast cast/spell.md --no-sign` builds `Builds/Release/ggwp` and does not install it.
- Apple builds use universal binaries (`x86_64;arm64`) and deployment target 11.0.
- Release on Apple runs the sign, pkg, notarize, and staple chain (`CAST_SIGN`, default ON). It needs the Developer ID certificates and the `notary` keychain profile.
- Only a signed Release build copies the binary to `~/.local/bin/ggwp`.
- Agents do not build. Build only when ARCHITECT asks.
- `compile_commands.json` exists at the root for tooling.
