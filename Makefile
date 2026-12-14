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
.PHONY: all manual-check native install uninstall clean help FORCE

DAIMOS_REPO ?= ../DAIMOS
NATIVE_BUILD_DIR ?= build-native
PDP10_KCC ?= ${PDP10_PREFIX}/bin/kcc
PDP10_DLINK ?= ${PDP10_PREFIX}/bin/dlink
NATIVE_DAS ?= ./das
NATIVE_KCCFLAGS ?= -Pgnu99 -O -x=pdp6 -m=gas

# Native DAS uses KCC with a resident dispatcher and six overlays.
SIXMD_CHECK ?= ${PDP10_PREFIX}/bin/sixmd-check
MANUAL = DAS.SIXMD
MANUALDIR ?= ${PDP10_PREFIX}/share/daimos/manual
HOST_MANUAL = das.1
MANDIR ?= ${PDP10_PREFIX}/share/man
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
	${NATIVE_BUILD_DIR}/crt0.dobj \
	${NATIVE_BUILD_DIR}/syscall.dobj \
	${NATIVE_BUILD_DIR}/syscall-helpers.dobj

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
native: manual-check ${NATIVE_BUILD_DIR}/das.dxr ${NATIVE_BUILD_DIR}/DOVL

# Standalone canonical loader for target tests.
.PHONY: native-overlay-loader
native-overlay-loader: ${NATIVE_BUILD_DIR}/das-overlay-loader.dobj

# DOVL uses inline checked records and a known file cursor.
${NATIVE_BUILD_DIR}/das-overlay-loader.s: das_overlay.c das_overlay.h ${PDP10_KCC}
	mkdir -p ${NATIVE_BUILD_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -S $< -o $@

${NATIVE_BUILD_DIR}/das-overlay-loader.dobj: ${NATIVE_BUILD_DIR}/das-overlay-loader.s das
	${NATIVE_DAS} -C -O $@ $<

# Independently linked native stages; strict 14K user extent gate.
NATIVE_OVERLAY_WINDOW ?= 10048
NATIVE_LAYOUT_TAIL_WORDS = 273
NATIVE_LIVE_TAIL = --live-tail 0:${NATIVE_LAYOUT_TAIL_WORDS} --live-tail 4:${NATIVE_LAYOUT_TAIL_WORDS}
NATIVE_OVERLAY_DIR ?= ${NATIVE_BUILD_DIR}/overlay-${NATIVE_OVERLAY_WINDOW}-tail${NATIVE_LAYOUT_TAIL_WORDS}
NATIVE_OVERLAY_NAMES = layout prepare emit finish cold setup
NATIVE_OVERLAY_OBJS = $(addprefix ${NATIVE_OVERLAY_DIR}/,$(addsuffix .dobj,${NATIVE_OVERLAY_NAMES}))
NATIVE_OVERLAY_INPUTS = das_native_stage.c Makefile das.c das_native_runtime.h das_overlay.h ${PDP10_KCC}
.PHONY: native-overlay-objects native-overlay-bundle
native-overlay-objects: ${NATIVE_OVERLAY_DIR}/resident-pre.dxr ${NATIVE_OVERLAY_OBJS}

${NATIVE_OVERLAY_DIR}/resident.s: ${NATIVE_OVERLAY_INPUTS}
	mkdir -p ${NATIVE_OVERLAY_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -DDAS_NATIVE_STAGE=0 -DDAS_NATIVE_WINDOW_WORDS=${NATIVE_OVERLAY_WINDOW} -DDAS_LAYOUT_TAIL_WORDS=${NATIVE_LAYOUT_TAIL_WORDS} -S $< -o $@

${NATIVE_OVERLAY_DIR}/layout.s: private STAGE_ID=1
${NATIVE_OVERLAY_DIR}/prepare.s: private STAGE_ID=2
${NATIVE_OVERLAY_DIR}/emit.s: private STAGE_ID=3
${NATIVE_OVERLAY_DIR}/finish.s: private STAGE_ID=4
${NATIVE_OVERLAY_DIR}/cold.s: private STAGE_ID=5
${NATIVE_OVERLAY_DIR}/setup.s: private STAGE_ID=6
$(addprefix ${NATIVE_OVERLAY_DIR}/,$(addsuffix .s,${NATIVE_OVERLAY_NAMES})): ${NATIVE_OVERLAY_DIR}/%.s: ${NATIVE_OVERLAY_INPUTS}
	mkdir -p ${NATIVE_OVERLAY_DIR}
	${PDP10_KCC} ${NATIVE_KCCFLAGS} ${NATIVE_CPPFLAGS} -DDAS_NATIVE_STAGE=${STAGE_ID} -DDAS_NATIVE_WINDOW_WORDS=${NATIVE_OVERLAY_WINDOW} -DDAS_LAYOUT_TAIL_WORDS=${NATIVE_LAYOUT_TAIL_WORDS} -S $< -o $@
	printf '\n\t.entry das_%s_entry\n' '$*' >> $@

${NATIVE_OVERLAY_DIR}/%.dobj: ${NATIVE_OVERLAY_DIR}/%.s das
	${NATIVE_DAS} -C -L ${NATIVE_OVERLAY_DIR}/$*.labels -O $@ $<

${NATIVE_OVERLAY_DIR}/placeholder.s: das_overlay_pack.py
	mkdir -p ${NATIVE_OVERLAY_DIR}
	python3 $< --placeholder $@ --count 6

${NATIVE_OVERLAY_DIR}/resident-pre.dxr: ${NATIVE_OVERLAY_DIR}/resident.dobj ${NATIVE_BUILD_DIR}/das-overlay-loader.dobj ${NATIVE_OVERLAY_DIR}/placeholder.dobj ${NATIVE_COMMON_OBJS}
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o $@ -M ${NATIVE_OVERLAY_DIR}/resident-pre.map \
		${NATIVE_COMMON_OBJS} $< ${NATIVE_BUILD_DIR}/das-overlay-loader.dobj ${NATIVE_OVERLAY_DIR}/placeholder.dobj

# Every attempt gets a unique directory. Verify the pair before publishing
# either output. The runtime manifest rejects mismatched pairs.
native-overlay-bundle: native-overlay-objects
	$(MAKE) publish-native NATIVE_PUBLISH=0

.PHONY: publish-native
NATIVE_PUBLISH ?= 1
# Grouped outputs: either missing member forces a verified relink.
${NATIVE_BUILD_DIR}/das.dxr ${NATIVE_BUILD_DIR}/DOVL &: ${NATIVE_OVERLAY_DIR}/resident-pre.dxr ${NATIVE_OVERLAY_OBJS} das_overlay_pack.py Makefile
	$(MAKE) publish-native

publish-native:
	@set -eu; work=$$(mktemp -d '${NATIVE_OVERLAY_DIR}/bundle.XXXXXX'); \
	ok=0; trap 'if [ "$$ok" = 0 ]; then rm -rf "$$work"; fi' 0; \
	trap 'exit 1' 1 2 3 15; \
	python3 das_overlay_pack.py --max-user-words 14336 --stream-order 5,0,1,2,3,4 ${NATIVE_LIVE_TAIL} --capacity ${NATIVE_OVERLAY_WINDOW} \
	    --resident-map ${NATIVE_OVERLAY_DIR}/resident-pre.map \
	    --resident-image ${NATIVE_OVERLAY_DIR}/resident-pre.dxr \
	    --dlink ${PDP10_DLINK} --out "$$work/overlays" ${NATIVE_OVERLAY_OBJS}; \
	${NATIVE_DAS} -C -O "$$work/manifest.dobj" "$$work/overlays/manifest.s"; \
	${PDP10_DLINK} --daimos-uuo-relax -b 020 -o "$$work/das-overlay.dxr" \
	    -M "$$work/das-overlay.map" ${NATIVE_COMMON_OBJS} \
	    ${NATIVE_OVERLAY_DIR}/resident.dobj ${NATIVE_BUILD_DIR}/das-overlay-loader.dobj \
	    "$$work/manifest.dobj"; \
	python3 das_overlay_pack.py --max-user-words 14336 --stream-order 5,0,1,2,3,4 ${NATIVE_LIVE_TAIL} --verify-bundle "$$work/overlays/DOVL" \
	    --resident-map ${NATIVE_OVERLAY_DIR}/resident-pre.map \
	    --resident-image ${NATIVE_OVERLAY_DIR}/resident-pre.dxr \
	    --final-map "$$work/das-overlay.map" --final-image "$$work/das-overlay.dxr"; \
	if [ "${NATIVE_PUBLISH}" = 1 ]; then \
	    cp "$$work/das-overlay.dxr" "$$work/das.dxr"; \
	    cp "$$work/overlays/DOVL" "$$work/DOVL"; \
	    cp "$$work/das-overlay.map" "$$work/das.map"; \
	    mv "$$work/das.map" "${NATIVE_BUILD_DIR}/das.map"; \
	    mv "$$work/DOVL" "${NATIVE_BUILD_DIR}/DOVL"; \
	    mv "$$work/das.dxr" "${NATIVE_BUILD_DIR}/das.dxr"; \
	fi; \
	ok=1; printf 'DAS overlay reference: %s\n' "$$work"

${NATIVE_BUILD_DIR}/crt0.dobj: ${DAIMOS_REPO}/userland/libc/crt0.s das
	mkdir -p ${NATIVE_BUILD_DIR}
	${NATIVE_DAS} -C -O $@ $<

${NATIVE_BUILD_DIR}/syscall.dobj: ${DAIMOS_REPO}/userland/libc/syscall.s das
	mkdir -p ${NATIVE_BUILD_DIR}
	${NATIVE_DAS} -C -O $@ $<

${NATIVE_BUILD_DIR}/syscall-helpers.dobj: ${DAIMOS_REPO}/userland/libc/syscall_helpers.s das
	mkdir -p ${NATIVE_BUILD_DIR}
	${NATIVE_DAS} -C -O $@ $<

install: all
	$(MAKE) install-built

.PHONY: install-built
install-built:
	mkdir -p "${DESTDIR}${BINDIR}"
	for f in ${BINARIES}; do \
		install -m 755 "$$f" "${DESTDIR}${BINDIR}/$$f" || exit 1; \
	done
	cd "${DESTDIR}${BINDIR}" && ${LN} das ${ALIAS}
	mkdir -p "${DESTDIR}${MANUALDIR}"
	rm -f "${DESTDIR}${MANUALDIR}/DAS.SIXMD"
	cp "${MANUAL}" "${DESTDIR}${MANUALDIR}/DAS.SIXMD"
	chmod 444 "${DESTDIR}${MANUALDIR}/DAS.SIXMD"
	mkdir -p "${DESTDIR}${MANDIR}/man1"
	install -m 644 "${HOST_MANUAL}" "${DESTDIR}${MANDIR}/man1/das.1"

uninstall:
	for f in ${PROGRAMS}; do \
		${RM} "${DESTDIR}${BINDIR}/$$f"; \
	done
	${RM} "${DESTDIR}${MANDIR}/man1/das.1"
	${RM} "${DESTDIR}${MANUALDIR}/DAS.SIXMD"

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
	@echo "  make native     build native DAS and matching DOVL bundle"
	@echo "  make manual-check validate the native SIXMD manual"
	@echo "  make native-overlay-loader    build the standalone resident loader object"
	@echo "  make native-overlay-objects   build non-installable DAS stage objects"
	@echo "  make native-overlay-bundle    build and verify a separate DAS/DOVL pair"
	@echo "  make uninstall  remove installed host tools"
	@echo "  make clean      remove generated files"
	@echo ""
	@echo "Variables:"
	@echo "  PREFIX          default /usr/local"
	@echo "  PDP10_PREFIX    default PREFIX"
	@echo "  BINDIR          default PDP10_PREFIX/bin"
	@echo "  MANDIR          default PDP10_PREFIX/share/man"
	@echo "  MANUALDIR       default PDP10_PREFIX/share/daimos/manual"
	@echo "  DESTDIR         optional staged-install root"
	@echo "  CC              C99 compiler command"
	@echo "  CFLAGS          compiler flags"
	@echo "  DAIMOS_REPO     current DAIMOS source tree, default ../DAIMOS"
	@echo "  NATIVE_BUILD_DIR native output directory"
	@echo "  PDP10_KCC       current DAIMOS KCC used for all resident DAS images"
	@echo "  PDP10_DLINK     DOBJ linker"
	@echo "  NATIVE_KCCFLAGS KCC flags for all resident DAS images"

FORCE:
