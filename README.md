# DAS

DAS is the memory-conscious PDP-6/PDP-10 assembler for DAIMOS. It accepts
GAS-style assembly and emits directly loadable DXR images or relocatable
DOBJ objects for DLINK. Symbols, literals, expanded source and intermediate
records use bounded resident state with scratch-file backing.

## Build and installation

A host build requires a C compiler and GNU make.
Use a matched toolchain in PDP10_PREFIX:

```sh
make
make install
```

The public host commands are das, dxrcheck, dxrconvert, s6filter
and s6text.
PDP10_PREFIX is taken from the environment or defaults to PREFIX
(/usr/local). Installation never builds executables. Use sudo make
install PDP10_PREFIX="$PDP10_PREFIX" only if the destination requires it.
The Unix command manuals are installed in share/man/man1 (relative to
the prefix). Read them with `man das`, `man s6text`, etc., or
`man -l das.1`. DAS.SIXMD is installed separately for DAIMOS image
construction. Draft SIXMD manuals for future native utilities are
not installed.
Both destinations support DESTDIR, MANDIR and MANUALDIR as appropriate.
After editing a manual, validate it directly (substitute its filename):

```sh
"$PDP10_PREFIX/bin/sixmd-check" DAS.SIXMD DAS
mandoc -Tlint das.1
```

The native build on Unix requires current KCC, DLINK, OVLPACK from
daimos-tools, and DAIMOS headers. OVLPACK creates the matching overlay
bundle and manifest and checks the final memory layout. The DAS build
no longer requires Python. Native self-hosting additionally requires
the pending native OVLPACK and linker integration.


```sh
make native PDP10_PREFIX="$PDP10_PREFIX" DAIMOS_REPO=../DAIMOS
```

It publishes build-native/das.dxr and build-native/DOVL only after the
14336-word rounded user-extent gate and exact manifest relink check pass.
Install the matching pair through the DAIMOS boot-image build:

- /OPTION/BASE/EXEC/DAS
- /OPTION/BASE/LIBEXEC/DAS/DOVL

## Usage

```sh
das -O example.dxr example.s
das -C -O example.dobj example.s
das -A -C -O example.dobj example.a7
```

The last form selects packed ASCII7 input on DAIMOS; on the host -A
selects ordinary ASCII. Native input defaults to S6REC; the host detects
ASCII/S6REC automatically. -S forces S6REC.

The default accepts the supported instruction set. -K restricts it to the
historical DAIMOS integer profile including privileged kernel I/O.
-O selects output. DAS does not rewrite or remove source instructions.
-U reserves UTF-9 input (TODO); it currently fails with a diagnostic
without producing output. Host-only -P pipes DXR
phases (not DOBJ), -M reports memory use, and -L writes a label map.

-T selects a scratch directory, then DAS_SCRATCH is consulted.
Native DAS defaults to /SCRATCH and refuses preexisting work names.
The host retains its normal temporary-file policy.

Ordinary data expressions default to decimal; instruction effective
addresses, bracket literals and .BLOCK counts default to octal. .BLOCK
counts words; .SPACE counts four storage units per word, rounded up.
Symbols preserve up to 63 ASCII characters; macro names up to 62.
Longer names are rejected, not truncated.

For counted KA10 hardware read-in, dxrconvert supports
`--ka10-readin -b 060 loader.dxr loader.pt`. The output is IOWD,
relocated initialized words and final JRST, without software RIM checksum.
See the manual for restrictions.

## Output formats

- DXR (default): directly loadable DAIMOS executable. Three-word header
  (entry, image/BSS sizes and flags, TEXT,,STACK), initialized image
  and relocation bitmap. The loader relocates addresses and allocates
  BSS and stack.
- DOBJ (-C): relocatable linker input containing sections, definitions,
  imports and relocation records. DLINK combines objects and resolves
  references to produce a DXR. DOBJ1 is the normal format; DOBJ3 supports
  full-word relocation, and host DAS also supports DOBJ2 global
  address relocation and explicit integer ABI tags.

## Utilities

| Host command | Purpose | Native DAIMOS manual |
| --- | --- | --- |
| [s6text](s6text.1) | Encode, decode and check S6REC text | [S6TEXT.SIXMD](S6TEXT.SIXMD) (planned) |
| [s6filter](s6filter.1) | Canonicalize compiler/assembly source to S6REC | No separate port committed |
| [dxrcheck](dxrcheck.1) | Check DXR structure and display image/relocations | [DXRCHECK.SIXMD](DXRCHECK.SIXMD) (planned) |
| [dxrconvert](dxrconvert.1) | Convert DXR to absolute simulator or tape load streams | [DXRCONVERT.SIXMD](DXRCONVERT.SIXMD) (planned) |

Native draft manuals describe intended functionality, not available
commands. The native ports remain TODO. Assess merging S6FILTER's
source canonicalization into S6TEXT before creating a separate utility.

## Architecture and documentation

Host DXR uses matched DAS/DAS2 binaries with private DASCTX transport;
native DAS uses one process, six overlays and one fixed window. DASLIN
is the expanded-source stream. The native installation requires only
the matched DAS image and DOVL bundle.

- [das.1](das.1): Unix host assembler manual (section 1).
- [DAS.SIXMD](DAS.SIXMD): native DAIMOS command manual.
- [STATUS.md](STATUS.md): current implementation and qualification state.
- [TODO.md](TODO.md): remaining work and acceptance requirements.
- Engineering design, measurements and historical comparisons:
  pdp10-doc/TOOLS/DAS-IMPLEMENTATION.MD and
  pdp10-doc/TOOLCHAIN/DAS-OVERLAYS.MD.

Tests reside in daimos-testkit and the existing pdp10-testkit suites,
not in the production assembler source tree.

## License

MIT; see [LICENSE](LICENSE).
