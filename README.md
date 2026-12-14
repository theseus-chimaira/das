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

The host programs are das, das2 (private DXR second phase), dxrcheck,
dxrconvert, s6filter and s6text.
PDP10_PREFIX is taken from the environment or defaults to PREFIX
(/usr/local). Installation never builds executables. Use sudo make
install PDP10_PREFIX="$PDP10_PREFIX" only if the destination requires it.
The Unix command manual is installed in share/man/man1/das.1
(relative to the prefix); read it with `man das` or `man -l das.1`.
DAS.SIXMD is installed separately for DAIMOS image construction.
Both destinations support DESTDIR, MANDIR and MANUALDIR as appropriate.
After editing either manual, validate it directly:

```sh
"$PDP10_PREFIX/bin/sixmd-check" DAS.SIXMD DAS
mandoc -Tlint das.1
```

The native build requires current KCC, DLINK and DAIMOS headers:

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
das -B -O example.dxr example.s
das -C -O example.dobj example.s
das -A -C -O example.dobj example.a7
```

The last form selects packed ASCII7 input on DAIMOS; on the host -A
selects ordinary ASCII. Native input defaults to S6REC; the host detects
ASCII/S6REC automatically. -S forces S6REC.

-B selects the historical DAIMOS integer instruction profile, not a
complete hardware ISA validator; -K also permits the required privileged
I/O instructions. -O selects output. DAS does not rewrite or remove
source instructions. Host-only -P pipes DXR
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
