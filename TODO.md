# DAS TODO - overlay architecture, 2026-12-06 v1

All items are open unless explicitly marked complete. Correctness first:
compiler/assembler defects take precedence over architecture and features.
RAM is the primary optimization metric, execution speed a close second;
disk usage is secondary. Do not trade correctness for smaller images.

## P0 - Correctness and reproducible baseline

- [ ] Freeze the current source, compiler, linker and assembler revisions
  (including dirty-tree hashes), exact build flags, and host/native outputs.
  Preserve the existing GAS dialect, CLI, DXR/DOBJ formats and ABI semantics.
- [ ] Reconcile the historical v1877 nonbase oracle with the independently
  documented v144 policy changes; preserve the historical oracle.
- [ ] Re-run the independent opcode, directive, long-symbol, literal,
  assignment, relocation, private-file, optimizer and native bootstrap
  regressions in daimos-testkit. Fix discovered compiler/assembler bugs
  before architectural work. In particular retain all 63 identifier
  characters, 62-character macro names, SET snapshots, forward EQU chains,
  source-order IFDEF, RH18/LH18 range checks and WORD36 semantics.
- [ ] Reproduce the /TEMP creation failure from the earlier guest acceptance
  on the current system; determine mount/write-service cause if still present.
  Do not assume it persists or relax the guest test.
- [ ] Measure linked text/data/BSS, stack high-water, parser arena, file
  buffers, allocator overhead, physical allocation and scratch I/O.
  Dec 6 baseline DAS1/DAS2 process sizes: 18196/15842 words including
  1024-word stack; DAS1 exceeds 16K by 1812. Static maps measured;
  actual stack/physical peak and transactional EXEC staging remain open.

## P1 - One native DAS image with overlays (architectural decision)

- [ ] Replace the native launcher -> DAS1 -> DAS2 EXEC chain with one
  DAS process, one persistent assembly context and one bounded overlay
  window. No resident helper process, secondary full VM or phase EXEC.
  Distinguish a single program phase from a single source pass: preserve
  proven layout/resolution/emission passes initially, replaying scratch
  records as needed. Investigate true single-source-pass fixups only after
  equivalence is established; do not silently change forward-reference or
  optimization semantics.
- [ ] Enforce a hard peak of 16384 36-bit words (040000 octal) for DAS's
  attributed physical RAM, including initial load, all transitions, code,
  constants, BSS, heap/arena, reserved stack, overlay window, relocation
  and staging buffers, per-process loader/runtime state and allocation
  rounding. Report kernel I/O buffers and attributable transient allocations
  separately and include DAS-specific additional allocations in the peak.
  Baseline system-wide kernel RAM is not the DAS program budget.
  Count allocated capacity, not only live bytes; no paging or swap trick
  may be used to pass the resident gate. Run on a system with sufficient
  RAM for DAIMOS itself; 16K is the assembler budget, not the whole machine.
- [ ] Audit the existing DAIMOS overlay design and linker capabilities
  (DAIMOS/design/user-overlay-shared-text-experiments-20261012-v1.md).
  The document is a plan, not evidence of working overlays. Use a minimal
  user-space overlay mechanism if the target permits it; add generic
  loader/linker support only where necessary. Do not enlarge KCORE merely
  to accommodate DAS. Do not change ordinary EXEC semantics.
- [x] Restore and build the non-installable single-image native reference;
  verify DXR/DOBJ/WORD36 output against the frozen phase pair with mocked
  monitor I/O. 26/26 cells pass, image+BSS+stack 23142 words. No 16K claim.
- [x] Produce static map-based region and reference graph plus BSS inventory.
  Single image: 274 named regions, 919 reference edges, layout closure
  14979 words, emission 12067, shared closure 7992. A complete-layout
  overlay is too large even before resident orchestration and loader.
  See pdp10-doc/TOOLCHAIN/DAS-SINGLE-IMAGE-OVERLAY-ANALYSIS-20261206-V1.MD.
- [ ] Complete indirect-call/return and runtime data-lifetime audit for das.c
  and its runtime. Keep startup, syscall veneers, bounded file I/O,
  overlay dispatcher/error handling, persistent context and return path
  resident. Group cold routines by measured lifetime, not source-file size.
- [x] Compile and independently link resident and layout/prepare/emit/
  finish modules with shared state. 26/26 host-mock differential cells
  byte-identical to frozen native phases and direct reference.
  Stage TEXT 1776/14098/1903/11643/1559. Strict packer rejects layout:
  2322 words above 11776 window, rounded static resident already 16384.
  See pdp10-doc/TOOLCHAIN/DAS-STAGE-PARTITION-20261206-V1.MD.
- [x] Cold macro/iterator/repetition cut, typed request blocks, resident
  reader callbacks and bounded child restore. Five TEXT overlays
  11292/1903/11280/9068/6390 fit 11424 window. Seven CPU fault/return
  cases pass, including full-window child and fatal parent restore.
- [x] Build first complete experimental DAS/DOVL01 pair with strict
  static packer and exact manifest relink: make native-overlay-bundle-v2.
  Clean DAIMOS 5ddb81d3 real guest 5/5 assemblies and 5/5 independent
  word comparisons pass; 26/26 host-mock cells pass.
  See pdp10-doc/TOOLCHAIN/DAS-OVERLAY-ASSEMBLER-20261206-V2.MD.
- [x] V3 cold SET/EQU and SET-aware literal cut, 10512-word window.
  Strict 15360-word user gate (V2 rejected). Real MM and instruction-
  boundary observation on clean 5ddb81d3 disk-backed /WORK: seven
  assemblies and word comparisons pass; 15688 direct owned peak,
  696 budget remainder, observed stack 753/1024. 34 host cells pass.
  See pdp10-doc/TOOLCHAIN/DAS-OVERLAY-PHYSICAL-20261206-V3.MD.
- [x] V4 configurable provider-independent scratch selection in the
  experimental single-process native DAS: -T directory, DAS_SCRATCH,
  then /SCRATCH. The setup overlay reads counted SIXBIT envp and
  constructs a short private stem with the native process slot.
  File kinds are stored as values, not evictable overlay pointers.
  Scratch paths are independent of output. No MKDIR, mount-provider
  filter or mandatory disk/drum dependency. Missing/unusable paths
  fail; no silent fallback. Host explicit -T/ENV support uses exclusive
  mkstemp; unconfigured host cross-tool behavior remains unchanged.
  The legacy native phase pair is unchanged. V4 15K static gate passes.
- [ ] Qualify V4 scratch on read-only TSFS-root with independent writable
  flat DTFS media (TAPE_AUX=none, TAPE_TMPFS=0), and actual concurrent
  native jobs, failure cleanup and backing lifetime. Existing files are
  refused; native OPEN has no atomic exclusive-create flag, so the
  process-slot naming scheme is not an adversarial race guarantee.
  No separate MEMFS policy or tests: user decision, 2026-12-06,
  MEMFS is outside the minimum-memory target (96K+ configuration).
  Do not add a filesystem-specific restriction to DAS.
- [ ] Investigate bounded in-process work storage for smaller assemblies
  without external spill, compact symbols and rereading immutable input.
  This cannot imply unlimited source/symbol capacity under 16K.
  A read-only-only system still needs a writable output destination to
  persist an object. Do not add a writable TSFS-root dependency.
- [ ] Stress maximum include/macro/repetition depth, stack and failures;
  preserve supported limits. Measure actual overlay reload frequency,
  disk words and CPU/runtime against reference; reduce hot reload costs.
- [ ] Candidate overlays: source reader/expansion/layout; expression and
  instruction encoding; fixup/relocation and output finalization; optional
  optimizer; later dialect-specific syntax. Split further only if maps
  require it. Share hot parsing, expression, symbol and opcode primitives
  where this reduces measured total resident cost.
- [ ] Initial engineering budget in decimal words (not measured):
  resident text/rodata/runtime 4096; one overlay window 7168;
  persistent data/BSS/arena 3072; stack 1024; loading/rounding/reserve 1024.
  Total 16384. Rebalance using linker maps without changing the hard cap.
  Account for the 02000-word PDP-6 allocation granularity; reject actual
  rounded extents above 040000. No simultaneous second overlay window.
- [x] Implement the fixed-address DOVL01 manifest and host packer;
  verify actual resident extent, overlay lengths/entries, exact relink
  and corruption checks. Loader and packer qualification documented in
  pdp10-doc/TOOLCHAIN/DAS-OVERLAY-LOADER-20261206-V1.MD.
- [ ] Complete production backing-lifetime qualification: immutable image identity,
  fixed logical window, overlay ID, size, entry bounds, relocation data,
  integrity checks and backing lifetime. Reject malformed, truncated or
  wrong-version overlays. Keep ordinary DXR and DOBJ compatible.
- [x] Implement standalone resident dispatcher, safe return/busy guard
  and streamed overlay loader; actual KCC/SIMH and clean DAIMOS guest
  tests pass, including full 7168-word window. Loader TEXT 429 words.
- [x] Integrate resident dispatch/return and bounded child restore into
  experimental DAS. Live parent return PCs are suspended until verified
  restoration; callback code and mutable data remain resident.
- [ ] Complete dynamic liveness, backing-lifetime and transition tests.
  No pointer into evicted text/data may be dereferenced. Preemption,
  blocking I/O, compaction and swap must resume correctly.
- [x] Stream replacement payloads directly into the reserved window and
  validate before publishing the new entry. Host/CPU corruption and
  partial-read controls pass.
- [ ] Qualify production replacement overlays within the physical budget. Do not
  allocate a complete staging image; validate before replacement where
  possible, terminate safely on any failed destructive load, never
  execute partially loaded code. Maintain backing identity across
  rename/unlink and handle I/O errors, short reads and cleanup.
- [ ] Repeat guest qualification on current DAIMOS; previous dirty
  build blocked by DSH image-size gate (036571 exceeds 036000).
  Clean 5ddb81d3 overlay guest and /TEMP tests now pass. Do not relax
  the gate.
- [ ] Extend the existing testkit size/EXEC peak checks with independent
  map/manifest verification, initial-load and overlay-switch physical
  traces, adversarial preemption, nested transitions, maximum stack,
  malformed overlay and low-memory/IO failure cases. Keep old phase
  ceilings (034000/031000) for the historical build until retired.
- [ ] Acceptance: native GAS output and diagnostics equivalent to the
  frozen reference; both DXR and DOBJ paths pass; no transition exceeds
  040000 words. Record switch count, loaded words, scratch I/O, CPU
  instructions/time and runtime against the baseline. Avoid loading an
  overlay for every source statement. Optimize batching and locality.
- [ ] Only after acceptance, remove the native DAS1/DAS2 installation
  and private EXEC launch markers. Retire DASIR3 as an inter-program
  protocol; retain/revise versioned internal spill records if useful.
  Native phase-pipe work is superseded, not a new task. Keep host
  compatibility while GCC/KCC callers and tests still require it.

## P2 - Compact shared assembler core

- [ ] Preserve the bounded disk-backed symbol/cache, macro/literal and
  relocation stores. Study MIDAS compact records/overlay lifetimes,
  MACRO-10 packed opcode tables and FAIL fixup chains. Do not import
  historical code without checking its license.
- [ ] Measure packing 63 ASCII characters into 13 five-character 7-bit
  words instead of 16 four-character slots in private symbol records
  (19 -> 16 words including 3 metadata words). Preserve exact spelling,
  comparisons, hashing and all boundary checks. Evaluate compact short
  names with exact long-name fallback; no six-character truncation.
- [ ] Minimize duplicate directive/operand decoding, tables, stack frames,
  line buffers, diagnostics and runtime routines. Use lifetime-based
  arena reuse; measure actual linked PDP-6 words, not C source length.
- [ ] Evaluate one-source-pass forward fixup lists, deferred expressions
  and scratch-locality improvements against baseline. Preserve section
  layout, literal allocation, relocation, mutable SET values and safe
  optimizer spans. Reject experiments only after checking whether the
  underlying algorithm or its implementation is at fault.
- [ ] Move the existing optimizer into an optional overlay if its
  measured working set permits. Native -F must not become an active
  option until native equivalence and RAM gates pass. Keep opt-out and
  compare target semantics (flags, skip paths, memory and relocation).

## P3 - Exact CPU coverage independent of syntax

- [ ] Build an independent ISA/encoding oracle from hardware manuals and
  historical assemblers: PDP-6, KA10, KI10, KL10 (including extended
  addressing), KS10. Separate machine instruction availability, optional
  hardware, privilege/OS policy, mnemonic aliases and pseudo-ops.
- [ ] Preserve -B/-K historical DAIMOS integer-profile behavior; do not
  label it as a complete PDP-6 CPU profile. Introduce explicit CPU
  selection only with a documented, tested interface.
- [ ] Verify opcode, AC, I/X/Y fields, I/O, JRST subfunctions, floating
  point, byte operations, EXTEND descriptors and legal addressing modes.
  Test positive and negative forms in instructions and literals.
  Investigate ARG, OR and XHLLI aliases and EXTEND names from the
  comparison; do not confuse OS-specific macros with hardware opcodes.
- [ ] Measure table compression and algorithmic suffix decoding against
  exact numeric oracles. Keep the smaller proven implementation.
  Keep ADDR30, WORD36 and halfword relocation semantics distinct.
  Verify DAS/DLINK/DARC format compatibility before extending output.

## P4 - MACRO-10 and MIDAS dialects (after core/overlay acceptance)

- [ ] Define a shared semantic representation with dialect-specific
  lexing, radix, expression and expansion rules. Do not translate
  arbitrary source by textual substitution. Preserve GAS default,
  existing GCC/KCC invocations and source-order behavior.
- [ ] Establish MACRO-10 compatibility first (DEC/TENEX/TOPS-20), then
  MIDAS (PDP-6/ITS). Choose reference versions and explicitly enumerate
  supported constructs, divergences and unsupported OS-dependent forms.
- [ ] Implement dialect-specific numbers, assignments, labels, literals,
  macro argument/scoping rules, repeat/conditional constructs, section
  semantics, expression precedence and forward references. Support
  historical constructs only with actual source fixtures and reference
  output. Keep CPU selection independent of the selected syntax.
- [ ] Add host and native dialect regression matrices with independently
  assembled words, symbols, relocations and errors; use historical
  programs of increasing complexity. Only the selected dialect may
  require its frontend overlay in native RAM. Recheck 16K for each.
- [ ] Defer REL/UNV, OS-specific object conventions and complete historic
  OS builds until a concrete requirement exists. DXR/DOBJ remain the
  primary output. Do not claim full dialect compatibility prematurely.

## P5 - Native acceptance, bootstrap and documentation

- [ ] Run end-to-end DAS on DAIMOS: nested includes/macros, REPT/IRP/IRPC,
  all assignment and relocation paths, large source/objects, file
  collision and cleanup tests, stack and physical RAM instrumentation.
  Link and execute generated DXR; compare known output and failure cases.
- [ ] After native KCC two-generation build passes, stage DAS sources,
  DAIMOS headers and startup objects in a full 256K guest. Compile with
  native KCC, assemble with native DAS, link with native DLINK, install
  matching image/overlay set in the guest; rebuild from clean sources
  and compare assembly/object/DXR artifacts exactly. No host substitution
  for either native build. Preserve separate 16K assembler gate.
- [ ] Keep DAS.SIXMD the authoritative installed command manual.
  Validate with make manual-check; run MAN/HELP/completion checks.
  Update the user manual when behavior changes, not when merely planned.
  Document overlay/ISA/dialect design and measured results in pdp10-doc
  only after the relevant task is complete. Keep PROJECT-STATE.MD current.
- [ ] Record all test and benchmark artifacts under versioned names;
  tests for DAIMOS belong in daimos-testkit. Use TMPDIR, default HOME/tmp,
  and tools from PDP10_PREFIX. Do not install unaccepted builds.

## References

- pdp10-doc/TOOLCHAIN/PDP10-HISTORICAL-ASSEMBLER-COMPARISON-20261206-V1.MD
- pdp10-doc/TOOLS/DAS.MD (historical engineering reference)
- pdp10-doc/USER/SIXMD.MD
- pdp10-doc/TOOLCHAIN/DAS-LONG-IDENTIFIERS-20261201-V1.MD
- DAIMOS/design/user-overlay-shared-text-experiments-20261012-v1.md
- STATUS.md (measured historical baselines)
