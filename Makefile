PREFIX ?= /usr/local
PDP10_PREFIX = ${PREFIX}
BINDIR = ${PDP10_PREFIX}/bin

CC = cc
CFLAGS = -O2
HOST_CPPFLAGS = -DDAS_HOST
LN = ln -sf
RM = rm -f
RMR = rm -rf

BINARIES = das das2 dxrcheck dxrconvert s6filter s6text
ALIAS = pdp10-dec-none-as
PROGRAMS = ${BINARIES} ${ALIAS}
.PHONY: all manual-check native native-driver native-phases install uninstall clean help FORCE

DAIMOS_REPO ?= ../DAIMOS
NATIVE_BUILD_DIR ?= build-native-v1
PDP10_KCC ?= ${PDP10_PREFIX}/bin/kcc
PDP10_DLINK ?= ${PDP10_PREFIX}/bin/dlink
NATIVE_DAS ?= ./das
NATIVE_KCCFLAGS ?= -Pgnu99 -O -x=pdp6 -m=gas

# All resident DAS images use KCC.  The native profile omits the host-only
# peephole optimizer and phase 1 avoids phase-2-only instruction decoding.
# Both independently enforced resident image ceilings are strict; the
# current KCC image sizes still exceed them and need further reduction.
SIXMD_CHECK ?= ${PDP10_PREFIX}/bin/sixmd-check
MANUAL = DAS.SIXMD
MANUALDIR ?= ${PDP10_PREFIX}/share/daimos/manual
NATIVE_CPPFLAGS = \
	-I${DAIMOS_REPO}/system/kernel/boot \
	-I${DAIMOS_REPO}/system/kernel/core \
	-I${DAIMOS_REPO}/system/kernel/drivers \
	-I${DAIMOS_REPO}/system/kernel/fs \
	-I${DAIMOS_REPO}/system/kernel/mm \
	-I${DAIMOS_REPO}/system/kernel/modules \
	-I${DAIMOS_REPO}/system/kernel/proc \
	-I${DAIMOS_REPO}/system/kernel/storage \
	-I${DAIMOS_REPO}/userland/libc \
	-I${PDP10_PREFIX}/include
NATIVE_COMMON_OBJS = \
	${NATIVE_BUILD_DIR}/crt0-v1.dobj \
	${NATIVE_BUILD_DIR}/syscall-v1.dobj \
	${NATIVE_BUILD_DIR}/syscall-helpers-v1.dobj

all: manual-check ${PROGRAMS}

das: das.c das_native_runtime.h
	${CC} ${CFLAGS} ${HOST_CPPFLAGS} -o $@ das.c

das2: das.c das_native_runtime.h
	${CC} ${CFLAGS} ${HOST_CPPFLAGS} -DDAS_PHASE2_PROGRAM -o $@ das.c

dxrcheck: dxrcheck.c
	${CC} ${CFLAGS} -o $@ dxrcheck.c

dxrconvert: dxrconvert.c
	${CC} ${CFLAGS} -o $@ dxrconvert.c

s6filter: s6filter.c
	${CC} ${CFLAGS} -o $@ s6filter.c

s6text: s6text.c
	${CC} ${CFLAGS} -o $@ s6text.c

${ALIAS}: das
	${LN} das ${ALIAS}

manual-check: ${MANUAL}
	@test -x "${SIXMD_CHECK}" || { echo "missing SIXMD validator: ${SIXMD_CHECK}" >&2; exit 1; }
	${SIXMD_CHECK} ${MANUAL} DAS

native: manual-check native-driver native-phases

native-driver: ${NATIVE_BUILD_DIR}/das.dxr

native-phases: ${NATIVE_BUILD_DIR}/das1.dxr ${NATIVE_BUILD_DIR}/das2.dxr

# Non-installable monolithic reference for the overlay migration.  Its
# linked size exceeds the PDP-6 DAS memory gate; do not make it the
# default native target or stage it into a DAIMOS guest.
.PHONY: native-single-reference-v1
native-single-reference-v1: manual-check ${NATIVE_BUILD_DIR}/das-single-reference-v1.dxr

${NATIVE_BUILD_DIR}/das-single-reference-v1.s: das_native.c das.c das_native_runtime.h ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -S $< -o $@

${NATIVE_BUILD_DIR}/das-single-reference-v1.dobj: ${NATIVE_BUILD_DIR}/das-single-reference-v1.s das
	${NATIVE_DAS} -F -C -L ${NATIVE_BUILD_DIR}/das-single-reference-v1.labels -O $@ $<

${NATIVE_BUILD_DIR}/das-single-reference-v1.dxr: ${NATIVE_BUILD_DIR}/das-single-reference-v1.dobj ${NATIVE_COMMON_OBJS}
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o $@ \
		-M ${NATIVE_BUILD_DIR}/das-single-reference-v1.map ${NATIVE_COMMON_OBJS} $<

# Standalone resident overlay loader. The current native DAS executable
# does not yet link it; keep this object available for staged integration.
.PHONY: native-overlay-loader-v1
native-overlay-loader-v1: ${NATIVE_BUILD_DIR}/das-overlay-loader-v1.dobj

${NATIVE_BUILD_DIR}/das-overlay-loader-v1.s: das_overlay_v1.c das_overlay_v1.h ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -S $< -o $@

${NATIVE_BUILD_DIR}/das-overlay-loader-v1.dobj: ${NATIVE_BUILD_DIR}/das-overlay-loader-v1.s das
	${NATIVE_DAS} -F -C -O $@ $<

# Independently linked DAS stages. The experimental bundle has a static 16K gate;
# actual DAS physical high-water is still a separate acceptance gate.
NATIVE_OVERLAY_WINDOW ?= 10512
NATIVE_OVERLAY_DIR ?= ${NATIVE_BUILD_DIR}/overlay-v4-${NATIVE_OVERLAY_WINDOW}
NATIVE_OVERLAY_NAMES = layout prepare emit finish cold setup
NATIVE_OVERLAY_OBJS = $(addprefix ${NATIVE_OVERLAY_DIR}/,$(addsuffix -v1.dobj,${NATIVE_OVERLAY_NAMES}))
NATIVE_OVERLAY_INPUTS = das_native_stage_v1.c das.c das_native_runtime.h das_overlay_v1.h ${PDP10_KCC}
.PHONY: native-overlay-objects-v4 native-overlay-bundle-v4
native-overlay-objects-v4: ${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr ${NATIVE_OVERLAY_OBJS}

${NATIVE_OVERLAY_DIR}/resident-v1.s: ${NATIVE_OVERLAY_INPUTS}
	mkdir -p ${NATIVE_OVERLAY_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -DDAS_NATIVE_STAGE=0 -DDAS_NATIVE_WINDOW_WORDS=${NATIVE_OVERLAY_WINDOW} -S $< -o $@

${NATIVE_OVERLAY_DIR}/layout-v1.s: private STAGE_ID=1
${NATIVE_OVERLAY_DIR}/prepare-v1.s: private STAGE_ID=2
${NATIVE_OVERLAY_DIR}/emit-v1.s: private STAGE_ID=3
${NATIVE_OVERLAY_DIR}/finish-v1.s: private STAGE_ID=4
${NATIVE_OVERLAY_DIR}/cold-v1.s: private STAGE_ID=5
${NATIVE_OVERLAY_DIR}/setup-v1.s: private STAGE_ID=6
$(addprefix ${NATIVE_OVERLAY_DIR}/,$(addsuffix -v1.s,${NATIVE_OVERLAY_NAMES})): ${NATIVE_OVERLAY_DIR}/%-v1.s: ${NATIVE_OVERLAY_INPUTS}
	mkdir -p ${NATIVE_OVERLAY_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -DDAS_NATIVE_STAGE=${STAGE_ID} -S $< -o $@
	printf '\n\t.entry das_%s_entry_v1\n' '$*' >> $@

${NATIVE_OVERLAY_DIR}/%-v1.dobj: ${NATIVE_OVERLAY_DIR}/%-v1.s das
	${NATIVE_DAS} -F -C -L ${NATIVE_OVERLAY_DIR}/$*-v1.labels -O $@ $<

${NATIVE_OVERLAY_DIR}/placeholder-v1.s: das_overlay_pack_v1.py
	mkdir -p ${NATIVE_OVERLAY_DIR}
	python3 $< --placeholder $@ --count 6

${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr: ${NATIVE_OVERLAY_DIR}/resident-v1.dobj ${NATIVE_BUILD_DIR}/das-overlay-loader-v1.dobj ${NATIVE_OVERLAY_DIR}/placeholder-v1.dobj ${NATIVE_COMMON_OBJS}
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o $@ -M ${NATIVE_OVERLAY_DIR}/resident-pre-v1.map \
		${NATIVE_COMMON_OBJS} $< ${NATIVE_BUILD_DIR}/das-overlay-loader-v1.dobj ${NATIVE_OVERLAY_DIR}/placeholder-v1.dobj

# Every attempt gets a unique directory. A failed gate leaves no published
# executable/bundle pair. No production installation is performed.
native-overlay-bundle-v4: native-overlay-objects-v4
	@set -eu; work=$$(mktemp -d '${NATIVE_OVERLAY_DIR}/bundle-v4.XXXXXX'); \
	ok=0; trap 'if [ "$$ok" = 0 ]; then rm -rf "$$work"; fi' 0; \
	trap 'exit 1' 1 2 3 15; \
	python3 das_overlay_pack_v1.py --max-user-words 15360 --capacity ${NATIVE_OVERLAY_WINDOW} \
	    --resident-map ${NATIVE_OVERLAY_DIR}/resident-pre-v1.map \
	    --resident-image ${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr \
	    --dlink ${PDP10_DLINK} --out "$$work/overlays" ${NATIVE_OVERLAY_OBJS}; \
	${NATIVE_DAS} -F -C -O "$$work/manifest-v4.dobj" "$$work/overlays/manifest-v1.s"; \
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o "$$work/das-overlay-v4.dxr" \
	    -M "$$work/das-overlay-v4.map" ${NATIVE_COMMON_OBJS} \
	    ${NATIVE_OVERLAY_DIR}/resident-v1.dobj ${NATIVE_BUILD_DIR}/das-overlay-loader-v1.dobj \
	    "$$work/manifest-v4.dobj"; \
	python3 das_overlay_pack_v1.py --max-user-words 15360 --verify-bundle "$$work/overlays/DOVL01" \
	    --resident-map ${NATIVE_OVERLAY_DIR}/resident-pre-v1.map \
	    --resident-image ${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr \
	    --final-map "$$work/das-overlay-v4.map" --final-image "$$work/das-overlay-v4.dxr"; \
	ok=1; printf 'DAS overlay reference: %s\n' "$$work"

${NATIVE_BUILD_DIR}/das-driver-v1.s: das_native_driver.c ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -S $< -o $@

${NATIVE_BUILD_DIR}/das1-v1.s: das_native1.c das.c das_native_runtime.h ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -S $< -o $@

${NATIVE_BUILD_DIR}/das2-v1.s: das_native2.c das.c das_native_runtime.h ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -S $< -o $@

${NATIVE_BUILD_DIR}/das-driver-v1.dobj: ${NATIVE_BUILD_DIR}/das-driver-v1.s das
	${NATIVE_DAS} -F -C -O $@ $<

${NATIVE_BUILD_DIR}/das1-v1.dobj: ${NATIVE_BUILD_DIR}/das1-v1.s das
	${NATIVE_DAS} -F -C -O $@ $<

${NATIVE_BUILD_DIR}/das2-v1.dobj: ${NATIVE_BUILD_DIR}/das2-v1.s das
	${NATIVE_DAS} -F -C -O $@ $<

${NATIVE_BUILD_DIR}/crt0-v1.dobj: ${DAIMOS_REPO}/userland/libc/crt0.s das
	mkdir -p ${NATIVE_BUILD_DIR}
	${NATIVE_DAS} -F -C -O $@ $<

${NATIVE_BUILD_DIR}/syscall-v1.dobj: ${DAIMOS_REPO}/userland/libc/syscall.s das
	mkdir -p ${NATIVE_BUILD_DIR}
	${NATIVE_DAS} -F -C -O $@ $<

${NATIVE_BUILD_DIR}/syscall-helpers-v1.dobj: ${DAIMOS_REPO}/userland/libc/syscall_helpers.s das
	mkdir -p ${NATIVE_BUILD_DIR}
	${NATIVE_DAS} -F -C -O $@ $<

${NATIVE_BUILD_DIR}/das.dxr: ${NATIVE_BUILD_DIR}/das-driver-v1.dobj ${NATIVE_COMMON_OBJS}
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o $@ \
		-M ${NATIVE_BUILD_DIR}/das-v1.map ${NATIVE_COMMON_OBJS} \
		${NATIVE_BUILD_DIR}/das-driver-v1.dobj

${NATIVE_BUILD_DIR}/das1.dxr: ${NATIVE_BUILD_DIR}/das1-v1.dobj ${NATIVE_COMMON_OBJS}
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o $@ \
		-M ${NATIVE_BUILD_DIR}/das1-v1.map ${NATIVE_COMMON_OBJS} \
		${NATIVE_BUILD_DIR}/das1-v1.dobj

${NATIVE_BUILD_DIR}/das2.dxr: ${NATIVE_BUILD_DIR}/das2-v1.dobj ${NATIVE_COMMON_OBJS}
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o $@ \
		-M ${NATIVE_BUILD_DIR}/das2-v1.map ${NATIVE_COMMON_OBJS} \
		${NATIVE_BUILD_DIR}/das2-v1.dobj

install: all
	$(MAKE) install-built-v1

.PHONY: install-built-v1
install-built-v1:
	mkdir -p "${DESTDIR}${BINDIR}"
	for f in ${BINARIES}; do \
		install -m 755 "$$f" "${DESTDIR}${BINDIR}/$$f" || exit 1; \
	done
	cd "${DESTDIR}${BINDIR}" && ${LN} das ${ALIAS}
	mkdir -p "${DESTDIR}${MANUALDIR}"
	rm -f "${DESTDIR}${MANUALDIR}/DAS.SIXMD"
	cp "${MANUAL}" "${DESTDIR}${MANUALDIR}/DAS.SIXMD"
	chmod 444 "${DESTDIR}${MANUALDIR}/DAS.SIXMD"

uninstall:
	for f in ${PROGRAMS}; do \
		${RM} "${DESTDIR}${BINDIR}/$$f"; \
	done

clean:
	${RM} ${PROGRAMS} *.o \
		das-native.s das-native.dxr.words \
		das1-native.s das1-native.dxr.words \
		das2-native.s das2-native.dxr.words
	${RMR} ${NATIVE_BUILD_DIR}

help:
	@echo "DAS"
	@echo ""
	@echo "  make            build host tools"
	@echo "  make install    install host tools"
	@echo "  make native     build native DAS, DAS1 and DAS2 DXR images"
	@echo "  make manual-check validate the authoritative SIXMD manual"
	@echo "  make native-driver build the public native DAS phase driver"
	@echo "  make native-phases build private native DAS1/DAS2 images"
	@echo "  make native-single-reference-v1  build oversized, non-installable overlay reference"
	@echo "  make native-overlay-loader-v1    build the standalone resident loader object"
	@echo "  make native-overlay-objects-v4   build non-installable DAS stage objects"
	@echo "  make native-overlay-bundle-v4    build and verify experimental DAS/DOVL01"
	@echo "  make uninstall  remove installed host tools"
	@echo "  make clean      remove generated files"
	@echo ""
	@echo "Variables:"
	@echo "  PREFIX          default /usr/local"
	@echo "  PDP10_PREFIX    default PREFIX"
	@echo "  BINDIR          default PDP10_PREFIX/bin"
	@echo "  DESTDIR         optional staged-install root"
	@echo "  CC              C99 compiler command"
	@echo "  CFLAGS          compiler flags"
	@echo "  DAIMOS_REPO     current DAIMOS source tree, default ../DAIMOS"
	@echo "  NATIVE_BUILD_DIR versioned native output directory"
	@echo "  PDP10_KCC       current DAIMOS KCC used for all resident DAS images"
	@echo "  PDP10_DLINK     DOBJ linker"
	@echo "  NATIVE_KCCFLAGS KCC flags for all resident DAS images"

FORCE:
