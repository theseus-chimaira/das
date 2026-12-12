# DAS current status


## 2026-12-10: Instruction optimizer removal V1

Removed the host peephole/folding optimizer, instruction-rewrite state,
optimizer-specific private phase records and pending-instruction barriers.
Host and native DAS retain the obsolete -F option as a no-op; the legacy
GCC optimization option is also a no-op. No opcode or relocation changes.
Host executable text: DAS 135439 -> 107375 bytes; DAS2 76615 -> 59614 bytes.
137 fixtures across five modes: 538 successful exact image/object and
label comparisons, 147 matched rejections, no mismatches. Former optimizer
fixtures are now checked against frozen unoptimized output: 264 checks PASS.
Fast assembler, S6FILTER, phase transport and DOBJ/DARC/DLINK integration
PASS. Native resident/overlay build with current local overlay sources
passes the 14336-word rounded user-extent gate. Native guest execution,
production installation and full DAIMOS rebuild not performed.

## 2026-12-06: DAS V19 shared key and stage closure

Removed unused native memmove and emit literal membership code.
Native directive/opcode/alias/I/O lookup shares one 5-bit key.
Image 2067 + BSS 10579 + stack 1024 + origin 16 = 13686.
Window 10048, tail 273, bundle 39521. VM 14336, direct peak
14664; 374 logical words remain to 13K. 161784 C classifier
comparisons; SIMH/D6FS 112/112 (regression 21, opcode 4,
stress 63, lexer 4, startup 10, strict policy 10).
12 observed V19 exits, max stack 727, bad=0. Other suites
functional only. Standard instructions 35553650 -> 35008048;
opcode pair 32033619 -> 31531252. Final pair byte-identical.
KCC ccout.c TLZ immediate host-width defect independently
reproduced and fixed; 39 exact immediate checks, 234 actual
PDP-6 SIMH result checks pass; old compiler negative fails.
Fixed-compiler V19 rebuild is byte-identical to tested pair.
Source changes adopted; no full KCC requalification, commit,
install, kernel/ABI change or TSFS/DTFS test.
Documentation: pdp10-doc/TOOLCHAIN/DAS-SHARED-KEY-20261206-V19.MD
and KCC-TLZ-HOST-WIDTH-20261206-V1.MD.

## 2026-12-06: DAS V18 opcode families qualified and adopted

414 main/extra names in 157 descriptors (75 complete families);
exact suffix and exception lookup, same base/nonbase policy,
separate aliases/I/O. Native stages retain only needed tables.
Removed 399 unused resident table words; smaller window saves 75.
Image 2067 + BSS 10755 + stack 1024 + origin 16 = 13862.
Window 10224, protected tail 273, bundle 40354.
VM 14336, direct peak 14664; 550 words remain to 13K.
200495 exact C key and 105144 layout membership comparisons pass.
98/98 SIMH/D6FS (opcode 4, regression 21, startup 10, stress 63);
17 observed exits, max stack 1011, bad=0. Stress functional only.
Opcode DXR/DOBJ instructions 32223802 -> 32033619 (-0.59%);
standard ten assemblies 35895566 -> 35553650 (-0.95%).
Final regular pair exact; host unchanged. Strict 14K gate retained.
No ABI, KCORE, TSFS/DTFS, commit or installation.
Documentation: pdp10-doc/TOOLCHAIN/DAS-OPCODE-FAMILY-20261206-V18.MD.

## 2026-12-06: DAS V17 14K qualification and adoption

V16 122/122 and V17 126/126 SIMH/D6FS checks pass. V17 native
image 2466 + BSS 10830 + stack 1024 + origin 16 = 14336.
Overlay window 10299, protected tail 273, bundle 41672.
Ten observed regression exits: VM 14336, directly owned
peak 14664 incl 328 U-area, stack max 727, bad=0.
One 1024-word physical allocation block saved vs V15/V16.
Standard ten assemblies execute 35895566 user instructions
vs 38057843 in V16 (-5.68%). Plain stress and long startup
probes pass; their V17 stack/physical peaks not instrumented.
V16 29 observed exits max stack 1011; initial observed
stress timeout, plain fresh-media retry 63/63.
Final regular source rebuild byte-identical to qualified
V17 pair, strict 14336 packer gate, V16 negative control
refused. Host unchanged. No KCORE, ABI, stack, TSFS/DTFS
or shared-prefix change. Not committed/installed.
Documentation: pdp10-doc/TOOLCHAIN/DAS-SYMBOL-LEXER-20261206-V17.MD.

## 2026-12-06: DAS V15 literal-header optimization (SIMH/D6FS PASS)

Native private literal header stores pair extent plus length.
Skip unrelated payloads, compare full text when lengths match;
finish rechecks extent. Compact literal token scanning.
Layout 10260, cold 10167, emit 10358, window 10544, tail 273,
bundle 42447 (-204). Image 2466, BSS 11082, logical 14588.
VM 15360 plus U-area 328; observed direct peak 15688 unchanged.
21/21 installed regression, 63/63 stress, 4/4 literal-target
probes, V14 baseline 4/4. Per targeted assembly seeks 3802 ->
2344, reads 3774 -> 2316, words 3960 -> 2416; DXR instructions
6951655 -> 3271415, DOBJ 6960167 -> 3279943. Two observed V15
exits stack 565/568, bad=0. Exact final native pair, host binary
unchanged. Adopted source only, not committed/installed.
No TSFS/DTFS test or kernel changes; stable clean DAIMOS
5ddb81d3 plus prior packaging. Fixed stack reserve 1024 remains.
252 more logical words to next boundary with existing stack.
Separate numeric parser build-only experiment saves 11 overlay
words; not merged. Documentation:
pdp10-doc/TOOLCHAIN/DAS-LITERAL-HEADER-20261206-V15.MD.

## 2026-12-06: V14 release with corrected KCC

User authorized commit, push and installation of DAS and KCC.
V14 replaces V11 as the standard native source build. Clean main
KCC rebuild and regular DAS rebuild match the qualified private
compiler and V14 DAS/DOVL02 exactly. V14 114/114 SIMH/D6FS,
51 observed exits; KCC 8/8 corrected aggregate ABI probes.
Retain 1024 stack words and 15688 direct physical peak.
Native KCC bootstrap/KGEN and shared runtime libraries are not
changed by this host compiler release. No TSFS/DTFS test or
KCORE change. Separate DSH/GCC work excluded.

## 2026-12-06: DAS V12-V14 compact state / startup qualification

V12 final 104/104, 46 observed exits, max 718 stack.
V13 compact frames/buckets/cache/counters/literal input:
logical 14634 (-143), 104/104, 46 exits, max stack 727.
V14 SIXBIT include paths and phase-dead record/line reuse:
image 2466, BSS 11082, window 10544, tail 273, logical
14588 (-46 vs V13, -189 vs V12); 15360 VM +328 U-area =
15688 direct peak. 114/114 SIMH/D6FS, 51 exits, bad=0.
Ordinary max 726, runtime growth 674. Startup probes with
0/4/8/12/16 max-length env entries: total stack
705/782/858/934/1010, growth always 674. Fixed 768 total
unsafe. Candidate general per-image runtime 704 + actual
startup yields 14K VM for ordinary command, 15K for long env;
no new ABI or allocation implemented. Preserve monitorfs/swap
startup base, VM floor, RUN/EXEC admission and failure semantics.
Current 1024 unchanged. V11 remains normal while installed KCC
old; corrected KCC source and V14 review patch preserved.
No KCORE change, TSFS/DTFS test, shared install or commit.
Evidence: pdp10-doc/TOOLCHAIN/DAS-EXPRESSION-PARSER-20261206-V12.MD,
DAS-COMPACT-FRAMES-20261206-V13.MD,
DAS-SIXBIT-PATH-LIFETIME-20261206-V14.MD.

## 2026-12-06: KCC dynamic aggregate ABI fixed; DAS V12 candidate

KCC VLA function aggregate returns used AC17 rather than fixed AC14
for result slots/hidden argument. Corrected ccgen1/ccgen2 adopted in
KCC source; eight pinned old failures, eight new -O/-n cases pass.
Shared installed KCC unchanged; native KGEN/full ABI replay open.
Documentation: pdp10-doc/TOOLCHAIN/KCC-VLA-AGGREGATE-RETURN-20261206-V1.MD.

DAS V12 fixed private compiler, nonrecursive expression parser,
fixed-frame evaluator, compact native scratch packing/unpacking
and direct immutable expression parsing. Candidate-v5/build-v10
uses window 10528, image 2483, BSS 11254, stack 1024, origin 16:
14777 logical, VM 15360, direct peak 15688. Max payload 10512.
Deep expression 18/18, independent 86-value arithmetic 2/2,
installed regression 21/21, stress 63/63 PASS (final 104/104 total, 46 observed exits).
FORWARD high-water 718 vs V11 772; deep expressions 568, mixed
arithmetic 573. All recorded observers bad=0. V11 remains normal
build pending coordinated KCC installation and V12 deployment. See DAS-EXPRESSION-PARSER-20261206-V12.MD.
768 reserve would leave 14521 logical, 185 above 14336 boundary.
Startup ABI allows up to 762 words of argv/env data theoretically;
verify actual admission and max valid inputs before smaller reserve.
No KCORE change, TSFS/DTFS test or commit.
Evidence: /home/theseus/tmp/das-stack-20261206-v1.tuIWyp; review-v12-v1/v12.patch, candidate-v5, build-v10,
direct-* guest logs, kcc-aggregate-v1/new/kcc. Testkit:
kcc-vla-aggregate-20261206-v1 and das-stack-20261206-v1.

## 2026-12-06: DAS V11 stack lifetime and expression blocker

V11 reuses packed literal append storage after lookup, reuses
SET token/result and short bounded snapshot name, resolves SET
in place. Frame sizes 132->68, 95->57, 17->5. Window 10368
(-32), image 2483, BSS 11094, logical 14617, VM 15360,
direct peak 15688. 63/63 observed stress, 21/21 observed
regression, 36 exits, bad=0; stress stack max 643, SET 673,
FORWARD 772. Exact final pair, host binary unchanged.
New expression stress reveals preexisting V10 overflow at
eight parentheses (SP 15380, VM 15360); V11 also fails deep
parentheses and long unary chains. No smaller stack reservation
yet. V12 nonrecursive expression prototype isolated, initial
layout/emit size gate fails; test-only 10800 window fits
unchanged 15K allocation gate. Not production. Hypothetical
V11 with 768 stack logical 14361, 25 above 14336 boundary.
Clean kernel plus prior packaging; no KCORE change, TSFS/DTFS
test, commit or shared prefix install. Evidence:
pdp10-doc/TOOLCHAIN/DAS-STACK-LIFETIME-20261206-V11.MD.

## 2026-12-06: DAS V10 prepared iterator values (SIMH/D6FS PASS)

IRP/IRPC value records prepared once in cold op 0, layout reads
headers directly, removes repeated ops 1/2. 25 frames shrink
250 -> 175 words. Layout 10015, cold 10001, emit 10379. Image
2483, BSS 11126, logical 14649, VM 15360, direct peak 15688.
Six paired workloads: loads 188 -> 148, seeks 170 -> 130,
reads 14209 -> 11009, words 1781803 -> 1376078; stack 775/1024.
13/13 trace, 63/63 stress, 11/11 edge; V9 edge also 11/11.
Final native pair matches tested bytes. No TSFS/DTFS test.
313 logical words to next allocation boundary. Investigate
768 stack reservation separately; no global KCORE reduction.
Clean kernel plus prior packaging, no commit/shared install.
Evidence: pdp10-doc/TOOLCHAIN/DAS-ITERATOR-BATCH-20261206-V10.MD.

## 2026-12-06: DAS V9 macro batch (SIMH/D6FS PASS)

Fuse macro preparation/materialization (cold op 7+8 -> 7).
Layout -57, cold +16; bundle -41 words. Logical 14724,
VM 15360, direct peak 15688 unchanged; observed stack 777/1024.
Six paired workloads: cold 94 -> 79, loads 218 -> 188,
seeks 200 -> 170, reads 16702 -> 14209, words 2086965 -> 1781803.
Both trace suites 13/13, V9 stress 63/63. Initial parallel
host timeout at 120 s; fresh repeat with 300 s host timeout
passes both outputs and cleanup, unchanged guest limits.
Literal fast-path prototype failed size gate (emit 10406/10400);
not merged. Next preparse iterator values, reduce substitution
reloads, still need 388 words to next RAM allocation step.
Regular native pair byte-identical to tested V9; host unchanged.
Clean 5ddb81d3 plus prior packaging, no TSFS/DTFS test, KCORE
change, shared prefix install or commit. Evidence:
pdp10-doc/TOOLCHAIN/DAS-MACRO-BATCH-20261206-V9.MD.

## 2026-12-06: DAS V8 sequential overlay bundle (SIMH/D6FS PASS)

DOVL02 physical order 5,0,1,2,3,4; inline per-payload record and
cursor-aware loads. Existing record/length/checksum/failure checks
preserved, generic DOVL01 reference mode retained. Six paired actual
SIMH workloads: seeks 442 -> 200, backwards 218 -> 100; read calls
16702, words 2086965 and loads 218 unchanged. Simple 11 -> 2 seeks;
MACROS 79 -> 36, SETMIX 63 -> 28, PACKMIX 139 -> 66.
Image 2483 (+7), BSS 11201, logical 14724, rounded VM 15360,
direct peak 15688, max stack 778/1024, 388 words to next boundary.
V8 63/63 stress, 21/21 installed regression, 13/13 trace probes,
8 loader CPU fault cases and 4 packer negatives. V7 comparisons
21/21 and 13/13. Production pair exact. Current boot packaging
uses DOVL02, manual updated. Clean 5ddb81d3 plus packaging only.
No KCORE change, TSFS/DTFS test, commit or shared prefix install.
Next: reduce cold calls, not just seeks. Evidence:
pdp10-doc/TOOLCHAIN/DAS-OVERLAY-STREAM-20261206-V8.MD.

## 2026-12-06: DAS V7 compact expansion and record storage (SIMH/D6FS PASS)

Packed 25 frame headers (400 -> 250 words), 64-word include work
buffer in protected 272-word tail, shared packed repetition/IR/
literal scratch (64 words saved); output separate. BSS -278 vs
V6, image 2476, BSS 11201, logical 14717, VM 15360. 381 logical
words remain to next page boundary; actual direct peak 15688.
63/63 stress, 28/28 installed regression, 9/9 packed mixed
DXR/DOBJ tests; 18 observed exits, max stack 778/1024, bad=0.
V6/V7 mixed outputs byte-identical to freshly built host pair.
Original installed host oracle had a SIXBIT NUL-padding bug
already repaired in repository; preserved failing evidence,
reproduced correct oracle and reran guest. No shared prefix
install; coordinate old host replacement with ongoing GCC work.
Final V7 pair matches tested bytes. Clean 5ddb81d3 plus prior
packaging; no KCORE change or commit. See
pdp10-doc/TOOLCHAIN/DAS-COMPACT-FRAMES-20261206-V7.MD.

User requirement: prefer sequential overlay processing and fewer
bundle accesses, for sequential-media suitability and D6FS speed.
Measure and minimize reloads and backward seeks in SIMH/D6FS only.
TODO covers execution-order placement, manifest verification,
cursor-aware reads and elimination of hot child reloads without
increasing RAM or weakening checks. No new loader implementation.

## 2026-12-06: DAS V6 phase-live RAM reuse (SIMH/D6FS PASS)

MIDAS-inspired reuse: 208-word protected layout/cold overlay tail
holds eight include paths; 64-word output queue aliases dead
400-word expansion array only after layout returns. Packer build
and verify enforce tail bounds; two negative checks pass.
Image 2476, BSS 11479 (-296), logical 14995, allocated VM 15360,
direct owned peak 15688, max stack 778/1024 (14 observed exits).
63/63 stress, 28/28 installed regression, 28/28 poison regression.
Production native pair byte-identical to tested pair; host DAS
binary unchanged. 659 more logical words needed for 14336 user
extent; no actual rounded RAM reduction yet. Clean 5ddb81d3 plus
existing packaging change, SIMH/D6FS only. No commit or shared
prefix install. Evidence: pdp10-doc/TOOLCHAIN/DAS-LIFETIME-REUSE-20261206-V6.MD.

## 2026-12-06: V5 native DAS overlay acceptance (SIMH/D6FS PASS)

DAS is one native process with six overlays and explicit expansion
frames. Startup fd ordering fixed; 13 FILE slots support all eight
nested includes. Combined 8+8+8 depth, eight iterators, 18 conditionals,
limit failures, concurrency and reader resumption pass.
48/48 plain stress, 63/63 observed stress, 25/25 regression, 28/28
installed command probes; seven loader CPU fault tests also pass.
53 observed DAS process exits, directly owned peak 15688 words,
max stack 778/1024; no bad observation. Linked image 2476, BSS
11775, stack 1024, origin 16 = 15291, rounded VM 15360.
make native now publishes matching das.dxr and DOVL01. DAIMOS D6FS
root installs the public image and bundle, no DAS1/DAS2. Published
pair byte-identical to the accepted V5 candidate.
Guest basis clean 5ddb81d3 plus packaging-only change; current
DAIMOS has concurrent DSH work, not requalified here. TSFS/DTFS and
MEMFS excluded by user. Host phase pair and explicit legacy native
reference targets retained. No shared prefix installation or commit.
Evidence: pdp10-doc/TOOLCHAIN/DAS-OVERLAY-ACCEPTANCE-20261206-V5.MD.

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

DOBJ preserves source instructions and their relocation records without
instruction rewriting. DOBJ still rejects "-P" because it does not use
the normal two-phase DXR path.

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

## Instruction emission

The host instruction optimizer has been removed. Both host and resident DAS
assemble source instructions without peephole rewriting or instruction deletion.
The former -F option is accepted without effect. Old optimized private phase
streams are rejected. DOBJ and DXR formats are unchanged.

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
