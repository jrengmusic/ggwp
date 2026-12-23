# SPRINT-LOG.md

**Project:** ggwp  
**Repository:** /Users/jreng/Documents/Poems/dev/ggwp  
**Started:** 2026-05-01

**Purpose:** Long-term context memory across sessions. Tracks completed work, debts paid, and debts deferred to the inter-sprint ledger (`DEBT.md`). Written by PRIMARY agents only when ARCHITECT explicitly requests.

---

## 📖 Notation Reference

**[N]** = Sprint Number (e.g., `1`, `2`, `3`...)

**Sprint:** A discrete unit of work completed by one or more agents, ending with ARCHITECT approval ("done", "good", "commit")

---

## ⚠️ CRITICAL RULES

**AGENTS BUILD CODE FOR ARCHITECT TO TEST**
- Agents build/modify code ONLY when ARCHITECT explicitly requests
- ARCHITECT tests and provides feedback
- Agents wait for ARCHITECT approval before proceeding

**AGENTS NEVER RUN GIT COMMANDS**
- Write code changes without running git commands
- Agent runs git ONLY when user explicitly requests
- Never autonomous git operations
- **When committing:** Always stage ALL changes with `git add -A` before commit
  - ❌ DON'T selectively stage files (agents forget/miss files)
  - ✅ DO `git add -A` to capture every modified file

**SPRINT-LOG WRITTEN BY PRIMARY AGENTS ONLY**
- **COUNSELOR** or **SURGEON** write to SPRINT-LOG
- Only when user explicitly says: `"log sprint"`
- No intermediate summary files
- No automatic logging after every task
- Latest sprint at top, keep last 5 entries

**NAMING RULE (CODE VOCABULARY)**
- All identifiers must obey project-specific naming conventions (see NAMES.md)
- Variable names: semantic + precise (not `temp`, `data`, `x`)
- Function names: verb-noun pattern (initRepository, detectCanonBranch)
- Struct fields: domain-specific terminology (not generic `value`, `item`, `entry`)
- Type names: PascalCase, clear intent (CanonBranchConfig, not BranchData)

**BEFORE CODING: ALWAYS SEARCH EXISTING PATTERNS**
- ❌ NEVER invent new states, enums, or utility functions without checking if they exist
- ✅ Always grep/search the codebase first for existing patterns
- ✅ Check types, constants, and error handling patterns before creating new ones
- **Methodology:** Read → Understand → Find SSOT → Use existing pattern

**TRUST THE LIBRARY, DON'T REINVENT**
- ❌ NEVER create custom helpers for things the library/framework already does
- ✅ Trust the library/framework - it's battle-tested

**FAIL-FAST RULE (CRITICAL)**
- ❌ NEVER silently ignore errors (no error suppression)
- ❌ NEVER use fallback values that mask failures
- ❌ NEVER return empty strings/zero values when operations fail
- ❌ NEVER use early returns
- ✅ ALWAYS check error returns explicitly
- ✅ ALWAYS return errors to caller or log + fail fast

**⚠️ NEVER REMOVE THESE RULES**
- Rules at top of SPRINT-LOG.md are immutable
- If rules need update: ADD new rules, don't erase old ones

---

## Quick Reference

### For Agents

**When user says:** `"log sprint"`

1. **Check:** Did I (PRIMARY agent) complete work this session?
2. **If YES:** Write sprint block to SPRINT-LOG.md (latest first)
3. **Include:** Files modified, changes made, alignment check, debts paid, debts deferred
4. **Hygiene:** After writing the SPRINT-LOG entry, drain paid debts from project-root `DEBT.md` via `carol debt clear <id>` for each ID under *Debts Paid*. Receipt first, then clean the books.

### For User

**Activate PRIMARY:**
```
"@CAROL.md COUNSELOR: Rock 'n Roll"
"@CAROL.md SURGEON: Rock 'n Roll"
```

**Log completed work:**
```
"log sprint"
```

**Invoke subagent:**
```
"@oracle analyze this"
"@engineer scaffold that"
"@auditor verify this"
```

**Available Agents:**
- **PRIMARY:** COUNSELOR (domain specific strategic analysis), SURGEON (surgical precision problem solving)
- **Subagents:** Pathfinder, Oracle, Engineer, Auditor, Machinist, Librarian

---

<!-- SPRINT HISTORY STARTS BELOW -->
<!-- Latest sprint at top, oldest at bottom -->
<!-- Keep last 5 sprints, rotate older to git history -->

## SPRINT HISTORY

## Sprint 14: Audit and Contract Sweep After the JUCE Cutover ✅

**Date:** 2026-12-23
**Duration:** not recorded

This sprint is the `/audit` of Sprint 13, then two `/contract` checks. The signed Release is installed.

### Agents Participated
- Primary: CONDUCTOR — filtered the audit claims by its own reads, validated each Engineer return, wrote the doxygen, ran the conformance suite, and wrote this log.
- Auditor (opus) — the audit of the Sprint 13 files in narrow slices.
- Engineer (haiku) — the audit fixes, the contract corrections, and the suite change.
- Instrumentalist (`caroline --mcp`) — the unsigned Release builds.

### Files Modified
- `Source/Sheet.cpp:69-78`, `:231-242` — the cell index and the passthrough use `jam::OpenTypeDocument::isGlyphGroup`. The sheet writer and the font build now use one test.
- `Source/HELP.md` — 18 corrections. The guide now says what the code does.
- `test/{lanes,cases,run.test}.ts` — the help cases take the text of the guide from `Source/HELP.md`. The exit code, stderr, the banner and the erase bytes still compare with the pristine binary.
- `project-info.md`, `cast/installer.cast`, `RELEASE.md`, `CMakeLists.txt`, `Source/generated/ProjectInfo.h` — `buildVersion` 0.0.1 and the corrected texts.
- `README.md`, `CLAUDE.md` — match the code and the suite.
- **`jam` repository** (commit `3e17f5217`, from the parallel session)
  - `jam_opentype/document/jam_OpenTypeDocument.{h,cpp}` — public `isGlyphGroup`.
  - `jam_gui_basics/windows/jam_ComponentPeer.{h,cpp}`, `jam_gui_basics/desktop/jam_Desktop.{h,cpp}` — one collection of the peer arguments, one CPU fallback factory, and no unused callback removal.
  - `jam_vulkan/engine/jam_VulkanGraphicsEngine.{h,cpp}`, `jam_vulkan/jam_vulkan.{h,mm}` — the failure path of Vulkan, the removed re-checks, and the frameworks that the module uses.
  - `jam_graphics/contexts/*`, `jam_graphics/native/*`, `jam_graphics/svg/jam_SvgFormat.cpp`, `jam_graphics/jam_graphics.h` — the vertical flip in the context constructor, and the namespace form of CODING.md.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [x] Audit: CONDUCTOR resolved each confirmed finding. The two `/contract` corrections came after the audit. No Auditor read them.

### Problems Solved
- **`--init` refused a sheet that the guide permits.** A top-level element with a codepoint id that is not a group stopped `--init` with "glyph group has no rect cell". It now passes through.
- **A window could freeze when Vulkan failed for one window.** The Metal layer of the other windows hid the CPU fallback. The engine now releases the graphics of all windows and asks for a repaint (`jam_VulkanGraphicsEngine.cpp`, `createContextForHandle`).
- **The guide did not match the code.** It now matches, and the suite keeps the printed text equal to its source.
- **Suite:** 51 pass, 0 fail on the installed signed `~/.local/bin/ggwp`.

### State for Continuation
- Windows is open (Step 53 of `jam/TODO-jam-clean-room-juce.md`). No build of this sprint compiled the Windows blocks.
- The window freeze fix has no runtime report. `end` and `eve` Debug compiled it on macOS.
- The suite does not check the colours and the table layout of the guide.
- `--init` with no value, or with a space in place of `=`, writes a file named `.md` and exits 0 (`Source/Init.cpp:73-76`). The case "init without value" expects this. A change waits for ARCHITECT's ruling.
- `ggwp` reverses each contour and does not test its direction (`jam_OpenTypeDocument.cpp`, `setContourReversal`). A change waits for ARCHITECT's ruling.

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint 13: ggwp Free from JUCE ✅

**Date:** 2026-12-23
**Duration:** not recorded

This sprint ran `PLAN-ggwp-juce-free.md` (Steps 53.0 to 53.7), except the signed Release. The plan is deleted. This is Step 53, Stage 10, of `jam/PLAN-jam-clean-room-juce.md`.

### Agents Participated
- Primary: CONDUCTOR — validated each Engineer return, filtered the audit, wrote the doxygen (ARCHITECT: *"not with housekeeper. YOU write it"*), ran the conformance suite, and wrote this log.
- Engineer (haiku) — the suite, the tables, the sources, the `jam` corrections, the audit fixes, and the speed fixes.
- Auditor (opus) — six slices after the code was complete.
- Instrumentalist (`caroline --mcp`) — Debug and unsigned Release builds, and the `scout` profiles.

### Files Modified
- `Source/{Artwork,Build,Extract,Guides,Init,Manifest,Sheet}.{h,cpp}`, `Source/Main.cpp` — `jam::Properties`, `jam::XmlDocument` and the `jam_graphics` types in place of the JUCE types. The headers and `Main.cpp` have new doxygen that gives the reasons.
- `Source/Sheet.cpp:69-94` — one index of the cell groups for each sheet, in place of one search for each cell.
- `help/HelpFrames.cpp` — the help program on `jam::ApplicationBase`.
- `project-info.md`, `cast/{spell.md,cmake.cast,source.cast}`, `CMakeLists.txt`, `Source/generated/*` — the zero-JUCE tables and templates, with `saw` as the model.
- `test/{lanes,cases,run.test}.ts`, `test/fixture/` (new) — the Bun suite. It runs each case on the candidate and on the pristine binary, and compares the files, the streams and the exit code.
- `CLAUDE.md`, `README.md` — the layer table, the requirements and the build lines.
- **`jam` repository**
  - `modules.md` and `jam_graphics/jam_graphics.h` — the `jam_graphics` row names `Cocoa`.
  - `jam_markdown/document/jam_ConfigDocument.{h,cpp}` — public `addHeading`, `addTable` and `addTableBorder`.
  - `jam_graphics/geometry/jam_Path.{h,cpp}` — the text form, the start point of a rectangle, the curve factor 0.55, and shapes with a size of zero.
  - `jam_graphics/fonts/jam_Typeface.{h,cpp}` — `getOutlineForGlyph` with an `AffineTransform`.
  - `jam_core/streams/jam_OutputStream.cpp`, `jam_graphics/svg/jam_SvgFormat.cpp` — linear cost.
  - `PLAN-jam-clean-room-juce.md`, `TODO-jam-clean-room-juce.md` — the state of Step 53 and its gaps.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [x] Audit: CONDUCTOR accepted and resolved all findings of the six slices. The speed fixes came after the audit. CONDUCTOR read them against CONTRACT. No Auditor read them.

### Problems Solved
- **JUCE is gone from `ggwp`.** Each source includes `<jam.h>` only, and no table, template or generated build file names JUCE.
- **No regression against the pristine binary.** The suite gives 51 pass, 0 fail on the Debug build and on the unsigned Release build. The pristine binary as the candidate also gives 51 pass.
- **The candidate is faster.** `scout`, median of 20 calls, pristine then candidate: all zones 1,514 and 756 ms, `init` 697 and 338, `extract` 497 and 195, `build` 220 and 141, `version` 81 and 64. The first candidate was 38% slower in `init`. The causes were the carriage return search in `OutputStream::writeText`, the token containers in `Svg::Format::pathToString`, and the group search in `Sheet.cpp`.
- **`--init` stopped with an exception.** `ggwp` had copies of `jam` functions that did not give each element its range. The functions are now public in `jam`, and `ggwp` calls them.
- **Outlines and path texts were different from the JUCE output.** The corrections are in `jam`, by the gap rule.

### State for Continuation
- G7 is open: `cast cast/spell.md` signs, installs and publishes the release, on ARCHITECT's word. Then G8: run the suite with `GGWP_BINARY=~/.local/bin/ggwp`.
- `~/.local/bin/ggwp` is still the JUCE binary. The rollback binary is `jam/cli-backup/ggwp`.
- ARCHITECT has not used the candidate yet (G5, runtime report).
- Run the Debug suite with `GGWP_BINARY=Builds/Debug/ggwp GGWP_STRIP_DEBUG_BANNER=1 bun test test/run.test.ts`.
- The Windows blocks are complete by a read only. No build of this sprint compiled them.
- The doxygen XML in `docs/` was not generated again. The project records no command for it.
- The documents and the code of `--extract` differ about the `## glyphs` rows. The plan kept the code. A change waits for ARCHITECT's ruling.
- `versionNumber` in `project-info.md` has no reader. The title of `RELEASE.md` is "ggwp v1.0" from `buildVersion`, and `gh.cmake` publishes `v0.0.1`.

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint 12: Replace `juce_add_binary_data` With `cast --binary` and Wire `jam_events` ✅

**Date:** 2026-12-12
**Duration:** 00:15 (`jam/carol/SPRINT-LOG.md` Sprint 210 is the primary record)

### Agents Participated
- CONDUCTOR: planned and validated `cast/cmake.cast` cutover from `juce_add_binary_data` to `cast --binary` and `jam_events` wiring, validated `@Auditor` Slice 3 findings, verified post-audit Release build via Instrumentalist, and logged Sprint 12.
- Engineer (`claude` headless worker, `haiku`): updated `cast/cmake.cast:205-216,271-281` for `HelpDocuments` and `BinaryData` via `cast --binary` and added `jam_events` to `project-info.md`.
- Auditor (`claude` headless worker, `opus`): audited `cast/cmake.cast` cutover (Slice 3).
- Instrumentalist (`caroline`): ran post-audit Release verification build (`cast cast/spell.md --no-sign`, 78.1s, 0 errors, 0 warnings).

### Files Modified (2 total)
- `cast/cmake.cast:205-216,271-281` — replaced both `juce_add_binary_data` calls (`HelpDocuments`, `BinaryData`) with `cast --binary`.
- `project-info.md:120,146` — added `jam_events` to `## user module` and `## program module`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Removed `ggwp`'s `juce_add_binary_data` (`juceaide`) dependency and wired `jam_events` for detached `jam_data_structures`; verified clean Release build with 0 errors and 0 warnings.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

---

## Sprint 11: Migrate `ggwp` From `juce::ValueTree` to `jam::Model` ✅

**Date:** 2026-12-11
**Duration:** 00:30 (`jam/carol/SPRINT-LOG.md` Sprint 202 is the primary record)

### Agents Participated
- CONDUCTOR: identified Sprint 201 `ValueTree` → `jam::Model` drift during `jam_core` canary verification, caught missing `jam::PropertyConvert::` qualification under Design by Contract Filter, verified Release build and byte-identical font output (`fonts/display/DisplayBook.ttf`) via Instrumentalist, and logged the sprint.
- Engineer (`claude` headless worker): migrated 8 source/header files from `juce::ValueTree` to `jam::Model` and `jam::PropertyConvert`.
- Instrumentalist (`caroline`): ran Release verification build (`cast cast/spell.md --no-sign`) and `ggwp` font build verification via `scout`.

### Files Modified (8 total)
- `Source/Build.cpp:12`, `Source/Extract.cpp:178-226`, `Source/Guides.h:31`, `Source/Guides.cpp:49-74`, `Source/Init.cpp:21,65`, `Source/Manifest.h:20,147`, `Source/Manifest.cpp:210-234`, `Source/Sheet.cpp:305-326` — replaced `const juce::ValueTree&` parameters and property reads with `const jam::Model&` and `jam::PropertyConvert`, removing `.toJuceIdentifier()` calls.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Fixed `ggwp` compilation against clean-room `jam::Model` (`ConfigDocument::getValueTree` returning `jam::Model`).
- Verified Release build (`cast cast/spell.md --no-sign`) exited 0 with 0 compiler errors/warnings.
- Verified `ggwp --build=fonts/display/display.md --weight=book` produced 100% byte-identical output to pre-migration `DisplayBook.ttf` (`SHA-256 270e6b54e8f50abea783a62b5751d5f8b368ec4cdb3a647f3abb4fc99b545363`, 114 glyphs, `0.01s` wall time).

### State for Continuation
- `ggwp` is ready to serve as Stage-1 CLI canary alongside `stamp`.

### Debts Paid
- None

### Debts Deferred
- None

---

## Sprint 10: Manifest Validation and Upper-Snake ValueTree Keys ✅

**Date:** 2026-11-25
**Duration:** 01:30

### Agents Participated
- COUNSELOR — root-cause tracing, plan update, step validation, audit filter, sprint log
- Pathfinder — history checks, ConfigDocument property-key discovery, `Manifest.h` doxygen pass
- Engineer — `ManifestValidator` / `ManifestDocument`, `Format::toType` property-key updates in `ggwp` and `jam_opentype`, `Init.cpp` audit fix, baseline verification
- Auditor — two sweeps on `ggwp` and `jam_opentype` changes (one Low finding resolved)

### Files Modified (6 total in ggwp; 1 in jam)
- `Source/Manifest.cpp:6-36, 130-137, 196-199, 232` — added file-scope `ManifestValidator` (removes theme-only `Id::metrics` rule) and `ManifestDocument::getValidated` (single parse-and-validate path via `protected` `jam::ConfigDocument::getDocument`); updated `getWeightSheetFile` to key `weight` with `jam::Format::toType (juce::Identifier { Extensions::svg })`.
- `Source/Manifest.h:16-17, 38-49, 114-123` — updated docstrings for `getWeightSheetFile`, `getDefaultManifest`, and `getValidatedManifest`.
- `Source/Init.cpp:6, 21, 65` — hoisted `svg` (`jam::Format::toType`) to file scope (resolving audit finding on duplicate local declarations).
- `Source/Extract.cpp:181, 224` — updated `metrics.getProperty` calls (`Id::baseline`, `Id::cellWidth`) to use `jam::Format::toType`.
- `Source/Guides.cpp:52` — updated `metrics.getProperty (Id::cellWidth)` to use `jam::Format::toType`.
- `Source/Sheet.cpp:306` — updated `metrics.getProperty (Id::cellWidth)` to use `jam::Format::toType`.
- `../jam/jam_opentype/document/jam_OpenTypeDocument.cpp:468-710` — updated all `ConfigDocument` ValueTree `getProperty`, `hasProperty`, and `setProperty` keys to use `Format::toType`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- `jam::ConfigValidator::getMetricsFailures` rejected `int` rows in `## metrics` of font manifests; `ManifestValidator` removes only that theme-specific rule while keeping every other `ConfigValidator` rule active.
- `jam::ConfigDocument::addProperty` stores ValueTree property keys in `UPPER_SNAKE_CASE` via `Format::toTag`, causing `ggwp` and `jam_opentype` to miss `svg` and metric/name properties; all lookups now pass `Format::toType`.
- Rebuilt `ggwp` produces byte-identical baseline fonts for all six `Display` and `Display Mono` weights.

### State for Continuation
- `Source/Init.cpp:6` (file-scope `svg` audit fix) and `Source/Manifest.h` (doxygen pass) were edited after the last `ggwp` build; rebuild `ggwp` if needed.
- Doxygen regeneration did not run (`Builds/Release` has no `doxygen` target).

### Debts Paid
- None

### Debts Deferred
- None

<!-- Actual sprint entries go here, written by PRIMARY agents -->

---

**End of SPRINT-LOG.md Template**

Copy this template to your project root as `SPRINT-LOG.md` and customize:
- Project name
- Repository URL/path
- Starting date
- Add project-specific rules to CRITICAL RULES section

Rock 'n Roll!  
**JRENG!**
