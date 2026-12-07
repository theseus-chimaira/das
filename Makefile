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

# Native DAS uses KCC with a resident dispatcher and six overlays.
# The native profile omits the host-only peephole optimizer.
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

# Public native build: an independently verified matched resident/bundle pair.
native: manual-check ${NATIVE_BUILD_DIR}/das.dxr ${NATIVE_BUILD_DIR}/DOVL02

native-driver: ${NATIVE_BUILD_DIR}/das-legacy-driver-v1.dxr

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

# Resident overlay loader, also available independently for SIMH tests.
.PHONY: native-overlay-loader-v1
native-overlay-loader-v1: ${NATIVE_BUILD_DIR}/das-overlay-loader-v1.dobj

${NATIVE_BUILD_DIR}/das-overlay-loader-v1.s: das_overlay_v1.c das_overlay_v1.h ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -S $< -o $@

${NATIVE_BUILD_DIR}/das-overlay-loader-v1.dobj: ${NATIVE_BUILD_DIR}/das-overlay-loader-v1.s das
	${NATIVE_DAS} -F -C -O $@ $<

# DOVL02 uses inline checked records and a known file cursor.
${NATIVE_BUILD_DIR}/das-overlay-loader-v2.s: das_overlay_v1.c das_overlay_v1.h ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -DDAS_OVL_STREAM_V2 -S $< -o $@

${NATIVE_BUILD_DIR}/das-overlay-loader-v2.dobj: ${NATIVE_BUILD_DIR}/das-overlay-loader-v2.s das
	${NATIVE_DAS} -F -C -O $@ $<

# Independently linked native stages; strict 14K user extent gate.
NATIVE_OVERLAY_WINDOW ?= 10048
NATIVE_LAYOUT_TAIL_WORDS = 273
NATIVE_LIVE_TAIL = --live-tail 0:${NATIVE_LAYOUT_TAIL_WORDS} --live-tail 4:${NATIVE_LAYOUT_TAIL_WORDS}
NATIVE_OVERLAY_DIR ?= ${NATIVE_BUILD_DIR}/overlay-v19-${NATIVE_OVERLAY_WINDOW}-tail${NATIVE_LAYOUT_TAIL_WORDS}
NATIVE_OVERLAY_NAMES = layout prepare emit finish cold setup
NATIVE_OVERLAY_OBJS = $(addprefix ${NATIVE_OVERLAY_DIR}/,$(addsuffix -v1.dobj,${NATIVE_OVERLAY_NAMES}))
NATIVE_OVERLAY_INPUTS = das_native_stage_v1.c Makefile das.c das_native_runtime.h das_overlay_v1.h ${PDP10_KCC}
.PHONY: native-overlay-objects-v19 native-overlay-bundle-v19
native-overlay-objects-v19: ${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr ${NATIVE_OVERLAY_OBJS}

${NATIVE_OVERLAY_DIR}/resident-v1.s: ${NATIVE_OVERLAY_INPUTS}
	mkdir -p ${NATIVE_OVERLAY_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -DDAS_OVL_STREAM_V2 -DDAS_NATIVE_STAGE=0 -DDAS_NATIVE_WINDOW_WORDS=${NATIVE_OVERLAY_WINDOW} -DDAS_LAYOUT_TAIL_WORDS=${NATIVE_LAYOUT_TAIL_WORDS} -S $< -o $@

${NATIVE_OVERLAY_DIR}/layout-v1.s: private STAGE_ID=1
${NATIVE_OVERLAY_DIR}/prepare-v1.s: private STAGE_ID=2
${NATIVE_OVERLAY_DIR}/emit-v1.s: private STAGE_ID=3
${NATIVE_OVERLAY_DIR}/finish-v1.s: private STAGE_ID=4
${NATIVE_OVERLAY_DIR}/cold-v1.s: private STAGE_ID=5
${NATIVE_OVERLAY_DIR}/setup-v1.s: private STAGE_ID=6
$(addprefix ${NATIVE_OVERLAY_DIR}/,$(addsuffix -v1.s,${NATIVE_OVERLAY_NAMES})): ${NATIVE_OVERLAY_DIR}/%-v1.s: ${NATIVE_OVERLAY_INPUTS}
	mkdir -p ${NATIVE_OVERLAY_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -DDAS_OVL_STREAM_V2 -DDAS_NATIVE_STAGE=${STAGE_ID} -DDAS_NATIVE_WINDOW_WORDS=${NATIVE_OVERLAY_WINDOW} -DDAS_LAYOUT_TAIL_WORDS=${NATIVE_LAYOUT_TAIL_WORDS} -S $< -o $@
	printf '\n\t.entry das_%s_entry_v1\n' '$*' >> $@

${NATIVE_OVERLAY_DIR}/%-v1.dobj: ${NATIVE_OVERLAY_DIR}/%-v1.s das
	${NATIVE_DAS} -F -C -L ${NATIVE_OVERLAY_DIR}/$*-v1.labels -O $@ $<

${NATIVE_OVERLAY_DIR}/placeholder-v1.s: das_overlay_pack_v1.py
	mkdir -p ${NATIVE_OVERLAY_DIR}
	python3 $< --placeholder $@ --count 6

${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr: ${NATIVE_OVERLAY_DIR}/resident-v1.dobj ${NATIVE_BUILD_DIR}/das-overlay-loader-v2.dobj ${NATIVE_OVERLAY_DIR}/placeholder-v1.dobj ${NATIVE_COMMON_OBJS}
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o $@ -M ${NATIVE_OVERLAY_DIR}/resident-pre-v1.map \
		${NATIVE_COMMON_OBJS} $< ${NATIVE_BUILD_DIR}/das-overlay-loader-v2.dobj ${NATIVE_OVERLAY_DIR}/placeholder-v1.dobj

# Every attempt gets a unique directory. Verify the pair before publishing
# either output. The runtime manifest rejects mismatched pairs.
native-overlay-bundle-v19: native-overlay-objects-v19
	$(MAKE) publish-native-v19 NATIVE_PUBLISH=0

.PHONY: publish-native-v19
NATIVE_PUBLISH ?= 1
# Grouped outputs: either missing member forces a verified relink.
${NATIVE_BUILD_DIR}/das.dxr ${NATIVE_BUILD_DIR}/DOVL02 &: ${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr ${NATIVE_OVERLAY_OBJS} das_overlay_pack_v1.py Makefile
	$(MAKE) publish-native-v19

publish-native-v19:
	@set -eu; work=$$(mktemp -d '${NATIVE_OVERLAY_DIR}/bundle-v19.XXXXXX'); \
	ok=0; trap 'if [ "$$ok" = 0 ]; then rm -rf "$$work"; fi' 0; \
	trap 'exit 1' 1 2 3 15; \
	python3 das_overlay_pack_v1.py --max-user-words 14336 --stream-order 5,0,1,2,3,4 ${NATIVE_LIVE_TAIL} --capacity ${NATIVE_OVERLAY_WINDOW} \
	    --resident-map ${NATIVE_OVERLAY_DIR}/resident-pre-v1.map \
	    --resident-image ${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr \
	    --dlink ${PDP10_DLINK} --out "$$work/overlays" ${NATIVE_OVERLAY_OBJS}; \
	${NATIVE_DAS} -F -C -O "$$work/manifest-v19.dobj" "$$work/overlays/manifest-v1.s"; \
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o "$$work/das-overlay-v19.dxr" \
	    -M "$$work/das-overlay-v19.map" ${NATIVE_COMMON_OBJS} \
	    ${NATIVE_OVERLAY_DIR}/resident-v1.dobj ${NATIVE_BUILD_DIR}/das-overlay-loader-v2.dobj \
	    "$$work/manifest-v19.dobj"; \
	python3 das_overlay_pack_v1.py --max-user-words 14336 --stream-order 5,0,1,2,3,4 ${NATIVE_LIVE_TAIL} --verify-bundle "$$work/overlays/DOVL02" \
	    --resident-map ${NATIVE_OVERLAY_DIR}/resident-pre-v1.map \
	    --resident-image ${NATIVE_OVERLAY_DIR}/resident-pre-v1.dxr \
	    --final-map "$$work/das-overlay-v19.map" --final-image "$$work/das-overlay-v19.dxr"; \
	if [ "${NATIVE_PUBLISH}" = 1 ]; then \
	    cp "$$work/das-overlay-v19.dxr" "$$work/das.dxr"; \
	    cp "$$work/overlays/DOVL02" "$$work/DOVL02"; \
	    cp "$$work/das-overlay-v19.map" "$$work/das-v19.map"; \
	    mv "$$work/das-v19.map" "${NATIVE_BUILD_DIR}/das-v19.map"; \
	    mv "$$work/DOVL02" "${NATIVE_BUILD_DIR}/DOVL02"; \
	    mv "$$work/das.dxr" "${NATIVE_BUILD_DIR}/das.dxr"; \
	fi; \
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

${NATIVE_BUILD_DIR}/das-legacy-driver-v1.dxr: ${NATIVE_BUILD_DIR}/das-driver-v1.dobj ${NATIVE_COMMON_OBJS}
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
	@echo "  make native     build native DAS and matching DOVL02 bundle"
	@echo "  make manual-check validate the authoritative SIXMD manual"
	@echo "  make native-driver build legacy native phase driver (reference only)"
	@echo "  make native-phases build legacy DAS1/DAS2 images (reference only)"
	@echo "  make native-single-reference-v1  build oversized, non-installable overlay reference"
	@echo "  make native-overlay-loader-v1    build the standalone resident loader object"
	@echo "  make native-overlay-objects-v19   build non-installable DAS stage objects"
	@echo "  make native-overlay-bundle-v19    build and verify a separate DAS/DOVL02 pair"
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
