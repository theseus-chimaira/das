# DAS status

Current source/build qualification: 2026-12-14. This is a snapshot of
the current implementation, not a cumulative experiment log.
See TODO.md for open work and DAS.SIXMD for the command contract.

## Architecture

Host DXR assembly uses matched DAS/DAS2 binaries and private DASCTX
transport; host DOBJ assembly is in-process. Native DAS uses one
process, six overlays and one fixed window with a matching DOVL bundle.
DASLIN is the expanded-source stream. Instruction rewriting is removed;
the public -F option is an accepted no-op. The old native phase
executables and older overlay identities are retired.

All current source and generated artifact names are canonical.
The ignored legacy build and stale Python cache were moved out of the
checkout; their 52 files remain preserved privately.

## Current native build

The private build used current KCC, DLINK and DAIMOS headers, with
-Pgnu99 -O -x=pdp6 -m=gas. All sizes below are decimal 36-bit words.

| Component | Words |
| --- | ---: |
| Initialized image | 2073 |
| BSS (includes overlay window) | 10579 |
| Stack reserve | 1024 |
| Origin | 16 |
| Logical extent | 13692 |
| Rounded user allocation | 14336 |
| Overlay window | 10048 |
| Protected tail | 273 |
| DOVL bundle on disk | 39616 |

The unchanged 14K user-extent gate and exact manifest relink check
pass. Another 380 logical words must be saved to reach 13K at the
same stack reserve. The full 16K attributed physical peak has not
been measured for this build; historical guest/stack observations
are not current acceptance.

## Regression status

Fresh host and native builds pass after removing the build/install
wrappers and manual-check dependencies. The native DAS/DOVL pair is
byte-identical to the previous qualified build. Installation and
uninstallation pass in a staged prefix; installation refuses missing
binaries without invoking a compiler. Manual SIXMD and mandoc lint
checks pass independently. No dedicated manual test target is needed.
Eight of eleven replayed host suites pass: fast input/parser tests,
phase IR, phase transport, DOBJ linking, S6FILTER, S6TEXT, long
identifiers and WORD36. The stream suite, full host suite and BYTE
label-expression oracle stop at obsolete two-word DXR header
expectations; migration and full replay remain open. No assembler
defect is demonstrated by those three failures. Native guest acceptance
and the complete independent opcode oracle are not yet replayed.

Native DAS SHA-256:
0c3e3dccce90edae42247036a8615e51abd38f99d0af3b5854e124d88e824fbb

DOVL SHA-256:
4c689960b41ec5dd881edf803ae9a8e209514e21a744cafb8d890e2a91dbd29c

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
