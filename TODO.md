# DAS TODO

## Native toolchain bootstrap acceptance

After the native KCC two-generation build passes, stage DAS sources and
the required DAIMOS headers and startup objects in a full 256K guest.
Compile DAS, DAS1 and DAS2 with the newly built native KCC, assemble
with native DAS, and link with native DLINK. Install the three resulting
images together inside the guest, rebuild from clean sources, and
compare assembly, object and DXR artifacts exactly. Exercise the new
assembler on compiler sources, relocation fixtures and large objects.
Keep the independent resident image/16K optimization gates unchanged.
No host compilation or assembly may substitute for either native build.

## Current 63-character symbol repair follow-up

DASIR3 preserves 63-character symbols; host correctness accepted.
Restore the unchanged native image and 16K process budgets, including
the extra fixed record/cache space. Current native DAS1 process total
16727 words; the matching baseline already exceeded 16K (16635).
Use matching DAS/DAS2 binaries for installation. Native guest acceptance
and physical EXEC peak remain unverified. The KCC source-identifier
limit is independent of DAS and belongs to KCC work.


## 0. Complete the native DAIMOS guest acceptance

The 68-instruction comment scanner and native 64-word scratch-backed
relocation bitmap have prior independent acceptance. The CURRENT
v1884 KCC-built DAS1/DAS2 phase images are 034323/031027 octal words,
still above the unchanged 034000/031000 ceilings by 000323/000027.
The native driver now uses EXEC, not RUN/WAIT; DAS1 uses EXEC for DAS2
after a successful first pass. With no concurrently resident driver,
the 02000-word reserved stack gives a steady-state peak of 037746 octal
(16,358 decimal words), only 26 words under the 040000 limit.
The independent source-level EXEC handoff tests and DXR peak checker
pass, as do the v1884 host/native phase-basename tests. However kernel
transactional EXEC staging may briefly keep both phase VMs allocated.
**Do not call the absolute physical 16K RAM requirement satisfied**
until a guest trace proves it (or a deterministic low-memory replacement
path is implemented and verified). End-to-end guest acceptance is open.
Continue shrinking both images without increasing BSS or relaxing the
limits, then repeat the strict phase-image checker and native guest
acceptance. Earlier phase-image passes were historical compiler states.
The full guest currently fails its independent `/TEMP` file-creation
preflight even though `/TEMP` is mode `01777` and the input exists.
Investigate the actual boot mount mode and D6FS write-service availability;
do not alter the size limits or weaken the guest contract. Once the
guest can create temporary files, execute DAS1, DAS2, validate the output
DXR word-for-word, and run the assembled program. Re-run native acceptance
before marking this item complete.

## 1. Extend DAIMOS-resident regression coverage

The public DAS -> DAS1 -> DAS2 file-based phase chain now builds and runs under
DAIMOS, produces output identical to the development assembler for the target
probe, and executes the generated DXR successfully.

Extend that target regression to cover the remaining complex source paths:

- nested includes;
- macros and nested macro invocation;
- ".REPT", ".IRP", and ".IRPC" expansion;
- failure propagation and private ".D2R" cleanup on phase errors;
- larger source/output equivalence cases;
- measured runtime stack/high-water behavior in addition to the static process
  image budgets.

## 2. Evaluate optional phase-pipe transport

The file-based "DASIR2" transport is the proven low-memory path. Measure whether
using a DAIMOS pipe between DAS1 and DAS2 provides a useful speed improvement.
Add "-P" support to the DAIMOS-resident driver only if that benefit justifies
the additional code and resident-memory cost; otherwise retain the simpler
file transport.
