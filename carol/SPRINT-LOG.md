# SPRINT-LOG

## Sprint 14: Contract Corrections After the JUCE-Free Cutover ✅

**Date:** 2026-12-23
**Duration:** Not measured.

ARCHITECT sent `/contract` three times after Sprint 13. This sprint corrects the violations that those reads found.

### Agents Participated
- CONDUCTOR: read the sprint diffs of `stamp` and `jam`, `cast/spell.md`, `Source/manual.css` and the generated files against CONTRACT, validated each Engineer return, ran the suite, and wrote this log.
- Engineer (haiku): made the corrections.
- Instrumentalist (`caroline`): the Debug builds.

### Files Modified (8 total)
- `Source/Main.cpp:14,74-77,85,208,225-228` — `getPageType` is the one conversion of a `map::PageType` value to an `Identifier`. It replaces repeated copies (SSOT).
- `Source/Main.cpp:212`, `Source/ManualPages.cpp:37`, `Source/ManualContents.cpp:155-156` — `jam::MarkdownDocument::isHeading` replaces a local type test (framework API).
- `Source/manual.css` — 25 rows are deleted, because no code of `stamp` reads them (MANIFESTO L, YAGNI): the dark palette, unused colours, and the metrics of the scroll bar, the caret, the status bar and the pane. The file has 1639 lines.
- `cast/spell.md:34` — the description of `ProjectInfo.h` no longer names a source commit, because the file holds none. `cast` set the column width again.
- `test/cases.ts:105,215-220` — `flowStepCount`, `stepLines` and `step` are descriptive names.
- `test/lanes.ts:493,512` — `applyOperator` is now `setContentState`, because it takes no callable (NAMES.md Verb Contract).
- `jam/jam_graphics/svg/jam_Svg.cpp:288,327,627-629,655` — `Codec::Ascii::isDigit`, `Colour::maxChannel` and `Colour::maxChannelFloat` replace local copies, and `percentMaximum` has one definition (framework API, SSOT).

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [x] No Auditor read these corrections. CONDUCTOR read each one against CONTRACT.

### Problems Solved
- **Violations that the Sprint 13 audit did not report.** Each correction names its clause in *Files Modified*.
- **Checks.** The Debug build has no error and no warning. The Debug suite gives 38 pass, 0 fail, 889 expects.

### State for Continuation
- `~/.local/bin/stamp` is still the signed Release of 2026-12-23 17:47. It holds neither the audit corrections of Sprint 13 nor the corrections of this sprint. No Release build ran after these corrections.
- `Source/manual.css` keeps `scrollBarThickness` and `--ScrollBar--thumbSizeRatio`: `jam_Viewport.cpp:332` and `jam_StyleSheet.cpp:1784` read them, although `stamp` shows no scroll bar.
- `caroline/Source/generated/` still holds the identifier `scale` until `cast` runs in `caroline`.
- The `jam` commit of this sprint also holds two status lines of `TODO-jam-clean-room-juce.md` from another session (`ggwp` Step 53, and the `end` and `eve` builds).
- The open items of Sprint 13 stay open: the Windows blocks, the two differences from the reference manual, and the doxygen XML.

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint 13: `stamp` Free from JUCE ✅

**Date:** 2026-12-23
**Duration:** one session

This sprint ran `PLAN-stamp-juce-free.md` (Steps 54.0 to 54.5). The plan is deleted. This is Step 54, Stage 10, of `jam/PLAN-jam-clean-room-juce.md`.

### Agents Participated
- CONDUCTOR: validated each Engineer return, filtered the audit, wrote the doxygen (ARCHITECT: *"not with housekeeper. YOU write it"*), ran the conformance suite, and wrote this log.
- Engineer (haiku): the suite, the tables, the sources, the `jam` corrections and the audit corrections.
- Auditor (opus): six slices, after ARCHITECT tested the signed Release.
- Instrumentalist (`caroline`): the Debug builds and the unsigned Release build.

### Files Modified (`stamp`)
- `Source/Main.cpp` — `Application` on `jam::ApplicationBase`; style trees as `jam::Properties`; one height limit for images and diagrams; a failure message for an invalid stylesheet, an unknown page size, and an output file that cannot be written.
- `Source/Manual.h`, `Source/ManualPages.cpp` — a margin box takes its font and colour from its page; CSS colour names and hex colours; the border lies inside the box; a failure message for an unknown colour or font.
- `Source/ManualContents.cpp` — `getPropertyText`; literal titles and headings; an index that sorts by code point.
- `Source/Help.{h,cpp}` — the help on `jam::TerminalPage`.
- `Source/page.css`; `Source/manual.css` (was `style.css`) — the name `style.css` belongs to the framework sheet of `jam_tui`.
- `project-info.md`, `cast/{spell.md,cmake.cast}`, `CMakeLists.txt`, `Source/generated/*` — the zero-JUCE tables and templates, with `saw` as the model. The plan table has 13 modules. `jam_tui` is the 14th, because `Help.cpp` uses it. `jamSvg` embeds the icons that `jam` paints.
- `test/{lanes,cases,run.test}.ts`, `test/fixture/` (new) — the Bun suite of 38 cases.
- `cast/.gitignore`, `.cache/ling/` — tool files. No agent of this sprint wrote them by hand.

### Files Modified (`jam`)
- `jam_graphics/svg/*`, `jam_graphics/geometry/jam_Path.{h,cpp}` — the SVG parse, the bounds with the stroke, and the merge of `jam_SvgDrawing.cpp` (deleted) into `jam_Svg.cpp`.
- `jam_gui_basics/widgets/jam_TextEditor.{h,cpp}`, `jam_gui_basics/filebrowser/jam_ImagePreviewComponent.{h,cpp}` — `paintPage` without a scroll view, with vector drawings and only the rows of its page.
- `jam_gui_basics/lookandfeel/jam_StyleSheet.{h,cpp}`, `jam_StylePainters.h`, `jam_web/css/jam_Css.{h,cpp}` — `hasColour`, hex colours in page styles, absolute CSS units.
- `jam_markdown_graphics/style/jam_StyleMarkdown.{h,cpp}`, `jam_markdown_graphics/graphics/jam_MarkdownGraphics.cpp` — the height limit `Id::maxHeight`.
- `jam_markdown/document/jam_MarkdownWriter.{h,cpp}`, `jam_MarkdownDocument.{h,cpp}`, `jam_core/text/{jam_String.{h,cpp},jam_Strings.cpp}` — `getEscapedText`, a public `getImages`, and the sort without case.
- `jam_mermaid_diagram/diagram/jam_Mermaid*` — one `addStrokedShape` overload in place of 28 copies.
- `jam_pdf/context/jam_PdfLowLevelGraphicsContext.cpp` — no paint operator for an empty path.
- `cast/*.md`, `generated/`, `modules.md` — `map::cssColours`, `map::cssLengths` and the identifiers.
- `PLAN-jam-clean-room-juce.md`, `TODO-jam-clean-room-juce.md` — the state of Step 54 and its gaps.
- `jam` commit `3b7e36728` (`jam` Sprint 223) already holds the first part of these changes. The other part is in the commit of this sprint. That commit also holds uncommitted work of another session, which this entry does not describe: `jam_graphics/{colour,contexts,fonts,images,native,placement}`, `jam_opentype`, `jam_vulkan`, `jam_gui_basics/{components,desktop,layout,windows}`, `jam_MessageOverlay.h` and rows of `modules.md`.
- `caroline/cast/identifiers.md` — the row `scale` is deleted, because `jam_graphics` owns `Id::scale`. No build of `caroline` ran.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [x] Audit: all findings are resolved, except one that a read refutes (slice 4, finding 2: the help text cannot come from the pristine binary, because that binary prints 0 bytes). No Auditor read the corrections. CONDUCTOR read them against CONTRACT.

### Problems Solved
- **JUCE is gone from `stamp`.** Each source includes `<jam.h>` only, and no table, template or generated build file names JUCE.
- **No reference PDF exists.** The pristine binary stops with `HashMap::at: absent key` on every PDF input that the sprint gave it, and three more local builds do the same. Thus the suite checks facts of each PDF: page size, text at its position, colours, images, and two equal runs. No comparison of speed is possible.
- **Style values had no effect.** `Css` stores a property key with `Identifier::toType`, and `stamp` read the bare identifier.
- **Defects in the manual of JRENG! Filter Strip.** The plots lost their curves, the cover used more than one page, an image covered the header line, and each page had invalid paint operators. All are correct now.
- **Silent failures.** An absent or invalid stylesheet and a failed write now give a message and exit code 1.
- **Checks on the audited code.** The Debug and the unsigned Release builds have no error and no warning. The suite gives 38 pass, 0 fail on both. The 19 pages of the manual have the same content as the PDF from before the audit.

### State for Continuation
- `~/.local/bin/stamp` is the signed Release of 2026-12-23 17:47. It passed the 24 cases of that time and does not hold the audit corrections. `cast cast/spell.md` signs, installs and publishes a new one, on ARCHITECT's word. Then run the suite with `STAMP_BINARY=~/.local/bin/stamp`.
- Run the Debug suite with `STAMP_BINARY=Builds/Debug/stamp STAMP_STRIP_DEBUG_BANNER=1 bun test`.
- The Windows blocks are complete by a read only. No build of this sprint compiled them.
- Two differences from the reference manual remain: a wrapped list line starts under the bullet, and the heading "5 Functions" is alone on page 11.
- The doxygen XML was not generated again.
- Two older entries are closed: the canary line of Sprint 9, and the `juce_Identifier.cpp` assertion of Sprint 1.

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint 12: Replace `juce_add_binary_data` With `cast --binary` ✅

**Date:** 2026-12-12
**Duration:** 00:15 (`jam/carol/SPRINT-LOG.md` Sprint 210 is the primary record)

### Agents Participated
- CONDUCTOR: planned and validated `cast/cmake.cast` cutover from `juce_add_binary_data` to `cast --binary`, validated `@Auditor` Slice 3 findings, verified post-audit Release build via Instrumentalist, and logged Sprint 12.
- Engineer (`claude` headless worker, `haiku`): updated `cast/cmake.cast:140-151` to invoke `cast --binary` with `JUCE_TARGET_HAS_BINARY_DATA=1` and both `BinaryData.cpp` and `BinaryData.h` listed as outputs/sources.
- Auditor (`claude` headless worker, `opus`): audited `cast/cmake.cast` cutover (Slice 3).
- Instrumentalist (`caroline`): ran post-audit Release verification build (`cast cast/spell.md --no-sign`, 57.3s, 0 errors, 0 warnings).

### Files Modified (1 total)
- `cast/cmake.cast:140-151` — replaced `juce_add_binary_data` with `cast --binary` custom command and `BinaryData` static library.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Removed `stamp`'s `juce_add_binary_data` (`juceaide`) dependency; verified clean Release build with 0 errors and 0 warnings.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

---

## Sprint 11: Update `stamp` for Detached `jam_web` `jam::Array<jam::Model>` ✅

**Date:** 2026-12-12
**Duration:** 00:05 (`jam/carol/SPRINT-LOG.md` Sprint 207 is the primary record)

### Agents Participated
- CONDUCTOR: updated `Main.cpp:204` from `juce::Array<jam::Model>` to `jam::Array<jam::Model>`, verified pre-audit and post-audit Release builds via Instrumentalist, and logged Sprint 11.
- Instrumentalist (`caroline`): ran `cast cast/spell.md --no-sign` (pre-audit 100.2s and 53.1s, post-audit 54.2s, 0 errors, 0 warnings).

### Files Modified (1 total)
- `Source/Main.cpp:204` — changed `sheetTrees` from `juce::Array<jam::Model>` to `jam::Array<jam::Model>` to match detached `jam::Css::getValueTree`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Kept `stamp` building cleanly after `jam_web` and `jam_document` detached from `juce_core`.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

---

## Sprint 10: Wire `jam_events` in `stamp` for Detached `jam_data_structures` ✅

**Date:** 2026-12-11
**Duration:** 00:10 (`jam/carol/SPRINT-LOG.md` Sprint 206 is the primary record)

### Agents Participated
- CONDUCTOR: planned and validated `jam_events` module wiring in `stamp/project-info.md`, verified pre-audit and post-audit Release builds via Instrumentalist, and logged Sprint 10.
- Engineer (`claude` headless worker): added `jam_events` row to `project-info.md` `## user module`.
- Instrumentalist (`caroline`): ran `cast cast/spell.md --no-sign` (pre-audit 76.4s, post-audit 57.5s, 0 errors, 0 warnings).

### Files Modified (2 total)
- `project-info.md:191` — added `jam_events` row to `## user module` right after `jam_core`.
- `CMakeLists.txt` — regenerated by `cast` with `juce_add_module(.../jam/jam_events)`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Enabled `stamp` to configure and build cleanly with `jam_core` (`dependencies:` empty) and `jam_data_structures` (`dependencies: jam_core jam_events`).

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

