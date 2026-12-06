# DAS current status

## 2026-12-06: DAS V4 configurable scratch (native guest PASS)

-T > DAS_SCRATCH > /SCRATCH native default; provider independent,
short eight-character process-slot names, stable file-kind values
rather than overlay pointers. Host explicit configuration supported;
unconfigured host and legacy native phase behavior retained.
User decision: no MEMFS-specific work, 96K+ profile outside target.
Setup overlay 1136 TEXT, resident stage 1742 TEXT, linked image
2472 + BSS 11484 + stack 1024 + origin 16 = 14996, rounded 15360.
330-word image reduction; strict 15K gate and DXR check pass.
Clean 5ddb81d3 final guest 13/13 scratch probes, four exact word
comparisons, cleanup pass. Host configured and fast tests pass.
TSFS/DTFS, simultaneous jobs, stack/physical V4 trace, fatal
cleanup and performance open. Native STAT/OPEN is not atomic
exclusive create. No KCORE change, install or commit.
Evidence: pdp10-doc/TOOLCHAIN/DAS-SCRATCH-20261206-V4.MD.

## 2026-12-06: DAS overlay V3 (measured disk-backed workload)

Cold SET/EQU and SET-sensitive literal canonicalization cut. Layout/
prepare/emit/finish/cold TEXT 10271/1905/10379/8562/10004; window
10512; linked image 2802, BSS 11484, stack 1024, origin 16:
15326 logical, 15360 rounded. V3 strict 15K user gate, V2 rejected.
34/34 host cells, 68 byte comparisons; host fast/manual pass.
Clean DAIMOS 5ddb81d3 /WORK guest: five ordinary and seven
instrumented assemblies plus independent word comparisons PASS.
Committed MM traces and actual CPU observer: VM 15360 + u-area
328 = 15688 direct owner peak; no new MM extent from active slot;
696 budget remainder. Max observed user stack 753/1024.
Default /TEMP is MEMFS, prior trace shows 1024-word scratch-related
chunks; unrestricted physical 16K claim NOT accepted. Need disk
scratch policy, worst-depth stack, shared/backing/fault attribution
and performance. No KCORE/config/install/commit, dirty guest open.
Evidence: pdp10-doc/TOOLCHAIN/DAS-OVERLAY-PHYSICAL-20261206-V3.MD.

## 2026-12-06: DAS native overlay assembler V2 (functional reference)

Five overlay payloads now fit one 11424-word window. Layout/prepare/
emit/finish/cold TEXT 11292/1903/11280/9068/6390; resident stage
2076, loader 517. Typed cold calls, resident reader callbacks,
bounded one-level child and verified parent restore, exit 126 if
restore fails. Final linked 2802 image + 12395 BSS + 1024 stack +
16 origin = 16237, rounded 16384. Physical RAM/headroom open.
make native-overlay-bundle-v2 passes strict packer/relink gate.
Seven CPU loader cases, 26 host differential cells (52 compares),
host fast/manual and legacy host loader tests pass. Clean DAIMOS
5ddb81d3 full guest: five actual assemblies and five word compares
PASS, including macro/iterator, ASCII7/S6REC, DXR/DOBJ3 and /TEMP.
Final repo build identical to guest-tested pair. Legacy DAS1 image
+51 (16384, process 18247), direct image +55; not accepted as size
improvements. Current dirty guest not qualified. No installation,
KCORE change or commit. Next: physical/stack trace, reserve and speed.
Evidence: pdp10-doc/TOOLCHAIN/DAS-OVERLAY-ASSEMBLER-20261206-V2.MD.

## 2026-12-06: DAS native stage partition V1 (static split complete)

Resident job/context and four sequential native stages implemented:
layout/prepare/emit/finish. KCC requires explicit transitive source
guards; shared resident routines and FILE/state ABI retained. Native
optimizer-only operand prep removed, layout uses membership tables.
TEXT 1776 resident, 14098 layout, 1903 prepare, 11643 emit, 1559 finish.
Linked placeholder resident image/BSS/stack 2410/12747/1024,
11776 window, 16384 rounded incl origin. No physical headroom claim.
All four stage DXRs link TEXT-only with zero runtime relocations.
Packer correctly rejects layout 2322 words beyond capacity.
26/26 phase/direct/separate-stage host differential cells pass
(52 byte comparisons), scratch cleanup and host fast suite pass.
Legacy DAS2 14095 image (-82), DAS1 still 18196 incl stack.
No actual DAS overlay bundle, guest run, physical peak or deployment.
Next: cold layout cut, safe continuation/restoration if needed.
Evidence: pdp10-doc/TOOLCHAIN/DAS-STAGE-PARTITION-20261206-V1.MD.

## 2026-12-06: DAS fixed-address overlay loader V1

Standalone DOVL01 loader and host packer implemented in DAS, no
KCORE or syscall changes. Fixed logical DLINK addresses, one BSS
window, checked manifest, streamed short reads, checksum before
entry publication, resident return/busy guard. Loader TEXT 429
words, state 5, manifest 4+4 per overlay. Host loader tests and
6 packer negatives pass. Actual KCC/PDP-6 SIMH test: 6/6 including
full 7168-word overlay and corrupted/truncated file controls.
Full clean DAIMOS 5ddb81d3 guest with three overlays and real
word-file I/O passes STATUS:0, probe image/BSS/stack 804/7169/1024,
9216 rounded user words including origin. Static extent only.
Current dirty guest build blocked by DSH 036571 > 036000; gate
unchanged. Actual DAS segmentation and physical 16K high-water
remain open. No installation or commit.
Evidence: pdp10-doc/TOOLCHAIN/DAS-OVERLAY-LOADER-20261206-V1.MD.

## 2026-12-06: DAS single-image reference and static overlay analysis (v1)

Fresh KCC/DLINK build: launcher/DAS1/DAS2 process 1402/18196/15842
words with 1024 stack. Restore existing native all-in-one path:
disk-backed relocation and internal IR replay, shared context, DOBJ
selection, no phase transport. New non-installable make target
native-single-reference-v1: image/BSS/stack 21147/971/1024 = 23142.
All four DXR formats validate; 26 mocked-native differential cells
byte-identical to frozen phase pair, successful scratch cleanup.
Host fast suite and 24 extended/390 phase1 membership checks pass.
Fix preexisting host phase1 obj_extended reset guard. Historical
v1877 policy oracle fails ADJBP identically on baseline/candidate;
current policy changed in v144. 274 named regions, 919 reference
edges; layout closure 14979 words, emission 12067, shared 7992.
Naive complete-layout overlay exceeds 16K even before loader.
Static data inventory recorded; dynamic lifetimes and physical
peak open. No overlay loader, guest run, installation or commit.
Evidence: pdp10-doc/TOOLCHAIN/DAS-SINGLE-IMAGE-OVERLAY-ANALYSIS-20261206-V1.MD.

## 2026-12-01: 63-character symbol identity (DASIR3)

DAS previously silently truncated labels at 39 characters, causing
collisions between valid C99 identifiers emitted intact by GCC. Match
the existing DOBJ six-bit length limit of 63. Preserve full spelling
in lookup, cache, scratch records, optimizer checks, global names and
entry selection. Reject overlength definitions and references, never
truncate. Macro internal key prefix leaves 62 user characters.
Private phase stream DASIR3 uses 19-word symbol records (previously
13); old streams rejected. DOBJ/DXR public formats unchanged.

44/44 GCC identifier-limit cells now pass (previously 0/44); all 22
KCC cells still fail before assembly because KCC truncates identifiers.
Host long-symbol, DOBJ/DARC/DLINK, file/pipe phase, optimizer, bounded
stream and mocked native symbol storage checks pass. KCC policy 282/282,
673 rejected controls. Native driver and both phases build and validate
as DXR. Native DAS1 image/BSS/stack process total 16727 words, baseline
16635 (+92); DAS2 15122, baseline 15050 (+72); driver unchanged 1405.
Strict image and 16K process acceptance remain unmet, no gates changed.
Host matched das/das2 pair staged, shared prefix unchanged. See
pdp10-doc/TOOLCHAIN/DAS-LONG-IDENTIFIERS-20261201-V1.MD.


## 2026-11-23 v1884: phase basename and strict 16K process check

For the standard `PROGRAM.DXR` output, DAS1 now creates `PROGRAM.D2R`
instead of `PROGRAM.DXR.D2R`; native DAS2 derives the same name and
removes it after consumption. The host two-phase path uses the same
rule. Other output suffixes retain their appended `.D2R` fallback,
avoiding collision when the output itself is named `PROGRAM.D2R`.
Versioned host and mocked native phase-1/phase-2 path regressions PASS.

This change does **not** save resident path-buffer words: buffers remain
bounded and statically sized. Reusing an existing byte pointer avoids
expensive indexed native byte arithmetic, limiting new image code to
000005 octal words per phase. Verified v1884 image/BSS/002000-stack
process totals (all octal): DAS 000571/000000/002571; DAS1
**034323/001423/037746**; DAS2 **031027/001114/034143**. The
steady-state chain peak is 037746, 26 decimal words below the hard
040000-word (16K) process gate. The unchanged strict image gates
034000/031000 still FAIL by 000323/000027.
Normal kernel EXEC can transiently stage a second VM before releasing
the first, so a **hard physical 16K peak across EXEC is NOT certified**.
It requires a guest physical-memory trace or a deterministic destructive
replacement path with its own acceptance tests; no gate was relaxed.

## 2026-11-23 v1883: compact native extended opcodes

Native DAS2 compresses 22 three-through-five-letter extended opcodes
with their nine-bit values into single resident words; two six-letter
names retain exact comparisons. The independent frozen 24-opcode oracle
passes. DAS2 is now **031022 image and 001114 BSS** octal words, with
full process size **034136** including 002000 stack. DAS1 remains
034316/001423/002000 = **037741**. The steady-state 16K RAM gate
remains satisfied through the v1881 EXEC-chain design. Native image
ceilings 034000/031000 still fail by 000316/000022; guest and transient
EXEC physical-RAM acceptance remain OPEN.

## 2026-11-23 v1882: phase-1 three-letter key compaction

Pairing the 59 three-letter base opcode names into 18-bit half-words
removes 29 table words and saves 000015 octal linked image words after
decoding overhead. DAS1 is now **034316 image + 001423 BSS + 002000
stack = 037741 octal words**, 31 decimal words below 16K. DAS2 is
unchanged at 031037/001114/002000. The driver uses the v1881 nonresident
EXEC-chain model (000571 image words). The independent 390-name
phase-1 opcode oracle passes. Native phase image limits remain open:
034316 > 034000 and 031037 > 031000. End-to-end guest and transient
EXEC-memory acceptance remain open.

## 2026-11-23 v1881: single-process EXEC phase chain, RAM gate PASS

The native DAS launcher now `EXEC`s DAS1, and the internally marked
DAS1 invocation `EXEC`s DAS2 after successful phase-file generation.
This removes concurrent driver+DAS1 residence; standalone DAS1 still
performs only phase 1. Native symbol-index RAM was reduced from 128/13
bucket/cache entries to 64/7 without reducing spill-backed capacity.

Measured native image/BSS/process sizes (octal words, 02000 stack):

| Process | Image | BSS | Full process |
| --- | ---: | ---: | ---: |
| Launcher | 000571 | 000000 | 002571 |
| DAS1 | 034331 | 001423 | **037754** |
| DAS2 | 031037 | 001114 | 034153 |

The **steady-state maximum is 037754 octal = 16,364 decimal words**, 20
words below 16K. The new independent testkit gate and driver-to-DAS1,
DAS1-to-DAS2 `EXEC` launch-block tests pass. Host assembler suites pass.
Transactional kernel `EXEC` VM staging and an end-to-end native guest
run remain unverified. The separate, unchanged phase-image ceilings
034000/031000 still **FAIL** by 000331/000037, respectively. These must
be satisfied before final native acceptance is claimed.

## 2026-11-23 v1877: packed phase-2 opcode metadata, image gate OPEN

The complete 390-opcode table has been preserved while the 364 three-
through five-letter native phase-2 entries combine compressed name
keys and opcode/nonbase metadata. The 26 six-letter entries retain
exact separate decoding. The frozen independent 390-opcode test oracle
passes. Native image sizes are **034101** (DAS1) and **031037** (DAS2),
with BSS **001655/001346**. The strict 034000/031000 image ceilings
remain exceeded by **000101/000037**. Both full-process ceilings pass;
physical guest acceptance is still open.

## 2026-11-23 v1876: scratch path BSS and diagnostic fix; image gate OPEN

Native DAS1/DAS2 images are **034101/031117** octal words. BSS is now
**001655/001346** after replacing per-wordfile path buffers with a
shared output basename and immutable suffixes, and reusing the parser
temporary for include-directory lookup. Both full-process budgets pass:
DAS1 is 037756 and DAS2 is 034465 against 040000 with stack included.
Both strict image ceilings **034000/031000** still fail, by
**000101/000117** respectively. Invalid `.DIRECTIVE` handling now uses
a numeric native diagnostic in both phases instead of passing a string
pointer. Native mock tests cover path creation, cleanup, and boundary
conditions; physical guest acceptance remains OPEN.

## 2026-11-23 v1871: packed directive index; image/process gates OPEN

The current KCC/PDP-6 native DAS1/DAS2 phase images are
**034054/031076 octal words** with unchanged BSS **002103/001573**.
The unchanged 034000/031000 image limits still fail by 000054/000076.
Including the mandatory 02000-word reserved stack, DAS1's total
process size is **040157** (000157 over the 040000 ceiling), while
DAS2's process size is **034671** (within the process ceiling).

V1870 uses sequential character consumption for packed ASCII/SIXBIT
output. V1871 combines six five-bit directive letters and the six-bit
token tag in one 36-bit entry for each of 43 classified keywords.
The independent keyword/alias C89 oracle passes; existing host fast/full,
KCC, directive word/transport and OWGBP checks also pass. All native
guest acceptance remains open. The size profiler now reports total
process usage, not just image excess.

## 2026-11-23 v1868: native I/O and operand savings, size gate OPEN

Native DAS1/DAS2 images now measure **034114/031161** octal words,
with unchanged BSS **002103/001573** and unchanged mandatory ceilings
**034000/031000**. Both image limits still fail, by **000114/000161**.
V1865-v1868 remove redundant dotted mnemonic copying and effective
address trimming and consolidate native partial scratch-file transfers;
phase 2 also uses the common transfer path for output writes. The
experimental shared quotient/remainder sign correction was rejected
because it grew both images. Native guest acceptance remains open.

## 2026-11-23 v1864: further measured reductions, phase gate still OPEN

Current KCC/PDP-6 source-built phase images are **034135/031253**
(octal); unchanged BSS **002103/001573**. Both are still over their
mandatory image ceilings **034000/031000** by **000135/000253**.
Shared expression symbol returns, one double-comma search, and fixed
text-packing widths further reduced code from v1861 without adding BSS.
Full/fast host regressions, direct text/BYTE/LONG oracle, exhaustive
OWGBP selectors, and native comment-scanner contract pass; full native
DAIMOS guest acceptance remains open.

## 2026-11-23: Strict native phase image-size acceptance remains OPEN

The current installed KCC/PDP-6 profile differs from the historical
November 16 acceptance below. Source-backed size reductions through
v1861 brought native DAS1/DAS2 to **034173/031344 octal words** with
BSS **002103/001573**. Both remain oversized against their unchanged
**034000/031000** image ceilings by **000173/000344**. The source
changes share parsed directive operands, canonicalizer copies,
conditional classification, expression addition/subtraction, and
literal opcode normalization without increasing static BSS.

The independent directive oracle and existing host fast/full suites
cover the modified semantics. Neither this native image contract nor
an end-to-end native DAIMOS guest run has been accepted. The older
size-pass measurements below are historical and must not be used as
current release evidence. Further measured reductions are required.

## 2026-11-16: Native size gate passes; guest scratch access pending

The PDP-6 KCC `-O` comment reader now emits exactly **68 instructions**
against the unchanged 68-instruction limit (originally 94). An exact
matching quote delimiter clears quote state with one conditional XOR;
comment entry and exit use one increment/decrement respectively.
The `das_read_line` gate remains **133/136**.

Native DAS2 now keeps its relocation bitmap in a bounded `.DRM` scratch
wordfile. The old static array reserved 2,731 words in resident BSS to
handle the complete `0300000`-word DXR image ceiling. The replacement
uses the existing 64-word output buffer to initialize and append the
bitmap, and performs random-access read-modify-write only when setting
relocation bits. This preserves supported image sizes without a large
resident bitmap. Native size/phase ownership checks pass:

| Phase | Image (octal) | BSS (octal) | Process including stack (octal) |
| --- | --- | --- | --- |
| DAS1 | 033233 | 002032 | 037265 |
| DAS2 | 027751 | 001523 | 033474 |

All **nine fast and two full** independent DAS host suite entries pass.
The new native relocation mock checks maximum bitmap size, separated
relocation bits, late updates to earlier words and scratch I/O errors.
The full DAS1/DAS2 native phase-chain verifier passes.

**Full DAIMOS guest acceptance is still OPEN.** The guest-side preflight
can stat `/TEMP` as mode `01777` and can stat `/TEMP/TEST.S`, but opening
a new output/scratch file fails before running either DAS phase. This is
an independent guest filesystem/mount issue, not a passing end-to-end
native assembler test. Earlier historical guest-pass claims do not cover
this current image.


## 2026-11-16: Native comment-scanner size investigation

The current KCC PDP-6 `-O` build originally emitted 94 instructions for
`das_strip_c_comments`, failing the independent testkit's 68-instruction
limit. The source scanner now has one character-output path, one input
pointer, and signed quote/escape state instead of duplicate byte stores and
an escape flag. The measured function shrank to **72 instructions** (22
fewer); `das_read_line` remains at 133 against its 136-instruction limit.
These are function instruction counts, not native image-size measurements.

The independent testkit's host DAS suites pass with the source change:
eight fast and two full registered tests. Its input-reader fixtures now
initialize `cstate`, and its comment-reader tests exercise escaped quotes,
consecutive comments, and multiline transitions. The original and updated
source both pass the expanded comment-reader oracle.

**Native acceptance is still OPEN.** The existing 68-instruction limit has
not been raised or bypassed. A clean build of the full resident DAS
driver/phase chain and a current native guest execution PASS have not yet
been established for this revision. Earlier image-size and guest-acceptance
measurements below are historical, not fresh acceptance evidence.

## Build

The current source builds cleanly with the normal "MAKE" target using C99. The development build produces:

- "DAS"
- "DAS2"
- "PDP10-DEC-NONE-AS"
- "DXRCHECK"
- "DXRCONVERT"
- "S6FILTER"
- "S6TEXT"

## Assembly architecture

Normal DXR assembly is split into two sequential processes.

Phase 1 owns source input, comment filtering, includes, conditionals, macro, ".REPT", ".IRP", and ".IRPC" expansion, parsing, symbol definition, and pass 1.  It exports the
versioned "DASIR2" intermediate stream.

Private "DAS2" imports "DASIR2" and performs pass 2, final symbol resolution,
peephole optimization, relocation, and DXR output.

The default host transport is a private ".D2R" phase file.  Host "-P" carries
the same sequential intermediate stream over a pipe.  DOBJ output remains an
in-process path.  The DAIMOS-resident driver does not implement "-P" and uses
the private file-backed DASIR2 phase transport exclusively.

Resident work is bounded.  Large symbol, literal, repeated/macro-source, and
intermediate data use scratch backing rather than unbounded resident tables.
The assembler enforces a 65536-word work-memory ceiling.

## Two-phase DAIMOS images

The DAIMOS-resident command uses a small public driver plus private DAS1 and
DAS2 images. The driver runs the phases sequentially through the same versioned
"DASIR2" file format used by the development two-process path.

The public command is installed as "/OPTION/BASE/EXEC/DAS".  DAS1 and DAS2
are private implementation executables under "/OPTION/BASE/LIBEXEC/DAS" and
are invoked by absolute path; they never occupy the command-search namespace.

Current measured images with the standard 02000-word process stack are:

- public DAS driver, built by KCC: image 000745, BSS 000000, process 002745
  words;
- DAS1, built by KCC: image 033244, BSS 002032, process 037276 words;
- DAS2, built by KCC: image 027501, BSS 002342, process 034043 words.

The resident phase-image acceptance budget is 034000 words, below the DAIMOS
loader's 036000-word hard image ceiling.  Both KCC-built phases now satisfy
the stricter 034000 budget and remain below the 040000-word process ceiling
including BSS and the standard stack reserve.  The former transitional
PDP-10 GCC phase build is no longer used.  All three images use the current
DAIMOS CRT0/syscall interface and the DAS_NATIVE source path.

The native phase assembly rules depend on the selected KCC executable itself,
so installing a new compiler automatically regenerates DAS1/DAS2 assembly in
incremental builds even when the DAS sources are unchanged.

The resident shrink came from structural lifetime and representation changes
rather than removing assembler language support: the peephole/folding
optimizer remains host-only; phase 1 omits phase-2-only instruction decoding;
duplicate conditional, repetition, and macro line recognizers use the
canonical parser; identical error exits share cleanup tails; native byte
memory and numeric helpers implement only the contracts DAS uses; and the
spill-backed symbol index uses 128 resident hash heads.  KCC also shares one
fixed-frame return epilogue across early returns, eliminating repeated frame
teardown sequences throughout both phases.

During native bring-up this oversized-KCC path also exposed a KCC loop
strength-reduction bug: a derived pointer kept live across a general IF could
be spilled on only one branch and restored at the common continuation.  The
compiler now rejects that unsafe strength reduction while retaining the safe
terminal IF/CONTINUE form.  The full target DAS assemble/verify/execute
regression passes with the corrected compiler.

The final KCC-only transition exposed a second KCC correctness bug: object
optimization could push a MOVN backward through unsigned division/remainder,
incorrectly treating unsigned quotient/remainder as odd under negation.  DAS's
packed opcode lookup then selected JUMPN (0326) instead of MOVEI (0201) for
mnemonic index 319.  KCC now rejects that invalid P_UIDIV transformation; the
minimized unsigned-remainder regression passes on PDP-6, KA10, KI10, and KS10,
and the native DAS assemble/execute regression passes.

DAS1 uses 128 resident symbol hash heads. Symbol capacity remains spill-backed;
the smaller table is only a lookup accelerator and does not limit symbol
capacity. DAS2 keeps a separate 0100-word
DASIR2 line-decode buffer so source-record reads cannot overwrite pending
optimized output words.

The testkit boots DAIMOS, invokes the public DAS driver, runs DAS1 and DAS2,
assembles an S6REC source file, compares the produced DXR words with the
development assembler result, and executes the generated program successfully.

## Output formats

DXR is the default directly loadable output.

"-C" emits DOBJ1 relocatable objects with text, data, and BSS section identity,
global definitions, unresolved global imports, and RH18/LH18 relocation forms.
DOBJ objects are consumed by "DLINK".

DOBJ supports host-build "-F" optimization.  Optimizer word rewrites share the normal optimizer path
and update DOBJ relocation records when an operand relocation is replaced or
removed.  Rewrites that only change opcode or accumulator fields preserve the
existing object relocation.  DOBJ still rejects "-P" because it is not
processed through the normal two-phase DXR path.

DXR readers mask reserved purity flag bits from the BSS size.  Purity may be
pure, impure, or unknown; unknown is not treated as pure.

## Source features

Implemented source facilities include:

- PDP-6/PDP-10 memory-reference and I/O instructions.
- Generic "UUO OPCODE,EA" syntax.
- Strict base mode and kernel/I/O mode.
- Text, data, BSS, and compatible section aliases.
- ".GLOBAL"/".GLOBL", ".EXTERN", ".COMM", and ".LCOMM".
- ".EQU", ".SET", ".ORG", and ".ALIGN".
- ".WORD", ".LONG", ".BYTE", ".ASCII", ".ASCIZ", ".SIXBIT", "POINT", "GIW",
  and "OWGBP" data forms.
- ".INCLUDE".
- ".IF", ".IFDEF", ".IFNDEF", ".ELSE", and ".ENDIF".
- GAS-style ".MACRO"/".ENDM" with at most nine arguments and eight active macro
  invocations.
- ".REPT"/".ENDR" with counts from 0 through 65535.
- GAS-style ".IRP" list iteration and ".IRPC" character iteration.  Null
  value lists expand once with an empty substitution.
- ".REPT", ".IRP", and ".IRPC" share the eight-level active repetition limit.
- GAS-style block comments.
- C/GAS-style integer syntax in expression contexts.
- Optional label-map output.
- Optional memory/work reporting.

".IFDEF" and ".IFNDEF" use source-order visibility.  A later definition does
not make a symbol visible earlier in the source.

Macro definitions are source ordered.  Macro bodies and invocation argument
text use scratch backing.  Direct and indirect recursion are rejected.  Macro
substitution supports named parameters, positional "\1" through "\9", "\@",
"\()", and escaped backslash.  Nested macro definitions are not supported.

Repetition bodies and iterator specifications use the same scratch-backed
expansion store.  Includes are supported inside repeated bodies.  Conditionals
may not cross macro or repetition expansion boundaries.  Nested iterators may
shadow an outer iterator name; the outer value resumes after the inner ".ENDR".

## Optimizer

Host-build "-F" enables the bounded peephole/folding optimizer for DXR and
DOBJ output.  Resident DAS accepts "-F" for interface compatibility but does
not include the optimizer.  "-O FILE" selects the output path.
The optimizer includes local value/move/halfword folds, relocation-aware store
forwarding, JRST-to-next-label removal, and conditional jump/JRST inversion:

"""TEXT
JUMPN 1,L1
JRST L2
L1:
"""

May become the one-word equivalent "JUMPE 1,L2" followed by "L1:".  The
transform preserves DOBJ relocation identity.

A more general skip/JRST/one-instruction fold was investigated but is not
implemented: it requires an additional relocation-aware instruction lookahead
and insert/shift path for a small code-size return.  DAS deliberately keeps the
optimizer bounded and simple instead.  ADDI/SUBI-plus-jump to AOJ/SOJ is also
not a general peephole because PDP-6 flag semantics can differ.

## Known language limitations

".RADIX" is recognized but deliberately rejected.  DAS uses the normal C/GAS
numeric syntax instead.

The public phase driver and private phase images build against the current
DAIMOS ABI and are covered by an end-to-end DAIMOS execution regression.

Host-only POSIX support is explicitly selected with DAS_HOST while resident
builds use DAS_NATIVE; selecting neither profile is a build error.  KCC builds
the public driver and both private resident phases, and DLINK links them with
the current DAIMOS CRT0/syscall veneers.  No DAS source is copied into the
DAIMOS tree.

DAS.SIXMD is the authoritative command manual and is a mandatory validated
build input.
