# DAS TODO

Only open work belongs here. Current architecture, measured state and
historical references are in STATUS.md. DAS.SIXMD owns the public
interface. Fix compiler and assembler defects first; optimize allocated
RAM, then execution speed. Disk size is secondary.

## P0 - Correctness and current release qualification

- [ ] Freeze current source/toolchain identities, build flags, maps and
  exact host/native artifacts. Qualify against independent encoding and
  relocation oracles, not only an older DAS executable. Preserve all
  existing instruction, macro, expansion, assignment, literal, symbol,
  relocation and diagnostic limits.
- [ ] Reconcile the historical nonbase opcode oracle with the remaining
  -K integer-profile policy, including ADJBP, ADJSP and XMOVEI. Preserve
  historical results; do not confuse mnemonic acceptance with ISA legality. Historical manual oracles that
  explicitly select the removed strict-base flag must use their pinned
  assembler; migrate current acceptance to the remaining interface.
- [ ] Migrate the remaining two-word DXR assumptions in pdp10-testkit
  (run-das-stream-tests.sh, run-das-tests.sh and the BYTE/label
  expression oracle) to the current three-word header. Preserve their
  exact payload, relocation and negative assertions. Re-run the full
  suites; a header mismatch is not evidence of an encoding defect.
- [ ] Re-run remaining native and host tests: exact instruction emission,
  63-character symbols, 62-character macro names, SET snapshots, forward
  EQU chains, source-order IFDEF, RH18/LH18/WORD36, private-file collision
  and failure cleanup. Repair any compiler/assembler defect before
  proceeding. Preserve DOBJ/DXR/DLINK/DARC interfaces.
- [ ] Boot the current native DAS/DOVL pair on SIMH/D6FS with sufficient
  system RAM. Exercise nested includes/macros, REPT/IRP/IRPC, large
  assemblies, ASCII7 and S6REC, DOBJ and DXR; link and execute output
  and compare exact words. Recheck earlier /TEMP creation failure
  against current scratch/mount/write services; do not assume recurrence.
- [ ] Qualify MAN/HELP/completion against DAS.SIXMD and verify the
  installed native toolchain. Complete native KCC two-generation build
  before attempting the DAS native rebuild in a 256K guest with native
  KCC, DAS and DLINK; compare both native generations' artifacts exactly.

## P1 - Native RAM and overlay correctness

- [ ] Complete native self-hosting using shared OVLPACK in daimos-tools:
  native DOBJ symbol object input, manifest object output, command
  orchestration and native MAKE recipes. The common packer core,
  native word I/O and DLINK -E export/re-import are guest-qualified.
  The host core reproduces the DAS resident and bundle exactly.
  The installed Unix replacement remains qualified; Python packer
  removed.

- [ ] Preserve the existing 14336-word rounded user-extent gate and
  1024-word stack reserve. Independently measure the full 16384-word
  attributed physical peak through startup, nested transitions and exit:
  user allocation, U-area, stack high-water, parser/heap, fixed window,
  runtime state, staging and DAS-specific kernel I/O allocations.
  Report shared system RAM separately. No paging/swap shortcut or
  smaller supported limits; no second window or KCORE growth.
- [ ] Finish dynamic liveness and backing-lifetime qualification:
  indirect calls/returns, persistent pointers, overlay identity, bounds,
  relocation, checksum, short reads, rename/unlink, preemption,
  blocking I/O, compaction, swap and low-memory/failed destructive loads.
  Never execute a partial overlay or dereference evicted data. Preserve
  ordinary EXEC semantics. Use existing Policy and testkit checks before
  introducing any new verification scheme.
- [ ] Seek the next 13K allocation boundary only with measured savings:
  rebalance resident, largest overlay and protected tail; reuse dead
  expansion/include/parser state where lifetime is proven. Preserve
  pending output versus input/phase-line buffer separation, all nesting
  limits and stack reserve. Per-image stack metadata/runtime bound is
  lower priority; the earlier fixed 768-word total was unsafe.
- [ ] Measure reloads, instructions, runtime and scratch I/O with
  representative large inputs, worst nesting, long environment and
  concurrent jobs. Retain the smaller proven implementation, with RAM
  first and speed a close second. Do not relax independent gates.

## Deferred input support

- [ ] Implement UTF-9 source input selected by -U (RFC 4042).
  Define native and host file representation against the existing
  DAIMOS UTF-9 policy; reuse shared decoding routines where available.
  The current stub fails before opening source or output files.
  Preserve existing ASCII/S6REC defaults and parser limits.

## Deferred native utilities

The Unix manuals document the implemented host utilities. The native
SIXMD drafts are not installed until the corresponding ports are ready.

- [ ] S6TEXT: implement the planned encode/decode/check interface in
  S6TEXT.SIXMD using native word streams and shared ASCII2SIX/SIX2ASCII
  routines. Assess merging S6FILTER instead of adding a duplicate.
- [ ] DXRCHECK: implement bounded-memory structural checks and inspection
  described in DXRCHECK.SIXMD; reuse DXRINFO's header handling.
- [ ] DXRCONVERT: agree native output formats and invocation with the
  media/device policy before implementing DXRCONVERT.SIXMD.
  Do not import host simulator container semantics.

## P2 - Focused optimization investigations

Historical designs and experimental results are in
pdp10-doc/TOOLS/DAS-HISTORICAL-ASSEMBLERS.MD and
pdp10-doc/TOOLCHAIN/DAS-NATIVE-MEMORY.MD.

- [ ] Reduce repeated iterator substitution and expansion-control parsing;
  consider prepared or tokenized macro records, encoded argument
  references and shared pass/expression/directive primitives. Preserve
  raw source, quotes, empty fields, source ordering and diagnostics.
- [ ] Compact symbol metadata, exact short/long-name storage, buckets and
  bounded cache organization. Compare MIDAS, MACRO-10 and FAIL
  representations; retain full 36-bit values, case, namespace, checked
  references and spill-backed capacity. No hash-only identity or
  unbounded resident tables.
- [ ] Reduce literal lookup and fixup/replay cost: bounded disk indexes,
  symbol-free identity fast path, stable recyclable records and compact
  forward chains. Preserve nested literals, SET history, deferred
  expressions, section/relocation distinctions and exact outputs.
- [ ] Investigate bounded in-process work storage for small inputs and
  larger direct scratch reads only after provider locking, mapped-range,
  latency and short-read checks. Larger inputs still spill. Evaluate
  one-source-pass or direct streaming only after targeted fixup work
  demonstrates benefit. No wholesale rewrite or mandatory scratch removal.
- [ ] Preserve separately scoped read-only TSFS-root/writable flat DTFS
  acceptance (TAPE_AUX=none, TAPE_TMPFS=0) without adding filesystem-
  specific DAS restrictions. This is not required for SIMH/D6FS
  acceptance; MEMFS remains outside the minimum-memory target.

## P3 - Exact CPU coverage and maintenance

- [ ] Maintain independent hardware/manual and historical assembler
  encoding coverage for PDP-6, KA10, KI10, KL10 and KS10. Distinguish
  privilege, optional hardware, aliases and pseudo-ops from ISA legality;
  cover AC/I/X/Y, I/O, JRST, floating point, byte, EXTEND and extended
  addresses. Resolve ARG, OR, XHLLI, XSFM/SFM and named EXTEND spellings
  without importing OS-specific MIDAS dispatch aliases as hardware ops.
  Explicit CPU selection is not a feature commitment.
- [ ] Retire obsolete native phase-specific test drivers only after
  preserving their independent coverage and evidence; retain host DAS2.
  Do not lower former historical gates to qualify current images.
- [ ] Keep source, function and artifact names descriptive; preserve
  historical identities in metadata, not implementation names. Reuse
  existing library and test helpers; tests belong in daimos-testkit
  (existing generic assembler oracles in pdp10-testkit).
  Use TMPDIR (default HOME/tmp), tools from PDP10_PREFIX and source-
  matched builds. Investigate implementation errors before discarding
  a failed experimental idea. No unaccepted installations.

Update pdp10-doc and PROJECT-STATE.MD when work is completed; keep
command manuals in this repository. Historical detailed plans and measurements
remain in Git history and the engineering reference documents.
