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

- [x] Replace the native launcher -> DAS1 -> DAS2 EXEC chain with one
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
- [ ] Separate optional filesystem qualification (excluded from SIMH/D6FS
  end acceptance by user): read-only TSFS-root with independent writable
  flat DTFS media (TAPE_AUX=none, TAPE_TMPFS=0). Existing files are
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
- [x] V5 iterative expansion: SIMH maximum include/macro/repetition
  depth, combined 8+8+8, eight iterators, 18 conditionals, controlled
  limit errors, ASCII7/SIXBIT reader resumption, scratch cleanup and
  concurrent native jobs pass. Preserve supported limits.
- [ ] Performance follow-up (not overlay acceptance): measure reload
  frequency, disk words and CPU/runtime; reduce hot reload costs.
- [ ] Candidate overlays: source reader/expansion/layout; expression and
  instruction encoding; fixup/relocation and output finalization; optional
  optimizer. Split further only if maps require it. Share hot parsing, expression, symbol and opcode primitives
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
- [x] Scoped end acceptance (SIMH/D6FS only): V5 48/48 plain stress,
  63/63 observed stress, 25/25 observed regression, 28/28 installed
  command probes. Seven actual target loader fault cases also pass.
  53 observed process exits: VM 15360, U-area 328, direct owned peak
  15688, max stack 778/1024, no bad observation. Combined maximum
  8 INCLUDE + 8 REPT + 8 macro levels passes exact word comparison.
  Source/manifest match verified; no TSFS/DTFS, MEMFS or non-SIMH
  qualification requested. See DAS-OVERLAY-ACCEPTANCE-20261206-V5.MD.
- [x] Make native publishes the verified DAS image and DOVL01 pair.
  DAIMOS D6FS boot packaging no longer installs DAS1/DAS2. The normal
  DAS command and installed bundle passed on clean 5ddb81d3.
  Host DAS/DAS2 and explicitly legacy native reference targets remain.
  Private EXEC markers are unused by the installed native build.
- [ ] Future maintenance: migrate historical phase-specific test
  runners and remove legacy native reference sources/targets after
  dependent historical tests no longer need them; retain host DAS2.
  General compaction/swap, arbitrary bundle mutation, low-memory
  startup/transient/shared attribution and exhaustive failure cleanup
  are separate unqualified cases, not claims of the scoped acceptance.
  Recheck the current DAIMOS tree after concurrent DSH work settles.

## P2 - Compact shared assembler core (historical findings)

Basis: both completed static historical comparisons, not measured historical
RAM or speed benchmarks. Retain the accepted V5 native SIMH/D6FS baseline:
2476 image + 11775 BSS + 1024 stack + 16 origin = 15291 logical words;
15360 allocated user words + 328 U-area = 15688 directly owned words.
V6 reuses layout/output storage and the protected overlay tail:
2476 image + 11479 BSS + 1024 stack + 16 origin = 14995 logical
words (-296 vs V5), still 15360 allocated user words and 15688 direct
owned words. V7 packs expansion headers, moves include work storage
into the protected tail and shares packed record buffers: 2476 image +
11201 BSS + 1024 stack + 16 origin = 14717 logical words (-278 vs V6,
-574 vs V5), allocated VM and directly owned peak unchanged.
V8 introduces streaming DOVL02: image 2483 + BSS 11201 + stack
1024 + origin 16 = 14724 logical words (+7 vs V7), physical unchanged.
V17 reaches the 14336-word user allocation boundary with the original
1024-word stack reservation and unchanged ABI. Observed direct peak
14664 (including 328 U-area), saving one full 1024-word allocation
block. The regular native build now enforces 14336 user words.
The broader 16K attributed physical peak audit remains open.
A smaller scratch file or TEXT section alone does not establish a
smaller allocation. V18 saves 474 logical words; V19 saves 176 more (13686 total).
The next 13K milestone needs another 374 words with the existing stack.

### P2.1 - Overlay working set and phase-live storage (RAM first)

- [x] V11 stack lifetime reduction: share packed literal append
  buffer after lookup, reuse SET token/result storage, shorten bounded
  snapshot name, resolve SET symbols in place. Local frames
  add_lit_text 132 -> 68, literal_canonicalize 95 -> 57,
  set_snapshot_lookup 17 -> 5. Window 10400 -> 10368.
  Logical extent 14617 (-32), directly owned peak 15688.
  63/63 observed stress, 21/21 observed regression; 36 observed
  exits, stress max 643, SETMIX/SETTEXT 673, FORWARD max 772.
  Exact final pair. See DAS-STACK-LIFETIME-20261206-V11.MD.
- [x] KCC dynamic-frame aggregate result ABI bug found by V12:
  fixed caller result slots and callee hidden argument addresses
  use AC14, not dynamic AC17. Eight pinned old negative controls,
  eight corrected optimized/unoptimized probes PASS in SIMH/D6FS.
  Corrected KCC source and byte-identical qualified host build selected for release.
  See KCC-VLA-AGGREGATE-RETURN-20261206-V1.MD.
- [x] P0 expression correctness blocker fixed in V12-V14: V10/V11 recursive parser
  overflows at eight parentheses. V12 bounded pending-stack parser
  passes 18/18 deep expression and 21/21 regular probes with fixed
  private KCC. Initial old-compiler V12 fails illegal UUO; fixed
  compiler is required, not a DAS workaround. Subsequent isolated
  candidate-v5 splits VLA allocation from fixed evaluation, uses
  native 9-bit scratch lanes, avoids an extra unpacked lookup
  symbol and directly evaluates immutable expression text.
  Build-v10 window 10528, layout 10151, cold 10133, emit 10512;
  logical 14777, physical direct peak 15688. Deep expressions
  18/18 and independent 86-value mixed arithmetic 2/2 pass;
  FORWARD observed 718 stack words; final regular regression 21/21,
  stress 63/63 PASS, 104/104 total, 46 observed exits.
  V12 candidate qualified. See DAS-EXPRESSION-PARSER-20261206-V12.MD.
  V14 is the selected standard build, requiring corrected KCC.
  Evidence: /home/theseus/tmp/das-stack-20261206-v1.tuIWyp.
  Preserve all source limits, relocation semantics, cleanup,
  single window, exact file checks and sequential overlay goals.
  No ABI/KCORE change.
- [x] V13 qualified isolated state compaction: 25 expansion frames
  175 -> 125 words, 64 bucket heads -> 32 packed halfword pairs,
  remove unused cache index and counters, reuse frame array for
  literal input after layout, fixed aggregate symbol copy.
  BSS -126, image -17, logical 14634, VM 15360, direct peak 15688.
  104/104 SIMH/D6FS, 46 exits, max stack 727, runtime growth 675.
  Preserve all 64 buckets and seven cache entries. Short-array
  alternative failed code size gate; no gate relaxation.
  See DAS-COMPACT-FRAMES-20261206-V13.MD.
- [x] V14 qualified isolated SIXBIT path / buffer lifetime reuse:
  eight include paths 208 -> 144, protected tail 273 incl record
  and include buffer, resident record removed, union +3,
  source/IR line reused for finish literal input. No extra
  scratch I/O or cold dispatch. Window +16 (10544), logical
  14588 (-46 vs V13), physical peak unchanged 15688. 114/114
  SIMH/D6FS, 51 exits, ordinary stack max 726, runtime growth 674.
  Startup env 0/4/8/12/16 max records all pass, stack high-water
  705/782/858/934/1010. See DAS-SIXBIT-PATH-LIFETIME-20261206-V14.MD.
- [x] V14 release selected with the corrected host KCC; clean
  rebuilt compiler and DAS/DOVL02 byte-identical to the qualified
  binaries. Native compiler bootstrap/KGEN qualification and
  wider ABI replay remain separate tasks; do not claim these
  from the scoped host compiler and DAS tests.
- [ ] Investigate per-image runtime-stack reserve plus validated
  actual startup size only if useful for a further allocation
  reduction. The original 14K milestone is already achieved
  by V17 without an ABI change. Fixed 768 total is unsuitable:
  V16 measured 1011 with maximum tested environment, V17
  passed the same functional startup probes with reserve 1024.
  V14 measured 674 runtime growth; investigate 704 only as a
  provisional runtime bound, not an accepted total stack size.
  Startup can use 336 measured words; theoretical RUN maximum
  762. Preserve all language and RUN/EXEC limits. Investigate
  versioned executable metadata, exact startup admission,
  persistent startup-base/VM-floor state, transactional RUN/EXEC
  failure, MonitorFS, swap/reload and resize. No global stack
  reduction, startup overwrite or repurposing valid DXR bits.
  SIMH/D6FS only. Lower priority now that V17 fits 14K.

- [x] V6 first lifetime reuse: overlay tail 208 words protected in
  layout and cold leaf, holds eight include paths; main path remains
  in job. The 64-word output queue reuses the 400-word expansion
  array after layout returns. Packer build and verify enforce the
  protected tail extent. BSS -296; no physical allocation reduction
  yet. SIMH/D6FS 63/63 stress, 28/28 installed regression, 28/28
  poison-variant regression, two overlap refusals. Fourteen
  observed exits, peak 15688, stack 778/1024. Final published pair
  matches tested bytes; host DAS unchanged. See
  DAS-LIFETIME-REUSE-20261206-V6.MD.
- [x] V7 packs seven bounded frame header fields into one word;
  400 -> 250 words for 25 frames, full-width scratch offsets.
  Moves 64-word include work buffer into 272-word protected tail.
  Word-aligned path indexing keeps layout below the tail limit.
  Shares 65-word repetition/IR record with 64-word literal/phase
  buffer (synchronous pack/write or read/unpack lifetimes), not
  with output. BSS -278. SIMH/D6FS 63/63 stress, 28/28 installed
  regression and 9/9 additional packed/mixed regression. 18
  observed exits, max stack 778 and direct peak 15688. Final pair
  byte-identical to candidate. See DAS-COMPACT-FRAMES-20261206-V7.MD.
- [x] V16 qualified: 19-word symbol spill/cache record with
  unsplit 36-bit value and packed metadata/valid bit; seven
  resident words saved. Native number parser compaction.
  Window 10504, logical 14541. 122/122 SIMH/D6FS; 29 observed
  exits in completed suites, peak 15688, max stack 1011.
  Initial observed parallel stress timed out; plain fresh-media
  retry 63/63. No claim of observed full stress peak.
- [x] V17 qualified and adopted as regular native build.
  Sequential keyword byte pointers, single-pass label length,
  compact native whitespace/alpha and case comparisons, remove
  repeated REPT/IRP classification. Image 2466, BSS 10830,
  window 10299, tail 273, stack 1024, origin 16 = 14336.
  Layout 10019, cold 9958, emit 10149; bundle 41672.
  126/126 SIMH/D6FS; ten observed regression exits all
  VM 14336 + U-area 328 = 14664, bad=0, max stack 727.
  Plain startup and stress pass; not observed for V17.
  Identical regression workloads execute 38057843 -> 35895566
  user instructions (-5.68% vs V16). Final exact rebuilt pair.
  Tightened build gate to 14336, V16 negative control rejected.
  No kernel/ABI or public format change. Host binary unchanged.
  See DAS-SYMBOL-LEXER-20261206-V17.MD.
  Evidence: /home/theseus/tmp/das-symbol-pack-20261206-v1.GZvFmn.
- [ ] Toolchain coordination: old installed host DAS/DAS2 can
  generate wrong SIXBIT padding after the terminating NUL.
  Already fixed in source at 8b6bd4c; V6/V7 native and rebuilt
  matched host pair agree. Use frozen current host pairs for
  new independent oracles. Shared prefix replacement requires
  coordination with ongoing GCC/DSH work, not an unreviewed install.
- [x] V8 DOVL02 sequential format: physical order setup(5), layout(0),
  prepare(1), emit(2), finish(3), optional cold(4). Inline checked
  records eliminate separate directory seeks; cursor skips contiguous
  positioning. All prior per-load record and payload checks retained,
  exact length checked at open. 63/63 stress, 21/21 installed regression,
  13/13 measured guest probes, eight loader fault tests and four packer
  negatives pass. Six paired workloads: seeks 442 -> 200, backwards
  218 -> 100, payload loads 218 unchanged, read calls 16702 and total
  bundle words read 2086965 unchanged. Peak 15688, max stack 778.
  Seven logical words added, no extra physical allocation. See
  DAS-OVERLAY-STREAM-20261206-V8.MD.
- [x] V9 fuses native macro preparation and materialization in cold
  operation 7 (old operation 8 retired). Depth and recursion checked
  before preparation, valid label and source-order behavior unchanged.
  Layout 10120 -> 10063, cold 10004 -> 10020, emit 10379 unchanged.
  Logical 14724 and direct peak 15688 unchanged. Six paired workloads:
  cold calls 94 -> 79, loads 218 -> 188, seeks 200 -> 170,
  reads 16702 -> 14209, words 2086965 -> 1781803.
  Both traced suites 13/13, V9 stress 63/63, stack max 777/1024
  in six observed exits. Final native pair exact, host unchanged.
  See DAS-MACRO-BATCH-20261206-V9.MD.
- [x] V10 prepares IRP/IRPC value records in one cold call;
  layout consumes the contiguous range with one header read per
  value, no per-value cold dispatch. Removes 3 frame words x 25.
  Layout 10015, cold 10001, emit 10379. BSS 11126, logical 14649,
  directly owned peak 15688, observed stack 775/1024.
  Six paired workloads: cold 79 -> 59, loads 188 -> 148,
  seeks 170 -> 130, reads 14209 -> 11009, words 1781803 -> 1376078.
  V10 13/13 trace, 63/63 stress, 11/11 edge cases; V9 edge 11/11.
  Exact final pair. See DAS-ITERATOR-BATCH-20261206-V10.MD.
- [ ] Reduce repeated iterator substitution (op 9), fuse capture/spec
  only where raw body/source ordering and name visibility are safe.
  Preparsed values are bounded disk records, not an extra RAM cache.
  Keep all limits, quotes, empty fields and error cleanup.
- [ ] Revisit symbol-free literal fast path: first experiment correctly
  uses absence of any name-start byte as sufficient condition for
  identity canonicalization, but emit 10406 exceeds window 10400 by
  six words. Preserve full canonicalizer when replacements can shrink
  output. No gate relaxation; compact implementation and target tests
  still required. Evidence in V9 experiment directory.
- [ ] Shrink window/tail plus resident code together: V9 layout
  10063+272=10335, cold 10020+272=10292, emit 10379. V10 still needs
  313 logical words for next 1K physical allocation step.
  Consider larger bounded direct read requests (currently <=128 words)
  after examining provider locking, mapped user ranges, short reads,
  latency and concurrency. Measure actual calls, not hypothetical
  tape motion. Preserve exact length, record, checksum and destructive
  failure checks. SIMH/D6FS only. Use frozen V9 and io-observer-v3.py;
  measure cold IDs, loads, seeks, reads, actual words and rounded RAM,
  plus maximum nesting and large input workloads.
- [ ] MIDAS X35/458: audit MACTAB initialization reuse, INITS moving
  table regions and PS1/PS2 sharing ASSEM1. Apply lifetime analysis to
  actual V5 resident storage, not merely the old phase executables.
  In particular the 400-word expansion frames and include paths are
  layout-only candidates for reuse by emission/finalization. Examine
  macro record buffers, symbol/literal caches, setup-only data and
  parser temporaries. Keep state needed across cold child transitions
  resident and preserve caller/return liveness. Never alias pending
  output with an input/phase-line buffer; previous corruption proves
  these lifetimes overlap. Prove nonoverlap and poison retired regions
  in SIMH tests before accepting a shared arena.
- [ ] Share parser, expression, directive and pass dispatch semantics
  where MIDAS's ASSEM1-style approach reduces the largest payload
  or persistent state. AS6's simpler pass/expression boundaries are
  an additional structural reference, not a native memory benchmark.
  Avoid importing AS6's fixed symbol array, linear symbol lookup,
  heap expression trees or fixed temporary filename.
- [ ] Measure layout/emit/cold overlay maxima together. V5 window
  10400, emit 10379, layout 10111, cold 10004; reductions in a
  non-largest overlay alone need not reduce RAM. Rebalance using
  linked maps, preserve one window and measure reloads. Reduce
  stack reservation only if maximum-depth and expression stress
  prove the new bound; never reduce supported limits to fit.
  Consider packing frame metadata/halfword fields only with
  proven range checks. Keep six-overlay V5 as the regression oracle.

### P2.2 - Compact symbols and hash/cache organization

- [ ] MIDAS X35/73 uses two words plus a packed metadata halfword
  (2.5 words/slot); later MIDAS 108/458 uses three words and
  open addressing, first-probe fast path, deleted slots and block
  shadowing. MACRO-10 SRCH/INSERT uses sorted two-word typical
  entries, extra cells for full values/relocation, and BLT shifts.
  FAIL uses five-word chained user entries with flags and reusable
  storage. Compare these representations with DAS's three metadata
  words + name. Preserve bounded spill-backed capacity, full 36-bit
  values, namespace/visibility, section and relocation semantics.
- [x] Evaluate fixed ASCII7 record and cache packing: three
  prototypes save 3 scratch words per symbol (19 -> 16) and
  28 resident cache words (140 -> 112), but grow largest
  overlay too much. V16 adopts shared 19-word record (133
  cache words), full value and metadata packing instead.
  Preserve experimental evidence; revisit ASCII7 only with
  a net RAM/time benefit, for example smaller native byte
  pointer code or different record organization.
- [ ] Study one-word short SIXBIT names with explicit exact
  long-name/ASCII7 fallback, variable-length name pools or split
  metadata/name storage. Measure actual name length distributions.
  Do not fold case, truncate names, conflate namespaces or accept
  hash-only equality. Variable records need checked offsets/indexes,
  updated chains and private-format versioning; ordinal references
  cannot silently become byte/word offsets. Keep host and native
  format boundaries and legacy host DASIR3 compatibility explicit.
- [ ] Evaluate packed halfword links/bucket heads, fast first-probe
  and direct-cache hits, variable cache associativity/size and
  reusable dead slots. V5 baseline 64 heads and seven modeled
  21-word cache entries. Compare bounded MIDAS-style probing,
  FAIL-style chaining and MACRO-style binary search in the
  actual scratch-backed workload. No whole-table BLT shift for
  every disk insertion or unbounded resident table. Check worst-case
  collisions, wrap, deletion, SET visibility, full values and
  capacity. Use counters for scratch seeks, words and comparisons.

### P2.3 - Literals and macro text (missing specific historical items)

- [x] V15 records the one/two-word literal image extent in the
  existing private header, and filters by length before reading
  and exactly comparing text. No extra scratch words/cache.
  Finish checks the stored extent against actual classification.
  Compact leading literal token scan. Layout 10270 -> 10260,
  emit 10525 -> 10358, bundle 42651 -> 42447. Logical 14588,
  direct physical peak 15688 unchanged. SIMH/D6FS 21/21
  regression, 63/63 stress, 4/4 targeted (V14 also 4/4).
  Per targeted assembly: seeks 3802 -> 2344, reads 3774 -> 2316,
  words 3960 -> 2416; DXR user instructions 6951655 -> 3271415.
  Exact final pair, unchanged host. See
  DAS-LITERAL-HEADER-20261206-V15.MD.
- [ ] Extend the literal-header optimization with stored image
  offsets and a bounded disk-backed index if justified by size.
  First fingerprint prototype grew the layout past its tail
  gate; length-only header was smaller. Scan is still quadratic.
  Preserve exact text, numeric/text identity, nested literals,
  SET snapshots, forward/section/relocation distinctions. Never
  accept hash-only identity or extra unbounded resident storage.
- [ ] MIDAS X35 macro compaction and FAIL's encoded argument
  references: evaluate tokenized/packed macro definition bodies
  with parameter references encoded once at definition time.
  Measure repeated invocation and IRP/IRPC expansion, scratch
  reads/writes, code size and overlay switches. Preserve escape,
  substitution, source order, conditional and local-name rules;
  retain existing diagnostic/length limits and byte-exact results.
  Do not cache all macro bodies in RAM.
- [ ] Evaluate lifetime-based reuse of expired macro/iterator,
  literal and fixup records (MIDAS compaction; FAIL GFST/free
  storage). Reclaim only after the final consumer; SET history,
  deferred expressions, nested expansions and output relocation
  may still reference older records. Use stable checked references
  and measured bounded free-list metadata. Disk savings alone
  are secondary; prioritize reduced resident work and I/O.

### P2.4 - Fixups, source passes and bounded scratch

- [ ] FAIL CCFIX/PFIX: prototype compact fixup chains for current
  forward assignment and relocation paths, including recycling
  resolved entries and deferring complex expressions. Keep full
  36-bit values and source-order EQU/SET/IFDEF semantics. DXR must
  be fully resolved; DOBJ/DLINK has its own relocation contract.
  Measure live fixup counts and scratch locality vs current replay.
- [ ] MIDAS and FAIL one-pass options: experiment with a true
  one-source-pass path only after the focused fixup work. Compare
  rereading immutable input, retained IR and bounded fixups, with
  equal output and memory. Preserve literal placement, forward
  references, section layout and optimizer safety. FAIL's historical
  speed claims do not establish lower RAM or a speedup for DAS.
  No wholesale one-pass rewrite without measured benefit.
- [ ] Test a bounded in-process fast path for small inputs using
  storage freed by earlier lifetime work, with ordinary seekable
  spill backing for larger inputs. No mandatory scratch elimination
  or unbounded memory. Evaluate direct relocation/output streaming
  only where later fixups do not invalidate already emitted data.

### P2.5 - Shared opcode/optimizer work and qualification

- [x] V18 native opcode family compression and stage-local tables:
  414 main/extra names represented by 157 descriptors (75 complete
  families), 32-word suffix map, exact exceptions and existing
  alias/I/O dispatch. Remove 399 unused resident table words.
  Layout 10019 -> 9948, emit 10149 -> 9960, window 10299 -> 10224.
  Image 2067, BSS 10755, logical 13862 (-474), VM 14336,
  observed direct peak 14664. Bundle 41672 -> 40354.
  200495 C key and 105144 layout membership comparisons pass.
  SIMH/D6FS 98/98; 17 observed V18 exits, stack max 1011.
  Standard instructions 35895566 -> 35553650 (-0.95%).
  Exact final pair, unchanged host, retained 14336 gate.
  See DAS-OPCODE-FAMILY-20261206-V18.MD.
- [ ] Continue independent P3 opcode/alias verification, including
  the pre-V18 differences ADJBP, ADJSP and XMOVEI against v1877.
  Do not equate the frozen behavior oracle with CPU legality.
  Further packed or algorithmic tables only with a measured
  net RAM/time gain.
- [x] V19 stage-private closure and shared exact key scanner.
  Remove native memmove (legacy-only caller), emit literal_operator
  and its unused opcode membership wrapper. Native directives,
  opcode, alias and I/O dispatch share a right-aligned 5-bit key;
  preserve special P2ALIGN/SECTION/WARNING and old abbreviations.
  Layout 9948 -> 9770, cold 9887 -> 9709, emit 9960 -> 9678.
  Window 10048, image 2067, BSS 10579, logical 13686 (-176).
  Bundle 39521. Classifier 161784 comparisons, SIMH/D6FS 112/112.
  Ten regression and two opcode exits peak 14664, max stack 727.
  Standard instructions 35553650 -> 35008048; opcode pair
  32033619 -> 31531252. Host unchanged, final exact pair.
  KCC TLZ halfword emission defect fixed separately; V19 rebuild
  with fixed KCC exact. See DAS-SHARED-KEY-20261206-V19.MD.
- [ ] Investigate one parse of expansion control lines instead of
  repeated copies and parse_line_head calls for conditional, macro
  and repetition dispatch. Preserve original source for IR and
  macro substitution; do not grow the persistent stack frame
  without long-environment measurements. No dialect expansion.
  Inspect prefix radix selection and common expression helpers
  for smaller code, using a fixed compiler rather than workarounds.
- [ ] Move the existing optimizer into an optional overlay only
  if its measured working set permits. Native -F must not become
  active until native equivalence and RAM gates pass. Keep opt-out
  and compare flags, skip paths, memory and relocation semantics.
- [ ] For each experiment freeze V5 and toolchain identities, measure
  linked image, largest overlay, BSS, reserved/observed stack,
  rounded physical allocations, instruction counts, overlay reloads,
  scratch seeks/words and runtime. Re-run independent DXR/DOBJ,
  long/case-sensitive symbols, literal/SET/fixup regressions,
  maximum combined nesting, concurrent jobs and failure cleanup
  in SIMH/D6FS. Retain the smaller proven implementation, with
  RAM first and speed a close second; do not lower existing gates.
  If an experiment fails, distinguish invalid idea from implementation
  error before discarding it. Keep tests in daimos-testkit. No
  unreviewed verbatim historical code transplantation.

Historical evidence: see both references below. Static historical
table sizes are not complete process sizes. MACRO-6 original source
remains unlocated; incomplete and reconstructed versions are not
independent verified implementations. Further archival/runtime
comparison is optional and not a prerequisite for implementing
a measured DAS improvement.

## P3 - Exact CPU coverage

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
  Investigate ARG, OR, XHLLI and XSFM/SFM spellings and named EXTEND
  suboperations (e.g. CVTDBO, XBLT) from the comparison. Do not treat
  these as missing ordinary hardware opcodes; MIDAS ERJMP/ERCAL are
  OS-specific dispatch aliases. Verify PSECT/extended addressing
  separately; a .DIRECTIVE CPU header alone is not ISA validation.
- [ ] Measure table compression and algorithmic suffix decoding against
  exact numeric oracles. Keep the smaller proven implementation.
  Keep ADDR30, WORD36 and halfword relocation semantics distinct.
  Verify DAS/DLINK/DARC format compatibility before extending output.

## P4 - Native acceptance, bootstrap and documentation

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
  Document overlay/ISA design and measured results in pdp10-doc
  only after the relevant task is complete. Keep PROJECT-STATE.MD current.
- [ ] Record all test and benchmark artifacts under versioned names;
  tests for DAIMOS belong in daimos-testkit. Use TMPDIR, default HOME/tmp,
  and tools from PDP10_PREFIX. Do not install unaccepted builds.

## References

- pdp10-doc/TOOLCHAIN/PDP10-HISTORICAL-ASSEMBLER-COMPARISON-20261206-V1.MD
- pdp10-doc/TOOLS/DAS-HISTORICAL-ASSEMBLERS-20261206-V1.MD
- pdp10-doc/TOOLCHAIN/DAS-OVERLAY-ACCEPTANCE-20261206-V5.MD
- pdp10-doc/TOOLS/DAS.MD (historical engineering reference)
- pdp10-doc/USER/SIXMD.MD
- pdp10-doc/TOOLCHAIN/DAS-LONG-IDENTIFIERS-20261201-V1.MD
- DAIMOS/design/user-overlay-shared-text-experiments-20261012-v1.md
- STATUS.md (measured historical baselines)
