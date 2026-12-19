# DAS status

Current source/build qualification: 2026-12-19. This is a snapshot of
the current implementation, not a cumulative experiment log.
See TODO.md for open work and DAS.SIXMD for the command contract.

## Architecture

Host DXR assembly uses matched DAS/DAS2 binaries and private DASCTX
transport; host DOBJ assembly is in-process. Native DAS uses one
process, six overlays and one fixed window with a matching DOVL bundle.
DASLIN is the expanded-source stream. Instruction rewriting is removed;
the public -F option is an accepted no-op. The retired strict-base option is no
longer accepted; -K retains the kernel profile. -U is a UTF-9 stub
that reports an error without assembling or writing output. The old native phase
executables and older overlay identities are retired.

All current source and generated artifact names are canonical.
The ignored legacy build and stale Python cache were moved out of the
checkout; their 52 files remain preserved privately.

## Current native build

The private build used current KCC, DLINK and DAIMOS headers, with
-Pgnu99 -O -x=pdp6 -m=gas. All sizes below are decimal 36-bit words.

| Component | Words |
| --- | ---: |
| Initialized image | 2170 |
| BSS (includes overlay window) | 10582 |
| Stack reserve | 1024 |
| Origin | 16 |
| Logical extent | 13792 |
| Rounded user allocation | 14336 |
| Overlay window | 10048 |
| Protected tail | 273 |
| DOVL bundle on disk | 39557 |

The unchanged 14K user-extent gate and exact manifest relink check
pass. Another 480 logical words must be saved to reach 13K at the
same stack reserve. The full 16K attributed physical peak has not
been measured for this build; historical guest/stack observations
are not current acceptance.

## Regression status

The weak-binding bundle retains the 10048-word window and 273-word
protected tail. Layout uses 9726 and cold uses 9730 words, below the
9775-word live-tail limit. Text packing and unpacking share a resident
implementation. The native weak-symbol and direct POINT pointer
relocations pass in a PDP-6 DAIMOS guest: two objects and two linked
DXR images exactly match host references and D6FS is CLEAN after HALT.
See daimos-testkit/tests/validation/das-weak-binding/run.sh.

Fresh host and native builds pass after removing the build/install
wrappers and manual-check dependencies. The earlier build-only cleanup preserved the native pair byte-for-byte.
The subsequent input-option change rebuilds the matching pair and
retains its 14336-word allocation. Installation and
uninstallation pass in a staged prefix; installation refuses missing
binaries without invoking a compiler. Manual SIXMD and mandoc lint
checks pass independently. No dedicated manual test target is needed.
The current fast suite passes with the retired option rejected and
the UTF-9 stub refusing to overwrite an existing output. Host file,
pipe and DOBJ paths refuse -U and -B without creating output;
the legacy -b spelling is also rejected. Six old/new image/object
comparisons and three retained kernel-profile rejection checks pass.
The native stub is build-qualified; execution in a native guest
remains open. Historical strict-profile oracles still require their
original assembler; the active full suite still needs DXR migration.

Eight of eleven previously replayed host suites pass: fast input/parser tests,
phase IR, phase transport, DOBJ linking, S6FILTER, S6TEXT, long
identifiers and WORD36. The stream suite, full host suite and BYTE
label-expression oracle stop at obsolete two-word DXR header
expectations; migration and full replay remain open. No assembler
defect is demonstrated by those three failures. Native guest acceptance
and the complete independent opcode oracle are not yet replayed.

Native DAS SHA-256:
10dbc3ec20931a150945dd1edc57cdd5237b7df1f2ac9cadcaa7438f8a54b679

DOVL SHA-256:
0b941e8a52af0c5e1b04d2be757b26338115121a07f589e839e9eb196dfcef6d

## Historical evidence

- pdp10-doc/TOOLCHAIN/DAS-OVERLAYS.MD
- pdp10-doc/TOOLCHAIN/DAS-NATIVE-MEMORY.MD
- pdp10-doc/TOOLCHAIN/DAS-LONG-IDENTIFIERS.MD
- pdp10-doc/TOOLS/DAS-IMPLEMENTATION.MD
- pdp10-doc/TOOLS/DAS-HISTORICAL-ASSEMBLERS.MD

Earlier detailed TODO/STATUS records remain in Git history, including
the pre-cleanup commit 32ef112. The full local pre-edit documents,
tool fingerprints, build logs and replay logs are retained under
HOME/tmp/das-consolidation.xnLZlQ. No live toolchain installation
was performed by this qualification.

## Utility manuals

The four public host utilities s6text, s6filter, dxrcheck and
dxrconvert have individual Unix section-1 manuals. The install and
uninstall rules handle all five public Unix manuals, including DAS.
S6TEXT, DXRCHECK and DXRCONVERT have explicitly provisional native
SIXMD manuals; these are not installed until the ports are available.
A separate native S6FILTER port is not committed. All five Unix
manuals pass mandoc lint and render; all four SIXMD files pass the
manual validator. Staged installation/uninstallation, existing
S6TEXT/S6FILTER regressions, DXR inspection and five conversion
modes pass. No utility implementation or native runtime change.

## Shared overlay packer

The DAS build uses the installed OVLPACK C utility from daimos-tools.
The old Python packer was removed. Fresh host-driven native DAS/DOVL
is byte-identical to the previous input-option build: six overlays,
10048-word window, 39641-word bundle and 14336-word rounded user
allocation. Placeholder, all linked overlay images/maps, final
manifest and DOVL match the Python reference exactly. Existing
static/dynamic window regressions and all 15 negative controls pass.
Native OVLPACK execution and full self-hosting remain open. The
three experimental DSH overlay builds fail earlier at an undefined
dsh_parse_reader during resident linking, not in OVLPACK.
