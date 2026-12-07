#if defined(DAS_HOST) && defined(DAS_NATIVE)
#error DAS_HOST and DAS_NATIVE are mutually exclusive
#endif
#if !defined(DAS_HOST) && !defined(DAS_NATIVE)
#error define exactly one of DAS_HOST or DAS_NATIVE
#endif

#ifdef DAS_HOST
#define _POSIX_C_SOURCE 200809L
#define DAS_ENABLE_OPTIMIZER 1
#else
#define DAS_ENABLE_OPTIMIZER 0
#endif
/* das - DAIMOS DXR V1 assembler, first cut. */
#ifdef DAS_NATIVE
#ifndef DAS_NATIVE_CORE_ONLY
/* Experimental native stage build. Stage 0 is resident; 1=layout,
 * 2=output preparation, 3=encoding, 4=finalization, 5=cold leaf, 6=setup. Stage guards
 * deliberately select the transitive source dependencies: KCC does
 * not discard all unreachable static functions. All seven modules
 * use identical persistent context and FILE layouts. With no stage
 * selected, retain the ordinary host/legacy native/direct builds. */
#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE != 0
#define DAS_STAGE_VAR extern
#define DAS_STAGE_ZERO
#elif defined(DAS_NATIVE_STAGE)
#define DAS_STAGE_VAR
#define DAS_STAGE_ZERO = 0
#else
#define DAS_STAGE_VAR static
#define DAS_STAGE_ZERO = 0
#endif
#include "das_native_runtime.h"
#include <pdp10-sixbit.h>
#endif
#elif defined(DAS_HOST)
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#endif

#ifndef DAS_RESIDENT_FN
#define DAS_RESIDENT_FN static
#endif

#define DAS_CAT_I(a,b) a##b
#define DAS_CAT(a,b) DAS_CAT_I(a,b)
#ifdef DAS_NATIVE
typedef unsigned long das_word_t;
#define DAS_W(x) DAS_CAT(x,UL)
#else
typedef unsigned long long das_word_t;
#define DAS_W(x) DAS_CAT(x,ULL)
#endif

#define DAS_WORD_MASK DAS_W(0777777777777)
#define DAS_HALF_MASK 0777777U
#define DAS_MAX_LINE 256
#define DAS_MAX_NAME 63 /* DOBJ name length is a six-bit field. */
#define DAS_CHAR_INPUT_BUFFER 128U
#define DAS_WORD_INPUT_BUFFER 32U
#define DAS_OUTPUT_BUFFER_WORDS 64U
#define DAS_SEC_ABS 0
#define DAS_SEC_TEXT 1
#define DAS_SEC_DATA 2
#define DAS_SEC_BSS 3
#define DAS_SEC_REL 4
/* Private symbol section: an imported symbol plus a 36-bit addend. */
#define DAS_SEC_EXT 5
/* Private, never serialized as a DOBJ relocation or definition. */
#define DAS_SEC_FWD 6
#define DAS_SEC_DEFER 7
#define DAS_SYM_SEC_MASK 07
#define DAS_SYM_KIND_EQU 010
#define DAS_SYM_KIND_SET 020
#define DAS_SYM_KIND_VIS 030
#define DAS_SYM_KIND_MASK 030

#define DAS_OPT_GUARD_NEXT 01U
#define DAS_OPT_GUARD_XCT_TABLE 02U
#define DAS_RELOC_NONE 0
#define DAS_RELOC_ADDR18 1
#define DAS_OBJ_RELOC_LOCAL_RH18 1
#define DAS_OBJ_RELOC_SYMBOL_RH18 2
#define DAS_OBJ_RELOC_LOCAL_LH18  3
#define DAS_OBJ_RELOC_SYMBOL_LH18 4
#define DAS_OBJ_RELOC_LOCAL_ADDR30 5
#define DAS_OBJ_RELOC_SYMBOL_ADDR30 6
#define DAS_OBJ_RELOC_WORD36 7
#define DAS_EXPR_RELOC_FWD 8
#define DAS_ADDR30_MASK DAS_W(07777777777)
#define DAS_MAGIC_DXR ((((das_word_t)044) << 12) | (((das_word_t)070) << 6) | DAS_W(062))
#define DAS_WORD(lh,rh) ((((das_word_t)((lh) & DAS_HALF_MASK)) << 18) | ((das_word_t)((rh) & DAS_HALF_MASK)))
#define DAS_MASK18(x) ((unsigned int)(x) & DAS_HALF_MASK)
/* DOBJ halfword addends: unsigned 18-bit or signed negative 18-bit. */
#define DAS_ADDEND18_OK(x) ((x) <= DAS_W(0777777) || \
    (x) >= DAS_W(0777777400000))
#define DAS_CH(c) ((das_word_t)(((c) >= 'a' && (c) <= 'z') ? ((c) - 'a' + 1) : ((c) - 'A' + 1)))
#define DAS_OP2(a,b) ((((DAS_CH(a)) & 077UL) << 6) | ((DAS_CH(b)) & 077UL))
#define DAS_OP3(a,b,c) ((((DAS_CH(a)) & 077UL) << 12) | (((DAS_CH(b)) & 077UL) << 6) | ((DAS_CH(c)) & 077UL))
#define DAS_OP4(a,b,c,d) ((DAS_OP3((a),(b),(c)) << 6) | ((DAS_CH(d)) & 077UL))
#define DAS_OP5(a,b,c,d,e) ((DAS_OP4((a),(b),(c),(d)) << 6) | ((DAS_CH(e)) & 077UL))
#define DAS_OP6(a,b,c,d,e,f) ((DAS_OP5((a),(b),(c),(d),(e)) << 6) | ((DAS_CH(f)) & 077UL))

#ifdef DAS_NATIVE
#define DAS_DIAG(short_msg, long_msg) ((unsigned int)(__LINE__ & 077777U))
#else
#define DAS_DIAG(short_msg, long_msg) long_msg
#endif

#define DAS_INPUT_OK 1
#define DAS_INPUT_EOF 0
#define DAS_INPUT_ERROR -1
#define DAS_INPUT_TOOLONG -2
#define DAS_INPUT_ASCII 0
#define DAS_INPUT_S6REC 1
#define DAS_INPUT_AUTO 2
#define DAS_S6REC_COUNT_MASK DAS_W(077777777)
#define DAS_S6REC_TYPE_SHIFT 30U
#define DAS_S6REC_TYPE_MASK 077U
#define DAS_S6REC_TEXT 1U

struct das_char_reader {
    int (*get)(void *arg, unsigned int *ch);
    void *arg;
    unsigned int cstate;
};

#define DAS_CSTATE_COMMENT 01U

/* These small lexical primitives also belong to the input-only native
 * build. They use ASCII directly, with no dependency on libc tables. */
#define DAS_TEXT_SPACE(ch) ((ch) == ' ' || ((ch) >= '\t' && (ch) <= '\r'))

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static char *text_delimiter_end(char *p)
{
    char *q;
    int delim;

    delim = (unsigned char)*p;
    if (!delim)
        return 0;
    for (q = p + 1; *q; q++) {
        if (*q == delim)
            return q;
        if ((delim == '"' || delim == '\'') && *q == '\\' && q[1])
            q++;
    }
    return 0;
}
#endif /* native stage */

/* Read an exact alphabetic operator and its operand in one pass.
 * Use the existing six-bit mnemonic packing (up to six letters). */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static das_word_t text_head_key(char **pp)
{
    char *p;
    das_word_t key;
    unsigned int ch, n;

    p = *pp;
    if (*p == '.')
        p++;
    key = DAS_W(0);
    for (n = 0U; n < 6U; n++) {
        ch = (unsigned char)*p | 040U;
        if (ch < 'a' || ch > 'z')
            break;
        key = (key << 6) | (ch - 'a' + 1U);
        p++;
    }
    if (!DAS_TEXT_SPACE(*p))
        return DAS_W(0);
    while (DAS_TEXT_SPACE(*p))
        p++;
    *pp = p;
    return key;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_PHASE2_ONLY)
/* At a statement/literal head a data delimiter takes precedence over
 * comment syntax. Conventional quote escapes stay in the reader. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static char *raw_text_span(char *p, int field)
{
    char *end;
    das_word_t key;

    key = text_head_key(&p);
    if (key == DAS_OP4('W','O','R','D') ||
        key == DAS_OP3('E','X','P') ||
        key == DAS_OP4('L','O','N','G'))
        key = text_head_key(&p);
    if (key != DAS_OP6('S','I','X','B','I','T') &&
        key != DAS_OP5('A','S','C','I','I') &&
        key != DAS_OP5('A','S','C','I','Z'))
        return 0;
    if (!*p || *p == '\'' || *p == '"' || *p == '\\')
        return 0;
    if (field && (key != DAS_OP6('S','I','X','B','I','T') || *p != '/'))
        return 0;
    end = text_delimiter_end(p);
    if (end)
        return end + 1;
    while (*p)
        p++;
    return p;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_PHASE2_ONLY)
/* Strip GAS C-style comments in-place.  Only the multi-line comment bit is
 * retained between lines; quote/escape state is line-local by definition.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static void das_strip_c_comments(char *line, unsigned int *state,
                                 int (*word_operator)(const char *))
{
    char *dst;
    int quote, head;
    unsigned int depth;
    das_word_t fields[(DAS_MAX_LINE + 31U) / 32U];

    dst = line;
    quote = 0;
    head = 1;
    depth = 0U;
    fields[0] = DAS_W(0);
    for (;;) {
        unsigned int ch;
        ch = (unsigned int)(unsigned char)*line++;
        if (ch == 0U)
            break;
        if (*state != 0U) {
            if (ch == '*' && *line == '/') {
                --*state;
                ++line;
            }
            continue;
        }
        if (head && !quote && !DAS_TEXT_SPACE(ch) &&
            !(ch == '/' && *line == '*')) {
            char *end;
            das_word_t mask = DAS_W(1) << (depth & 31U);

            if (head == 1) {
                int raw;
                if (depth == 0U) {
                    char *operand = line - 1;
                    raw = text_head_key(&operand) == DAS_OP4('L','O','N','G');
                } else
                    raw = word_operator && !word_operator(line - 1);
                if (raw)
                    fields[depth >> 5] |= mask;
                else
                    fields[depth >> 5] &= ~mask;
            }
            end = (head == 1 || (fields[depth >> 5] & mask)) ?
                raw_text_span(line - 1, head == 2) : 0;
            if (end) {
                line--;
                while (line < end)
                    *dst++ = *line++;
                head = 0;
                continue;
            }
        }
        if (quote != 0) {
            /* Negative quote means one character is escaped. Negation
             * toggles escape state without another flag or byte load. */
            if (quote < 0 || ch == '\\')
                quote = -quote;
            else if (ch == (unsigned int)quote)
                /* Equal positive operands XOR to zero. KCC can emit one
                 * conditional memory XOR instead of a register clear and
                 * a separate stack store. */
                quote ^= (int)ch;
        } else if (ch == '/' && *line == '*') {
            ch = ' ';
            ++*state;
            ++line;
        } else if (ch == '\'' || ch == '"') {
            quote = (int)ch;
        }
        if (!quote) {
            if (ch == '[') {
                if (depth + 1U < DAS_MAX_LINE) {
                    depth++;
                    if ((depth & 31U) == 0U)
                        fields[depth >> 5] = DAS_W(0);
                }
                head = 1;
            } else if (ch == ']') {
                if (depth)
                    depth--;
                head = 0;
            } else if (ch == ':' && depth == 0U)
                head = 1;
            else if (ch == ',')
                head = 2;
            else if (!DAS_TEXT_SPACE(ch))
                head = 0;
        } else
            head = 0;
        *dst++ = (char)ch;
    }
    *dst = 0;
}
#endif /* native stage */

struct das_word_reader {
    int (*get)(void *arg, das_word_t *word);
    void *arg;
};

struct das_s6reader {
    struct das_word_reader words;
    das_word_t packed;
    unsigned int left;
    unsigned int slot;
    int newline;
};

#ifdef DAS_NATIVE
/* Native KCC emits five ASCII7 characters in each 36-bit word.  Keep
 * the reader separate from S6REC but share its buffered word source. */
struct das_a7reader {
    struct das_word_reader words;
    das_word_t packed;
    unsigned int slot;
    int ended;
};
#endif

/* All textual input is normalized to 7-bit ASCII before lexical analysis.
 * On a 9-bit DAIMOS C implementation this clears both high bits of char.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static int das_read_line(struct das_char_reader *r, char *line,
                         unsigned int cap, int (*word_operator)(const char *))
{
    unsigned int n;
    unsigned int ch;
    int rc;
    int long_line;

    if (r == 0 || r->get == 0 || line == 0 || cap == 0U)
        return DAS_INPUT_ERROR;
    n = 0U;
    long_line = 0;
    for (;;) {
        rc = r->get(r->arg, &ch);
        if (rc == DAS_INPUT_ERROR)
            return DAS_INPUT_ERROR;
        if (rc == DAS_INPUT_EOF) {
            if (n == 0U && !long_line)
                return DAS_INPUT_EOF;
            break;
        }
        ch &= 0177U;
        if (ch == '\n')
            break;
        /* Once cap is exhausted, n remains cap-1.  The capacity
         * comparison itself keeps later characters out of the buffer. */
        if (n < cap - 1U)
            line[n++] = (char)ch;
        else
            long_line = 1;
    }
    line[n] = 0;
    if (!long_line)
        das_strip_c_comments(line, &r->cstate, word_operator);
    return long_line ? DAS_INPUT_TOOLONG : DAS_INPUT_OK;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int das_s6_get(void *arg, unsigned int *ch)
{
    struct das_s6reader *r;
    das_word_t header;
    unsigned int shift;
    int rc;

    r = (struct das_s6reader *)arg;
    if (r == 0 || ch == 0)
        return DAS_INPUT_ERROR;
    if (r->newline) {
        r->newline = 0;
        *ch = '\n';
        return DAS_INPUT_OK;
    }
    while (r->left == 0U) {
        rc = r->words.get(r->words.arg, &header);
        if (rc != DAS_INPUT_OK)
            return rc;
        if ((unsigned int)((header >> DAS_S6REC_TYPE_SHIFT) &
                           DAS_S6REC_TYPE_MASK) != DAS_S6REC_TEXT)
            return DAS_INPUT_ERROR;
        r->left = (unsigned int)(header & DAS_S6REC_COUNT_MASK);
        r->slot = 6U;
        if (r->left == 0U) {
            *ch = '\n';
            return DAS_INPUT_OK;
        }
    }
    if (r->slot >= 6U) {
        rc = r->words.get(r->words.arg, &r->packed);
        if (rc != DAS_INPUT_OK)
            return DAS_INPUT_ERROR;
        r->slot = 0U;
    }
    shift = 30U - 6U * r->slot;
    *ch = (unsigned int)(((r->packed >> shift) & DAS_W(077)) + DAS_W(040));
    r->slot++;
    r->left--;
    if (r->left == 0U)
        r->newline = 1;
    return DAS_INPUT_OK;
}
#endif /* native stage */
#else
extern int das_s6_get(void *arg, unsigned int *ch);
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static void das_s6_init(struct das_s6reader *r,
                        int (*getword)(void *, das_word_t *),
                        void *arg)
{
    r->words.get = getword;
    r->words.arg = arg;
    r->packed = DAS_W(0);
    r->left = 0U;
    r->slot = 6U;
    r->newline = 0;
}
#endif /* native stage */

#ifdef DAS_NATIVE
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int das_a7_get(void *arg, unsigned int *ch)
{
    struct das_a7reader *r;
    unsigned int c;
    int rc;

    r = (struct das_a7reader *)arg;
    if (r == 0 || ch == 0)
        return DAS_INPUT_ERROR;
    if (r->ended)
        return DAS_INPUT_EOF;
    if (r->slot >= 5U) {
        rc = r->words.get(r->words.arg, &r->packed);
        if (rc == DAS_INPUT_EOF) {
            r->ended = 1;
            return DAS_INPUT_EOF;
        }
        if (rc != DAS_INPUT_OK || (r->packed & DAS_W(1)) != DAS_W(0))
            return DAS_INPUT_ERROR;
        r->slot = 0U;
    }
    c = (unsigned int)((r->packed >> (29U - r->slot * 7U)) &
                       DAS_W(0177));
    r->slot++;
    if (c == 0U) {
        /* A partial final word is zero-padded.  Embedded NUL or
         * noncanonical padding must never truncate assembler input. */
        while (r->slot < 5U) {
            if (((r->packed >> (29U - r->slot * 7U)) &
                 DAS_W(0177)) != DAS_W(0))
                return DAS_INPUT_ERROR;
            r->slot++;
        }
        rc = r->words.get(r->words.arg, &r->packed);
        if (rc != DAS_INPUT_EOF)
            return DAS_INPUT_ERROR;
        r->ended = 1;
        return DAS_INPUT_EOF;
    }
    *ch = c;
    return DAS_INPUT_OK;
}
#endif /* native stage */
#else
extern int das_a7_get(void *arg, unsigned int *ch);
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static void das_a7_init(struct das_a7reader *r,
                        int (*getword)(void *, das_word_t *),
                        void *arg)
{
    r->words.get = getword;
    r->words.arg = arg;
    r->packed = DAS_W(0);
    r->slot = 5U;
    r->ended = 0;
}
#endif /* native stage */
#endif
#endif

/* Opcode membership, not encoding, is sufficient during layout.
 * The stage context ABI is independent of this table choice. */
#if defined(DAS_NATIVE_PHASE1_ONLY) || \
    (defined(DAS_NATIVE_STAGE) && (DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5))
#define DAS_NATIVE_LAYOUT_TABLE 1
#endif

#ifndef DAS_NATIVE_STAGE
#define DAS_OP_COUNT 390U
#define DAS_OP_INFO_PER_WORD 3U
#if defined(DAS_NATIVE_LAYOUT_TABLE)
#if defined(DAS_NATIVE_LAYOUT_TABLE)
/* Two 18-bit three-letter opcode keys per resident word. */
#define DAS_OP3_COUNT 59U
static const das_word_t das_op_mn_three[(DAS_OP3_COUNT + 1U) / 2U] = {
    DAS_W(0010404011604),
    DAS_W(0011712011723),
    DAS_W(0012310021424),
    DAS_W(0030111030115),
    DAS_W(0040616041126),
    DAS_W(0042002052126),
    DAS_W(0060104060426),
    DAS_W(0061130061520),
    DAS_W(0062302062303),
    DAS_W(0101414101422),
    DAS_W(0102214102222),
    DAS_W(0110220111722),
    DAS_W(0122201122301),
    DAS_W(0122320122322),
    DAS_W(0140402142310),
    DAS_W(0150120152514),
    DAS_W(0172202172211),
    DAS_W(0172215201720),
    DAS_W(0221724231712),
    DAS_W(0231723232502),
    DAS_W(0240403240416),
    DAS_W(0240417240432),
    DAS_W(0241403241416),
    DAS_W(0241417241432),
    DAS_W(0242203242216),
    DAS_W(0242217242232),
    DAS_W(0242303242316),
    DAS_W(0242317242332),
    DAS_W(0250601300324),
    DAS_W(0301722000000)
};
static const das_word_t das_op_mn_rest[DAS_OP_COUNT - DAS_OP3_COUNT] = {
    DAS_OP4('A','D','D','B'),
    DAS_OP4('A','D','D','I'),
    DAS_OP4('A','D','D','M'),
    DAS_OP4('A','N','D','B'),
    DAS_OP4('A','N','D','I'),
    DAS_OP4('A','N','D','M'),
    DAS_OP4('A','O','J','A'),
    DAS_OP4('A','O','J','E'),
    DAS_OP4('A','O','J','G'),
    DAS_OP4('A','O','J','L'),
    DAS_OP4('A','O','J','N'),
    DAS_OP4('A','O','S','A'),
    DAS_OP4('A','O','S','E'),
    DAS_OP4('A','O','S','G'),
    DAS_OP4('A','O','S','L'),
    DAS_OP4('A','O','S','N'),
    DAS_OP4('A','S','H','C'),
    DAS_OP4('C','A','I','A'),
    DAS_OP4('C','A','I','E'),
    DAS_OP4('C','A','I','G'),
    DAS_OP4('C','A','I','L'),
    DAS_OP4('C','A','I','N'),
    DAS_OP4('C','A','M','A'),
    DAS_OP4('C','A','M','E'),
    DAS_OP4('C','A','M','G'),
    DAS_OP4('C','A','M','L'),
    DAS_OP4('C','A','M','N'),
    DAS_OP4('D','A','D','D'),
    DAS_OP4('D','D','I','V'),
    DAS_OP4('D','F','A','D'),
    DAS_OP4('D','F','D','V'),
    DAS_OP4('D','F','M','P'),
    DAS_OP4('D','F','S','B'),
    DAS_OP4('D','I','V','B'),
    DAS_OP4('D','I','V','I'),
    DAS_OP4('D','I','V','M'),
    DAS_OP4('D','M','U','L'),
    DAS_OP4('D','S','U','B'),
    DAS_OP4('E','Q','V','B'),
    DAS_OP4('E','Q','V','I'),
    DAS_OP4('E','Q','V','M'),
    DAS_OP4('E','X','C','H'),
    DAS_OP4('F','A','D','B'),
    DAS_OP4('F','A','D','L'),
    DAS_OP4('F','A','D','M'),
    DAS_OP4('F','A','D','R'),
    DAS_OP4('F','D','V','B'),
    DAS_OP4('F','D','V','L'),
    DAS_OP4('F','D','V','M'),
    DAS_OP4('F','D','V','R'),
    DAS_OP4('F','I','X','R'),
    DAS_OP4('F','L','T','R'),
    DAS_OP4('F','M','P','B'),
    DAS_OP4('F','M','P','L'),
    DAS_OP4('F','M','P','M'),
    DAS_OP4('F','M','P','R'),
    DAS_OP4('F','S','B','B'),
    DAS_OP4('F','S','B','L'),
    DAS_OP4('F','S','B','M'),
    DAS_OP4('F','S','B','R'),
    DAS_OP4('H','A','L','T'),
    DAS_OP4('H','L','L','E'),
    DAS_OP4('H','L','L','I'),
    DAS_OP4('H','L','L','M'),
    DAS_OP4('H','L','L','O'),
    DAS_OP4('H','L','L','S'),
    DAS_OP4('H','L','L','Z'),
    DAS_OP4('H','L','R','E'),
    DAS_OP4('H','L','R','I'),
    DAS_OP4('H','L','R','M'),
    DAS_OP4('H','L','R','O'),
    DAS_OP4('H','L','R','S'),
    DAS_OP4('H','L','R','Z'),
    DAS_OP4('H','R','L','E'),
    DAS_OP4('H','R','L','I'),
    DAS_OP4('H','R','L','M'),
    DAS_OP4('H','R','L','O'),
    DAS_OP4('H','R','L','S'),
    DAS_OP4('H','R','L','Z'),
    DAS_OP4('H','R','R','E'),
    DAS_OP4('H','R','R','I'),
    DAS_OP4('H','R','R','M'),
    DAS_OP4('H','R','R','O'),
    DAS_OP4('H','R','R','S'),
    DAS_OP4('H','R','R','Z'),
    DAS_OP4('I','D','I','V'),
    DAS_OP4('I','D','P','B'),
    DAS_OP4('I','L','D','B'),
    DAS_OP4('I','M','U','L'),
    DAS_OP4('I','O','R','B'),
    DAS_OP4('I','O','R','I'),
    DAS_OP4('I','O','R','M'),
    DAS_OP4('J','F','C','L'),
    DAS_OP4('J','F','F','O'),
    DAS_OP4('J','R','S','T'),
    DAS_OP4('J','U','M','P'),
    DAS_OP4('L','S','H','C'),
    DAS_OP4('M','O','V','E'),
    DAS_OP4('M','O','V','M'),
    DAS_OP4('M','O','V','N'),
    DAS_OP4('M','O','V','S'),
    DAS_OP4('M','U','L','B'),
    DAS_OP4('M','U','L','I'),
    DAS_OP4('M','U','L','M'),
    DAS_OP4('O','R','C','A'),
    DAS_OP4('O','R','C','B'),
    DAS_OP4('O','R','C','M'),
    DAS_OP4('P','O','P','J'),
    DAS_OP4('P','U','S','H'),
    DAS_OP4('R','O','T','C'),
    DAS_OP4('S','E','T','A'),
    DAS_OP4('S','E','T','M'),
    DAS_OP4('S','E','T','O'),
    DAS_OP4('S','E','T','Z'),
    DAS_OP4('S','K','I','P'),
    DAS_OP4('S','O','J','A'),
    DAS_OP4('S','O','J','E'),
    DAS_OP4('S','O','J','G'),
    DAS_OP4('S','O','J','L'),
    DAS_OP4('S','O','J','N'),
    DAS_OP4('S','O','S','A'),
    DAS_OP4('S','O','S','E'),
    DAS_OP4('S','O','S','G'),
    DAS_OP4('S','O','S','L'),
    DAS_OP4('S','O','S','N'),
    DAS_OP4('S','U','B','B'),
    DAS_OP4('S','U','B','I'),
    DAS_OP4('S','U','B','M'),
    DAS_OP4('T','D','C','A'),
    DAS_OP4('T','D','C','E'),
    DAS_OP4('T','D','C','N'),
    DAS_OP4('T','D','N','A'),
    DAS_OP4('T','D','N','E'),
    DAS_OP4('T','D','N','N'),
    DAS_OP4('T','D','O','A'),
    DAS_OP4('T','D','O','E'),
    DAS_OP4('T','D','O','N'),
    DAS_OP4('T','D','Z','A'),
    DAS_OP4('T','D','Z','E'),
    DAS_OP4('T','D','Z','N'),
    DAS_OP4('T','L','C','A'),
    DAS_OP4('T','L','C','E'),
    DAS_OP4('T','L','C','N'),
    DAS_OP4('T','L','N','A'),
    DAS_OP4('T','L','N','E'),
    DAS_OP4('T','L','N','N'),
    DAS_OP4('T','L','O','A'),
    DAS_OP4('T','L','O','E'),
    DAS_OP4('T','L','O','N'),
    DAS_OP4('T','L','Z','A'),
    DAS_OP4('T','L','Z','E'),
    DAS_OP4('T','L','Z','N'),
    DAS_OP4('T','R','C','A'),
    DAS_OP4('T','R','C','E'),
    DAS_OP4('T','R','C','N'),
    DAS_OP4('T','R','N','A'),
    DAS_OP4('T','R','N','E'),
    DAS_OP4('T','R','N','N'),
    DAS_OP4('T','R','O','A'),
    DAS_OP4('T','R','O','E'),
    DAS_OP4('T','R','O','N'),
    DAS_OP4('T','R','Z','A'),
    DAS_OP4('T','R','Z','E'),
    DAS_OP4('T','R','Z','N'),
    DAS_OP4('T','S','C','A'),
    DAS_OP4('T','S','C','E'),
    DAS_OP4('T','S','C','N'),
    DAS_OP4('T','S','N','A'),
    DAS_OP4('T','S','N','E'),
    DAS_OP4('T','S','N','N'),
    DAS_OP4('T','S','O','A'),
    DAS_OP4('T','S','O','E'),
    DAS_OP4('T','S','O','N'),
    DAS_OP4('T','S','Z','A'),
    DAS_OP4('T','S','Z','E'),
    DAS_OP4('T','S','Z','N'),
    DAS_OP4('X','O','R','B'),
    DAS_OP4('X','O','R','I'),
    DAS_OP4('X','O','R','M'),
    DAS_OP5('A','D','J','B','P'),
    DAS_OP5('A','D','J','S','P'),
    DAS_OP5('A','N','D','C','A'),
    DAS_OP5('A','N','D','C','B'),
    DAS_OP5('A','N','D','C','M'),
    DAS_OP5('A','O','B','J','N'),
    DAS_OP5('A','O','B','J','P'),
    DAS_OP5('A','O','J','G','E'),
    DAS_OP5('A','O','J','L','E'),
    DAS_OP5('A','O','S','G','E'),
    DAS_OP5('A','O','S','L','E'),
    DAS_OP5('C','A','I','G','E'),
    DAS_OP5('C','A','I','L','E'),
    DAS_OP5('C','A','M','G','E'),
    DAS_OP5('C','A','M','L','E'),
    DAS_OP5('C','L','E','A','R'),
    DAS_OP5('D','M','O','V','E'),
    DAS_OP5('D','M','O','V','N'),
    DAS_OP5('F','A','D','R','B'),
    DAS_OP5('F','A','D','R','I'),
    DAS_OP5('F','A','D','R','L'),
    DAS_OP5('F','A','D','R','M'),
    DAS_OP5('F','D','V','R','B'),
    DAS_OP5('F','D','V','R','I'),
    DAS_OP5('F','D','V','R','L'),
    DAS_OP5('F','D','V','R','M'),
    DAS_OP5('F','M','P','R','B'),
    DAS_OP5('F','M','P','R','I'),
    DAS_OP5('F','M','P','R','L'),
    DAS_OP5('F','M','P','R','M'),
    DAS_OP5('F','S','B','R','B'),
    DAS_OP5('F','S','B','R','I'),
    DAS_OP5('F','S','B','R','L'),
    DAS_OP5('F','S','B','R','M'),
    DAS_OP5('H','L','L','E','I'),
    DAS_OP5('H','L','L','E','M'),
    DAS_OP5('H','L','L','E','S'),
    DAS_OP5('H','L','L','O','I'),
    DAS_OP5('H','L','L','O','M'),
    DAS_OP5('H','L','L','O','S'),
    DAS_OP5('H','L','L','Z','I'),
    DAS_OP5('H','L','L','Z','M'),
    DAS_OP5('H','L','L','Z','S'),
    DAS_OP5('H','L','R','E','I'),
    DAS_OP5('H','L','R','E','M'),
    DAS_OP5('H','L','R','E','S'),
    DAS_OP5('H','L','R','O','I'),
    DAS_OP5('H','L','R','O','M'),
    DAS_OP5('H','L','R','O','S'),
    DAS_OP5('H','L','R','Z','I'),
    DAS_OP5('H','L','R','Z','M'),
    DAS_OP5('H','L','R','Z','S'),
    DAS_OP5('H','R','L','E','I'),
    DAS_OP5('H','R','L','E','M'),
    DAS_OP5('H','R','L','E','S'),
    DAS_OP5('H','R','L','O','I'),
    DAS_OP5('H','R','L','O','M'),
    DAS_OP5('H','R','L','O','S'),
    DAS_OP5('H','R','L','Z','I'),
    DAS_OP5('H','R','L','Z','M'),
    DAS_OP5('H','R','L','Z','S'),
    DAS_OP5('H','R','R','E','I'),
    DAS_OP5('H','R','R','E','M'),
    DAS_OP5('H','R','R','E','S'),
    DAS_OP5('H','R','R','O','I'),
    DAS_OP5('H','R','R','O','M'),
    DAS_OP5('H','R','R','O','S'),
    DAS_OP5('H','R','R','Z','I'),
    DAS_OP5('H','R','R','Z','M'),
    DAS_OP5('H','R','R','Z','S'),
    DAS_OP5('I','D','I','V','B'),
    DAS_OP5('I','D','I','V','I'),
    DAS_OP5('I','D','I','V','M'),
    DAS_OP5('I','M','U','L','B'),
    DAS_OP5('I','M','U','L','I'),
    DAS_OP5('I','M','U','L','M'),
    DAS_OP5('J','U','M','P','A'),
    DAS_OP5('J','U','M','P','E'),
    DAS_OP5('J','U','M','P','G'),
    DAS_OP5('J','U','M','P','L'),
    DAS_OP5('J','U','M','P','N'),
    DAS_OP5('M','O','V','E','I'),
    DAS_OP5('M','O','V','E','M'),
    DAS_OP5('M','O','V','E','S'),
    DAS_OP5('M','O','V','M','I'),
    DAS_OP5('M','O','V','M','M'),
    DAS_OP5('M','O','V','M','S'),
    DAS_OP5('M','O','V','N','I'),
    DAS_OP5('M','O','V','N','M'),
    DAS_OP5('M','O','V','N','S'),
    DAS_OP5('M','O','V','S','I'),
    DAS_OP5('M','O','V','S','M'),
    DAS_OP5('M','O','V','S','S'),
    DAS_OP5('O','R','C','A','B'),
    DAS_OP5('O','R','C','A','I'),
    DAS_OP5('O','R','C','A','M'),
    DAS_OP5('O','R','C','B','B'),
    DAS_OP5('O','R','C','B','I'),
    DAS_OP5('O','R','C','B','M'),
    DAS_OP5('O','R','C','M','B'),
    DAS_OP5('O','R','C','M','I'),
    DAS_OP5('O','R','C','M','M'),
    DAS_OP5('P','U','S','H','J'),
    DAS_OP5('S','E','T','A','B'),
    DAS_OP5('S','E','T','A','I'),
    DAS_OP5('S','E','T','A','M'),
    DAS_OP5('S','E','T','C','A'),
    DAS_OP5('S','E','T','C','M'),
    DAS_OP5('S','E','T','M','B'),
    DAS_OP5('S','E','T','M','I'),
    DAS_OP5('S','E','T','M','M'),
    DAS_OP5('S','E','T','O','B'),
    DAS_OP5('S','E','T','O','I'),
    DAS_OP5('S','E','T','O','M'),
    DAS_OP5('S','E','T','Z','B'),
    DAS_OP5('S','E','T','Z','I'),
    DAS_OP5('S','E','T','Z','M'),
    DAS_OP5('S','K','I','P','A'),
    DAS_OP5('S','K','I','P','E'),
    DAS_OP5('S','K','I','P','G'),
    DAS_OP5('S','K','I','P','L'),
    DAS_OP5('S','K','I','P','N'),
    DAS_OP5('S','O','J','G','E'),
    DAS_OP5('S','O','J','L','E'),
    DAS_OP5('S','O','S','G','E'),
    DAS_OP5('S','O','S','L','E'),
    DAS_OP6('A','N','D','C','A','B'),
    DAS_OP6('A','N','D','C','A','I'),
    DAS_OP6('A','N','D','C','A','M'),
    DAS_OP6('A','N','D','C','B','B'),
    DAS_OP6('A','N','D','C','B','I'),
    DAS_OP6('A','N','D','C','B','M'),
    DAS_OP6('A','N','D','C','M','B'),
    DAS_OP6('A','N','D','C','M','I'),
    DAS_OP6('A','N','D','C','M','M'),
    DAS_OP6('C','L','E','A','R','B'),
    DAS_OP6('C','L','E','A','R','I'),
    DAS_OP6('C','L','E','A','R','M'),
    DAS_OP6('D','M','O','V','E','M'),
    DAS_OP6('D','M','O','V','N','M'),
    DAS_OP6('E','X','T','E','N','D'),
    DAS_OP6('J','U','M','P','G','E'),
    DAS_OP6('J','U','M','P','L','E'),
    DAS_OP6('S','E','T','C','A','B'),
    DAS_OP6('S','E','T','C','A','I'),
    DAS_OP6('S','E','T','C','A','M'),
    DAS_OP6('S','E','T','C','M','B'),
    DAS_OP6('S','E','T','C','M','I'),
    DAS_OP6('S','E','T','C','M','M'),
    DAS_OP6('S','K','I','P','G','E'),
    DAS_OP6('S','K','I','P','L','E'),
    DAS_OP6('X','M','O','V','E','I')
};
#else
static const das_word_t das_op_mn[DAS_OP_COUNT] = {
    DAS_OP3('A','D','D'),
    DAS_OP3('A','N','D'),
    DAS_OP3('A','O','J'),
    DAS_OP3('A','O','S'),
    DAS_OP3('A','S','H'),
    DAS_OP3('B','L','T'),
    DAS_OP3('C','A','I'),
    DAS_OP3('C','A','M'),
    DAS_OP3('D','F','N'),
    DAS_OP3('D','I','V'),
    DAS_OP3('D','P','B'),
    DAS_OP3('E','Q','V'),
    DAS_OP3('F','A','D'),
    DAS_OP3('F','D','V'),
    DAS_OP3('F','I','X'),
    DAS_OP3('F','M','P'),
    DAS_OP3('F','S','B'),
    DAS_OP3('F','S','C'),
    DAS_OP3('H','L','L'),
    DAS_OP3('H','L','R'),
    DAS_OP3('H','R','L'),
    DAS_OP3('H','R','R'),
    DAS_OP3('I','B','P'),
    DAS_OP3('I','O','R'),
    DAS_OP3('J','R','A'),
    DAS_OP3('J','S','A'),
    DAS_OP3('J','S','P'),
    DAS_OP3('J','S','R'),
    DAS_OP3('L','D','B'),
    DAS_OP3('L','S','H'),
    DAS_OP3('M','A','P'),
    DAS_OP3('M','U','L'),
    DAS_OP3('O','R','B'),
    DAS_OP3('O','R','I'),
    DAS_OP3('O','R','M'),
    DAS_OP3('P','O','P'),
    DAS_OP3('R','O','T'),
    DAS_OP3('S','O','J'),
    DAS_OP3('S','O','S'),
    DAS_OP3('S','U','B'),
    DAS_OP3('T','D','C'),
    DAS_OP3('T','D','N'),
    DAS_OP3('T','D','O'),
    DAS_OP3('T','D','Z'),
    DAS_OP3('T','L','C'),
    DAS_OP3('T','L','N'),
    DAS_OP3('T','L','O'),
    DAS_OP3('T','L','Z'),
    DAS_OP3('T','R','C'),
    DAS_OP3('T','R','N'),
    DAS_OP3('T','R','O'),
    DAS_OP3('T','R','Z'),
    DAS_OP3('T','S','C'),
    DAS_OP3('T','S','N'),
    DAS_OP3('T','S','O'),
    DAS_OP3('T','S','Z'),
    DAS_OP3('U','F','A'),
    DAS_OP3('X','C','T'),
    DAS_OP3('X','O','R'),
    DAS_OP4('A','D','D','B'),
    DAS_OP4('A','D','D','I'),
    DAS_OP4('A','D','D','M'),
    DAS_OP4('A','N','D','B'),
    DAS_OP4('A','N','D','I'),
    DAS_OP4('A','N','D','M'),
    DAS_OP4('A','O','J','A'),
    DAS_OP4('A','O','J','E'),
    DAS_OP4('A','O','J','G'),
    DAS_OP4('A','O','J','L'),
    DAS_OP4('A','O','J','N'),
    DAS_OP4('A','O','S','A'),
    DAS_OP4('A','O','S','E'),
    DAS_OP4('A','O','S','G'),
    DAS_OP4('A','O','S','L'),
    DAS_OP4('A','O','S','N'),
    DAS_OP4('A','S','H','C'),
    DAS_OP4('C','A','I','A'),
    DAS_OP4('C','A','I','E'),
    DAS_OP4('C','A','I','G'),
    DAS_OP4('C','A','I','L'),
    DAS_OP4('C','A','I','N'),
    DAS_OP4('C','A','M','A'),
    DAS_OP4('C','A','M','E'),
    DAS_OP4('C','A','M','G'),
    DAS_OP4('C','A','M','L'),
    DAS_OP4('C','A','M','N'),
    DAS_OP4('D','A','D','D'),
    DAS_OP4('D','D','I','V'),
    DAS_OP4('D','F','A','D'),
    DAS_OP4('D','F','D','V'),
    DAS_OP4('D','F','M','P'),
    DAS_OP4('D','F','S','B'),
    DAS_OP4('D','I','V','B'),
    DAS_OP4('D','I','V','I'),
    DAS_OP4('D','I','V','M'),
    DAS_OP4('D','M','U','L'),
    DAS_OP4('D','S','U','B'),
    DAS_OP4('E','Q','V','B'),
    DAS_OP4('E','Q','V','I'),
    DAS_OP4('E','Q','V','M'),
    DAS_OP4('E','X','C','H'),
    DAS_OP4('F','A','D','B'),
    DAS_OP4('F','A','D','L'),
    DAS_OP4('F','A','D','M'),
    DAS_OP4('F','A','D','R'),
    DAS_OP4('F','D','V','B'),
    DAS_OP4('F','D','V','L'),
    DAS_OP4('F','D','V','M'),
    DAS_OP4('F','D','V','R'),
    DAS_OP4('F','I','X','R'),
    DAS_OP4('F','L','T','R'),
    DAS_OP4('F','M','P','B'),
    DAS_OP4('F','M','P','L'),
    DAS_OP4('F','M','P','M'),
    DAS_OP4('F','M','P','R'),
    DAS_OP4('F','S','B','B'),
    DAS_OP4('F','S','B','L'),
    DAS_OP4('F','S','B','M'),
    DAS_OP4('F','S','B','R'),
    DAS_OP4('H','A','L','T'),
    DAS_OP4('H','L','L','E'),
    DAS_OP4('H','L','L','I'),
    DAS_OP4('H','L','L','M'),
    DAS_OP4('H','L','L','O'),
    DAS_OP4('H','L','L','S'),
    DAS_OP4('H','L','L','Z'),
    DAS_OP4('H','L','R','E'),
    DAS_OP4('H','L','R','I'),
    DAS_OP4('H','L','R','M'),
    DAS_OP4('H','L','R','O'),
    DAS_OP4('H','L','R','S'),
    DAS_OP4('H','L','R','Z'),
    DAS_OP4('H','R','L','E'),
    DAS_OP4('H','R','L','I'),
    DAS_OP4('H','R','L','M'),
    DAS_OP4('H','R','L','O'),
    DAS_OP4('H','R','L','S'),
    DAS_OP4('H','R','L','Z'),
    DAS_OP4('H','R','R','E'),
    DAS_OP4('H','R','R','I'),
    DAS_OP4('H','R','R','M'),
    DAS_OP4('H','R','R','O'),
    DAS_OP4('H','R','R','S'),
    DAS_OP4('H','R','R','Z'),
    DAS_OP4('I','D','I','V'),
    DAS_OP4('I','D','P','B'),
    DAS_OP4('I','L','D','B'),
    DAS_OP4('I','M','U','L'),
    DAS_OP4('I','O','R','B'),
    DAS_OP4('I','O','R','I'),
    DAS_OP4('I','O','R','M'),
    DAS_OP4('J','F','C','L'),
    DAS_OP4('J','F','F','O'),
    DAS_OP4('J','R','S','T'),
    DAS_OP4('J','U','M','P'),
    DAS_OP4('L','S','H','C'),
    DAS_OP4('M','O','V','E'),
    DAS_OP4('M','O','V','M'),
    DAS_OP4('M','O','V','N'),
    DAS_OP4('M','O','V','S'),
    DAS_OP4('M','U','L','B'),
    DAS_OP4('M','U','L','I'),
    DAS_OP4('M','U','L','M'),
    DAS_OP4('O','R','C','A'),
    DAS_OP4('O','R','C','B'),
    DAS_OP4('O','R','C','M'),
    DAS_OP4('P','O','P','J'),
    DAS_OP4('P','U','S','H'),
    DAS_OP4('R','O','T','C'),
    DAS_OP4('S','E','T','A'),
    DAS_OP4('S','E','T','M'),
    DAS_OP4('S','E','T','O'),
    DAS_OP4('S','E','T','Z'),
    DAS_OP4('S','K','I','P'),
    DAS_OP4('S','O','J','A'),
    DAS_OP4('S','O','J','E'),
    DAS_OP4('S','O','J','G'),
    DAS_OP4('S','O','J','L'),
    DAS_OP4('S','O','J','N'),
    DAS_OP4('S','O','S','A'),
    DAS_OP4('S','O','S','E'),
    DAS_OP4('S','O','S','G'),
    DAS_OP4('S','O','S','L'),
    DAS_OP4('S','O','S','N'),
    DAS_OP4('S','U','B','B'),
    DAS_OP4('S','U','B','I'),
    DAS_OP4('S','U','B','M'),
    DAS_OP4('T','D','C','A'),
    DAS_OP4('T','D','C','E'),
    DAS_OP4('T','D','C','N'),
    DAS_OP4('T','D','N','A'),
    DAS_OP4('T','D','N','E'),
    DAS_OP4('T','D','N','N'),
    DAS_OP4('T','D','O','A'),
    DAS_OP4('T','D','O','E'),
    DAS_OP4('T','D','O','N'),
    DAS_OP4('T','D','Z','A'),
    DAS_OP4('T','D','Z','E'),
    DAS_OP4('T','D','Z','N'),
    DAS_OP4('T','L','C','A'),
    DAS_OP4('T','L','C','E'),
    DAS_OP4('T','L','C','N'),
    DAS_OP4('T','L','N','A'),
    DAS_OP4('T','L','N','E'),
    DAS_OP4('T','L','N','N'),
    DAS_OP4('T','L','O','A'),
    DAS_OP4('T','L','O','E'),
    DAS_OP4('T','L','O','N'),
    DAS_OP4('T','L','Z','A'),
    DAS_OP4('T','L','Z','E'),
    DAS_OP4('T','L','Z','N'),
    DAS_OP4('T','R','C','A'),
    DAS_OP4('T','R','C','E'),
    DAS_OP4('T','R','C','N'),
    DAS_OP4('T','R','N','A'),
    DAS_OP4('T','R','N','E'),
    DAS_OP4('T','R','N','N'),
    DAS_OP4('T','R','O','A'),
    DAS_OP4('T','R','O','E'),
    DAS_OP4('T','R','O','N'),
    DAS_OP4('T','R','Z','A'),
    DAS_OP4('T','R','Z','E'),
    DAS_OP4('T','R','Z','N'),
    DAS_OP4('T','S','C','A'),
    DAS_OP4('T','S','C','E'),
    DAS_OP4('T','S','C','N'),
    DAS_OP4('T','S','N','A'),
    DAS_OP4('T','S','N','E'),
    DAS_OP4('T','S','N','N'),
    DAS_OP4('T','S','O','A'),
    DAS_OP4('T','S','O','E'),
    DAS_OP4('T','S','O','N'),
    DAS_OP4('T','S','Z','A'),
    DAS_OP4('T','S','Z','E'),
    DAS_OP4('T','S','Z','N'),
    DAS_OP4('X','O','R','B'),
    DAS_OP4('X','O','R','I'),
    DAS_OP4('X','O','R','M'),
    DAS_OP5('A','D','J','B','P'),
    DAS_OP5('A','D','J','S','P'),
    DAS_OP5('A','N','D','C','A'),
    DAS_OP5('A','N','D','C','B'),
    DAS_OP5('A','N','D','C','M'),
    DAS_OP5('A','O','B','J','N'),
    DAS_OP5('A','O','B','J','P'),
    DAS_OP5('A','O','J','G','E'),
    DAS_OP5('A','O','J','L','E'),
    DAS_OP5('A','O','S','G','E'),
    DAS_OP5('A','O','S','L','E'),
    DAS_OP5('C','A','I','G','E'),
    DAS_OP5('C','A','I','L','E'),
    DAS_OP5('C','A','M','G','E'),
    DAS_OP5('C','A','M','L','E'),
    DAS_OP5('C','L','E','A','R'),
    DAS_OP5('D','M','O','V','E'),
    DAS_OP5('D','M','O','V','N'),
    DAS_OP5('F','A','D','R','B'),
    DAS_OP5('F','A','D','R','I'),
    DAS_OP5('F','A','D','R','L'),
    DAS_OP5('F','A','D','R','M'),
    DAS_OP5('F','D','V','R','B'),
    DAS_OP5('F','D','V','R','I'),
    DAS_OP5('F','D','V','R','L'),
    DAS_OP5('F','D','V','R','M'),
    DAS_OP5('F','M','P','R','B'),
    DAS_OP5('F','M','P','R','I'),
    DAS_OP5('F','M','P','R','L'),
    DAS_OP5('F','M','P','R','M'),
    DAS_OP5('F','S','B','R','B'),
    DAS_OP5('F','S','B','R','I'),
    DAS_OP5('F','S','B','R','L'),
    DAS_OP5('F','S','B','R','M'),
    DAS_OP5('H','L','L','E','I'),
    DAS_OP5('H','L','L','E','M'),
    DAS_OP5('H','L','L','E','S'),
    DAS_OP5('H','L','L','O','I'),
    DAS_OP5('H','L','L','O','M'),
    DAS_OP5('H','L','L','O','S'),
    DAS_OP5('H','L','L','Z','I'),
    DAS_OP5('H','L','L','Z','M'),
    DAS_OP5('H','L','L','Z','S'),
    DAS_OP5('H','L','R','E','I'),
    DAS_OP5('H','L','R','E','M'),
    DAS_OP5('H','L','R','E','S'),
    DAS_OP5('H','L','R','O','I'),
    DAS_OP5('H','L','R','O','M'),
    DAS_OP5('H','L','R','O','S'),
    DAS_OP5('H','L','R','Z','I'),
    DAS_OP5('H','L','R','Z','M'),
    DAS_OP5('H','L','R','Z','S'),
    DAS_OP5('H','R','L','E','I'),
    DAS_OP5('H','R','L','E','M'),
    DAS_OP5('H','R','L','E','S'),
    DAS_OP5('H','R','L','O','I'),
    DAS_OP5('H','R','L','O','M'),
    DAS_OP5('H','R','L','O','S'),
    DAS_OP5('H','R','L','Z','I'),
    DAS_OP5('H','R','L','Z','M'),
    DAS_OP5('H','R','L','Z','S'),
    DAS_OP5('H','R','R','E','I'),
    DAS_OP5('H','R','R','E','M'),
    DAS_OP5('H','R','R','E','S'),
    DAS_OP5('H','R','R','O','I'),
    DAS_OP5('H','R','R','O','M'),
    DAS_OP5('H','R','R','O','S'),
    DAS_OP5('H','R','R','Z','I'),
    DAS_OP5('H','R','R','Z','M'),
    DAS_OP5('H','R','R','Z','S'),
    DAS_OP5('I','D','I','V','B'),
    DAS_OP5('I','D','I','V','I'),
    DAS_OP5('I','D','I','V','M'),
    DAS_OP5('I','M','U','L','B'),
    DAS_OP5('I','M','U','L','I'),
    DAS_OP5('I','M','U','L','M'),
    DAS_OP5('J','U','M','P','A'),
    DAS_OP5('J','U','M','P','E'),
    DAS_OP5('J','U','M','P','G'),
    DAS_OP5('J','U','M','P','L'),
    DAS_OP5('J','U','M','P','N'),
    DAS_OP5('M','O','V','E','I'),
    DAS_OP5('M','O','V','E','M'),
    DAS_OP5('M','O','V','E','S'),
    DAS_OP5('M','O','V','M','I'),
    DAS_OP5('M','O','V','M','M'),
    DAS_OP5('M','O','V','M','S'),
    DAS_OP5('M','O','V','N','I'),
    DAS_OP5('M','O','V','N','M'),
    DAS_OP5('M','O','V','N','S'),
    DAS_OP5('M','O','V','S','I'),
    DAS_OP5('M','O','V','S','M'),
    DAS_OP5('M','O','V','S','S'),
    DAS_OP5('O','R','C','A','B'),
    DAS_OP5('O','R','C','A','I'),
    DAS_OP5('O','R','C','A','M'),
    DAS_OP5('O','R','C','B','B'),
    DAS_OP5('O','R','C','B','I'),
    DAS_OP5('O','R','C','B','M'),
    DAS_OP5('O','R','C','M','B'),
    DAS_OP5('O','R','C','M','I'),
    DAS_OP5('O','R','C','M','M'),
    DAS_OP5('P','U','S','H','J'),
    DAS_OP5('S','E','T','A','B'),
    DAS_OP5('S','E','T','A','I'),
    DAS_OP5('S','E','T','A','M'),
    DAS_OP5('S','E','T','C','A'),
    DAS_OP5('S','E','T','C','M'),
    DAS_OP5('S','E','T','M','B'),
    DAS_OP5('S','E','T','M','I'),
    DAS_OP5('S','E','T','M','M'),
    DAS_OP5('S','E','T','O','B'),
    DAS_OP5('S','E','T','O','I'),
    DAS_OP5('S','E','T','O','M'),
    DAS_OP5('S','E','T','Z','B'),
    DAS_OP5('S','E','T','Z','I'),
    DAS_OP5('S','E','T','Z','M'),
    DAS_OP5('S','K','I','P','A'),
    DAS_OP5('S','K','I','P','E'),
    DAS_OP5('S','K','I','P','G'),
    DAS_OP5('S','K','I','P','L'),
    DAS_OP5('S','K','I','P','N'),
    DAS_OP5('S','O','J','G','E'),
    DAS_OP5('S','O','J','L','E'),
    DAS_OP5('S','O','S','G','E'),
    DAS_OP5('S','O','S','L','E'),
    DAS_OP6('A','N','D','C','A','B'),
    DAS_OP6('A','N','D','C','A','I'),
    DAS_OP6('A','N','D','C','A','M'),
    DAS_OP6('A','N','D','C','B','B'),
    DAS_OP6('A','N','D','C','B','I'),
    DAS_OP6('A','N','D','C','B','M'),
    DAS_OP6('A','N','D','C','M','B'),
    DAS_OP6('A','N','D','C','M','I'),
    DAS_OP6('A','N','D','C','M','M'),
    DAS_OP6('C','L','E','A','R','B'),
    DAS_OP6('C','L','E','A','R','I'),
    DAS_OP6('C','L','E','A','R','M'),
    DAS_OP6('D','M','O','V','E','M'),
    DAS_OP6('D','M','O','V','N','M'),
    DAS_OP6('E','X','T','E','N','D'),
    DAS_OP6('J','U','M','P','G','E'),
    DAS_OP6('J','U','M','P','L','E'),
    DAS_OP6('S','E','T','C','A','B'),
    DAS_OP6('S','E','T','C','A','I'),
    DAS_OP6('S','E','T','C','A','M'),
    DAS_OP6('S','E','T','C','M','B'),
    DAS_OP6('S','E','T','C','M','I'),
    DAS_OP6('S','E','T','C','M','M'),
    DAS_OP6('S','K','I','P','G','E'),
    DAS_OP6('S','K','I','P','L','E'),
    DAS_OP6('X','M','O','V','E','I')
};
#endif
#else
/* Native phase 2 and host retain one word per 3..5 letter name:
 * five bits per letter plus ten bits for opcode/extension metadata.
 * The 26 six-letter names retain their own exact 30-bit key table. */
#define DAS_OP_COMPACT_COUNT 364U
#define DAS_OP_SIX_COUNT 26U
static const das_word_t das_op_compact[DAS_OP_COMPACT_COUNT] = {
    DAS_W(0000004410270), /* ADD */
    DAS_W(0000005610404), /* AND */
    DAS_W(0000005724340), /* AOJ */
    DAS_W(0000005746350), /* AOS */
    DAS_W(0000006320240), /* ASH */
    DAS_W(0000011450251), /* BLT */
    DAS_W(0000014122300), /* CAI */
    DAS_W(0000014132310), /* CAM */
    DAS_W(0000020635131), /* DFN */
    DAS_W(0000021154234), /* DIV */
    DAS_W(0000022004137), /* DPB */
    DAS_W(0000026154444), /* EQV */
    DAS_W(0000030111140), /* FAD */
    DAS_W(0000030455170), /* FDV */
    DAS_W(0000031161122), /* FIX */
    DAS_W(0000031541160), /* FMP */
    DAS_W(0000032305150), /* FSB */
    DAS_W(0000032307132), /* FSC */
    DAS_W(0000041430500), /* HLL */
    DAS_W(0000041444544), /* HLR */
    DAS_W(0000042230504), /* HRL */
    DAS_W(0000042244540), /* HRR */
    DAS_W(0000044240133), /* IBP */
    DAS_W(0000045744434), /* IOR */
    DAS_W(0000052202267), /* JRA */
    DAS_W(0000052302266), /* JSA */
    DAS_W(0000052340265), /* JSP */
    DAS_W(0000052344264), /* JSR */
    DAS_W(0000060404135), /* LDB */
    DAS_W(0000062320242), /* LSH */
    DAS_W(0000064141257), /* MAP */
    DAS_W(0000066530224), /* MUL */
    DAS_W(0000076204437), /* ORB */
    DAS_W(0000076222435), /* ORI */
    DAS_W(0000076232436), /* ORM */
    DAS_W(0000101740262), /* POP */
    DAS_W(0000111750241), /* ROT */
    DAS_W(0000115724360), /* SOJ */
    DAS_W(0000115746370), /* SOS */
    DAS_W(0000116504274), /* SUB */
    DAS_W(0000120406650), /* TDC */
    DAS_W(0000120434610), /* TDN */
    DAS_W(0000120436670), /* TDO */
    DAS_W(0000120464630), /* TDZ */
    DAS_W(0000121406641), /* TLC */
    DAS_W(0000121434601), /* TLN */
    DAS_W(0000121436661), /* TLO */
    DAS_W(0000121464621), /* TLZ */
    DAS_W(0000122206640), /* TRC */
    DAS_W(0000122234600), /* TRN */
    DAS_W(0000122236660), /* TRO */
    DAS_W(0000122264620), /* TRZ */
    DAS_W(0000122306651), /* TSC */
    DAS_W(0000122334611), /* TSN */
    DAS_W(0000122336671), /* TSO */
    DAS_W(0000122364631), /* TSZ */
    DAS_W(0000124603130), /* UFA */
    DAS_W(0000140350256), /* XCT */
    DAS_W(0000141744430), /* XOR */
    DAS_W(0000220404273), /* ADDB */
    DAS_W(0000220422271), /* ADDI */
    DAS_W(0000220432272), /* ADDM */
    DAS_W(0000270404407), /* ANDB */
    DAS_W(0000270422405), /* ANDI */
    DAS_W(0000270432406), /* ANDM */
    DAS_W(0000275202344), /* AOJA */
    DAS_W(0000275212342), /* AOJE */
    DAS_W(0000275216347), /* AOJG */
    DAS_W(0000275230341), /* AOJL */
    DAS_W(0000275234346), /* AOJN */
    DAS_W(0000276302354), /* AOSA */
    DAS_W(0000276312352), /* AOSE */
    DAS_W(0000276316357), /* AOSG */
    DAS_W(0000276330351), /* AOSL */
    DAS_W(0000276334356), /* AOSN */
    DAS_W(0000315006244), /* ASHC */
    DAS_W(0000605102304), /* CAIA */
    DAS_W(0000605112302), /* CAIE */
    DAS_W(0000605116307), /* CAIG */
    DAS_W(0000605130301), /* CAIL */
    DAS_W(0000605134306), /* CAIN */
    DAS_W(0000605502314), /* CAMA */
    DAS_W(0000605512312), /* CAME */
    DAS_W(0000605516317), /* CAMG */
    DAS_W(0000605530311), /* CAML */
    DAS_W(0000605534316), /* CAMN */
    DAS_W(0001004411114), /* DADD */
    DAS_W(0001021155117), /* DDIV */
    DAS_W(0001030111110), /* DFAD */
    DAS_W(0001030455113), /* DFDV */
    DAS_W(0001031541112), /* DFMP */
    DAS_W(0001032305111), /* DFSB */
    DAS_W(0001046604237), /* DIVB */
    DAS_W(0001046622235), /* DIVI */
    DAS_W(0001046632236), /* DIVM */
    DAS_W(0001066531116), /* DMUL */
    DAS_W(0001116505115), /* DSUB */
    DAS_W(0001306604447), /* EQVB */
    DAS_W(0001306622445), /* EQVI */
    DAS_W(0001306632446), /* EQVM */
    DAS_W(0001340320250), /* EXCH */
    DAS_W(0001404405143), /* FADB */
    DAS_W(0001404431141), /* FADL */
    DAS_W(0001404433142), /* FADM */
    DAS_W(0001404445144), /* FADR */
    DAS_W(0001422605173), /* FDVB */
    DAS_W(0001422631171), /* FDVL */
    DAS_W(0001422633172), /* FDVM */
    DAS_W(0001422645174), /* FDVR */
    DAS_W(0001447045126), /* FIXR */
    DAS_W(0001462445127), /* FLTR */
    DAS_W(0001466005163), /* FMPB */
    DAS_W(0001466031161), /* FMPL */
    DAS_W(0001466033162), /* FMPM */
    DAS_W(0001466045164), /* FMPR */
    DAS_W(0001514205153), /* FSBB */
    DAS_W(0001514231151), /* FSBL */
    DAS_W(0001514233152), /* FSBM */
    DAS_W(0001514245154), /* FSBR */
    DAS_W(0002005450254), /* HALT */
    DAS_W(0002061412530), /* HLLE */
    DAS_W(0002061422501), /* HLLI */
    DAS_W(0002061432502), /* HLLM */
    DAS_W(0002061436520), /* HLLO */
    DAS_W(0002061446503), /* HLLS */
    DAS_W(0002061464510), /* HLLZ */
    DAS_W(0002062212574), /* HLRE */
    DAS_W(0002062222545), /* HLRI */
    DAS_W(0002062232546), /* HLRM */
    DAS_W(0002062236564), /* HLRO */
    DAS_W(0002062246547), /* HLRS */
    DAS_W(0002062264554), /* HLRZ */
    DAS_W(0002111412534), /* HRLE */
    DAS_W(0002111422505), /* HRLI */
    DAS_W(0002111432506), /* HRLM */
    DAS_W(0002111436524), /* HRLO */
    DAS_W(0002111446507), /* HRLS */
    DAS_W(0002111464514), /* HRLZ */
    DAS_W(0002112212570), /* HRRE */
    DAS_W(0002112222541), /* HRRI */
    DAS_W(0002112232542), /* HRRM */
    DAS_W(0002112236560), /* HRRO */
    DAS_W(0002112246543), /* HRRS */
    DAS_W(0002112264550), /* HRRZ */
    DAS_W(0002221154230), /* IDIV */
    DAS_W(0002222004136), /* IDPB */
    DAS_W(0002260404134), /* ILDB */
    DAS_W(0002266530220), /* IMUL */
    DAS_W(0002276204437), /* IORB */
    DAS_W(0002276222435), /* IORI */
    DAS_W(0002276232436), /* IORM */
    DAS_W(0002430330255), /* JFCL */
    DAS_W(0002430636243), /* JFFO */
    DAS_W(0002512350254), /* JRST */
    DAS_W(0002525540320), /* JUMP */
    DAS_W(0003115006246), /* LSHC */
    DAS_W(0003276612200), /* MOVE */
    DAS_W(0003276632214), /* MOVM */
    DAS_W(0003276634210), /* MOVN */
    DAS_W(0003276646204), /* MOVS */
    DAS_W(0003325404227), /* MULB */
    DAS_W(0003325422225), /* MULI */
    DAS_W(0003325432226), /* MULM */
    DAS_W(0003710302454), /* ORCA */
    DAS_W(0003710304470), /* ORCB */
    DAS_W(0003710332464), /* ORCM */
    DAS_W(0004076024263), /* POPJ */
    DAS_W(0004126320261), /* PUSH */
    DAS_W(0004476406245), /* ROTC */
    DAS_W(0004626402424), /* SETA */
    DAS_W(0004626432414), /* SETM */
    DAS_W(0004626436474), /* SETO */
    DAS_W(0004626464400), /* SETZ */
    DAS_W(0004655140330), /* SKIP */
    DAS_W(0004675202364), /* SOJA */
    DAS_W(0004675212362), /* SOJE */
    DAS_W(0004675216367), /* SOJG */
    DAS_W(0004675230361), /* SOJL */
    DAS_W(0004675234366), /* SOJN */
    DAS_W(0004676302374), /* SOSA */
    DAS_W(0004676312372), /* SOSE */
    DAS_W(0004676316377), /* SOSG */
    DAS_W(0004676330371), /* SOSL */
    DAS_W(0004676334376), /* SOSN */
    DAS_W(0004724204277), /* SUBB */
    DAS_W(0004724222275), /* SUBI */
    DAS_W(0004724232276), /* SUBM */
    DAS_W(0005020302654), /* TDCA */
    DAS_W(0005020312652), /* TDCE */
    DAS_W(0005020334656), /* TDCN */
    DAS_W(0005021602614), /* TDNA */
    DAS_W(0005021612612), /* TDNE */
    DAS_W(0005021634616), /* TDNN */
    DAS_W(0005021702674), /* TDOA */
    DAS_W(0005021712672), /* TDOE */
    DAS_W(0005021734676), /* TDON */
    DAS_W(0005023202634), /* TDZA */
    DAS_W(0005023212632), /* TDZE */
    DAS_W(0005023234636), /* TDZN */
    DAS_W(0005060302645), /* TLCA */
    DAS_W(0005060312643), /* TLCE */
    DAS_W(0005060334647), /* TLCN */
    DAS_W(0005061602605), /* TLNA */
    DAS_W(0005061612603), /* TLNE */
    DAS_W(0005061634607), /* TLNN */
    DAS_W(0005061702665), /* TLOA */
    DAS_W(0005061712663), /* TLOE */
    DAS_W(0005061734667), /* TLON */
    DAS_W(0005063202625), /* TLZA */
    DAS_W(0005063212623), /* TLZE */
    DAS_W(0005063234627), /* TLZN */
    DAS_W(0005110302644), /* TRCA */
    DAS_W(0005110312642), /* TRCE */
    DAS_W(0005110334646), /* TRCN */
    DAS_W(0005111602604), /* TRNA */
    DAS_W(0005111612602), /* TRNE */
    DAS_W(0005111634606), /* TRNN */
    DAS_W(0005111702664), /* TROA */
    DAS_W(0005111712662), /* TROE */
    DAS_W(0005111734666), /* TRON */
    DAS_W(0005113202624), /* TRZA */
    DAS_W(0005113212622), /* TRZE */
    DAS_W(0005113234626), /* TRZN */
    DAS_W(0005114302655), /* TSCA */
    DAS_W(0005114312653), /* TSCE */
    DAS_W(0005114334657), /* TSCN */
    DAS_W(0005115602615), /* TSNA */
    DAS_W(0005115612613), /* TSNE */
    DAS_W(0005115634617), /* TSNN */
    DAS_W(0005115702675), /* TSOA */
    DAS_W(0005115712673), /* TSOE */
    DAS_W(0005115734677), /* TSON */
    DAS_W(0005117202635), /* TSZA */
    DAS_W(0005117212633), /* TSZE */
    DAS_W(0005117234637), /* TSZN */
    DAS_W(0006076204433), /* XORB */
    DAS_W(0006076222431), /* XORI */
    DAS_W(0006076232432), /* XORM */
    DAS_W(0011050241133), /* ADJBP */
    DAS_W(0011052341105), /* ADJSP */
    DAS_W(0013420302410), /* ANDCA */
    DAS_W(0013420304440), /* ANDCB */
    DAS_W(0013420332420), /* ANDCM */
    DAS_W(0013611234253), /* AOBJN */
    DAS_W(0013611240252), /* AOBJP */
    DAS_W(0013650712345), /* AOJGE */
    DAS_W(0013651412343), /* AOJLE */
    DAS_W(0013714712355), /* AOSGE */
    DAS_W(0013715412353), /* AOSLE */
    DAS_W(0030244712305), /* CAIGE */
    DAS_W(0030245412303), /* CAILE */
    DAS_W(0030264712315), /* CAMGE */
    DAS_W(0030265412313), /* CAMLE */
    DAS_W(0033024144400), /* CLEAR */
    DAS_W(0043276613120), /* DMOVE */
    DAS_W(0043276635121), /* DMOVN */
    DAS_W(0060222205147), /* FADRB */
    DAS_W(0060222223145), /* FADRI */
    DAS_W(0060222231145), /* FADRL */
    DAS_W(0060222233146), /* FADRM */
    DAS_W(0061132205177), /* FDVRB */
    DAS_W(0061132223175), /* FDVRI */
    DAS_W(0061132231175), /* FDVRL */
    DAS_W(0061132233176), /* FDVRM */
    DAS_W(0063302205167), /* FMPRB */
    DAS_W(0063302223165), /* FMPRI */
    DAS_W(0063302231165), /* FMPRL */
    DAS_W(0063302233166), /* FMPRM */
    DAS_W(0064612205157), /* FSBRB */
    DAS_W(0064612223155), /* FSBRI */
    DAS_W(0064612231155), /* FSBRL */
    DAS_W(0064612233156), /* FSBRM */
    DAS_W(0103060522531), /* HLLEI */
    DAS_W(0103060532532), /* HLLEM */
    DAS_W(0103060546533), /* HLLES */
    DAS_W(0103061722521), /* HLLOI */
    DAS_W(0103061732522), /* HLLOM */
    DAS_W(0103061746523), /* HLLOS */
    DAS_W(0103063222511), /* HLLZI */
    DAS_W(0103063232512), /* HLLZM */
    DAS_W(0103063246513), /* HLLZS */
    DAS_W(0103110522575), /* HLREI */
    DAS_W(0103110532576), /* HLREM */
    DAS_W(0103110546577), /* HLRES */
    DAS_W(0103111722565), /* HLROI */
    DAS_W(0103111732566), /* HLROM */
    DAS_W(0103111746567), /* HLROS */
    DAS_W(0103113222555), /* HLRZI */
    DAS_W(0103113232556), /* HLRZM */
    DAS_W(0103113246557), /* HLRZS */
    DAS_W(0104460522535), /* HRLEI */
    DAS_W(0104460532536), /* HRLEM */
    DAS_W(0104460546537), /* HRLES */
    DAS_W(0104461722525), /* HRLOI */
    DAS_W(0104461732526), /* HRLOM */
    DAS_W(0104461746527), /* HRLOS */
    DAS_W(0104463222515), /* HRLZI */
    DAS_W(0104463232516), /* HRLZM */
    DAS_W(0104463246517), /* HRLZS */
    DAS_W(0104510522571), /* HRREI */
    DAS_W(0104510532572), /* HRREM */
    DAS_W(0104510546573), /* HRRES */
    DAS_W(0104511722561), /* HRROI */
    DAS_W(0104511732562), /* HRROM */
    DAS_W(0104511746563), /* HRROS */
    DAS_W(0104513222551), /* HRRZI */
    DAS_W(0104513232552), /* HRRZM */
    DAS_W(0104513246553), /* HRRZS */
    DAS_W(0111046604233), /* IDIVB */
    DAS_W(0111046622231), /* IDIVI */
    DAS_W(0111046632232), /* IDIVM */
    DAS_W(0113325404223), /* IMULB */
    DAS_W(0113325422221), /* IMULI */
    DAS_W(0113325432222), /* IMULM */
    DAS_W(0125266002324), /* JUMPA */
    DAS_W(0125266012322), /* JUMPE */
    DAS_W(0125266016327), /* JUMPG */
    DAS_W(0125266030321), /* JUMPL */
    DAS_W(0125266034326), /* JUMPN */
    DAS_W(0153730522201), /* MOVEI */
    DAS_W(0153730532202), /* MOVEM */
    DAS_W(0153730546203), /* MOVES */
    DAS_W(0153731522215), /* MOVMI */
    DAS_W(0153731532216), /* MOVMM */
    DAS_W(0153731546217), /* MOVMS */
    DAS_W(0153731622211), /* MOVNI */
    DAS_W(0153731632212), /* MOVNM */
    DAS_W(0153731646213), /* MOVNS */
    DAS_W(0153732322205), /* MOVSI */
    DAS_W(0153732332206), /* MOVSM */
    DAS_W(0153732346207), /* MOVSS */
    DAS_W(0174414104457), /* ORCAB */
    DAS_W(0174414122455), /* ORCAI */
    DAS_W(0174414132456), /* ORCAM */
    DAS_W(0174414204473), /* ORCBB */
    DAS_W(0174414222471), /* ORCBI */
    DAS_W(0174414232472), /* ORCBM */
    DAS_W(0174415504467), /* ORCMB */
    DAS_W(0174415522465), /* ORCMI */
    DAS_W(0174415532466), /* ORCMM */
    DAS_W(0205315024260), /* PUSHJ */
    DAS_W(0231320104427), /* SETAB */
    DAS_W(0231320122425), /* SETAI */
    DAS_W(0231320132426), /* SETAM */
    DAS_W(0231320302450), /* SETCA */
    DAS_W(0231320332460), /* SETCM */
    DAS_W(0231321504417), /* SETMB */
    DAS_W(0231321522415), /* SETMI */
    DAS_W(0231321532416), /* SETMM */
    DAS_W(0231321704477), /* SETOB */
    DAS_W(0231321722475), /* SETOI */
    DAS_W(0231321732476), /* SETOM */
    DAS_W(0231323204403), /* SETZB */
    DAS_W(0231323222401), /* SETZI */
    DAS_W(0231323232402), /* SETZM */
    DAS_W(0232646002334), /* SKIPA */
    DAS_W(0232646012332), /* SKIPE */
    DAS_W(0232646016337), /* SKIPG */
    DAS_W(0232646030331), /* SKIPL */
    DAS_W(0232646034336), /* SKIPN */
    DAS_W(0233650712365), /* SOJGE */
    DAS_W(0233651412363), /* SOJLE */
    DAS_W(0233714712375), /* SOSGE */
    DAS_W(0233715412373) /* SOSLE */
};
static const das_word_t das_op_six[DAS_OP_SIX_COUNT] = {
    DAS_W(0000270406042), /* ANDCAB */
    DAS_W(0000270406051), /* ANDCAI */
    DAS_W(0000270406055), /* ANDCAM */
    DAS_W(0000270406102), /* ANDCBB */
    DAS_W(0000270406111), /* ANDCBI */
    DAS_W(0000270406115), /* ANDCBM */
    DAS_W(0000270406642), /* ANDCMB */
    DAS_W(0000270406651), /* ANDCMI */
    DAS_W(0000270406655), /* ANDCMM */
    DAS_W(0000660503102), /* CLEARB */
    DAS_W(0000660503111), /* CLEARI */
    DAS_W(0000660503115), /* CLEARM */
    DAS_W(0001065754255), /* DMOVEM */
    DAS_W(0001065754715), /* DMOVNM */
    DAS_W(0001342412704), /* EXTEND */
    DAS_W(0002525540345), /* JUMPGE */
    DAS_W(0002525540605), /* JUMPLE */
    DAS_W(0004626406042), /* SETCAB */
    DAS_W(0004626406051), /* SETCAI */
    DAS_W(0004626406055), /* SETCAM */
    DAS_W(0004626406642), /* SETCMB */
    DAS_W(0004626406651), /* SETCMI */
    DAS_W(0004626406655), /* SETCMM */
    DAS_W(0004655140345), /* SKIPGE */
    DAS_W(0004655140605), /* SKIPLE */
    DAS_W(0006065754251) /* XMOVEI */
};
#endif
#if !defined(DAS_NATIVE_LAYOUT_TABLE)
static const das_word_t das_op_info_six[] = {
    DAS_W(0002055022412),
    DAS_W(0002215102442),
    DAS_W(0002115042422),
    DAS_W(0002015002402),
    DAS_W(0004522253123),
    DAS_W(0001524646453),
    DAS_W(0002245124463),
    DAS_W(0002305144335),
    DAS_W(0001557032000) /* SKIPLE, XMOVEI (0415, nonbase), unused */
};
#elif DAS_ENABLE_OPTIMIZER
/* Pass 1 needs exact skip classification, but not the complete opcode
 * encoding table.  One bit per sorted mnemonic preserves optimizer semantics
 * while avoiding phase-2-only encoding metadata in the resident image. */
static const das_word_t das_op_skip_bits[] = {
    DAS_W(000000000000),
    DAS_W(001703640003),
    DAS_W(737760000000),
    DAS_W(000000000000),
    DAS_W(000000000001),
    DAS_W(743777777777),
    DAS_W(777777400037),
    DAS_W(400000000000),
    DAS_W(000000000000),
    DAS_W(000000000037),
    DAS_W(140000000600)
};
#endif
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static das_word_t das_mask36(das_word_t x) { return x & DAS_WORD_MASK; }
#endif /* native stage */
#ifndef DAS_NATIVE_STAGE
#if defined(DAS_NATIVE_LAYOUT_TABLE)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static int lookup_op_mn(das_word_t m, int *nonbase)
{
    unsigned int lo;
    unsigned int hi;
    unsigned int mid;

    lo = 0U;
    hi = DAS_OP_COUNT;
    if (nonbase != 0)
        *nonbase = 0;
    while (lo < hi) {
        mid = lo + (hi - lo) / 2U;
        {
            das_word_t key;
            if (mid < DAS_OP3_COUNT) {
                key = das_op_mn_three[mid / 2U];
                key = (mid & 1U) ? (key & DAS_HALF_MASK) : (key >> 18U);
            } else {
                key = das_op_mn_rest[mid - DAS_OP3_COUNT];
            }
            if (m < key)
                hi = mid;
            else if (m > key)
                lo = mid + 1U;
            else
                return 0;
        }

    }
    return -1;
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int lookup_op_key5(das_word_t m, int *nonbase)
{
    unsigned int lo;
    unsigned int hi;
    unsigned int mid;
    das_word_t entry;
    das_word_t key;
    unsigned int info;

    lo = 0U;
    hi = DAS_OP_COUNT;
    while (lo < hi) {
        mid = lo + (hi - lo) / 2U;
        if (mid < DAS_OP_COMPACT_COUNT) {
            entry = das_op_compact[mid];
            key = entry >> 10U;
        } else {
            key = das_op_six[mid - DAS_OP_COMPACT_COUNT];
        }
        if (m < key)
            hi = mid;
        else if (m > key)
            lo = mid + 1U;
        else {
            if (mid < DAS_OP_COMPACT_COUNT)
                info = (unsigned int)(entry & DAS_W(01777));
            else {
                unsigned int index;
                unsigned int shift;

                index = mid - DAS_OP_COMPACT_COUNT;
                shift = (2U - index % DAS_OP_INFO_PER_WORD) * 10U;
                info = (unsigned int)((das_op_info_six[
                    index / DAS_OP_INFO_PER_WORD] >> shift) & DAS_W(01777));
            }
            if (nonbase != 0)
                *nonbase = (info & 01000U) != 0U;
            return (int)(info & 0777U);
        }
    }
    if (nonbase != 0)
        *nonbase = 0;
    return -1;
}
#endif /* native stage */
#ifndef DAS_NATIVE
/* Host-side optimizer and macro validation still pass six-bit packed
 * mnemonic values to lookup_op_mn().  Preserve that interface and
 * convert to the new five-bit key only at this boundary.  Native
 * phase 2 calls lookup_op_key5() directly without resident overhead. */
static int lookup_op_mn(das_word_t m, int *nonbase)
{
    das_word_t key;
    unsigned int shift;

    key = DAS_W(0);
    shift = 0U;
    while (m != DAS_W(0)) {
        key |= (m & DAS_W(077)) << shift;
        m >>= 6U;
        shift += 5U;
    }
    return lookup_op_key5(key, nonbase);
}
#endif
#endif
#else
/* Native opcode families. Each 36-bit entry contains a five-bit
 * alphabet key (up to five letters) and an 11-bit descriptor.
 * Bit 10 marks a complete family. Its aligned base opcode leaves
 * two low bits for the suffix class: IMB/LMB, IMS, condition, test.
 * Bit 9 retains nonbase except for test families, where it holds
 * the low opcode bit. Complete family expansions are disjoint.
 * No new spellings are accepted.
 */
#if defined(DAS_NATIVE_STAGE) && (DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5)
static const das_word_t das_op_family_v18[] = {
    DAS_W(0000011022270), /* ADD family 0 */
    DAS_W(0000013422404), /* AND family 0 */
    DAS_W(0000013652342), /* AOJ family 2 */
    DAS_W(0000013716352), /* AOS family 2 */
    DAS_W(0000014640240), /* ASH */
    DAS_W(0000023120251), /* BLT */
    DAS_W(0000030246302), /* CAI family 2 */
    DAS_W(0000030266312), /* CAM family 2 */
    DAS_W(0000041471131), /* DFN */
    DAS_W(0000042332234), /* DIV family 0 */
    DAS_W(0000044010137), /* DPB */
    DAS_W(0000054332444), /* EQV family 0 */
    DAS_W(0000060223140), /* FAD family 0 */
    DAS_W(0000061133170), /* FDV family 0 */
    DAS_W(0000062341122), /* FIX */
    DAS_W(0000063303160), /* FMP family 0 */
    DAS_W(0000064613150), /* FSB family 0 */
    DAS_W(0000064615132), /* FSC */
    DAS_W(0000103062501), /* HLL family 1 */
    DAS_W(0000103112545), /* HLR family 1 */
    DAS_W(0000104462505), /* HRL family 1 */
    DAS_W(0000104512541), /* HRR family 1 */
    DAS_W(0000110500133), /* IBP */
    DAS_W(0000113712434), /* IOR family 0 */
    DAS_W(0000124404267), /* JRA */
    DAS_W(0000124604266), /* JSA */
    DAS_W(0000124700265), /* JSP */
    DAS_W(0000124710264), /* JSR */
    DAS_W(0000141010135), /* LDB */
    DAS_W(0000144640242), /* LSH */
    DAS_W(0000150301257), /* MAP */
    DAS_W(0000155262224), /* MUL family 0 */
    DAS_W(0000174410437), /* ORB */
    DAS_W(0000174444435), /* ORI */
    DAS_W(0000174464436), /* ORM */
    DAS_W(0000203700262), /* POP */
    DAS_W(0000223720241), /* ROT */
    DAS_W(0000233652362), /* SOJ family 2 */
    DAS_W(0000233716372), /* SOS family 2 */
    DAS_W(0000235212274), /* SUB family 0 */
    DAS_W(0000241016653), /* TDC family 3 */
    DAS_W(0000241072613), /* TDN family 3 */
    DAS_W(0000241076673), /* TDO family 3 */
    DAS_W(0000241152633), /* TDZ family 3 */
    DAS_W(0000243017643), /* TLC family 3 */
    DAS_W(0000243073603), /* TLN family 3 */
    DAS_W(0000243077663), /* TLO family 3 */
    DAS_W(0000243153623), /* TLZ family 3 */
    DAS_W(0000244416643), /* TRC family 3 */
    DAS_W(0000244472603), /* TRN family 3 */
    DAS_W(0000244476663), /* TRO family 3 */
    DAS_W(0000244552623), /* TRZ family 3 */
    DAS_W(0000244617653), /* TSC family 3 */
    DAS_W(0000244673613), /* TSN family 3 */
    DAS_W(0000244677673), /* TSO family 3 */
    DAS_W(0000244753633), /* TSZ family 3 */
    DAS_W(0000251405130), /* UFA */
    DAS_W(0000300720256), /* XCT */
    DAS_W(0000303712430), /* XOR family 0 */
    DAS_W(0000632014244), /* ASHC */
    DAS_W(0001032275715), /* BCIO */
    DAS_W(0001232275714), /* BSIO */
    DAS_W(0001514415247), /* CIRC */
    DAS_W(0002011021114), /* DADD */
    DAS_W(0002042331117), /* DDIV */
    DAS_W(0002060221110), /* DFAD */
    DAS_W(0002061131113), /* DFDV */
    DAS_W(0002063301112), /* DFMP */
    DAS_W(0002064611111), /* DFSB */
    DAS_W(0002155261116), /* DMUL */
    DAS_W(0002235211115), /* DSUB */
    DAS_W(0002700640250), /* EXCH */
    DAS_W(0003011113144), /* FADR family 0 */
    DAS_W(0003045513174), /* FDVR family 0 */
    DAS_W(0003116111126), /* FIXR */
    DAS_W(0003145111127), /* FLTR */
    DAS_W(0003154113164), /* FMPR family 0 */
    DAS_W(0003230513154), /* FSBR family 0 */
    DAS_W(0003460221102), /* GFAD */
    DAS_W(0003461131107), /* GFDV */
    DAS_W(0003463301106), /* GFMP */
    DAS_W(0003464611103), /* GFSB */
    DAS_W(0004013120254), /* HALT */
    DAS_W(0004143026531), /* HLLE family 1 */
    DAS_W(0004143076521), /* HLLO family 1 */
    DAS_W(0004143152511), /* HLLZ family 1 */
    DAS_W(0004144426575), /* HLRE family 1 */
    DAS_W(0004144476565), /* HLRO family 1 */
    DAS_W(0004144552555), /* HLRZ family 1 */
    DAS_W(0004223026535), /* HRLE family 1 */
    DAS_W(0004223076525), /* HRLO family 1 */
    DAS_W(0004223152515), /* HRLZ family 1 */
    DAS_W(0004224426571), /* HRRE family 1 */
    DAS_W(0004224476561), /* HRRO family 1 */
    DAS_W(0004224552551), /* HRRZ family 1 */
    DAS_W(0004442332230), /* IDIV family 0 */
    DAS_W(0004444010136), /* IDPB */
    DAS_W(0004541010134), /* ILDB */
    DAS_W(0004555262220), /* IMUL family 0 */
    DAS_W(0005060660255), /* JFCL */
    DAS_W(0005061474243), /* JFFO */
    DAS_W(0005224720254), /* JRST */
    DAS_W(0005236315104), /* JSYS */
    DAS_W(0005253302322), /* JUMP family 2 */
    DAS_W(0006232014246), /* LSHC */
    DAS_W(0006575426201), /* MOVE family 1 */
    DAS_W(0006575466215), /* MOVM family 1 */
    DAS_W(0006575472211), /* MOVN family 1 */
    DAS_W(0006575516205), /* MOVS family 1 */
    DAS_W(0007620606454), /* ORCA family 0 */
    DAS_W(0007620612470), /* ORCB family 0 */
    DAS_W(0007620666464), /* ORCM family 0 */
    DAS_W(0010174050263), /* POPJ */
    DAS_W(0010254640261), /* PUSH */
    DAS_W(0011042275712), /* RDIO */
    DAS_W(0011175014245), /* ROTC */
    DAS_W(0011455006424), /* SETA family 0 */
    DAS_W(0011455066414), /* SETM family 0 */
    DAS_W(0011455076474), /* SETO family 0 */
    DAS_W(0011455152400), /* SETZ family 0 */
    DAS_W(0011532302332), /* SKIP family 2 */
    DAS_W(0012113625710), /* TIOE */
    DAS_W(0012113671711), /* TION */
    DAS_W(0012521271100), /* UJEN */
    DAS_W(0013622275713), /* WRIO */
    DAS_W(0022120501133), /* ADJBP */
    DAS_W(0022124701105), /* ADJSP */
    DAS_W(0027040606410), /* ANDCA family 0 */
    DAS_W(0027040612440), /* ANDCB family 0 */
    DAS_W(0027040666420), /* ANDCM family 0 */
    DAS_W(0027422470253), /* AOBJN */
    DAS_W(0027422500252), /* AOBJP */
    DAS_W(0030222221700), /* APRID */
    DAS_W(0041513611725), /* BCIOB */
    DAS_W(0051513611724), /* BSIOB */
    DAS_W(0066050312400), /* CLEAR family 0 */
    DAS_W(0106575425120), /* DMOVE */
    DAS_W(0106575471121), /* DMOVN */
    DAS_W(0140444461145), /* FADRL */
    DAS_W(0142264461175), /* FDVRL */
    DAS_W(0146604461165), /* FMPRL */
    DAS_W(0151424461155), /* FSBRL */
    DAS_W(0406575425052), /* PMOVE */
    DAS_W(0412632050260), /* PUSHJ */
    DAS_W(0442113611722), /* RDIOB */
    DAS_W(0462640606450), /* SETCA family 0 */
    DAS_W(0462640666460), /* SETCM family 0 */
    DAS_W(0504571211720), /* TIOEB */
    DAS_W(0504573411721), /* TIONB */
    DAS_W(0526575425704), /* UMOVE */
    DAS_W(0571113611723), /* WRIOB */
};

static int das_op_stem_v18(das_word_t m)
{
    unsigned int lo=0U, hi=sizeof(das_op_family_v18)/sizeof(das_op_family_v18[0]);
    unsigned int mid;
    das_word_t entry,key;
    if (m < (DAS_W(1)<<25U)) {
    while (lo<hi) {
        mid=(lo+hi)>>1U;
        entry=das_op_family_v18[mid];
        key=entry>>11U;
        if (m<key) hi=mid;
        else if (m>key) lo=mid+1U;
        else return (int)(entry&DAS_W(03777));
    }
    } else {
    if (m == DAS_W(0001065754255)) return 01124; /* DMOVEM */
    if (m == DAS_W(0001065754715)) return 01125; /* DMOVNM */
    if (m == DAS_W(0001342412704)) return 01123; /* EXTEND */
    if (m == DAS_W(0004065754255)) return 01053; /* PMOVEM */
    if (m == DAS_W(0005265754255)) return 01705; /* UMOVEM */
    if (m == DAS_W(0006065754251)) return 01415; /* XMOVEI */
    }
    return -1;
}

/* Three bits of offset per family class, indexed by the final
 * five-bit letter. Zero is not a legal nonempty suffix. Class 4
 * is the unrounded floating L/M/B form of class 0. */
static const unsigned int das_op_suffix_v18[32] = {
    000000U, 004400U, 030003U, 000000U, 000000U, 002200U, 000000U, 000700U,
    000000U, 000011U, 000000U, 000000U, 010100U, 020022U, 006600U, 000000U,
    000000U, 000000U, 000000U, 000030U, 000000U, 000000U, 000000U, 000000U,
    000000U, 000000U, 000000U, 000000U, 000000U, 000000U, 000000U, 000000U,
};
static int lookup_op_key5(das_word_t m, int *nonbase)
{
    int info=-1, kind, offset=0;
    unsigned int suffix=das_op_suffix_v18[m&037U];
    if (m >= (DAS_W(1)<<20U)) {
        unsigned int pair=(unsigned int)(m&01777U);
        if (pair==0605U || pair==0345U) { /* LE / GE */
            info=das_op_stem_v18(m>>10U);
            if (info>=0 && (info&02003)==02002)
                offset=pair==0605U ? 3 : 5;
        }
    }
    if (!offset && suffix && m >= (DAS_W(1)<<15U)) {
        info=das_op_stem_v18(m>>5U);
        if (info>=0 && (info&02000)) {
            kind=info&3;
            if (kind==0 && (info&01004)==01000) kind=4;
            offset=(suffix>>(3U*(unsigned int)kind))&7U;
        }
    }
    if (!offset) info=das_op_stem_v18(m);
    if (info>=0 && (info&02000)) {
        if ((info&3)==3) info=(info&0774)|((info>>9U)&1);
        else info&=01774;
        info+=offset;
    }
    if (nonbase) *nonbase=info>=0 && (info&01000)!=0;
    return info<0 ? -1 : info&0777;
}

#endif
#endif
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static das_word_t das_enc_mem(unsigned int op, unsigned int ac, int ind, int xr, unsigned int y) { return das_mask36(((das_word_t)op << 27) | ((das_word_t)(ac & 017) << 23) | ((das_word_t)(ind & 1) << 22) | ((das_word_t)(xr & 017) << 18) | (y & DAS_HALF_MASK)); }
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE)
static void das_bitmap_set(das_word_t *map, unsigned int off) { map[off / 36U] |= (DAS_W(1) << (35U - (off % 36U))); }
#endif /* native stage */
#if DAS_ENABLE_OPTIMIZER
static void das_bitmap_clear(das_word_t *map, unsigned int off) { map[off / 36U] &= ~(DAS_W(1) << (35U - (off % 36U))); }
static int das_bitmap_get(das_word_t *map, unsigned int off) { return (map[off / 36U] & (DAS_W(1) << (35U - (off % 36U)))) != 0; }
#endif
#endif

#if defined(DAS_NATIVE_SELFTEST)
#define DAS_NREC_END 0U
#define DAS_NREC_LABEL 1U
#define DAS_NREC_OP_SYM 2U
#define DAS_NREC_OP_ABS 3U
#define DAS_NREC_WORD 4U
#define DAS_NREC_BSS 5U
#define DAS_NMAX_SYM 16U
#define DAS_NMAX_IMAGE 128U

struct das_nrec {
    unsigned int kind;
    unsigned int sym;
    unsigned int op;
    unsigned int ac;
    unsigned int arg;
    das_word_t word;
};

int das_native_assemble_mem(const struct das_nrec *src,
                                   das_word_t *out,
                                   unsigned int outmax,
                                   unsigned int *outwords)
{
    unsigned int symv[DAS_NMAX_SYM];
    unsigned int loc, bss, i, image_words, reloc_words, outp, relbase;

    for (i = 0; i < DAS_NMAX_SYM; i++) symv[i] = DAS_HALF_MASK;

    loc = 0;
    bss = 0;
    for (i = 0; src[i].kind != DAS_NREC_END; i++) {
        if (src[i].kind == DAS_NREC_LABEL) {
            if (src[i].sym >= DAS_NMAX_SYM) return 10;
            symv[src[i].sym] = loc;
        } else if (src[i].kind == DAS_NREC_BSS) {
            bss += src[i].arg;
        } else {
            if (loc >= DAS_NMAX_IMAGE) return 11;
            loc++;
        }
    }
    image_words = loc;
    if (image_words == 0) return 12;
    reloc_words = (image_words + 35U) / 36U;
    if (outmax < 2U + image_words + reloc_words) return 30;

    out[0] = DAS_WORD(DAS_MAGIC_DXR, 0);
    out[1] = DAS_WORD(image_words, bss);
    for (i = 0; i < image_words + reloc_words; i++) out[2U + i] = 0;
    relbase = 2U + image_words;

    loc = 0;
    for (i = 0; src[i].kind != DAS_NREC_END; i++) {
        if (src[i].kind == DAS_NREC_LABEL || src[i].kind == DAS_NREC_BSS) continue;
        outp = 2U + loc;
        if (src[i].kind == DAS_NREC_OP_SYM) {
            if (src[i].arg >= DAS_NMAX_SYM || symv[src[i].arg] == DAS_HALF_MASK) return 20;
            out[outp] = das_enc_mem(src[i].op, src[i].ac, 0, 0,
                                    symv[src[i].arg]);
            das_bitmap_set(out + relbase, loc);
        } else if (src[i].kind == DAS_NREC_OP_ABS) {
            out[outp] = das_enc_mem(src[i].op, src[i].ac, 0, 0,
                                    src[i].arg);
        } else if (src[i].kind == DAS_NREC_WORD) {
            out[outp] = src[i].word & DAS_WORD_MASK;
        } else {
            return 23;
        }
        loc++;
    }

    *outwords = 2U + image_words + reloc_words;
    return 0;
}

#ifdef DAS_NATIVE_SELFTEST
int das_native_selftest(void)
{
    static const struct das_nrec src[] = {
        {DAS_NREC_LABEL, 1, 0, 0, 0, 0},
        {DAS_NREC_OP_SYM, 0, 0201, 1, 2, 0},
        {DAS_NREC_OP_SYM, 0, 0254, 0, 3, 0},
        {DAS_NREC_LABEL, 2, 0, 0, 0, 0},
        {DAS_NREC_WORD, 0, 0, 0, 0, DAS_W(0123456)},
        {DAS_NREC_LABEL, 3, 0, 0, 0, 0},
        {DAS_NREC_OP_ABS, 0, 0254, 0, 0, 0},
        {DAS_NREC_BSS, 0, 0, 0, 5, 0},
        {DAS_NREC_END, 0, 0, 0, 0, 0}
    };
    static const das_word_t expect[] = {
        DAS_WORD(DAS_W(0447062), 0),
        DAS_WORD(4, 5),
        DAS_W(0201040000002),
        DAS_W(0254000000003),
        DAS_W(0000000123456),
        DAS_W(0254000000000),
        DAS_W(0600000000000)
    };
    das_word_t out[16];
    unsigned int n, i;
    int rc;

    if (DAS_MAGIC_DXR != DAS_W(0447062)) return 1;
    if (das_enc_mem(0201, 1, 0, 0, 2) != DAS_W(0201040000002)) return 2;
    rc = das_native_assemble_mem(src, out, 16U, &n);
    if (rc != 0) return 100 + rc;
    if (n != (sizeof(expect) / sizeof(expect[0]))) return 4;
    for (i = 0; i < n; i++) {
        if ((out[i] & DAS_WORD_MASK) != expect[i]) return 20 + (int)i;
    }
    return 0;
}
#endif /* DAS_NATIVE_SELFTEST */
#endif /* DAS_NATIVE_SELFTEST */

#ifndef DAS_NATIVE_CORE_ONLY
#define DAS_MAX_WORK_WORDS 65536U
#define DAS_TARGET_CHARS_PER_WORD 4U
#ifdef DAS_NATIVE
#define DAS_SYM_BUCKETS 64U
/* Native symbol capacity is spill-backed, so the bucket array is only a
 * lookup accelerator.  64 heads plus a seven-entry direct cache preserve
 * unbounded spill-backed symbol capacity while leaving room for the
 * one-process DAS1->DAS2 EXEC chain under the 040000-word process limit.
 * Both counts affect lookup speed, not accepted symbol semantics. */
#define DAS_SYM_CACHE_ENTRIES 7U
#define DAS_PARSER_WORK_WORDS 1536U
#else
#define DAS_SYM_BUCKETS 2048U
#define DAS_SYM_CACHE_ENTRIES 55U
#define DAS_PARSER_WORK_WORDS 4096U
#endif
#define DAS_SYM_NAME_WORDS \
    ((DAS_MAX_NAME + DAS_TARGET_CHARS_PER_WORD) / DAS_TARGET_CHARS_PER_WORD)
/* Public object names retain the four-lane encoding. Only the staged
 * native private symbol spill and cache share a record. */
#ifdef DAS_NATIVE_STAGE
#define DAS_SYM_SPILL_NAME_WORDS DAS_SYM_NAME_WORDS
#define DAS_SYM_VALID_V16 (DAS_W(1)<<35U)
#else
#define DAS_SYM_SPILL_NAME_WORDS DAS_SYM_NAME_WORDS
#endif
#define DAS_SYM_RECORD_WORDS (3U + DAS_SYM_SPILL_NAME_WORDS)
#define DAS_LIT_TEXT_WORDS \
    ((DAS_MAX_LINE - 1U + DAS_TARGET_CHARS_PER_WORD - 1U) / \
        DAS_TARGET_CHARS_PER_WORD)
#define DAS_LIT_RECORD_WORDS (1U + DAS_LIT_TEXT_WORDS)
#ifdef DAS_NATIVE_STAGE
#define DAS_SYM_CACHE_SLOT_WORDS DAS_SYM_RECORD_WORDS
#define DAS_SYM_HEAD_WORDS (DAS_SYM_BUCKETS/2U)
#else
#define DAS_SYM_CACHE_SLOT_WORDS (DAS_SYM_NAME_WORDS + 5U)
#define DAS_SYM_HEAD_WORDS DAS_SYM_BUCKETS
#endif
#define DAS_FIXED_WORK_WORDS \
    (DAS_PARSER_WORK_WORDS + DAS_SYM_HEAD_WORDS + \
        DAS_SYM_CACHE_ENTRIES * DAS_SYM_CACHE_SLOT_WORDS + \
        DAS_WORD_INPUT_BUFFER)

struct sym { char name[DAS_MAX_NAME + 1]; int sec; das_word_t off; };
struct das_wordfile {
    FILE *file;
    unsigned int words;
#ifdef DAS_NATIVE
    /* Native scratch names share one immutable private prefix.
     * Retain only the suffix, not a full path for every open file. */
#ifdef DAS_NATIVE_STAGE
    unsigned int suffix;
#else
    const char *suffix;
#endif
#endif
};
struct das_sym_cache {
#ifdef DAS_NATIVE_STAGE
    das_word_t record[DAS_SYM_RECORD_WORDS];
#else
    das_word_t hash;
    unsigned int record;
    int valid;
    struct sym sym;
#endif
};
struct das_sym_store {
#ifdef DAS_NATIVE_STAGE
    struct das_sym_head_pair_v13 {
        unsigned int even : 18;
        unsigned int odd : 18;
    } heads[DAS_SYM_BUCKETS/2U];
#else
    unsigned int heads[DAS_SYM_BUCKETS];
#endif
    struct das_sym_cache cache[DAS_SYM_CACHE_ENTRIES];
    struct das_wordfile spill;
    unsigned int records;
#ifndef DAS_NATIVE_STAGE
    unsigned int lookups;
    unsigned int probes;
#endif
};
struct das_lit_store {
    struct das_wordfile spill;
    unsigned int records;
    unsigned int words;
    unsigned int image_words;
    unsigned int read_next;
    unsigned int read_pos;
    unsigned int read_count;
    unsigned int read_records;
#ifndef DAS_NATIVE_STAGE
    das_word_t read_buffer[DAS_WORD_INPUT_BUFFER];
#endif
};
enum das_token {
    DAS_TOK_OTHER = 0,
    DAS_TOK_TEXT,
    DAS_TOK_DATA,
    DAS_TOK_BSS,
    DAS_TOK_PSECT,
    DAS_TOK_DIRECTIVE,
    DAS_TOK_NO_WORDS,
    DAS_TOK_ENTRY,
    DAS_TOK_ERROR,
    DAS_TOK_WARNING,
    DAS_TOK_RADIX,
    DAS_TOK_BLOCK,
    DAS_TOK_SPACE,
    DAS_TOK_COMM,
    DAS_TOK_LCOMM,
    DAS_TOK_BYTE,
    DAS_TOK_ASCII,
    DAS_TOK_ASCIZ,
    DAS_TOK_SIXBIT,
    DAS_TOK_WORD,
    DAS_TOK_EXP,
    DAS_TOK_LONG,
    DAS_TOK_POINT,
    DAS_TOK_GIW,
    DAS_TOK_OWGBP,
    DAS_TOK_ORG,
    DAS_TOK_EQU,
    DAS_TOK_SET,
    DAS_TOK_ALIGN,
    DAS_TOK_GLOBAL,
    DAS_TOK_EXTERN
#ifndef DAS_NATIVE
    , DAS_TOK_ABI
#endif
};
struct das_parsed_line {
    char *label;
    size_t label_len;
    char *stmt;
    char *rest;
    char key[DAS_MAX_NAME + 1];
    enum das_token token;
#if DAS_ENABLE_OPTIMIZER
    das_word_t mnemonic;
    unsigned int operand_ac;
    unsigned int operand_reg;
    das_word_t operand_integer;
    char *operand;
    int has_operand_ac;
    int operand_is_reg;
    int operand_is_integer;
    int operand_integer_negative;
#endif
    int was_pseudo;
};
#define DAS_MAX_COND_DEPTH 18U
struct das_cond_state {
    unsigned int depth;
    das_word_t active_bits;
    das_word_t else_bits;
};
struct das_macro_frame {
    unsigned int def_pos;
    const struct das_macro_frame *parent;
};
struct das_iter_frame {
    unsigned int name_pos;
    unsigned int value_pos;
    const struct das_iter_frame *parent;
#ifdef DAS_NATIVE_STAGE
    unsigned int next_pos;
#endif
};
#ifndef DAS_NATIVE
struct das_obj_global {
    char name[DAS_MAX_NAME + 1];
};
struct das_obj_reloc {
    int loc_sec;
    int type;
    int target_sec;
    unsigned int offset;
    unsigned int symbol;
    das_word_t addend;
};
#endif
struct asmctx {
#ifdef DAS_NATIVE
    /* Owned by the native main argument frame throughout both passes. */
    const char *scratch_base;
#endif
    struct das_sym_store sym_store;
    struct das_lit_store lit_store;
    struct das_wordfile rept_spill;
    struct das_wordfile ir_spill;
#if defined(DAS_NATIVE) && !defined(DAS_NATIVE_PHASE1_ONLY)
    struct das_wordfile relmap_spill;
#endif
#ifdef DAS_NATIVE
    struct das_wordfile obj_reloc_spill;
    unsigned int obj_reloc_count;
#endif
    unsigned int loc[4];
    unsigned int entry;
    unsigned int relmap_words;
#ifndef DAS_NATIVE_STAGE
    unsigned int peak_work_words;
    unsigned int parser_classifications;
    unsigned int parser_token_probes;
#endif
#if DAS_ENABLE_OPTIMIZER
    unsigned int opt_window_len;
    unsigned int opt_value[16];
    unsigned int opt_prev_move;
    unsigned int opt_prev_move_ac;
    unsigned int opt_prev_zero;
    unsigned int opt_prev_zero_ac;
    unsigned int opt_prev_immediate;
    unsigned int opt_prev_immediate_ac;
    unsigned int opt_prev_immediate_value;
    unsigned int opt_prev_movei_any;
    unsigned int opt_prev_movei_any_ac;
    unsigned int opt_prev_deadwrite;
    unsigned int opt_prev_deadwrite_ac;
    unsigned int opt_prev_forward_move;
    unsigned int opt_prev_forward_move_ac;
    unsigned int opt_pending_push;
    unsigned int opt_pending_push_temp;
    unsigned int opt_pending_push_ac;
    unsigned int opt_pending_push_kind;
    unsigned int opt_prev_store;
    unsigned int opt_prev_store_ac;
    das_word_t opt_prev_store_ea;
    int opt_prev_store_reloc;
    unsigned int opt_prev_mem;
    unsigned int opt_prev_mem_ac;
    char opt_prev_mem_ea[DAS_MAX_LINE];
    unsigned int opt_prev_lshr;
    unsigned int opt_prev_lshr_ac;
    unsigned int opt_prev_lshr_count;
    unsigned int opt_skip_next;
    unsigned int opt_current_may_be_skipped;
    unsigned int opt_relative_seen;
#endif
    char entry_name[DAS_MAX_NAME + 1];
    int object_mode;
#ifndef DAS_NATIVE
    unsigned int integer_abi; /* 0: untagged, 71 or 72 (decimal). */
#endif
#if !defined(DAS_NATIVE_PHASE1_ONLY)
    int obj_extended; /* 0: DOBJ1, 1: DOBJ2, 2: DOBJ3 */
#endif
    unsigned int obj_global_count;
    unsigned int obj_entry_symbol;
    int eval_section; /* Section of the undisplaced expression dot. */
    int eval_reloc_kind;
    int eval_target_sec;
    unsigned int eval_symbol;
    das_word_t eval_addend;
    int eval_packed_rh;
    int eval_lh_reloc_kind;
    int eval_lh_target_sec;
    unsigned int eval_lh_symbol;
    das_word_t eval_lh_addend;
#ifndef DAS_NATIVE
    struct das_obj_global *obj_globals;
    unsigned int obj_global_cap;
    struct das_obj_reloc *obj_relocs;
    unsigned int obj_reloc_count;
    unsigned int obj_reloc_cap;
#endif
    int eval_silent;
    int pass1_active;
    unsigned int forward_records;
    unsigned int set_serial;
#ifdef DAS_NATIVE_STAGE
    unsigned int layout_set_count;
#endif
    unsigned int source_serial;
};

struct das_output {
    FILE *file;
    struct asmctx *ctx;
    int object_mode;
    unsigned int header_words;
    das_word_t *relmap;
    unsigned int relmap_words;
#if defined(DAS_NATIVE) && !defined(DAS_NATIVE_PHASE1_ONLY)
    struct das_wordfile *relmap_spill;
#endif
    unsigned int image_words;
    unsigned int word_pos;
#ifdef DAS_NATIVE
    das_word_t *buffer;
    unsigned int buffer_first;
    unsigned int buffer_count;
#endif
};

#ifndef DAS_NATIVE
struct host_char_input {
    FILE *file;
    char *buffer;
    unsigned int pos;
    unsigned int count;
};
#endif

struct host_word_input {
    FILE *file;
    das_word_t *buffer;
    unsigned int pos;
    unsigned int count;
};

static unsigned int sec_base(struct asmctx *c, int sec);
#if DAS_ENABLE_OPTIMIZER
static int das_optimize;
#endif
#if !defined(DAS_PHASE2_PROGRAM) && !defined(DAS_NATIVE_PHASE2_ONLY)
#ifdef DAS_NATIVE
DAS_STAGE_VAR int das_object_mode;
#else
static int das_object_mode;
#endif
#endif

#define DAS_MAX_INCLUDE_DEPTH 8U
#define DAS_MAX_REPT_DEPTH 8U
#define DAS_MAX_REPT_COUNT 65535U
#define DAS_MAX_MACRO_DEPTH 8U
#define DAS_MAX_MACRO_ARGS 9U
#define DAS_REPT_NONE 0
#define DAS_REPT_BLOCK 1
#define DAS_REPT_END 2
#define DAS_REPT_IRP 3
#define DAS_REPT_IRPC 4
#define DAS_IR_MAGIC DAS_W(0444163516221) /* SIXBIT /DASIR1/ */
#define DAS_PHASE_MAGIC DAS_W(0444163516223) /* SIXBIT /DASIR3/: 19-word symbol records */
#define DAS_IR_TYPE_SHIFT 30U
#define DAS_IR_TYPE_MASK 077U
#define DAS_IR_COUNT_MASK DAS_W(07777777777)
#define DAS_IR_LINE 1U
#define DAS_IR_RESET 2U
#define DAS_IR_GUARD 3U
#define DAS_PHASE_STATE 4U
#define DAS_PHASE_SYMBOLS 5U
#define DAS_PHASE_LITERALS 6U
#define DAS_PHASE_LINES 7U
#define DAS_PHASE_END 8U
/* Host-only IR record: keep this source word at its relative position. */
#define DAS_IR_LAYOUT_LINE 9U
#define DAS_PHASE_STATE_WORDS 16U
#define DAS_PHASE_F_OPTIMIZE 000001U
#define DAS_PHASE_F_STRICT_BASE 000002U
#define DAS_PHASE_F_KERNEL 000004U
#define DAS_PHASE_F_OBJECT 000010U
#define DAS_REPT_PACK_WORDS \
    ((DAS_MAX_LINE - 1U + DAS_TARGET_CHARS_PER_WORD - 1U) / \
        DAS_TARGET_CHARS_PER_WORD)
#ifdef DAS_NATIVE
#ifdef DAS_NATIVE_STAGE
#define DAS_EXP_FILE 0U
#define DAS_EXP_MACRO 5U
#define DAS_EXP_FRAMES (1U + DAS_MAX_INCLUDE_DEPTH + DAS_MAX_MACRO_DEPTH + DAS_MAX_REPT_DEPTH)
struct das_exp_frame_v1 {
    /* Frame header fits in one 36-bit word. Depths are checked before
     * pushing a child; condition depth is bounded by the parser.
     * Keep body offsets full-width: scratch positions can exceed RH. */
    unsigned int kind : 3;
    unsigned int depth : 4;
    unsigned int macro_depth : 4;
    unsigned int rept_depth : 4;
    unsigned int iter_depth : 4;
    unsigned int cond_depth : 5;
    unsigned int reset_after : 1;
    union {
        struct {
            FILE *file;
            das_word_t packed;
            unsigned int left;
            unsigned int slot : 3;
            unsigned int end : 1;
            unsigned int cstate : 1;
        } file;
        struct {
            unsigned int first, pos, after, left;
        } body;
    } u;
};
/* Layout frames die before the output queue and its packed input
 * record become live. Keep the two emission buffers disjoint. */
DAS_STAGE_VAR union das_layout_output_v2 {
    struct das_exp_frame_v1 frames[DAS_EXP_FRAMES];
    struct {
        das_word_t output[DAS_OUTPUT_BUFFER_WORDS];
        das_word_t record[DAS_REPT_PACK_WORDS];
    } emit;
} das_layout_output_v2;
#define das_exp_frames_v1 (das_layout_output_v2.frames)
#define das_native_output_buffer (das_layout_output_v2.emit.output)

/* Layout and cold leaf preserve the same protected tail. Store each
 * include path in the counted SIXBIT form accepted by SYS_OPEN.
 * The main path is already owned by the resident job.
 * Path slots, packed record and include work buffer are disjoint. */
#ifndef DAS_NATIVE_WINDOW_WORDS
#define DAS_NATIVE_WINDOW_WORDS 10048U
#endif
#ifndef DAS_LAYOUT_TAIL_WORDS
#define DAS_LAYOUT_TAIL_WORDS 273U
#endif
extern kword_t das_overlay_window_v1[];
#define DAS_LAYOUT_INC_WORDS (DAS_MAX_LINE / DAS_TARGET_CHARS_PER_WORD)
#define DAS_LAYOUT_PATH_WORDS (DAS_MAX_INCLUDE_DEPTH * DAS_NATIVE_PATH_WORDS)
#define DAS_LAYOUT_TAIL_BASE (das_overlay_window_v1 + \
    DAS_NATIVE_WINDOW_WORDS - DAS_LAYOUT_TAIL_WORDS)
typedef char das_layout_scratch_fit_v14[
    DAS_LAYOUT_PATH_WORDS + 1U + DAS_REPT_PACK_WORDS +
    DAS_LAYOUT_INC_WORDS <= DAS_LAYOUT_TAIL_WORDS ? 1 : -1];
#define das_native_file_path(i) (DAS_LAYOUT_TAIL_BASE + \
    (i) * DAS_NATIVE_PATH_WORDS)
#define das_native_inc ((char *)(das_overlay_window_v1 + \
    DAS_NATIVE_WINDOW_WORDS - DAS_LAYOUT_INC_WORDS))
#if DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
#define das_native_rept_record (DAS_LAYOUT_TAIL_BASE + DAS_LAYOUT_PATH_WORDS)
#else
#define das_native_rept_record (das_layout_output_v2.emit.record)
#endif
#else
#if !defined(DAS_NATIVE_PHASE2_ONLY)
DAS_STAGE_VAR char das_native_file_paths[DAS_MAX_INCLUDE_DEPTH + 1U]
    [KPATH_MAX_CHARS + 1U];
#endif
#endif
#if !defined(DAS_NATIVE_PHASE2_ONLY) && !defined(DAS_NATIVE_STAGE)
DAS_STAGE_VAR char das_native_inc[DAS_MAX_LINE];
DAS_STAGE_VAR das_word_t das_native_rept_record[1U + DAS_REPT_PACK_WORDS];
#endif
#ifdef DAS_NATIVE_STAGE
/* Source/IR line dies on return from emit. The finish-stage literal
 * stream can then use the same storage. Cold literal canonicalization
 * does not use this line; macro/iterator children exist only in layout. */
DAS_STAGE_VAR union das_source_input_v14 {
    char line[DAS_MAX_LINE];
    das_word_t literal_input[DAS_WORD_INPUT_BUFFER];
} das_source_input_v14;
#define das_native_line (das_source_input_v14.line)
#define das_native_literal_input_v13 (das_source_input_v14.literal_input)
#else
DAS_STAGE_VAR char das_native_line[DAS_MAX_LINE];
#endif
DAS_STAGE_VAR char das_native_tmp[DAS_MAX_LINE];
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#ifndef DAS_NATIVE_STAGE
DAS_STAGE_VAR das_word_t das_native_output_buffer[DAS_OUTPUT_BUFFER_WORDS];
#endif
static das_word_t das_native_phase_input[DAS_WORD_INPUT_BUFFER];
/* DASIR2 line payloads must not share the output queue.  pass2_line() may
 * leave optimized machine words buffered across source lines, so decoding
 * the next source record into that same storage corrupts pending output. */
#ifdef DAS_NATIVE_STAGE
#define das_native_phase_line das_native_rept_record
#else
DAS_STAGE_VAR das_word_t das_native_phase_line[DAS_REPT_PACK_WORDS];
#endif
#endif
static struct asmctx das_native_ctx;
#endif

#ifndef DAS_NATIVE
static int host_char_get(void *arg, unsigned int *ch)
{
    struct host_char_input *in;

    in = (struct host_char_input *)arg;
    if (in->pos >= in->count) {
#ifdef DAS_NATIVE
        int rc;

        rc = dsys_read(in->file->fd, in->buffer,
            DAS_CHAR_INPUT_BUFFER);
        if (rc == 0)
            return DAS_INPUT_EOF;
        if (rc < 0) {
            in->file->error = 1;
            return DAS_INPUT_ERROR;
        }
        in->count = (unsigned int)rc;
#else
        size_t n;

        n = fread(in->buffer, 1U, DAS_CHAR_INPUT_BUFFER,
            in->file);
        if (n == 0U)
            return ferror(in->file) ? DAS_INPUT_ERROR : DAS_INPUT_EOF;
        in->count = (unsigned int)n;
#endif
        in->pos = 0U;
    }
    *ch = (unsigned int)(unsigned char)in->buffer[in->pos++];
    return DAS_INPUT_OK;
}

/* Return nonzero only when the entire host file is a structurally valid
 * S6REC text stream.  Detection is deliberately strict: every 36-bit word
 * must use the canonical eight-byte host container and every record header
 * must be a text record whose payload is completely present.  This avoids
 * classifying ordinary ASCII as S6REC from a coincidental first word. */
static int
host_file_is_s6rec(FILE *f)
{
    unsigned char b[8];
    unsigned long lo;
    unsigned int hi;
    unsigned long len;
    unsigned long words;
    unsigned long i;
    int saw_record;

    if (fseek(f, 0L, SEEK_SET) != 0)
        return 0;
    saw_record = 0;
    for (;;) {
        size_t n;

        n = fread(b, 1U, sizeof(b), f);
        if (n == 0U) {
            if (ferror(f))
                goto not_s6rec;
            break;
        }
        if (n != sizeof(b))
            goto not_s6rec;
        if ((b[4] & 0360U) != 0U || b[5] != 0U || b[6] != 0U || b[7] != 0U)
            goto not_s6rec;
        lo = (unsigned long)b[0] |
            ((unsigned long)b[1] << 8) |
            ((unsigned long)b[2] << 16) |
            ((unsigned long)b[3] << 24);
        hi = (unsigned int)b[4];
        if (hi != 0U)
            goto not_s6rec;
        if (((lo >> DAS_S6REC_TYPE_SHIFT) & DAS_S6REC_TYPE_MASK) !=
            DAS_S6REC_TEXT)
            goto not_s6rec;
        len = lo & DAS_S6REC_COUNT_MASK;
        words = (len + 5UL) / 6UL;
        for (i = 0UL; i < words; ++i) {
            n = fread(b, 1U, sizeof(b), f);
            if (n != sizeof(b))
                goto not_s6rec;
            if ((b[4] & 0360U) != 0U || b[5] != 0U || b[6] != 0U ||
                b[7] != 0U)
                goto not_s6rec;
        }
        saw_record = 1;
    }
    (void)fseek(f, 0L, SEEK_SET);
    clearerr(f);
    return saw_record;

not_s6rec:
    (void)fseek(f, 0L, SEEK_SET);
    clearerr(f);
    return 0;
}

#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int host_word_get(void *arg, das_word_t *word)
{
    struct host_word_input *in;

    in = (struct host_word_input *)arg;
    if (in->pos >= in->count) {
#ifdef DAS_NATIVE
        int rc;

        rc = dsys_read_words(in->file->fd, (kword_t *)in->buffer,
            DAS_WORD_INPUT_BUFFER);
        if (rc == 0)
            return DAS_INPUT_EOF;
        if (rc < 0) {
            in->file->error = 1;
            return DAS_INPUT_ERROR;
        }
        in->count = (unsigned int)rc;
#else
        unsigned int n;

        in->count = 0U;
        for (n = 0U; n < DAS_WORD_INPUT_BUFFER; n++) {
            das_word_t value;
            unsigned int i;
            int c;

            value = DAS_W(0);
            for (i = 0U; i < 8U; i++) {
                c = fgetc(in->file);
                if (c == EOF) {
                    if (i != 0U || ferror(in->file))
                        return DAS_INPUT_ERROR;
                    break;
                }
                value |= ((das_word_t)(unsigned int)c) << (i * 8U);
            }
            if (i == 0U)
                break;
            if ((value & ~DAS_WORD_MASK) != DAS_W(0))
                return DAS_INPUT_ERROR;
            in->buffer[in->count++] = value;
        }
        if (in->count == 0U)
            return DAS_INPUT_EOF;
#endif
        in->pos = 0U;
    }
    *word = in->buffer[in->pos++];
    return DAS_INPUT_OK;
}
#endif /* native stage */
#else
extern int host_word_get(void *arg, das_word_t *word);
#endif

#ifdef DAS_NATIVE
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#ifdef DAS_NATIVE_STAGE
static void store_close(struct asmctx *c);
#endif
DAS_RESIDENT_FN void das_native_die(unsigned int code)
{
    (void)fprintf(stderr, code);
#ifdef DAS_NATIVE_STAGE
    store_close(&das_native_ctx);
#endif
    exit(1);
}
#endif /* native stage */
#else
extern void das_native_die(unsigned int code);
#endif /* resident shared routine */
#define die(msg) das_native_die((unsigned int)(__LINE__ & 077777U))
#else
static void die(const char *msg) { fprintf(stderr, "das: %s\n", msg); exit(1); }
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN unsigned int das_work_words(unsigned int relmap_words)
{
    das_word_t words;

    words = (das_word_t)DAS_FIXED_WORK_WORDS;
    words += (das_word_t)relmap_words;
    if (words > (das_word_t)DAS_MAX_WORK_WORDS)
        die(DAS_DIAG("work memory exceeded", "64 kword work-memory budget exceeded"));
    return (unsigned int)words;
}
#endif /* native stage */
#else
extern unsigned int das_work_words(unsigned int relmap_words);
#endif /* resident shared routine */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN void das_note_work(struct asmctx *c, unsigned int relmap_words)
{
#ifdef DAS_NATIVE_STAGE
    (void)c;
    (void)das_work_words(relmap_words);
#else
    unsigned int words;

    words = das_work_words(relmap_words);
    if (words > c->peak_work_words)
        c->peak_work_words = words;
#endif
}
#endif /* native stage */
#else
extern void das_note_work(struct asmctx *c, unsigned int relmap_words);
#endif /* resident shared routine */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN void strcopy(char *d, const char *s, size_t n) { if (!n) return; while (n > 1 && *s) { *d++ = *s++; n--; } *d = 0; }
#endif /* native stage */
#else
extern void strcopy(char *d, const char *s, size_t n);
#endif /* resident shared routine */
/* Keep standard output suffixes in separate private-name families.
 * DOBJ uses .Oxx, DXR uses .Dxx; neither family increases the basename
 * length. Arbitrary output suffixes retain the historical append rule.
 * The phase transport and every spill file must use the same rule.
 */
#if defined(DAS_NATIVE) || !defined(DAS_PHASE2_PROGRAM)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int private_path_make_v1(const char *base, char *path, size_t cap,
                                const char *suffix)
{
    size_t n = strlen(base);
    const char *dot = strrchr(base, '.');
    int object = 0;

    if (dot != NULL && strcmp(dot, ".DOBJ") == 0) {
        n -= 5U;
        object = 1;
    } else if (dot != NULL && strcmp(dot, ".DXR") == 0)
        n -= 4U;
    /* All internal suffixes are four characters including the dot. */
    if (n + 4U >= cap)
        return -1;
    memcpy(path, base, n);
    memcpy(path + n, suffix, 5U);
    if (object)
        path[n + 1U] = 'O';
    return 0;
}
#endif /* native stage */
#else
extern int private_path_make_v1(const char *base, char *path, size_t cap,
                                const char *suffix);
#endif /* resident shared routine */
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static size_t char_distance(const char *first, const char *last)
{
    size_t n;

    n = 0U;
    while (first != last) {
        first++;
        n++;
    }
    return n;
}
#ifdef DAS_NATIVE_STAGE
static char *skipws(char *p)
{
    while (isspace((unsigned char)*p)) ++p;
    return p;
}
static void rtrim(char *p)
{
    char *end=p+strlen(p);
    /* Preserve zeroing of every trailing space, not only the first. */
    while (end!=p) {
        --end;
        if (!isspace((unsigned char)*end)) break;
        *end=0;
    }
}
#else
static char *skipws(char *p) { while (*p && isspace((unsigned char)*p)) p++; return p; }
static void rtrim(char *p) { size_t n = strlen(p); while (n && isspace((unsigned char)p[n - 1])) p[--n] = 0; }
#endif
#endif /* native stage */
#ifdef DAS_NATIVE
/* Native ASCII7 accepts mixed-case assembly mnemonics, directives and
 * keywords.  Fold only while comparing tokens: never modify source
 * labels or quoted character data. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int das_ascii_upper(int c)
{
    return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;
}
#ifdef DAS_NATIVE_STAGE
static int streqi(const char *a, const char *b)
{
    int x,y;
    do {
        x=das_ascii_upper((unsigned char)*a++);
        y=das_ascii_upper((unsigned char)*b++);
        if (x!=y) return 0;
    } while (x!=0);
    return 1;
}
static int pref_i(const char *a, const char *b, size_t n)
{
    while (n!=0U) {
        if (das_ascii_upper((unsigned char)*a++) !=
            das_ascii_upper((unsigned char)*b++))
            return 0;
        --n;
    }
    return 1;
}
#else
static int streqi(const char *a, const char *b)
{
    while (*a && *b) {
        if (das_ascii_upper((unsigned char)*a) !=
            das_ascii_upper((unsigned char)*b))
            return 0;
        ++a;
        ++b;
    }
    return *a == 0 && *b == 0;
}
static int pref_i(const char *a, const char *b, size_t n)
{
    size_t i;
    for (i = 0; i < n; ++i)
        if (das_ascii_upper((unsigned char)a[i]) !=
            das_ascii_upper((unsigned char)b[i]))
            return 0;
    return 1;
}
#endif
#endif /* native stage */
#else
static int streqi(const char *a, const char *b) { while (*a && *b) { if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0; a++; b++; } return *a == 0 && *b == 0; }
static int pref_i(const char *a, const char *b, size_t n) { size_t i; for (i = 0; i < n; i++) if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return 0; return 1; }
#endif
/* Directive keywords contain only A-Z, so six five-bit letters occupy
 * 30 bits.  One 36-bit table word then holds the key and the six-bit
 * token number instead of two complete 36-bit words per keyword. */
#define DAS_TCH(c) ((das_word_t)((c) - 'A' + 1))
#define DAS_KEY3(a,b,c) ((DAS_TCH(a) << 25) | (DAS_TCH(b) << 20) | (DAS_TCH(c) << 15))
#define DAS_KEY4(a,b,c,d) (DAS_KEY3(a,b,c) | (DAS_TCH(d) << 10))
#define DAS_KEY5(a,b,c,d,e) (DAS_KEY4(a,b,c,d) | (DAS_TCH(e) << 5))
#define DAS_KEY6(a,b,c,d,e,f) (DAS_KEY5(a,b,c,d,e) | DAS_TCH(f))
#define DAS_TOKEN_ENTRY(key,token) (((key) << 6) | (das_word_t)(token))

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
#ifdef DAS_NATIVE_STAGE
/* Native directive and opcode lookup share an exact right-aligned
 * five-bit key. The native directive table is sorted by that key;
 * the host retains its original left-aligned representation. */
static das_word_t mnemonic_key(const char *s);
#else
static das_word_t token_key(const char *s)
{
    das_word_t w;
    unsigned int n;

    w = DAS_W(0);
    n = 0U;
    while (*s != 0 && n < 6U) {
        unsigned int ch;

        ch = (unsigned int)(unsigned char)*s++;
#ifdef DAS_NATIVE_STAGE
        /* Folding is safe here because only ASCII letters are accepted. */
        ch &= ~040U;
#else
        if (ch >= 'a' && ch <= 'z')
            ch = ch - 'a' + 'A';
#endif
        if (ch < 'A' || ch > 'Z')
            return DAS_W(0);
        w = (w << 5) | (das_word_t)(ch - 'A' + 1U);
        n++;
    }
    if (*s && !((w == DAS_KEY6('S','E','C','T','I','O') &&
                 (*s == 'N' || *s == 'n') && !s[1]) ||
                (w == DAS_KEY6('W','A','R','N','I','N') &&
                 (*s == 'G' || *s == 'g') && !s[1])))
        return DAS_W(0);
#ifdef DAS_NATIVE_STAGE
    w <<= 5U*(6U-n);
#else
    while (n++ < 6U)
        w <<= 5;
#endif
    return w;
}

#endif

static enum das_token classify_token(struct asmctx *c, const char *key)
{
#ifdef DAS_NATIVE_STAGE
    static const das_word_t table[] = {
        DAS_TOKEN_ENTRY(DAS_W(0000000005163), DAS_TOK_BSS), /* BSS */
        DAS_TOKEN_ENTRY(DAS_W(0000000012704), DAS_TOK_NO_WORDS), /* END */
        DAS_TOKEN_ENTRY(DAS_W(0000000013065), DAS_TOK_EQU), /* EQU */
        DAS_TOKEN_ENTRY(DAS_W(0000000013420), DAS_TOK_EXP), /* EXP */
        DAS_TOKEN_ENTRY(DAS_W(0000000016467), DAS_TOK_GIW), /* GIW */
        DAS_TOKEN_ENTRY(DAS_W(0000000030743), DAS_TOK_NO_WORDS), /* LOC */
        DAS_TOKEN_ENTRY(DAS_W(0000000037107), DAS_TOK_ORG), /* ORG */
        DAS_TOKEN_ENTRY(DAS_W(0000000046264), DAS_TOK_SET), /* SET */
        DAS_TOKEN_ENTRY(DAS_W(0000000263205), DAS_TOK_BYTE), /* BYTE */
        DAS_TOKEN_ENTRY(DAS_W(0000000336205), DAS_TOK_TEXT), /* CODE */
        DAS_TOKEN_ENTRY(DAS_W(0000000336655), DAS_TOK_COMM), /* COMM */
        DAS_TOKEN_ENTRY(DAS_W(0000000403201), DAS_TOK_DATA), /* DATA */
        DAS_TOKEN_ENTRY(DAS_W(0000000622605), DAS_TOK_NO_WORDS), /* FILE */
        DAS_TOKEN_ENTRY(DAS_W(0000001436707), DAS_TOK_LONG), /* LONG */
        DAS_TOKEN_ENTRY(DAS_W(0000002312164), DAS_TOK_PSECT), /* SECT */
        DAS_TOKEN_ENTRY(DAS_W(0000002413424), DAS_TOK_TEXT), /* TEXT */
        DAS_TOKEN_ENTRY(DAS_W(0000002737104), DAS_TOK_WORD), /* WORD */
        DAS_TOKEN_ENTRY(DAS_W(0000003213117), DAS_TOK_SPACE), /* ZERO */
        DAS_TOKEN_ENTRY(DAS_W(0000005422356), DAS_TOK_ALIGN), /* ALIGN */
        DAS_TOKEN_ENTRY(DAS_W(0000006306451), DAS_TOK_ASCII), /* ASCII */
        DAS_TOKEN_ENTRY(DAS_W(0000006306472), DAS_TOK_ASCIZ), /* ASCIZ */
        DAS_TOKEN_ENTRY(DAS_W(0000011436153), DAS_TOK_BLOCK), /* BLOCK */
        DAS_TOKEN_ENTRY(DAS_W(0000015735164), DAS_TOK_DATA), /* CONST */
        DAS_TOKEN_ENTRY(DAS_W(0000025611023), DAS_TOK_NO_WORDS), /* ENDPS */
        DAS_TOKEN_ENTRY(DAS_W(0000025651131), DAS_TOK_ENTRY), /* ENTRY */
        DAS_TOKEN_ENTRY(DAS_W(0000026244762), DAS_TOK_ERROR), /* ERROR */
        DAS_TOKEN_ENTRY(DAS_W(0000035436114), DAS_TOK_GLOBAL), /* GLOBL */
        DAS_TOKEN_ENTRY(DAS_W(0000044412724), DAS_TOK_NO_WORDS), /* IDENT */
        DAS_TOKEN_ENTRY(DAS_W(0000060336655), DAS_TOK_LCOMM), /* LCOMM */
        DAS_TOKEN_ENTRY(DAS_W(0000076716120), DAS_TOK_OWGBP), /* OWGBP */
        DAS_TOKEN_ENTRY(DAS_W(0000101722724), DAS_TOK_POINT), /* POINT */
        DAS_TOKEN_ENTRY(DAS_W(0000102312164), DAS_TOK_PSECT), /* PSECT */
        DAS_TOKEN_ENTRY(DAS_W(0000110110470), DAS_TOK_RADIX), /* RADIX */
        DAS_TOKEN_ENTRY(DAS_W(0000116002145), DAS_TOK_SPACE), /* SPACE */
        DAS_TOKEN_ENTRY(DAS_W(0000121150605), DAS_TOK_NO_WORDS), /* TITLE */
        DAS_TOKEN_ENTRY(DAS_W(0000675532756), DAS_TOK_COMM), /* COMMON */
        DAS_TOKEN_ENTRY(DAS_W(0001046212164), DAS_TOK_DIRECTIVE), /* DIRECT */
        DAS_TOKEN_ENTRY(DAS_W(0001342413116), DAS_TOK_EXTERN), /* EXTERN */
        DAS_TOKEN_ENTRY(DAS_W(0001661704054), DAS_TOK_GLOBAL), /* GLOBAL */
        DAS_TOKEN_ENTRY(DAS_W(0004474403201), DAS_TOK_DATA), /* RODATA */
        DAS_TOKEN_ENTRY(DAS_W(0004624350457), DAS_TOK_PSECT), /* SECTIO */
        DAS_TOKEN_ENTRY(DAS_W(0004647004464), DAS_TOK_SIXBIT), /* SIXBIT */
        DAS_TOKEN_ENTRY(DAS_W(0005606234456), DAS_TOK_WARNING), /* WARNIN */
    };
#else
    static const das_word_t table[] = {
#ifndef DAS_NATIVE
        DAS_TOKEN_ENTRY(DAS_KEY3('A','B','I'), DAS_TOK_ABI),
#endif
        DAS_TOKEN_ENTRY(DAS_KEY5('A','L','I','G','N'), DAS_TOK_ALIGN),
        DAS_TOKEN_ENTRY(DAS_KEY5('A','S','C','I','I'), DAS_TOK_ASCII),
        DAS_TOKEN_ENTRY(DAS_KEY5('A','S','C','I','Z'), DAS_TOK_ASCIZ),
        DAS_TOKEN_ENTRY(DAS_KEY5('B','L','O','C','K'), DAS_TOK_BLOCK),
        DAS_TOKEN_ENTRY(DAS_KEY3('B','S','S'), DAS_TOK_BSS),
        DAS_TOKEN_ENTRY(DAS_KEY4('B','Y','T','E'), DAS_TOK_BYTE),
        DAS_TOKEN_ENTRY(DAS_KEY4('C','O','D','E'), DAS_TOK_TEXT),
        DAS_TOKEN_ENTRY(DAS_KEY4('C','O','M','M'), DAS_TOK_COMM),
        DAS_TOKEN_ENTRY(DAS_KEY6('C','O','M','M','O','N'), DAS_TOK_COMM),
        DAS_TOKEN_ENTRY(DAS_KEY5('C','O','N','S','T'), DAS_TOK_DATA),
        DAS_TOKEN_ENTRY(DAS_KEY4('D','A','T','A'), DAS_TOK_DATA),
        DAS_TOKEN_ENTRY(DAS_KEY6('D','I','R','E','C','T'), DAS_TOK_DIRECTIVE),
        DAS_TOKEN_ENTRY(DAS_KEY3('E','N','D'), DAS_TOK_NO_WORDS),
        DAS_TOKEN_ENTRY(DAS_KEY5('E','N','D','P','S'), DAS_TOK_NO_WORDS),
        DAS_TOKEN_ENTRY(DAS_KEY5('E','N','T','R','Y'), DAS_TOK_ENTRY),
        DAS_TOKEN_ENTRY(DAS_KEY3('E','Q','U'), DAS_TOK_EQU),
        DAS_TOKEN_ENTRY(DAS_KEY5('E','R','R','O','R'), DAS_TOK_ERROR),
        DAS_TOKEN_ENTRY(DAS_KEY3('E','X','P'), DAS_TOK_EXP),
        DAS_TOKEN_ENTRY(DAS_KEY6('E','X','T','E','R','N'), DAS_TOK_EXTERN),
        DAS_TOKEN_ENTRY(DAS_KEY4('F','I','L','E'), DAS_TOK_NO_WORDS),
        DAS_TOKEN_ENTRY(DAS_KEY3('G','I','W'), DAS_TOK_GIW),
        DAS_TOKEN_ENTRY(DAS_KEY6('G','L','O','B','A','L'), DAS_TOK_GLOBAL),
        DAS_TOKEN_ENTRY(DAS_KEY5('G','L','O','B','L'), DAS_TOK_GLOBAL),
        DAS_TOKEN_ENTRY(DAS_KEY5('I','D','E','N','T'), DAS_TOK_NO_WORDS),
        DAS_TOKEN_ENTRY(DAS_KEY5('L','C','O','M','M'), DAS_TOK_LCOMM),
        DAS_TOKEN_ENTRY(DAS_KEY3('L','O','C'), DAS_TOK_NO_WORDS),
        DAS_TOKEN_ENTRY(DAS_KEY4('L','O','N','G'), DAS_TOK_LONG),
        DAS_TOKEN_ENTRY(DAS_KEY3('O','R','G'), DAS_TOK_ORG),
        DAS_TOKEN_ENTRY(DAS_KEY5('O','W','G','B','P'), DAS_TOK_OWGBP),
        DAS_TOKEN_ENTRY(DAS_KEY5('P','O','I','N','T'), DAS_TOK_POINT),
        DAS_TOKEN_ENTRY(DAS_KEY5('P','S','E','C','T'), DAS_TOK_PSECT),
        DAS_TOKEN_ENTRY(DAS_KEY5('R','A','D','I','X'), DAS_TOK_RADIX),
        DAS_TOKEN_ENTRY(DAS_KEY6('R','O','D','A','T','A'), DAS_TOK_DATA),
        DAS_TOKEN_ENTRY(DAS_KEY4('S','E','C','T'), DAS_TOK_PSECT),
        DAS_TOKEN_ENTRY(DAS_KEY6('S','E','C','T','I','O'), DAS_TOK_PSECT),
        DAS_TOKEN_ENTRY(DAS_KEY3('S','E','T'), DAS_TOK_SET),
        DAS_TOKEN_ENTRY(DAS_KEY6('S','I','X','B','I','T'), DAS_TOK_SIXBIT),
        DAS_TOKEN_ENTRY(DAS_KEY5('S','P','A','C','E'), DAS_TOK_SPACE),
        DAS_TOKEN_ENTRY(DAS_KEY4('T','E','X','T'), DAS_TOK_TEXT),
        DAS_TOKEN_ENTRY(DAS_KEY5('T','I','T','L','E'), DAS_TOK_NO_WORDS),
        DAS_TOKEN_ENTRY(DAS_KEY6('W','A','R','N','I','N'), DAS_TOK_WARNING),
        DAS_TOKEN_ENTRY(DAS_KEY4('W','O','R','D'), DAS_TOK_WORD),
        DAS_TOKEN_ENTRY(DAS_KEY4('Z','E','R','O'), DAS_TOK_SPACE)
    };
#endif
    das_word_t k;
    unsigned int lo;
    unsigned int hi;
    unsigned int mid;
    unsigned int first;
    das_word_t entry;

    if (pref_i(key, "P2ALIGN", 7) && key[7] == 0)
        return DAS_TOK_ALIGN;
#ifdef DAS_NATIVE
    first = (unsigned int)(das_ascii_upper((unsigned char)key[0]) - 'A');
#else
    first = (unsigned int)(tolower((unsigned char)key[0]) - 'a');
#endif
    if (first >= 26U || ((DAS_W(0223544577) >> first) & DAS_W(1)) == 0)
        return DAS_TOK_OTHER;
#ifdef DAS_NATIVE_STAGE
    k = mnemonic_key(key);
    if (!k) {
        if (streqi(key,"SECTION")) return DAS_TOK_PSECT;
        if (streqi(key,"WARNING")) return DAS_TOK_WARNING;
        return DAS_TOK_OTHER;
    }
#else
    k = token_key(key);
#endif
    lo = 0U;
    hi = (unsigned int)(sizeof(table) / sizeof(table[0]));
    while (lo < hi) {
        mid = lo + (hi - lo) / 2U;
        entry = table[mid];
#ifndef DAS_NATIVE_STAGE
        if (c != 0)
            c->parser_token_probes++;
#endif
        if (k < (entry >> 6))
            hi = mid;
        else if (k > (entry >> 6))
            lo = mid + 1U;
        else
            return (enum das_token)(entry & 077U);
    }
    return DAS_TOK_OTHER;
}
static int isname0(int c) { return isalpha((unsigned char)c) || c == '_' || c == '.' || c == '%' || c == '$'; }
static int isname(int c) { return isalnum((unsigned char)c) || c == '_' || c == '.' || c == '%' || c == '$'; }
#endif /* native stage */
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int is_octal_end(int c) { return c == 0 || isspace((unsigned char)c) || c == ',' || c == ')' || c == ']' || c == '+' || c == '-'; }
static int looks_octal_token(const char *s) { if (*s == '+' || *s == '-') s++; if (!(*s >= '0' && *s <= '7')) return 0; while (*s >= '0' && *s <= '7') s++; return is_octal_end((unsigned char)*s); }
static int looks_symbolic_data_expr(const struct das_parsed_line *parsed)
{
    const char *p;

    if (parsed->token != DAS_TOK_OTHER || parsed->was_pseudo ||
        *skipws(parsed->rest) != 0)
        return 0;
    p = parsed->stmt;
    if (!isname0((unsigned char)*p))
        return 0;
    while (isname((unsigned char)*p))
        p++;
    return *p != 0;
}
#endif /* native stage */
#endif
/* Exact case-insensitive keys, never silently delete characters.
 * Ordinary opcode tables use only A-Z.  The alias table additionally
 * has distinct keys for the final 0 and 1 of JCRY0/JCRY1. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
#ifdef DAS_NATIVE_STAGE
static das_word_t mnemonic_key(const char *s)
#else
static das_word_t mnemonic_key(const char *s, unsigned int bits)
#endif
{
    das_word_t w = DAS_W(0);
    unsigned int n = 0U, ch;

    while (*s) {
        ch = (unsigned int)(unsigned char)*s++;
#ifndef DAS_NATIVE_STAGE
        if (ch >= 'a' && ch <= 'z')
            ch -= 'a' - 'A';
#endif
        if (++n > 6U)
            return DAS_W(0);
#ifdef DAS_NATIVE_STAGE
        if ((ch & ~040U) >= 'A' && (ch & ~040U) <= 'Z')
            ch = (ch & ~040U) - 'A' + 1U;
#else
        if (ch >= 'A' && ch <= 'Z')
            ch = ch - 'A' + 1U;
#endif
        else if ((ch == '0' || ch == '1') && !*s)
            ch = ch - '0' + 27U;
        else
            return DAS_W(0);
#ifdef DAS_NATIVE_STAGE
        w = (w << 5U) | ch;
#else
        w = (w << bits) | ch;
#endif
    }
    return w;
}
#endif /* native stage */
#ifdef DAS_NATIVE_STAGE
#define mnemonic_key5(s) mnemonic_key(s)
#else
#define mnemonic_key5(s) mnemonic_key((s),5U)
#define sixbit_mn(s) mnemonic_key((s),6U)
#endif
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static das_word_t sixbit_ascii(const char *s)
{
    das_word_t w = DAS_W(0);
    unsigned int i, ch;

    for (i = 0U; i < 6U; i++) {
        ch = *s ? (unsigned int)(unsigned char)*s++ : ' ';
        if (ch >= 'a' && ch <= 'z')
            ch -= 'a' - 'A';
        w = (w << 6) | (ch >= ' ' && ch <= '_' ? ch - ' ' : 0U);
    }
    return w;
}
#endif /* native stage */

#endif
#ifdef DAS_NATIVE
DAS_STAGE_VAR int das_strict_base DAS_STAGE_ZERO;
DAS_STAGE_VAR int das_kernel_mode DAS_STAGE_ZERO;
#else
static int das_strict_base = 0;
static int das_kernel_mode = 0;
#endif
#ifndef DAS_NATIVE
static int das_memory_report = 0;
static const char *das_labels_out = 0;
#endif
#if !defined(DAS_NATIVE_LAYOUT_TABLE)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
#ifndef DAS_NATIVE_STAGE
static int lookup_extra_op_mn(das_word_t key)
{
    /* The short names and nine-bit opcodes fit into one word each;
     * only PMOVEM and UMOVEM require a full six-letter key. */
    static const das_word_t table[] = {
        DAS_W(0101537305052), /* PMOVE */
        DAS_W(0002524256100), /* UJEN */
        DAS_W(0000714044102), /* GFAD */
        DAS_W(0000715142103), /* GFSB */
        DAS_W(0001247463104), /* JSYS */
        DAS_W(0000714660106), /* GFMP */
        DAS_W(0000714226107), /* GFDV */
        DAS_W(0000323103247), /* CIRC */
        DAS_W(0006044444700), /* APRID */
        DAS_W(0125537305704), /* UMOVE */
        DAS_W(0002422745710), /* TIOE */
        DAS_W(0002422756711), /* TION */
        DAS_W(0002210457712), /* RDIO */
        DAS_W(0002744457713), /* WRIO */
        DAS_W(0000246457714), /* BSIO */
        DAS_W(0000206457715), /* BCIO */
        DAS_W(0121136242720), /* TIOEB */
        DAS_W(0121136702721), /* TIONB */
        DAS_W(0110422742722), /* RDIOB */
        DAS_W(0136222742723), /* WRIOB */
        DAS_W(0012322742724), /* BSIOB */
        DAS_W(0010322742725) /* BCIOB */
    };
    unsigned int i;
    das_word_t entry;

    if (key == DAS_W(0004065754255)) return 053; /* PMOVEM */
    if (key == DAS_W(0005265754255)) return 0705; /* UMOVEM */
    for (i = 0U; i < sizeof(table) / sizeof(table[0]); i++) {
        entry = table[i];
        if ((entry >> 9U) == key)
            return (int)(entry & DAS_W(0777));
    }
    return -1;
}
#endif
#ifndef DAS_NATIVE_STAGE
static int lookup_op(const char *s, int *nonbase)
{
    das_word_t m;
    int op;

    m = mnemonic_key5(s);
    op = lookup_op_key5(m, nonbase);
    if (op >= 0)
        return op;
    op = lookup_extra_op_mn(m);
    if (op >= 0 && nonbase != 0)
        *nonbase = 1;
    return op;
}
#endif
#endif /* native stage */
#endif
/* One 36-bit word per fixed-AC alias: five-bit key (up to six
 * letters), two-bit opcode group, four-bit AC. Both phases use the
 * same membership table; phase 1 need not decode the group. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
#ifdef DAS_NATIVE_STAGE
static int lookup_fixed_ac_alias(das_word_t m, unsigned int *op, unsigned int *ac)
#else
static int lookup_fixed_ac_alias(const char *s, unsigned int *op, unsigned int *ac)
#endif
{
    static const das_word_t table[] = {
        DAS_W(0407625005401), /* PORTAL */
        DAS_W(0005224720602), /* JRSTF */
        DAS_W(0605224720605), /* XJRSTF */
        DAS_W(0000302425606), /* XJEN */
        DAS_W(0000304016707), /* XPCW */
        DAS_W(0000002425612), /* JEN */
        DAS_W(0000004631514), /* SFM */
        DAS_W(0014124516415), /* XJRST */
        DAS_W(0000121476621), /* JFOV */
        DAS_W(0000002476630), /* JOV */
        DAS_W(0066224615040), /* CLRSCH */
        DAS_W(0011045212241), /* RDUBR */
        DAS_W(0001544502442), /* CLRPT */
        DAS_W(0013625212243), /* WRUBR */
        DAS_W(0013621212244), /* WREBR */
        DAS_W(0011041212245), /* RDEBR */
        DAS_W(0011044700260), /* RDSPB */
        DAS_W(0011040714261), /* RDCSB */
        DAS_W(0011044126262), /* RDPUR */
        DAS_W(0442034721563), /* RDCSTM */
        DAS_W(0442242264564), /* RDTIME */
        DAS_W(0011042272465), /* RDINT */
        DAS_W(0011042114266), /* RDHSB */
        DAS_W(0000004701567), /* SPM */
        DAS_W(0013624700270), /* WRSPB */
        DAS_W(0013620714271), /* WRCSB */
        DAS_W(0013624126272), /* WRPUR */
        DAS_W(0571034721573), /* WRCSTM */
        DAS_W(0571242264574), /* WRTIME */
        DAS_W(0013622272475), /* WRINT */
        DAS_W(0013622114276), /* WRHSB */
        DAS_W(0000144066277), /* LPMR */
        DAS_W(0000120713126), /* JCRY */
        DAS_W(0005034547324), /* JCRY0 */
        DAS_W(0005034547422), /* JCRY1 */
    };
    das_word_t entry;
#ifndef DAS_NATIVE_STAGE
    das_word_t m = mnemonic_key5(s);
#endif
    unsigned int i;

    for (i = 0U; i < (unsigned int)(sizeof(table) / sizeof(table[0])); i++) {
        entry = table[i];
        if ((entry >> 6U) != m)
            continue;
#if !defined(DAS_NATIVE_LAYOUT_TABLE)
        if (op != 0) {
            unsigned int group = (unsigned int)((entry >> 4U) & DAS_W(3));
            *op = group < 2U ? 0254U + group : 0677U + group;
            *ac = (unsigned int)(entry & DAS_W(017));
        }
#else
        (void)op;
        (void)ac;
#endif
        return 1;
    }
    return 0;
}
#endif /* native stage */
#if defined(DAS_NATIVE_LAYOUT_TABLE)
/* Pass 1 only needs to know whether a token denotes an instruction when it
 * sizes/canonicalizes literals.  Keep non-base and I/O names as one compact
 * membership table; opcode values belong exclusively to phase 2. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static int opcode_name_known(const char *s)
{
    static const das_word_t extra[] = {
        #ifndef DAS_NATIVE_STAGE
        DAS_OP5('P','M','O','V','E'),
        DAS_OP6('P','M','O','V','E','M'),
        DAS_OP4('U','J','E','N'),
        DAS_OP4('G','F','A','D'),
        DAS_OP4('G','F','S','B'),
        DAS_OP4('J','S','Y','S'),
        DAS_OP4('G','F','M','P'),
        DAS_OP4('G','F','D','V'),
        DAS_OP4('C','I','R','C'),
        DAS_OP5('A','P','R','I','D'),
        DAS_OP5('U','M','O','V','E'),
        DAS_OP6('U','M','O','V','E','M'),
        DAS_OP4('T','I','O','E'),
        DAS_OP4('T','I','O','N'),
        DAS_OP4('R','D','I','O'),
        DAS_OP4('W','R','I','O'),
        DAS_OP4('B','S','I','O'),
        DAS_OP4('B','C','I','O'),
        DAS_OP5('T','I','O','E','B'),
        DAS_OP5('T','I','O','N','B'),
        DAS_OP5('R','D','I','O','B'),
        DAS_OP5('W','R','I','O','B'),
        DAS_OP5('B','S','I','O','B'),
        DAS_OP5('B','C','I','O','B'),
        DAS_OP4('B','L','K','I'),
        DAS_OP5('D','A','T','A','I'),
        DAS_OP4('B','L','K','O'),
        DAS_OP5('D','A','T','A','O'),
        DAS_OP4('C','O','N','O'),
        DAS_OP4('C','O','N','I'),
        DAS_OP5('C','O','N','S','Z'),
        DAS_OP5('C','O','N','S','O')
#else
        DAS_W(0000000230551), /* BLKI */
        DAS_W(0000020150051), /* DATAI */
        DAS_W(0000000230557), /* BLKO */
        DAS_W(0000020150057), /* DATAO */
        DAS_W(0000000336717), /* CONO */
        DAS_W(0000000336711), /* CONI */
        DAS_W(0000015735172), /* CONSZ */
        DAS_W(0000015735157), /* CONSO */
#endif
    };
    das_word_t m;
    unsigned int i;

#ifdef DAS_NATIVE_STAGE
    m = mnemonic_key5(s);
    if (lookup_op_key5(m,0)>=0)
        return 1;
#else
    m = sixbit_mn(s);
    if (lookup_op_mn(m, 0) >= 0)
        return 1;
#endif
    for (i = 0U; i < (unsigned int)(sizeof(extra) / sizeof(extra[0])); i++)
        if (extra[i] == m)
            return 1;
#ifdef DAS_NATIVE_STAGE
    return lookup_fixed_ac_alias(m,0,0);
#else
    return lookup_fixed_ac_alias(s,0,0);
#endif
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
#ifdef DAS_NATIVE_STAGE
static int lookup_io(das_word_t m)
#else
static int lookup_io(const char *s)
#endif
{
#ifdef DAS_NATIVE_STAGE
    static const das_word_t table[] = {
        DAS_W(0000000230551), /* BLKI */
        DAS_W(0000020150051), /* DATAI */
        DAS_W(0000000230557), /* BLKO */
        DAS_W(0000020150057), /* DATAO */
        DAS_W(0000000336717), /* CONO */
        DAS_W(0000000336711), /* CONI */
        DAS_W(0000015735172), /* CONSZ */
        DAS_W(0000015735157), /* CONSO */
    };
#else
    static const das_word_t table[] = {
        DAS_OP4('B','L','K','I'),
        DAS_OP5('D','A','T','A','I'),
        DAS_OP4('B','L','K','O'),
        DAS_OP5('D','A','T','A','O'),
        DAS_OP4('C','O','N','O'),
        DAS_OP4('C','O','N','I'),
        DAS_OP5('C','O','N','S','Z'),
        DAS_OP5('C','O','N','S','O')
    };
#endif
#ifndef DAS_NATIVE_STAGE
    das_word_t m = sixbit_mn(s);
#endif
    unsigned int i;

    for (i = 0U; i < (unsigned int)(sizeof(table) / sizeof(table[0])); i++)
        if (table[i] == m)
            return (int)i;
    return -1;
}
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
static int opcode_name_known(const char *s)
{
#ifdef DAS_NATIVE_STAGE
    das_word_t m = mnemonic_key5(s);
    return lookup_op_key5(m,0)>=0 || lookup_io(m)>=0 ||
        lookup_fixed_ac_alias(m,0,0);
#else
    return lookup_op(s, (int *)0) >= 0 || lookup_io(s) >= 0 ||
        lookup_fixed_ac_alias(s, 0, 0);
#endif
}
#endif
#endif /* native stage */
#endif
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static das_word_t das_enc_io(unsigned int dev, unsigned int fn, int ind, int xr, unsigned int y) { return das_mask36((DAS_W(7) << 33) | ((das_word_t)((dev >> 2) & 0177U) << 26) | ((das_word_t)(fn & 7U) << 23) | ((das_word_t)(ind & 1) << 22) | ((das_word_t)(xr & 017) << 18) | (y & DAS_HALF_MASK)); }
#endif /* native stage */
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int wordfile_seek(struct das_wordfile *wf, unsigned int word)
{
    long off;

#ifdef DAS_NATIVE
    off = (long)word;
#else
    off = (long)word * 8L;
#endif
    return fseek(wf->file, off, SEEK_SET) == 0 ? 0 : -1;
}
#endif /* native stage */
#else
extern int wordfile_seek(struct das_wordfile *wf, unsigned int word);
#endif /* resident shared routine */
#ifdef DAS_NATIVE
/* Both native scratch I/O directions use the same short-transfer loop.
 * The source buffer is immutable on writes; the read path fills it.
 * Keep the host's byte-stream serialization separate. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int wordfile_transfer(FILE *file, das_word_t *words,
                             unsigned int count, int output)
{
    while (count != 0U) {
        int rc;

        if (output)
            rc = dsys_write_words(file->fd, (kword_t *)words, count);
        else
            rc = dsys_read_words(file->fd, (kword_t *)words, count);
        if (rc <= 0)
            return -1;
        words += (unsigned int)rc;
        count -= (unsigned int)rc;
    }
    return 0;
}
#endif /* native stage */
#else
extern int wordfile_transfer(FILE *file, das_word_t *words,
                             unsigned int count, int output);
#endif /* resident shared routine */
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int wordfile_write(struct das_wordfile *wf,
                          const das_word_t *words, unsigned int count)
{
#ifdef DAS_NATIVE
    return wordfile_transfer(wf->file, (das_word_t *)words, count, 1);
#else
    unsigned int i;
    unsigned char raw[DAS_WORD_INPUT_BUFFER * 8U];

    while (count != 0U) {
        unsigned int chunk;
        unsigned int n;

        chunk = count > DAS_WORD_INPUT_BUFFER ?
            DAS_WORD_INPUT_BUFFER : count;
        for (n = 0U; n < chunk; n++) {
            das_word_t value;

            value = words[n] & DAS_WORD_MASK;
            for (i = 0U; i < 8U; i++) {
                raw[n * 8U + i] =
                    (unsigned char)(value & DAS_W(0377));
                value >>= 8U;
            }
        }
        if (fwrite(raw, 8U, chunk, wf->file) != chunk)
            return -1;
        words += chunk;
        count -= chunk;
    }
    return 0;
#endif
}
#endif /* native stage */
#else
extern int wordfile_write(struct das_wordfile *wf,
                          const das_word_t *words, unsigned int count);
#endif /* resident shared routine */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int wordfile_read_words(struct das_wordfile *wf,
                               das_word_t *words, unsigned int count)
{
#ifdef DAS_NATIVE
    return wordfile_transfer(wf->file, words, count, 0);
#else
    unsigned char raw[DAS_WORD_INPUT_BUFFER * 8U];

    while (count != 0U) {
        unsigned int chunk;
        unsigned int n;
        unsigned int i;

        chunk = count > DAS_WORD_INPUT_BUFFER ?
            DAS_WORD_INPUT_BUFFER : count;
        if (fread(raw, 8U, chunk, wf->file) != chunk)
            return -1;
        for (n = 0U; n < chunk; n++) {
            das_word_t value;

            value = DAS_W(0);
            for (i = 0U; i < 8U; i++)
                value |= ((das_word_t)raw[n * 8U + i]) << (i * 8U);
            if ((value & ~DAS_WORD_MASK) != DAS_W(0))
                return -1;
            words[n] = value;
        }
        words += chunk;
        count -= chunk;
    }
    return 0;
#endif
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int wordfile_append(struct das_wordfile *wf,
                           const das_word_t *words,
                           unsigned int count)
{
    if (wordfile_seek(wf, wf->words) != 0)
        return -1;
    if (wordfile_write(wf, words, count) != 0)
        return -1;
    wf->words += count;
    return 0;
}
#endif /* native stage */
#else
extern int wordfile_append(struct das_wordfile *wf,
                           const das_word_t *words,
                           unsigned int count);
#endif /* resident shared routine */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int wordfile_read(struct das_wordfile *wf, unsigned int first,
                         das_word_t *words, unsigned int count)
{
    if (first > wf->words || count > wf->words - first)
        return -1;
    if (wordfile_seek(wf, first) != 0)
        return -1;
    return wordfile_read_words(wf, words, count);
}

static void pack_text_words(das_word_t *words, unsigned int nwords,
                            const char *text, unsigned int nchars)
{
    unsigned int i;
#if defined(DAS_NATIVE_STAGE) && defined(__COMPILER_KCC__)
    unsigned char *dst = (unsigned char *)words;
#else
    unsigned int slot;
    unsigned int shift;
#endif

    for (i = 0U; i < nwords; i++)
        words[i] = DAS_W(0);
#if defined(DAS_NATIVE_STAGE) && defined(__COMPILER_KCC__)
    /* Native 9-bit bytes are exactly the spill word's four lanes.
     * Retain the ASCII7 mask and zero padding, including spare bits. */
    for (i = 0U; i < nchars; ++i)
        *dst++ = (unsigned char)*text++ & 0177U;
#else
    for (i = 0U; i < nchars; i++) {
        slot = i & 3U;
        shift = 27U - slot * 9U;
        words[i >> 2] |=
            ((das_word_t)((unsigned char)text[i] & 0177U)) << shift;
    }
#endif
}
static void unpack_text_words(char *text, unsigned int cap,
                              const das_word_t *words,
                              unsigned int nchars)
{
    unsigned int i;
#if defined(DAS_NATIVE_STAGE) && defined(__COMPILER_KCC__)
    const unsigned char *src = (const unsigned char *)words;
#else
    unsigned int slot;
    unsigned int shift;
#endif

    if (cap == 0U)
        return;
    if (nchars >= cap)
        nchars = cap - 1U;
#if defined(DAS_NATIVE_STAGE) && defined(__COMPILER_KCC__)
    for (i = 0U; i < nchars; ++i)
        *text++ = (char)(*src++ & 0177U);
    *text = 0;
#else
    for (i = 0U; i < nchars; i++) {
        slot = i & 3U;
        shift = 27U - slot * 9U;
        text[i] = (char)((words[i >> 2] >> shift) & DAS_W(0177));
    }
    text[nchars] = 0;
#endif
}
static das_word_t sym_hash(const char *name)
{
    das_word_t hash;

    hash = DAS_W(0);
    while (*name) {
        hash = das_mask36((hash << 5U) + hash +
            (das_word_t)((unsigned char)*name & 0177U));
        name++;
    }
    return hash;
}
static unsigned int sym_cache_index(das_word_t hash)
{
    return (unsigned int)((hash ^ (hash >> 18U)) %
        DAS_SYM_CACHE_ENTRIES);
}
#ifdef DAS_NATIVE_STAGE
static int sym_name_equal_v16(const das_word_t *record, const char *name)
{
#if defined(__COMPILER_KCC__)
    /* Native 9-bit lanes include a terminating zero at byte 63
     * or earlier. Compare before overwriting an aliased query. */
    return strcmp((const char *)(record+3U),name)==0;
#else
    unsigned int i,len=(unsigned int)((record[2]>>23U)&DAS_W(077));
    for (i=0U;i<len;++i)
        if ((unsigned char)name[i]!=
            ((record[3U+i/4U]>>(27U-9U*(i%4U)))&DAS_W(0177)))
            return 0;
    return name[len]==0;
#endif
}
#endif

static void sym_record_pack(das_word_t record[DAS_SYM_RECORD_WORDS],
                            unsigned int next, das_word_t hash,
                            const char *name, int sec, das_word_t value)
{
    unsigned int len;

    len = (unsigned int)strlen(name);
    if (len > DAS_MAX_NAME)
        die("symbol name too long");
#ifdef DAS_NATIVE_STAGE
    /* Keep value in a complete word. Link, section, length and
     * valid marker fit together without splitting the value. */
    record[0] = value & DAS_WORD_MASK;
    record[1] = hash;
    record[2] = DAS_SYM_VALID_V16 | ((das_word_t)len << 23U) |
        ((das_word_t)((unsigned int)sec & 037U) << 18U) |
        (next & DAS_HALF_MASK);
    pack_text_words(record+3U,DAS_SYM_NAME_WORDS,name,len);
#else
    record[0] = ((value >> 18U) & DAS_HALF_MASK) << 18U |
        (das_word_t)(next & DAS_HALF_MASK);
    record[1] = hash;
    record[2] = ((das_word_t)(len & 077U) << 23U) |
        ((das_word_t)((unsigned int)sec & 037U) << 18U) |
        (value & DAS_HALF_MASK);
    pack_text_words(record + 3U, DAS_SYM_NAME_WORDS, name, len);
#endif
}
static void sym_record_unpack(
    const das_word_t record[DAS_SYM_RECORD_WORDS], struct sym *sym)
{
    unsigned int len;

    len = (unsigned int)((record[2] >> 23U) & DAS_W(077));
#ifdef DAS_NATIVE_STAGE
    unpack_text_words(sym->name,sizeof(sym->name),record+3U,len);
#else
    unpack_text_words(sym->name, sizeof(sym->name), record + 3U, len);
#endif
    sym->sec = (int)((record[2] >> 18U) & DAS_W(037));
#ifdef DAS_NATIVE_STAGE
    sym->off = record[0];
#else
    sym->off = (((record[0] >> 18U) & DAS_HALF_MASK) << 18U) |
        (record[2] & DAS_HALF_MASK);
#endif
}
#endif /* native stage */
#ifdef DAS_NATIVE
/* All native scratch opens and removals occur outside source-line
 * processing.  Reuse the existing 256-character temporary buffer: its
 * contents are dead during store initialization and after source replay. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int scratch_path(const char *base,
#ifdef DAS_NATIVE_STAGE
    unsigned int suffix
#else
    const char *suffix
#endif
    )
{
#ifdef DAS_NATIVE_STAGE
    size_t n = strlen(base);
    if (n + 1U > KPATH_MAX_CHARS)
        return -1;
    memcpy(das_native_tmp, base, n);
    das_native_tmp[n] = (char)suffix;
    das_native_tmp[n+1U] = 0;
    return 0;
#else
    return private_path_make_v1(base, das_native_tmp,
        KPATH_MAX_CHARS + 1U, suffix);
#endif
}
#endif /* native stage */
#else
extern int scratch_path(const char *base,
#ifdef DAS_NATIVE_STAGE
    unsigned int suffix
#else
    const char *suffix
#endif
    );
#endif /* resident shared routine */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN int scratch_open(struct das_wordfile *wf, const char *base,
                        const char *suffix)
{
#ifdef DAS_NATIVE_STAGE
    kword_t packed[DAS_NATIVE_PATH_WORDS];
    struct vfs_stat st;
    int fd;

    /* Y,T,P,R,O,M uniquely identify the six private file kinds. */
    wf->suffix = suffix[2] == 'O' ? 'O' : (unsigned int)suffix[3];
    if (scratch_path(base, wf->suffix) != 0 ||
        das_native_pack_path(das_native_tmp, packed) != 0)
        return -1;
    /* Live process slots are distinct. Refuse stale names, never
     * truncate a pre-existing private file. OPEN lacks O_EXCL. */
    if (dsys_stat(packed, &st) == 0)
        return -1;
    fd = dsys_open(packed, SYS_O_RDWR | SYS_O_CREAT);
    if (fd < 0)
        return -1;
    wf->file = das_native_alloc_file(fd);
    if (wf->file == 0) {
        (void)dsys_close(fd);
        (void)dsys_unlink(packed);
        return -1;
    }
    return 0;
#else
    wf->suffix = suffix;
    if (scratch_path(base, suffix) != 0)
        return -1;
    (void)remove(das_native_tmp);
    wf->file = fopen(das_native_tmp, "w+b");
    return wf->file == 0 ? -1 : 0;
#endif
}
#endif /* native stage */
#else
extern int scratch_open(struct das_wordfile *wf, const char *base,
                        const char *suffix);
#endif /* resident shared routine */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
DAS_RESIDENT_FN void scratch_remove(struct asmctx *c, struct das_wordfile *wf)
{
    if (wf->suffix != 0 &&
        scratch_path(c->scratch_base, wf->suffix) == 0)
        (void)remove(das_native_tmp);
}
#endif /* native stage */
#else
extern void scratch_remove(struct asmctx *c, struct das_wordfile *wf);
#endif /* resident shared routine */
#endif
#ifdef DAS_HOST
/* Configured host spills use the same directory for both phases.
 * mkstemp is exclusive; unlink anonymous stores immediately. */
static int host_scratch_create_v1(char *path, size_t cap)
{
    const char *dir = getenv("DAS_SCRATCH");
    size_t n;

    if (!dir || !*dir)
        return -1;
    n = strlen(dir);
    if (n + sizeof("/DAS-XXXXXX") > cap)
        return -1;
    memcpy(path, dir, n);
    memcpy(path + n, "/DAS-XXXXXX", sizeof("/DAS-XXXXXX"));
    return mkstemp(path);
}

static FILE *host_scratch_file_v1(void)
{
    char path[DAS_MAX_LINE * 2U];
    FILE *f;
    int fd;

    if (getenv("DAS_SCRATCH") == 0)
        return tmpfile();
    fd = host_scratch_create_v1(path, sizeof(path));
    if (fd < 0)
        return 0;
    if (unlink(path) != 0) {
        close(fd);
        return 0;
    }
    f = fdopen(fd, "w+b");
    if (!f)
        close(fd);
    return f;
}
#endif

#if !defined(DAS_PHASE2_PROGRAM) && !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 6
static int store_init(struct asmctx *c, const char *scratch_base)
{
    memset(&c->sym_store, 0, sizeof(c->sym_store));
    memset(&c->lit_store, 0, sizeof(c->lit_store));
    memset(&c->rept_spill, 0, sizeof(c->rept_spill));
    memset(&c->ir_spill, 0, sizeof(c->ir_spill));
#ifdef DAS_NATIVE
    c->scratch_base = scratch_base;
    if (scratch_open(&c->sym_store.spill, scratch_base, ".DSY") != 0)
        return -1;
    if (scratch_open(&c->lit_store.spill, scratch_base, ".DLT") != 0) {
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        scratch_remove(c, &c->sym_store.spill);
        return -1;
    }
    if (scratch_open(&c->rept_spill, scratch_base, ".DRP") != 0) {
        fclose(c->lit_store.spill.file);
        c->lit_store.spill.file = 0;
        scratch_remove(c, &c->lit_store.spill);
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        scratch_remove(c, &c->sym_store.spill);
        return -1;
    }
    if (scratch_open(&c->ir_spill, scratch_base, ".D1R") != 0) {
        fclose(c->rept_spill.file);
        c->rept_spill.file = 0;
        scratch_remove(c, &c->rept_spill);
        fclose(c->lit_store.spill.file);
        c->lit_store.spill.file = 0;
        scratch_remove(c, &c->lit_store.spill);
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        scratch_remove(c, &c->sym_store.spill);
        return -1;
    }
#else
    (void)scratch_base;
    c->sym_store.spill.file = host_scratch_file_v1();
    if (c->sym_store.spill.file == 0)
        return -1;
    c->lit_store.spill.file = host_scratch_file_v1();
    if (c->lit_store.spill.file == 0) {
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        return -1;
    }
    c->rept_spill.file = host_scratch_file_v1();
    if (c->rept_spill.file == 0) {
        fclose(c->lit_store.spill.file);
        c->lit_store.spill.file = 0;
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        return -1;
    }
    c->ir_spill.file = host_scratch_file_v1();
    if (c->ir_spill.file == 0) {
        fclose(c->rept_spill.file);
        c->rept_spill.file = 0;
        fclose(c->lit_store.spill.file);
        c->lit_store.spill.file = 0;
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        return -1;
    }
#endif
    return 0;
}
#endif /* native stage */

#endif

#if !defined(DAS_NATIVE_PHASE1_ONLY) && \
    (defined(DAS_NATIVE_PHASE2_ONLY) || defined(DAS_PHASE2_PROGRAM))
static int store_init_phase2(struct asmctx *c, const char *scratch_base)
{
    memset(&c->sym_store, 0, sizeof(c->sym_store));
    memset(&c->lit_store, 0, sizeof(c->lit_store));
    memset(&c->rept_spill, 0, sizeof(c->rept_spill));
    memset(&c->ir_spill, 0, sizeof(c->ir_spill));
#ifdef DAS_NATIVE
    memset(&c->obj_reloc_spill, 0, sizeof(c->obj_reloc_spill));
#endif
#ifdef DAS_NATIVE
    c->scratch_base = scratch_base;
    if (scratch_open(&c->sym_store.spill, scratch_base, ".DSY") != 0)
        return -1;
    if (scratch_open(&c->lit_store.spill, scratch_base, ".DLT") != 0) {
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        scratch_remove(c, &c->sym_store.spill);
        return -1;
    }
#else
    (void)scratch_base;
    c->sym_store.spill.file = host_scratch_file_v1();
    if (c->sym_store.spill.file == 0)
        return -1;
    c->lit_store.spill.file = host_scratch_file_v1();
    if (c->lit_store.spill.file == 0) {
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
        return -1;
    }
#endif
    return 0;
}
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
static void store_close(struct asmctx *c)
{
#if defined(DAS_NATIVE) && !defined(DAS_NATIVE_PHASE1_ONLY)
    if (c->relmap_spill.file != 0) {
        fclose(c->relmap_spill.file);
        c->relmap_spill.file = 0;
        scratch_remove(c, &c->relmap_spill);
    }
#endif
#ifdef DAS_NATIVE
    if (c->obj_reloc_spill.file != 0) {
        fclose(c->obj_reloc_spill.file);
        c->obj_reloc_spill.file = 0;
        scratch_remove(c, &c->obj_reloc_spill);
    }
#endif
    if (c->sym_store.spill.file != 0) {
        fclose(c->sym_store.spill.file);
        c->sym_store.spill.file = 0;
#ifdef DAS_NATIVE
        scratch_remove(c, &c->sym_store.spill);
#endif
    }
    if (c->lit_store.spill.file != 0) {
        fclose(c->lit_store.spill.file);
        c->lit_store.spill.file = 0;
#ifdef DAS_NATIVE
        scratch_remove(c, &c->lit_store.spill);
#endif
    }
    if (c->rept_spill.file != 0) {
        fclose(c->rept_spill.file);
        c->rept_spill.file = 0;
#ifdef DAS_NATIVE
        scratch_remove(c, &c->rept_spill);
#endif
    }
    if (c->ir_spill.file != 0) {
        fclose(c->ir_spill.file);
        c->ir_spill.file = 0;
#ifdef DAS_NATIVE
        scratch_remove(c, &c->ir_spill);
#endif
    }
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
#ifndef DAS_NATIVE_STAGE
static void sym_copy(struct sym *dst, const struct sym *src)
{
#ifdef DAS_NATIVE_STAGE
    /* Both records own their name storage. Copy all eighteen words
     * using the target's aggregate copy rather than walking bytes. */
    *dst = *src;
#else
    strcopy(dst->name, src->name, sizeof(dst->name));
    dst->sec = src->sec;
    dst->off = src->off;
#endif
}
#endif
#endif /* native stage */
/* Share the same spill record and cache mechanics across normal symbols,
 * visibility/indexed-XCT markers and DOBJ globals.  Only the caller's
 * hash namespace differs; no extra resident index is required. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
#ifdef DAS_NATIVE_STAGE
#define DAS_HEAD_GET_V13(store, b) ((b)&1U ? \
    (store)->heads[(b)>>1U].odd : (store)->heads[(b)>>1U].even)
#define DAS_HEAD_SET_V13(store, b, r) do { \
    if ((b)&1U) (store)->heads[(b)>>1U].odd=(r); \
    else (store)->heads[(b)>>1U].even=(r); \
} while (0)
#else
#define DAS_HEAD_GET_V13(store, b) ((store)->heads[(b)])
#define DAS_HEAD_SET_V13(store, b, r) ((store)->heads[(b)]=(r))
#endif

#ifdef DAS_NATIVE_STAGE
/* Cache the same private record used on disk. A successful
 * lookup may overwrite out->name (the query); compare before unpack. */
static int find_sym_hashed(struct asmctx *c, const char *name,
                           das_word_t hash, struct sym *out)
{
    struct das_sym_store *store=&c->sym_store;
    struct das_sym_cache *cache=&store->cache[sym_cache_index(hash)];
    struct das_sym_cache local;
    unsigned int ref;

    if ((cache->record[2]&DAS_SYM_VALID_V16) &&
            cache->record[1]==hash &&
            sym_name_equal_v16(cache->record,name)) {
        sym_record_unpack(cache->record,out);
        return 1;
    }
    ref=DAS_HEAD_GET_V13(store,(unsigned int)(hash&(DAS_SYM_BUCKETS-1U)));
    while (ref!=0U) {
        if (wordfile_read(&store->spill,(ref-1U)*DAS_SYM_RECORD_WORDS,
                    local.record,DAS_SYM_RECORD_WORDS)!=0)
            die("symbol scratch read failed");
        if (local.record[1]==hash &&
                sym_name_equal_v16(local.record,name)) {
            *cache=local;
            sym_record_unpack(local.record,out);
            return 1;
        }
        ref=(unsigned int)(local.record[2]&DAS_HALF_MASK);
    }
    return 0;
}
#else
static int find_sym_hashed(struct asmctx *c, const char *name,
                           das_word_t hash, struct sym *out)
{
    struct das_sym_store *store;
    struct das_sym_cache *cache;
    das_word_t record[DAS_SYM_RECORD_WORDS];
    unsigned int bucket;
    unsigned int ref;
    unsigned int ci;
#if !defined(DAS_NATIVE_STAGE) || !defined(__COMPILER_KCC__)
    struct sym found;
#endif

    store = &c->sym_store;
    ci = sym_cache_index(hash);
    cache = &store->cache[ci];
#ifndef DAS_NATIVE_STAGE
    store->lookups++;
#endif
    if (cache->valid && cache->hash == hash &&
        strcmp(cache->sym.name, name) == 0) {
        sym_copy(out, &cache->sym);
        return 1;
    }
    bucket = (unsigned int)(hash & (DAS_SYM_BUCKETS - 1U));
    ref = DAS_HEAD_GET_V13(store,bucket);
    while (ref != 0U) {
        if (wordfile_read(&store->spill,
                (ref - 1U) * DAS_SYM_RECORD_WORDS,
                record, DAS_SYM_RECORD_WORDS) != 0)
            die("symbol scratch read failed");
#ifndef DAS_NATIVE_STAGE
        store->probes++;
#endif
        if (record[1] == hash) {
#if defined(DAS_NATIVE_STAGE) && defined(__COMPILER_KCC__)
            /* Disk names occupy sixteen words of four 9-bit characters,
             * zero-padded by sym_record_pack. The maximum is 63 chars,
             * so the last byte always terminates this native string.
             * Compare before changing out (which may alias name). */
            if (strcmp((const char *)(record+3U), name) == 0) {
                sym_record_unpack(record, out);
                cache->hash = hash;
#ifndef DAS_NATIVE_STAGE
                cache->record = ref;
#endif
                cache->valid = 1;
                sym_copy(&cache->sym, out);
                return 1;
            }
#else
            sym_record_unpack(record, &found);
            if (strcmp(found.name, name) == 0) {
                cache->hash = hash;
#ifndef DAS_NATIVE_STAGE
                cache->record = ref;
#endif
                cache->valid = 1;
                sym_copy(&cache->sym, &found);
                sym_copy(out, &found);
                return 1;
            }
#endif
        }
        ref = (unsigned int)(record[0] & DAS_HALF_MASK);
    }
    return 0;
}
#endif

static int find_sym(struct asmctx *c, const char *name, struct sym *out)
{
    return find_sym_hashed(c, name, sym_hash(name), out);
}

static void add_sym_hashed(struct asmctx *c, const char *name,
                           das_word_t hash, int sec, das_word_t value)
{
    struct das_sym_store *store;
    struct das_sym_cache *cache;
#ifdef DAS_NATIVE_STAGE
    struct das_sym_cache local;
#define record local.record
#else
    das_word_t record[DAS_SYM_RECORD_WORDS];
#endif
    unsigned int bucket;
    unsigned int ref;
    unsigned int ci;

    store = &c->sym_store;
    bucket = (unsigned int)(hash & (DAS_SYM_BUCKETS - 1U));
#ifdef DAS_NATIVE_STAGE
    if (store->records >= DAS_HALF_MASK)
        die("symbol scratch record limit");
#endif
    ref = store->records + 1U;
    sym_record_pack(record, DAS_HEAD_GET_V13(store,bucket), hash, name, sec, value);
    if (wordfile_append(&store->spill, record,
            DAS_SYM_RECORD_WORDS) != 0)
        die("symbol scratch write failed");
    DAS_HEAD_SET_V13(store,bucket,ref);
    store->records = ref;
    ci = sym_cache_index(hash);
    cache = &store->cache[ci];
#ifdef DAS_NATIVE_STAGE
    *cache=local;
#undef record
#else
    cache->hash = hash;
#ifndef DAS_NATIVE_STAGE
    cache->record = ref;
#endif
    cache->valid = 1;
    strcopy(cache->sym.name, name, sizeof(cache->sym.name));
    cache->sym.sec = sec;
    cache->sym.off = value & DAS_WORD_MASK;
#endif
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 5
static void add_sym(struct asmctx *c, const char *name, int sec,
                    das_word_t value)
{
    add_sym_hashed(c, name, sym_hash(name), sec, value);
}
#endif /* native stage */

/* Indexed XCT can enter any word in its target table.  Keep a distinct
 * spill-backed marker namespace so this information costs no fixed RAM. */
#if DAS_ENABLE_OPTIMIZER
static das_word_t indexed_xct_hash(const char *name)
{
    return das_mask36(sym_hash(name) ^ DAS_W(0252525252525));
}

static int find_indexed_xct_marker(struct asmctx *c, const char *name)
{
    struct sym found;

    if (!find_sym_hashed(c, name, indexed_xct_hash(name), &found))
        return 0;
    return (found.sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_VIS;
}

#if !defined(DAS_NATIVE_PHASE2_ONLY)
static void mark_indexed_xct_target(struct asmctx *c, const char *name)
{
    if (find_indexed_xct_marker(c, name))
        return;
    add_sym_hashed(c, name, indexed_xct_hash(name),
        DAS_SEC_ABS | DAS_SYM_KIND_VIS, DAS_W(0));
}
#endif
#endif

#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static das_word_t visibility_hash(const char *name)
{
    return das_mask36(sym_hash(name) ^ DAS_W(0525252525252));
}

static int find_visible_marker(struct asmctx *c, const char *name,
                               struct sym *out)
{
    if (!find_sym_hashed(c, name, visibility_hash(name), out))
        return 0;
    return (out->sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_VIS;
}

static void mark_symbol_visible(struct asmctx *c, const char *name)
{
    struct das_sym_store *store;
    das_word_t record[DAS_SYM_RECORD_WORDS];
    das_word_t hash;
    unsigned int bucket;
    unsigned int ref;
    struct sym old;

    if (find_visible_marker(c, name, &old))
        return;
    store = &c->sym_store;
    hash = visibility_hash(name);
    bucket = (unsigned int)(hash & (DAS_SYM_BUCKETS - 1U));
#ifdef DAS_NATIVE_STAGE
    if (store->records >= DAS_HALF_MASK)
        die("symbol scratch record limit");
#endif
    ref = store->records + 1U;
    sym_record_pack(record, DAS_HEAD_GET_V13(store,bucket), hash, name,
        DAS_SEC_ABS | DAS_SYM_KIND_VIS, (das_word_t)c->source_serial);
    if (wordfile_append(&store->spill, record,
            DAS_SYM_RECORD_WORDS) != 0)
        die("symbol scratch write failed");
    DAS_HEAD_SET_V13(store,bucket,ref);
    store->records = ref;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int symbol_visible_here(struct asmctx *c, const char *name)
{
    struct sym marker;

    if (!find_visible_marker(c, name, &marker))
        return 0;
    return (unsigned int)(marker.off & DAS_HALF_MASK) <= c->source_serial;
}
#endif /* native stage */
#endif

#ifdef DAS_NATIVE
/* Native global declarations use spill-backed symbol records.  The
 * distinct hash domain makes a stable 1-based DOBJ symbol index without
 * retaining a name array in resident memory. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static das_word_t native_obj_hash(const char *name)
{
    return das_mask36(sym_hash(name) ^ DAS_W(0363636363636));
}

static unsigned int obj_global_find(struct asmctx *c, const char *name)
{
    struct sym found;

    if (find_sym_hashed(c, name, native_obj_hash(name), &found) &&
        (found.sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_VIS)
        return (unsigned int)found.off;
    return 0U;
}

static unsigned int obj_global_add(struct asmctx *c, const char *name)
{
    unsigned int next;
    unsigned int found;

    found = obj_global_find(c, name);
    if (found != 0U)
        return found;
    if (strlen(name) > DAS_MAX_NAME ||
        c->obj_global_count == DAS_HALF_MASK ||
        c->sym_store.records == DAS_HALF_MASK)
        die("too many object globals");
    next = c->obj_global_count + 1U;
    add_sym_hashed(c, name, native_obj_hash(name),
        DAS_SEC_ABS | DAS_SYM_KIND_VIS, (das_word_t)next);
    c->obj_global_count = next;
    return next;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int native_obj_global_list(struct asmctx *c, const char *rest)
{
    const char *p;
    char name[DAS_MAX_NAME + 1];
    unsigned int n;

    p = rest;
    for (;;) {
        while (*p != 0 && (isspace((unsigned char)*p) || *p == ','))
            p++;
        if (*p == 0)
            return 0;
        if (!isname0((unsigned char)*p))
            return -1;
        n = 0U;
        while (isname((unsigned char)*p)) {
            if (n >= DAS_MAX_NAME)
                return -1;
            name[n++] = *p++;
        }
        name[n] = 0;
        (void)obj_global_add(c, name);
        while (*p != 0 && isspace((unsigned char)*p))
            p++;
        if (*p != 0 && *p != ',')
            return -1;
    }
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_PHASE1_ONLY)
/* DOBJ relocation triples are appended directly to a disk-backed wordfile.
 * Native DAS2 retains only a count, not an array proportional to image size. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int obj_reloc_add(struct asmctx *c, int loc_sec, unsigned int offset,
                         int type, int target_sec, unsigned int symbol,
                         das_word_t addend)
{
    das_word_t record[3];

    if (c->obj_reloc_spill.file == 0 ||
        c->obj_reloc_count >= DAS_HALF_MASK ||
        offset > DAS_HALF_MASK || symbol > DAS_HALF_MASK ||
        loc_sec < DAS_SEC_TEXT || loc_sec > DAS_SEC_DATA ||
        target_sec < DAS_SEC_ABS || target_sec > DAS_SEC_BSS ||
        type < DAS_OBJ_RELOC_LOCAL_RH18 ||
        (type > DAS_OBJ_RELOC_SYMBOL_LH18 && type != DAS_OBJ_RELOC_WORD36))
        return -1;
    if (type != DAS_OBJ_RELOC_WORD36 && !DAS_ADDEND18_OK(addend)) {
        fprintf(stderr, DAS_DIAG("das: reloc range\n",
            "das: halfword relocation addend out of range\n"));
        return -1;
    }
    record[0] = DAS_WORD(((unsigned int)loc_sec << 15U) |
        ((unsigned int)type << 12U) |
        ((unsigned int)target_sec << 9U), offset);
    record[1] = DAS_WORD(0U, symbol);
    record[2] = addend;
    if (wordfile_append(&c->obj_reloc_spill, record, 3U) != 0)
        return -1;
    c->obj_reloc_count++;
    return 0;
}
#endif /* native stage */
#endif
#endif

#ifndef DAS_NATIVE
static void sym_record_counts(struct asmctx *c, unsigned int *user_records,
                              unsigned int *visibility_records)
{
    das_word_t record[DAS_SYM_RECORD_WORDS];
    struct sym sym;
    unsigned int i;
    unsigned int users;
    unsigned int visibility;

    users = 0U;
    visibility = 0U;
    for (i = 0U; i < c->sym_store.records; i++) {
        if (wordfile_read(&c->sym_store.spill,
                i * DAS_SYM_RECORD_WORDS, record,
                DAS_SYM_RECORD_WORDS) != 0)
            die("symbol scratch read failed");
        sym_record_unpack(record, &sym);
        if ((sym.sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_VIS)
            visibility++;
        else
            users++;
    }
    *user_records = users;
    *visibility_records = visibility;
}

static unsigned int obj_global_find(struct asmctx *c, const char *name)
{
    unsigned int i;

    for (i = 0U; i < c->obj_global_count; i++) {
        if (strcmp(c->obj_globals[i].name, name) == 0)
            return i + 1U;
    }
    return 0U;
}

static unsigned int obj_global_add(struct asmctx *c, const char *name)
{
    struct das_obj_global *nv;
    unsigned int cap;
    unsigned int found;

    found = obj_global_find(c, name);
    if (found != 0U)
        return found;
    if (strlen(name) > DAS_MAX_NAME)
        die("object symbol name too long");
    if (c->obj_global_count == c->obj_global_cap) {
        cap = c->obj_global_cap == 0U ? 32U : c->obj_global_cap * 2U;
        nv = (struct das_obj_global *)realloc(c->obj_globals,
            (size_t)cap * sizeof(*nv));
        if (nv == 0)
            die("out of memory");
        c->obj_globals = nv;
        c->obj_global_cap = cap;
    }
    strcopy(c->obj_globals[c->obj_global_count].name, name,
        sizeof(c->obj_globals[c->obj_global_count].name));
    c->obj_global_count++;
    return c->obj_global_count;
}

static int obj_parse_global_list(struct asmctx *c, const char *rest)
{
    const char *p;
    char name[DAS_MAX_NAME + 1];
    unsigned int n;

    p = rest;
    for (;;) {
        while (*p != 0 && (isspace((unsigned char)*p) || *p == ','))
            p++;
        if (*p == 0)
            return 0;
        if (!isname0((unsigned char)*p))
            return -1;
        n = 0U;
        while (isname((unsigned char)*p)) {
            if (n >= DAS_MAX_NAME)
                return -1;
            name[n++] = *p++;
        }
        name[n] = 0;
        (void)obj_global_add(c, name);
        while (*p != 0 && isspace((unsigned char)*p))
            p++;
        if (*p != 0 && *p != ',')
            return -1;
    }
}

static int obj_reloc_add(struct asmctx *c, int loc_sec, unsigned int offset,
                         int type, int target_sec, unsigned int symbol,
                         das_word_t addend)
{
    struct das_obj_reloc *nv;
    unsigned int cap;
    struct das_obj_reloc *r;

    if (type <= DAS_OBJ_RELOC_SYMBOL_LH18 && !DAS_ADDEND18_OK(addend)) {
        fprintf(stderr, "das: halfword relocation addend out of range\n");
        return -1;
    }
    if (c->obj_reloc_count == c->obj_reloc_cap) {
        cap = c->obj_reloc_cap == 0U ? 64U : c->obj_reloc_cap * 2U;
        nv = (struct das_obj_reloc *)realloc(c->obj_relocs,
            (size_t)cap * sizeof(*nv));
        if (nv == 0)
            return -1;
        c->obj_relocs = nv;
        c->obj_reloc_cap = cap;
    }
    r = &c->obj_relocs[c->obj_reloc_count++];
    r->loc_sec = loc_sec;
    r->offset = offset;
    r->type = type;
    r->target_sec = target_sec;
    r->symbol = symbol;
    r->addend = addend;
    return 0;
}
#endif

#ifndef DAS_NATIVE
static int write_labels_file(struct asmctx *c, const char *path)
{
    FILE *f;
    das_word_t record[DAS_SYM_RECORD_WORDS];
    struct sym sym;
    unsigned int i;
    unsigned int addr;

    if (!path)
        return 0;
    f = fopen(path, "w");
    if (!f) {
        perror(path);
        return 1;
    }
    for (i = 1U; i <= c->sym_store.records; i++) {
        if (wordfile_read(&c->sym_store.spill,
                (i - 1U) * DAS_SYM_RECORD_WORDS,
                record, DAS_SYM_RECORD_WORDS) != 0) {
            fclose(f);
            fprintf(stderr, DAS_DIAG("das: sym read\n", "das: symbol scratch read failed\n"));
            return 1;
        }
        sym_record_unpack(record, &sym);
        if ((sym.sec & DAS_SYM_KIND_MASK) != 0)
            continue;
        addr = sec_base(c, sym.sec & DAS_SYM_SEC_MASK) +
            (unsigned int)(sym.off & DAS_HALF_MASK);
        fprintf(f, "%-32s %06o\n", sym.name, addr & DAS_HALF_MASK);
    }
    if (fclose(f) != 0) {
        perror(path);
        return 1;
    }
    return 0;
}
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static unsigned int lit_record_words(unsigned int len)
{
    return 1U + (len + DAS_TARGET_CHARS_PER_WORD - 1U) /
        DAS_TARGET_CHARS_PER_WORD;
}
#endif /* native stage */
/* Classify the leading literal token without allocating a second parser.
 * The same classification is needed when freezing SET references and
 * when computing the number of literal words in the image.
 */
static int literal_operator(const char *name);

static char *long_field_end(char *p);

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int literal_word_operator(const char *p)
{
#ifdef DAS_NATIVE_STAGE
    char name[9], *dst=name;
    unsigned int n=0U;
    int wrapper;
    while (isspace((unsigned char)*p)) ++p;
    wrapper=(*p=='%');
    while (*p && *p!=']' && *p!=',' &&
            !isspace((unsigned char)*p)) {
        if (wrapper && *p=='(') break;
        if (n==8U) return 0;
        *dst++=*p++;
        ++n;
    }
    *dst=0;
    return literal_operator(name);
#else
    char name[9];
    const char *q;
    unsigned int n;

    while (isspace((unsigned char)*p))
        p++;
    q = p;
    while (*q && *q != ']' && *q != ',' &&
           !isspace((unsigned char)*q)) {
        if (*p == '%' && *q == '(')
            break;
        q++;
        if (char_distance(p, q) >= sizeof(name))
            return 0;
    }
    n = (unsigned int)char_distance(p, q);
    memcpy(name, p, n);
    name[n] = 0;
    return literal_operator(name);
#endif
}

static char *literal_pair_separator(const char *expr, unsigned int len)
{
    const char *end = expr + len;
    char *comma, *next;

    if (literal_word_operator(expr))
        return 0;
    comma = long_field_end((char *)expr);
    if (!comma || comma >= end || *comma != ',' || comma[1] == ',')
        return 0;
    next = long_field_end(comma + 1);
    if (next && next < end && *next == ',')
        return 0;
    return comma;
}
#endif /* native stage */

#ifndef DAS_NATIVE_STAGE
static unsigned int literal_image_words(const char *expr, unsigned int len)
{
    return literal_pair_separator(expr, len) ? 2U : 1U;
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static char *das_format_u10_digits(char *out, unsigned int value)
{
    if (value >= 10U)
        out = das_format_u10_digits(out, value / 10U);
    *out++ = (char)('0' + value % 10U);
    return out;
}

static unsigned int das_format_u10(char *out, unsigned int value)
{
    char *end;

    end = das_format_u10_digits(out, value);
    *end = 0;
    return (unsigned int)strlen(out);
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static void das_format_octal(char *out, das_word_t value)
{
    char *p;
    int shift;
    int started;

    p = out;
    started = 0;
    for (shift = 33; shift >= 0; shift -= 3) {
        unsigned int digit;

        digit = (unsigned int)((value >> shift) & DAS_W(07));
        if (digit != 0U || started || shift == 0) {
            *p++ = (char)('0' + digit);
            started = 1;
        }
    }
    *p = 0;
}
#endif /* native stage */

/* The seven-character prefix plus an unsigned 36-bit decimal generation
 * needs at most 19 bytes including its terminator. Callers with an
 * 18-bit bounded generation need only 14 bytes.  Format directly
 * into the caller's buffer, without an intermediate name and copy.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static void set_snapshot_name(unsigned int generation, char *name)
{
    memcpy(name, "%$DAS$S", 7U);
    (void)das_format_u10(name + 7, generation);
}

static int set_snapshot_lookup(struct asmctx *c, const struct sym *set_sym,
                               struct sym *snapshot)
{
#ifdef DAS_NATIVE_STAGE
    /* 7-character prefix, at most six decimal digits (18 bits),
     * and NUL. The generation is masked before formatting. */
    char name[16];
#else
    char name[DAS_MAX_NAME + 1];
#endif
    unsigned int generation;

    if ((set_sym->sec & DAS_SYM_KIND_MASK) != DAS_SYM_KIND_SET)
        return 0;
    generation = (unsigned int)(set_sym->off & DAS_HALF_MASK);
    if (generation == 0U || generation > c->set_serial)
        return 0;
    /* The input fields are consumed before writing the result;
     * set_sym and snapshot may be the same object. */
    set_snapshot_name(generation, name);
    if (!find_sym(c, name, snapshot))
        return 0;
    return (snapshot->sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_EQU;
}
#endif /* native stage */

/* External aliases have two independent values: the addend and the
 * one-based object symbol ID. Use a private hash domain for the latter.
 * Both records survive the existing symbol spill and native phase stream. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static das_word_t assignment_symbol_hash(const char *name)
{
    return das_mask36(sym_hash(name) ^ DAS_W(0616161616161));
}

static unsigned int assignment_identity(struct asmctx *c, const char *name,
                                        int sec)
{
    struct sym marker;

    if (!find_sym_hashed(c, name, assignment_symbol_hash(name), &marker) ||
        marker.sec != (sec | DAS_SYM_KIND_VIS) ||
        marker.off == DAS_W(0) ||
        marker.off > (sec == DAS_SEC_EXT ? c->obj_global_count :
                      c->sym_store.records))
        return 0U;
    return (unsigned int)marker.off;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 5
static void assignment_define_value(struct asmctx *c, const char *name,
                                     int sec, int kind, das_word_t value)
{
    if (sec == DAS_SEC_EXT || sec == DAS_SEC_FWD || sec == DAS_SEC_DEFER)
        add_sym_hashed(c, name, assignment_symbol_hash(name),
            sec | DAS_SYM_KIND_VIS,
            sec == DAS_SEC_DEFER ? DAS_W(0) : (das_word_t)c->eval_symbol);
    add_sym(c, name, sec | kind, value);
}
#endif /* native stage */

/* The first pass must not turn a not-yet-defined local into an import.
 * A forward anchor is a private spill record whose number is a stable
 * expression base, independent of the eventual DOBJ symbol index. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static das_word_t forward_anchor_hash(const char *name)
{
    return das_mask36(sym_hash(name) ^ DAS_W(0434343434343));
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static unsigned int forward_anchor(struct asmctx *c, const char *name,
                                   int create, int local_label)
{
    struct sym marker;
    unsigned int ref;

    if (find_sym_hashed(c, name, forward_anchor_hash(name), &marker))
        return (unsigned int)marker.off;
    if (!create)
        return 0U;
    if (c->sym_store.records >= DAS_HALF_MASK)
        die("too many forward references");
    ref = c->sym_store.records + 1U;
    add_sym_hashed(c, name, forward_anchor_hash(name),
        (local_label ? DAS_SEC_DEFER : DAS_SEC_FWD) | DAS_SYM_KIND_VIS,
        (das_word_t)ref);
    c->forward_records++;
    return ref;
}
#endif /* native stage */

/* Once a SET literal captured a symbolic snapshot in pass 1, use the
 * same key in pass 2 even if final resolution made its value absolute. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int symbolic_snapshot(struct asmctx *c, const char *name)
{
    struct sym marker;

    return find_sym_hashed(c, name, assignment_symbol_hash(name), &marker) &&
        (marker.sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_VIS;
}

static void set_snapshot_define(struct asmctx *c, unsigned int generation,
                                int sec, das_word_t value)
{
    char name[DAS_MAX_NAME + 1];

    set_snapshot_name(generation, name);
    assignment_define_value(c, name, sec, DAS_SYM_KIND_EQU, value);
}
#endif /* native stage */

/* Return 2 for a word wrapper, 3 for slash-quoted SIXBIT,
 * 1 for another operator, and 0 for an ordinary symbol. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int literal_operator(const char *name)
{
    enum das_token token;

    if (*name == '.')
        name++;
    token = classify_token(0, name);
    if (token >= DAS_TOK_WORD && token <= DAS_TOK_LONG)
        return 2;
    if (token == DAS_TOK_SIXBIT)
        return 3;
    if (token >= DAS_TOK_POINT && token <= DAS_TOK_OWGBP)
        return 1;
    if (opcode_name_known(name) ||
        streqi(name, "%WORD36") || streqi(name, "%EXIND"))
        return 1;
#ifndef DAS_NATIVE
    if (streqi(name, "%GADDR"))
        return 1;
#endif
    return 0;
}
#endif /* native stage */

/*
 * Freeze mutable .set references at the literal's source position.  Absolute
 * values are written as canonical octal constants.  Relocatable values use an
 * immutable internal symbol keyed by section/value, preserving relocation.
 * This keeps ordinary text deduplication while making .set-sensitive literals
 * compare by semantics rather than by their mutable source spelling.
 */
#ifdef DAS_NATIVE_STAGE
struct das_cold_request_v1 {
    unsigned int operation;
    void *data;
};
extern int das_cold_call_v1(unsigned int operation, void *data);
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static void literal_mark_pair(const char *expr, const char *p,
                              const char *end, das_word_t *fields)
{
    const char *comma = literal_pair_separator(p,
        (unsigned int)char_distance(p, end));

    if (comma) {
        unsigned int off = (unsigned int)char_distance(expr, comma);
        fields[off >> 5] |= DAS_W(1) << (off & 31U);
    }
}
#endif /* native stage */

#ifdef DAS_NATIVE_STAGE
struct das_cold_literal_canonicalize_v1 {
    struct asmctx *c;
    const char *expr;
    unsigned int len;
    char *out;
    unsigned int cap;
};
#endif
#if defined(DAS_NATIVE_STAGE) && (DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int literal_canonicalize(struct asmctx *c, const char *expr,
                                unsigned int len, char *out,
                                unsigned int cap)
{
    struct das_cold_literal_canonicalize_v1 a;

    /* Without any SET definitions visible in layout, or anywhere in
     * the completed layout during replay, canonicalization is exactly
     * an identity copy. Preserve the old fallback on a short buffer.
     * Do not use the replay's reset set_serial as the global fact. */
    if ((c->pass1_active ? c->set_serial : c->layout_set_count) == 0U) {
        if (len >= DAS_MAX_LINE || len >= cap)
            return -1;
        memcpy(out, expr, len);
        out[len] = 0;
        return (int)len;
    }
    a.c = c;
    a.expr = expr;
    a.len = len;
    a.out = out;
    a.cap = cap;
    return das_cold_call_v1(10U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int literal_canonicalize(struct asmctx *c, const char *expr,
                                unsigned int len, char *out,
                                unsigned int cap)
{
    const char *p;
    const char *end;
    unsigned int used;
    int quote;
    das_word_t fields[(DAS_MAX_LINE + 31U) / 32U];
    int first_token;

    if (cap == 0U || len >= DAS_MAX_LINE)
        goto fail;
    p = expr;
    end = expr + len;
    used = 0U;
    quote = 0;
    first_token = 1;
    memset(fields, 0, sizeof(fields));
    literal_mark_pair(expr, p, end, fields);
    while (p < end) {
        if (quote != 0) {
            if (used + 1U >= cap)
                goto fail;
            out[used++] = *p;
            if (quote != '/' && *p == '\\' && p + 1 < end) {
                if (used + 1U >= cap)
                    goto fail;
                out[used++] = *++p;
            } else if (*p == quote)
                quote = 0;
            p++;
            continue;
        }
        if (*p == '\'' || *p == '"' ||
            (first_token == 2 && *p == '/')) {
            first_token = 0;
            quote = (unsigned char)*p;
            if (used + 1U >= cap)
                goto fail;
            out[used++] = *p++;
            continue;
        }
        if (isname0((unsigned char)*p)) {
            const char *q;
            const char *source;
            char name[DAS_MAX_NAME + 1];
#ifdef DAS_NATIVE_STAGE
            /* The token text is no longer needed after lookup.
             * Replacement needs <= 14 characters including NUL. */
            char *rep = name;
#else
            char rep[DAS_MAX_NAME + 24];
#endif
            unsigned int n;
            struct sym sym;
            int replace, operator_token = 0;
            const char *tail;

            q = p + 1;
            while (q < end && isname((unsigned char)*q))
                q++;
            n = (unsigned int)(q - p);
            replace = 0;
            if (n <= DAS_MAX_NAME) {
                memcpy(name, p, n);
                name[n] = 0;
                tail = q;
                while (tail < end && isspace((unsigned char)*tail))
                    tail++;
                if (first_token == 1 && tail < end && *tail != ']' &&
                    (tail != q || *tail == '('))
                    operator_token = literal_operator(name);
                if (!operator_token && find_sym(c, name, &sym) &&
                    (sym.sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_SET)
                    replace = 1;
            }
            source = p;
            if (replace) {
#ifdef DAS_NATIVE_STAGE
                struct sym *snapshot = &sym;
#else
                struct sym snapshot;
#endif
                unsigned int generation;

                generation = (unsigned int)(sym.off & DAS_HALF_MASK);
#ifdef DAS_NATIVE_STAGE
                if (set_snapshot_lookup(c, &sym, snapshot) &&
                    (snapshot->sec & DAS_SYM_SEC_MASK) == DAS_SEC_ABS &&
                    !symbolic_snapshot(c, snapshot->name)) {
                    rep[0] = '0';
                    das_format_octal(rep + 1, snapshot->off & DAS_WORD_MASK);
#else
                if (set_snapshot_lookup(c, &sym, &snapshot) &&
                    (snapshot.sec & DAS_SYM_SEC_MASK) == DAS_SEC_ABS &&
                    !symbolic_snapshot(c, snapshot.name)) {
                    rep[0] = '0';
                    das_format_octal(rep + 1, snapshot.off & DAS_WORD_MASK);
#endif
                } else {
                    set_snapshot_name(generation, rep);
                }
                n = (unsigned int)strlen(rep);
                source = rep;
            }
            if (used + n >= cap)
                goto fail;
            memcpy(out + used, source, n);
            used += n;
            p = q;
            first_token = operator_token > 1 ? operator_token - 1 : 0;
            continue;
        }
        if (*p == '[') {
            first_token = 1;
            literal_mark_pair(expr, p + 1, end, fields);
        } else if (*p == ',') {
            unsigned int off = (unsigned int)char_distance(expr, p);
            first_token = (fields[off >> 5] & (DAS_W(1) << (off & 31U))) != 0;
        } else if (!isspace((unsigned char)*p))
            first_token = 0;
        if (used + 1U >= cap)
            goto fail;
        out[used++] = *p++;
    }
    out[used] = 0;
    return (int)used;

fail:
    return -1;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
#ifdef DAS_NATIVE_STAGE
/* Native private literal header: bit 8 marks a two-word literal;
 * low eight bits contain the character count. Inspect payload only
 * when lengths match. No resident index or extra scratch words. */
#define DAS_LIT_PAIR_V15 DAS_W(0400)
static int lit_find_text(struct asmctx *c, const char *expr,
                         unsigned int len, unsigned int *image_off)
{
    das_word_t *record = das_native_rept_record;
    das_word_t header;
    unsigned int pos=0U, off=0U, i, words, j;

    if (len >= DAS_MAX_LINE)
        return 0;
    for (i=0U; i<c->lit_store.records; ++i) {
        if (wordfile_read(&c->lit_store.spill,pos,&header,1U) != 0)
            die("literal scratch read failed");
        if (header >= DAS_W(01000))
            die("corrupt literal scratch record");
        words = lit_record_words((unsigned int)(header & DAS_W(0377)));
        if (words > c->lit_store.spill.words-pos)
            die("corrupt literal scratch record");
        if ((header & DAS_W(0377)) == len) {
            if (words>1U && wordfile_read(&c->lit_store.spill,pos+1U,
                    record,words-1U) != 0)
                die("literal scratch read failed");
#if defined(__COMPILER_KCC__)
            const char *q=(const char *)record, *p=expr;
            for (j=len; j!=0U && *q++==*p++; --j)
                ;
            if (j==0U) {
                if (image_off) *image_off=off;
                return 1;
            }
#else
            for (j=0U; j<len; ++j)
                if (((record[j>>2U]>>(27U-9U*(j&3U)))&DAS_W(0177)) !=
                        (unsigned char)expr[j]) break;
            if (j==len) {
                if (image_off) *image_off=off;
                return 1;
            }
#endif
        }
        off += 1U+(unsigned int)((header>>8U)&DAS_W(1));
        pos += words;
    }
    return 0;
}
#else
static int lit_find_text(struct asmctx *c, const char *expr,
                         unsigned int len, unsigned int *image_off)
{
#ifndef DAS_NATIVE
    das_word_t record[DAS_LIT_RECORD_WORDS];
    char tmp[DAS_MAX_LINE];
#else
    das_word_t *record;
    char *tmp;
    das_word_t header;
#endif
    unsigned int pos;
    unsigned int off;
    unsigned int i;

#ifdef DAS_NATIVE
#if defined(DAS_NATIVE_PHASE1_ONLY)
    record = das_native_rept_record;
#else
    /* The packed phase-line payload is dead after it is decoded into
     * das_native_line. The output queue may still contain instructions
     * awaiting a 64-word flush; never use that queue for literal I/O. */
    record = das_native_phase_line;
#endif
    tmp = das_native_tmp;
#endif
    pos = 0U;
    off = 0U;
    for (i = 0U; i < c->lit_store.records; i++) {
        unsigned int oldlen;
        unsigned int words;

#ifndef DAS_NATIVE
        if (wordfile_read(&c->lit_store.spill, pos, record, 1U) != 0)
            die("literal scratch read failed");
        oldlen = (unsigned int)record[0];
#else
        if (wordfile_read(&c->lit_store.spill, pos, &header, 1U) != 0)
            die("literal scratch read failed");
        oldlen = (unsigned int)header;
#endif
        if (oldlen >= DAS_MAX_LINE)
            die("corrupt literal scratch record");
        words = lit_record_words(oldlen);
#ifndef DAS_NATIVE
        if (wordfile_read(&c->lit_store.spill, pos, record, words) != 0)
            die("literal scratch read failed");
        unpack_text_words(tmp, sizeof(tmp), record + 1U, oldlen);
#else
        if (words > 1U &&
            wordfile_read(&c->lit_store.spill, pos + 1U, record,
                words - 1U) != 0)
            die("literal scratch read failed");
        unpack_text_words(tmp, DAS_MAX_LINE, record, oldlen);
#endif
        if (oldlen == len) {
            unsigned int j;
            int same;

            same = 1;
            for (j = 0U; j < len; j++) {
                if (tmp[j] != expr[j]) {
                    same = 0;
                    break;
                }
            }
            if (same) {
                if (image_off != 0)
                    *image_off = off;
                return 1;
            }
        }
        off += literal_image_words(tmp, oldlen);
        pos += words;
    }
    return 0;
}
#endif
#endif /* native stage */
#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static void add_lit_text(struct asmctx *c, const char *expr, size_t n)
{
#ifdef DAS_NATIVE_STAGE
    /* Packing follows canonicalization and the complete lookup scan.
     * Their packed record is dead; synchronous append consumes it
     * before literal_image_words or any further parser call. */
    das_word_t *record = das_native_rept_record;
    typedef char das_lit_record_fits_v11[
        DAS_LIT_RECORD_WORDS <= 1U + DAS_REPT_PACK_WORDS ? 1 : -1];
#else
    das_word_t record[DAS_LIT_RECORD_WORDS];
#endif
    char canonical[DAS_MAX_LINE];
    unsigned int len;
    unsigned int words;
    int clen;

    len = (unsigned int)n;
    if (len >= DAS_MAX_LINE)
        len = DAS_MAX_LINE - 1U;
    clen = literal_canonicalize(c, expr, len, canonical, sizeof(canonical));
#ifdef DAS_NATIVE_STAGE
    if (clen < 0) {
        /* The stored text must have an exact end even on fallback. */
        memcpy(canonical,expr,len);
        canonical[len]=0;
    } else
        len=(unsigned int)clen;
    expr=canonical;
#else
    if (clen >= 0) {
        expr = canonical;
        len = (unsigned int)clen;
    }
#endif
    if (lit_find_text(c, expr, len, (unsigned int *)0))
        return;
    words = lit_record_words(len);
#ifdef DAS_NATIVE_STAGE
    record[0]=(das_word_t)len;
    if (literal_pair_separator(expr,len)) {
        record[0]|=DAS_LIT_PAIR_V15;
        ++c->lit_store.image_words;
    }
    ++c->lit_store.image_words;
#else
    record[0] = (das_word_t)len;
#endif
    pack_text_words(record + 1U, words - 1U, expr, len);
    if (wordfile_append(&c->lit_store.spill, record, words) != 0)
        die("literal scratch write failed");
    c->lit_store.records++;
    c->lit_store.words += words;
#ifndef DAS_NATIVE_STAGE
    c->lit_store.image_words += literal_image_words(expr, len);
#endif
}
#endif /* native stage */
#endif
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
static void lit_stream_reset(struct asmctx *c)
{
    c->lit_store.read_next = 0U;
    c->lit_store.read_pos = 0U;
    c->lit_store.read_count = 0U;
    c->lit_store.read_records = 0U;
}
static int lit_stream_word(struct asmctx *c, das_word_t *word)
{
    struct das_lit_store *store;
    unsigned int count;

    store = &c->lit_store;
    if (store->read_pos >= store->read_count) {
        if (store->read_next >= store->words)
            return -1;
        count = store->words - store->read_next;
        if (count > DAS_WORD_INPUT_BUFFER)
            count = DAS_WORD_INPUT_BUFFER;
        if (wordfile_read(&store->spill, store->read_next,
#ifdef DAS_NATIVE_STAGE
                das_native_literal_input_v13, count) != 0)
#else
                store->read_buffer, count) != 0)
#endif
            return -1;
        store->read_next += count;
        store->read_pos = 0U;
        store->read_count = count;
    }
#ifdef DAS_NATIVE_STAGE
    *word = das_native_literal_input_v13[store->read_pos++];
#else
    *word = store->read_buffer[store->read_pos++];
#endif
    return 0;
}
static int lit_read_next(struct asmctx *c, char *expr, unsigned int cap
#ifdef DAS_NATIVE_STAGE
                         , unsigned int *image_words
#endif
                         )
{
    das_word_t header;
    das_word_t packed;
    unsigned int len;
    unsigned int i;
    unsigned int slot;
    unsigned int shift;

    if (c->lit_store.read_records >= c->lit_store.records)
        return -1;
    if (lit_stream_word(c, &header) != 0)
        return -1;
#ifdef DAS_NATIVE_STAGE
    if (header >= DAS_W(01000)) return -1;
    len = (unsigned int)(header & DAS_W(0377));
    *image_words = 1U+(unsigned int)((header>>8U)&DAS_W(1));
#else
    len = (unsigned int)header;
#endif
    if (len >= DAS_MAX_LINE || cap == 0U || len >= cap)
        return -1;
    packed = DAS_W(0);
    for (i = 0U; i < len; i++) {
        slot = i & 3U;
        if (slot == 0U && lit_stream_word(c, &packed) != 0)
            return -1;
        shift = 27U - slot * 9U;
        expr[i] = (char)((packed >> shift) & DAS_W(0177));
    }
    expr[len] = 0;
    c->lit_store.read_records++;
    return 0;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static unsigned int text_total(struct asmctx *c)
{
    return c->loc[DAS_SEC_TEXT] + c->lit_store.image_words;
}
static unsigned int sec_base(struct asmctx *c, int sec) { if (sec == DAS_SEC_ABS || sec == DAS_SEC_REL || sec == DAS_SEC_TEXT) return 0; if (sec == DAS_SEC_DATA) return text_total(c); return text_total(c) + c->loc[DAS_SEC_DATA]; }
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
#ifndef DAS_NATIVE_STAGE
static void strip_brackets(char *s) { char *p = skipws(s); size_t n; if (p != s) memmove(s, p, strlen(p) + 1); n = strlen(s); while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0; if (n >= 2 && s[0] == '[' && s[n - 1] == ']') { memmove(s, s + 1, n - 2); s[n - 2] = 0; } }
#endif
static __inline__ int
#ifdef DAS_NATIVE_STAGE
parse_expr_integer_base(char **pp, das_word_t *value, int default_base)
{
    char *p;
    char *end;
    int base;
    int ch;

    p = *pp;
    base = default_base;
    if (*p == '0') {
        ch = (unsigned char)p[1];
        if ((ch | 040) == 'd') {
            base = 10;
            p += 2;
        } else if ((ch | 040) == 'o') {
            base = 8;
            p += 2;
        } else if ((ch | 040) == 'x') {
            base = 16;
            p += 2;
        } else if ((ch | 040) == 'b') {
            base = 2;
            p += 2;
        } else if (ch >= '0' && ch <= '7') {
            base = 8;
        }
    }
#ifdef DAS_NATIVE
    *value = das_mask36((das_word_t)strtoul(p, &end, base));
#else
    *value = das_mask36((das_word_t)strtoull(p, &end, base));
#endif
    if (end == p)
        return -1;
    *pp = end;
    return 0;
#else
parse_expr_integer_base(char **pp, das_word_t *value, int default_base)
{
    char *p;
    char *end;
    int base;
    int ch;

    p = *pp;
    base = default_base;
    if (*p == '0') {
        ch = p[1] | 040;
        if (ch == 'd') {
            base = 10;
            p += 2;
        } else if (ch == 'o') {
            base = 8;
            p += 2;
        } else if (ch == 'x') {
            base = 16;
            p += 2;
        } else if (ch == 'b') {
            base = 2;
            p += 2;
        } else if (p[1] >= '0' && p[1] <= '7') {
            base = 8;
        }
    }
#ifdef DAS_NATIVE
    *value = das_mask36((das_word_t)strtoul(p, &end, base));
#else
    *value = das_mask36((das_word_t)strtoull(p, &end, base));
#endif
    if (end == p)
        return -1;
    *pp = end;
    return 0;
#endif
}
#endif /* native stage */

#if DAS_ENABLE_OPTIMIZER
static __inline__ int parse_expr_integer(char **pp, das_word_t *value)
{
    return parse_expr_integer_base(pp, value, 8);
}
#endif

static int parse_octal_field(const char **pp, unsigned int *ac, unsigned int limit);

#if DAS_ENABLE_OPTIMIZER
static int opt_move_literal_immediate(struct das_parsed_line *parsed,
                                      unsigned int *ac, unsigned int *value)
{
    char *p;
    das_word_t v;

    if (!das_optimize || parsed->token != DAS_TOK_OTHER ||
        parsed->mnemonic != DAS_OP4('M','O','V','E'))
        return 0;
    if (!parsed->has_operand_ac)
        return 0;
    *ac = parsed->operand_ac;
    p = parsed->operand;
    if (*p++ != '[')
        return 0;
    p = skipws(p);
    if (*p == '-' || parse_expr_integer(&p, &v) != 0 ||
        v > DAS_W(0777777))
        return 0;
    p = skipws(p);
    if (*p++ != ']')
        return 0;
    if (*skipws(p) != 0)
        return 0;
    *value = (unsigned int)v;
    return 1;
}
#endif

struct expr_state {
    struct asmctx *c;
    const char *input;
    char *p;
    unsigned int dot;
    int default_base;
    int failed;
};

struct expr_value {
    das_word_t value;
    int rel;
    int reloc_kind;
    int target_sec;
    unsigned int symbol;
};

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static void expr_error(struct expr_state *st, const char *msg)
{
    if (!st->failed && !st->c->eval_silent)
        fprintf(stderr, DAS_DIAG("das: bad expr\n", "das: %s %s\n"),
                msg, st->input);
    st->failed = 1;
}

static struct expr_value expr_abs(das_word_t value)
{
    struct expr_value v;
    v.value = das_mask36(value);
    v.rel = 0;
    v.reloc_kind = 0;
    v.target_sec = DAS_SEC_ABS;
    v.symbol = 0U;
    return v;
}

static int expr_require_abs(struct expr_state *st, struct expr_value a,
                            struct expr_value b)
{
    if (a.rel != 0 || b.rel != 0) {
        if (!st->failed)
            fprintf(stderr, DAS_DIAG("das: bad relocation\n",
                    "das: unsupported relocation expression %s\n"),
                    st->input);
        st->failed = 1;
        return -1;
    }
    return 0;
}

static das_word_t expr_shift_right(das_word_t value, unsigned int count)
{
    das_word_t sign;
    das_word_t fill;

    if (count == 0U)
        return das_mask36(value);
    if (count >= 36U)
        return (value & DAS_W(0400000000000)) ? DAS_WORD_MASK : DAS_W(0);
    sign = value & DAS_W(0400000000000);
    value >>= count;
    if (sign) {
        fill = DAS_WORD_MASK ^ (DAS_WORD_MASK >> count);
        value |= fill;
    }
    return das_mask36(value);
}

static das_word_t expr_signed_div(das_word_t a, das_word_t b, int remainder)
{
    int aneg, bneg;
    das_word_t amag, bmag, q;

    aneg = (a & DAS_W(0400000000000)) != 0;
    bneg = (b & DAS_W(0400000000000)) != 0;
    amag = aneg ? das_mask36(DAS_W(0) - a) : a;
    bmag = bneg ? das_mask36(DAS_W(0) - b) : b;
    if (remainder) {
        q = amag % bmag;
        if (aneg)
            q = das_mask36(DAS_W(0) - q);
    } else {
        q = amag / bmag;
        if (aneg != bneg)
            q = das_mask36(DAS_W(0) - q);
    }
    return q;
}
#endif /* native stage */

static struct expr_value parse_expr_or(struct expr_state *st);

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static void expr_set_local(struct expr_value *v, int sec)
{
    v->reloc_kind = DAS_OBJ_RELOC_LOCAL_RH18;
    v->target_sec = sec;
    v->symbol = 0U;
}

static void expr_set_symbol(struct expr_value *v, unsigned int symbol)
{
    v->reloc_kind = DAS_OBJ_RELOC_SYMBOL_RH18;
    v->target_sec = DAS_SEC_ABS;
    v->symbol = symbol;
}
#endif /* native stage */

/* Relocations cancel only if their underlying link-time base is the same.
 * DOBJ1 cannot encode the difference between two independent EXTERNs or
 * between symbols in separately relocated sections.  The dot pseudo-symbol
 * has the section containing the current output address.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int expr_same_reloc_base(struct expr_value a, struct expr_value b)
{
    if (a.reloc_kind != b.reloc_kind)
        return 0;
    if (a.reloc_kind == DAS_OBJ_RELOC_SYMBOL_RH18 ||
        a.reloc_kind == DAS_EXPR_RELOC_FWD)
        return a.symbol != 0U && a.symbol == b.symbol;
    if (a.reloc_kind == DAS_OBJ_RELOC_LOCAL_RH18)
        return a.target_sec == b.target_sec;
    return 0;
}
#endif /* native stage */

/* Addition and subtraction share the same relocation algebra on host and
 * native DAS. A result with zero relocation is absolute only when two
 * exact bases cancel, not merely because their relocation counts cancel.
 * Carry metadata for the sole surviving base; reject all other cases.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int expr_addsub(struct expr_state *st, struct expr_value *a,
                       struct expr_value b, int subtract)
{
    int rel;

    rel = a->rel + (subtract ? -b.rel : b.rel);
    if (a->rel != 0 && b.rel != 0) {
        if (rel != 0) {
            expr_error(st, "unsupported relocation expression");
            return -1;
        }
        if ((st->c->object_mode || a->reloc_kind == DAS_EXPR_RELOC_FWD ||
             b.reloc_kind == DAS_EXPR_RELOC_FWD) && !expr_same_reloc_base(*a, b)) {
            expr_error(st, "unsupported difference of separately relocated symbols");
            return -1;
        }
    }
    if (a->rel == 0 && b.rel != 0) {
        a->reloc_kind = b.reloc_kind;
        a->target_sec = b.target_sec;
        a->symbol = b.symbol;
    }
    if (rel == 0) {
        a->reloc_kind = 0;
        a->target_sec = DAS_SEC_ABS;
        a->symbol = 0U;
    }
    a->value = subtract ? das_mask36(a->value - b.value) :
        das_mask36(a->value + b.value);
    a->rel = rel;
    return 0;
}

static int resolve_set_symbol(struct asmctx *c, struct sym *sym)
{
#ifndef DAS_NATIVE_STAGE
    struct sym snapshot;
#endif

    if ((sym->sec & DAS_SYM_KIND_MASK) != DAS_SYM_KIND_SET)
        return 1;
#ifdef DAS_NATIVE_STAGE
    return set_snapshot_lookup(c, sym, sym);
#else
    if (!set_snapshot_lookup(c, sym, &snapshot))
        return 0;
    *sym = snapshot;
    return 1;
#endif
}
#endif /* native stage */

/* Share symbol resolution between numeric local labels and ordinary names.
 * A missing numeric local label may only reference an existing object
 * symbol; an ordinary external name may create a new object symbol.
 * Keeping one resolver reduces both native phase images.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static struct expr_value expr_resolve_name(struct expr_state *st,
                                           const char *tok, int local_label)
{
    struct expr_value out;
    struct sym sym;
    unsigned int gi;

    out = expr_abs(DAS_W(0));
    if (!find_sym(st->c, tok, &sym)) {
        gi = 0U;
        if (st->c->pass1_active) {
            gi = forward_anchor(st->c, tok,
                st->c->object_mode || st->c->eval_silent, local_label);
            if (gi != 0U) {
                out.rel = 1;
                out.reloc_kind = DAS_EXPR_RELOC_FWD;
                out.symbol = gi;
                return out;
            }
        }
        if (st->c->object_mode && !st->c->pass1_active)
            gi = local_label ? obj_global_find(st->c, tok) :
                               obj_global_add(st->c, tok);
        if (gi != 0U) {
            out.rel = 1;
            expr_set_symbol(&out, gi);
            return out;
        }
        goto undefined;
    }
    if (!resolve_set_symbol(st->c, &sym))
        goto undefined;
    if ((sym.sec & DAS_SYM_SEC_MASK) == DAS_SEC_FWD) {
        gi = assignment_identity(st->c, sym.name, DAS_SEC_FWD);
        if (!st->c->pass1_active || gi == 0U)
            goto undefined;
        out.value = sym.off;
        out.rel = 1;
        out.reloc_kind = DAS_EXPR_RELOC_FWD;
        out.symbol = gi;
        return out;
    }
    if ((sym.sec & DAS_SYM_SEC_MASK) == DAS_SEC_DEFER)
        goto undefined;
    if ((sym.sec & DAS_SYM_SEC_MASK) == DAS_SEC_EXT) {
        gi = assignment_identity(st->c, sym.name, DAS_SEC_EXT);
        if (!st->c->object_mode || gi == 0U) {
            expr_error(st, "missing external assignment identity");
            return out;
        }
        out.value = sym.off;
        out.rel = 1;
        expr_set_symbol(&out, gi);
        return out;
    }
    if ((sym.sec & DAS_SYM_SEC_MASK) == DAS_SEC_REL) {
        if (st->c->object_mode) {
            expr_error(st, "missing assignment section identity");
            return out;
        }
        out.value = sym.off;
    } else
        out.value = sec_base(st->c, sym.sec & DAS_SYM_SEC_MASK) + sym.off;
    out.value = das_mask36(out.value);
    out.rel = (sym.sec & DAS_SYM_SEC_MASK) != DAS_SEC_ABS;
    if (out.rel)
        expr_set_local(&out, sym.sec & DAS_SYM_SEC_MASK);
    return out;

undefined:
    if (!st->c->eval_silent)
        fprintf(stderr, DAS_DIAG("das: undef\n", "das: undefined symbol %s\n"), tok);
    st->failed = 1;
    return out;
}

static struct expr_value parse_expr_primary(struct expr_state *st)
{
    struct expr_value out;
    char tok[DAS_MAX_NAME + 1];
    char *q;
    das_word_t v;
    int n;
    int local_label;

    out = expr_abs(DAS_W(0));
    st->p = skipws(st->p);
#ifndef DAS_NATIVE_STAGE
    if (*st->p == '(') {
        st->p++;
        out = parse_expr_or(st);
        st->p = skipws(st->p);
        if (*st->p != ')') {
            expr_error(st, "malformed expression");
            return out;
        }
        st->p++;
        return out;
    }
#endif
    if (*st->p == '.' && isdigit((unsigned char)st->p[1])) {
        q = st->p + 1;
        n = 2;
        local_label = 1;
        tok[0] = '%';
        tok[1] = 'L';
        while (isdigit((unsigned char)*q) && n < DAS_MAX_NAME)
            tok[n++] = *q++;
        goto resolve_name;
    }
    if (*st->p == '.') {
        out.value = st->dot;
        out.rel = 1;
        expr_set_local(&out, st->c->eval_section);
        st->p++;
        return out;
    }
    if (isdigit((unsigned char)*st->p)) {
        q = st->p;
        if (parse_expr_integer_base(&q, &v, st->default_base) != 0) {
            expr_error(st, "malformed expression");
            return out;
        }
        out.value = v;
        st->p = q;
        return out;
    }
    if (isname0((unsigned char)*st->p)) {
        n = 0;
        q = st->p;
        local_label = 0;
        while (isname((unsigned char)*q) && n < DAS_MAX_NAME)
            tok[n++] = *q++;
        goto resolve_name;
    }
    expr_error(st, "malformed expression");
    return out;

resolve_name:
    if (isname((unsigned char)*q)) {
        expr_error(st, "symbol name too long in expression");
        return out;
    }
    /* Numeric locals and ordinary symbols have different lookup policies,
     * but their token terminator and five-field result return are shared. */
    tok[n] = 0;
    st->p = q;
    return expr_resolve_name(st, tok, local_label);
}

#ifndef DAS_NATIVE_STAGE
static struct expr_value parse_expr_unary(struct expr_state *st)
{
    struct expr_value v;
    int op;

    st->p = skipws(st->p);
    op = (unsigned char)*st->p;
    if (op == '+' || op == '-' || op == '~') {
        st->p++;
        v = parse_expr_unary(st);
        if (op == '-') {
            v.value = das_mask36(DAS_W(0) - v.value);
            v.rel = -v.rel;
        } else if (op == '~') {
            if (v.rel != 0) {
                if (!st->failed)
                    fprintf(stderr, DAS_DIAG("das: bad relocation\n",
                            "das: unsupported relocation expression %s\n"),
                            st->input);
                st->failed = 1;
            }
            v.value = das_mask36(~v.value);
            v.rel = 0;
        }
        return v;
    }
    return parse_expr_primary(st);
}
#endif
#endif /* native stage */

#ifdef DAS_NATIVE
#define EXPR_OP_OR     1
#define EXPR_OP_XOR    2
#define EXPR_OP_AND    3
#define EXPR_OP_SHL    4
#define EXPR_OP_SHR    5
#define EXPR_OP_ADD    6
#define EXPR_OP_SUB    7
#define EXPR_OP_MUL    8
#define EXPR_OP_DIV    9
#define EXPR_OP_REM   10

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int expr_binary_op(char *p, int *op, int *prec, int *width)
{
    *width = 1;
    switch (*p) {
    case '|': *op = EXPR_OP_OR;  *prec = 1; return 1;
    case '^': *op = EXPR_OP_XOR; *prec = 2; return 1;
    case '&': *op = EXPR_OP_AND; *prec = 3; return 1;
    case '<':
        if (p[1] != '<') return 0;
        *op = EXPR_OP_SHL; *prec = 4; *width = 2; return 1;
    case '>':
        if (p[1] != '>') return 0;
        *op = EXPR_OP_SHR; *prec = 4; *width = 2; return 1;
    case '+': *op = EXPR_OP_ADD; *prec = 5; return 1;
    case '-': *op = EXPR_OP_SUB; *prec = 5; return 1;
    case '*': *op = EXPR_OP_MUL; *prec = 6; return 1;
    case '/': *op = EXPR_OP_DIV; *prec = 6; return 1;
    case '%': *op = EXPR_OP_REM; *prec = 6; return 1;
    default: return 0;
    }
}

#ifdef DAS_NATIVE_STAGE
/* Native precedence parser: one word per parenthesis, two per
 * pending binary operator. Unary chains are affine transforms
 * over 36-bit values and need no per-operator frame. */
#define DAS_EXPR_BINARY_TAG DAS_W(0400000000000)

static unsigned int expr_stack_bound_v12(const char *p)
{
    unsigned int depth = 0U, high = 0U, frames = 0U, chars = 0U;
    while (*p) {
        ++chars;
        if (*p == '(') {
            ++frames;
            if (++depth > high) high = depth;
        } else if (*p == ')') {
            if (depth != 0U) --depth;
        } else if (strchr("|^&<>+-*/%", *p) != 0)
            frames += 2U;
        ++p;
    }
    /* Within each open group the pending binary precedences are
     * strictly increasing (six levels). Each group has one marker.
     * Each pending binary also consumes at least two input chars,
     * its operand and operator, disjoint from the other frames. */
    if (frames > 12U + 13U*high) frames = 12U + 13U*high;
    if (frames > chars) frames = chars;
    return frames != 0U ? frames : 1U;
}

static void expr_unary_apply_v12(struct expr_state *st,
    struct expr_value *v, das_word_t flags)
{
    int delta = (int)(flags >> 2U) - 256;
    if (flags & DAS_W(1)) {
        v->value = das_mask36(DAS_W(0)-v->value);
        v->rel = -v->rel;
    }
    if (flags & DAS_W(2)) {
        if (v->rel != 0)
            expr_error(st, "unsupported relocation expression");
        v->rel = 0;
    }
    v->value = das_mask36(v->value+(das_word_t)delta);
}

/* Keep the large evaluator in a fixed frame. Only the small wrapper
 * owns the expression-sized workspace, with ordinary VLA lifetime. */
static struct expr_value expr_pending_v12(struct expr_state *st,
    das_word_t *pending, unsigned int cap)
{
    unsigned int top = 0U, count, bits;
    struct expr_value a, b;
    das_word_t desc, unary;
    int op, prec, width, have, delta;
    char *p;

    for (;;) {
        /* Compose prefixes in source order: current transform is
         * s*x+d. Appending complement changes d by -s and flips s. */
        bits = 0U;
        delta = 0;
        p = skipws(st->p);
        while (*p == '+' || *p == '-' || *p == '~') {
            if (*p == '~') {
                delta += (bits & 1U) ? 1 : -1;
                bits |= 2U;
            }
            if (*p != '+') bits ^= 1U;
            p = skipws(p+1);
        }
        unary = ((das_word_t)(delta+256) << 2U) | bits;
        st->p = p;
        if (*p == '(') {
            if (top >= cap) goto invalid;
            pending[top++] = unary;
            st->p = p+1;
            continue;
        }
        a = parse_expr_primary(st);
        if (st->failed) return a;
        expr_unary_apply_v12(st,&a,unary);
        if (st->failed) return a;

        for (;;) {
            p = skipws(st->p);
            have = expr_binary_op(p,&op,&prec,&width);
            desc = top ? pending[top-1U] : DAS_W(0);
            if ((desc & DAS_EXPR_BINARY_TAG) &&
                (!have || (int)((desc>>31U)&DAS_W(7)) >= prec)) {
                b = a;
                --top;
                a.value = pending[--top];
                a.symbol = (unsigned int)(desc&DAS_HALF_MASK);
                a.reloc_kind = (int)((desc>>18U)&DAS_W(017));
                a.target_sec = (int)((desc>>22U)&DAS_W(7));
                a.rel = (int)((desc>>25U)&DAS_W(3))-1;
                op = (int)((desc>>27U)&DAS_W(017));
                if (op == EXPR_OP_ADD || op == EXPR_OP_SUB) {
                    if (expr_addsub(st,&a,b,op==EXPR_OP_SUB) != 0)
                        return a;
                } else {
                    if (expr_require_abs(st,a,b) != 0) return a;
                    if ((op == EXPR_OP_DIV || op == EXPR_OP_REM) &&
                        b.value == DAS_W(0)) {
                        expr_error(st,"division by zero in expression");
                        return a;
                    }
                    if (op == EXPR_OP_MUL)
                        a.value = das_mask36(a.value*b.value);
                    else if (op == EXPR_OP_DIV || op == EXPR_OP_REM)
                        a.value = expr_signed_div(a.value,b.value,
                            op==EXPR_OP_REM);
                    else if (op == EXPR_OP_SHL || op == EXPR_OP_SHR) {
                        count = b.value >= DAS_W(36) ? 36U :
                            (unsigned int)b.value;
                        if (op == EXPR_OP_SHL)
                            a.value = count >= 36U ? DAS_W(0) :
                                das_mask36(a.value<<count);
                        else
                            a.value = expr_shift_right(a.value,count);
                    } else if (op == EXPR_OP_AND)
                        a.value &= b.value;
                    else if (op == EXPR_OP_XOR)
                        a.value ^= b.value;
                    else
                        a.value |= b.value;
                    a.rel = 0;
                }
                continue;
            }
            if (have) {
                /* No loss of relocation provenance. Native object and
                 * forward anchor IDs are bounded to 18 bits. */
                if (cap-top < 2U || a.symbol > DAS_HALF_MASK ||
                    a.rel < -1 || a.rel > 1 || a.reloc_kind < 0 ||
                    a.reloc_kind > 15 || a.target_sec < 0 ||
                    a.target_sec > 7)
                    goto invalid;
                pending[top++] = a.value;
                pending[top++] = DAS_EXPR_BINARY_TAG |
                    ((das_word_t)prec<<31U) | ((das_word_t)op<<27U) |
                    ((das_word_t)(a.rel+1)<<25U) |
                    ((das_word_t)a.target_sec<<22U) |
                    ((das_word_t)a.reloc_kind<<18U) | a.symbol;
                st->p = p+width;
                break;
            }
            if (top == 0U) {
                st->p = p;
                return a;
            }
            if (*p != ')') goto invalid;
            --top;
            st->p = p+1;
            expr_unary_apply_v12(st,&a,desc);
            if (st->failed) return a;
        }
    }

invalid:
    expr_error(st,"malformed expression");
    return expr_abs(DAS_W(0));
}

static struct expr_value parse_expr_or(struct expr_state *st)
{
    unsigned int cap = expr_stack_bound_v12(st->p);
    das_word_t pending[cap];
    return expr_pending_v12(st, pending, cap);
}

#else
static struct expr_value parse_expr_binary(struct expr_state *st, int minprec)
{
    struct expr_value a;
    struct expr_value b;
    char *p;
    unsigned int count;
    int op;
    int prec;
    int width;

    a = parse_expr_unary(st);
    for (;;) {
        p = skipws(st->p);
        if (!expr_binary_op(p, &op, &prec, &width) || prec < minprec)
            return a;
        st->p = p + width;
        b = parse_expr_binary(st, prec + 1);
        if (op == EXPR_OP_ADD || op == EXPR_OP_SUB) {
            if (expr_addsub(st, &a, b, op == EXPR_OP_SUB) != 0)
                return a;
        } else {
            if (expr_require_abs(st, a, b) != 0)
                return a;
            if ((op == EXPR_OP_DIV || op == EXPR_OP_REM) &&
                b.value == DAS_W(0)) {
                expr_error(st, "division by zero in expression");
                return a;
            }
            if (op == EXPR_OP_MUL)
                a.value = das_mask36(a.value * b.value);
            else if (op == EXPR_OP_DIV || op == EXPR_OP_REM)
                a.value = expr_signed_div(a.value, b.value,
                    op == EXPR_OP_REM);
            else if (op == EXPR_OP_SHL || op == EXPR_OP_SHR) {
                count = b.value >= DAS_W(36) ? 36U : (unsigned int)b.value;
                if (op == EXPR_OP_SHL)
                    a.value = count >= 36U ? DAS_W(0) :
                        das_mask36(a.value << count);
                else
                    a.value = expr_shift_right(a.value, count);
            } else if (op == EXPR_OP_AND)
                a.value &= b.value;
            else if (op == EXPR_OP_XOR)
                a.value ^= b.value;
            else
                a.value |= b.value;
            a.rel = 0;
        }
    }
}

static struct expr_value parse_expr_or(struct expr_state *st)
{
    return parse_expr_binary(st, 1);
}
#endif
#endif /* native stage */
#else
static struct expr_value parse_expr_mul(struct expr_state *st)
{
    struct expr_value a, b;
    int op;

    a = parse_expr_unary(st);
    for (;;) {
        st->p = skipws(st->p);
        op = (unsigned char)*st->p;
        if (op != '*' && op != '/' && op != '%')
            return a;
        st->p++;
        b = parse_expr_unary(st);
        if (expr_require_abs(st, a, b) != 0)
            return a;
        if ((op == '/' || op == '%') && b.value == DAS_W(0)) {
            expr_error(st, "division by zero in expression");
            return a;
        }
        if (op == '*')
            a.value = das_mask36(a.value * b.value);
        else
            a.value = expr_signed_div(a.value, b.value, op == '%');
        a.rel = 0;
    }
}

static struct expr_value parse_expr_add(struct expr_state *st)
{
    struct expr_value a, b;
    int op;

    a = parse_expr_mul(st);
    for (;;) {
        st->p = skipws(st->p);
        op = (unsigned char)*st->p;
        if (op != '+' && op != '-')
            return a;
        st->p++;
        b = parse_expr_mul(st);
        if (op == '+') {
            if (expr_addsub(st, &a, b, 0) != 0)
                return a;
        } else {
            if (expr_addsub(st, &a, b, 1) != 0)
                return a;
        }
    }
}

static struct expr_value parse_expr_shift(struct expr_state *st)
{
    struct expr_value a, b;
    unsigned int count;
    int left;

    a = parse_expr_add(st);
    for (;;) {
        st->p = skipws(st->p);
        if (st->p[0] == '<' && st->p[1] == '<')
            left = 1;
        else if (st->p[0] == '>' && st->p[1] == '>')
            left = 0;
        else
            return a;
        st->p += 2;
        b = parse_expr_add(st);
        if (expr_require_abs(st, a, b) != 0)
            return a;
        count = b.value >= DAS_W(36) ? 36U : (unsigned int)b.value;
        if (left)
            a.value = count >= 36U ? DAS_W(0) : das_mask36(a.value << count);
        else
            a.value = expr_shift_right(a.value, count);
        a.rel = 0;
    }
}

static struct expr_value parse_expr_and(struct expr_state *st)
{
    struct expr_value a, b;

    a = parse_expr_shift(st);
    for (;;) {
        st->p = skipws(st->p);
        if (*st->p != '&')
            return a;
        st->p++;
        b = parse_expr_shift(st);
        if (expr_require_abs(st, a, b) != 0)
            return a;
        a.value &= b.value;
    }
}

static struct expr_value parse_expr_xor(struct expr_state *st)
{
    struct expr_value a, b;

    a = parse_expr_and(st);
    for (;;) {
        st->p = skipws(st->p);
        if (*st->p != '^')
            return a;
        st->p++;
        b = parse_expr_and(st);
        if (expr_require_abs(st, a, b) != 0)
            return a;
        a.value ^= b.value;
    }
}

static struct expr_value parse_expr_or(struct expr_state *st)
{
    struct expr_value a, b;

    a = parse_expr_xor(st);
    for (;;) {
        st->p = skipws(st->p);
        if (*st->p != '|')
            return a;
        st->p++;
        b = parse_expr_xor(st);
        if (expr_require_abs(st, a, b) != 0)
            return a;
        a.value |= b.value;
    }
}

#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static int eval_expr_radix(struct asmctx *c, const char *in, unsigned int dot,
                           int default_base, das_word_t *val, int *reloc)
{
#ifdef DAS_NATIVE_STAGE
    const char *end;
#else
    char buf[DAS_MAX_LINE];
#endif
    struct expr_state st;
    struct expr_value out;

    st.c = c;
    st.input = in;
#ifdef DAS_NATIVE_STAGE
    /* The staged parser only reads text. Its input is a bounded,
     * NUL-terminated source or a caller-owned expression slice.
     * Symbol lookup touches neither source nor decoded text. */
    st.p = skipws((char *)in);
    end = st.p + strlen(st.p);
    if (*st.p == '[') {
        while (end != st.p && isspace((unsigned char)end[-1]))
            --end;
        if (end != st.p && end[-1] == ']') {
            --end;
            st.p = skipws(st.p+1);
        } else
            end = st.p + strlen(st.p);
    }
#else
    strcopy(buf, in, sizeof(buf));
    strip_brackets(buf);
    st.p = skipws(buf);
#endif
    st.dot = dot;
    st.default_base = default_base;
    st.failed = 0;
    c->eval_packed_rh = 0;
#ifdef DAS_NATIVE_STAGE
    if (st.p == end) {
#else
    if (!*st.p) {
#endif
        c->eval_reloc_kind = 0;
        c->eval_target_sec = DAS_SEC_ABS;
        c->eval_symbol = 0U;
        c->eval_addend = DAS_W(0);
        *val = DAS_W(0);
        *reloc = DAS_RELOC_NONE;
        return 0;
    }
    out = parse_expr_or(&st);
    st.p = skipws(st.p);
#ifdef DAS_NATIVE_STAGE
    if (!st.failed && st.p != end)
#else
    if (!st.failed && *st.p != 0)
#endif
        expr_error(&st, "malformed expression");
    if (!st.failed && out.rel != 0 && out.rel != 1) {
        if (!c->eval_silent)
            fprintf(stderr, DAS_DIAG("das: bad relocation\n",
                    "das: unsupported relocation expression %s\n"), in);
        st.failed = 1;
    }
    if (st.failed)
        return -1;
    *val = das_mask36(out.value);
    *reloc = out.rel == 1 ? DAS_RELOC_ADDR18 : DAS_RELOC_NONE;
    if (out.rel == 1) {
        c->eval_reloc_kind = out.reloc_kind;
        c->eval_target_sec = out.target_sec;
        c->eval_symbol = out.symbol;
        c->eval_addend = out.value & DAS_WORD_MASK;
    } else {
        c->eval_reloc_kind = 0;
        c->eval_target_sec = DAS_SEC_ABS;
        c->eval_symbol = 0U;
        c->eval_addend = DAS_W(0);
    }
    return 0;
}

static int eval_expr(struct asmctx *c, const char *in, unsigned int dot,
                     das_word_t *val, int *reloc)
{
    return eval_expr_radix(c, in, dot, 10, val, reloc);
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int eval_expr_octal(struct asmctx *c, const char *in, unsigned int dot,
                           das_word_t *val, int *reloc)
{
    return eval_expr_radix(c, in, dot, 8, val, reloc);
}
#endif /* native stage */

/* Skip names and quoted spans before interpreting structural punctuation.
 * A slash is a delimiter only after a complete SIXBIT operator, not in
 * an arithmetic expression. Ordinary quoted text is copied verbatim. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static char *lexical_span_end(char *p)
{
    char *q, *r;

    if (*p == '\'' || *p == '"') {
        q = text_delimiter_end(p);
        return q ? q + 1 : p + strlen(p);
    }
    if (!isname((unsigned char)*p))
        return p;
    r = p;
    if (text_head_key(&r) == DAS_OP6('S','I','X','B','I','T') &&
        *r == '/') {
        q = text_delimiter_end(r);
        if (q)
            return q + 1;
    }
    q = p + 1;
    while (isname((unsigned char)*q))
        q++;
    return q;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 5
static char *lexical_comment_end(char *p, int text)
{
    char *end;

    if (text && *p) {
        end = text_delimiter_end(p);
        p = end ? end + 1 : p + strlen(p);
    }
    while (*p && *p != ';') {
        end = lexical_span_end(p);
        p = end != p ? end : p + 1;
    }
    return p;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_PHASE2_ONLY)
/* Macro and iterator templates may have an unexpanded label. Find
 * a leading label delimiter without interpreting its substitution
 * syntax, then recognize a complete direct text directive. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static const char *template_comment_end(const char *line)
{
    char *p, *q;
    das_word_t key;

    p = skipws((char *)line);
    q = p;
    while (*q && *q != ':' && *q != ';' &&
           !isspace((unsigned char)*q))
        q++;
    q = skipws(q);
    if (*q == ':')
        p = skipws(q + 1);
    q = p;
    key = text_head_key(&q);
    return lexical_comment_end(q,
        key == DAS_OP5('A','S','C','I','I') ||
        key == DAS_OP5('A','S','C','I','Z') ||
        key == DAS_OP6('S','I','X','B','I','T'));
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4 || DAS_NATIVE_STAGE == 5
static char *long_field_end(char *p)
{
    char *next;
    unsigned int paren;
    unsigned int bracket;

    paren = 0U;
    bracket = 0U;
    while (*p) {
        next = lexical_span_end(p);
        if (next != p) {
            p = next;
            continue;
        }
        if (*p == '(')
            paren++;
        else if (*p == ')') {
            if (paren == 0U)
                return 0;
            paren--;
        } else if (*p == '[')
            bracket++;
        else if (*p == ']') {
            if (bracket == 0U)
                return 0;
            bracket--;
        } else if (*p == ',' && paren == 0U && bracket == 0U)
            return p;
        p++;
    }
    if (paren != 0U || bracket != 0U)
        return 0;
    return p;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int split2(char *s, char **a, char **b)
{
    char *c;

    c = long_field_end(s);
    if (!c || !*c)
        return 0;
    *c++ = 0;
    *a = skipws(s);
    *b = skipws(c);
    rtrim(*a);
    rtrim(*b);
    return 1;
}
#endif /* native stage */

#endif
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int parse_index_suffix(char *s, int *xr)
{
    char *lp, *rp;
    const char *p;
    unsigned int value;

    rtrim(s);
    rp = strrchr(s, ')');
    if (!rp || rp[1] != 0)
        return 0;
    lp = strrchr(s, '(');
    if (!lp || lp > rp)
        return 0;
    p = lp + 1;
    if (!parse_octal_field(&p, &value, 017U) || p != rp)
        return 0;
    *lp = 0;
    rtrim(s);
    *xr = (int)value;
    return 1;
}
#endif /* native stage */

#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static char *matching_rbracket(char *s)
{
    char *p, *next;
    unsigned int depth;

    if (s == 0 || *s != '[')
        return 0;
    depth = 1U;
    for (p = s + 1; *p != 0; p++) {
        next = lexical_span_end(p);
        if (next != p) {
            p = next - 1;
            continue;
        }
        if (*p == '[')
            depth++;
        else if (*p == ']') {
            depth--;
            if (depth == 0U)
                return p;
        }
    }
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_PHASE1_ONLY)
static int parse_point_word(struct asmctx *, char *, unsigned int,
                            das_word_t *, int *);

/* A direct DXR stores a resolved image-relative RH18, not a DOBJ
 * section addend. Check explicit relocatable fields before masking.
 * Absolute numeric fields and legacy packed full words keep their
 * existing interpretation. Negative displacements use 18-bit wrap. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int direct_rh18_valid(struct asmctx *c, das_word_t value, int reloc)
{
    if (!c->object_mode && reloc && !DAS_ADDEND18_OK(value)) {
        fprintf(stderr, DAS_DIAG("das: DXR RH18 range\n",
            "das: direct DXR relocatable address out of range\n"));
        return 0;
    }
    return 1;
}

static int parse_ea(struct asmctx *c, char *s, unsigned int dot,
                    unsigned int *y, int *ind, int *xr, int *reloc)
{
    das_word_t v;

    c->eval_packed_rh = 0;
    *ind = 0;
    *xr = 0;
    *reloc = 0;
    s = skipws(s);
    while (*s == '@') {
        *ind = 1;
        s = skipws(s + 1);
    }
    if (*s == '[') {
        char *rb;
        char *suffix;
        unsigned int litoff, len;
        char canon[DAS_MAX_LINE];
        int clen;

        rb = matching_rbracket(s);
        if (!rb)
            return -1;
        suffix = skipws(rb + 1);
        if (*suffix && (!parse_index_suffix(suffix, xr) || *suffix))
            return -1;
        len = (unsigned int)char_distance(s + 1, rb);
        if (len >= DAS_MAX_LINE || len == 0U)
            return -1;
        clen = literal_canonicalize(c, s + 1, len, canon, sizeof(canon));
        if ((clen < 0 || !lit_find_text(c, canon, (unsigned int)clen, &litoff))
            && !lit_find_text(c, s + 1, len, &litoff))
            return -1;
        *y = text_total(c) - c->lit_store.image_words + litoff;
        *reloc = DAS_RELOC_ADDR18;
        if (c->object_mode) {
            c->eval_reloc_kind = DAS_OBJ_RELOC_LOCAL_RH18;
            c->eval_target_sec = DAS_SEC_TEXT;
            c->eval_symbol = 0U;
            c->eval_addend = (das_word_t)*y;
        }
        return 0;
    }
    /* Legacy POINT-as-EA spelling: validate all pointer fields, then
     * use its address fields, not its position and size. */
    if (pref_i(s, "POINT", 5) && isspace((unsigned char)s[5])) {
        if (parse_point_word(c, skipws(s + 5), dot, &v, reloc))
            return -1;
        *ind |= (int)((v >> 22) & DAS_W(1));
        *xr = (int)((v >> 18) & DAS_W(017));
        *y = DAS_MASK18(v);
        return 0;
    }
    (void)parse_index_suffix(s, xr);
    if (!*s) {
        *y = 0;
        return 0;
    }
    if (eval_expr_octal(c, s, dot, &v, reloc) != 0 ||
        !direct_rh18_valid(c, v, *reloc))
        return -1;
    *y = DAS_MASK18(v);
    return 0;
}
#endif /* native stage */

#endif

/* A parenthesis after a complete field introduces a new BYTE width;
 * after an operator it belongs to the field's arithmetic expression.
 * Whitespace separates fields only outside expressions. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3
static int byte_expr_operator(int c)
{
    return c != 0 && strchr("+-*/%&|^~!<>", c) != NULL;
}

static char *byte_field_end(char *p)
{
    char *q = p;
    int prev = 0, depth = 0;

    while (*q) {
        if (*q == '(') {
            if (!depth && !byte_expr_operator(prev)) break;
            ++depth;
        } else if (*q == ')' && depth) {
            --depth;
        } else if (!depth && *q == ',') {
            break;
        } else if (isspace((unsigned char)*q)) {
            char *n = skipws(q);
            if (!depth && !byte_expr_operator(*n)
              && !byte_expr_operator(prev)) break;
            q = n;
            continue;
        }
        prev = (unsigned char)*q++;
    }
    return q;
}
static char *long_values(char *p)
{
    /* The statement parser has already consumed LONG. */
    p = skipws(p);
    return p;
}

static int long_word_count(char *arg)
{
    char *p;
    char *end;
    int words;

    p = long_values(arg);
    if (*p == 0)
        return -1;
    words = 0;
    for (;;) {
        end = long_field_end(p);
        if (end == 0)
            return -1;
        words++;
        if (*end == 0)
            return words;
        p = end + 1;
    }
}
#endif /* native stage */

static int eval_abs_u(struct asmctx *c, char *arg, unsigned int dot,
                      das_word_t limit, unsigned int *value);

/* Parse the parenthesized width used by the first and later BYTE
 * fields.  Both use exactly the same absolute 1..36-bit rule and must
 * restore the closing delimiter even when evaluation fails. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3
static int byte_paren_size(struct asmctx *c, char *p, unsigned int dot,
                           char **next, int *size)
{
    char *end;
    char save;
    unsigned int value, depth = 1U;

    end = p + 1;
    while (*end) {
        if (*end == '(')
            depth++;
        else if (*end == ')' && --depth == 0U)
            break;
        end++;
    }
    if (!*end)
        return -1;
    save = *end;
    *end = 0;
    if (eval_abs_u(c, p + 1, dot, DAS_W(36), &value) != 0 ||
        value == 0U) {
        *end = save;
        return -1;
    }
    *end = save;
    *size = (int)value;
    *next = skipws(end + 1);
    return **next ? 0 : -1;
}

static int byte_begin(struct asmctx *c, char *p, unsigned int dot,
                      char **next, int *size)
{
    char *end;
    char save;
    unsigned int value;

    /* The statement parser has already consumed BYTE; p begins with
     * either its absolute width or the MACRO-10 parenthesized width. */
    p = skipws(p);
    /* MACRO-10 permits BYTE (9)0,(9)1: the first field starts with
     * a parenthesized bit size immediately followed by its value.
     * The existing DAS form BYTE 9,0 remains supported below.
     * In both forms the size is a positive absolute width <= 36.
     * Parse the first size here because byte_size_prefix() only
     * handles additional fields after byte_begin() has succeeded.
     */
    if (*p == '(')
        return byte_paren_size(c, p, dot, next, size);
    end = p;
    while (*end != 0 && *end != ',' && !isspace((unsigned char)*end))
        end++;
    if (end == p)
        return -1;
    save = *end;
    *end = 0;
    if (eval_abs_u(c, p, dot, DAS_W(36), &value) != 0 || value == 0U) {
        *end = save;
        return -1;
    }
    *end = save;
    *size = (int)value;
    *next = skipws(end);
    return **next ? 0 : -1;
}
#endif /* native stage */

/* Both passes accept one comma or whitespace between fields.
 * A missing value (including a trailing width) is not zero padding. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3
static int byte_size_prefix(struct asmctx *c, char **next, unsigned int dot,
                            int *size)
{
    char *p;

    p = skipws(*next);
    if (*p == ',')
        p = skipws(p + 1);
    if (!*p || *p == ',')
        return -1;
    if (*p != '(') {
        *next = p;
        return 0;
    }
    return byte_paren_size(c, p, dot, next, size);
}

static int byte_word_count(struct asmctx *c, char *arg, unsigned int dot)
{
    char *p, *e;
    int size, used = 0, words = 0;
    if (byte_begin(c, arg, dot, &p, &size) != 0) return -1;
    while (*skipws(p)) {
        if (byte_size_prefix(c, &p, dot + (unsigned int)words, &size) != 0) return -1;
        e = byte_field_end(p);
        if (e == p) return -1;
        if (used + size > 36) { words++; used = 0; }
        used += size;
        if (used == 36) { words++; used = 0; }
        p = e;
    }
    if (used) words++;
    return words;
}
static int delimited_text_len(char *p, int *len) {
    char *a, *b;
    p = skipws(p);
    if (!*p) return -1;
    a = p + 1;
    b = text_delimiter_end(p);
    if (!b || *skipws(b + 1)) return -1;
    *len = (int)char_distance(a, b);
    return 0;
}
#endif /* native stage */
/* The parsed operand starts after the directive mnemonic.  Count the
 * identical delimiter grammar for ASCII, ASCIZ and SIXBIT once, without
 * repeating the token classifier's keyword recognition.  Division by
 * each fixed packing width keeps the native KCC implementation small. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3
static int text_word_count(char *p, int sixbit, int zterm) {
    int len;
    if (delimited_text_len(p, &len) != 0) return -1;
    if (zterm) len++;
    if (len <= 0) return 1;
    return sixbit ? (len + 5) / 6 : (len + 4) / 5;
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int eval_abs_u(struct asmctx *c, char *arg, unsigned int dot,
                      das_word_t limit, unsigned int *value)
{
    das_word_t v;
    int reloc;

    if (eval_expr(c, skipws(arg), dot, &v, &reloc) != 0 || reloc || v > limit)
        return -1;
    *value = (unsigned int)v;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3
static int align_word_padding(struct asmctx *c, char *arg, unsigned int dot,
                              unsigned int loc, unsigned int *padding)
{
    unsigned int power;
    unsigned int align_words;

    if (eval_abs_u(c, arg, dot, DAS_W(19), &power) != 0)
        return -1;
    if (power <= 2UL) {
        *padding = 0U;
        return 0;
    }
    align_words = 1U << ((unsigned int)power - 2U);
    *padding = (0U - loc) & (align_words - 1U);
    return 0;
}
static int org_word_target(struct asmctx *c, char *arg, unsigned int dot,
                           unsigned int loc, unsigned int *target)
{
    das_word_t value;
    int reloc;

    if (eval_expr(c, skipws(arg), dot, &value, &reloc) != 0)
        return -1;
    if (reloc || value > (das_word_t)DAS_HALF_MASK)
        return -1;
    *target = (unsigned int)value;
    if (*target < loc)
        return -1;
    return 0;
}

static int parsed_word_count(struct asmctx *c, struct das_parsed_line *line,
                             unsigned int dot)
{
    switch (line->token) {
    case DAS_TOK_TEXT:
    case DAS_TOK_DATA:
    case DAS_TOK_BSS:
    case DAS_TOK_PSECT:
    case DAS_TOK_DIRECTIVE:
#ifndef DAS_NATIVE
    case DAS_TOK_ABI:
#endif
    case DAS_TOK_NO_WORDS:
    case DAS_TOK_ENTRY:
    case DAS_TOK_GLOBAL:
    case DAS_TOK_EXTERN:
    case DAS_TOK_ERROR:
    case DAS_TOK_WARNING:
    case DAS_TOK_RADIX:
    case DAS_TOK_EQU:
    case DAS_TOK_SET:
    case DAS_TOK_ALIGN:
    case DAS_TOK_ORG:
        return 0;
    case DAS_TOK_BLOCK:
        {
            das_word_t value;
            int reloc;

            if (eval_expr_octal(c, line->rest, dot, &value, &reloc) != 0 ||
                reloc != 0 || value > DAS_HALF_MASK)
                return -1;
            return (int)value;
        }
    case DAS_TOK_SPACE:
        {
            unsigned int units;

            if (eval_abs_u(c, line->rest, dot,
                    (das_word_t)DAS_HALF_MASK * DAS_W(4), &units) != 0)
                return -1;
            return (int)((units + 3U) >> 2);
        }
    case DAS_TOK_COMM:
    case DAS_TOK_LCOMM:
        return 0;
    case DAS_TOK_BYTE:
        return byte_word_count(c, line->rest, dot);
    case DAS_TOK_ASCII:
        return text_word_count(line->rest, 0, 0);
    case DAS_TOK_ASCIZ:
        return text_word_count(line->rest, 0, 1);
    case DAS_TOK_SIXBIT:
        return text_word_count(line->rest, 1, 0);
    case DAS_TOK_LONG:
        return long_word_count(line->rest);
    case DAS_TOK_WORD:
    case DAS_TOK_EXP:
    case DAS_TOK_POINT:
    case DAS_TOK_GIW:
    case DAS_TOK_OWGBP:
    case DAS_TOK_OTHER:
        return 1;
    }
    return 1;
}
#endif /* native stage */
#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static void scan_literals(struct asmctx *c, struct das_parsed_line *parsed)
{
    char *q, *r;

    /* Text directives cannot reference literal-pool entries. */
    if (parsed->token >= DAS_TOK_ASCII && parsed->token <= DAS_TOK_SIXBIT)
        return;
    q = parsed->stmt;
    while (*q) {
        r = lexical_span_end(q);
        if (r != q) {
            q = r;
            continue;
        }
        if (*q == '[') {
            r = matching_rbracket(q);
            if (!r)
                return;
            add_lit_text(c, q + 1, char_distance(q + 1, r));
        }
        /* Continue inside real literals to record nested entries. */
        q++;
    }
}
#endif /* native stage */

#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3
static int psect_to_sec(char *q, int cursec) {
    q = skipws(q);
    if (*q == '"') q++;
    if (*q == '.') q++;
    if (pref_i(q,"TEXT",4) || pref_i(q,"CODE",4)) return DAS_SEC_TEXT;
    if (pref_i(q,"DATA",4) || pref_i(q,"RODATA",6) || pref_i(q,"CONST",5)) return DAS_SEC_DATA;
    if (pref_i(q,"BSS",3)) return DAS_SEC_BSS;
    return cursec;
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 5
static int parse_line_head(struct asmctx *c, char *line,
                           struct das_parsed_line *parsed)
{
    char *p;
    char *colon;
    char *q;
    size_t n;
#ifdef DAS_NATIVE_STAGE
    char *key;
    unsigned int ch;
#else
    unsigned int i;
#endif

    parsed->label = 0;
    parsed->label_len = 0U;
    parsed->stmt = 0;
    parsed->rest = 0;
    parsed->key[0] = 0;
    parsed->token = DAS_TOK_OTHER;
#if DAS_ENABLE_OPTIMIZER
    parsed->mnemonic = 0;
    parsed->operand_ac = 0U;
    parsed->operand_reg = 0U;
    parsed->operand_integer = 0;
    parsed->operand = 0;
    parsed->has_operand_ac = 0;
    parsed->operand_is_reg = 0;
    parsed->operand_is_integer = 0;
    parsed->operand_integer_negative = 0;
#endif
    parsed->was_pseudo = 0;
    p = skipws(line);
    if (*p == 0 || *p == ';')
        return 0;
    colon = p;
#ifdef DAS_NATIVE_STAGE
    /* Count name bytes while scanning them. Whitespace before the
     * colon is not part of the name; skip it only after the count. */
    n=0U;
    while (isname((unsigned char)*colon)) {
        ++colon;
        ++n;
    }
    colon=skipws(colon);
    if (*colon==':') {
#else
    while (isname((unsigned char)*colon))
        colon++;
    colon = skipws(colon);
    if (*colon == ':') {
        n = char_distance(p, colon);
        while (n != 0U && isspace((unsigned char)p[n - 1U]))
            n--;
#endif
        parsed->label = p;
        parsed->label_len = n;
        p = skipws(colon + 1);
        if (*p == 0 || *p == ';')
            return 1;
    }
    parsed->stmt = p;
    q = p;
    if (*q == '.') {
        parsed->was_pseudo = 1;
        q++;
    }
#ifdef DAS_NATIVE_STAGE
    key = parsed->key;
    for (n=0U; n<DAS_MAX_NAME; ++n) {
        ch=(unsigned char)*q;
        if (!ch || ch==';' || isspace(ch)) break;
        *key++=(char)ch;
        ++q;
    }
    *key=0;
    parsed->rest=skipws(q);
#else
    i = 0U;
    while (q[i] != 0 && q[i] != ';' && !isspace((unsigned char)q[i]) &&
           i < DAS_MAX_NAME) {
        parsed->key[i] = q[i];
        i++;
    }
    parsed->key[i] = 0;
    parsed->rest = skipws(q + i);
#endif
    parsed->token = classify_token(c, parsed->key);
    *lexical_comment_end(parsed->rest,
        parsed->token >= DAS_TOK_ASCII && parsed->token <= DAS_TOK_SIXBIT) = 0;
    rtrim(p);
    /* The original rest pointer may have pointed into trimmed space. */
#ifdef DAS_NATIVE_STAGE
    parsed->rest = skipws(q);
#else
    parsed->rest = skipws(p + i + parsed->was_pseudo);
#endif

#if DAS_ENABLE_OPTIMIZER
    if (parsed->token == DAS_TOK_OTHER) {
        const char *op;

        parsed->mnemonic = sixbit_mn(parsed->key);
        op = parsed->rest;
        if (parse_octal_field(&op, &parsed->operand_ac, 017U) && *op == ',') {
            const char *rhs;

            parsed->has_operand_ac = 1;
            parsed->operand = skipws((char *)op + 1);
            rhs = parsed->operand;
            if (parse_octal_field(&rhs, &parsed->operand_reg, 017U) && *rhs == 0)
                parsed->operand_is_reg = 1;
            {
                char *ip;
                das_word_t iv;

                ip = parsed->operand;
                parsed->operand_integer_negative = *ip == '-';
                if (*ip == '-' || *ip == '+')
                    ip++;
                if (parse_expr_integer(&ip, &iv) == 0 && *skipws(ip) == 0) {
                    parsed->operand_is_integer = 1;
                    parsed->operand_integer = iv;
                }
            }
        }
    }
#endif
#ifndef DAS_NATIVE_STAGE
    c->parser_classifications++;
#endif
    return 1;
}
#endif /* native stage */
#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int cond_active(const struct das_cond_state *cond)
{
    das_word_t bit;

    if (cond->depth == 0U)
        return 1;
    bit = DAS_W(1) << (cond->depth - 1U);
    return (cond->active_bits & bit) != 0;
}

static int conditional_symbol_arg(char *rest, char *name, size_t namesz)
{
    char *p;
    size_t n;

    p = skipws(rest);
    if (!isname0((unsigned char)*p))
        return -1;
    n = 0U;
    while (isname((unsigned char)*p)) {
        if (n + 1U >= namesz)
            return -1;
        name[n++] = *p++;
    }
    name[n] = 0;
    return *skipws(p) == 0 ? 0 : -1;
}

static int conditional_line(struct asmctx *c, char *line,
                            struct das_cond_state *cond,
                            unsigned int dot, int *handled)
{
    enum {
        COND_IF = 1, COND_IFDEF, COND_IFNDEF, COND_ELSE, COND_ENDIF
    };
    struct das_parsed_line parsed;
    das_word_t bit;
    das_word_t value;
    char name[DAS_MAX_NAME + 1];
    int parent_active;
    int reloc;
    int kind;

    *handled = 0;
    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0)
        return 0;
    /* Decode the pseudo-op once; the remaining conditional state machine
     * needs only the selected kind, not repeated string comparisons. */
    if (streqi(parsed.key, "IF"))
        kind = COND_IF;
    else if (streqi(parsed.key, "IFDEF"))
        kind = COND_IFDEF;
    else if (streqi(parsed.key, "IFNDEF"))
        kind = COND_IFNDEF;
    else if (streqi(parsed.key, "ELSE"))
        kind = COND_ELSE;
    else if (streqi(parsed.key, "ENDIF"))
        kind = COND_ENDIF;
    else
        return 0;
    *handled = 1;
    if (parsed.label != 0) {
        fprintf(stderr, DAS_DIAG("das: bad conditional\n",
            "das: conditional directive cannot define a label: %s\n"),
            parsed.stmt);
        goto fail;
    }
    if (kind <= COND_IFNDEF) {
        if (cond->depth >= DAS_MAX_COND_DEPTH || *skipws(parsed.rest) == 0) {
            fprintf(stderr, DAS_DIAG("das: bad if\n",
                "das: malformed or too-deep .if directive: %s\n"),
                parsed.stmt);
            goto fail;
        }
        parent_active = cond_active(cond);
        bit = DAS_W(1) << cond->depth;
        cond->active_bits &= ~bit;
        cond->else_bits &= ~bit;
        if (kind == COND_IF) {
            if (parent_active) {
                if (eval_expr(c, parsed.rest, dot, &value, &reloc) != 0 || reloc) {
                    fprintf(stderr, DAS_DIAG("das: bad if expr\n",
                        "das: .if requires an absolute expression: %s\n"),
                        parsed.stmt);
                    goto fail;
                }
                if (value != DAS_W(0))
                    cond->active_bits |= bit;
            }
        } else {
            if (conditional_symbol_arg(parsed.rest, name, sizeof(name)) != 0) {
                fprintf(stderr, DAS_DIAG("das: bad ifdef\n",
                    "das: malformed .%s directive: %s\n"),
                    kind == COND_IFDEF ? "ifdef" : "ifndef",
                    parsed.stmt);
                goto fail;
            }
            if (parent_active) {
                int visible;

                visible = symbol_visible_here(c, name);
                if (kind == COND_IFNDEF)
                    visible = !visible;
                if (visible)
                    cond->active_bits |= bit;
            }
        }
        cond->depth++;
        return 0;
    }
    if (*skipws(parsed.rest) != 0 || cond->depth == 0U) {
        fprintf(stderr, DAS_DIAG("das: bad conditional\n",
            "das: unmatched or malformed .%s directive\n"), parsed.key);
        goto fail;
    }
    bit = DAS_W(1) << (cond->depth - 1U);
    if (kind == COND_ELSE) {
        if ((cond->else_bits & bit) != 0) {
            fprintf(stderr, DAS_DIAG("das: duplicate else\n",
                "das: duplicate .else directive\n"));
            goto fail;
        }
        cond->else_bits |= bit;
        if (cond->depth == 1U)
            parent_active = 1;
        else
            parent_active = (cond->active_bits &
                (DAS_W(1) << (cond->depth - 2U))) != 0;
        if (parent_active)
            cond->active_bits ^= bit;
        else
            cond->active_bits &= ~bit;
        return 0;
    }
    cond->depth--;
    cond->active_bits &= ~bit;
    cond->else_bits &= ~bit;
    return 0;

fail:
    return 1;
}
#endif /* native stage */
#endif

#if DAS_ENABLE_OPTIMIZER
static void opt_reset(struct asmctx *c)
{
    unsigned int i;

    c->opt_window_len = 0U;
    c->opt_prev_move = 0U;
    c->opt_prev_zero = 0U;
    c->opt_prev_immediate = 0U;
    c->opt_prev_movei_any = 0U;
    c->opt_prev_deadwrite = 0U;
    c->opt_prev_forward_move = 0U;
    c->opt_pending_push = 0U;
    c->opt_pending_push_kind = 0U;
    c->opt_prev_mem = 0U;
    c->opt_prev_store = 0U;
    c->opt_prev_lshr = 0U;
    for (i = 0U; i < 16U; i++)
        c->opt_value[i] = i;
}
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int parse_octal_field(const char **pp, unsigned int *ac, unsigned int limit)
{
    const char *p;
    unsigned int v;
    int any;

    p = *pp;
    while (*p != 0 && isspace((unsigned char)*p))
        p++;
    v = 0U;
    any = 0;
    while (*p >= '0' && *p <= '7') {
        any = 1;
        v = (v << 3) + (unsigned int)(*p - '0');
        if (v > limit)
            return 0;
        p++;
    }
    if (!any)
        return 0;
    while (*p != 0 && isspace((unsigned char)*p))
        p++;
    *pp = p;
    *ac = v;
    return 1;
}
#endif /* native stage */

#if DAS_ENABLE_OPTIMIZER
static int opt_reg_pair(struct das_parsed_line *parsed, das_word_t *mn,
                        unsigned int *dst, unsigned int *src)
{
    if (parsed->token != DAS_TOK_OTHER || !parsed->has_operand_ac ||
        !parsed->operand_is_reg)
        return 0;
    *dst = parsed->operand_ac;
    *src = parsed->operand_reg;
    *mn = parsed->mnemonic;
    return 1;
}

static int opt_ac_integer(struct das_parsed_line *parsed, das_word_t *mn,
                          unsigned int *ac, das_word_t *value)
{
    if (parsed->token != DAS_TOK_OTHER || !parsed->has_operand_ac ||
        !parsed->operand_is_integer)
        return 0;
    *ac = parsed->operand_ac;
    /* Immediate instructions consume the encoded Y field, not the
     * source magnitude.  Apply the unary sign and the same 18-bit mask
     * as parse_ea.  Signed shift-count consumers use the separate
     * opt_ac_signed_integer interface. */
    *value = DAS_MASK18(parsed->operand_integer_negative
        ? DAS_W(0) - parsed->operand_integer : parsed->operand_integer);
    *mn = parsed->mnemonic;
    return 1;
}

static int opt_ac_signed_integer(struct das_parsed_line *parsed,
                                 das_word_t *mn, unsigned int *ac,
                                 int *negative, das_word_t *value)
{
    if (parsed->token != DAS_TOK_OTHER || !parsed->has_operand_ac ||
        !parsed->operand_is_integer)
        return 0;
    *ac = parsed->operand_ac;
    *negative = parsed->operand_integer_negative;
    *value = parsed->operand_integer;
    *mn = parsed->mnemonic;
    return 1;
}

static int opt_direct_move(struct das_parsed_line *parsed,
                           unsigned int *dst, unsigned int *src)
{
    das_word_t mn;

    return opt_reg_pair(parsed, &mn, dst, src) &&
        mn == DAS_OP4('M','O','V','E');
}

static int opt_any_movei(struct das_parsed_line *parsed,
                         unsigned int *dst)
{

    if (parsed->token != DAS_TOK_OTHER || parsed->mnemonic != DAS_OP5('M','O','V','E','I'))
        return 0;
    if (!parsed->has_operand_ac)
        return 0;
    *dst = parsed->operand_ac;
    return *parsed->operand != 0;
}

static int opt_direct_movei(struct das_parsed_line *parsed,
                            unsigned int *dst, unsigned int *value)
{
    das_word_t mn;
    das_word_t v;

    if (!opt_ac_integer(parsed, &mn, dst, &v) ||
        mn != DAS_OP5('M','O','V','E','I') || v > DAS_HALF_MASK)
        return 0;
    *value = (unsigned int)v;
    return 1;
}

static int opt_direct_setz(struct das_parsed_line *parsed,
                           unsigned int *dst)
{
    if (parsed->token != DAS_TOK_OTHER ||
        parsed->mnemonic != DAS_OP4('S','E','T','Z') ||
        !parsed->has_operand_ac || parsed->operand == 0 ||
        *parsed->operand != 0)
        return 0;
    *dst = parsed->operand_ac;
    return 1;
}

#define DAS_OPT_FOLD_NONE 0
#define DAS_OPT_FOLD_HLRZ 1
#define DAS_OPT_FOLD_HRLZ 2
#define DAS_OPT_FOLD_HRRZ 3

static int opt_halfword_fold(struct asmctx *c,
                             struct das_parsed_line *parsed)
{
    das_word_t v;
    das_word_t m;
    unsigned int ac;
    int negative;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_move ||
        !opt_ac_signed_integer(parsed, &m, &ac, &negative, &v) ||
        ac != c->opt_prev_move_ac)
        return DAS_OPT_FOLD_NONE;
    if (m == DAS_OP4('A','N','D','I')) {
        if (negative || v != DAS_W(0777777))
            return DAS_OPT_FOLD_NONE;
        return DAS_OPT_FOLD_HRRZ;
    }
    if (m != DAS_OP3('L','S','H') || v != DAS_W(022))
        return DAS_OPT_FOLD_NONE;
    return negative ? DAS_OPT_FOLD_HLRZ : DAS_OPT_FOLD_HRLZ;
}

static int opt_operand_uses_dot(const char *s)
{
    const char *p;

    for (p = s; *p != 0; p++) {
        int prev_name;
        int next_name;

        if (*p != '.')
            continue;
        prev_name = p != s &&
            (isalnum((unsigned char)p[-1]) || p[-1] == '_' || p[-1] == '$' ||
             p[-1] == '.');
        next_name = isalnum((unsigned char)p[1]) || p[1] == '_' ||
            p[1] == '$' || p[1] == '.';
        if (!prev_name && !next_name)
            return 1;
    }
    return 0;
}

/*
 * Removing a repeated memory operation is safe only when reevaluating the
 * operand cannot change the effective address.  In particular, indirect
 * addressing may auto-index and indexed addressing may depend on an AC that
 * the first instruction changes.  Literal operands also have assembler-side
 * allocation semantics.  Keep this peephole deliberately to plain direct
 * addresses and expressions.
 */
static int opt_mem_ea_is_direct(const char *s)
{
    const char *p;

    if (opt_operand_uses_dot(s))
        return 0;
    for (p = s; *p != 0; p++) {
        if (*p == '@' || *p == '(' || *p == ')' ||
            *p == '[' || *p == ']')
            return 0;
    }
    return 1;
}

static int opt_copy_mem_ea(struct das_parsed_line *parsed,
                           unsigned int *kind, unsigned int *ac,
                           char *buf, size_t cap)
{
    const char *q;
    const char *end;
    size_t n;

    if (parsed->token != DAS_TOK_OTHER)
        return 0;
    {
        das_word_t m;

        m = parsed->mnemonic;
        if (m == DAS_OP4('M','O','V','E'))
            *kind = 1U;
        else if (m == DAS_OP5('M','O','V','E','M'))
            *kind = 2U;
        else
            return 0;
    }
    if (!parsed->has_operand_ac)
        return 0;
    *ac = parsed->operand_ac;
    q = parsed->operand;
    if (*q == 0 || !opt_mem_ea_is_direct(q))
        return 0;
    end = q + strlen(q);
    while (end != q && isspace((unsigned char)end[-1]))
        end--;
    n = (size_t)(end - q);
    if (n == 0U || n >= cap)
        return 0;
    memcpy(buf, q, n);
    buf[n] = 0;
    return 1;
}

static int opt_redundant_mem_pair(struct asmctx *c,
                                  struct das_parsed_line *parsed)
{
    const char *q;
    const char *end;

    if (!das_optimize || parsed->label != 0 ||
        (c->opt_prev_mem != 1U && c->opt_prev_mem != 2U) ||
        parsed->token != DAS_TOK_OTHER)
        return 0;
    /*
     * Identical accesses are redundant.  There is one deliberately
     * asymmetric cross-kind case: existing store forwarding turns
     *
     *     MOVEM A,EA
     *     MOVE  A,EA
     *
     * into MOVEM A,EA / MOVE A,A.  The second word is then a non-faulting
     * architectural no-op, so remove it in both passes.  Different-AC
     * store/reloads are not removable because they must still copy A.
     */
    if (c->opt_prev_mem == 1U) {
        if (parsed->mnemonic != DAS_OP4('M','O','V','E'))
            return 0;
    } else if (parsed->mnemonic != DAS_OP5('M','O','V','E','M') &&
               parsed->mnemonic != DAS_OP4('M','O','V','E')) {
        return 0;
    }
    if (!parsed->has_operand_ac || parsed->operand_ac != c->opt_prev_mem_ac)
        return 0;
    q = parsed->operand;
    if (*q == 0 || !opt_mem_ea_is_direct(q))
        return 0;
    end = q + strlen(q);
    while (end != q && isspace((unsigned char)end[-1]))
        end--;
    *(char *)end = 0;
    return strcmp(q, c->opt_prev_mem_ea) == 0;
}

#define DAS_OPT_MEM_JRST_TARGET 3U
#define DAS_OPT_MEM_JUMP_TARGET 4U
#define DAS_OPT_MEM_JUMP_JRST 5U
#define DAS_OPT_BRANCH_TARGET2 (DAS_MAX_NAME + 1U)

static int opt_direct_jump_symbol(struct das_parsed_line *parsed,
                                  char *buf, size_t cap,
                                  unsigned int *opcode, unsigned int *ac)
{
    const char *q;
    const char *p;
    size_t n;
    int op;

    if (parsed->label != 0 || parsed->token != DAS_TOK_OTHER ||
        !parsed->has_operand_ac || parsed->operand == 0)
        return 0;
    op = lookup_op_mn(parsed->mnemonic, 0);
    if (op < 0321 || op > 0327 || op == 0324)
        return 0;
    q = skipws(parsed->operand);
    if (!isname0((unsigned char)*q))
        return 0;
    p = q + 1;
    while (isname((unsigned char)*p))
        p++;
    if (*skipws((char *)p) != 0)
        return 0;
    n = (size_t)(p - q);
    if (n == 0U || n >= cap)
        return 0;
    memcpy(buf, q, n);
    buf[n] = 0;
    *opcode = (unsigned int)op;
    *ac = parsed->operand_ac;
    return 1;
}

static int opt_direct_jrst_symbol(struct das_parsed_line *parsed,
                                  char *buf, size_t cap)
{
    const char *q;
    const char *p;
    size_t n;

    if (parsed->label != 0 || parsed->token != DAS_TOK_OTHER ||
        parsed->mnemonic != DAS_OP4('J','R','S','T'))
        return 0;
    q = skipws(parsed->rest);
    if (!isname0((unsigned char)*q))
        return 0;
    p = q + 1;
    while (isname((unsigned char)*p))
        p++;
    if (*skipws((char *)p) != 0)
        return 0;
    n = (size_t)(p - q);
    if (n == 0U || n >= cap)
        return 0;
    memcpy(buf, q, n);
    buf[n] = 0;
    return 1;
}

static int opt_label_is(struct das_parsed_line *parsed, const char *target)
{
    char name[DAS_MAX_NAME + 1];
    size_t n;

    if (parsed->label == 0)
        return 0;
    n = parsed->label_len;
    if (n == 0U || n > DAS_MAX_NAME)
        return 0;
    memcpy(name, parsed->label, n);
    name[n] = 0;
    return streqi(name, target);
}

static int opt_jrst_next_label(struct asmctx *c,
                               struct das_parsed_line *parsed)
{
    return das_optimize && c->opt_prev_mem == DAS_OPT_MEM_JRST_TARGET &&
        opt_label_is(parsed, c->opt_prev_mem_ea);
}

static int opt_jump_jrst_next_label(struct asmctx *c,
                                    struct das_parsed_line *parsed)
{
    return das_optimize && c->opt_prev_mem == DAS_OPT_MEM_JUMP_JRST &&
        opt_label_is(parsed, c->opt_prev_mem_ea);
}

static int opt_jump_jrst_transition(struct asmctx *c,
                                    struct das_parsed_line *parsed)
{
    char *target2;
    size_t cap;

    if (!das_optimize || c->opt_prev_mem != DAS_OPT_MEM_JUMP_TARGET)
        return 0;
    target2 = c->opt_prev_mem_ea + DAS_OPT_BRANCH_TARGET2;
    cap = sizeof(c->opt_prev_mem_ea) - DAS_OPT_BRANCH_TARGET2;
    if (!opt_direct_jrst_symbol(parsed, target2, cap))
        return 0;
    opt_reset(c);
    c->opt_prev_mem = DAS_OPT_MEM_JUMP_JRST;
    return 1;
}

static int opt_instruction_overwrites_ac(struct das_parsed_line *parsed,
                                         unsigned int target)
{
    unsigned int dst;
    unsigned int src;
    unsigned int value;

    if (parsed->label != 0 || parsed->token != DAS_TOK_OTHER)
        return 0;
    if (opt_direct_movei(parsed, &dst, &value))
        return dst == target;
    if (opt_direct_move(parsed, &dst, &src))
        return dst == target && src != dst;
    return 0;
}

#if !defined(DAS_NATIVE_PHASE2_ONLY)
static int opt_indexed_xct_symbol(struct das_parsed_line *parsed,
                                  char *name, size_t namesz)
{
    const char *q;
    const char *p;
    const char *scan;
    size_t n;

    if (parsed->token != DAS_TOK_OTHER ||
        parsed->mnemonic != DAS_OP3('X','C','T'))
        return 0;
    q = skipws(parsed->rest);
    if (*q == '@')
        q = skipws((char *)q + 1);
    if (!isname0((unsigned char)*q))
        return 0;
    p = q + 1;
    while (isname((unsigned char)*p))
        p++;
    /* An index register makes individual words reachable.  Be conservative
     * about the expression between the leading symbol and the index. */
    scan = p;
    while (*scan != 0 && *scan != '(')
        scan++;
    if (*scan != '(')
        return 0;
    n = (size_t)(p - q);
    if (n == 0U || n >= namesz)
        return 0;
    memcpy(name, q, n);
    name[n] = 0;
    return 1;
}
#endif

static int opt_label_is_indexed_xct_target(struct asmctx *c,
                                           struct das_parsed_line *parsed)
{
    char name[DAS_MAX_NAME + 1];
    size_t n;

    if (parsed->label == 0)
        return 0;
    n = parsed->label_len;
    if (n > DAS_MAX_NAME)
        return 0;
    memcpy(name, parsed->label, n);
    name[n] = 0;
    return find_indexed_xct_marker(c, name);
}

static int opt_instruction_may_skip(struct das_parsed_line *parsed)
{
#if defined(DAS_NATIVE_PHASE1_ONLY)
    int index;
#else
    int op;
#endif

    if (!das_optimize || parsed->token != DAS_TOK_OTHER)
        return 0;
    if (parsed->mnemonic == DAS_OP3('X','C','T'))
        return 1;
#if defined(DAS_NATIVE_PHASE1_ONLY)
    index = lookup_op_index(parsed->mnemonic);
    return op_index_may_skip(index);
#else
    op = lookup_op_mn(parsed->mnemonic, 0);
    if (op < 0) {
        /* BLKI/BLKO and CONSZ/CONSO may skip; keep the other I/O
         * operations conservative as well. */
        return lookup_io(parsed->key) >= 0;
    }
    if ((op >= 0301 && op <= 0307) ||
        (op >= 0311 && op <= 0317) ||
        (op >= 0331 && op <= 0337) ||
        (op >= 0351 && op <= 0357) ||
        (op >= 0371 && op <= 0377))
        return 1;
    if (op >= 0600 && op <= 0677 && (op & 07) != 0)
        return 1;
    return 0;
#endif
}

static void opt_begin_line(struct asmctx *c,
                           struct das_parsed_line *parsed)
{
    unsigned int guarded;

    guarded = c->opt_skip_next;
    if (parsed->label != 0) {
        /* A new label terminates the preceding indexed-XCT table.  A label
         * recorded as an indexed target starts a new table region. */
        guarded &= ~DAS_OPT_GUARD_XCT_TABLE;
        if (opt_label_is_indexed_xct_target(c, parsed))
            guarded |= DAS_OPT_GUARD_XCT_TABLE;
    }

    /*
     * PDP-10 skip instructions skip the next emitted instruction word, not
     * the next source line.  Labels and assembler directives must therefore
     * not consume a pending skip barrier.  An indexed-XCT table is also an
     * address-stable region: every instruction word through the next label
     * can be entered directly and may not participate in cross-word folds.
     */
    /* A data directive may deliberately encode an executable skip or
     * XCT.  Its final bits may depend on symbols resolved in pass 2;
     * both passes must use the same conservative barrier.  Do not
     * consume any pending skip on a zero-width directive. */
    if (das_optimize && parsed->stmt != 0) {
        switch (parsed->token) {
        case DAS_TOK_WORD:
        case DAS_TOK_EXP:
        case DAS_TOK_LONG:
        case DAS_TOK_BYTE:
        case DAS_TOK_ASCII:
        case DAS_TOK_ASCIZ:
        case DAS_TOK_SIXBIT:
        case DAS_TOK_POINT:
        case DAS_TOK_GIW:
        case DAS_TOK_OWGBP:
            opt_reset(c);
            guarded |= DAS_OPT_GUARD_NEXT;
            break;
        case DAS_TOK_OTHER:
            if (looks_octal_token(parsed->key) ||
                looks_symbolic_data_expr(parsed)) {
                opt_reset(c);
                c->opt_current_may_be_skipped = guarded;
                c->opt_skip_next = guarded | DAS_OPT_GUARD_NEXT;
                return;
            }
            break;
        default:
            break;
        }
    }
    if (parsed->stmt == 0 || parsed->token != DAS_TOK_OTHER) {
        c->opt_current_may_be_skipped = 0U;
        c->opt_skip_next = guarded;
        if (parsed->stmt == 0 && parsed->label != 0)
            c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
        return;
    }
    if (guarded)
        opt_reset(c);
    c->opt_current_may_be_skipped = guarded;
    c->opt_skip_next = guarded & DAS_OPT_GUARD_XCT_TABLE;
    if (opt_instruction_may_skip(parsed))
        c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
}

static void opt_record_prev(struct asmctx *c,
                            struct das_parsed_line *parsed)
{
    unsigned int ac;
    unsigned int value;
    unsigned int make_pending;
    unsigned int pending_temp;
    unsigned int pending_kind;
    das_word_t reg_mn;
    unsigned int reg_dst;
    unsigned int reg_src;

    if (c->opt_current_may_be_skipped)
        return;
    /*
     * A label is an execution-entry barrier, including for XCT.  A later
     * peephole must not rewrite the instruction at that label by absorbing
     * following instructions, because XCT executes only the labeled word.
     * Do not seed cross-instruction optimizer state from labeled words.
     */
    if (parsed->label != 0) {
        opt_reset(c);
        return;
    }

    make_pending = 0U;
    pending_temp = 0U;
    pending_kind = 0U;
    if (das_optimize && c->opt_prev_forward_move &&
        opt_direct_move(parsed, &reg_dst, &reg_src) &&
        reg_src == c->opt_prev_forward_move_ac && reg_dst != reg_src) {
        make_pending = 1U;
        pending_temp = reg_src;
        c->opt_pending_push_ac = reg_dst;
        pending_kind = c->opt_prev_forward_move == 2U ? 4U : 2U;
    } else if (das_optimize && c->opt_prev_movei_any &&
        opt_direct_move(parsed, &reg_dst, &reg_src) &&
        reg_src == c->opt_prev_movei_any_ac && reg_dst != reg_src) {
        make_pending = 1U;
        pending_temp = reg_src;
        c->opt_pending_push_ac = reg_dst;
        pending_kind = 3U;
    }
    c->opt_prev_move = 0U;
    c->opt_prev_zero = 0U;
    c->opt_prev_immediate = 0U;
    c->opt_prev_movei_any = 0U;
    c->opt_prev_deadwrite = 0U;
    c->opt_prev_forward_move = 0U;
    c->opt_pending_push = make_pending;
    if (make_pending) {
        c->opt_pending_push_temp = pending_temp;
        c->opt_pending_push_kind = pending_kind;
    }
    c->opt_prev_mem = 0U;
    c->opt_prev_lshr = 0U;
    if (!das_optimize || parsed->token != DAS_TOK_OTHER)
        return;
    if (parsed->label == 0) {
        unsigned int src;

        if (opt_direct_movei(parsed, &ac, &value)) {
            c->opt_prev_deadwrite = 1U;
            c->opt_prev_deadwrite_ac = ac;
        } else if (opt_direct_move(parsed, &ac, &src)) {
            c->opt_prev_deadwrite = 1U;
            c->opt_prev_deadwrite_ac = ac;
        }
    }
    {
        unsigned int kind;

        if (opt_copy_mem_ea(parsed, &kind, &ac, c->opt_prev_mem_ea,
                            sizeof(c->opt_prev_mem_ea))) {
            if (!(kind == 1U && opt_move_literal_immediate(parsed, &ac, &value))) {
                c->opt_prev_mem = kind;
                c->opt_prev_mem_ac = ac;
            }
        }
    }
    {
        unsigned int branch_op;
        unsigned int branch_ac;

        if (opt_direct_jump_symbol(parsed, c->opt_prev_mem_ea,
                DAS_OPT_BRANCH_TARGET2, &branch_op, &branch_ac)) {
            c->opt_prev_mem = DAS_OPT_MEM_JUMP_TARGET;
            c->opt_prev_mem_ac = (branch_op << 4) | (branch_ac & 017U);
        }
    }
    if (c->opt_prev_mem == 0U &&
        opt_direct_jrst_symbol(parsed, c->opt_prev_mem_ea,
            sizeof(c->opt_prev_mem_ea)))
        c->opt_prev_mem = DAS_OPT_MEM_JRST_TARGET;
    if (parsed->label == 0 && parsed->mnemonic == DAS_OP4('M','O','V','E') &&
        parsed->has_operand_ac && parsed->operand != 0 &&
        *parsed->operand != 0 && !parsed->operand_is_reg) {
        c->opt_prev_forward_move = 1U;
        c->opt_prev_forward_move_ac = parsed->operand_ac;
    } else if (parsed->label == 0 &&
        opt_reg_pair(parsed, &reg_mn, &reg_dst, &reg_src) &&
        reg_mn == DAS_OP4('S','E','T','M') && reg_dst != reg_src) {
        /*
         * SETM AC,SRC is a register copy when SRC is a direct accumulator.
         * Mark it separately so MOVE DST,AC can retarget this instruction if
         * AC is immediately proven dead.  Reusing the existing forwarding
         * state costs no additional native optimizer words.
         */
        c->opt_prev_forward_move = 2U;
        c->opt_prev_forward_move_ac = reg_dst;
    }
    if (parsed->mnemonic == DAS_OP4('M','O','V','E') &&
        !opt_move_literal_immediate(parsed, &ac, &value)) {
        if (!parsed->has_operand_ac)
            return;
        ac = parsed->operand_ac;
        c->opt_prev_move = 1U;
        c->opt_prev_move_ac = ac;
        return;
    }
    if (parsed->mnemonic == DAS_OP5('M','O','V','E','M'))
        return;
    if (opt_direct_setz(parsed, &ac)) {
        c->opt_prev_zero = 1U;
        c->opt_prev_zero_ac = ac;
        return;
    }
    if (opt_any_movei(parsed, &ac)) {
        c->opt_prev_movei_any = 1U;
        c->opt_prev_movei_any_ac = ac;
    }
    if (opt_direct_movei(parsed, &ac, &value)) {
        c->opt_prev_immediate = 1U;
        c->opt_prev_immediate_ac = ac;
        c->opt_prev_immediate_value = value;
        if (value == 0U) {
            c->opt_prev_zero = 1U;
            c->opt_prev_zero_ac = ac;
        }
    }
    {
        das_word_t mn;
        das_word_t shift;
        int negative;

        if (parsed->label == 0 &&
            opt_ac_signed_integer(parsed, &mn, &ac, &negative, &shift) &&
            mn == DAS_OP3('L','S','H') && negative && shift <= DAS_W(077)) {
            c->opt_prev_lshr = 1U;
            c->opt_prev_lshr_ac = ac;
            c->opt_prev_lshr_count = (unsigned int)shift;
        }
    }
}

static int opt_lshr_andi_redundant(struct asmctx *c,
                                    struct das_parsed_line *parsed)
{
    das_word_t mn;
    das_word_t mask;
    das_word_t needed;
    unsigned int ac;
    unsigned int bits;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_lshr ||
        !opt_ac_integer(parsed, &mn, &ac, &mask) ||
        mn != DAS_OP4('A','N','D','I') || ac != c->opt_prev_lshr_ac ||
        mask > DAS_HALF_MASK || c->opt_prev_lshr_count < 18U)
        return 0;
    if (c->opt_prev_lshr_count >= 36U)
        needed = DAS_W(0);
    else {
        bits = 36U - c->opt_prev_lshr_count;
        needed = (DAS_W(1) << bits) - DAS_W(1);
    }
    return (mask & needed) == needed;
}

static int opt_immediate_fold(struct asmctx *c,
                              struct das_parsed_line *parsed,
                              unsigned int *ac, unsigned int *value)
{
    das_word_t v;
    das_word_t m;
    unsigned int rhs;
    unsigned int lhs;

    if (!das_optimize || parsed->label != 0 ||
        !c->opt_prev_immediate || parsed->token != DAS_TOK_OTHER)
        return 0;
    if (!opt_ac_integer(parsed, &m, ac, &v) ||
        *ac != c->opt_prev_immediate_ac || v > DAS_HALF_MASK)
        return 0;
    /* SUBI sets carry flags even when the positive result is known. */
    if (m != DAS_OP4('A','D','D','I') && m != DAS_OP4('A','N','D','I') &&
        m != DAS_OP4('I','O','R','I') && m != DAS_OP5('I','M','U','L','I'))
        return 0;
    lhs = c->opt_prev_immediate_value;
    rhs = (unsigned int)v;
    if (m == DAS_OP4('A','D','D','I')) {
        if (lhs > DAS_HALF_MASK - rhs)
            return 0;
        *value = lhs + rhs;
    } else if (m == DAS_OP4('A','N','D','I')) {
        *value = lhs & rhs;
    } else if (m == DAS_OP4('I','O','R','I')) {
        *value = lhs | rhs;
    } else {
        if (rhs != 0U && lhs > DAS_HALF_MASK / rhs)
            return 0;
        *value = lhs * rhs;
    }
    return 1;
}

static int opt_movei_right_shift_fold(struct asmctx *c,
                                      struct das_parsed_line *parsed,
                                      unsigned int *ac,
                                      unsigned int *value)
{
    das_word_t shift;
    das_word_t m;
    int negative;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_immediate ||
        !opt_ac_signed_integer(parsed, &m, ac, &negative, &shift) ||
        *ac != c->opt_prev_immediate_ac || !negative ||
        (m != DAS_OP3('A','S','H') && m != DAS_OP3('L','S','H')) ||
        shift > DAS_W(077))
        return 0;
    if (shift >= DAS_W(18))
        *value = 0U;
    else
        *value = c->opt_prev_immediate_value >> (unsigned int)shift;
    return 1;
}


static int opt_movei_test_nonskip(struct asmctx *c,
                                  struct das_parsed_line *parsed)
{
    das_word_t mask;
    das_word_t m;
    unsigned int ac;
    unsigned int test;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_immediate ||
        parsed->token != DAS_TOK_OTHER)
        return 0;
    if (!opt_ac_integer(parsed, &m, &ac, &mask) ||
        ac != c->opt_prev_immediate_ac || mask > DAS_HALF_MASK)
        return 0;
    if (m != DAS_OP4('T','R','N','E') && m != DAS_OP4('T','R','N','N') &&
        m != DAS_OP4('T','L','N','E') && m != DAS_OP4('T','L','N','N'))
        return 0;
    if (m == DAS_OP4('T','R','N','E') || m == DAS_OP4('T','R','N','N'))
        test = c->opt_prev_immediate_value & (unsigned int)mask;
    else
        test = 0U;
    if (m == DAS_OP4('T','R','N','E') || m == DAS_OP4('T','L','N','E'))
        return test != 0U;
    return test == 0U;
}

static int opt_movei_movn_fold(struct asmctx *c,
                                struct das_parsed_line *parsed,
                                unsigned int *ac)
{
    das_word_t mn;
    unsigned int src;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_immediate ||
        !opt_reg_pair(parsed, &mn, ac, &src) || mn != DAS_OP4('M','O','V','N'))
        return 0;
    return *ac == c->opt_prev_immediate_ac && src == *ac;
}


struct opt_mn_code {
    das_word_t name;
    unsigned int code;
};

static int opt_lookup_code(const char *key, const struct opt_mn_code *table,
                           unsigned int count, unsigned int *code)
{
    das_word_t name;
    unsigned int i;

    name = sixbit_mn(key);
    for (i = 0U; i < count; i++) {
        if (table[i].name != name)
            continue;
        *code = table[i].code;
        return 1;
    }
    return 0;
}

static int opt_movei_unary_immediate_fold(struct asmctx *c,
                                           struct das_parsed_line *parsed,
                                           unsigned int *ac,
                                           unsigned int *opcode)
{
    static const struct opt_mn_code table[] = {
        {DAS_OP4('M','O','V','S'),  0205U},
        {DAS_OP5('S','E','T','C','M'), 0461U},
        {DAS_OP4('H','R','L','Z'),  0515U},
        {DAS_OP4('H','R','R','E'),  0571U}
    };
    das_word_t mn;
    unsigned int src;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_immediate ||
        !opt_reg_pair(parsed, &mn, ac, &src) ||
        !opt_lookup_code(parsed->key, table,
            (unsigned int)(sizeof(table) / sizeof(table[0])), opcode))
        return 0;
    return *ac == c->opt_prev_immediate_ac && src == *ac;
}

static void opt_set_prev_immediate(struct asmctx *c, unsigned int ac,
                                   unsigned int value)
{
    opt_reset(c);
    c->opt_window_len = 1U;
    c->opt_value[ac] = (unsigned int)DAS_HALF_MASK + 1U + value;
    c->opt_prev_immediate = 1U;
    c->opt_prev_immediate_ac = ac;
    c->opt_prev_immediate_value = value;
    c->opt_prev_movei_any = 1U;
    c->opt_prev_movei_any_ac = ac;
    if (value == 0U) {
        c->opt_prev_zero = 1U;
        c->opt_prev_zero_ac = ac;
    }
}

static int opt_zero_move_pair(struct asmctx *c,
                              struct das_parsed_line *parsed,
                              unsigned int *dst_ac)
{
    unsigned int src_ac;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_zero ||
        !opt_direct_move(parsed, dst_ac, &src_ac))
        return 0;
    return src_ac == c->opt_prev_zero_ac && *dst_ac != src_ac;
}

static int opt_zero_pair(struct asmctx *c,
                         struct das_parsed_line *parsed,
                         unsigned int *second_ac)
{
    unsigned int value;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_zero)
        return 0;
    if (!opt_direct_setz(parsed, second_ac)) {
        if (!opt_direct_movei(parsed, second_ac, &value) || value != 0U)
            return 0;
    }
    return *second_ac != c->opt_prev_zero_ac;
}

static int opt_move_unary_fold(struct asmctx *c,
                               struct das_parsed_line *parsed,
                               unsigned int *opcode)
{
    static const struct opt_mn_code table[] = {
        {DAS_OP4('M','O','V','S'),  0204U},
        {DAS_OP5('S','E','T','C','M'), 0460U},
        {DAS_OP4('H','L','L','Z'),  0510U},
        {DAS_OP4('H','R','R','Z'),  0550U},
        {DAS_OP4('H','L','R','Z'),  0554U},
        {DAS_OP4('H','R','R','E'),  0570U}
    };
    das_word_t mn;
    unsigned int ac;
    unsigned int src;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_move ||
        !opt_reg_pair(parsed, &mn, &ac, &src) ||
        !opt_lookup_code(parsed->key, table,
            (unsigned int)(sizeof(table) / sizeof(table[0])), opcode))
        return 0;
    return ac == c->opt_prev_move_ac && src == ac;
}

static int opt_move_skip_fold(struct asmctx *c,
                              struct das_parsed_line *parsed,
                              unsigned int *opcode)
{
    static const struct opt_mn_code table[] = {
        {DAS_OP4('S','K','I','P'),  0330U},
        {DAS_OP5('S','K','I','P','L'), 0331U},
        {DAS_OP5('S','K','I','P','E'), 0332U},
        {DAS_OP6('S','K','I','P','L','E'), 0333U},
        {DAS_OP5('S','K','I','P','A'), 0334U},
        {DAS_OP6('S','K','I','P','G','E'), 0335U},
        {DAS_OP5('S','K','I','P','N'), 0336U},
        {DAS_OP5('S','K','I','P','G'), 0337U}
    };
    das_word_t mn;
    unsigned int ac;
    unsigned int src;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_move ||
        !opt_reg_pair(parsed, &mn, &ac, &src) ||
        !opt_lookup_code(parsed->key, table,
            (unsigned int)(sizeof(table) / sizeof(table[0])), opcode))
        return 0;
    /* SKIP with AC 0 suppresses the accumulator write; MOVE 0,EA does not. */
    return ac != 0U && ac == c->opt_prev_move_ac && src == ac;
}

static int opt_zero_store(struct asmctx *c,
                          struct das_parsed_line *parsed)
{
    const char *q;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_zero ||
        parsed->token != DAS_TOK_OTHER || parsed->mnemonic != DAS_OP5('M','O','V','E','M'))
        return 0;
    if (!parsed->has_operand_ac || parsed->operand_ac != c->opt_prev_zero_ac)
        return 0;
    q = parsed->operand;
    /*
     * SETZB performs its store before updating AC.  MOVEI/MOVEM updates AC
     * before the store, so a faulting memory destination observes different
     * register state.  Restrict the fold to accumulator destinations, whose
     * register-file write cannot fault.
     */
    return *q != 0 && parsed->operand_is_reg;
}

static int opt_movei_hrrz_redundant(struct asmctx *c,
                                    struct das_parsed_line *parsed)
{
    das_word_t mn;
    unsigned int ac;
    unsigned int src;

    if (!das_optimize || parsed->label != 0 || !c->opt_prev_movei_any ||
        !opt_reg_pair(parsed, &mn, &ac, &src) || mn != DAS_OP4('H','R','R','Z'))
        return 0;
    return ac == c->opt_prev_movei_any_ac && src == ac;
}

/*
 * A side-effect-free register initialization may be discarded when the next
 * unlabeled instruction completely overwrites the same accumulator without
 * reading its incoming value and without a possible synchronous fault.  A
 * faulting overwrite must retain the earlier assignment because trap-visible
 * accumulator state is architectural state.
 */
static int opt_overwrite_prev(struct asmctx *c,
                              struct das_parsed_line *parsed,
                              unsigned int *dst)
{
    if (!das_optimize || !c->opt_prev_deadwrite ||
        !opt_instruction_overwrites_ac(parsed, c->opt_prev_deadwrite_ac))
        return 0;
    *dst = c->opt_prev_deadwrite_ac;
    return 1;
}

static int opt_finish_pending_push(struct asmctx *c,
                                   struct das_parsed_line *parsed)
{
    return das_optimize && c->opt_pending_push &&
        opt_instruction_overwrites_ac(parsed, c->opt_pending_push_temp);
}

/*
 * Track symbolic register-value identities across at most six adjacent direct
 * accumulator copies.  If both registers already carry the same incoming
 * value, another MOVE cannot change machine state and may be dropped.
 */
static int opt_drop_line(struct asmctx *c, struct das_parsed_line *parsed)
{
    unsigned int dst;
    unsigned int src;
    unsigned int value;

    if (!das_optimize)
        return 0;
    if (parsed->label != 0) {
        opt_reset(c);
        return 0;
    }
    if (parsed->stmt == 0)
        return 0;
    /*
     * opt_begin_line() resets incoming optimizer state when this instruction
     * may be skipped, but the instruction itself must not seed the bounded
     * value-identity window: on the path where the preceding skip fires, its
     * assignment never happens.  Keep opt_skip_next intact so a guarded skip
     * instruction still protects its own successor.
     */
    if (c->opt_current_may_be_skipped)
        return 0;
    if (c->opt_window_len >= 6U)
        opt_reset(c);
    if (opt_direct_move(parsed, &dst, &src)) {
        value = c->opt_value[src];
    } else if (opt_direct_movei(parsed, &dst, &src)) {
        value = (unsigned int)DAS_HALF_MASK + 1U + src;
    } else {
        unsigned int keep_store;
        unsigned int keep_store_ac;
        das_word_t keep_store_ea;
        int keep_store_reloc;

        keep_store = c->opt_prev_store && parsed->token == DAS_TOK_OTHER &&
            parsed->mnemonic == DAS_OP4('M','O','V','E');
        keep_store_ac = c->opt_prev_store_ac;
        keep_store_ea = c->opt_prev_store_ea;
        keep_store_reloc = c->opt_prev_store_reloc;
        opt_reset(c);
        if (keep_store) {
            c->opt_prev_store = 1U;
            c->opt_prev_store_ac = keep_store_ac;
            c->opt_prev_store_ea = keep_store_ea;
            c->opt_prev_store_reloc = keep_store_reloc;
        }
        return 0;
    }
    if (c->opt_value[dst] == value)
        return 1;
    c->opt_value[dst] = value;
    c->opt_window_len++;
    return 0;
}
#else
#define opt_reset(c) ((void)(c))
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int assignment_args(char *rest, char *name, size_t namesz,
                           char **expr)
{
    char *comma;
    char *p;
    size_t n;

    comma = strchr(rest, ',');
    if (comma == 0)
        return -1;
    n = char_distance(rest, comma);
    while (n != 0U && isspace((unsigned char)rest[n - 1U]))
        n--;
    while (n != 0U && isspace((unsigned char)*rest)) {
        rest++;
        n--;
    }
    if (n == 0U || n >= namesz || !isname0((unsigned char)rest[0]))
        return -1;
    memcpy(name, rest, n);
    name[n] = 0;
    for (p = name + 1; *p != 0; p++) {
        if (!isname((unsigned char)*p))
            return -1;
    }
    *expr = skipws(comma + 1);
    if (**expr == 0)
        return -1;
    return 0;
}
#endif /* native stage */

/* In an object, retain a local assignment's actual section and its
 * section-relative value. A flattened image address (DAS_SEC_REL) is
 * not a valid exported DOBJ definition, and a .set symbol itself holds
 * a snapshot serial, not the assigned value.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int assignment_section(struct asmctx *c, int reloc,
                              das_word_t *value)
{
    int sec;

    if (!reloc)
        return DAS_SEC_ABS;
    if (c->eval_reloc_kind == DAS_EXPR_RELOC_FWD)
        return DAS_SEC_FWD;
    if (c->object_mode && c->eval_reloc_kind == DAS_OBJ_RELOC_SYMBOL_RH18)
        return DAS_SEC_EXT;
    sec = c->eval_target_sec;
    if (c->eval_reloc_kind == DAS_OBJ_RELOC_LOCAL_RH18 &&
        sec >= DAS_SEC_TEXT && sec <= DAS_SEC_BSS) {
        *value = das_mask36(*value - (das_word_t)sec_base(c, sec));
        return sec;
    }
    return DAS_SEC_REL;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_PHASE1_ONLY)
#ifdef DAS_NATIVE_STAGE
struct das_cold_define_assignment_v1 {
    struct asmctx *c;
    struct das_parsed_line *parsed;
    unsigned int dot;
};
#endif
#if defined(DAS_NATIVE_STAGE) && (DAS_NATIVE_STAGE == 3)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int define_assignment(struct asmctx *c,
                             struct das_parsed_line *parsed,
                             unsigned int dot)
{
    struct das_cold_define_assignment_v1 a;

    a.c = c;
    a.parsed = parsed;
    a.dot = dot;
    return das_cold_call_v1(12U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int define_assignment(struct asmctx *c,
                             struct das_parsed_line *parsed,
                             unsigned int dot)
{
    char name[DAS_MAX_NAME + 1];
    char *expr;
    struct sym oldsym;
    das_word_t value;
    int reloc;
    int kind;
    int sec;
    unsigned int generation;

    if (assignment_args(parsed->rest, name, sizeof(name), &expr) != 0) {
        fprintf(stderr, DAS_DIAG("das: bad assignment\n",
            "das: malformed .%s directive: %s\n"),
            parsed->token == DAS_TOK_EQU ? "equ" : "set", parsed->stmt);
        return 1;
    }
    kind = parsed->token == DAS_TOK_EQU ? DAS_SYM_KIND_EQU :
        DAS_SYM_KIND_SET;
    generation = 0U;
    if (kind == DAS_SYM_KIND_SET)
        generation = ++c->set_serial;
    if (eval_expr(c, expr, dot, &value, &reloc) != 0)
        return 1;
    sec = assignment_section(c, reloc, &value);
    if (find_sym(c, name, &oldsym)) {
        int oldkind;

        oldkind = oldsym.sec & DAS_SYM_KIND_MASK;
        if (kind == DAS_SYM_KIND_EQU) {
            /* Pass 1 already rejects duplicate definitions. Only an
             * explicitly deferred definition may be completed here. */
            if (oldkind == DAS_SYM_KIND_EQU &&
                ((oldsym.sec & DAS_SYM_SEC_MASK) == DAS_SEC_DEFER ||
                 (oldsym.sec & DAS_SYM_SEC_MASK) == DAS_SEC_FWD)) {
                assignment_define_value(c, name, sec, kind, value);
                return 0;
            }
            if (oldkind == DAS_SYM_KIND_EQU && oldsym.sec == (sec | kind) &&
                oldsym.off == value &&
                (sec != DAS_SEC_EXT ||
                 assignment_identity(c, name, DAS_SEC_EXT) == c->eval_symbol))
                return 0;
            fprintf(stderr, DAS_DIAG("das: dup assignment\n",
                "das: symbol cannot be redefined by .equ: %s\n"), name);
            return 1;
        }
        if (oldkind != DAS_SYM_KIND_SET) {
            fprintf(stderr, DAS_DIAG("das: dup assignment\n",
                "das: symbol cannot be redefined by .set: %s\n"), name);
            return 1;
        }
    }
    if (kind == DAS_SYM_KIND_SET) {
        set_snapshot_define(c, generation, sec, value);
        add_sym(c, name, DAS_SEC_ABS | DAS_SYM_KIND_SET,
            (das_word_t)generation);
    } else {
        assignment_define_value(c, name, sec, kind, value);
    }
    return 0;
}
#endif /* native stage */
#endif
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 3
static int common_args(char *rest, char *name, size_t namesz,
                       unsigned int *words)
{
    char *comma;
    char *size;
    char *end;
    unsigned long units;
    size_t n;

    comma = strchr(rest, ',');
    if (comma == 0)
        return -1;
    n = char_distance(rest, comma);
    while (n != 0U && isspace((unsigned char)rest[n - 1U]))
        n--;
    while (n != 0U && isspace((unsigned char)*rest)) {
        rest++;
        n--;
    }
    if (n == 0U || n >= namesz)
        return -1;
    memcpy(name, rest, n);
    name[n] = 0;
    size = skipws(comma + 1);
    if (*size == 0 || *size == '-')
        return -1;
    units = strtoul(size, &end, 10);
    if (end == size)
        return -1;
    end = skipws(end);
    if (*end != 0 && *end != ',')
        return -1;
    if (units > ((unsigned long)DAS_HALF_MASK * 4UL))
        return -1;
    *words = (unsigned int)((units + 3UL) / 4UL);
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_PHASE2_ONLY)
#ifdef DAS_NATIVE_STAGE
struct das_cold_pass1_assignment_v1 {
    struct asmctx *c;
    struct das_parsed_line *parsed;
    unsigned int dot;
};
#endif
#if defined(DAS_NATIVE_STAGE) && (DAS_NATIVE_STAGE == 1)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int pass1_assignment(struct asmctx *c,
                            struct das_parsed_line *parsed,
                            unsigned int dot)
{
    struct das_cold_pass1_assignment_v1 a;

    a.c = c;
    a.parsed = parsed;
    a.dot = dot;
    return das_cold_call_v1(11U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int pass1_assignment(struct asmctx *c,
                            struct das_parsed_line *parsed,
                            unsigned int dot)
{
    char name[DAS_MAX_NAME + 1];
    char *expr;
    struct sym oldsym;
    das_word_t value;
    int reloc;
    int kind;
    int sec;
    unsigned int generation;

    if (assignment_args(parsed->rest, name, sizeof(name), &expr) != 0) {
#if defined(DAS_NATIVE_PHASE1_ONLY)
        fprintf(stderr, DAS_DIAG("das: bad assignment\n",
            "das: malformed assignment directive\n"));
        return 1;
#else
        return define_assignment(c, parsed, dot);
#endif
    }
    kind = parsed->token == DAS_TOK_EQU ? DAS_SYM_KIND_EQU : DAS_SYM_KIND_SET;
    generation = 0U;
    if (kind == DAS_SYM_KIND_SET)
        generation = ++c->set_serial;
    if (find_sym(c, name, &oldsym)) {
        int oldkind;
        oldkind = oldsym.sec & DAS_SYM_KIND_MASK;
        if (kind == DAS_SYM_KIND_EQU || oldkind != DAS_SYM_KIND_SET) {
            fprintf(stderr, DAS_DIAG("das: dup assignment\n",
                "das: symbol cannot be redefined by .%s: %s\n"),
                kind == DAS_SYM_KIND_EQU ? "equ" : "set", name);
            return 1;
        }
    }
    mark_symbol_visible(c, name);
    c->eval_silent = 1;
    if (eval_expr(c, expr, dot, &value, &reloc) != 0) {
        c->eval_silent = 0;
        if (kind == DAS_SYM_KIND_SET) {
            set_snapshot_define(c, generation, DAS_SEC_DEFER, DAS_W(0));
            add_sym(c, name, DAS_SEC_ABS | DAS_SYM_KIND_SET,
                (das_word_t)generation);
        } else
            assignment_define_value(c, name, DAS_SEC_DEFER, kind, DAS_W(0));
        c->forward_records++;
        return 0;
    }
    c->eval_silent = 0;
    sec = assignment_section(c, reloc, &value);
    if (kind == DAS_SYM_KIND_SET) {
        set_snapshot_define(c, generation, sec, value);
        add_sym(c, name, DAS_SEC_ABS | DAS_SYM_KIND_SET,
            (das_word_t)generation);
    } else {
        assignment_define_value(c, name, sec, kind, value);
    }
    return 0;
}
#endif /* native stage */
#endif

/* Resolve simple forward EQU/SET snapshots before entry calculation and
 * phase export. Expressions which could not reduce to a single base are
 * evaluated at their source directive in pass 2. A later SET has no
 * value at the original assignment's source position. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2
static int resolve_forward_assignments(struct asmctx *c)
{
    das_word_t record[DAS_SYM_RECORD_WORDS];
    struct sym alias, current, anchor;
    unsigned int i, limit, ref, hops;
    das_word_t value;
    int sec;

    limit = c->sym_store.records;
    c->pass1_active = 0;
    if (c->forward_records == 0U)
        return 0;
    for (i = 1U; i <= limit; i++) {
        if (wordfile_read(&c->sym_store.spill,
                (i - 1U) * DAS_SYM_RECORD_WORDS, record,
                DAS_SYM_RECORD_WORDS) != 0)
            return 1;
        if (((record[2] >> 18U) & DAS_W(037)) !=
                (DAS_SEC_FWD | DAS_SYM_KIND_EQU))
            continue;
        sym_record_unpack(record, &alias);
        if (record[1] != sym_hash(alias.name) ||
            !find_sym(c, alias.name, &current) ||
            current.sec != alias.sec)
            continue;
        value = current.off;
        ref = assignment_identity(c, current.name, DAS_SEC_FWD);
        hops = 0U;
        sec = DAS_SEC_DEFER;
        while (ref != 0U && ref <= limit) {
            if (++hops > limit) {
                fprintf(stderr, DAS_DIAG("das: cyclic assignment\n",
                    "das: cyclic forward assignment %s\n"), alias.name);
                return 1;
            }
            if (wordfile_read(&c->sym_store.spill,
                    (ref - 1U) * DAS_SYM_RECORD_WORDS, record,
                    DAS_SYM_RECORD_WORDS) != 0)
                return 1;
            sym_record_unpack(record, &anchor);
            if ((anchor.sec != (DAS_SEC_FWD | DAS_SYM_KIND_VIS) &&
                 anchor.sec != (DAS_SEC_DEFER | DAS_SYM_KIND_VIS)) ||
                anchor.off != (das_word_t)ref ||
                record[1] != forward_anchor_hash(anchor.name))
                return 1;
            if (!find_sym(c, anchor.name, &current)) {
                if (c->object_mode) {
                    /* Numeric local labels cannot create imports. */
                    c->eval_symbol = anchor.sec == (DAS_SEC_DEFER |
                        DAS_SYM_KIND_VIS) ? obj_global_find(c, anchor.name) :
                        obj_global_add(c, anchor.name);
                    if (c->eval_symbol != 0U)
                        sec = DAS_SEC_EXT;
                }
                break;
            }
            if ((current.sec & DAS_SYM_KIND_MASK) == DAS_SYM_KIND_SET)
                break;
            sec = current.sec & DAS_SYM_SEC_MASK;
            if (sec == DAS_SEC_DEFER)
                break;
            value = das_mask36(value + current.off);
            if (sec == DAS_SEC_FWD) {
                ref = assignment_identity(c, current.name, DAS_SEC_FWD);
                sec = DAS_SEC_DEFER;
                continue;
            }
            if (sec == DAS_SEC_EXT) {
                c->eval_symbol = assignment_identity(c, current.name, sec);
                if (c->eval_symbol == 0U)
                    return 1;
            }
            break;
        }
        if (sec != DAS_SEC_DEFER)
            assignment_define_value(c, alias.name, sec, DAS_SYM_KIND_EQU, value);
    }
    return 0;
}
#endif /* native stage */

#ifndef DAS_NATIVE
/* Integer ABI is object metadata, never a text/data word.  Source replay
 * may see the same tag more than once, but contradictory tags are errors. */
static int set_integer_abi(struct asmctx *c, const char *arg)
{
    unsigned int abi;
    if (streqi(arg, "native71")) abi = 71U;
    else if (streqi(arg, "raw72")) abi = 72U;
    else abi = 0U;
    if (abi != 0U && (c->integer_abi == 0U || c->integer_abi == abi)) {
        c->integer_abi = abi;
        return 0;
    }
    fprintf(stderr, "das: invalid or conflicting integer ABI: %s\n", arg);
    return 1;
}
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int pass1_line(struct asmctx *c, char *line, int *sec)
{
    struct das_parsed_line parsed;
    char name[DAS_MAX_NAME + 1];
    size_t n;
    int nwords;

    c->eval_section = *sec;
    if (parse_line_head(c, line, &parsed) == 0)
        return 0;
    /* Reject before optimizer decisions or symbol insertion. Never alias
     * distinct labels by truncating their spelling. */
    if (parsed.label_len > DAS_MAX_NAME) {
        fprintf(stderr, DAS_DIAG("das: long symbol\n",
            "das: symbol name too long: %.*s\n"),
            (int)parsed.label_len, parsed.label);
        return 1;
    }
#if DAS_ENABLE_OPTIMIZER
    if (das_optimize && parsed.stmt != 0
            && opt_operand_uses_dot(parsed.rest))
        c->opt_relative_seen = 1U;
    if (opt_indexed_xct_symbol(&parsed, name, sizeof(name)))
        mark_indexed_xct_target(c, "");
    if (opt_jump_jrst_next_label(c, &parsed)) {
        if (c->loc[*sec] == 0U)
            return 1;
        c->loc[*sec]--;
        opt_reset(c);
    } else if (das_optimize &&
               c->opt_prev_mem == DAS_OPT_MEM_JUMP_JRST) {
        opt_reset(c);
    }
    if (opt_jrst_next_label(c, &parsed)) {
        if (c->loc[*sec] == 0U)
            return 1;
        c->loc[*sec]--;
        opt_reset(c);
    } else if (das_optimize &&
               c->opt_prev_mem == DAS_OPT_MEM_JRST_TARGET) {
        /* Keep JRST-to-next-label folding strictly adjacent to a parsed line.
         * Pass 2 can then defer the JRST for one line without a source queue. */
        opt_reset(c);
    }
    opt_begin_line(c, &parsed);
    if (!c->opt_current_may_be_skipped &&
        opt_jump_jrst_transition(c, &parsed)) {
        c->loc[*sec]++;
        return 0;
    }
#endif
    if (parsed.label != 0) {
        n = parsed.label_len;
        memcpy(name, parsed.label, n);
        name[n] = 0;
        {
            struct sym oldsym;

            if (find_sym(c, name, &oldsym)) {
                fprintf(stderr, DAS_DIAG("das: dup symbol\n", "das: duplicate symbol definition: %s\n"), name);
                return 1;
            }
        }
        mark_symbol_visible(c, name);
        add_sym(c, name, *sec, c->loc[*sec]);
    }
#if DAS_ENABLE_OPTIMIZER
    if (opt_finish_pending_push(c, &parsed)) {
        opt_reset(c);
        opt_record_prev(c, &parsed);
        return 0;
    }
    {
        unsigned int overwrite_ac;

        if (opt_overwrite_prev(c, &parsed, &overwrite_ac)) {
            c->opt_prev_store = 0U;
            opt_record_prev(c, &parsed);
            return 0;
        }
    }
    if (opt_redundant_mem_pair(c, &parsed))
        return 0;
    {
        unsigned int opcode;

        if (opt_move_unary_fold(c, &parsed, &opcode)) {
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int opcode;

        if (opt_move_skip_fold(c, &parsed, &opcode)) {
            opt_reset(c);
            return 0;
        }
    }
    if (opt_lshr_andi_redundant(c, &parsed)) {
        opt_reset(c);
        return 0;
    }
    if (opt_movei_hrrz_redundant(c, &parsed)) {
        opt_reset(c);
        return 0;
    }
    if (opt_zero_store(c, &parsed)) {
        opt_reset(c);
        return 0;
    }
    {
        unsigned int zero_ac;

        if (opt_zero_move_pair(c, &parsed, &zero_ac)) {
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int zero_ac;

        if (opt_zero_pair(c, &parsed, &zero_ac)) {
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int opt_ac;
        unsigned int opt_value;

        if (opt_immediate_fold(c, &parsed, &opt_ac, &opt_value)) {
            opt_set_prev_immediate(c, opt_ac, opt_value);
            return 0;
        }
    }
    {
        unsigned int opt_ac;
        unsigned int opt_value;

        if (opt_movei_right_shift_fold(c, &parsed, &opt_ac, &opt_value)) {
            opt_set_prev_immediate(c, opt_ac, opt_value);
            return 0;
        }
    }
    if (opt_movei_test_nonskip(c, &parsed)) {
        c->opt_skip_next &= ~DAS_OPT_GUARD_NEXT;
        return 0;
    }
    {
        unsigned int opt_ac;

        if (opt_movei_movn_fold(c, &parsed, &opt_ac)) {
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int opt_ac;
        unsigned int opcode;

        if (opt_movei_unary_immediate_fold(c, &parsed, &opt_ac, &opcode)) {
            opt_reset(c);
            return 0;
        }
    }
    {
        int fold;

        fold = opt_halfword_fold(c, &parsed);
        if (fold != DAS_OPT_FOLD_NONE) {
            opt_reset(c);
            return 0;
        }
    }
    if (opt_drop_line(c, &parsed))
        return 0;
#endif
    if (parsed.stmt == 0)
        return 0;
    switch (parsed.token) {
    case DAS_TOK_TEXT:
        *sec = DAS_SEC_TEXT;
        return 0;
    case DAS_TOK_DATA:
        *sec = DAS_SEC_DATA;
        return 0;
    case DAS_TOK_BSS:
        *sec = DAS_SEC_BSS;
        return 0;
    case DAS_TOK_PSECT:
        *sec = psect_to_sec(parsed.rest, *sec);
        return 0;
#ifndef DAS_NATIVE
    case DAS_TOK_ABI:
        return set_integer_abi(c, parsed.rest);
#endif
    case DAS_TOK_DIRECTIVE:
        /* .DIRECTIVE KL10 selects KL10 extended instruction syntax in
         * MACRO-10 input.  DAS already accepts those opcodes unless
         * explicitly restricted by -B/-K.  Validate the exact target
         * rather than ignoring arbitrary .DIRECTIVE operands.  This
         * does not claim that an assembled image ran on a KL10.
         */
        if (!streqi(parsed.key, "DIRECTIVE") ||
            !streqi(parsed.rest, "KL10") || das_strict_base) {
            fprintf(stderr, DAS_DIAG("das: bad directive\n",
                    "das: unsupported or conflicting .DIRECTIVE: %s\n"),
                    parsed.stmt);
            return 1;
        }
        return 0;
    case DAS_TOK_ENTRY:
        if (strlen(parsed.rest) > DAS_MAX_NAME) {
            fprintf(stderr, DAS_DIAG("das: long entry\n",
                "das: entry symbol name too long: %s\n"), parsed.rest);
            return 1;
        }
        strcopy(c->entry_name, parsed.rest, sizeof(c->entry_name));
#ifndef DAS_NATIVE
        if (c->object_mode && c->entry_name[0] != 0)
            (void)obj_global_add(c, c->entry_name);
#else
        if (c->object_mode && c->entry_name[0] != 0)
            c->obj_entry_symbol = obj_global_add(c, c->entry_name);
#endif
        return 0;
    case DAS_TOK_GLOBAL:
    case DAS_TOK_EXTERN:
#ifndef DAS_NATIVE
        if (c->object_mode && obj_parse_global_list(c, parsed.rest) != 0) {
            fprintf(stderr, "das: malformed global symbol list: %s\n",
                    parsed.rest);
            return 1;
        }
#else
        if (c->object_mode &&
            native_obj_global_list(c, parsed.rest) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad global\n",
                "das: malformed global symbol list: %s\n"),
                parsed.rest);
            return 1;
        }
#endif
        return 0;
    case DAS_TOK_WARNING:
        fprintf(stderr, DAS_DIAG("das: warning\n",
            "das: warning: %s\n"), parsed.rest);
        return 0;
    case DAS_TOK_ERROR:
        fprintf(stderr, DAS_DIAG("das: error\n",
            "das: error: %s\n"), parsed.rest);
        return 1;
    case DAS_TOK_ALIGN: {
        unsigned int padding;

        if (align_word_padding(c, parsed.rest,
                sec_base(c, *sec) + c->loc[*sec], c->loc[*sec], &padding) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad align\n", "das: malformed .align directive: %s\n"), parsed.stmt);
            return 1;
        }
        c->loc[*sec] += padding;
        return 0;
    }
    case DAS_TOK_ORG: {
        unsigned int target;
        unsigned int dot;

        dot = sec_base(c, *sec) + c->loc[*sec];
        if (org_word_target(c, parsed.rest, dot, c->loc[*sec], &target) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad org\n", "das: malformed or backward .org directive: %s\n"), parsed.stmt);
            return 1;
        }
        c->loc[*sec] = target;
        return 0;
    }
    case DAS_TOK_EQU:
    case DAS_TOK_SET:
        return pass1_assignment(c, &parsed,
            sec_base(c, *sec) + c->loc[*sec]);
    case DAS_TOK_NO_WORDS:
    case DAS_TOK_RADIX:
        return 0;
    case DAS_TOK_COMM:
    case DAS_TOK_LCOMM: {
        unsigned int words;
        struct sym oldsym;

        if (common_args(parsed.rest, name, sizeof(name), &words) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad common\n", "das: malformed common directive: %s\n"), parsed.stmt);
            return 1;
        }
        if (find_sym(c, name, &oldsym)) {
            fprintf(stderr, DAS_DIAG("das: dup common\n", "das: duplicate common symbol: %s\n"), name);
            return 1;
        }
        mark_symbol_visible(c, name);
        add_sym(c, name, DAS_SEC_BSS, c->loc[DAS_SEC_BSS]);
#ifndef DAS_NATIVE
        if (c->object_mode && parsed.token == DAS_TOK_COMM)
            (void)obj_global_add(c, name);
#else
        if (c->object_mode && parsed.token == DAS_TOK_COMM)
            (void)obj_global_add(c, name);
#endif
        c->loc[DAS_SEC_BSS] += words;
        return 0;
    }
    default:
        break;
    }
    {
#if DAS_ENABLE_OPTIMIZER
        unsigned int opt_ac;
        unsigned int opt_value;

        if (!opt_move_literal_immediate(&parsed, &opt_ac, &opt_value))
            scan_literals(c, &parsed);
#else
        scan_literals(c, &parsed);
#endif
    }
    nwords = parsed_word_count(c, &parsed,
        sec_base(c, *sec) + c->loc[*sec]);
    if (nwords < 0) {
        fprintf(stderr, DAS_DIAG("das: bad directive\n", "das: malformed directive: %s\n"), parsed.stmt);
        return 1;
    }
    c->loc[*sec] += (unsigned int)nwords;
#if DAS_ENABLE_OPTIMIZER
    opt_record_prev(c, &parsed);
#endif
    return 0;
}
#endif /* native stage */
#endif
#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int parse_point_position(struct asmctx *c, char *expr,
                                unsigned int dot, int *pos)
{
    das_word_t value;
    int reloc;

    if (eval_expr(c, expr, dot, &value, &reloc) != 0 || reloc != 0)
        return -1;
    if (value == DAS_WORD_MASK) {
        *pos = -1;
        return 0;
    }
    if (value > DAS_W(35))
        return -1;
    *pos = (int)value;
    return 0;
}

static int parse_point_word(struct asmctx *c, char *q, unsigned int dot,
                            das_word_t *w, int *reloc)
{
    char *a, *b, *d;
    unsigned int size;
    int pos;
    unsigned int yy;
    int r, ind, xr;

    if (!split2(q, &a, &b))
        return -1;
    if (split2(b, &b, &d)) {
        if (!*d || parse_point_position(c, d, dot, &pos) != 0)
            return -1;
    } else {
        rtrim(b);
        pos = -1;
    }
    if (!*a || !*b || eval_abs_u(c, a, dot, DAS_W(077), &size) != 0)
        return -1;
    if (parse_ea(c, b, dot, &yy, &ind, &xr, &r)) return -1;
    *w = das_mask36(((das_word_t)(35 - pos) << 30) |
        ((das_word_t)size << 24) | ((das_word_t)(ind & 1) << 22) |
        ((das_word_t)(xr & 017) << 18) | (das_word_t)(yy & DAS_HALF_MASK));
    *reloc = r;
    return 0;
}
#endif /* native stage */
/* Global addresses occupy the low 30 bits of a word, not an RH18.
 * DXR and the resident assembler have no global relocation format.
 * Absolute global words need no relocation; symbolic ones require DOBJ2.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int global_address(struct asmctx *c, das_word_t y, int reloc)
{
    if (das_strict_base || (!reloc && y > DAS_ADDR30_MASK)) {
        fprintf(stderr, DAS_DIAG("das: global address\n",
            "das: global address out of range or unavailable in base mode\n"));
        return -1;
    }
    if (reloc) {
#ifndef DAS_NATIVE
        if (c->object_mode &&
            (c->eval_reloc_kind == DAS_OBJ_RELOC_LOCAL_RH18 ||
             c->eval_reloc_kind == DAS_OBJ_RELOC_SYMBOL_RH18)) {
            c->eval_reloc_kind = c->eval_reloc_kind ==
                DAS_OBJ_RELOC_LOCAL_RH18 ? DAS_OBJ_RELOC_LOCAL_ADDR30 :
                DAS_OBJ_RELOC_SYMBOL_ADDR30;
            c->eval_lh_reloc_kind = 0;
        } else
#endif
        {
            fprintf(stderr, DAS_DIAG("das: global relocation\n",
                "das: global relocation requires host DOBJ2 output\n"));
            return -1;
        }
    }
#ifndef DAS_NATIVE
    if (c->object_mode) {
        if (c->obj_extended == 2) {
            fprintf(stderr, "das: cannot mix DOBJ2 and DOBJ3 relocations\n");
            return -1;
        }
        c->obj_extended = 1;
    }
#endif
    return 0;
}

static int parse_giw_word(struct asmctx *c, char *q, unsigned int dot,
                          das_word_t *w, int *reloc)
{
    if (!*skipws(q) || eval_expr_octal(c, q, dot, w, reloc) ||
        global_address(c, *w, *reloc))
        return -1;
    *w &= DAS_ADDR30_MASK;
    return 0;
}
static int parse_exind_word(struct asmctx *c, char *q, unsigned int dot,
                            das_word_t *w, int *reloc)
{
    char *p;
    char *a;
    char *b;
    char *end;
    das_word_t ind;
    das_word_t xr;
    das_word_t y;
    int r1;
    int r2;
    int r3;

    q = skipws(q);
    if (*q != '(')
        return -1;
    q++;
    end = strrchr(q, ')');
    if (end == 0)
        return -1;
    *end++ = 0;
    if (*skipws(end) != 0)
        return -1;
    p = q;
    a = strchr(p, ',');
    if (a == 0)
        return -1;
    *a++ = 0;
    b = strchr(a, ',');
    if (b == 0)
        return -1;
    *b++ = 0;
    if (strchr(b, ',') != 0)
        return -1;
    rtrim(p);
    rtrim(a);
    rtrim(b);
    if (eval_expr(c, p, dot, &ind, &r1) != 0 ||
        eval_expr(c, a, dot, &xr, &r2) != 0 ||
        eval_expr(c, b, dot, &y, &r3) != 0)
        return -1;
    if (r1 || r2) {
        fprintf(stderr, DAS_DIAG("das: reloc EXIND\n",
            "das: relocation in %%EXIND control fields is unsupported\n"));
        return -1;
    }
    if (ind > DAS_W(1) || xr > DAS_W(017) || global_address(c, y, r3)) {
        fprintf(stderr, DAS_DIAG("das: bad EXIND\n",
            "das: %%EXIND field out of range\n"));
        return -1;
    }
    *w = ((ind & DAS_W(1)) << 34) |
         ((xr & DAS_W(017)) << 30) |
         (y & DAS_ADDR30_MASK);
    *reloc = r3;
    return 0;
}
#endif /* native stage */
/* All 26 architectural selectors are contiguous, including the five
 * before-first-byte selectors. Preserve the selector verbatim. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int parse_owgbp_word(struct asmctx *c, char *q, unsigned int dot,
                             das_word_t *w, int *reloc)
{
    char *a, *b;
    das_word_t sel;
    int r;

    q = skipws(q);
    if (!split2(q, &a, &b) || !*a ||
        eval_expr_octal(c, a, dot, &sel, &r))
        return -1;
    if (r || sel < DAS_W(045) || sel > DAS_W(076)) {
        fprintf(stderr, DAS_DIAG("das: bad owgbp\n",
            "das: unknown or relocatable OWGBP selector\n"));
        return -1;
    }
    b = skipws(b);
    if (pref_i(b, "GIW", 3) && isspace((unsigned char)b[3]))
        b = skipws(b + 3);
    if (parse_giw_word(c, b, dot, w, reloc))
        return -1;
    *w |= sel << 30;
    return 0;
}
#endif /* native stage */
#ifndef DAS_NATIVE
/* Software-tagged global address, not a hardware byte pointer.  Keep
 * the six-bit tag independent of the signed ADDR30 relocation addend.
 * Parentheses protect the comma in .long lists and literal pools. */
static int parse_gaddr_word(struct asmctx *c, char *q, unsigned int dot,
                             das_word_t *w, int *reloc)
{
    char *a;
    char *b;
    char *end;
    das_word_t tag;
    int r;

    q = skipws(q);
    if (*q++ != '(')
        return -1;
    end = strrchr(q, ')');
    if (!end || *skipws(end + 1))
        return -1;
    *end = 0;
    if (!split2(q, &a, &b) || !*a ||
        eval_expr_octal(c, a, dot, &tag, &r) || r || tag > DAS_W(077)) {
        fprintf(stderr, "das: %%GADDR requires an absolute six-bit tag\n");
        return -1;
    }
    if (parse_giw_word(c, b, dot, w, reloc))
        return -1;
    *w |= tag << 30;
    return 0;
}
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2 || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int write_words_host(FILE *f, const das_word_t *words,
                            unsigned int count)
{
#ifdef DAS_NATIVE
#if !defined(DAS_NATIVE_PHASE1_ONLY)
    /* The output stream and scratch wordfiles share the same native
     * partial-write contract, including short writes and errors. */
    return wordfile_transfer(f, (das_word_t *)words, count, 1);
#else
    /* Phase 1 retains the smaller direct writer; sharing this third
     * caller increases its native image even though phase 2 shrinks. */
    while (count != 0U) {
        int rc;

        rc = dsys_write_words(f->fd, (kword_t *)words, count);
        if (rc <= 0)
            return -1;
        words += (unsigned int)rc;
        count -= (unsigned int)rc;
    }
    return 0;
#endif
#else
    unsigned char raw[DAS_OUTPUT_BUFFER_WORDS * 8U];

    while (count != 0U) {
        unsigned int chunk;
        unsigned int n;
        unsigned int i;

        chunk = count > DAS_OUTPUT_BUFFER_WORDS ?
            DAS_OUTPUT_BUFFER_WORDS : count;
        for (n = 0U; n < chunk; n++) {
            das_word_t value;

            value = words[n] & DAS_WORD_MASK;
            for (i = 0U; i < 8U; i++) {
                raw[n * 8U + i] =
                    (unsigned char)(value & DAS_W(0377));
                value >>= 8U;
            }
        }
        if (fwrite(raw, 8U, chunk, f) != chunk)
            return -1;
        words += chunk;
        count -= chunk;
    }
    return 0;
#endif
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int output_seek_raw(struct das_output *out, unsigned int pos)
{
    long off;

    if (out->word_pos == pos)
        return 0;
#ifdef DAS_NATIVE
    off = (long)pos;
#else
    off = (long)pos * 8L;
#endif
    if (fseek(out->file, off, SEEK_SET) != 0)
        return -1;
    out->word_pos = pos;
    return 0;
}
#endif /* native stage */

#ifdef DAS_NATIVE
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int output_flush(struct das_output *out)
{
    if (out->buffer_count == 0U)
        return 0;
    if (output_seek_raw(out, out->buffer_first) != 0)
        return -1;
    if (write_words_host(out->file, out->buffer,
            out->buffer_count) != 0)
        return -1;
    out->word_pos = out->buffer_first + out->buffer_count;
    out->buffer_count = 0U;
    return 0;
}

static int output_queue(struct das_output *out, unsigned int pos,
                        das_word_t word)
{
    if (out->buffer_count != 0U &&
        (pos != out->buffer_first + out->buffer_count ||
         out->buffer_count >= DAS_OUTPUT_BUFFER_WORDS)) {
        if (output_flush(out) != 0)
            return -1;
    }
    if (out->buffer_count == 0U)
        out->buffer_first = pos;
    out->buffer[out->buffer_count++] = word & DAS_WORD_MASK;
    return 0;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static void output_object_location(struct das_output *out, unsigned int off,
                                   int *loc_sec, unsigned int *loc_off)
{
    struct asmctx *c;

    c = out->ctx;
    if (off < text_total(c)) {
        *loc_sec = DAS_SEC_TEXT;
        *loc_off = off;
    } else {
        *loc_sec = DAS_SEC_DATA;
        *loc_off = off - text_total(c);
    }
}
#endif /* native stage */

#ifndef DAS_NATIVE
static int obj_reloc_at_output(struct das_output *out,
                               const struct das_obj_reloc *r,
                               unsigned int off)
{
    int loc_sec;
    unsigned int loc_off;

    output_object_location(out, off, &loc_sec, &loc_off);
    return r->loc_sec == loc_sec && r->offset == loc_off;
}

static void obj_reloc_remove_output(struct das_output *out, unsigned int off)
{
    struct asmctx *c;
    unsigned int i;
    unsigned int dst;

    c = out->ctx;
    dst = 0U;
    for (i = 0U; i < c->obj_reloc_count; i++) {
        if (obj_reloc_at_output(out, &c->obj_relocs[i], off))
            continue;
        if (dst != i)
            c->obj_relocs[dst] = c->obj_relocs[i];
        dst++;
    }
    c->obj_reloc_count = dst;
}

static int obj_reloc_present_output(struct das_output *out, unsigned int off)
{
    struct asmctx *c;
    unsigned int i;

    c = out->ctx;
    for (i = 0U; i < c->obj_reloc_count; i++) {
        if (obj_reloc_at_output(out, &c->obj_relocs[i], off))
            return 1;
    }
    return 0;
}

static int obj_reloc_same_output(struct das_output *out,
                                 unsigned int aoff, unsigned int boff)
{
    struct asmctx *c;
    const struct das_obj_reloc *a[2];
    const struct das_obj_reloc *b[2];
    unsigned int na;
    unsigned int nb;
    unsigned int i;

    c = out->ctx;
    na = 0U;
    nb = 0U;
    for (i = 0U; i < c->obj_reloc_count; i++) {
        if (obj_reloc_at_output(out, &c->obj_relocs[i], aoff)) {
            if (na >= 2U)
                return 0;
            a[na++] = &c->obj_relocs[i];
        }
        if (obj_reloc_at_output(out, &c->obj_relocs[i], boff)) {
            if (nb >= 2U)
                return 0;
            b[nb++] = &c->obj_relocs[i];
        }
    }
    if (na != nb)
        return 0;
    for (i = 0U; i < na; i++) {
        if (a[i]->type != b[i]->type ||
            a[i]->target_sec != b[i]->target_sec ||
            a[i]->symbol != b[i]->symbol ||
            a[i]->addend != b[i]->addend)
            return 0;
    }
    return 1;
}
#endif

/* A legacy full data word may deliberately pack metadata in its LH.
 * This interpretation is not valid for an explicit EA or LH/RH operand. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static das_word_t packed_rh_addend(struct asmctx *c, das_word_t addend)
{
    if (c->eval_packed_rh && !DAS_ADDEND18_OK(addend))
        return (das_word_t)DAS_MASK18(addend);
    return addend;
}

static int output_object_relocate_word(struct das_output *out,
                                       unsigned int off,
                                       das_word_t *word, int reloc)
{
    struct asmctx *c;
    int loc_sec;
    unsigned int loc_off;
    int target_sec;
    das_word_t addend;
    int had_lh_reloc;
    int had_rh_reloc;

    if (!reloc)
        return 0;
    c = out->ctx;
    output_object_location(out, off, &loc_sec, &loc_off);
    target_sec = c->eval_target_sec;
    addend = c->eval_addend;
    if (c->eval_reloc_kind == DAS_OBJ_RELOC_WORD36) {
        if (obj_reloc_add(c, loc_sec, loc_off, DAS_OBJ_RELOC_WORD36,
                target_sec, c->eval_symbol, addend) != 0)
            return -1;
        *word = DAS_W(0);
        return 0;
    }
#ifndef DAS_NATIVE
    if (c->eval_reloc_kind == DAS_OBJ_RELOC_LOCAL_ADDR30 ||
        c->eval_reloc_kind == DAS_OBJ_RELOC_SYMBOL_ADDR30) {
        if (c->eval_reloc_kind == DAS_OBJ_RELOC_LOCAL_ADDR30) {
            if (target_sec < DAS_SEC_TEXT || target_sec > DAS_SEC_BSS)
                return -1;
            addend = das_mask36(addend - sec_base(c, target_sec));
        }
        if (addend > DAS_ADDR30_MASK &&
            das_mask36(DAS_W(0) - addend) > DAS_ADDR30_MASK) {
            fprintf(stderr, "das: global relocation addend out of range\n");
            return -1;
        }
        if (obj_reloc_add(c, loc_sec, loc_off, c->eval_reloc_kind,
                target_sec, c->eval_symbol, addend) != 0)
            return -1;
        *word &= ~DAS_ADDR30_MASK;
        return 0;
    }
#endif
    had_lh_reloc = c->eval_lh_reloc_kind != 0;
    had_rh_reloc = 0;
    if (had_lh_reloc) {
        int ltype;
        int ltarget;
        das_word_t laddend;
        unsigned int lsymbol;

        ltype = c->eval_lh_reloc_kind == DAS_OBJ_RELOC_LOCAL_RH18 ?
            DAS_OBJ_RELOC_LOCAL_LH18 : DAS_OBJ_RELOC_SYMBOL_LH18;
        ltarget = c->eval_lh_target_sec;
        laddend = c->eval_lh_addend;
        lsymbol = c->eval_lh_symbol;
        if (c->eval_lh_reloc_kind == DAS_OBJ_RELOC_LOCAL_RH18) {
            if (ltarget < DAS_SEC_TEXT || ltarget > DAS_SEC_BSS)
                return -1;
            laddend = das_mask36(laddend -
                (das_word_t)sec_base(c, ltarget));
        }
        if (obj_reloc_add(c, loc_sec, loc_off, ltype, ltarget,
                lsymbol, laddend) != 0)
            return -1;
        *word &= (das_word_t)DAS_HALF_MASK;
        c->eval_lh_reloc_kind = 0;
    }
    if (c->eval_reloc_kind == DAS_OBJ_RELOC_LOCAL_RH18) {
        if (target_sec < DAS_SEC_TEXT || target_sec > DAS_SEC_BSS)
            return -1;
        addend = das_mask36(addend - (das_word_t)sec_base(c, target_sec));
        if (obj_reloc_add(c, loc_sec, loc_off,
                DAS_OBJ_RELOC_LOCAL_RH18, target_sec, 0U,
                packed_rh_addend(c, addend)) != 0)
            return -1;
        had_rh_reloc = 1;
    } else if (c->eval_reloc_kind == DAS_OBJ_RELOC_SYMBOL_RH18) {
        if (obj_reloc_add(c, loc_sec, loc_off,
                DAS_OBJ_RELOC_SYMBOL_RH18, DAS_SEC_ABS,
                c->eval_symbol, packed_rh_addend(c, addend)) != 0)
            return -1;
        had_rh_reloc = 1;
    } else if (!had_lh_reloc) {
        fprintf(stderr, DAS_DIAG("das: obj reloc\n",
            "das: object relocation metadata lost\n"));
        return -1;
    }
    if (had_rh_reloc)
        *word &= ~((das_word_t)DAS_HALF_MASK);
    return 0;
}
#endif /* native stage */

#if DAS_ENABLE_OPTIMIZER
#ifdef DAS_NATIVE
/* Keep the native optimizer on the existing bitmap operations with no new
 * resident helper code or state.  DOBJ exists only in the host build. */
#define output_reloc_present(out, off) \
    das_bitmap_get((out)->relmap, (off))
#define output_reloc_same(out, aoff, boff) \
    (das_bitmap_get((out)->relmap, (aoff)) == \
     das_bitmap_get((out)->relmap, (boff)))
#else
static int output_reloc_present(struct das_output *out, unsigned int off)
{
    if (out->object_mode)
        return obj_reloc_present_output(out, off);
    return das_bitmap_get(out->relmap, off);
}

static int output_reloc_same(struct das_output *out,
                             unsigned int aoff, unsigned int boff)
{
    if (out->object_mode)
        return obj_reloc_same_output(out, aoff, boff);
    return das_bitmap_get(out->relmap, aoff) ==
        das_bitmap_get(out->relmap, boff);
}
#endif
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int output_emit(struct das_output *out, unsigned int off,
                       das_word_t word, int reloc)
{
    if (off >= out->image_words)
        return -1;
#ifdef DAS_NATIVE
    if (out->object_mode && reloc &&
        output_object_relocate_word(out, off, &word, reloc) != 0)
        return -1;
    if (output_queue(out, off + out->header_words, word) != 0)
        return -1;
#else
    if (out->object_mode && reloc) {
        if (output_object_relocate_word(out, off, &word, reloc) != 0)
            return -1;
    }
    if (output_seek_raw(out, off + out->header_words) != 0)
        return -1;
    if (write_words_host(out->file, &word, 1U) != 0)
        return -1;
    out->word_pos++;
#endif
    if (reloc) {
#if defined(DAS_NATIVE) && !defined(DAS_NATIVE_PHASE1_ONLY)
        if (!out->object_mode) {
            unsigned int index;
            das_word_t bits;

            /* Retain the native scratch-backed DXR relocation bitmap. */
            index = off / 36U;
            if (wordfile_read(out->relmap_spill, index, &bits, 1U) != 0)
                return -1;
            bits |= DAS_W(1) << (35U - (off % 36U));
            if (wordfile_seek(out->relmap_spill, index) != 0 ||
                wordfile_write(out->relmap_spill, &bits, 1U) != 0)
                return -1;
        }
#elif !defined(DAS_NATIVE)
        if (!out->object_mode)
            das_bitmap_set(out->relmap, off);
#endif
    }
    return 0;
}
#endif /* native stage */

#if DAS_ENABLE_OPTIMIZER
static int output_read_word(struct das_output *out, unsigned int off,
                            das_word_t *word)
{
#ifdef DAS_NATIVE
    unsigned int pos;
    unsigned int index;

    pos = off + out->header_words;
    if (out->buffer_count == 0U || pos < out->buffer_first ||
        pos >= out->buffer_first + out->buffer_count)
        return -1;
    index = pos - out->buffer_first;
    *word = out->buffer[index] & DAS_WORD_MASK;
#else
    unsigned char raw[8];
    unsigned int i;

    if (output_seek_raw(out, off + out->header_words) != 0)
        return -1;
    /*
     * The host output is an update stream (w+b).  Optimizer peepholes read
     * previously emitted words and can then resume a sequential write at the
     * cached current offset.  ISO C requires a positioning operation when
     * changing direction on an update stream.  Do it around these uncommon
     * optimizer reads rather than forcing a seek for every emitted word.
     */
    if (fseek(out->file, 0L, SEEK_CUR) != 0)
        return -1;
    if (fread(raw, 8U, 1U, out->file) != 1U)
        return -1;
    out->word_pos = off + out->header_words + 1U;
    if (fseek(out->file, 0L, SEEK_CUR) != 0)
        return -1;
    *word = DAS_W(0);
    for (i = 0U; i < 8U; i++)
        *word |= ((das_word_t)raw[i]) << (i * 8U);
    *word &= DAS_WORD_MASK;
#endif
    return 0;
}

static int output_replace_word(struct das_output *out, unsigned int off,
                               das_word_t word)
{
#ifdef DAS_NATIVE
    unsigned int pos;
    unsigned int index;

    pos = off + out->header_words;
    if (out->buffer_count == 0U || pos < out->buffer_first ||
        pos >= out->buffer_first + out->buffer_count)
        return -1;
    index = pos - out->buffer_first;
    out->buffer[index] = word & DAS_WORD_MASK;
#else
    if (output_seek_raw(out, off + out->header_words) != 0)
        return -1;
    if (write_words_host(out->file, &word, 1U) != 0)
        return -1;
    out->word_pos = off + out->header_words + 1U;
#endif
    return 0;
}

static int output_replace_word_reloc(struct das_output *out, unsigned int off,
                                     das_word_t word, int reloc)
{
#ifndef DAS_NATIVE
    if (out->object_mode) {
        obj_reloc_remove_output(out, off);
        if (reloc && output_object_relocate_word(out, off, &word, reloc) != 0)
            return -1;
        return output_replace_word(out, off, word);
    }
#endif
    if (output_replace_word(out, off, word) != 0)
        return -1;
    if (reloc)
        das_bitmap_set(out->relmap, off);
    else
        das_bitmap_clear(out->relmap, off);
    return 0;
}

static int output_reopcode(struct das_output *out, unsigned int off,
                           unsigned int opcode)
{
    das_word_t word;
#ifdef DAS_NATIVE
    unsigned int pos;
    unsigned int index;

    pos = off + out->header_words;
    if (out->buffer_count == 0U || pos < out->buffer_first ||
        pos >= out->buffer_first + out->buffer_count)
        return -1;
    index = pos - out->buffer_first;
    word = out->buffer[index];
    out->buffer[index] = (word & DAS_W(0777777777)) |
        ((das_word_t)(opcode & 0777U) << 27);
#else
    unsigned char raw[8];
    unsigned int i;

    if (output_seek_raw(out, off + out->header_words) != 0)
        return -1;
    if (fread(raw, 8U, 1U, out->file) != 1U)
        return -1;
    out->word_pos = off + out->header_words + 1U;
    word = DAS_W(0);
    for (i = 0U; i < 8U; i++)
        word |= ((das_word_t)raw[i]) << (i * 8U);
    word = (word & DAS_W(0777777777)) |
        ((das_word_t)(opcode & 0777U) << 27);
    if (output_seek_raw(out, off + out->header_words) != 0)
        return -1;
    if (write_words_host(out->file, &word, 1U) != 0)
        return -1;
    out->word_pos = off + out->header_words + 1U;
#endif
    return 0;
}
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int output_emit_zeros(struct das_output *out, unsigned int off,
                             unsigned int count)
{
    while (count != 0U) {
        if (output_emit(out, off, DAS_W(0), 0) != 0)
            return -1;
        off++;
        count--;
    }
    return 0;
}
#endif /* native stage */


#if defined(DAS_NATIVE) && !defined(DAS_NATIVE_PHASE1_ONLY)
/* DOBJ1 native output uses the same five-word format as host DAS.  Symbol
 * definitions are streamed in stable global-index order from symbol spill,
 * followed by relocation triples from the separate relocation scratch. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
static das_word_t native_obj_magic(int extended)
{
    const char *text = extended == 2 ? "DOBJ3 " : "DOBJ1 ";
    das_word_t word;
    unsigned int i;

    word = DAS_W(0);
    for (i = 0U; i < 6U; ++i)
        word = (word << 6U) |
            (das_word_t)(((unsigned int)text[i] - 040U) & 077U);
    return word & DAS_WORD_MASK;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2
static int output_begin_object(struct das_output *out, FILE *file,
                               struct asmctx *c, unsigned int image_words)
{
    das_word_t header[5];

    memset(out, 0, sizeof(*out));
    memset(header, 0, sizeof(header));
    out->file = file;
    out->ctx = c;
    out->object_mode = 1;
    out->header_words = 5U;
    out->image_words = image_words;
    out->buffer = das_native_output_buffer;
    if (write_words_host(file, header, 5U) != 0)
        return -1;
    out->word_pos = 5U;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
static int output_finish_object(struct das_output *out)
{
    struct asmctx *c;
    das_word_t header[5];
    das_word_t record[DAS_SYM_RECORD_WORDS];
    das_word_t name_words[DAS_SYM_NAME_WORDS];
    struct sym marker;
    struct sym definition;
    das_word_t symbol_head;
    das_word_t value;
    unsigned int i;
    unsigned int count;
    unsigned int len;
    unsigned int nwords;
    unsigned int copied;
    unsigned int chunk;
    int kind;
    int sec;

    c = out->ctx;
    if (output_flush(out) != 0 ||
        output_seek_raw(out, out->header_words + out->image_words) != 0)
        return -1;
    count = 0U;
    for (i = 0U; i < c->sym_store.records; ++i) {
        if (wordfile_read(&c->sym_store.spill,
                i * DAS_SYM_RECORD_WORDS, record,
                DAS_SYM_RECORD_WORDS) != 0)
            return -1;
        if (((record[2] >> 18U) & DAS_W(037)) != DAS_SYM_KIND_VIS)
            continue;
        sym_record_unpack(record, &marker);
        if (record[1] != native_obj_hash(marker.name))
            continue;
        count++;
        if ((unsigned int)marker.off != count ||
            count > c->obj_global_count)
            return -1;
        if (find_sym(c, marker.name, &definition)) {
            if (!resolve_set_symbol(c, &definition) ||
                (definition.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_REL) {
                fprintf(stderr, DAS_DIAG("das: bad export\n",
                    "das: cannot export unresolved assignment %s\n"), marker.name);
                return -1;
            }
            kind = 1;
            sec = definition.sec & DAS_SYM_SEC_MASK;
            value = definition.off;
        } else {
            kind = 2;
            sec = DAS_SEC_ABS;
            value = DAS_W(0);
        }
        len = (unsigned int)strlen(marker.name);
        nwords = (len + 3U) / 4U;
        symbol_head = DAS_WORD(((unsigned int)kind << 15U) |
            ((unsigned int)sec << 12U) | (len & 077U), 0U);
        pack_text_words(name_words, nwords, marker.name, len);
        if (write_words_host(out->file, &symbol_head, 1U) != 0 ||
            write_words_host(out->file, &value, 1U) != 0 ||
            write_words_host(out->file, name_words, nwords) != 0)
            return -1;
        out->word_pos += 2U + nwords;
    }
    if (count != c->obj_global_count)
        return -1;

    /* Source sections may interleave; literals finish TEXT after DATA.
     * Scan the disk stream once per section, using the existing buffer.
     * Native object mode does not rewrite or move earlier sites. */
    if (c->obj_extended == 2) {
        for (sec = DAS_SEC_TEXT; sec <= DAS_SEC_DATA; ++sec) {
            for (copied = 0U; copied < c->obj_reloc_spill.words; copied += 3U) {
                if (wordfile_read(&c->obj_reloc_spill, copied,
                        das_native_output_buffer, 3U) != 0)
                    return -1;
                if ((int)(das_native_output_buffer[0] >> 33U) != sec)
                    continue;
                if (write_words_host(out->file, das_native_output_buffer, 3U) != 0)
                    return -1;
                out->word_pos += 3U;
            }
        }
    } else {
        copied = 0U;
        while (copied < c->obj_reloc_spill.words) {
            chunk = c->obj_reloc_spill.words - copied;
            if (chunk > DAS_OUTPUT_BUFFER_WORDS)
                chunk = DAS_OUTPUT_BUFFER_WORDS;
            if (wordfile_read(&c->obj_reloc_spill, copied,
                    das_native_output_buffer, chunk) != 0 ||
                write_words_host(out->file, das_native_output_buffer,
                    chunk) != 0)
                return -1;
            out->word_pos += chunk;
            copied += chunk;
        }
    }
    if (c->obj_reloc_spill.words != c->obj_reloc_count * 3U)
        return -1;
    header[0] = native_obj_magic(c->obj_extended);
    header[1] = DAS_WORD(text_total(c), c->loc[DAS_SEC_DATA]);
    header[2] = DAS_WORD(c->loc[DAS_SEC_BSS], c->obj_global_count);
    header[3] = DAS_WORD(c->obj_reloc_count, 0U);
    header[4] = DAS_WORD(0U, c->obj_entry_symbol);
    if (output_seek_raw(out, 0U) != 0 ||
        write_words_host(out->file, header, 5U) != 0)
        return -1;
    return fflush(out->file) == 0 ? 0 : -1;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE) && !defined(DAS_PHASE2_PROGRAM)
static das_word_t dobj_magic_word(const char *text)
{
    das_word_t w;
    unsigned int i;
    unsigned int ch;

    w = DAS_W(0);
    for (i = 0U; i < 6U; i++) {
        ch = (unsigned int)(unsigned char)text[i];
        if (ch < 040U || ch > 0137U)
            ch = 040U;
        w = (w << 6U) | (das_word_t)((ch - 040U) & 077U);
    }
    return w & DAS_WORD_MASK;
}

static int dobj_write_name(FILE *f, const char *name)
{
    unsigned int len;
    unsigned int pos;

    len = (unsigned int)strlen(name);
    pos = 0U;
    while (pos < len) {
        das_word_t w;
        unsigned int slot;
        unsigned int ch;

        w = DAS_W(0);
        for (slot = 0U; slot < 4U && pos < len; slot++, pos++) {
            ch = (unsigned int)(unsigned char)name[pos] & 0177U;
            if (slot == 0U)
                w |= (das_word_t)ch << 27U;
            else if (slot == 1U)
                w |= (das_word_t)ch << 18U;
            else if (slot == 2U)
                w |= (das_word_t)ch << 9U;
            else
                w |= (das_word_t)ch;
        }
        if (write_words_host(f, &w, 1U) != 0)
            return -1;
    }
    return 0;
}

static int output_begin_object(struct das_output *out, FILE *file,
                               struct asmctx *c, unsigned int image_words)
{
    das_word_t zero[5];

    memset(out, 0, sizeof(*out));
    memset(zero, 0, sizeof(zero));
    out->file = file;
    out->ctx = c;
    out->object_mode = 1;
    out->header_words = 5U;
    out->image_words = image_words;
    if (write_words_host(file, zero, 5U) != 0)
        return -1;
    out->word_pos = 5U;
    return 0;
}

static int word36_reloc_order(const void *av, const void *bv)
{
    const struct das_obj_reloc *a = av, *b = bv;
    if (a->loc_sec != b->loc_sec)
        return a->loc_sec - b->loc_sec;
    if (a->offset != b->offset)
        return a->offset < b->offset ? -1 : 1;
    return 0;
}

static int output_finish_object(struct das_output *out)
{
    struct asmctx *c;
    das_word_t h[5];
    unsigned int i;
    unsigned int entry_symbol;

    c = out->ctx;
    if (output_seek_raw(out, out->header_words + out->image_words) != 0)
        return -1;
    for (i = 0U; i < c->obj_global_count; i++) {
        struct sym sym;
        das_word_t s0;
        das_word_t value;
        int kind;
        int sec;
        unsigned int len;

        if (find_sym(c, c->obj_globals[i].name, &sym)) {
            if (!resolve_set_symbol(c, &sym) ||
                (sym.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_REL) {
                fprintf(stderr, DAS_DIAG("das: bad export\n",
                    "das: cannot export unresolved assignment %s\n"),
                    c->obj_globals[i].name);
                return -1;
            }
            kind = 1;
            sec = sym.sec & DAS_SYM_SEC_MASK;
            value = sym.off;
        } else {
            kind = 2;
            sec = DAS_SEC_ABS;
            value = DAS_W(0);
        }
        len = (unsigned int)strlen(c->obj_globals[i].name);
        s0 = DAS_WORD(((unsigned int)kind << 15U) |
                      ((unsigned int)sec << 12U) | (len & 077U), 0U);
        if (write_words_host(out->file, &s0, 1U) != 0 ||
            write_words_host(out->file, &value, 1U) != 0 ||
            dobj_write_name(out->file, c->obj_globals[i].name) != 0)
            return -1;
    }
    if (c->obj_extended == 2 && c->obj_reloc_count > 1U)
        qsort(c->obj_relocs, c->obj_reloc_count,
              sizeof(*c->obj_relocs), word36_reloc_order);
    for (i = 0U; i < c->obj_reloc_count; i++) {
        struct das_obj_reloc *r;
        das_word_t r0;
        das_word_t r1;

        r = &c->obj_relocs[i];
        r0 = DAS_WORD(((unsigned int)r->loc_sec << 15U) |
                      ((unsigned int)r->type << 12U) |
                      ((unsigned int)r->target_sec << 9U), r->offset);
        r1 = DAS_WORD(0U, r->symbol);
        if (write_words_host(out->file, &r0, 1U) != 0 ||
            write_words_host(out->file, &r1, 1U) != 0 ||
            write_words_host(out->file, &r->addend, 1U) != 0)
            return -1;
    }
    entry_symbol = c->entry_name[0] != 0 ?
        obj_global_find(c, c->entry_name) : 0U;
    h[0] = dobj_magic_word(c->obj_extended == 2 ? "DOBJ3 " :
        c->obj_extended == 1 ? "DOBJ2 " : "DOBJ1 ");
    /* The A suffix makes unaware readers reject the extension. */
    if (c->integer_abi != 0U)
        h[0] |= (das_word_t)('A' - ' ');
    h[1] = DAS_WORD(text_total(c), c->loc[DAS_SEC_DATA]);
    h[2] = DAS_WORD(c->loc[DAS_SEC_BSS], c->obj_global_count);
    h[3] = DAS_WORD(c->obj_reloc_count, c->integer_abi);
    h[4] = DAS_WORD(0U, entry_symbol);
    if (output_seek_raw(out, 0U) != 0)
        return -1;
    if (write_words_host(out->file, h, 5U) != 0)
        return -1;
    return fflush(out->file) == 0 ? 0 : -1;
}
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2
static int output_begin(struct das_output *out, FILE *file,
                        unsigned int entry, unsigned int image_words,
                        unsigned int bss_words,
                        das_word_t *relmap,
                        unsigned int relmap_words)
{
    das_word_t header[2];

    memset(out, 0, sizeof(*out));
    out->file = file;
    out->ctx = 0;
    out->object_mode = 0;
    out->header_words = 2U;
    out->relmap = relmap;
    out->relmap_words = relmap_words;
    out->image_words = image_words;
#ifdef DAS_NATIVE
    out->buffer = das_native_output_buffer;
#endif
    header[0] = DAS_WORD(DAS_MAGIC_DXR, entry);
    header[1] = DAS_WORD(image_words, bss_words);
    if (write_words_host(file, header, 2U) != 0)
        return -1;
    out->word_pos = 2U;
    return 0;
}
#endif /* native stage */

#if defined(DAS_NATIVE) && !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2
static int output_begin_reloc_spill(struct das_output *out,
                                    struct das_wordfile *wf)
{
    unsigned int left;

    out->relmap_spill = wf;
    /* The existing word-output queue is idle until pass 2 starts. Reuse it
     * to initialize the complete bitmap without a resident-sized array. */
    memset(das_native_output_buffer, 0,
           sizeof(das_native_output_buffer));
    left = out->relmap_words;
    while (left != 0U) {
        unsigned int chunk;

        chunk = left > DAS_OUTPUT_BUFFER_WORDS ?
            DAS_OUTPUT_BUFFER_WORDS : left;
        if (wordfile_append(wf, das_native_output_buffer, chunk) != 0)
            return -1;
        left -= chunk;
    }
    return 0;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
static int output_finish(struct das_output *out)
{
#ifdef DAS_NATIVE
    if (output_flush(out) != 0)
        return -1;
#endif
    if (output_seek_raw(out, 2U + out->image_words) != 0)
        return -1;
#if defined(DAS_NATIVE) && !defined(DAS_NATIVE_PHASE1_ONLY)
    {
        unsigned int pos;

        pos = 0U;
        while (pos < out->relmap_words) {
            unsigned int chunk;

            chunk = out->relmap_words - pos;
            if (chunk > DAS_OUTPUT_BUFFER_WORDS)
                chunk = DAS_OUTPUT_BUFFER_WORDS;
            if (wordfile_read(out->relmap_spill, pos,
                    das_native_output_buffer, chunk) != 0 ||
                write_words_host(out->file, das_native_output_buffer,
                    chunk) != 0)
                return -1;
            pos += chunk;
        }
    }
#else
    if (write_words_host(out->file, out->relmap,
            out->relmap_words) != 0)
        return -1;
#endif
    out->word_pos += out->relmap_words;
    return fflush(out->file) == 0 ? 0 : -1;
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int emit_byte_directive(struct asmctx *c, char *p, unsigned int dot,
                               struct das_output *out,
                               unsigned int maxwords)
{
    char *q, *e;
    int size, used;
    unsigned int wi;
    das_word_t word, v, mask;
    int r;
    char save;

    used = 0;
    wi = 0U;
    word = DAS_W(0);
    if (byte_begin(c, p, dot, &q, &size) != 0) return -1;
    while (*skipws(q)) {
        if (byte_size_prefix(c, &q, dot + wi, &size) != 0) return -1;
        e = byte_field_end(q);
        if (e == q) return -1;
        /* Preserve the delimiter: an adjacent (width) belongs to the
         * next field, not to the current expression. */
        save = *e;
        *e = 0;
        rtrim(q);
        if (eval_expr(c, q, dot + wi, &v, &r) != 0) {
            *e = save;
            return -1;
        }
        *e = save;
        if (r) {
            fprintf(stderr, DAS_DIAG("das: .byte relocation\n", "das: relocation inside .byte is unsupported in DXR V1\n"));
            return -1;
        }
        if (used + size > 36) {
            if (wi >= maxwords || output_emit(out, dot + wi, word, 0) != 0)
                return -1;
            wi++;
            word = DAS_W(0);
            used = 0;
        }
        mask = (size == 36) ? DAS_WORD_MASK : ((DAS_W(1) << size) - DAS_W(1));
        word |= (v & mask) << (36 - used - size);
        used += size;
        if (used == 36) {
            if (wi >= maxwords || output_emit(out, dot + wi, word, 0) != 0)
                return -1;
            wi++;
            word = DAS_W(0);
            used = 0;
        }
        q = e;
    }
    if (used) {
        if (wi >= maxwords || output_emit(out, dot + wi, word, 0) != 0)
            return -1;
    }
    return 0;
}
#endif /* native stage */
/* Pack SIXBIT and seven-bit text directly into complete output words.
 * A full-width SIXBIT word has six characters; a seven-bit text word
 * has five characters and one unused low bit.  The caller's pass-1
 * count already includes the minimum word and ASCIZ terminator.
 */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int emit_text_directive(char *p, unsigned int dot,
                               struct das_output *out,
                               unsigned int maxwords, unsigned int bits)
{
    char *q;
    char *text;
    unsigned int perword;
    unsigned int remaining;
    unsigned int wi;
    int len;

    /* pass2_stmt already parsed and classified the directive. */
    q = skipws(p);
    if (delimited_text_len(q, &len) != 0)
        return -1;
    text = q + 1;
    remaining = (unsigned int)len;
    /* Only 6-bit and 7-bit text reaches this writer.  Avoid a dynamic
     * division in the native phase-2 image for these fixed widths. */
    perword = bits == 6U ? 6U : 5U;
    for (wi = 0U; wi < maxwords; wi++) {
        unsigned int slot;
        das_word_t word;

        word = DAS_W(0);
        for (slot = 0U; slot < perword; slot++) {
            unsigned int ch;

            ch = 0U;
            if (remaining != 0U) {
                ch = (unsigned int)(unsigned char)*text++;
                remaining--;
                if (bits == 6U) {
                    if (ch >= 'a' && ch <= 'z')
                        ch -= 'a' - 'A';
                    ch = ch >= ' ' && ch <= '_' ? ch - ' ' : 0U;
                } else
                    ch &= 0177U;
            }
            word = (word << bits) | (das_word_t)ch;
        }
        if (bits == 7U)
            word <<= 1U;
        if (output_emit(out, dot + wi, word, 0) != 0)
            return -1;
    }
    return 0;
}
#endif /* native stage */
/* Keep the strict DAIMOS profile at the shared mnemonic encoder.
 * Named instructions inside .WORD and literals use the same policy.
 * Raw numeric words are data and are intentionally not decoded here.
 * Early JRST has independent AC control bits; later named subfunctions
 * with the same encoding do not denote the same operation. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int parse_instruction_word(struct asmctx *c, char *p,
                                  unsigned int dot, das_word_t *w,
                                  int *reloc, int allow_empty)
{
    char mnem[32], *q, *rest, *a, *b;
    int i = 0, op, ind, xr, rel, nonbase;
    int limit = 31;
    unsigned int ac = 0, y;
    const char *field;
#ifdef DAS_NATIVE_STAGE
    das_word_t m;
#endif

    q = skipws(p);
    if (!isname0((unsigned char)*q))
        return 0;
    if (*q == '.') {
        q++;
        limit--;
    }
    while (*q && !isspace((unsigned char)*q)) {
        if (i < limit)
            mnem[i++] = *q;
        q++;
    }
    mnem[i] = 0;
    rest = skipws(q);
    if (!*rest && !allow_empty)
        return 0;
#ifdef DAS_NATIVE_STAGE
    m = mnemonic_key5(mnem);
    op = lookup_op_key5(m,&nonbase);
#else
    op = lookup_op(mnem,&nonbase);
#endif
    if (op < 0) {
        unsigned int alias_op;

#ifdef DAS_NATIVE_STAGE
        if (lookup_fixed_ac_alias(m,&alias_op,&ac)) {
#else
        if (lookup_fixed_ac_alias(mnem,&alias_op,&ac)) {
#endif
            op = (int)alias_op;
            /* JRSTF and JEN are early control-bit combinations.
             * PORTAL and the extended JRST names are later semantics.
             * JFCL aliases are valid early; paging aliases are not. */
            nonbase = op != 0255 &&
                !(op == 0254 && (ac == 02U || ac == 012U));
            b = rest;
        } else {
            int iofn;

#ifdef DAS_NATIVE_STAGE
            iofn = lookup_io(m);
#else
            iofn = lookup_io(mnem);
#endif
            if (iofn < 0)
                return 0;
            if (das_strict_base && !das_kernel_mode) {
                fprintf(stderr, DAS_DIAG("das: I/O needs kernel mode: %s\n",
                    "das: I/O opcode requires -K in strict DAIMOS V1 mode: %s\n"),
                    mnem);
                return -1;
            }
            if (!split2(rest, &a, &b)) {
                a = (char *)"0";
                b = rest;
            }
            field = a;
            if (!parse_octal_field(&field, &ac, 0774U) || *field || (ac & 3U))
                return -1;
            if (parse_ea(c, b, dot, &y, &ind, &xr, &rel))
                return -1;
            *w = das_enc_io(ac, (unsigned int)iofn, ind, xr, y);
            *reloc = rel;
            return 1;
        }
    } else {
#ifdef DAS_NATIVE_STAGE
        if (m == DAS_W(0000001002624)) { /* HALT */
#else
        if (sixbit_mn(mnem) == DAS_OP4('H','A','L','T')) {
#endif
            ac = 04U;
            b = rest;
        } else {
            if (!split2(rest, &a, &b)) {
                a = (char *)"0";
                b = rest;
            }
            field = a;
            if (!parse_octal_field(&field, &ac, 017U) || *field)
                return -1;
        }
        /* Require canonical IBP/XCT forms in the base profile: later
         * CPUs interpret their nonzero AC fields differently. */
        if ((op == 0133 || op == 0256) && (ac & 017U) != 0U)
            nonbase = 1;
    }
    if (das_strict_base && nonbase) {
        fprintf(stderr, DAS_DIAG("das: non-base opcode: %s\n",
            "das: non-base opcode rejected in strict DAIMOS V1 mode: %s\n"),
            mnem);
        return -1;
    }
    if (parse_ea(c, b, dot, &y, &ind, &xr, &rel))
        return -1;
    *w = das_enc_mem((unsigned int)op, ac, ind, xr, y);
    *reloc = rel;
    return 1;
}
#endif /* native stage */
/* Explicit WORD36 is integer arithmetic, never an effective address.
 * Keep the local section anchor separate from the modular addend. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int parse_word36(struct asmctx *c, char *q, unsigned int dot,
                        das_word_t *w, int *reloc, int radix)
{
    char *a, *b, *end;
    das_word_t anchor, addend;
    unsigned int index;
    int sec, kind, r;

    q = skipws(q);
    if (*q++ != '(' || !(end = strrchr(q, ')')) || *skipws(end + 1))
        return -1;
    *end = 0;
    if (!split2(q, &a, &b) || !*a || !*b ||
        eval_expr_radix(c, a, dot, radix, &anchor, &r))
        return -1;
    kind = c->eval_reloc_kind;
    sec = c->eval_target_sec;
    index = c->eval_symbol;
    if (r && kind == DAS_OBJ_RELOC_LOCAL_RH18) {
        das_word_t off;
        if (sec < DAS_SEC_TEXT || sec > DAS_SEC_BSS)
            return -1;
        off = das_mask36(anchor - sec_base(c, sec));
        if (off > (sec == DAS_SEC_TEXT ? text_total(c) : c->loc[sec]))
            return -1;
        index = (unsigned int)off;
        anchor = DAS_W(0);
    } else if (r && kind != DAS_OBJ_RELOC_SYMBOL_RH18)
        return -1;
    *reloc = r;
    if (eval_expr_radix(c, b, dot, radix, &addend, &r) || r)
        return -1;
    addend = das_mask36(anchor + addend);
    c->eval_lh_reloc_kind = 0;
    *w = addend;
    if (!*reloc)
        return 0;
    if (!c->object_mode || c->obj_extended == 1) {
        fprintf(stderr, DAS_DIAG("das: WORD36 output\n",
            "das: WORD36 requires DOBJ3 object output\n"));
        return -1;
    }
    c->obj_extended = 2;
    c->eval_reloc_kind = DAS_OBJ_RELOC_WORD36;
    c->eval_target_sec = sec;
    c->eval_symbol = index;
    c->eval_addend = addend;
    return 0;
}
#endif /* native stage */

static int parse_data_word_radix(struct asmctx *, char *, unsigned int,
                                 das_word_t *, int *, int);
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3 || DAS_NATIVE_STAGE == 4
static int
parse_data_word_radix(struct asmctx *c, char *p, unsigned int dot,
                      das_word_t *w, int *reloc, int default_base)
{
    char *q;
    char *d;
    int ir;

    /* A leading dot belongs to a directive name only in the
     * operator path. Keep the original expression (dot or numeric
     * local label) intact if no operator is recognized. */
    p = skipws(p);
    q = p;
    if (*q == '.')
        q++;
    if ((pref_i(q, "WORD", 4) && isspace((unsigned char)q[4])))
        p = q = skipws(q + 4);
    else if ((pref_i(q, "EXP", 3) && isspace((unsigned char)q[3])))
        p = q = skipws(q + 3);
    else if ((pref_i(q, "LONG", 4) && isspace((unsigned char)q[4])))
        p = q = skipws(q + 4);
    if (*q == '.' && pref_i(q + 1, "SIXBIT", 6) &&
        isspace((unsigned char)q[7]))
        q++;
    if ((pref_i(q, "SIXBIT", 6) && isspace((unsigned char)q[6]))) {
        char *a;
        char *b;

        a = skipws(q + 6);
        if (*a != '/')
            return -1;
        b = strchr(a + 1, '/');
        if (!b || *skipws(b + 1) || char_distance(a + 1, b) > 6U)
            return -1;
        *b = 0;
        *w = sixbit_ascii(a + 1);
        *reloc = 0;
        return 0;
    }
    if ((pref_i(q, "POINT", 5) && isspace((unsigned char)q[5])))
        return parse_point_word(c, skipws(q + 5), dot, w, reloc);
    if ((pref_i(q, "GIW", 3) && isspace((unsigned char)q[3])))
        return parse_giw_word(c, skipws(q + 3), dot, w, reloc);
    if ((pref_i(q, "OWGBP", 5) && isspace((unsigned char)q[5])))
        return parse_owgbp_word(c, skipws(q + 5), dot, w, reloc);
    if ((pref_i(q, "%EXIND", 6) && (q[6] == '(' || isspace((unsigned char)q[6]))))
        return parse_exind_word(c, skipws(q + 6), dot, w, reloc);
    if (pref_i(q, "%WORD36", 7) &&
        (q[7] == '(' || isspace((unsigned char)q[7])))
        return parse_word36(c, q + 7, dot, w, reloc, default_base);
#ifndef DAS_NATIVE
    if (pref_i(q, "%GADDR", 6) && (q[6] == '(' || isspace((unsigned char)q[6])))
        return parse_gaddr_word(c, q + 6, dot, w, reloc);
#endif
    ir = parse_instruction_word(c, p, dot, w, reloc, 0);
    if (ir)
        return ir < 0 ? -1 : 0;
    q = p;
    d = strstr(q, ",,");
    if (d != 0) {
        das_word_t lh;
        das_word_t rh;
        int r1;
        int r2;
        int lk;
        int ls;
        unsigned int lsy;
        das_word_t la;

        lk = 0;
        ls = DAS_SEC_ABS;
        lsy = 0U;
        la = 0;
        *d = 0;
        d += 2;
        if (eval_expr_radix(c, q, dot, default_base, &lh, &r1))
            return -1;
        if (r1) {
            lk = c->eval_reloc_kind;
            ls = c->eval_target_sec;
            lsy = c->eval_symbol;
            la = c->eval_addend;
        }
        if (eval_expr_radix(c, d, dot, default_base, &rh, &r2) ||
            !direct_rh18_valid(c, rh, r2))
            return -1;
        if (r1 && !c->object_mode) {
            fprintf(stderr, DAS_DIAG("das: left relocation\n",
                    "das: left-half relocation is unsupported in DXR V1: %s\n"), q);
            return -1;
        }
        c->eval_lh_reloc_kind = lk;
        c->eval_lh_target_sec = ls;
        c->eval_lh_symbol = lsy;
        c->eval_lh_addend = la;
        *w = DAS_WORD(lh, rh);
        *reloc = (r1 || r2) ? DAS_RELOC_ADDR18 : DAS_RELOC_NONE;
        return 0;
    }
    if (eval_expr_radix(c, q, dot, default_base, w, reloc))
        return -1;
    if (*reloc) {
        c->eval_packed_rh = 1;
        /* DOBJ1 full expressions are RH18 relocations.  Strip only a
         * sign-extension introduced by a negative RH18 addend.  A genuine
         * left-half constant (for example GCC byte-pointer metadata) belongs
         * to the containing word and must survive object assembly. */
        if (c->object_mode &&
            (((*w >> 18) & DAS_HALF_MASK) == DAS_HALF_MASK) &&
            ((*w & DAS_W(0400000)) != 0))
            *w &= (das_word_t)DAS_HALF_MASK;
        if (q[0] == '.' && q[1] == 0) {
            fprintf(stderr, DAS_DIAG("das: full relocation: %s\n",
                    "das: full-word relocation is unsupported in DXR V1: %s\n"), q);
            return -1;
        }
        *reloc = DAS_RELOC_ADDR18;
    }
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int
parse_data_word(struct asmctx *c, char *p, unsigned int dot,
                das_word_t *w, int *reloc)
{
    return parse_data_word_radix(c, p, dot, w, reloc, 10);
}

static int emit_long_directive(struct asmctx *c, char *stmt,
                               unsigned int dot, struct das_output *out,
                               unsigned int nwords)
{
    char *start;
    char *end;
    unsigned int emitted;

    start = long_values(stmt);
    emitted = 0U;
    for (;;) {
        int at_end;
        das_word_t w;
        int r;

        end = long_field_end(start);
        if (end == 0)
            return -1;
        at_end = *end == 0;
        if (!at_end)
            *end = 0;
        rtrim(start);
        start = skipws(start);
        if (*start == 0 || emitted >= nwords)
            return -1;
        if (parse_data_word(c, start, dot + emitted, &w, &r) != 0 ||
            output_emit(out, dot + emitted, w, r) != 0)
            return -1;
        emitted++;
        if (at_end)
            break;
        start = end + 1;
    }
    return emitted == nwords ? 0 : -1;
}

static int pass2_stmt(struct asmctx *c, int sec, unsigned int off,
                      struct das_parsed_line *parsed,
                      unsigned int nwords, struct das_output *out)
{
    char *a;
    char *b;
    unsigned int dot;

    dot = sec_base(c, sec) + off;
    if (sec == DAS_SEC_BSS)
        return 0;
#if DAS_ENABLE_OPTIMIZER
    {
        unsigned int opt_ac;
        unsigned int opt_value;

        if (opt_move_literal_immediate(parsed, &opt_ac, &opt_value))
            return output_emit(out, dot,
                das_enc_mem(0201U, opt_ac, 0, 0, opt_value), 0);
    }
#endif
    switch (parsed->token) {
    case DAS_TOK_RADIX:
        fprintf(stderr, DAS_DIAG("das: RADIX unsupported\n", "das: RADIX is not supported; DXR assembly uses octal constants by default\n"));
        return -1;
    case DAS_TOK_BLOCK:
    case DAS_TOK_SPACE:
        return output_emit_zeros(out, dot, nwords);
    case DAS_TOK_BYTE:
        return emit_byte_directive(c, parsed->rest, dot, out, nwords);
    case DAS_TOK_ASCII:
        return emit_text_directive(parsed->rest, dot, out, nwords, 7U);
    case DAS_TOK_ASCIZ:
        return emit_text_directive(parsed->rest, dot, out, nwords, 7U);
    case DAS_TOK_SIXBIT:
        return emit_text_directive(parsed->rest, dot, out, nwords, 6U);
    case DAS_TOK_LONG:
        return emit_long_directive(c, parsed->rest, dot, out, nwords);
    case DAS_TOK_WORD:
    case DAS_TOK_EXP:
    case DAS_TOK_POINT:
    case DAS_TOK_GIW:
    case DAS_TOK_OWGBP:
        {
            das_word_t w;
            int r;

            if (parse_data_word(c, parsed->stmt, dot, &w, &r))
                return -1;
            return output_emit(out, dot, w, r);
        }
    default:
        break;
    }
    if (looks_octal_token(parsed->key) || looks_symbolic_data_expr(parsed)) {
        das_word_t w;
        int r;

        if (parse_data_word(c, parsed->stmt, dot, &w, &r))
            return -1;
        return output_emit(out, dot, w, r);
    }
    /* Generic PDP-6/PDP-10 UUO syntax: UUO opcode,ea.
     * The opcode occupies the normal nine-bit instruction field; AC is zero
     * and the effective-address operand retains normal relocation syntax. */
    if (streqi(parsed->key, "UUO")) {
        unsigned int opcode;
        unsigned int y;
        int ind;
        int xr;
        int rel;
        das_word_t w;

        if (!split2(parsed->rest, &a, &b))
            return -1;
        if (eval_abs_u(c, a, dot, DAS_W(077), &opcode) != 0)
            return -1;
        if (parse_ea(c, b, dot, &y, &ind, &xr, &rel) != 0)
            return -1;
        w = das_enc_mem(opcode, 0U, ind, xr, y);
        return output_emit(out, dot, w, rel);
    }
    {
        das_word_t w;
        int rel;

        /* Reuse exactly the same instruction encoder as .word and literals.
         * Standalone instructions may omit their final operand; a .word
         * expression must still distinguish a lone symbol from a mnemonic. */
        int ir;

        ir = parse_instruction_word(c, parsed->stmt, dot, &w, &rel, 1);
        if (ir == 0) {
            if (parsed->was_pseudo)
                fprintf(stderr, DAS_DIAG("das: bad pseudo\n",
                    "das: unsupported pseudo-op .%s\n"), parsed->key);
            else
                fprintf(stderr, DAS_DIAG("das: bad op\n",
                    "das: unknown op %s\n"), parsed->key);
        }
        if (ir <= 0)
            return -1;
        return output_emit(out, dot, w, rel);
    }
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
static int fill_literals(struct asmctx *c, struct das_output *out)
{
    unsigned int i;
    unsigned int base;
    unsigned int image_off;

    c->eval_section = DAS_SEC_TEXT;
    base = text_total(c) - c->lit_store.image_words;
    image_off = 0U;
    lit_stream_reset(c);
    for (i = 0U; i < c->lit_store.records; i++) {
        char tmp[DAS_MAX_LINE];
        das_word_t w;
        int r;
        unsigned int dot;
        unsigned int lw;
        char *comma;
#ifdef DAS_NATIVE_STAGE
        unsigned int stored_words;
#endif

        if (lit_read_next(c, tmp, sizeof(tmp)
#ifdef DAS_NATIVE_STAGE
                , &stored_words
#endif
                ) != 0) {
            fprintf(stderr, DAS_DIAG("das: lit read\n", "das: cannot read literal %u\n"), i);
            return -1;
        }
        comma = literal_pair_separator(tmp, (unsigned int)strlen(tmp));
        lw = comma ? 2U : 1U;
#ifdef DAS_NATIVE_STAGE
        if (lw != stored_words)
            return -1;
#endif
        dot = base + image_off;
        if (comma) {
            *comma = 0;
            if (parse_data_word_radix(c, tmp, dot, &w, &r, 8) ||
                output_emit(out, dot, w, r) != 0) {
                fprintf(stderr, DAS_DIAG("das: bad lit\n", "das: malformed literal %u: %s\n"), i, tmp);
                return -1;
            }
            if (parse_data_word_radix(c, skipws(comma + 1), dot + 1U, &w, &r, 8) ||
                output_emit(out, dot + 1U, w, r) != 0) {
                fprintf(stderr, DAS_DIAG("das: bad lit\n",
                    "das: malformed literal %u: %s\n"), i,
                    skipws(comma + 1));
                return -1;
            }
        } else {
            if (parse_data_word_radix(c, tmp, dot, &w, &r, 8)) {
                fprintf(stderr, DAS_DIAG("das: bad lit\n", "das: malformed literal %u: %s\n"), i, tmp);
                return -1;
            }
            if (output_emit(out, dot, w, r) != 0) {
                fprintf(stderr, DAS_DIAG("das: lit emit\n", "das: cannot emit literal %u\n"), i);
                return -1;
            }
        }
        image_off += lw;
    }
    return 0;
}
#endif /* native stage */

#endif

#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int parse_include_line(char *line, char *name, size_t namesz) { char *p, *q, *e; p = strchr(line, ';'); if (p) *p = 0; rtrim(line); p = skipws(line); if (*p == '.') p++; if (!pref_i(p, "INCLUDE", 7)) return 0; p = skipws(p + 7); if (*p != '\"') return -1; q = p + 1; e = strchr(q, '\"'); if (!e) return -1; *e = 0; strcopy(name, q, namesz); return 1; }
static void dirname_of(const char *path, char *out, size_t outsz) { const char *s = strrchr(path, '/'); size_t n; if (!s) { strcopy(out, ".", outsz); return; } n = char_distance(path, s); if (n >= outsz) n = outsz - 1; memcpy(out, path, n); out[n] = 0; }
static void join_path(const char *dir, const char *name, char *out, size_t outsz)
{
    size_t dlen;
    size_t nlen;

    if (name[0] == '/') {
        strcopy(out, name, outsz);
        return;
    }
    dlen = strlen(dir);
    nlen = strlen(name);
    if (dlen + 1U + nlen >= outsz)
        die("include path too long");
    memcpy(out, dir, dlen);
    out[dlen] = '/';
    memcpy(out + dlen + 1U, name, nlen + 1U);
}
#endif /* native stage */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int rept_structure_kind(struct asmctx *c, char *line)
{
    struct das_parsed_line parsed;

    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0)
        return 0;
    if (streqi(parsed.key, "REPT") || streqi(parsed.key, "IRP") ||
        streqi(parsed.key, "IRPC"))
        return 1;
    if (streqi(parsed.key, "ENDR"))
        return 2;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int rept_count_line(struct asmctx *c, char *line, unsigned int dot,
                           unsigned int *count, int *kind)
{
    struct das_parsed_line parsed;
    char *p;
    das_word_t value;
    int reloc;

    *kind = 0;
    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0)
        return 0;
#ifdef DAS_NATIVE_STAGE
    if (streqi(parsed.key, "REPT"))
        *kind = DAS_REPT_BLOCK;
    else if (streqi(parsed.key, "IRP"))
        *kind = DAS_REPT_IRP;
    else if (streqi(parsed.key, "IRPC"))
        *kind = DAS_REPT_IRPC;
    else if (streqi(parsed.key, "ENDR"))
        *kind = DAS_REPT_END;
    else
        return 0;
#else
    if (!streqi(parsed.key, "REPT") && !streqi(parsed.key, "IRP") &&
        !streqi(parsed.key, "IRPC") && !streqi(parsed.key, "ENDR"))
        return 0;
    if (streqi(parsed.key, "REPT"))
        *kind = DAS_REPT_BLOCK;
    else if (streqi(parsed.key, "IRP"))
        *kind = DAS_REPT_IRP;
    else if (streqi(parsed.key, "IRPC"))
        *kind = DAS_REPT_IRPC;
    else
        *kind = DAS_REPT_END;
#endif
    if (parsed.label != 0) {
        fprintf(stderr, DAS_DIAG("das: bad rept\n",
            "das: repetition directive cannot define a label: %s\n"),
            parsed.stmt);
        return 1;
    }
    if (*kind == DAS_REPT_END) {
        if (*skipws(parsed.rest) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad endr\n",
                "das: malformed .endr directive: %s\n"), parsed.stmt);
            return 1;
        }
        return 0;
    }
    if (*kind == DAS_REPT_IRP || *kind == DAS_REPT_IRPC) {
        p = skipws(parsed.rest);
        if (!isname0((unsigned char)*p)) {
            fprintf(stderr, DAS_DIAG("das: bad iter\n",
                "das: .%s requires an iterator symbol: %s\n"),
                *kind == DAS_REPT_IRP ? "irp" : "irpc", parsed.stmt);
            return 1;
        }
        while (isname((unsigned char)*p))
            p++;
        p = skipws(p);
        if (*p != 0 && *p != ',' && *p != ';') {
            fprintf(stderr, DAS_DIAG("das: bad iter\n",
                "das: malformed .%s iterator list: %s\n"),
                *kind == DAS_REPT_IRP ? "irp" : "irpc", parsed.stmt);
            return 1;
        }
        return 0;
    }
    if (*skipws(parsed.rest) == 0 ||
        eval_expr(c, parsed.rest, dot, &value, &reloc) != 0 || reloc ||
        value > (das_word_t)DAS_MAX_REPT_COUNT) {
        fprintf(stderr, DAS_DIAG("das: bad rept\n",
            "das: .rept requires an absolute count from 0 through %u: %s\n"),
            DAS_MAX_REPT_COUNT, parsed.stmt);
        return 1;
    }
    *count = (unsigned int)value;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int rept_store_append_line(struct asmctx *c, const char *line)
{
    unsigned int len;
    unsigned int words;
#ifdef DAS_NATIVE
    das_word_t *record;
#else
    das_word_t record[1U + DAS_REPT_PACK_WORDS];
#endif

    len = (unsigned int)strlen(line);
    if (len >= DAS_MAX_LINE)
        return -1;
    words = (len + DAS_TARGET_CHARS_PER_WORD - 1U) /
        DAS_TARGET_CHARS_PER_WORD;
#ifdef DAS_NATIVE
    record = das_native_rept_record;
#endif
    record[0] = (das_word_t)len;
    if (words != 0U)
        pack_text_words(record + 1U, words, line, len);
    return wordfile_append(&c->rept_spill, record, 1U + words);
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static int rept_store_read_line(struct asmctx *c, unsigned int pos,
                                unsigned int limit, char *line,
                                unsigned int *next)
{
    das_word_t header;
    unsigned int len;
    unsigned int words;
#ifdef DAS_NATIVE
    das_word_t *record;
#else
    das_word_t record[DAS_REPT_PACK_WORDS];
#endif

    if (pos >= limit || wordfile_read(&c->rept_spill, pos, &header, 1U) != 0)
        return -1;
    len = (unsigned int)(header & DAS_HALF_MASK);
    if (len >= DAS_MAX_LINE)
        return -1;
    words = (len + DAS_TARGET_CHARS_PER_WORD - 1U) /
        DAS_TARGET_CHARS_PER_WORD;
    if (pos + 1U + words > limit)
        return -1;
#ifdef DAS_NATIVE
    record = das_native_rept_record;
#endif
    if (words != 0U &&
        wordfile_read(&c->rept_spill, pos + 1U, record, words) != 0)
        return -1;
    if (words != 0U)
        unpack_text_words(line, DAS_MAX_LINE, record, len);
    else
        line[0] = 0;
    *next = pos + 1U + words;
    return 0;
}
#endif /* native stage */



#ifdef DAS_NATIVE_STAGE
struct das_cold_iter_store_spec_v1 {
    struct asmctx *c;
    char *line;
    unsigned int *name_pos;
    unsigned int *values_pos;
    unsigned int *values_end;
};
#endif
#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 1
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int iter_store_spec(struct asmctx *c, char *line,
                           unsigned int *name_pos,
                           unsigned int *values_pos, unsigned int *values_end)
{
    struct das_cold_iter_store_spec_v1 a;
    a.c = c;
    a.line = line;
    a.name_pos = name_pos;
    a.values_pos = values_pos;
    a.values_end = values_end;
    return das_cold_call_v1(0U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
#ifdef DAS_NATIVE_STAGE
static int iter_irp_next(struct asmctx *, char *, unsigned int,
                         unsigned int *, unsigned int *, unsigned int *);
static int iter_irpc_next(struct asmctx *, char *, unsigned int,
                          unsigned int *, unsigned int *, unsigned int *,
                          unsigned int *);
#endif
static int iter_store_spec(struct asmctx *c, char *line,
                           unsigned int *name_pos,
                           unsigned int *values_pos
#ifdef DAS_NATIVE_STAGE
                           , unsigned int *values_end
#endif
                           )
{
    struct das_parsed_line parsed;
    char *name;
    char *p;
    char *q;
    char *end;
    char saved;
    unsigned int quote;
    int escape;
#ifdef DAS_NATIVE_STAGE
    unsigned int cursor = 0U, started = 0U, quoted = 0U, value, len;
    int rc, irpc;
#endif

    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0 ||
        (!streqi(parsed.key, "IRP") && !streqi(parsed.key, "IRPC")))
        return -1;
#ifdef DAS_NATIVE_STAGE
    irpc = streqi(parsed.key, "IRPC");
#endif
    name = skipws(parsed.rest);
    q = name;
    while (isname((unsigned char)*q))
        q++;
    if (q == name)
        return -1;
    saved = *q;
    *q = 0;
    *name_pos = c->rept_spill.words;
    if (rept_store_append_line(c, name) != 0) {
        *q = saved;
        return -1;
    }
    *q = saved;

    p = skipws(q);
    if (*p == ',')
        p = skipws(p + 1);
    else
        p += strlen(p);

    quote = 0U;
    escape = 0;
    end = p;
    for (q = p; *q != 0; q++) {
        unsigned int ch;

        ch = (unsigned int)(unsigned char)*q;
        if (quote != 0U) {
            if (escape)
                escape = 0;
            else if (ch == '\\')
                escape = 1;
            else if (ch == quote)
                quote = 0U;
        } else if (ch == '"' || ch == '\'') {
            quote = ch;
        } else if (ch == ';') {
            break;
        }
        end = q + 1;
    }
    while (end > p && isspace((unsigned char)end[-1]))
        end--;
    saved = *end;
    *end = 0;
    *values_pos = c->rept_spill.words;
#ifdef DAS_NATIVE_STAGE
    /* Parse the bounded list directly in the parent's work buffer.
     * Each slice is restored after synchronous packing. The values
     * are contiguous even when nested bodies later append records. */
    len = (unsigned int)strlen(p);
    do {
        if (irpc)
            rc = iter_irpc_next(c, p, len, &cursor, &started, &quoted,
                &value);
        else
            rc = iter_irp_next(c, p, len, &cursor, &started, &value);
    } while (rc > 0);
    *values_end = c->rept_spill.words;
    *end = saved;
    return rc;
#else
    if (rept_store_append_line(c, p) != 0) {
        *end = saved;
        return -1;
    }
    *end = saved;
    return 0;
#endif
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int iter_store_value_slice(struct asmctx *c, char *line,
                                  char *first, char *last,
                                  unsigned int *value_pos)
{
    char saved;

    while (first < last && isspace((unsigned char)*first))
        first++;
    while (last > first && isspace((unsigned char)last[-1]))
        last--;
    if (last - first >= 2 && first[0] == '"' && last[-1] == '"') {
        first++;
        last--;
    }
    (void)line;
    saved = *last;
    *last = 0;
    *value_pos = c->rept_spill.words;
    if (rept_store_append_line(c, first) != 0) {
        *last = saved;
        return -1;
    }
    *last = saved;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int iter_irp_next(struct asmctx *c,
#ifdef DAS_NATIVE_STAGE
                         char *line, unsigned int len,
#else
                         unsigned int values_pos,
#endif
                         unsigned int *cursor, unsigned int *started,
                         unsigned int *value_pos)
{
#ifndef DAS_NATIVE_STAGE
#ifdef DAS_NATIVE
    char *line;
#else
    char line_store[DAS_MAX_LINE];
    char *line;
#endif
    unsigned int next;
    unsigned int len;
#endif
    unsigned int pos;
    unsigned int quote;
    unsigned int paren;
    unsigned int bracket;
    unsigned int brace;
    int escape;
    char *first;
    char *last;

#ifndef DAS_NATIVE_STAGE
#ifdef DAS_NATIVE
    line = das_native_tmp;
#else
    line = line_store;
#endif
    if (rept_store_read_line(c, values_pos, c->rept_spill.words,
            line, &next) != 0)
        goto fail;
    len = (unsigned int)strlen(line);
#endif
    if (len == 0U) {
        if (*started)
            return 0;
        *started = 1U;
        *value_pos = c->rept_spill.words;
        return rept_store_append_line(c, "") == 0 ? 1 : -1;
    }
    if (*cursor >= len)
        return 0;

    pos = *cursor;
    first = line + pos;
    quote = paren = bracket = brace = 0U;
    escape = 0;
    for (;;) {
        unsigned int ch;

        ch = (unsigned int)(unsigned char)line[pos];
        if (quote != 0U) {
            if (ch == 0U)
                goto fail;
            if (escape)
                escape = 0;
            else if (ch == '\\')
                escape = 1;
            else if (ch == quote)
                quote = 0U;
            pos++;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            quote = ch;
            pos++;
            continue;
        }
        if (ch == '(')
            paren++;
        else if (ch == ')') {
            if (paren == 0U)
                goto fail;
            paren--;
        } else if (ch == '[')
            bracket++;
        else if (ch == ']') {
            if (bracket == 0U)
                goto fail;
            bracket--;
        } else if (ch == '{')
            brace++;
        else if (ch == '}') {
            if (brace == 0U)
                goto fail;
            brace--;
        }
        if ((ch == ',' || ch == 0U) && paren == 0U && bracket == 0U &&
            brace == 0U)
            break;
        if (ch == 0U)
            goto fail;
        pos++;
    }
    last = line + pos;
    *cursor = line[pos] == ',' ? pos + 1U : len;
    *started = 1U;
    if (iter_store_value_slice(c, line, first, last, value_pos) != 0)
        goto fail;
    return 1;

fail:
    return -1;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int iter_irpc_next(struct asmctx *c,
#ifdef DAS_NATIVE_STAGE
                         char *line, unsigned int len,
#else
                         unsigned int values_pos,
#endif
                          unsigned int *cursor, unsigned int *started,
                          unsigned int *quote, unsigned int *value_pos)
{
#ifndef DAS_NATIVE_STAGE
#ifdef DAS_NATIVE
    char *line;
#else
    char line_store[DAS_MAX_LINE];
    char *line;
#endif
    unsigned int next;
    unsigned int len;
#endif
    char value[2];

#ifndef DAS_NATIVE_STAGE
#ifdef DAS_NATIVE
    line = das_native_tmp;
#else
    line = line_store;
#endif
    if (rept_store_read_line(c, values_pos, c->rept_spill.words,
            line, &next) != 0)
        return -1;
    len = (unsigned int)strlen(line);
#endif
    if (len == 0U) {
        if (*started)
            return 0;
        *started = 1U;
        *value_pos = c->rept_spill.words;
        return rept_store_append_line(c, "") == 0 ? 1 : -1;
    }
    *started = 1U;
    while (*cursor < len) {
        unsigned int ch;

        ch = (unsigned int)(unsigned char)line[*cursor];
        (*cursor)++;
        if (ch == '"') {
            *quote = *quote == 0U ? ch : 0U;
            continue;
        }
        if (*quote == 0U && isspace((unsigned char)ch))
            continue;
        value[0] = (char)ch;
        value[1] = 0;
        *value_pos = c->rept_spill.words;
        return rept_store_append_line(c, value) == 0 ? 1 : -1;
    }
    return *quote == 0U ? 0 : -1;
}
#endif /* native stage */

#if !defined(DAS_PHASE2_PROGRAM)
#if !defined(DAS_NATIVE_PHASE2_ONLY)
static int source_advance(struct asmctx *c);
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 6
static int ir_store_begin(struct asmctx *c)
{
    das_word_t magic;

    magic = DAS_IR_MAGIC;
    return wordfile_append(&c->ir_spill, &magic, 1U);
}
#endif /* native stage */
#endif

#if DAS_ENABLE_OPTIMIZER
static int ir_store_control(struct asmctx *c, unsigned int type)
{
    das_word_t header;

    header = ((das_word_t)(type & DAS_IR_TYPE_MASK)) << DAS_IR_TYPE_SHIFT;
    return wordfile_append(&c->ir_spill, &header, 1U);
}
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int ir_store_append_line(struct asmctx *c, const char *line)
{
    das_word_t header;
    unsigned int len;
    unsigned int words;
#ifdef DAS_NATIVE
    das_word_t *record;
#else
    das_word_t record[DAS_REPT_PACK_WORDS];
#endif

    len = (unsigned int)strlen(line);
    if (len >= DAS_MAX_LINE)
        return -1;
    words = (len + DAS_TARGET_CHARS_PER_WORD - 1U) /
        DAS_TARGET_CHARS_PER_WORD;
    header = ((das_word_t)DAS_IR_LINE << DAS_IR_TYPE_SHIFT) |
        (das_word_t)len;
    if (wordfile_append(&c->ir_spill, &header, 1U) != 0)
        return -1;
#ifdef DAS_NATIVE
    record = das_native_rept_record;
#endif
    if (words != 0U) {
        pack_text_words(record, words, line, len);
        if (wordfile_append(&c->ir_spill, record, words) != 0)
            return -1;
    }
    return 0;
}
#endif /* native stage */

#if !defined(DAS_PHASE2_PROGRAM)
#if DAS_ENABLE_OPTIMIZER || !defined(DAS_NATIVE_PHASE1_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int ir_store_read_line(struct asmctx *c, unsigned int *pos,
                              char *line, unsigned int *type)
{
    das_word_t header;
    unsigned int len;
    unsigned int words;
#ifdef DAS_NATIVE
    das_word_t *record;
#else
    das_word_t record[DAS_REPT_PACK_WORDS];
#endif

    if (*pos >= c->ir_spill.words ||
        wordfile_read(&c->ir_spill, *pos, &header, 1U) != 0)
        return -1;
    (*pos)++;
    *type = (unsigned int)((header >> DAS_IR_TYPE_SHIFT) &
        DAS_IR_TYPE_MASK);
    if (*type != DAS_IR_LINE
#if DAS_ENABLE_OPTIMIZER
            && *type != DAS_IR_LAYOUT_LINE
#endif
            ) {
        line[0] = 0;
        return 0;
    }
    len = (unsigned int)(header & DAS_HALF_MASK);
    if (len >= DAS_MAX_LINE)
        return -1;
    words = (len + DAS_TARGET_CHARS_PER_WORD - 1U) /
        DAS_TARGET_CHARS_PER_WORD;
    if (*pos + words > c->ir_spill.words)
        return -1;
#ifdef DAS_NATIVE
    record = das_native_rept_record;
#endif
    if (words != 0U) {
        if (wordfile_read(&c->ir_spill, *pos, record, words) != 0)
            return -1;
        unpack_text_words(line, DAS_MAX_LINE, record, len);
    } else {
        line[0] = 0;
    }
    *pos += words;
    return 0;
}
#endif /* native stage */
#endif
#endif


#if !defined(DAS_PHASE2_PROGRAM) && !defined(DAS_NATIVE_PHASE2_ONLY) && \
    DAS_ENABLE_OPTIMIZER
static int ir_indexed_xct_targets(struct asmctx *c, int mark)
{
#ifdef DAS_NATIVE
    char *line;
    char *name;
#else
    char line_store[DAS_MAX_LINE];
    char name_store[DAS_MAX_NAME + 1];
    char *line;
    char *name;
#endif
    struct das_parsed_line parsed;
    unsigned int pos;
    unsigned int type;
    int found;

#ifdef DAS_NATIVE
    line = das_native_line;
    name = das_native_inc;
#else
    line = line_store;
    name = name_store;
#endif
    pos = 1U;
    found = 0;
    while (pos < c->ir_spill.words) {
        if (ir_store_read_line(c, &pos, line, &type) != 0)
            return -1;
        if (type != DAS_IR_LINE && type != DAS_IR_LAYOUT_LINE)
            continue;
        if (parse_line_head(c, line, &parsed) == 0)
            continue;
        if (!opt_indexed_xct_symbol(&parsed, name, DAS_MAX_NAME + 1U))
            continue;
        found = 1;
        if (mark)
            mark_indexed_xct_target(c, name);
    }
    return found;
}

static void pass1_reset_semantics_for_ir_replay(struct asmctx *c)
{
    memset(c->sym_store.heads, 0, sizeof(c->sym_store.heads));
    memset(c->sym_store.cache, 0, sizeof(c->sym_store.cache));
    c->sym_store.spill.words = 0U;
    c->sym_store.records = 0U;
    c->forward_records = 0U;
    c->sym_store.lookups = 0U;
    c->sym_store.probes = 0U;

    c->lit_store.spill.words = 0U;
    c->lit_store.records = 0U;
    c->lit_store.words = 0U;
    c->lit_store.image_words = 0U;
    c->lit_store.read_next = 0U;
    c->lit_store.read_pos = 0U;
    c->lit_store.read_count = 0U;
    c->lit_store.read_records = 0U;

    memset(c->loc, 0, sizeof(c->loc));
    c->entry = 0U;
    c->entry_name[0] = 0;
    c->source_serial = 0U;
    c->set_serial = 0U;
#if DAS_ENABLE_OPTIMIZER
    c->opt_skip_next = 0U;
    c->opt_current_may_be_skipped = 0U;
#endif
    opt_reset(c);
#ifndef DAS_NATIVE
    c->obj_global_count = 0U;
    c->obj_reloc_count = 0U;
#if !defined(DAS_NATIVE_PHASE1_ONLY)
    c->obj_extended = 0;
#endif
#endif
}

static int pass1_replay_ir(struct asmctx *c)
{
#ifdef DAS_NATIVE
    char *line;
#else
    char line_store[DAS_MAX_LINE];
    char *line;
#endif
    unsigned int pos;
    unsigned int type;
    int sec;

#ifdef DAS_NATIVE
    line = das_native_line;
#else
    line = line_store;
#endif
    sec = DAS_SEC_TEXT;
    pos = 1U;
    while (pos < c->ir_spill.words) {
        if (ir_store_read_line(c, &pos, line, &type) != 0)
            return 1;
        if (type == DAS_IR_RESET) {
            opt_reset(c);
            continue;
        }
        if (type == DAS_IR_GUARD) {
#if DAS_ENABLE_OPTIMIZER
            c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
#endif
            continue;
        }
        if (type == DAS_IR_LAYOUT_LINE) {
            opt_reset(c);
            c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
        } else if (type != DAS_IR_LINE)
            return 1;
        if (source_advance(c) || pass1_line(c, line, &sec) != 0)
            return 1;
    }
    return 0;
}

/* A fixed displacement from the location counter denotes a physical
 * word, not a symbol that can be relocated after a peephole removes words.
 * Record its inclusive span in the unoptimized section layout.  Unknown
 * expressions (e.g. indexed or literal-pool targets) have no provable
 * span, so preserve the entire unit in that exceptional case. */
struct opt_layout_line {
    unsigned int record, sec, first, last, variable_padding;
};
struct opt_layout_span {
    unsigned int sec, first, last;
};

static int opt_relative_offset(const char *operand, long *offset)
{
    const char *p = operand;
    unsigned long n = 0;
    int negative;
    if (!p || *p++ != '.')
        return 0;
    while (isspace((unsigned char)*p)) p++;
    if (!*p) { *offset = 0; return 1; }
    if (*p != '+' && *p != '-') return 0;
    negative = *p++ == '-';
    while (isspace((unsigned char)*p)) p++;
    if (*p < '0' || *p > '7') return 0;
    while (*p >= '0' && *p <= '7') {
        n = n * 8UL + (unsigned long)(*p++ - '0');
        if (n > DAS_HALF_MASK) return 0;
    }
    while (isspace((unsigned char)*p)) p++;
    if (*p) return 0;
    *offset = negative ? -(long)n : (long)n;
    return 1;
}

static int opt_layout_span_compare(const void *av, const void *bv)
{
    const struct opt_layout_span *a = av, *b = bv;
    if (a->sec != b->sec) return a->sec < b->sec ? -1 : 1;
    if (a->first != b->first) return a->first < b->first ? -1 : 1;
    return 0;
}

static int pass1_mark_relative_layout(struct asmctx *c)
{
    struct opt_layout_line *lines = NULL;
    struct opt_layout_span *spans = NULL;
    size_t nl = 0, ns = 0, lc = 0, sc = 0, i, j;
    size_t cursor[4] = {0, 0, 0, 0};
    unsigned int pos = 1U, type, record, first;
    int sec = DAS_SEC_TEXT, oldsec, unknown = 0, rc = 1;
    int saved_optimize = das_optimize;
    char line[DAS_MAX_LINE];
    struct das_parsed_line parsed;

    pass1_reset_semantics_for_ir_replay(c);
    das_optimize = 0;
    while (pos < c->ir_spill.words) {
        long offset = 0, target;
        int relative = 0, known = 0, variable_padding = 0;
        record = pos;
        if (ir_store_read_line(c, &pos, line, &type) != 0) goto done;
        if (type != DAS_IR_LINE) continue;
        oldsec = sec;
        first = c->loc[sec];
        if (parse_line_head(c, line, &parsed) && parsed.stmt != 0) {
            variable_padding = parsed.token == DAS_TOK_ALIGN
                || parsed.token == DAS_TOK_ORG
                || parsed.token == DAS_TOK_BLOCK
                || parsed.token == DAS_TOK_SPACE
                || parsed.token == DAS_TOK_BYTE;
        }
        if (parsed.stmt != 0 && opt_operand_uses_dot(parsed.rest)) {
            relative = 1;
            /* JRST and other implicit-AC forms have no parsed operand
             * pointer; their complete operand is in rest. */
            known = parsed.token == DAS_TOK_OTHER
                && opt_relative_offset(parsed.has_operand_ac
                    ? parsed.operand : parsed.rest, &offset);
        }
        if (source_advance(c) || pass1_line(c, line, &sec) != 0) goto done;
        if (c->loc[oldsec] < first) unknown = 1;
        if (nl == lc) {
            struct opt_layout_line *next;
            lc = lc ? lc * 2U : 128U;
            next = realloc(lines, lc * sizeof(*lines));
            if (!next) goto done;
            lines = next;
        }
        lines[nl].record = record;
        lines[nl].sec = (unsigned int)oldsec;
        lines[nl].first = first;
        lines[nl].variable_padding = (unsigned int)variable_padding;
        lines[nl++].last = c->loc[oldsec];
        if (!relative) continue;
        target = (long)first + offset;
        if (!known || target < 0 || target > (long)DAS_HALF_MASK
                || c->loc[oldsec] != first + 1U) {
            unknown = 1;
            continue;
        }
        if (ns == sc) {
            struct opt_layout_span *next;
            sc = sc ? sc * 2U : 16U;
            next = realloc(spans, sc * sizeof(*spans));
            if (!next) goto done;
            spans = next;
        }
        spans[ns].sec = (unsigned int)oldsec;
        spans[ns].first = target < (long)first ? (unsigned int)target : first;
        spans[ns++].last = target > (long)first ? (unsigned int)target : first;
    }
    /* Targets outside ordinary section words may refer to a literal or
     * another section.  Do not assume a section-local span for those. */
    for (i = 0; i < ns; i++)
        if (spans[i].last >= c->loc[spans[i].sec]) unknown = 1;
    if (ns) qsort(spans, ns, sizeof(*spans), opt_layout_span_compare);
    for (i = 0, j = 0; i < ns; i++) {
        if (j && spans[j-1].sec == spans[i].sec
                && spans[j-1].last + 1U >= spans[i].first) {
            if (spans[i].last > spans[j-1].last)
                spans[j-1].last = spans[i].last;
        } else spans[j++] = spans[i];
    }
    ns = j;
    /* A fold before a relative branch can change the padding inserted by
     * a directive inside its span. Preserve the unit when fixed distance
     * cannot be proved independently of that padding. */
    for (i = 0; !unknown && i < nl; i++) {
        if (!lines[i].variable_padding) continue;
        for (j = 0; j < ns; j++) {
            if (lines[i].sec == spans[j].sec
                    && lines[i].first <= spans[j].last
                    && lines[i].last >= spans[j].first) {
                unknown = 1;
                break;
            }
        }
    }
    for (i = 0; i < nl; i++) {
        das_word_t header;
        int guard = unknown;
        /* Also protect labels at the target, so a preceding deferred
         * branch cannot be folded into the protected word. */
        j = cursor[lines[i].sec];
        while (!guard && j < ns
                && (spans[j].sec < lines[i].sec
                    || (spans[j].sec == lines[i].sec
                        && spans[j].last < lines[i].first)))
            j++;
        cursor[lines[i].sec] = j;
        if (!guard && j < ns && spans[j].sec == lines[i].sec
                && (lines[i].last > spans[j].first
                    || (lines[i].first == lines[i].last
                        && lines[i].first >= spans[j].first)))
            guard = 1;
        if (!guard) continue;
        if (wordfile_read(&c->ir_spill, lines[i].record, &header, 1U)) goto done;
        header = (header & DAS_HALF_MASK)
            | ((das_word_t)DAS_IR_LAYOUT_LINE << DAS_IR_TYPE_SHIFT);
        if (wordfile_seek(&c->ir_spill, lines[i].record)
                || wordfile_write(&c->ir_spill, &header, 1U)) goto done;
    }
    rc = 0;
done:
    free(lines);
    free(spans);
    das_optimize = saved_optimize;
    return rc;
}

/* The expanded IR is already available after pass 1.  If it contains an
 * indexed symbolic XCT, replay only the semantic/layout pass with every XCT
 * table target marked up front.  This handles both forward and backward table
 * references without a fixed-RAM target set and without penalizing sources
 * that do not use indexed XCT dispatch. */
static int pass1_replay_indexed_xct(struct asmctx *c)
{
    /* Sources without indexed XCT or relative location references keep
     * the normal fast path and parser-work accounting. */
    int indexed = find_indexed_xct_marker(c, "");
    if (!indexed && !c->opt_relative_seen)
        return 0;
    if (c->opt_relative_seen && pass1_mark_relative_layout(c))
        return 1;
    pass1_reset_semantics_for_ir_replay(c);
    if (indexed && ir_indexed_xct_targets(c, 1) <= 0)
        return 1;
    return pass1_replay_ir(c);
}
#endif

#endif

#if !defined(DAS_PHASE2_PROGRAM) && !defined(DAS_NATIVE_PHASE2_ONLY) && \
    (!defined(DAS_NATIVE) || defined(DAS_NATIVE_PHASE1_ONLY))
static das_word_t phase_header(unsigned int type, unsigned int count)
{
    return ((das_word_t)(type & DAS_IR_TYPE_MASK) << DAS_IR_TYPE_SHIFT) |
        ((das_word_t)count & DAS_IR_COUNT_MASK);
}

static int phase_write_words(FILE *file, const das_word_t *words,
                             unsigned int count)
{
    struct das_wordfile out;

    memset(&out, 0, sizeof(out));
    out.file = file;
    return wordfile_write(&out, words, count);
}

static int phase_copy_wordfile(FILE *dst, struct das_wordfile *src,
                               unsigned int first, unsigned int words)
{
#ifdef DAS_NATIVE
    das_word_t *buffer;
#else
    das_word_t buffer[DAS_WORD_INPUT_BUFFER];
#endif
    unsigned int chunk;

#ifdef DAS_NATIVE
    buffer = das_native_rept_record;
#endif
    while (words != 0U) {
        chunk = words > DAS_WORD_INPUT_BUFFER ?
            DAS_WORD_INPUT_BUFFER : words;
        if (wordfile_read(src, first, buffer, chunk) != 0 ||
            phase_write_words(dst, buffer, chunk) != 0)
            return -1;
        first += chunk;
        words -= chunk;
    }
    return 0;
}

static int phase_export_stream(struct asmctx *c, FILE *out)
{
    das_word_t state[DAS_PHASE_STATE_WORDS];
    das_word_t header;
    das_word_t magic;
    unsigned int flags;
    unsigned int line_words;
    int rc;

    flags = 0U;
#if DAS_ENABLE_OPTIMIZER
    if (das_optimize)
        flags |= DAS_PHASE_F_OPTIMIZE;
#endif
    if (das_strict_base)
        flags |= DAS_PHASE_F_STRICT_BASE;
    if (das_kernel_mode)
        flags |= DAS_PHASE_F_KERNEL;
    if (c->object_mode)
        flags |= DAS_PHASE_F_OBJECT;
    state[0] = (das_word_t)flags;
    state[1] = (das_word_t)c->entry;
    state[2] = (das_word_t)c->loc[DAS_SEC_ABS];
    state[3] = (das_word_t)c->loc[DAS_SEC_TEXT];
    state[4] = (das_word_t)c->loc[DAS_SEC_DATA];
    state[5] = (das_word_t)c->loc[DAS_SEC_BSS];
    state[6] = (das_word_t)c->sym_store.records;
    state[7] = (das_word_t)c->lit_store.records;
    state[8] = (das_word_t)c->lit_store.words;
    state[9] = (das_word_t)c->lit_store.image_words;
    state[10] = (das_word_t)c->peak_work_words;
    state[11] = (das_word_t)c->parser_classifications;
    state[12] = (das_word_t)c->parser_token_probes;
    state[13] = DAS_WORD(c->sym_store.lookups, c->sym_store.probes);
    state[14] = (das_word_t)c->obj_global_count;
    state[15] = (das_word_t)c->obj_entry_symbol;
    magic = DAS_PHASE_MAGIC;
    header = phase_header(DAS_PHASE_STATE, DAS_PHASE_STATE_WORDS);
    rc = phase_write_words(out, &magic, 1U) != 0 ||
        phase_write_words(out, &header, 1U) != 0 ||
        phase_write_words(out, state, DAS_PHASE_STATE_WORDS) != 0;
    if (!rc) {
        header = phase_header(DAS_PHASE_SYMBOLS, c->sym_store.records);
        rc = phase_write_words(out, &header, 1U) != 0 ||
            phase_copy_wordfile(out, &c->sym_store.spill, 0U,
                c->sym_store.records * DAS_SYM_RECORD_WORDS) != 0;
    }
    if (!rc) {
        header = phase_header(DAS_PHASE_LITERALS, c->lit_store.words);
        rc = phase_write_words(out, &header, 1U) != 0 ||
            phase_copy_wordfile(out, &c->lit_store.spill, 0U,
                c->lit_store.words) != 0;
    }
    if (!rc) {
        line_words = c->ir_spill.words - 1U;
        header = phase_header(DAS_PHASE_LINES, line_words);
        rc = phase_write_words(out, &header, 1U) != 0 ||
            phase_copy_wordfile(out, &c->ir_spill, 1U, line_words) != 0;
    }
    if (!rc) {
        header = phase_header(DAS_PHASE_END, 0U);
        rc = phase_write_words(out, &header, 1U) != 0;
    }
    return rc ? -1 : 0;
}



#endif

#if !defined(DAS_NATIVE_PHASE1_ONLY) && \
    (defined(DAS_NATIVE_PHASE2_ONLY) || defined(DAS_PHASE2_PROGRAM))
static int phase_get_word(struct host_word_input *in, das_word_t *word)
{
    return host_word_get(in, word) == DAS_INPUT_OK ? 0 : -1;
}

static int phase_get_header(struct host_word_input *in, unsigned int type,
                            unsigned int *count)
{
    das_word_t header;
    unsigned int got;

    if (phase_get_word(in, &header) != 0)
        return -1;
    got = (unsigned int)((header >> DAS_IR_TYPE_SHIFT) & DAS_IR_TYPE_MASK);
    if (got != type)
        return -1;
    *count = (unsigned int)(header & DAS_IR_COUNT_MASK);
    return 0;
}

static int phase_import_state(struct asmctx *c, struct host_word_input *in,
                              unsigned int *line_words)
{
    das_word_t state[DAS_PHASE_STATE_WORDS];
    das_word_t record[DAS_SYM_RECORD_WORDS];
#ifdef DAS_NATIVE
    das_word_t *buffer;
#else
    das_word_t buffer[DAS_WORD_INPUT_BUFFER];
#endif
    das_word_t magic;
    unsigned int count;
    unsigned int flags;
    unsigned int i;
    unsigned int j;
    unsigned int chunk;
    unsigned int bucket;
    unsigned int ref;
#ifdef DAS_NATIVE
    struct sym marker;
    unsigned int globals_seen;
#endif

#ifdef DAS_NATIVE
    buffer = das_native_output_buffer;
    globals_seen = 0U;
#endif
    if (phase_get_word(in, &magic) != 0 || magic != DAS_PHASE_MAGIC ||
        phase_get_header(in, DAS_PHASE_STATE, &count) != 0 ||
        count != DAS_PHASE_STATE_WORDS)
        return -1;
    for (i = 0U; i < DAS_PHASE_STATE_WORDS; i++) {
        if (phase_get_word(in, &state[i]) != 0)
            return -1;
    }
    flags = (unsigned int)state[0];
#if DAS_ENABLE_OPTIMIZER
    das_optimize = (flags & DAS_PHASE_F_OPTIMIZE) != 0U;
#endif
    das_strict_base = (flags & DAS_PHASE_F_STRICT_BASE) != 0U;
    das_kernel_mode = (flags & DAS_PHASE_F_KERNEL) != 0U;
    c->object_mode = (flags & DAS_PHASE_F_OBJECT) != 0U;
    c->entry = (unsigned int)state[1];
    c->loc[DAS_SEC_ABS] = (unsigned int)state[2];
    c->loc[DAS_SEC_TEXT] = (unsigned int)state[3];
    c->loc[DAS_SEC_DATA] = (unsigned int)state[4];
    c->loc[DAS_SEC_BSS] = (unsigned int)state[5];
    c->lit_store.records = (unsigned int)state[7];
    c->lit_store.words = (unsigned int)state[8];
    c->lit_store.image_words = (unsigned int)state[9];
    c->peak_work_words = (unsigned int)state[10];
    c->parser_classifications = (unsigned int)state[11];
    c->parser_token_probes = (unsigned int)state[12];
    c->sym_store.lookups = (unsigned int)((state[13] >> 18U) &
        DAS_HALF_MASK);
    c->sym_store.probes = (unsigned int)(state[13] & DAS_HALF_MASK);
    c->obj_global_count = (unsigned int)state[14];
    c->obj_entry_symbol = (unsigned int)state[15];
    if (c->obj_global_count > DAS_HALF_MASK ||
        c->obj_entry_symbol > c->obj_global_count)
        return -1;
    if (phase_get_header(in, DAS_PHASE_SYMBOLS, &count) != 0 ||
        count != (unsigned int)state[6])
        return -1;
    for (i = 0U; i < count; i++) {
        for (j = 0U; j < DAS_SYM_RECORD_WORDS; j++) {
            if (phase_get_word(in, &record[j]) != 0)
                return -1;
        }
        bucket = (unsigned int)(record[1] & (DAS_SYM_BUCKETS - 1U));
        ref = i + 1U;
        if ((unsigned int)(record[0] & DAS_HALF_MASK) !=
            c->sym_store.heads[bucket] ||
            wordfile_append(&c->sym_store.spill, record,
                DAS_SYM_RECORD_WORDS) != 0)
            return -1;
        c->sym_store.heads[bucket] = ref;
#ifdef DAS_NATIVE
        /* Verify every serialized global marker and its original ID.
         * A truncated or reordered symbol table must never be used to
         * construct an object with incorrect relocation targets. */
        if (((record[2] >> 18U) & DAS_W(037)) == DAS_SYM_KIND_VIS) {
            sym_record_unpack(record, &marker);
            if (record[1] == native_obj_hash(marker.name)) {
                globals_seen++;
                if ((unsigned int)marker.off != globals_seen)
                    return -1;
            }
        }
#endif
    }
    c->sym_store.records = count;
#ifdef DAS_NATIVE
    if (globals_seen != c->obj_global_count)
        return -1;
#endif
    if (phase_get_header(in, DAS_PHASE_LITERALS, &count) != 0 ||
        count != c->lit_store.words)
        return -1;
    while (count != 0U) {
        chunk = count > DAS_WORD_INPUT_BUFFER ?
            DAS_WORD_INPUT_BUFFER : count;
        for (i = 0U; i < chunk; i++) {
            if (phase_get_word(in, &buffer[i]) != 0)
                return -1;
        }
        if (wordfile_append(&c->lit_store.spill, buffer, chunk) != 0)
            return -1;
        count -= chunk;
    }
    if (phase_get_header(in, DAS_PHASE_LINES, line_words) != 0)
        return -1;
    return 0;
}

#endif

#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_name_eq(const char *a, size_t an,
                         const char *b, size_t bn)
{
    size_t i;

    if (an != bn)
        return 0;
    for (i = 0U; i < an; i++) {
        unsigned int ac;
        unsigned int bc;

        ac = (unsigned int)(unsigned char)a[i];
        bc = (unsigned int)(unsigned char)b[i];
        if (ac >= 'a' && ac <= 'z')
            ac = ac - 'a' + 'A';
        if (bc >= 'a' && bc <= 'z')
            bc = bc - 'a' + 'A';
        if (ac != bc)
            return 0;
    }
    return 1;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static int macro_internal_key(const char *name, char *key, size_t keysz)
{
    size_t n;
    size_t i;

    n = strlen(name);
    if (n == 0U || n + 2U > keysz)
        return -1;
    key[0] = '\001';
    for (i = 0U; i < n; i++) {
        unsigned int ch;

        ch = (unsigned int)(unsigned char)name[i];
        if (ch >= 'a' && ch <= 'z')
            ch = ch - 'a' + 'A';
        key[i + 1U] = (char)ch;
    }
    key[n + 1U] = 0;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_name_reserved(struct asmctx *c, const char *name)
{
    if (classify_token(c, name) != DAS_TOK_OTHER ||
        opcode_name_known(name))
        return 1;
    return streqi(name, "MACRO") || streqi(name, "ENDM") ||
        streqi(name, "REPT") || streqi(name, "IRP") ||
        streqi(name, "IRPC") || streqi(name, "ENDR") ||
        streqi(name, "INCLUDE") || streqi(name, "IF") ||
        streqi(name, "IFDEF") || streqi(name, "IFNDEF") ||
        streqi(name, "ELSE") || streqi(name, "ENDIF");
}

static int macro_param_seen(const char *first, const char *cur,
                            const char *name, size_t namelen)
{
    const char *p;

    p = first;
    while (p < cur) {
        const char *a;
        size_t n;

        while (p < cur && (isspace((unsigned char)*p) || *p == ','))
            p++;
        if (p >= cur)
            break;
        a = p;
        while (p < cur && isname((unsigned char)*p))
            p++;
        n = char_distance(a, p);
        if (macro_name_eq(a, n, name, namelen))
            return 1;
        while (p < cur && *p != ',')
            p++;
    }
    return 0;
}

static int macro_parse_definition(struct asmctx *c, char *line,
                                  char *name, size_t namesz,
                                  unsigned int *argc)
{
    struct das_parsed_line parsed;
    char *p;
    const char *params;
    size_t n;
    unsigned int count;

    *argc = 0U;
    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0 ||
        !streqi(parsed.key, "MACRO"))
        return 0;
    if (parsed.label != 0) {
        fprintf(stderr, DAS_DIAG("das: bad macro\n",
            "das: .macro directive cannot define a label: %s\n"),
            parsed.stmt);
        goto fail;
    }
    p = skipws(parsed.rest);
    if (!isname0((unsigned char)*p)) {
        fprintf(stderr, DAS_DIAG("das: bad macro\n",
            "das: malformed .macro definition: %s\n"), parsed.stmt);
        goto fail;
    }
    n = 0U;
    while (isname((unsigned char)*p)) {
        if (n + 1U >= namesz) {
            fprintf(stderr, DAS_DIAG("das: macro name long\n",
                "das: macro name is too long\n"));
            goto fail;
        }
        name[n++] = *p++;
    }
    name[n] = 0;
    /* Internal macro symbols reserve one otherwise-impossible name byte. */
    if (n >= DAS_MAX_NAME) {
        fprintf(stderr, DAS_DIAG("das: macro name long\n",
            "das: macro name is too long\n"));
        goto fail;
    }
    if (macro_name_reserved(c, name)) {
        fprintf(stderr, DAS_DIAG("das: macro name reserved\n",
            "das: macro name conflicts with an instruction or directive: %s\n"),
            name);
        goto fail;
    }
    p = skipws(p);
    if (*p == 0)
        return 1;
    params = p;
    count = 0U;
    for (;;) {
        char *a;
        size_t pn;

        p = skipws(p);
        if (!isname0((unsigned char)*p)) {
            fprintf(stderr, DAS_DIAG("das: bad macro args\n",
                "das: malformed .macro parameter list\n"));
            goto fail;
        }
        a = p;
        while (isname((unsigned char)*p))
            p++;
        pn = char_distance(a, p);
        if (macro_param_seen(params, a, a, pn)) {
            fprintf(stderr, DAS_DIAG("das: dup macro arg\n",
                "das: duplicate macro parameter: %.*s\n"),
                (int)pn, a);
            goto fail;
        }
        count++;
        if (count > DAS_MAX_MACRO_ARGS) {
            fprintf(stderr, DAS_DIAG("das: macro args many\n",
                "das: macro has more than %u parameters\n"),
                DAS_MAX_MACRO_ARGS);
            goto fail;
        }
        p = skipws(p);
        if (*p == 0)
            break;
        if (*p != ',') {
            fprintf(stderr, DAS_DIAG("das: bad macro args\n",
                "das: macro parameters must be comma-separated\n"));
            goto fail;
        }
        p++;
        if (*skipws(p) == 0) {
            fprintf(stderr, DAS_DIAG("das: bad macro args\n",
                "das: trailing comma in .macro parameter list\n"));
            goto fail;
        }
    }
    *argc = count;
    return 1;

fail:
    return -1;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1 || DAS_NATIVE_STAGE == 5
static int macro_structure_kind(struct asmctx *c, char *line)
{
    struct das_parsed_line parsed;

    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0)
        return 0;
    if (streqi(parsed.key, "MACRO"))
        return 1;
    if (streqi(parsed.key, "ENDM"))
        return 2;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_validate_endm(struct asmctx *c, char *line)
{
    struct das_parsed_line parsed;

    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0 ||
        !streqi(parsed.key, "ENDM"))
        return 0;
    if (parsed.label != 0 || *skipws(parsed.rest) != 0) {
        fprintf(stderr, DAS_DIAG("das: bad endm\n",
            "das: malformed .endm directive\n"));
        return -1;
    }
    return 1;
}

static int macro_arg_scan(const char *s, unsigned int wanted,
                          const char **arg, size_t *arglen,
                          unsigned int *count)
{
    const char *p;
    const char *start;
    const char *end;
    unsigned int n;
    unsigned int paren;
    unsigned int bracket;
    unsigned int brace;
    const char *next;

    p = s;
    while (*p != 0 && isspace((unsigned char)*p))
        p++;
    if (*p == 0 || *p == ';') {
        *count = 0U;
        return wanted == 0U ? 0 : -1;
    }
    start = p;
    n = 1U;
    paren = bracket = brace = 0U;
    for (;;) {
        unsigned int ch;

        ch = (unsigned int)(unsigned char)*p;
        if (ch == '\'' || ch == '"') {
            next = text_delimiter_end((char *)p);
            if (!next)
                goto fail;
            p = next + 1;
            continue;
        }
        next = lexical_span_end((char *)p);
        if (next != p) {
            p = next;
            continue;
        }
        if (ch == 0U && (paren != 0U || bracket != 0U || brace != 0U))
            goto fail;
        if (ch == '(') paren++;
        else if (ch == ')') { if (paren == 0U) goto fail; paren--; }
        else if (ch == '[') bracket++;
        else if (ch == ']') { if (bracket == 0U) goto fail; bracket--; }
        else if (ch == '{') brace++;
        else if (ch == '}') { if (brace == 0U) goto fail; brace--; }
        if ((ch == ',' || ch == 0U || ch == ';') &&
            paren == 0U && bracket == 0U && brace == 0U) {
            end = p;
            while (end > start && isspace((unsigned char)end[-1]))
                end--;
            while (start < end && isspace((unsigned char)*start))
                start++;
            if (start == end)
                goto fail;
            if (n == wanted && arg != 0 && arglen != 0) {
                *arg = start;
                *arglen = char_distance(start, end);
            }
            if (ch == ',') {
                n++;
                p++;
                start = p;
                continue;
            }
            if (paren != 0U || bracket != 0U || brace != 0U)
                goto fail;
            *count = n;
            return 0;
        }
        p++;
    }

fail:
    return -1;
}

static int macro_param_index(struct asmctx *c, unsigned int def_pos,
                             const char *name, size_t namelen,
                             char *scratch, unsigned int *index)
{
    struct das_parsed_line parsed;
    unsigned int next;
    char *p;
    unsigned int n;

    if (rept_store_read_line(c, def_pos, c->rept_spill.words,
            scratch, &next) != 0 ||
        parse_line_head(c, scratch, &parsed) == 0 || parsed.stmt == 0 ||
        !streqi(parsed.key, "MACRO"))
        return -1;
    p = skipws(parsed.rest);
    while (isname((unsigned char)*p))
        p++;
    p = skipws(p);
    n = 0U;
    while (*p != 0) {
        char *a;
        size_t len;

        if (*p == ',')
            p = skipws(p + 1);
        a = p;
        if (!isname0((unsigned char)*p))
            return -1;
        while (isname((unsigned char)*p))
            p++;
        len = char_distance(a, p);
        n++;
        if (macro_name_eq(a, len, name, namelen)) {
            *index = n;
            return 0;
        }
        p = skipws(p);
        if (*p != 0 && *p != ',')
            return -1;
    }
    return 1;
}

static int macro_append_text(char *out, size_t outsz, size_t *used,
                             const char *s, size_t n)
{
    if (*used + n >= outsz)
        return -1;
    if (n != 0U)
        memcpy(out + *used, s, n);
    *used += n;
    out[*used] = 0;
    return 0;
}

static int macro_append_arg(struct asmctx *c, unsigned int arg_pos,
                            unsigned int index, char *out, size_t outsz,
                            size_t *used, char *scratch)
{
    const char *a;
    size_t n;
    unsigned int count;
    unsigned int next;

    if (rept_store_read_line(c, arg_pos, c->rept_spill.words,
            scratch, &next) != 0 ||
        macro_arg_scan(scratch, index, &a, &n, &count) != 0 ||
        index == 0U || index > count)
        return -1;
    return macro_append_text(out, outsz, used, a, n);
}

static int iter_append_named(struct asmctx *c,
                             const struct das_iter_frame *frame,
                             const char *name, size_t namelen,
                             char *out, size_t outsz, size_t *used,
                             char *scratch)
{
    while (frame != 0) {
        unsigned int next;
        size_t n;

        if (rept_store_read_line(c, frame->name_pos, c->rept_spill.words,
                scratch, &next) != 0)
            return -1;
        n = strlen(scratch);
        if (macro_name_eq(scratch, n, name, namelen)) {
            if (rept_store_read_line(c, frame->value_pos,
                    c->rept_spill.words, scratch, &next) != 0)
                return -1;
            if (macro_append_text(out, outsz, used, scratch,
                    strlen(scratch)) != 0)
                return -1;
            return 1;
        }
        frame = frame->parent;
    }
    return 0;
}
#endif /* native stage */

#ifdef DAS_NATIVE_STAGE
struct das_cold_iter_substitute_v1 {
    struct asmctx *c;
    const struct das_iter_frame *frame;
    const char *in;
    char *out;
    size_t outsz;
    char *scratch;
};
#endif
#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 1
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int iter_substitute_line(struct asmctx *c,
                                const struct das_iter_frame *frame,
                                const char *in, char *out, size_t outsz,
                                char *scratch)
{
    struct das_cold_iter_substitute_v1 a;

    /* With no escape, expansion is an exact copy; avoid any overlay
     * reload for ordinary statements inside a repeated body. */
    if (frame == 0 || strchr(in, '\\') == 0) {
        strcopy(out, in, outsz);
        return strlen(in) < outsz ? 0 : -1;
    }
    a.c = c;
    a.frame = frame;
    a.in = in;
    a.out = out;
    a.outsz = outsz;
    a.scratch = scratch;
    return das_cold_call_v1(9U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int iter_substitute_line(struct asmctx *c,
                                const struct das_iter_frame *frame,
                                const char *in, char *out, size_t outsz,
                                char *scratch)
{
    const char *p;
    size_t used;
    const char *comment;

    if (frame == 0) {
        strcopy(out, in, outsz);
        return strlen(in) < outsz ? 0 : -1;
    }
    p = in;
    used = 0U;
    out[0] = 0;
    comment = template_comment_end(in);
    while (*p != 0) {
        if (p >= comment)
            return macro_append_text(out, outsz, &used, p, strlen(p));
        if (*p == '\\' && isname0((unsigned char)p[1])) {
            const char *q;
            size_t n;
            int found;

            q = p + 1;
            while (isname((unsigned char)*q))
                q++;
            n = char_distance(p + 1, q);
            found = iter_append_named(c, frame, p + 1, n, out, outsz,
                &used, scratch);
            if (found < 0)
                return -1;
            if (found > 0) {
                p = q;
                continue;
            }
        }
        if (macro_append_text(out, outsz, &used, p, 1U) != 0)
            return -1;
        p++;
    }
    return 0;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_substitute_line(struct asmctx *c, unsigned int def_pos,
                                 unsigned int arg_pos, unsigned int call_id,
                                 const char *in, char *out, size_t outsz,
                                 char *scratch,
                                 const struct das_iter_frame *iter_frame)
{
    const char *p;
    size_t used;
    const char *comment;

    p = in;
    used = 0U;
    out[0] = 0;
    comment = template_comment_end(in);
    while (*p != 0) {
        if (p >= comment)
            return macro_append_text(out, outsz, &used, p, strlen(p));
        if (*p == '\\') {
            const char *q;
            unsigned int index;

            q = p + 1;
            if (*q == 0) {
                fprintf(stderr, DAS_DIAG("das: bad macro escape\n",
                    "das: trailing backslash in macro body\n"));
                goto fail;
            }
            if (*q == '\\') {
                if (macro_append_text(out, outsz, &used, "\\", 1U) != 0)
                    goto fail;
                p += 2;
                continue;
            }
            if (*q == '(' && q[1] == ')') {
                p += 3;
                continue;
            }
            if (*q == '@') {
                char num[16];
                int nn;

                nn = (int)das_format_u10(num, call_id);
                if (macro_append_text(out, outsz, &used,
                        num, (size_t)nn) != 0)
                    goto fail;
                p += 2;
                continue;
            }
            if (*q >= '1' && *q <= '9') {
                index = (unsigned int)(*q - '0');
                if (macro_append_arg(c, arg_pos, index, out, outsz,
                        &used, scratch) != 0) {
                    fprintf(stderr, DAS_DIAG("das: bad macro arg\n",
                        "das: invalid positional macro argument \\%u\n"),
                        index);
                    goto fail;
                }
                p += 2;
                continue;
            }
            if (isname0((unsigned char)*q)) {
                const char *a;
                size_t n;
                int found;
                int iter_found;

                a = q;
                while (isname((unsigned char)*q))
                    q++;
                n = char_distance(a, q);
                found = macro_param_index(c, def_pos, a, n,
                    scratch, &index);
                if (found == 0) {
                    if (macro_append_arg(c, arg_pos, index, out, outsz,
                            &used, scratch) != 0)
                        goto fail;
                    p = q;
                    continue;
                }
                iter_found = iter_append_named(c, iter_frame, a, n,
                    out, outsz, &used, scratch);
                if (iter_found > 0) {
                    p = q;
                    continue;
                }
                if (iter_found < 0) {
                    goto fail;
                }
                {
                    fprintf(stderr, DAS_DIAG("das: unknown macro arg\n",
                        "das: unknown macro parameter in substitution: %.*s\n"),
                        (int)n, a);
                    goto fail;
                }
            }
            fprintf(stderr, DAS_DIAG("das: bad macro escape\n",
                "das: malformed macro substitution escape\n"));
            goto fail;
        }
        if (macro_append_text(out, outsz, &used, p, 1U) != 0)
            goto fail;
        p++;
    }
    return 0;

fail:
    return -1;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int macro_lookup(struct asmctx *c, const char *name,
                        unsigned int *def_pos)
{
    char key[DAS_MAX_NAME + 1];
    struct sym sym;

    if (macro_internal_key(name, key, sizeof(key)) != 0 ||
        !find_sym(c, key, &sym) || !symbol_visible_here(c, key))
        return 0;
    if ((sym.sec & DAS_SYM_KIND_MASK) != DAS_SYM_KIND_EQU)
        return 0;
    *def_pos = (unsigned int)(sym.off & DAS_WORD_MASK);
    return 1;
}

static int macro_frame_contains(const struct das_macro_frame *frame,
                                unsigned int def_pos)
{
    while (frame != 0) {
        if (frame->def_pos == def_pos)
            return 1;
        frame = frame->parent;
    }
    return 0;
}
#endif /* native stage */

#ifdef DAS_NATIVE_STAGE
struct das_cold_rept_find_end_v1 {
    struct asmctx *c;
    unsigned int first;
    unsigned int limit;
    unsigned int *end_line;
    unsigned int *after_end;
};
#endif
#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 1
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int rept_find_end(struct asmctx *c, unsigned int first,
                         unsigned int limit, unsigned int *end_line,
                         unsigned int *after_end)
{
    struct das_cold_rept_find_end_v1 a;
    a.c = c;
    a.first = first;
    a.limit = limit;
    a.end_line = end_line;
    a.after_end = after_end;
    return das_cold_call_v1(3U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int rept_find_end(struct asmctx *c, unsigned int first,
                         unsigned int limit, unsigned int *end_line,
                         unsigned int *after_end)
{
    unsigned int pos;
    unsigned int depth;
#ifdef DAS_NATIVE
    char *tmp;
#else
    char tmp[DAS_MAX_LINE];
#endif

#ifdef DAS_NATIVE
    tmp = das_native_tmp;
#endif
    pos = first;
    depth = 0U;
    while (pos < limit) {
        unsigned int next;
        int kind;

        if (rept_store_read_line(c, pos, limit, tmp, &next) != 0)
            return -1;
        kind = rept_structure_kind(c, tmp);
        if (kind == 1)
            depth++;
        else if (kind == 2) {
            if (depth == 0U) {
                *end_line = pos;
                *after_end = next;
                return 0;
            }
            depth--;
        }
        pos = next;
    }
    return -1;
}
#endif /* native stage */
#endif

#ifdef DAS_NATIVE_STAGE
struct das_cold_capture_rept_body_v1 {
    struct asmctx *c;
    struct das_char_reader *reader;
    char *line;
    char *tmp;
    unsigned int active_depth;
    unsigned int *first;
    unsigned int *after;
};
#endif
#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 1
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int capture_rept_body(struct asmctx *c, struct das_char_reader *reader,
                             char *line, char *tmp, unsigned int active_depth,
                             unsigned int *first, unsigned int *after
                             )
{
    struct das_cold_capture_rept_body_v1 a;
    a.c = c;
    a.reader = reader;
    a.line = line;
    a.tmp = tmp;
    a.active_depth = active_depth;
    a.first = first;
    a.after = after;
    return das_cold_call_v1(4U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int capture_rept_body(struct asmctx *c, struct das_char_reader *reader,
                             char *line, char *tmp, unsigned int active_depth,
                             unsigned int *first, unsigned int *after
                             )
{
    unsigned int nested;

    *first = c->rept_spill.words;
    nested = 0U;
    for (;;) {
        int lr;
        int kind;

        lr = das_read_line(reader, line, DAS_MAX_LINE, literal_word_operator);
        if (lr == DAS_INPUT_EOF) {
            fprintf(stderr, DAS_DIAG("das: unterminated rept\n",
                "das: unterminated .rept directive\n"));
            goto fail;
        }
        if (lr == DAS_INPUT_TOOLONG) {
            fprintf(stderr, DAS_DIAG("das: long line\n",
                "das: source line too long in .rept body\n"));
            goto fail;
        }
        if (lr == DAS_INPUT_ERROR) {
            fprintf(stderr, DAS_DIAG("das: bad input\n",
                "das: malformed input in .rept body\n"));
            goto fail;
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        kind = rept_structure_kind(c, tmp);
        if (kind == 2) {
            if (nested == 0U)
                break;
            nested--;
        } else if (kind == 1) {
            if (active_depth + nested >= DAS_MAX_REPT_DEPTH) {
                fprintf(stderr, DAS_DIAG("das: rept deep\n",
                    "das: repetition nesting too deep\n"));
                goto fail;
            }
            nested++;
        }
        if (rept_store_append_line(c, line) != 0) {
            fprintf(stderr, DAS_DIAG("das: rept scratch\n",
                "das: cannot retain bounded .rept body\n"));
            goto fail;
        }
    }
    *after = c->rept_spill.words;
    return 0;

fail:
    return -1;
}
#endif /* native stage */
#endif

#ifdef DAS_NATIVE_STAGE
struct das_cold_capture_macro_body_v1 {
    struct asmctx *c;
    struct das_char_reader *reader;
    const char *definition;
    char *line;
    char *tmp;
    unsigned int *def_pos;
};
#endif
#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 1
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int capture_macro_body(struct asmctx *c,
                              struct das_char_reader *reader,
                              const char *definition, char *line, char *tmp,
                              unsigned int *def_pos
                              )
{
    struct das_cold_capture_macro_body_v1 a;
    a.c = c;
    a.reader = reader;
    a.definition = definition;
    a.line = line;
    a.tmp = tmp;
    a.def_pos = def_pos;
    return das_cold_call_v1(5U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int capture_macro_body(struct asmctx *c,
                              struct das_char_reader *reader,
                              const char *definition, char *line, char *tmp,
                              unsigned int *def_pos
                              )
{
    char name[DAS_MAX_NAME + 1];
    char key[DAS_MAX_NAME + 1];
    struct sym old;
    unsigned int argc;

    strcopy(tmp, definition, DAS_MAX_LINE);
    if (macro_parse_definition(c, tmp, name, sizeof(name), &argc) <= 0)
        goto fail;
    if (macro_internal_key(name, key, sizeof(key)) != 0 || find_sym(c, key, &old)) {
        fprintf(stderr, DAS_DIAG("das: duplicate macro\n",
            "das: duplicate macro definition: %s\n"), name);
        goto fail;
    }
    *def_pos = c->rept_spill.words;
    if (rept_store_append_line(c, definition) != 0) {
        fprintf(stderr, DAS_DIAG("das: macro scratch\n",
            "das: cannot retain bounded macro definition\n"));
        goto fail;
    }
    for (;;) {
        int lr;
        int kind;

        lr = das_read_line(reader, line, DAS_MAX_LINE, literal_word_operator);
        if (lr == DAS_INPUT_EOF) {
            fprintf(stderr, DAS_DIAG("das: unterminated macro\n",
                "das: unterminated .macro directive\n"));
            goto fail;
        }
        if (lr == DAS_INPUT_TOOLONG) {
            fprintf(stderr, DAS_DIAG("das: long line\n",
                "das: source line too long in .macro body\n"));
            goto fail;
        }
        if (lr == DAS_INPUT_ERROR) {
            fprintf(stderr, DAS_DIAG("das: bad input\n",
                "das: malformed input in .macro body\n"));
            goto fail;
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        kind = macro_structure_kind(c, tmp);
        if (kind == 1) {
            fprintf(stderr, DAS_DIAG("das: nested macro def\n",
                "das: nested .macro definitions are not supported\n"));
            goto fail;
        }
        if (kind == 2) {
            strcopy(tmp, line, DAS_MAX_LINE);
            if (macro_validate_endm(c, tmp) <= 0)
                goto fail;
        }
        if (rept_store_append_line(c, line) != 0) {
            fprintf(stderr, DAS_DIAG("das: macro scratch\n",
                "das: cannot retain bounded macro body\n"));
            goto fail;
        }
        if (kind == 2)
            break;
    }
    add_sym(c, key, DAS_SEC_ABS | DAS_SYM_KIND_EQU, (das_word_t)*def_pos);
    mark_symbol_visible(c, key);
    return 0;

fail:
    return -1;
}
#endif /* native stage */
#endif

#ifdef DAS_NATIVE_STAGE
struct das_cold_discard_macro_body_v1 {
    struct asmctx *c;
    struct das_char_reader *reader;
    char *line;
    char *tmp;
};
#endif
#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 1
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int discard_macro_body(struct asmctx *c,
                              struct das_char_reader *reader,
                              char *line, char *tmp
                              )
{
    struct das_cold_discard_macro_body_v1 a;
    a.c = c;
    a.reader = reader;
    a.line = line;
    a.tmp = tmp;
    return das_cold_call_v1(6U, &a);
}
#endif /* native stage */
#else
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int discard_macro_body(struct asmctx *c,
                              struct das_char_reader *reader,
                              char *line, char *tmp
                              )
{
    for (;;) {
        int lr;
        int kind;

        lr = das_read_line(reader, line, DAS_MAX_LINE, literal_word_operator);
        if (lr == DAS_INPUT_EOF) {
            fprintf(stderr, DAS_DIAG("das: unterminated macro\n",
                "das: unterminated .macro directive\n"));
            return -1;
        }
        if (lr == DAS_INPUT_TOOLONG || lr == DAS_INPUT_ERROR) {
            fprintf(stderr, DAS_DIAG("das: bad macro input\n",
                "das: malformed input in .macro body\n"));
            return -1;
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        kind = macro_structure_kind(c, tmp);
        if (kind == 1) {
            fprintf(stderr, DAS_DIAG("das: nested macro def\n",
                "das: nested .macro definitions are not supported\n"));
            return -1;
        }
        if (kind == 2)
            return macro_validate_endm(c, tmp) > 0 ? 0 : -1;
    }
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_definition_end(struct asmctx *c, unsigned int def_pos,
                                unsigned int *first, unsigned int *after)
{
    unsigned int pos;
    unsigned int next;
#ifdef DAS_NATIVE
    char *tmp;
#else
    char tmp_store[DAS_MAX_LINE];
    char *tmp;
#endif

#ifdef DAS_NATIVE
    tmp = das_native_tmp;
#else
    tmp = tmp_store;
#endif
    if (rept_store_read_line(c, def_pos, c->rept_spill.words,
            tmp, &next) != 0)
        return -1;
    *first = next;
    pos = next;
    while (pos < c->rept_spill.words) {
        int kind;

        if (rept_store_read_line(c, pos, c->rept_spill.words,
                tmp, &next) != 0)
            return -1;
        kind = macro_structure_kind(c, tmp);
        if (kind == 1)
            return -1;
        if (kind == 2) {
            *after = pos;
            return 0;
        }
        pos = next;
    }
    return -1;
}
#endif /* native stage */

#ifdef DAS_NATIVE_STAGE
/* Preparation and materialization operate on one invocation. Keep
 * both in the same child residency; the label and result positions
 * are resident/parent-stack data, not pointers into the child. */
struct das_cold_macro_prepare_found_v1 {
    struct asmctx *c;
    struct das_parsed_line *parsed;
    char *scratch;
    char *label;
    size_t labelsz;
    unsigned int *def_pos;
    unsigned int *expanded_first;
    unsigned int *expanded_after;
    const struct das_iter_frame *iter_frame;
};
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_prepare_found(struct asmctx *c,
        struct das_parsed_line *parsed, char *scratch, char *label,
        size_t labelsz, unsigned int *def_pos, unsigned int *arg_pos,
        unsigned int *call_id)
{
    unsigned int expected;
    unsigned int count;
    unsigned int next;
    size_t n;

    if (rept_store_read_line(c, *def_pos, c->rept_spill.words,
            scratch, &next) != 0 ||
        macro_parse_definition(c, scratch, label, labelsz,
            &expected) <= 0)
        goto fail;
    if (macro_arg_scan(parsed->rest, 0U, 0, 0, &count) != 0) {
        fprintf(stderr, DAS_DIAG("das: bad macro invocation\n",
            "das: malformed macro invocation arguments: %s\n"), parsed->stmt);
        goto fail;
    }
    if (count != expected) {
        fprintf(stderr, DAS_DIAG("das: macro arg count\n",
            "das: macro %s expects %u arguments, got %u\n"),
            label, expected, count);
        goto fail;
    }
    /* The definition-name scratch is not an invocation label. */
    label[0] = 0;
    *arg_pos = c->rept_spill.words;
    if (rept_store_append_line(c, parsed->rest) != 0) {
        fprintf(stderr, DAS_DIAG("das: macro scratch\n",
            "das: cannot retain macro invocation arguments\n"));
        goto fail;
    }
    *call_id = c->source_serial;
    if (parsed->label != 0) {
        n = parsed->label_len;
        if (n + 2U > labelsz)
            goto fail;
        memcpy(label, parsed->label, n);
        label[n] = ':';
        label[n + 1U] = 0;
    }
    return 1;

fail:
    return -1;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int macro_prepare_invocation(struct asmctx *c, char *line,
                                    char *scratch, char *label,
                                    size_t labelsz, unsigned int *def_pos,
#ifdef DAS_NATIVE_STAGE
                                    unsigned int *expanded_first,
                                    unsigned int *expanded_after,
                                    unsigned int depth,
                                    const struct das_macro_frame *macro,
                                    const struct das_iter_frame *iter)
#else
                                    unsigned int *arg_pos,
                                    unsigned int *call_id)
#endif
{
    struct das_parsed_line parsed;
    int found;

    label[0] = 0;
    if (parse_line_head(c, line, &parsed) == 0 || parsed.stmt == 0)
        return 0;
    /* Macro names cannot shadow dotted directives or real opcodes. */
    if (parsed.stmt[0] == '.' ||
        opcode_name_known(parsed.key))
        return 0;
    found = macro_lookup(c, parsed.key, def_pos);
    if (!found)
        return 0;
#ifdef DAS_NATIVE_STAGE
    {
        struct das_cold_macro_prepare_found_v1 a;
        /* Reject recursive or too-deep invocation before materializing
         * its body. A rejected invocation has no valid output. */
        if (depth >= DAS_MAX_MACRO_DEPTH || macro_frame_contains(macro, *def_pos))
            return -1;
        a.c = c;
        a.parsed = &parsed;
        a.scratch = scratch;
        a.label = label;
        a.labelsz = labelsz;
        a.def_pos = def_pos;
        a.expanded_first = expanded_first;
        a.expanded_after = expanded_after;
        a.iter_frame = iter;
        return das_cold_call_v1(7U, &a);
    }
#else
    return macro_prepare_found(c, &parsed, scratch, label, labelsz,
        def_pos, arg_pos, call_id);
#endif
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_materialize(struct asmctx *c, unsigned int def_pos,
                             unsigned int arg_pos, unsigned int call_id,
                             unsigned int first, unsigned int after,
                             unsigned int *expanded_first,
                             unsigned int *expanded_after,
                             const struct das_iter_frame *iter_frame)
{
    unsigned int pos;
#ifdef DAS_NATIVE
    char *raw;
    char *line;
    char *scratch;
#else
    char raw_store[DAS_MAX_LINE];
    char line_store[DAS_MAX_LINE];
    char scratch_store[DAS_MAX_LINE];
    char *raw;
    char *line;
    char *scratch;
#endif

#ifdef DAS_NATIVE
    raw = das_native_line;
    line = das_native_tmp;
    scratch = das_native_inc;
#else
    raw = raw_store;
    line = line_store;
    scratch = scratch_store;
#endif
    *expanded_first = c->rept_spill.words;
    pos = first;
    while (pos < after) {
        unsigned int next;

        if (rept_store_read_line(c, pos, after, raw, &next) != 0)
            return -1;
        pos = next;
        if (macro_substitute_line(c, def_pos, arg_pos, call_id, raw, line,
                DAS_MAX_LINE, scratch, iter_frame) != 0) {
            fprintf(stderr, DAS_DIAG("das: macro expansion\n",
                "das: macro expansion line is malformed or too long\n"));
            return -1;
        }
        if (rept_store_append_line(c, line) != 0) {
            fprintf(stderr, DAS_DIAG("das: macro scratch\n",
                "das: cannot retain bounded macro expansion\n"));
            return -1;
        }
    }
    *expanded_after = c->rept_spill.words;
    return 0;
}
#endif /* native stage */

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
static int macro_expand_body(struct asmctx *c, unsigned int def_pos,
        unsigned int arg_pos, unsigned int call_id,
        unsigned int *expanded_first, unsigned int *expanded_after,
        const struct das_iter_frame *iter_frame)
{
    unsigned int first, after;
    if (macro_definition_end(c, def_pos, &first, &after) != 0)
        return -1;
    return macro_materialize(c, def_pos, arg_pos, call_id, first, after,
        expanded_first, expanded_after, iter_frame);
}
#endif /* native stage */

#ifndef DAS_NATIVE_STAGE
static int pass1_file(struct asmctx *c, const char *infile, int *sec,
                      int depth, int input_format,
                      struct das_cond_state *cond, unsigned int rept_depth,
                      const struct das_macro_frame *macro_frame,
                      unsigned int macro_depth,
                      const struct das_iter_frame *iter_frame);
static int pass1_rept_body(struct asmctx *c, const char *source_path,
                           unsigned int first, unsigned int after, int *sec,
                           int include_depth, int input_format,
                           struct das_cond_state *cond,
                           unsigned int rept_depth,
                           const struct das_macro_frame *macro_frame,
                           unsigned int macro_depth,
                           const struct das_iter_frame *iter_frame);

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int pass1_iter_body(struct asmctx *c, const char *source_path,
                           int kind, unsigned int name_pos,
                           unsigned int values_pos, unsigned int first,
                           unsigned int after, int *sec, int include_depth,
                           int input_format, struct das_cond_state *cond,
                           unsigned int rept_depth,
                           const struct das_macro_frame *macro_frame,
                           unsigned int macro_depth,
                           const struct das_iter_frame *parent_iter)
{
    struct das_iter_frame frame;
    unsigned int cursor;
    unsigned int started;
    unsigned int quote;

    cursor = 0U;
    started = 0U;
    quote = 0U;
    for (;;) {
        unsigned int value_pos;
        int rc;

        if (kind == DAS_REPT_IRP)
            rc = iter_irp_next(c, values_pos, &cursor, &started,
                &value_pos);
        else
            rc = iter_irpc_next(c, values_pos, &cursor, &started, &quote,
                &value_pos);
        if (rc < 0) {
            fprintf(stderr, DAS_DIAG("das: bad iter\n",
                "das: malformed .%s value list\n"),
                kind == DAS_REPT_IRP ? "irp" : "irpc");
            return 1;
        }
        if (rc == 0)
            break;
        frame.name_pos = name_pos;
        frame.value_pos = value_pos;
        frame.parent = parent_iter;
        if (pass1_rept_body(c, source_path, first, after, sec,
                include_depth, input_format, cond, rept_depth,
                macro_frame, macro_depth, &frame))
            return 1;
    }
    return 0;
}

#endif /* layout legacy */
#endif /* legacy recursion */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
static int source_advance(struct asmctx *c)
{
    if (c->source_serial >= DAS_HALF_MASK) {
        fprintf(stderr, DAS_DIAG("das: source too large\n",
            "das: too many expanded source lines\n"));
        return 1;
    }
    c->source_serial++;
    return 0;
}

static int pass1_ir_line(struct asmctx *c, char *line, int *sec)
{
    if (ir_store_append_line(c, line) != 0) {
        fprintf(stderr, DAS_DIAG("das: ir scratch\n",
            "das: cannot retain expanded phase stream\n"));
        return 1;
    }
    return pass1_line(c, line, sec);
}

static int pass1_ir_reset(struct asmctx *c)
{
#if DAS_ENABLE_OPTIMIZER
    opt_reset(c);
    if (ir_store_control(c, DAS_IR_RESET) != 0) {
        fprintf(stderr, DAS_DIAG("das: ir scratch\n",
            "das: cannot retain optimizer phase barrier\n"));
        return 1;
    }
#else
    (void)c;
#endif
    return 0;
}

static int pass1_ir_guard(struct asmctx *c)
{
#if DAS_ENABLE_OPTIMIZER
    c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
    if (ir_store_control(c, DAS_IR_GUARD) != 0) {
        fprintf(stderr, DAS_DIAG("das: ir scratch\n",
            "das: cannot retain labeled-entry phase barrier\n"));
        return 1;
    }
#else
    (void)c;
#endif
    return 0;
}

#ifndef DAS_NATIVE_STAGE
static int pass1_macro_invoke(struct asmctx *c, const char *source_path,
                              const char *label, unsigned int def_pos,
                              unsigned int arg_pos, unsigned int call_id,
                              int *sec, int include_depth, int input_format,
                              struct das_cond_state *cond,
                              unsigned int rept_depth,
                              const struct das_macro_frame *macro_frame,
                              unsigned int macro_depth,
                              const struct das_iter_frame *iter_frame)
{
    struct das_macro_frame frame;
    unsigned int expanded_first;
    unsigned int expanded_after;

    if (macro_depth >= DAS_MAX_MACRO_DEPTH) {
        fprintf(stderr, DAS_DIAG("das: macro deep\n",
            "das: macro invocation nesting too deep\n"));
        return 1;
    }
    if (macro_frame_contains(macro_frame, def_pos)) {
        fprintf(stderr, DAS_DIAG("das: macro recursion\n",
            "das: recursive macro invocation is not allowed\n"));
        return 1;
    }
    if (macro_expand_body(c, def_pos, arg_pos, call_id,
            &expanded_first, &expanded_after, iter_frame) != 0) {
        fprintf(stderr, DAS_DIAG("das: macro scratch\n",
            "das: malformed retained macro definition\n"));
        return 1;
    }
    if (label[0] != 0) {
        char label_line[DAS_MAX_NAME + 2U];

        strcopy(label_line, label, sizeof(label_line));
        if (pass1_ir_line(c, label_line, sec))
            return 1;
        /*
         * The invocation label names the first emitted expansion word.  The
         * expanded source line itself carries no label, so keep a conservative
         * one-word optimizer barrier to preserve labeled/XCT entry semantics.
         */
        if (pass1_ir_guard(c))
            return 1;
    }
    frame.def_pos = def_pos;
    frame.parent = macro_frame;
    return pass1_rept_body(c, source_path, expanded_first, expanded_after,
        sec, include_depth, input_format, cond, rept_depth, &frame,
        macro_depth + 1U, iter_frame);
}

static int pass1_rept_body(struct asmctx *c, const char *source_path,
                           unsigned int first, unsigned int after, int *sec,
                           int include_depth, int input_format,
                           struct das_cond_state *cond,
                           unsigned int rept_depth,
                           const struct das_macro_frame *macro_frame,
                           unsigned int macro_depth,
                           const struct das_iter_frame *iter_frame)
{
    unsigned int pos;
    unsigned int cond_start_depth;
#ifdef DAS_NATIVE
    char *line;
    char *tmp;
    char *inc;
    char *dir;
    char *path;
    size_t dir_cap;
    size_t path_cap;
#else
    char line[DAS_MAX_LINE];
    char tmp[DAS_MAX_LINE];
    char inc[DAS_MAX_LINE];
    char dir[DAS_MAX_LINE];
    char path[DAS_MAX_LINE * 2U];
#endif

#ifdef DAS_NATIVE
    line = das_native_line;
    tmp = das_native_tmp;
    inc = das_native_inc;
    /* After parse_include_line(), tmp is dead until the next source
     * line.  Use that storage for the include directory rather than
     * retaining an additional resident path buffer. */
    dir = das_native_tmp;
    path = das_native_file_paths[(unsigned int)include_depth];
    dir_cap = KPATH_MAX_CHARS + 1U;
    path_cap = sizeof(das_native_file_paths[0]);
#endif
    pos = first;
    cond_start_depth = cond->depth;
    while (pos < after) {
        unsigned int next;
        int handled;
        unsigned int dot;
        unsigned int count;
        int kind;
        int ir;

        if (rept_store_read_line(c, pos, after, line, &next) != 0)
            goto fail;
        pos = next;
        if (source_advance(c))
            goto fail;
        if (iter_frame != 0) {
            if (iter_substitute_line(c, iter_frame, line, tmp,
                    DAS_MAX_LINE, inc) != 0) {
                fprintf(stderr, DAS_DIAG("das: iter expansion\n",
                    "das: iterator expansion line is malformed or too long\n"));
                goto fail;
            }
            strcopy(line, tmp, DAS_MAX_LINE);
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        dot = sec_base(c, *sec) + c->loc[*sec];
        c->eval_section = *sec;
        if (conditional_line(c, tmp, cond, dot, &handled))
            goto fail;
        if (handled) {
            if (pass1_ir_reset(c))
                goto fail;
            continue;
        }
        if (!cond_active(cond)) {
            strcopy(tmp, line, DAS_MAX_LINE);
            if (macro_structure_kind(c, tmp) != 0) {
                fprintf(stderr, DAS_DIAG("das: macro in rept\n",
                    "das: .macro/.endm directives are not allowed inside .rept bodies\n"));
                goto fail;
            }
            if (pass1_ir_reset(c))
                goto fail;
            continue;
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        kind = macro_structure_kind(c, tmp);
        if (kind != 0) {
            fprintf(stderr, DAS_DIAG("das: macro in rept\n",
                "das: .macro/.endm directives are not allowed inside .rept bodies\n"));
            goto fail;
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        c->eval_section = *sec;
        if (rept_count_line(c, tmp, dot, &count, &kind))
            goto fail;
        if (kind == DAS_REPT_END) {
            fprintf(stderr, DAS_DIAG("das: unmatched endr\n",
                "das: unmatched .endr directive\n"));
            goto fail;
        }
        if (kind == DAS_REPT_BLOCK || kind == DAS_REPT_IRP ||
            kind == DAS_REPT_IRPC) {
            unsigned int end_line;
            unsigned int after_end;
            unsigned int name_pos;
            unsigned int values_pos;

            if (rept_depth >= DAS_MAX_REPT_DEPTH) {
                fprintf(stderr, DAS_DIAG("das: rept deep\n",
                    "das: repetition nesting too deep\n"));
                goto fail;
            }
            if (rept_find_end(c, pos, after, &end_line, &after_end) != 0) {
                fprintf(stderr, DAS_DIAG("das: unterminated rept\n",
                    "das: unterminated nested repetition directive\n"));
                goto fail;
            }
            if (kind == DAS_REPT_BLOCK) {
                unsigned int i;

                for (i = 0U; i < count; i++) {
                    if (pass1_rept_body(c, source_path, pos, end_line, sec,
                            include_depth, input_format, cond,
                            rept_depth + 1U, macro_frame, macro_depth,
                            iter_frame))
                        goto fail;
                }
            } else {
                strcopy(tmp, line, DAS_MAX_LINE);
                if (iter_store_spec(c, tmp, &name_pos, &values_pos) != 0 ||
                    pass1_iter_body(c, source_path, kind, name_pos,
                        values_pos, pos, end_line, sec, include_depth,
                        input_format, cond, rept_depth + 1U, macro_frame,
                        macro_depth, iter_frame))
                    goto fail;
            }
            pos = after_end;
            if (pass1_ir_reset(c))
                goto fail;
            continue;
        }
        {
            unsigned int nested_def;
            unsigned int nested_args;
            unsigned int nested_call;
            char label[DAS_MAX_NAME + 2U];
            int mr;

            strcopy(tmp, line, DAS_MAX_LINE);
            mr = macro_prepare_invocation(c, tmp, inc, label, sizeof(label),
                &nested_def, &nested_args, &nested_call);
            if (mr < 0)
                goto fail;
            if (mr > 0) {
                if (pass1_macro_invoke(c, source_path, label, nested_def,
                        nested_args, nested_call, sec, include_depth,
                        input_format, cond, rept_depth, macro_frame,
                        macro_depth, iter_frame))
                    goto fail;
                continue;
            }
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        ir = parse_include_line(tmp, inc, DAS_MAX_LINE);
        if (ir < 0) {
            fprintf(stderr, DAS_DIAG("das: bad include\n",
                "das: bad include directive in repeated body\n"));
            goto fail;
        }
        if (ir > 0) {
            if (pass1_ir_reset(c))
                goto fail;
#ifdef DAS_NATIVE
            dirname_of(source_path, dir, dir_cap);
            join_path(dir, inc, path, path_cap);
#else
            dirname_of(source_path, dir, sizeof(dir));
            join_path(dir, inc, path, sizeof(path));
#endif
            if (pass1_file(c, path, sec, include_depth + 1,
                    input_format, cond, rept_depth, macro_frame, macro_depth,
                    iter_frame))
                goto fail;
        } else if (pass1_ir_line(c, line, sec)) {
            goto fail;
        }
    }
    if (cond->depth != cond_start_depth) {
        fprintf(stderr, DAS_DIAG("das: rept conditional\n",
            "das: conditional cannot cross a .rept boundary\n"));
        goto fail;
    }
    return 0;

fail:
    return 1;
}

static int pass1_file(struct asmctx *c, const char *infile, int *sec,
                      int depth, int input_format,
                      struct das_cond_state *cond, unsigned int rept_depth,
                      const struct das_macro_frame *macro_frame,
                      unsigned int macro_depth,
                      const struct das_iter_frame *iter_frame)
{
    FILE *f;
#ifndef DAS_NATIVE
    struct host_char_input chars;
#endif
    struct host_word_input words;
#ifdef DAS_NATIVE
    /* Both decoder representations occupy the same stack storage. */
    union {
        struct das_s6reader s6;
        struct das_a7reader a7;
    } source;
#else
    struct das_s6reader s6;
#endif
    struct das_char_reader reader;
    char *line;
    char *inc;
    char *dir;
    char *path;
    char *tmp;
    size_t dir_cap;
    size_t path_cap;
#ifndef DAS_NATIVE
    char line_store[DAS_MAX_LINE];
    char inc_store[DAS_MAX_LINE];
    char dir_store[DAS_MAX_LINE];
    char path_store[DAS_MAX_LINE * 2U];
    char tmp_store[DAS_MAX_LINE];
    char char_store[DAS_CHAR_INPUT_BUFFER];
    das_word_t word_store[DAS_WORD_INPUT_BUFFER];
#else
    das_word_t word_store[DAS_WORD_INPUT_BUFFER];
#endif
    int lr;
    unsigned int cond_start_depth;
    cond_start_depth = cond->depth;
#if DAS_ENABLE_OPTIMIZER
    if (depth == 0) {
        c->opt_skip_next = 0U;
        c->opt_current_may_be_skipped = 0U;
    }
#endif
    if (depth > (int)DAS_MAX_INCLUDE_DEPTH) {
        fprintf(stderr, DAS_DIAG("das: include deep\n", "das: include nesting too deep\n"));
        return 1;
    }
#ifdef DAS_NATIVE
    line = das_native_line;
    inc = das_native_inc;
    /* Include lookup consumes the parsed line before building the path.
     * The same transient buffer serves as dirname storage. */
    dir = das_native_tmp;
    path = das_native_file_paths[(unsigned int)depth];
    tmp = das_native_tmp;
    words.buffer = word_store;
    dir_cap = KPATH_MAX_CHARS + 1U;
    path_cap = sizeof(das_native_file_paths[0]);
#else
    line = line_store;
    inc = inc_store;
    dir = dir_store;
    path = path_store;
    tmp = tmp_store;
    chars.buffer = char_store;
    words.buffer = word_store;
    dir_cap = sizeof(dir_store);
    path_cap = sizeof(path_store);
#endif
    f = fopen(infile, "rb");
    if (!f) {
        perror(infile);
        return 1;
    }
#ifndef DAS_NATIVE
    chars.file = f;
    chars.pos = 0U;
    chars.count = 0U;
#endif
    words.file = f;
    words.pos = 0U;
    words.count = 0U;
#ifdef DAS_NATIVE
    if (input_format == DAS_INPUT_ASCII) {
        das_a7_init(&source.a7, host_word_get, &words);
        reader.get = das_a7_get;
        reader.arg = &source.a7;
    } else {
        das_s6_init(&source.s6, host_word_get, &words);
        reader.get = das_s6_get;
        reader.arg = &source.s6;
    }
#else
    if (input_format == DAS_INPUT_AUTO)
        input_format = host_file_is_s6rec(f) ? DAS_INPUT_S6REC :
            DAS_INPUT_ASCII;
    if (input_format == DAS_INPUT_S6REC) {
        das_s6_init(&s6, host_word_get, &words);
        reader.get = das_s6_get;
        reader.arg = &s6;
    } else {
        reader.get = host_char_get;
        reader.arg = &chars;
    }
#endif
    reader.cstate = 0U;
    for (;;) {
        int ir;

        lr = das_read_line(&reader, line, DAS_MAX_LINE, literal_word_operator);
        if (lr == DAS_INPUT_EOF)
            break;
        if (lr == DAS_INPUT_TOOLONG) {
            fprintf(stderr, DAS_DIAG("das: long line: %s\n", "das: source line too long in %s\n"), infile);
            goto fail;
        }
        if (lr == DAS_INPUT_ERROR) {
            fprintf(stderr, DAS_DIAG("das: bad input: %s\n", "das: malformed input in %s\n"), infile);
            goto fail;
        }
        if (source_advance(c)) {
            goto fail;
        }
        if (iter_frame != 0) {
            if (iter_substitute_line(c, iter_frame, line, tmp,
                    DAS_MAX_LINE, inc) != 0) {
                fprintf(stderr, DAS_DIAG("das: iter expansion\n",
                    "das: iterator expansion line is malformed or too long in %s\n"),
                    infile);
                goto fail;
            }
            strcopy(line, tmp, DAS_MAX_LINE);
        }
        {
            int handled;
            unsigned int dot;

            strcopy(tmp, line, DAS_MAX_LINE);
            dot = sec_base(c, *sec) + c->loc[*sec];
            c->eval_section = *sec;
            if (conditional_line(c, tmp, cond, dot, &handled)) {
                goto fail;
            }
            if (handled) {
                if (pass1_ir_reset(c)) {
                    goto fail;
                }
                continue;
            }
            if (!cond_active(cond)) {
                int mkind;

                strcopy(tmp, line, DAS_MAX_LINE);
                mkind = macro_structure_kind(c, tmp);
                if (mkind == 1 && discard_macro_body(c, &reader, line, tmp
                        ) != 0) {
                    goto fail;
                }
                if (pass1_ir_reset(c)) {
                    goto fail;
                }
                continue;
            }
        }
        {
            int mkind;

            strcopy(tmp, line, DAS_MAX_LINE);
            mkind = macro_structure_kind(c, tmp);
            if (mkind == 2) {
                fprintf(stderr, DAS_DIAG("das: unmatched endm\n",
                    "das: unmatched .endm directive in %s\n"), infile);
                goto fail;
            }
            if (mkind == 1) {
                unsigned int macro_pos;

                if (macro_depth != 0U) {
                    fprintf(stderr, DAS_DIAG("das: nested macro def\n",
                        "das: macro definitions during macro expansion are not supported\n"));
                    goto fail;
                }
                if (capture_macro_body(c, &reader, line, line, tmp, &macro_pos
                        ) != 0) {
                    goto fail;
                }
                if (pass1_ir_reset(c)) {
                    goto fail;
                }
                continue;
            }
        }
        {
            unsigned int count;
            unsigned int dot;
            int kind;

            dot = sec_base(c, *sec) + c->loc[*sec];
            strcopy(tmp, line, DAS_MAX_LINE);
            c->eval_section = *sec;
            if (rept_count_line(c, tmp, dot, &count, &kind)) {
                goto fail;
            }
            if (kind == DAS_REPT_END) {
                fprintf(stderr, DAS_DIAG("das: unmatched endr\n",
                    "das: unmatched .endr directive in %s\n"), infile);
                goto fail;
            }
            if (kind == DAS_REPT_BLOCK || kind == DAS_REPT_IRP ||
                kind == DAS_REPT_IRPC) {
                unsigned int body_first;
                unsigned int body_after;
                unsigned int name_pos;
                unsigned int values_pos;

                if (rept_depth >= DAS_MAX_REPT_DEPTH) {
                    fprintf(stderr, DAS_DIAG("das: rept deep\n",
                        "das: repetition nesting too deep in %s\n"), infile);
                    goto fail;
                }
                name_pos = 0U;
                values_pos = 0U;
                if (kind != DAS_REPT_BLOCK) {
                    strcopy(tmp, line, DAS_MAX_LINE);
                    if (iter_store_spec(c, tmp, &name_pos, &values_pos) != 0) {
                        fprintf(stderr, DAS_DIAG("das: iter scratch\n",
                            "das: cannot retain iterator specification in %s\n"),
                            infile);
                        goto fail;
                    }
                }
                if (capture_rept_body(c, &reader, line, tmp,
                        rept_depth + 1U, &body_first, &body_after
                        ) != 0) {
                    goto fail;
                }
                if (pass1_ir_reset(c)) {
                    goto fail;
                }
                if (kind == DAS_REPT_BLOCK) {
                    unsigned int i;

                    for (i = 0U; i < count; i++) {
                        if (pass1_rept_body(c, infile, body_first, body_after,
                                sec, depth, input_format, cond,
                                rept_depth + 1U, macro_frame, macro_depth,
                                iter_frame)) {
                            goto fail;
                        }
                    }
                } else {
                    if (pass1_iter_body(c, infile, kind, name_pos, values_pos,
                            body_first, body_after, sec, depth, input_format,
                            cond, rept_depth + 1U, macro_frame, macro_depth,
                            iter_frame)) {
                        goto fail;
                    }
                }
                continue;
            }
        }
        {
            unsigned int nested_def;
            unsigned int nested_args;
            unsigned int nested_call;
            char label[DAS_MAX_NAME + 2U];
            int mr;

            strcopy(tmp, line, DAS_MAX_LINE);
            mr = macro_prepare_invocation(c, tmp, inc, label, sizeof(label),
                &nested_def, &nested_args, &nested_call);
            if (mr < 0) {
                goto fail;
            }
            if (mr > 0) {
                if (pass1_macro_invoke(c, infile, label, nested_def,
                        nested_args, nested_call, sec, depth, input_format,
                        cond, rept_depth, macro_frame, macro_depth,
                        iter_frame)) {
                    goto fail;
                }
                continue;
            }
        }
        strcopy(tmp, line, DAS_MAX_LINE);
        ir = parse_include_line(tmp, inc, DAS_MAX_LINE);
        if (ir < 0) {
            fprintf(stderr, DAS_DIAG("das: bad include: %s\n", "das: bad include directive in %s\n"), infile);
            goto fail;
        }
        if (ir > 0) {
            if (pass1_ir_reset(c)) {
                goto fail;
            }
            dirname_of(infile, dir, dir_cap);
            join_path(dir, inc, path, path_cap);
            if (pass1_file(c, path, sec, depth + 1, input_format, cond,
                    rept_depth, macro_frame, macro_depth, iter_frame)) {
                goto fail;
            }
        } else {
            if (pass1_ir_line(c, line, sec)) {
                goto fail;
            }
        }
    }
    if ((reader.cstate & DAS_CSTATE_COMMENT) != 0U) {
        fprintf(stderr, DAS_DIAG("das: bad comment\n",
            "das: unterminated /* comment in %s\n"), infile);
        goto fail;
    }
    if (cond->depth != cond_start_depth) {
        fprintf(stderr, DAS_DIAG("das: unterminated if\n",
            "das: unterminated conditional in %s\n"), infile);
        goto fail;
    }
    fclose(f);
    return 0;

fail:
    fclose(f);
    return 1;
}
#endif /* legacy recursion */
#endif /* native stage */
#endif

/*
 * Native expansion uses one reader and an explicit, bounded frame stack.
 * Each frame describes either a source file or a retained expansion.
 * Parent source readers are suspended at their exact word/character
 * position; only unread buffered words are rewound. No C recursion is
 * used for INCLUDE, macro, REPT or iterator nesting.
 */
#ifdef DAS_NATIVE_STAGE

#if DAS_NATIVE_STAGE == 1
struct das_exp_reader_v1 {
    struct host_word_input words;
    union {
        struct das_s6reader s6;
        struct das_a7reader a7;
    } source;
    struct das_char_reader reader;
    das_word_t buffer[DAS_WORD_INPUT_BUFFER];
};

/* Suspend without retaining a separate read-ahead buffer per file. */
static int das_exp_suspend_v1(struct das_exp_frame_v1 *f,
                              struct das_exp_reader_v1 *r, int format)
{
    kword_t pos;
    unsigned int unread = r->words.count - r->words.pos;
    if (unread != 0U) {
        pos = dsys_seek(r->words.file->fd, 0UL, SYS_SEEK_CUR);
        if (pos == (kword_t)-1 || pos < unread ||
            dsys_seek(r->words.file->fd, pos-unread, SYS_SEEK_SET) != pos-unread)
            return -1;
    }
    f->u.file.cstate = r->reader.cstate;
    if (format == DAS_INPUT_ASCII) {
        f->u.file.packed = r->source.a7.packed;
        f->u.file.slot = r->source.a7.slot;
        f->u.file.end = r->source.a7.ended;
    } else {
        f->u.file.packed = r->source.s6.packed;
        f->u.file.slot = r->source.s6.slot;
        f->u.file.left = r->source.s6.left;
        f->u.file.end = r->source.s6.newline;
    }
    return 0;
}

static void das_exp_resume_v1(struct das_exp_frame_v1 *f,
                               struct das_exp_reader_v1 *r, int format)
{
    r->words.file = f->u.file.file;
    r->words.buffer = r->buffer;
    r->words.pos = r->words.count = 0U;
    if (format == DAS_INPUT_ASCII) {
        das_a7_init(&r->source.a7, host_word_get, &r->words);
        r->source.a7.packed = f->u.file.packed;
        r->source.a7.slot = f->u.file.slot;
        r->source.a7.ended = f->u.file.end;
        r->reader.get = das_a7_get;
        r->reader.arg = &r->source.a7;
    } else {
        das_s6_init(&r->source.s6, host_word_get, &r->words);
        r->source.s6.packed = f->u.file.packed;
        r->source.s6.slot = f->u.file.slot;
        r->source.s6.left = f->u.file.left;
        r->source.s6.newline = f->u.file.end;
        r->reader.get = das_s6_get;
        r->reader.arg = &r->source.s6;
    }
    r->reader.cstate = f->u.file.cstate;
}

/* Return 1 for another iteration, 0 at completion, -1 on error. */
static int das_exp_next_v1(struct asmctx *c, struct das_exp_frame_v1 *f,
                            struct das_iter_frame *iters)
{
    struct das_iter_frame *it;
    unsigned int value;
    f->u.body.pos = f->u.body.first;
    if (f->kind == DAS_REPT_BLOCK || f->kind == DAS_EXP_MACRO) {
        if (f->u.body.left == 0U)
            return 0;
        --f->u.body.left;
        return 1;
    }
    /* Values form a contiguous run of existing repetition records.
     * Only the header is needed here; substitution reads the value. */
    it = &iters[f->iter_depth-1U];
    value = it->next_pos;
    if (value == f->u.body.left)
        return 0;
    {
        das_word_t header;
        unsigned int words;
        if (value > f->u.body.left ||
            wordfile_read(&c->rept_spill, value, &header, 1U) != 0 ||
            header >= DAS_MAX_LINE)
            return -1;
        words = 1U + ((unsigned int)header + DAS_TARGET_CHARS_PER_WORD - 1U) /
            DAS_TARGET_CHARS_PER_WORD;
        if (words > f->u.body.left - value)
            return -1;
        it->next_pos = value + words;
    }
    it->value_pos = value;
    return 1;
}

/* The child inherits nesting context, not the parent's mutable reader. */
static struct das_exp_frame_v1 *das_exp_push_v1(
    struct das_exp_frame_v1 *f, struct das_exp_reader_v1 *r,
    int format, unsigned int kind, unsigned int cond_depth)
{
    struct das_exp_frame_v1 *n;
    if (f == &das_exp_frames_v1[DAS_EXP_FRAMES-1U])
        return 0;
    if (f->kind == DAS_EXP_FILE && das_exp_suspend_v1(f,r,format) != 0)
        return 0;
    n = f+1;
    memset(n,0,sizeof(*n));
    n->kind = kind;
    n->depth = f->depth;
    n->macro_depth = f->macro_depth;
    n->rept_depth = f->rept_depth;
    n->iter_depth = f->iter_depth;
    n->cond_depth = cond_depth;
    return n;
}

static void das_exp_path_text_v14(const kword_t *path, char *out)
{
    unsigned int n = (unsigned int)*path++;
    unsigned int i;
    kword_t word;
    /* All path records were bounded and packed by das_native_pack_path.
     * Consume one packed word per six characters. */
    while (n != 0U) {
        word = *path++;
        for (i=0U; i<6U && n!=0U; ++i, --n) {
            *out++ = (char)((word >> 30U) + 040U);
            word = (word << 6U) & DAS_WORD_MASK;
        }
    }
    *out = 0;
}

static int das_exp_file_v1(struct das_exp_frame_v1 *f,
                           struct das_exp_reader_v1 *r,
                           kword_t *path, int format)
{
    int fd = dsys_open(path,SYS_O_RDONLY);
    if (fd < 0)
        return -1;
    f->u.file.file = das_native_alloc_file(fd);
    if (!f->u.file.file) {
        (void)dsys_close(fd);
        return -1;
    }
    f->u.file.slot = 6U;
    das_exp_resume_v1(f,r,format);
    return 0;
}

static int das_expansion_v1(struct asmctx *c, const char *infile,
                            int *sec, int format, struct das_cond_state *cond)
{
    struct das_exp_reader_v1 r;
    struct das_macro_frame macros[DAS_MAX_MACRO_DEPTH];
    struct das_iter_frame iters[DAS_MAX_REPT_DEPTH];
    struct das_exp_frame_v1 *f, *n;
    const struct das_macro_frame *macro;
    const struct das_iter_frame *iter;
    char *line = das_native_line;
    char *tmp = das_native_tmp;
    char *inc = das_native_inc;
    unsigned int dot, count, first, after, end, name, values;
    unsigned int def;
    char label[DAS_MAX_NAME+2U];
    int kind, handled, rc;
    unsigned int reset;

    f = das_exp_frames_v1;
    memset(f,0,sizeof(*f));
    f->cond_depth = cond->depth;
    if (das_native_pack_path(infile,das_native_rept_record) != 0 ||
        das_exp_file_v1(f,&r,das_native_rept_record,format) != 0)
        return 1;

    for (;;) {
        macro = f->macro_depth ? &macros[f->macro_depth-1U] : 0;
        iter = f->iter_depth ? &iters[f->iter_depth-1U] : 0;
        if (f->kind == DAS_EXP_FILE) {
            rc = das_read_line(&r.reader,line,DAS_MAX_LINE,literal_word_operator);
            if (rc != DAS_INPUT_OK && rc != DAS_INPUT_EOF)
                goto fail;
            if (rc == DAS_INPUT_EOF) {
                if ((r.reader.cstate & DAS_CSTATE_COMMENT) != 0U)
                    goto fail;
                goto completed;
            }
        } else {
            if (f->u.body.pos >= f->u.body.after)
                goto completed;
            if (rept_store_read_line(c,f->u.body.pos,f->u.body.after,
                                     line,&first) != 0)
                goto fail;
            f->u.body.pos = first;
        }
        if (source_advance(c))
            goto fail;
        if (iter && (iter_substitute_line(c,iter,line,tmp,DAS_MAX_LINE,inc) != 0))
            goto fail;
        if (iter)
            strcopy(line,tmp,DAS_MAX_LINE);

        dot = sec_base(c,*sec)+c->loc[*sec];
        c->eval_section = *sec;
        strcopy(tmp,line,DAS_MAX_LINE);
        if (conditional_line(c,tmp,cond,dot,&handled))
            goto fail;
        if (handled) {
            if (pass1_ir_reset(c)) goto fail;
            continue;
        }
        strcopy(tmp,line,DAS_MAX_LINE);
        kind = macro_structure_kind(c,tmp);
        if (!cond_active(cond)) {
            if (f->kind != DAS_EXP_FILE && kind != 0)
                goto fail;
            if (f->kind == DAS_EXP_FILE && kind == 1 &&
                discard_macro_body(c,&r.reader,line,tmp) != 0)
                goto fail;
            if (pass1_ir_reset(c)) goto fail;
            continue;
        }
        if (kind != 0) {
            if (f->kind != DAS_EXP_FILE || kind != 1 || f->macro_depth != 0U)
                goto fail;
            if (capture_macro_body(c,&r.reader,line,line,tmp,&def) != 0 ||
                pass1_ir_reset(c))
                goto fail;
            continue;
        }

        strcopy(tmp,line,DAS_MAX_LINE);
        if (rept_count_line(c,tmp,dot,&count,&kind))
            goto fail;
        if (kind == DAS_REPT_END)
            goto fail;
        if (kind == DAS_REPT_BLOCK || kind == DAS_REPT_IRP || kind == DAS_REPT_IRPC) {
            if (f->rept_depth >= DAS_MAX_REPT_DEPTH)
                goto fail;
            name = values = 0U;
            if (f->kind == DAS_EXP_FILE) {
                if (kind != DAS_REPT_BLOCK) {
                    strcopy(tmp,line,DAS_MAX_LINE);
                    if (iter_store_spec(c,tmp,&name,&values,&count) != 0)
                        goto fail;
                }
                if (capture_rept_body(c,&r.reader,line,tmp,
                        f->rept_depth+1U,&first,&after) != 0 ||
                    pass1_ir_reset(c))
                    goto fail;
                reset = 0U;
            } else {
                first = f->u.body.pos;
                if (rept_find_end(c,first,f->u.body.after,&after,&end) != 0)
                    goto fail;
                f->u.body.pos = end;
                if (kind != DAS_REPT_BLOCK) {
                    strcopy(tmp,line,DAS_MAX_LINE);
                    if (iter_store_spec(c,tmp,&name,&values,&count) != 0)
                        goto fail;
                }
                reset = 1U;
            }
            n = das_exp_push_v1(f,&r,format,kind,cond->depth);
            if (!n) goto fail;
            f = n;
            ++f->rept_depth;
            if (kind != DAS_REPT_BLOCK) {
                struct das_iter_frame *active = &iters[f->iter_depth];
                active->name_pos = name;
                active->next_pos = values;
                active->parent = iter;
                ++f->iter_depth;
            }
            f->reset_after = reset;
            f->u.body.first = first;
            f->u.body.after = after;
            f->u.body.left = count;
            rc = das_exp_next_v1(c,f,iters);
            if (rc < 0) goto fail;
            if (rc == 0) goto pop_frame;
            continue;
        }

        strcopy(tmp,line,DAS_MAX_LINE);
        rc = macro_prepare_invocation(c,tmp,inc,label,sizeof(label),
            &def,&first,&after,f->macro_depth,macro,iter);
        if (rc < 0) goto fail;
        if (rc > 0) {
            if (label[0] && (pass1_ir_line(c,label,sec) || pass1_ir_guard(c)))
                goto fail;
            n = das_exp_push_v1(f,&r,format,DAS_EXP_MACRO,cond->depth);
            if (!n) goto fail;
            f = n;
            macros[f->macro_depth].def_pos = def;
            macros[f->macro_depth].parent = macro;
            ++f->macro_depth;
            f->u.body.first = f->u.body.pos = first;
            f->u.body.after = after;
            continue;
        }

        strcopy(tmp,line,DAS_MAX_LINE);
        rc = parse_include_line(tmp,inc,DAS_MAX_LINE);
        if (rc < 0) goto fail;
        if (rc > 0) {
            if (f->depth >= DAS_MAX_INCLUDE_DEPTH || pass1_ir_reset(c))
                goto fail;
            if (f->depth == 0U)
                dirname_of(infile,tmp,KPATH_MAX_CHARS+1U);
            else {
                das_exp_path_text_v14(das_native_file_path(f->depth-1U),tmp);
                dirname_of(tmp,tmp,KPATH_MAX_CHARS+1U);
            }
            join_path(tmp,inc,line,KPATH_MAX_CHARS+1U);
            if (das_native_pack_path(line,das_native_file_path(f->depth)) != 0)
                goto fail;
            n = das_exp_push_v1(f,&r,format,DAS_EXP_FILE,cond->depth);
            if (!n) goto fail;
            f = n;
            ++f->depth;
            if (das_exp_file_v1(f,&r,das_native_file_path(f->depth-1U),format) != 0)
                goto fail;
        } else if (pass1_ir_line(c,line,sec))
            goto fail;
        continue;

completed:
        if (cond->depth != f->cond_depth)
            goto fail;
        if (f->kind == DAS_EXP_FILE) {
            fclose(f->u.file.file);
            f->u.file.file = 0;
        } else {
            rc = das_exp_next_v1(c,f,iters);
            if (rc < 0) goto fail;
            if (rc > 0) continue;
        }
pop_frame:
        if (f == das_exp_frames_v1)
            return 0;
        reset = f->reset_after;
        --f;
        if (f->kind == DAS_EXP_FILE)
            das_exp_resume_v1(f,&r,format);
        if (reset && pass1_ir_reset(c))
            goto fail;
    }

fail:
    fprintf(stderr,DAS_DIAG("das: expansion failed\n","das: expansion failed\n"));
    for (;;) {
        if (f->kind == DAS_EXP_FILE && f->u.file.file)
            fclose(f->u.file.file);
        if (f == das_exp_frames_v1) break;
        --f;
    }
    return 1;
}
#endif
#endif


#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if DAS_ENABLE_OPTIMIZER
static int opt_store_forward_emitted(struct asmctx *c,
                                     struct das_parsed_line *parsed,
                                     struct das_output *out,
                                     unsigned int off)
{
    das_word_t word;
    unsigned int dst;
    int reloc;

    if (!das_optimize || !c->opt_prev_store || c->opt_prev_mem != 1U ||
        parsed->label != 0 || parsed->token != DAS_TOK_OTHER ||
        parsed->mnemonic != DAS_OP4('M','O','V','E'))
        return 0;
    if (output_read_word(out, off, &word) != 0)
        return 0;
    reloc = output_reloc_present(out, off);
    if ((word & DAS_W(037777777)) != c->opt_prev_store_ea ||
        reloc != c->opt_prev_store_reloc || off == 0U ||
        !output_reloc_same(out, off - 1U, off))
        return 0;
    dst = (unsigned int)((word >> 23) & DAS_W(017));
    word = das_enc_mem(0200U, dst, 0, 0, c->opt_prev_store_ac);
    if (output_replace_word_reloc(out, off, word, 0) != 0)
        return -1;
    return 1;
}

static void opt_record_store_word(struct asmctx *c,
                                  struct das_parsed_line *parsed,
                                  struct das_output *out,
                                  unsigned int off)
{
    das_word_t word;

    c->opt_prev_store = 0U;
    if (!das_optimize || c->opt_prev_mem != 2U || parsed->label != 0 ||
        parsed->token != DAS_TOK_OTHER || parsed->mnemonic != DAS_OP5('M','O','V','E','M'))
        return;
    if (output_read_word(out, off, &word) != 0)
        return;
    c->opt_prev_store = 1U;
    c->opt_prev_store_ac = (unsigned int)((word >> 23) & DAS_W(017));
    c->opt_prev_store_ea = word & DAS_W(037777777);
    c->opt_prev_store_reloc = output_reloc_present(out, off);
}

static int pass2_emit_pending_jump_jrst(struct asmctx *c, int *sec,
                                        unsigned int loc[4],
                                        struct das_output *out)
{
    const char *target2;
    unsigned int y;
    unsigned int dot;
    int ind;
    int xr;
    int reloc;
    das_word_t word;

    if (!das_optimize || c->opt_prev_mem != DAS_OPT_MEM_JUMP_JRST)
        return 0;
    target2 = c->opt_prev_mem_ea + DAS_OPT_BRANCH_TARGET2;
    dot = sec_base(c, *sec) + loc[*sec];
    if (parse_ea(c, (char *)target2, dot, &y, &ind, &xr, &reloc) != 0)
        return -1;
    word = das_enc_mem(0254U, 0U, ind, xr, y);
    if (output_emit(out, dot, word, reloc) != 0)
        return -1;
    loc[*sec]++;
    opt_reset(c);
    return 0;
}

static int pass2_fold_jump_jrst(struct asmctx *c, int *sec,
                                unsigned int loc[4],
                                struct das_output *out)
{
    const char *target2;
    unsigned int packed;
    unsigned int opcode;
    unsigned int ac;
    unsigned int y;
    unsigned int dot;
    int ind;
    int xr;
    int reloc;
    das_word_t word;

    if (!das_optimize || c->opt_prev_mem != DAS_OPT_MEM_JUMP_JRST ||
        loc[*sec] == 0U)
        return -1;
    target2 = c->opt_prev_mem_ea + DAS_OPT_BRANCH_TARGET2;
    packed = c->opt_prev_mem_ac;
    opcode = (packed >> 4) & 0777U;
    ac = packed & 017U;
    if (opcode < 0321U || opcode > 0327U || opcode == 0324U)
        return -1;
    dot = sec_base(c, *sec) + loc[*sec] - 1U;
    if (parse_ea(c, (char *)target2, dot, &y, &ind, &xr, &reloc) != 0)
        return -1;
    if (ind != 0 || xr != 0)
        return -1;
    word = das_enc_mem(opcode ^ 04U, ac, 0, 0, y);
    if (output_replace_word_reloc(out, dot, word, reloc) != 0)
        return -1;
    opt_reset(c);
    return 0;
}

static int pass2_emit_pending_jrst(struct asmctx *c, int *sec,
                                   unsigned int loc[4],
                                   struct das_output *out)
{
    unsigned int y;
    unsigned int dot;
    int ind;
    int xr;
    int reloc;
    das_word_t word;

    if (!das_optimize || c->opt_prev_mem != DAS_OPT_MEM_JRST_TARGET)
        return 0;
    dot = sec_base(c, *sec) + loc[*sec];
    if (parse_ea(c, c->opt_prev_mem_ea, dot, &y, &ind, &xr, &reloc) != 0)
        return -1;
    word = das_enc_mem(0254U, 0U, ind, xr, y);
    if (output_emit(out, dot, word, reloc) != 0)
        return -1;
    loc[*sec]++;
    opt_reset(c);
    return 0;
}
#else
#define pass2_emit_pending_jump_jrst(c, sec, loc, out) (0)
#define pass2_emit_pending_jrst(c, sec, loc, out) (0)
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int pass2_line(struct asmctx *c, char *line, int *sec,
                      unsigned int loc[4], struct das_output *out)
{
    struct das_parsed_line parsed;
    int nwords;
    unsigned int off;

    c->eval_section = *sec;
    if (parse_line_head(c, line, &parsed) == 0)
        return 0;
#if DAS_ENABLE_OPTIMIZER
    if (opt_jump_jrst_next_label(c, &parsed)) {
        if (pass2_fold_jump_jrst(c, sec, loc, out) != 0)
            return 1;
    } else if (das_optimize &&
               c->opt_prev_mem == DAS_OPT_MEM_JUMP_JRST) {
        if (pass2_emit_pending_jump_jrst(c, sec, loc, out) != 0)
            return 1;
    }
    if (opt_jrst_next_label(c, &parsed)) {
        opt_reset(c);
    } else if (das_optimize &&
               c->opt_prev_mem == DAS_OPT_MEM_JRST_TARGET) {
        if (pass2_emit_pending_jrst(c, sec, loc, out) != 0)
            return 1;
    }
    opt_begin_line(c, &parsed);
    if (!c->opt_current_may_be_skipped &&
        opt_jump_jrst_transition(c, &parsed))
        return 0;
    if (!c->opt_current_may_be_skipped && parsed.label == 0 &&
        das_optimize && opt_direct_jrst_symbol(&parsed, c->opt_prev_mem_ea,
            sizeof(c->opt_prev_mem_ea))) {
        opt_reset(c);
        c->opt_prev_mem = DAS_OPT_MEM_JRST_TARGET;
        return 0;
    }
    if (opt_finish_pending_push(c, &parsed)) {
        das_word_t move_word;
        das_word_t current_word;
        das_word_t push_word;
        unsigned int first_off;
        unsigned int second_off;
        int current_reloc;

        if (loc[*sec] < 2U)
            return 1;
        first_off = sec_base(c, *sec) + loc[*sec] - 2U;
        second_off = first_off + 1U;
        if (output_read_word(out, first_off, &move_word) != 0)
            return 1;
        {
            unsigned int expected_opcode;

            if (c->opt_pending_push_kind == 3U)
                expected_opcode = 0201U;
            else if (c->opt_pending_push_kind == 4U)
                expected_opcode = 0414U;
            else
                expected_opcode = 0200U;
            if (((move_word >> 27) & DAS_W(0777)) !=
                    (das_word_t)expected_opcode ||
                ((move_word >> 23) & DAS_W(017)) !=
                    c->opt_pending_push_temp)
                return 1;
        }
        push_word = (move_word & ~((das_word_t)DAS_W(017) << 23)) |
            ((das_word_t)c->opt_pending_push_ac << 23);
        if (output_replace_word(out, first_off, push_word) != 0)
            return 1;
        if (parse_instruction_word(c, parsed.stmt, second_off,
                &current_word, &current_reloc, 0) <= 0)
            return 1;
        if (output_replace_word_reloc(out, second_off, current_word,
                current_reloc) != 0)
            return 1;
        opt_reset(c);
        opt_record_prev(c, &parsed);
        return 0;
    }
    {
        unsigned int overwrite_ac;

        if (opt_overwrite_prev(c, &parsed, &overwrite_ac)) {
            das_word_t word;
            int reloc;
            unsigned int dot;

            if (loc[*sec] == 0U)
                return 1;
            dot = sec_base(c, *sec) + loc[*sec] - 1U;
            if (parse_instruction_word(c, parsed.stmt, dot, &word, &reloc, 0) <= 0)
                return 1;
            if (output_replace_word_reloc(out, dot, word, reloc) != 0)
                return 1;
            c->opt_prev_store = 0U;
            opt_record_prev(c, &parsed);
            return 0;
        }
    }
    if (opt_redundant_mem_pair(c, &parsed))
        return 0;
    {
        unsigned int opcode;

        if (opt_move_unary_fold(c, &parsed, &opcode)) {
            if (loc[*sec] == 0U)
                return 1;
            if (output_reopcode(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, opcode) != 0)
                return 1;
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int opcode;

        if (opt_move_skip_fold(c, &parsed, &opcode)) {
            if (loc[*sec] == 0U)
                return 1;
            if (output_reopcode(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, opcode) != 0)
                return 1;
            opt_reset(c);
            return 0;
        }
    }
    if (opt_lshr_andi_redundant(c, &parsed)) {
        opt_reset(c);
        return 0;
    }
    if (opt_movei_hrrz_redundant(c, &parsed)) {
        opt_reset(c);
        return 0;
    }
    if (opt_zero_store(c, &parsed)) {
        das_word_t word;
        int reloc;
        unsigned int dot;

        if (loc[*sec] == 0U)
            return 1;
        dot = sec_base(c, *sec) + loc[*sec];
        if (parse_instruction_word(c, parsed.stmt, dot, &word, &reloc, 0) <= 0)
            return 1;
        word = (word & DAS_W(0777777777)) | (DAS_W(0403) << 27);
        if (output_replace_word_reloc(out,
                sec_base(c, *sec) + loc[*sec] - 1U, word, reloc) != 0)
            return 1;
        opt_reset(c);
        return 0;
    }
    {
        unsigned int zero_ac;

        if (opt_zero_move_pair(c, &parsed, &zero_ac)) {
            das_word_t word;

            if (loc[*sec] == 0U)
                return 1;
            word = das_enc_mem(0403U, c->opt_prev_zero_ac,
                0, 0, zero_ac);
            if (output_replace_word(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, word) != 0)
                return 1;
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int zero_ac;

        if (opt_zero_pair(c, &parsed, &zero_ac)) {
            das_word_t word;

            if (loc[*sec] == 0U)
                return 1;
            word = das_enc_mem(0403U, c->opt_prev_zero_ac,
                0, 0, zero_ac);
            if (output_replace_word(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, word) != 0)
                return 1;
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int opt_ac;
        unsigned int opt_value;

        if (opt_immediate_fold(c, &parsed, &opt_ac, &opt_value)) {
            das_word_t word;

            if (loc[*sec] == 0U)
                return 1;
            word = das_enc_mem(0201U, opt_ac, 0, 0, opt_value);
            if (output_replace_word(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, word) != 0)
                return 1;
            opt_set_prev_immediate(c, opt_ac, opt_value);
            return 0;
        }
    }
    {
        unsigned int opt_ac;
        unsigned int opt_value;
        das_word_t word;

        if (opt_movei_right_shift_fold(c, &parsed, &opt_ac, &opt_value)) {
            if (loc[*sec] == 0U)
                return 1;
            word = das_enc_mem(0201U, opt_ac, 0, 0, opt_value);
            if (output_replace_word(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, word) != 0)
                return 1;
            opt_set_prev_immediate(c, opt_ac, opt_value);
            return 0;
        }
    }
    if (opt_movei_test_nonskip(c, &parsed)) {
        c->opt_skip_next &= ~DAS_OPT_GUARD_NEXT;
        return 0;
    }
    {
        unsigned int opt_ac;
        das_word_t word;

        if (opt_movei_movn_fold(c, &parsed, &opt_ac)) {
            if (loc[*sec] == 0U)
                return 1;
            word = das_enc_mem(0211U, opt_ac, 0, 0,
                c->opt_prev_immediate_value);
            if (output_replace_word(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, word) != 0)
                return 1;
            opt_reset(c);
            return 0;
        }
    }
    {
        unsigned int opt_ac;
        unsigned int opcode;
        das_word_t word;

        if (opt_movei_unary_immediate_fold(c, &parsed, &opt_ac, &opcode)) {
            if (loc[*sec] == 0U)
                return 1;
            word = das_enc_mem(opcode, opt_ac, 0, 0,
                c->opt_prev_immediate_value);
            if (output_replace_word(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, word) != 0)
                return 1;
            opt_reset(c);
            return 0;
        }
    }
    {
        int fold;

        fold = opt_halfword_fold(c, &parsed);
        if (fold != DAS_OPT_FOLD_NONE) {
            unsigned int opcode;

            if (loc[*sec] == 0U)
                return 1;
            if (fold == DAS_OPT_FOLD_HLRZ)
                opcode = 0554U;
            else if (fold == DAS_OPT_FOLD_HRLZ)
                opcode = 0514U;
            else
                opcode = 0550U;
            if (output_reopcode(out,
                    sec_base(c, *sec) + loc[*sec] - 1U, opcode) != 0)
                return 1;
            opt_reset(c);
            return 0;
        }
    }
    if (opt_drop_line(c, &parsed))
        return 0;
#endif
    if (parsed.stmt == 0)
        return 0;
    switch (parsed.token) {
    case DAS_TOK_TEXT:
        *sec = DAS_SEC_TEXT;
        return 0;
    case DAS_TOK_DATA:
        *sec = DAS_SEC_DATA;
        return 0;
    case DAS_TOK_BSS:
        *sec = DAS_SEC_BSS;
        return 0;
    case DAS_TOK_PSECT:
        *sec = psect_to_sec(parsed.rest, *sec);
        return 0;
#ifndef DAS_NATIVE
    case DAS_TOK_ABI:
        return set_integer_abi(c, parsed.rest);
#endif
    case DAS_TOK_DIRECTIVE:
        if (!streqi(parsed.key, "DIRECTIVE") ||
            !streqi(parsed.rest, "KL10") || das_strict_base) {
            fprintf(stderr, DAS_DIAG("das: bad directive\n",
                    "das: unsupported or conflicting .DIRECTIVE: %s\n"),
                    parsed.stmt);
            return 1;
        }
        return 0;
    case DAS_TOK_EQU:
    case DAS_TOK_SET:
        return define_assignment(c, &parsed,
            sec_base(c, *sec) + loc[*sec]);
    case DAS_TOK_ALIGN: {
        unsigned int padding;
        unsigned int dot;

        if (align_word_padding(c, parsed.rest,
                sec_base(c, *sec) + loc[*sec], loc[*sec], &padding) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad align\n", "das: malformed .align directive: %s\n"), parsed.stmt);
            return 1;
        }
        dot = sec_base(c, *sec) + loc[*sec];
        if (*sec != DAS_SEC_BSS && padding != 0U &&
            output_emit_zeros(out, dot, padding) != 0)
            return 1;
        loc[*sec] += padding;
#if DAS_ENABLE_OPTIMIZER
        opt_reset(c);
#endif
        return 0;
    }
    case DAS_TOK_ORG: {
        unsigned int target;
        unsigned int dot;
        unsigned int padding;

        dot = sec_base(c, *sec) + loc[*sec];
        if (org_word_target(c, parsed.rest, dot, loc[*sec], &target) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad org\n", "das: malformed or backward .org directive: %s\n"), parsed.stmt);
            return 1;
        }
        padding = target - loc[*sec];
        if (*sec != DAS_SEC_BSS && padding != 0U &&
            output_emit_zeros(out, dot, padding) != 0)
            return 1;
        loc[*sec] = target;
#if DAS_ENABLE_OPTIMIZER
        opt_reset(c);
#endif
        return 0;
    }
    case DAS_TOK_NO_WORDS:
    case DAS_TOK_ENTRY:
    case DAS_TOK_GLOBAL:
    case DAS_TOK_EXTERN:
    case DAS_TOK_ERROR:
    case DAS_TOK_WARNING:
        return 0;
    case DAS_TOK_COMM:
    case DAS_TOK_LCOMM: {
        char common_name[DAS_MAX_NAME + 1];
        unsigned int words;

        if (common_args(parsed.rest, common_name, sizeof(common_name),
                &words) != 0)
            return 1;
        loc[DAS_SEC_BSS] += words;
        return 0;
    }
    default:
        break;
    }
    nwords = parsed_word_count(c, &parsed,
        sec_base(c, *sec) + loc[*sec]);
    if (nwords < 0) {
        fprintf(stderr, DAS_DIAG("das: bad directive\n", "das: malformed directive: %s\n"), parsed.stmt);
        return 1;
    }
    off = loc[*sec];
#if DAS_ENABLE_OPTIMIZER
    opt_record_prev(c, &parsed);
#endif
    if (pass2_stmt(c, *sec, off, &parsed,
            (unsigned int)nwords, out) != 0)
        return 1;
#if DAS_ENABLE_OPTIMIZER
    if (nwords == 1) {
        int forwarded;

        forwarded = opt_store_forward_emitted(c, &parsed, out,
            sec_base(c, *sec) + off);
        if (forwarded < 0)
            return 1;
    }
    opt_record_store_word(c, &parsed, out, sec_base(c, *sec) + off);
#endif
    loc[*sec] += (unsigned int)nwords;
    return 0;
}
#endif /* native stage */
#if !defined(DAS_NATIVE_PHASE2_ONLY) && !defined(DAS_PHASE2_PROGRAM)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
static int pass2_ir(struct asmctx *c, int *sec, unsigned int loc[4],
                    struct das_output *out)
{
    das_word_t magic;
    unsigned int pos;
#ifdef DAS_NATIVE
    char *line;
#else
    char line_store[DAS_MAX_LINE];
    char *line;
#endif

#ifdef DAS_NATIVE
    line = das_native_line;
#else
    line = line_store;
#endif
    if (c->ir_spill.words == 0U ||
        wordfile_read(&c->ir_spill, 0U, &magic, 1U) != 0 ||
        magic != DAS_IR_MAGIC) {
        fprintf(stderr, DAS_DIAG("das: bad ir\n",
            "das: malformed private DASIR1 phase stream\n"));
        return 1;
    }
    pos = 1U;
    while (pos < c->ir_spill.words) {
        unsigned int type;

        if (ir_store_read_line(c, &pos, line, &type) != 0) {
            fprintf(stderr, DAS_DIAG("das: bad ir\n",
                "das: malformed private DASIR1 phase record\n"));
            return 1;
        }
        if (type == DAS_IR_RESET) {
            /* Pass 1 has already counted any deferred branch word.  A phase
             * barrier ends adjacency, so emit that word before clearing the
             * optimizer state. */
            if (pass2_emit_pending_jump_jrst(c, sec, loc, out) != 0 ||
                pass2_emit_pending_jrst(c, sec, loc, out) != 0)
                return 1;
            opt_reset(c);
            continue;
        }
        if (type == DAS_IR_GUARD) {
#if DAS_ENABLE_OPTIMIZER
            c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
#endif
            continue;
        }
#if DAS_ENABLE_OPTIMIZER
        if (type == DAS_IR_LAYOUT_LINE) {
            if (pass2_emit_pending_jump_jrst(c, sec, loc, out) != 0 ||
                pass2_emit_pending_jrst(c, sec, loc, out) != 0)
                return 1;
            opt_reset(c);
            c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
            type = DAS_IR_LINE;
        }
#endif
        if (type != DAS_IR_LINE) {
            fprintf(stderr, DAS_DIAG("das: bad ir\n",
                "das: invalid private DASIR1 phase record\n"));
            return 1;
        }
        if (pass2_line(c, line, sec, loc, out) != 0)
            return 1;
    }
    if (pass2_emit_pending_jump_jrst(c, sec, loc, out) != 0)
        return 1;
    if (pass2_emit_pending_jrst(c, sec, loc, out) != 0)
        return 1;
    return 0;
}
#endif /* native stage */
#endif

#if defined(DAS_NATIVE_PHASE2_ONLY) || defined(DAS_PHASE2_PROGRAM)
static int phase_read_line_record(struct host_word_input *in,
                                  unsigned int *remaining,
                                  char *line, unsigned int *type)
{
    das_word_t header;
    unsigned int len;
    unsigned int words;
    unsigned int i;
#ifdef DAS_NATIVE
    das_word_t *record;
#else
    das_word_t record[DAS_REPT_PACK_WORDS];
#endif

    if (*remaining == 0U || phase_get_word(in, &header) != 0)
        return -1;
    (*remaining)--;
    *type = (unsigned int)((header >> DAS_IR_TYPE_SHIFT) &
        DAS_IR_TYPE_MASK);
    if (*type != DAS_IR_LINE
#if DAS_ENABLE_OPTIMIZER
            && *type != DAS_IR_LAYOUT_LINE
#endif
            ) {
        line[0] = 0;
        return 0;
    }
    len = (unsigned int)(header & DAS_HALF_MASK);
    if (len >= DAS_MAX_LINE)
        return -1;
    words = (len + DAS_TARGET_CHARS_PER_WORD - 1U) /
        DAS_TARGET_CHARS_PER_WORD;
    if (words > *remaining)
        return -1;
#ifdef DAS_NATIVE
    record = das_native_phase_line;
#endif
    for (i = 0U; i < words; i++) {
        if (phase_get_word(in, &record[i]) != 0)
            return -1;
    }
    *remaining -= words;
    if (words != 0U)
        unpack_text_words(line, DAS_MAX_LINE, record, len);
    else
        line[0] = 0;
    return 0;
}

static int pass2_phase_stream(struct asmctx *c, struct host_word_input *in,
                              unsigned int line_words, int *sec,
                              unsigned int loc[4], struct das_output *out)
{
#ifdef DAS_NATIVE
    char *line;
#else
    char line_store[DAS_MAX_LINE];
    char *line;
#endif

#ifdef DAS_NATIVE
    line = das_native_line;
#else
    line = line_store;
#endif
    while (line_words != 0U) {
        unsigned int type;

        if (phase_read_line_record(in, &line_words, line, &type) != 0) {
            fprintf(stderr, DAS_DIAG("das2: bad ir\n",
                "das2: malformed private DASIR3 line stream\n"));
            return 1;
        }
        if (type == DAS_IR_RESET) {
            /* Pass 1 has already counted any deferred branch word.  A phase
             * barrier ends adjacency, so emit that word before clearing the
             * optimizer state. */
            if (pass2_emit_pending_jump_jrst(c, sec, loc, out) != 0 ||
                pass2_emit_pending_jrst(c, sec, loc, out) != 0)
                return 1;
            opt_reset(c);
            continue;
        }
        if (type == DAS_IR_GUARD) {
#if DAS_ENABLE_OPTIMIZER
            c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
#endif
            continue;
        }
#if DAS_ENABLE_OPTIMIZER
        if (type == DAS_IR_LAYOUT_LINE) {
            if (pass2_emit_pending_jump_jrst(c, sec, loc, out) != 0 ||
                pass2_emit_pending_jrst(c, sec, loc, out) != 0)
                return 1;
            opt_reset(c);
            c->opt_skip_next |= DAS_OPT_GUARD_NEXT;
            type = DAS_IR_LINE;
        }
#endif
        if (type != DAS_IR_LINE) {
            fprintf(stderr, DAS_DIAG("das2: bad ir\n",
                "das2: invalid private DASIR3 line record\n"));
            return 1;
        }
        if (pass2_line(c, line, sec, loc, out) != 0)
            return 1;
    }
    if (pass2_emit_pending_jump_jrst(c, sec, loc, out) != 0)
        return 1;
    if (pass2_emit_pending_jrst(c, sec, loc, out) != 0)
        return 1;
    return 0;
}
#endif

#endif

#ifdef DAS_NATIVE
/* DOBJ section lengths are independent 18-bit fields, not a loaded
 * process image. Check before serialization (including phase replay).
 * Keep the existing direct-DXR process policy separate. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2
static void native_check_output_size_v1(struct asmctx *c)
{
    unsigned int text = c->loc[DAS_SEC_TEXT];
    unsigned int data = c->loc[DAS_SEC_DATA];
    unsigned int bss = c->loc[DAS_SEC_BSS];

    if (text > DAS_HALF_MASK ||
        c->lit_store.image_words > DAS_HALF_MASK - text ||
        data > DAS_HALF_MASK || bss > DAS_HALF_MASK)
        die("output section exceeds 18-bit format limit");
    if (!c->object_mode &&
        (text_total(c) + data > EXEC_DXR_MAX_IMAGE_WORDS ||
         bss > EXEC_DXR_MAX_BSS_WORDS ||
         text_total(c) + data + bss + EXEC_DXR_STACK_WORDS > 040000U))
        die("output exceeds native DXR process limit");
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_PHASE2_ONLY)
#if !defined(DAS_PHASE2_PROGRAM) && (!defined(DAS_NATIVE) || defined(DAS_NATIVE_PHASE1_ONLY))
static int assemble_phase1_stream(const char *infile, const char *outfile,
                                  FILE *phaseout, int input_format)
{
#ifndef DAS_NATIVE
    struct asmctx local_ctx;
#endif
    struct asmctx *c;
    struct sym entry_sym;
    struct das_cond_state cond;
    int sec;
    int rc;
    unsigned int image_words;
    unsigned int reloc_words;

#ifdef DAS_NATIVE
    c = &das_native_ctx;
#else
    c = &local_ctx;
#endif
    memset(c, 0, sizeof(*c));
    c->object_mode = das_object_mode;
    if (store_init(c, outfile) != 0)
        die("cannot create scratch files");
    if (ir_store_begin(c) != 0) {
        store_close(c);
        die("cannot initialize phase stream");
    }
    das_note_work(c, 0U);
    sec = DAS_SEC_TEXT;
    c->pass1_active = 1;
    memset(&cond, 0, sizeof(cond));
    opt_reset(c);
    rc = pass1_file(c, infile, &sec, 0, input_format, &cond,
        0U, 0, 0U, 0);
#if DAS_ENABLE_OPTIMIZER
    if (rc == 0)
        rc = pass1_replay_indexed_xct(c);
#endif
    if (rc != 0 || resolve_forward_assignments(c)) {
        store_close(c);
        return 1;
    }
    if (c->entry_name[0]) {
        if (!find_sym(c, c->entry_name, &entry_sym))
            die("undefined entry");
        if (!c->object_mode &&
            (entry_sym.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_EXT)
            die("unresolved entry assignment");
        c->entry = sec_base(c, entry_sym.sec & DAS_SYM_SEC_MASK) +
            (unsigned int)(entry_sym.off & DAS_HALF_MASK);
    } else if (find_sym(c, "main", &entry_sym)) {
        if (!c->object_mode &&
            (entry_sym.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_EXT)
            die("unresolved entry assignment");
        c->entry = sec_base(c, entry_sym.sec & DAS_SYM_SEC_MASK) +
            (unsigned int)(entry_sym.off & DAS_HALF_MASK);
    }
    image_words = text_total(c) + c->loc[DAS_SEC_DATA];
#ifndef DAS_NATIVE
    if (image_words == 0U && c->loc[DAS_SEC_BSS] == 0U && !c->object_mode)
        die("empty image");
#else
    if (image_words == 0U && c->loc[DAS_SEC_BSS] == 0U)
        die("empty image");
#endif
    if (!c->object_mode && image_words != 0U && c->entry >= image_words)
        die("entry outside image");
    reloc_words = (image_words + 35U) / 36U;
    c->relmap_words = reloc_words;
    das_note_work(c, reloc_words);
#ifdef DAS_NATIVE
    native_check_output_size_v1(c);
#endif
    rc = phase_export_stream(c, phaseout) != 0;
    store_close(c);
    if (rc != 0) {
        fprintf(stderr, DAS_DIAG("das: phase write\n",
            "das: cannot write private DASIR3 phase stream\n"));
        return 1;
    }
    return 0;
}

static int assemble_phase1_file(const char *infile, const char *outfile,
                                const char *phasefile, int input_format)
{
    FILE *phaseout;
    int rc;

    phaseout = fopen(phasefile, "w+b");
    if (phaseout == 0) {
        perror(phasefile);
        return 1;
    }
    rc = assemble_phase1_stream(infile, outfile, phaseout, input_format);
    if (fclose(phaseout) != 0)
        rc = 1;
    if (rc != 0)
        (void)remove(phasefile);
    return rc;
}
#endif


#endif

#if !defined(DAS_NATIVE_PHASE1_ONLY)
#if defined(DAS_NATIVE_PHASE2_ONLY) || defined(DAS_PHASE2_PROGRAM)
static int assemble_phase2_stream(FILE *f, const char *outfile)
{
    FILE *o;
#ifndef DAS_NATIVE
    struct asmctx local_ctx;
    das_word_t input_buffer[DAS_WORD_INPUT_BUFFER];
#endif
    struct asmctx *c;
    struct host_word_input input;
    struct das_output output;
    int pass2_sec;
    int rc;
    unsigned int image_words;
    unsigned int reloc_words;
    unsigned int emit_loc[4];
    unsigned int line_words;
    unsigned int end_count;
    das_word_t *relmap;

#ifdef DAS_NATIVE
    c = &das_native_ctx;
#else
    c = &local_ctx;
#endif
    memset(c, 0, sizeof(*c));
    if (store_init_phase2(c, outfile) != 0)
        die("cannot create phase-2 scratch files");
    memset(&input, 0, sizeof(input));
    input.file = f;
#ifdef DAS_NATIVE
    input.buffer = das_native_phase_input;
#else
    input.buffer = input_buffer;
#endif
    if (phase_import_state(c, &input, &line_words) != 0) {
        fprintf(stderr, DAS_DIAG("das2: bad ir\n",
            "das2: malformed private DASIR3 phase state\n"));
        store_close(c);
        return 1;
    }
#ifdef DAS_NATIVE
    native_check_output_size_v1(c);
    if (c->object_mode) {
        if (scratch_open(&c->obj_reloc_spill, outfile, ".DOR") != 0) {
            store_close(c);
            return 1;
        }
#if DAS_ENABLE_OPTIMIZER
        /* Object-mode peepholes need relocation-aware record rewrites;
         * never silently use the DXR bitmap optimizer on DOBJ output. */
        if (das_optimize) {
            fprintf(stderr, DAS_DIAG("das2: obj optimizer\n",
                "das2: DOBJ relocation-aware optimization is unfinished\n"));
            store_close(c);
            return 1;
        }
#endif
    }
#endif
    image_words = text_total(c) + c->loc[DAS_SEC_DATA];
    reloc_words = (image_words + 35U) / 36U;
    c->relmap_words = reloc_words;
#ifdef DAS_NATIVE
    /* Native phase 2 stores relocation words on disk, not in work RAM. */
    das_note_work(c, 0U);
    relmap = 0;
    if (!c->object_mode) {
        if (scratch_open(&c->relmap_spill, outfile, ".DRM") != 0) {
            store_close(c);
            return 1;
        }
    }
#else
    relmap = 0;
    if (reloc_words != 0U) {
        relmap = (das_word_t *)calloc(reloc_words, sizeof(*relmap));
        if (!relmap)
            die("out of memory");
    }
#endif
    o = fopen(outfile, "w+b");
    if (!o) {
        perror(outfile);
#ifndef DAS_NATIVE
        free(relmap);
#endif
        store_close(c);
        return 1;
    }
#ifdef DAS_NATIVE
    if (c->object_mode)
        rc = output_begin_object(&output, o, c, image_words);
    else {
#else
    {
#endif
        rc = output_begin(&output, o, c->entry, image_words,
            c->loc[DAS_SEC_BSS], relmap, reloc_words);
#ifdef DAS_NATIVE
        if (rc == 0)
            rc = output_begin_reloc_spill(&output, &c->relmap_spill);
#endif
    }
    if (rc != 0) {
        perror(outfile);
        fclose(o);
        remove(outfile);
#ifndef DAS_NATIVE
        free(relmap);
#endif
        store_close(c);
        return 1;
    }
    memset(emit_loc, 0, sizeof(emit_loc));
    pass2_sec = DAS_SEC_TEXT;
    c->set_serial = 0U;
    c->source_serial = 0U;
    opt_reset(c);
    rc = pass2_phase_stream(c, &input, line_words, &pass2_sec,
        emit_loc, &output);
    if (rc == 0 &&
        (phase_get_header(&input, DAS_PHASE_END, &end_count) != 0 ||
         end_count != 0U)) {
        fprintf(stderr, DAS_DIAG("das2: bad ir\n",
            "das2: malformed private DASIR3 stream ending\n"));
        rc = 1;
    }
    if (rc == 0)
        rc = fill_literals(c, &output);
    if (rc == 0 &&
        (emit_loc[DAS_SEC_TEXT] != c->loc[DAS_SEC_TEXT] ||
         emit_loc[DAS_SEC_DATA] != c->loc[DAS_SEC_DATA] ||
         emit_loc[DAS_SEC_BSS] != c->loc[DAS_SEC_BSS])) {
        fprintf(stderr, DAS_DIAG("das2: source changed\n",
            "das2: source changed between assembler phases\n"));
        rc = 1;
    }
    if (rc == 0) {
#ifdef DAS_NATIVE
        if (c->object_mode)
            rc = output_finish_object(&output);
        else
#endif
            rc = output_finish(&output);
        if (rc != 0)
            perror(outfile);
    }
    if (fclose(o) != 0) {
        perror(outfile);
        rc = 1;
    }
    if (rc != 0)
        remove(outfile);
#ifndef DAS_NATIVE
    if (rc == 0 && write_labels_file(c, das_labels_out) != 0)
        rc = 1;
    if (rc == 0 && das_memory_report) {
        unsigned int user_records;
        unsigned int visibility_records;

        sym_record_counts(c, &user_records, &visibility_records);
        fprintf(stderr, "das-memory: retained-statement-words=0\n");
        fprintf(stderr, "das-memory: retained-image-words=0\n");
        fprintf(stderr, "das-memory: symbol-bucket-words=%u\n",
                DAS_SYM_BUCKETS);
        fprintf(stderr, "das-memory: symbol-cache-words=%u\n",
                DAS_SYM_CACHE_ENTRIES * DAS_SYM_CACHE_SLOT_WORDS);
        fprintf(stderr, "das-memory: symbol-spill-records=%u\n",
                user_records);
        fprintf(stderr, "das-memory: symbol-visibility-records=%u\n",
                visibility_records);
        fprintf(stderr, "das-memory: symbol-lookups=%u\n",
                c->sym_store.lookups);
        fprintf(stderr, "das-memory: symbol-probes=%u\n",
                c->sym_store.probes);
        fprintf(stderr, "das-memory: literal-spill-records=%u\n",
                c->lit_store.records);
        fprintf(stderr, "das-memory: literal-spill-words=%u\n",
                c->lit_store.words);
        fprintf(stderr, "das-memory: parser-classifications=%u\n",
                c->parser_classifications);
        fprintf(stderr, "das-memory: parser-token-probes=%u\n",
                c->parser_token_probes);
        fprintf(stderr, "das-memory: relocation-bitmap-words=%u\n",
                reloc_words);
        fprintf(stderr, "das-memory: peak-work-words=%u\n",
                c->peak_work_words);
    }
    free(relmap);
#endif
    store_close(c);
    return rc;
}

static int assemble_phase2_file(const char *phasefile, const char *outfile)
{
    FILE *phasein;
    int rc;

    phasein = fopen(phasefile, "rb");
    if (phasein == 0) {
        perror(phasefile);
        return 1;
    }
    rc = assemble_phase2_stream(phasein, outfile);
    if (fclose(phasein) != 0)
        rc = 1;
    (void)remove(phasefile);
    return rc;
}
#endif


#endif

#if !defined(DAS_NATIVE_PHASE1_ONLY) && !defined(DAS_NATIVE_PHASE2_ONLY) && !defined(DAS_PHASE2_PROGRAM)
#ifdef DAS_NATIVE
struct das_native_job_v1 {
    struct asmctx *ctx;
    const char *infile;
    const char *outfile;
    int input_format;
    struct das_output output;
    FILE *outfile_handle;
    unsigned int emit_loc[4];
#ifdef DAS_NATIVE_STAGE
    int argc;
    kword_t **argv;
    kword_t **envp;
    char input_path[SYS_RUN_ARG_MAX_CHARS+1U];
    char output_path[SYS_RUN_ARG_MAX_CHARS+1U];
    char scratch_stem[SYS_RUN_PATH_MAX_CHARS+1U];
#endif
};

#if !defined(DAS_NATIVE_STAGE)
#define DAS_STAGE_ENTRY static
#else
#define DAS_STAGE_ENTRY
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 1
DAS_STAGE_ENTRY int das_layout_entry_v1(void *arg)
{
    struct das_native_job_v1 *job = (struct das_native_job_v1 *)arg;
    struct asmctx *c = job->ctx;
    struct das_cond_state cond;
    int sec = DAS_SEC_TEXT;

    c->pass1_active = 1;
    memset(&cond, 0, sizeof(cond));
    opt_reset(c);
#ifdef DAS_NATIVE_STAGE
    return das_expansion_v1(c, job->infile, &sec, job->input_format, &cond);
#else
    return pass1_file(c, job->infile, &sec, 0, job->input_format,
        &cond, 0U, 0, 0U, 0);
#endif
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 2
DAS_STAGE_ENTRY int das_prepare_entry_v1(void *arg)
{
    struct das_native_job_v1 *job = (struct das_native_job_v1 *)arg;
    struct asmctx *c = job->ctx;
    const char *outfile = job->outfile;
    struct sym entry_sym;
    unsigned int image_words, reloc_words;
    int rc;
    FILE *o;

#ifdef DAS_NATIVE_STAGE
    c->layout_set_count = c->set_serial;
#endif
    if (resolve_forward_assignments(c))
        return 1;
    if (c->entry_name[0]) {
        if (!find_sym(c, c->entry_name, &entry_sym))
            die("undefined entry");
        if (!c->object_mode &&
            (entry_sym.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_EXT)
            die("unresolved entry assignment");
        c->entry = sec_base(c, entry_sym.sec & DAS_SYM_SEC_MASK) +
            (unsigned int)(entry_sym.off & DAS_HALF_MASK);
    } else if (find_sym(c, "main", &entry_sym)) {
        if (!c->object_mode &&
            (entry_sym.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_EXT)
            die("unresolved entry assignment");
        c->entry = sec_base(c, entry_sym.sec & DAS_SYM_SEC_MASK) +
            (unsigned int)(entry_sym.off & DAS_HALF_MASK);
    }
    image_words = text_total(c) + c->loc[DAS_SEC_DATA];
    if (image_words == 0U && c->loc[DAS_SEC_BSS] == 0U)
        die("empty image");
    if (!c->object_mode && image_words != 0U && c->entry >= image_words)
        die("entry outside image");
    reloc_words = (image_words + 35U) / 36U;
    c->relmap_words = reloc_words;
    das_note_work(c, 0U);
    native_check_output_size_v1(c);

    /* Expansion has returned completely. No source-reader, macro or
     * iterator frame survives an overlay replacement. */
    if (fclose(c->rept_spill.file) != 0) {
        c->rept_spill.file = 0;
        scratch_remove(c, &c->rept_spill);
        return 1;
    }
    c->rept_spill.file = 0;
    scratch_remove(c, &c->rept_spill);
    if (scratch_open(c->object_mode ? &c->obj_reloc_spill :
            &c->relmap_spill,
#ifdef DAS_NATIVE_STAGE
            c->scratch_base,
#else
            outfile,
#endif
            c->object_mode ? ".DOR" : ".DRM") != 0)
        return 1;
    o = fopen(outfile, "w+b");
    if (!o) {
        perror(outfile);
        return 1;
    }
    if (c->object_mode)
        rc = output_begin_object(&job->output, o, c, image_words);
    else {
        rc = output_begin(&job->output, o, c->entry, image_words,
                          c->loc[DAS_SEC_BSS], 0, reloc_words);
        if (rc == 0)
            rc = output_begin_reloc_spill(&job->output, &c->relmap_spill);
    }
    if (rc != 0) {
        perror(outfile);
        fclose(o);
        remove(outfile);
        return 1;
    }
    job->outfile_handle = o;
    return 0;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 3
DAS_STAGE_ENTRY int das_emit_entry_v1(void *arg)
{
    struct das_native_job_v1 *job = (struct das_native_job_v1 *)arg;
    struct asmctx *c = job->ctx;
    int pass2_sec, rc;

    memset(job->emit_loc, 0, sizeof(job->emit_loc));
    pass2_sec = DAS_SEC_TEXT;
    c->set_serial = 0U;
    c->source_serial = 0U;
    opt_reset(c);
    rc = pass2_ir(c, &pass2_sec, job->emit_loc, &job->output);
    return rc;
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 4
DAS_STAGE_ENTRY int das_finish_entry_v1(void *arg)
{
    struct das_native_job_v1 *job = (struct das_native_job_v1 *)arg;
    struct asmctx *c = job->ctx;
    int rc;

    rc = fill_literals(c, &job->output);
    if (rc != 0)
        return rc;
    if (rc == 0 &&
        (job->emit_loc[DAS_SEC_TEXT] != c->loc[DAS_SEC_TEXT] ||
         job->emit_loc[DAS_SEC_DATA] != c->loc[DAS_SEC_DATA] ||
         job->emit_loc[DAS_SEC_BSS] != c->loc[DAS_SEC_BSS])) {
        fprintf(stderr, DAS_DIAG("das: source changed", "das: source changed between passes"));
        rc = 1;
    }
    if (rc != 0)
        return rc;
    if (c->object_mode)
        rc = output_finish_object(&job->output);
    else
        rc = output_finish(&job->output);
    if (rc != 0)
        perror(job->outfile);
    return rc;
}
#endif /* native stage */
#endif

#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 5
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 5
int das_cold_entry_v1(void *p)
{
    struct das_cold_request_v1 *arg = (struct das_cold_request_v1 *)p;
    switch (arg->operation) {
    case 0U: {
        struct das_cold_iter_store_spec_v1 *a =
            (struct das_cold_iter_store_spec_v1 *)arg->data;
        return iter_store_spec(a->c, a->line, a->name_pos,
            a->values_pos, a->values_end);
    }
    case 3U: {
        struct das_cold_rept_find_end_v1 *a = (struct das_cold_rept_find_end_v1 *)arg->data;
        return rept_find_end(a->c, a->first, a->limit, a->end_line, a->after_end);
    }
    case 4U: {
        struct das_cold_capture_rept_body_v1 *a = (struct das_cold_capture_rept_body_v1 *)arg->data;
        return capture_rept_body(a->c, a->reader, a->line, a->tmp, a->active_depth, a->first, a->after);
    }
    case 5U: {
        struct das_cold_capture_macro_body_v1 *a = (struct das_cold_capture_macro_body_v1 *)arg->data;
        return capture_macro_body(a->c, a->reader, a->definition, a->line, a->tmp, a->def_pos);
    }
    case 6U: {
        struct das_cold_discard_macro_body_v1 *a = (struct das_cold_discard_macro_body_v1 *)arg->data;
        return discard_macro_body(a->c, a->reader, a->line, a->tmp);
    }
    case 7U: {
        struct das_cold_macro_prepare_found_v1 *a =
            (struct das_cold_macro_prepare_found_v1 *)arg->data;
        unsigned int args, call;
        if (macro_prepare_found(a->c, a->parsed, a->scratch, a->label,
                a->labelsz, a->def_pos, &args, &call) <= 0)
            return -1;
        if (macro_expand_body(a->c, *a->def_pos, args, call,
                a->expanded_first, a->expanded_after, a->iter_frame) != 0)
            return -1;
        return 1;
    }
    case 9U: {
        struct das_cold_iter_substitute_v1 *a =
            (struct das_cold_iter_substitute_v1 *)arg->data;
        return iter_substitute_line(a->c, a->frame, a->in, a->out,
            a->outsz, a->scratch);
    }
    case 10U: {
        struct das_cold_literal_canonicalize_v1 *a = (struct das_cold_literal_canonicalize_v1 *)arg->data;
        return literal_canonicalize(a->c, a->expr, a->len, a->out, a->cap);
    }
    case 11U: {
        struct das_cold_pass1_assignment_v1 *a = (struct das_cold_pass1_assignment_v1 *)arg->data;
        return pass1_assignment(a->c, a->parsed, a->dot);
    }
    case 12U: {
        struct das_cold_define_assignment_v1 *a = (struct das_cold_define_assignment_v1 *)arg->data;
        return define_assignment(a->c, a->parsed, a->dot);
    }
    default:
        return -1;
    }
}
#endif /* native stage */
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#ifdef DAS_NATIVE_STAGE
#include "das_overlay_v1.h"
#ifndef DAS_NATIVE_WINDOW_WORDS
#define DAS_NATIVE_WINDOW_WORDS 10048U
#endif
kword_t das_overlay_window_v1[DAS_NATIVE_WINDOW_WORDS];
extern const kword_t das_overlay_manifest_v1[];
static struct das_overlay_v1 das_stage_loader_v1 = DAS_OVERLAY_INIT_V1;

/* No ordinary source statement needs this gate. A child only performs
 * a bounded leaf operation and returns after the parent is restored. */
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
int das_cold_call_v1(unsigned int operation, void *data)
{
    struct das_cold_request_v1 request;
    int result;

    request.operation = operation;
    request.data = data;
    if (das_overlay_child_v1(&das_stage_loader_v1, 4U, &request,
            &result) != 0)
        die("cannot load cold overlay");
    return result;
}
#endif /* native stage */

static kword_t das_stage_path_v1[] = {
    31UL,
    PDP10_SIX6('/','O','P','T','I','O'),
    PDP10_SIX6('N','/','B','A','S','E'),
    PDP10_SIX6('/','L','I','B','E','X'),
    PDP10_SIX6('E','C','/','D','A','S'),
    PDP10_SIX6('/','D','O','V','L','0'),
    PDP10_SIX6('2',' ',' ',' ',' ',' ')
};
#endif
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
#ifdef DAS_NATIVE_STAGE
static int assemble_staged_v2(int argc, kword_t **argv, kword_t **envp)
#else
static int assemble_file(const char *infile, const char *outfile,
                         int input_format)
#endif
{
    struct asmctx *c = &das_native_ctx;
    struct das_native_job_v1 job;
    int rc;
#ifdef DAS_NATIVE_STAGE
    /* Release inherited stream slots before acquiring the overlay fd.
     * With no inherited stdin/stdout, OPEN may return fd 0 or 1.
     * Closing these slots from the setup overlay would close its own
     * backing file and make the next overlay transition fail. */
    (void)dsys_close(DSYS_STDIN);
    (void)dsys_close(DSYS_STDOUT);
    if (das_overlay_open_v1(&das_stage_loader_v1, das_stage_path_v1,
            das_overlay_manifest_v1, das_overlay_window_v1,
            DAS_NATIVE_WINDOW_WORDS) != 0)
        return 1;
#endif
    memset(c, 0, sizeof(*c));
    job.ctx = c;
    job.outfile_handle = 0;
#ifdef DAS_NATIVE_STAGE
    job.argc = argc;
    job.argv = argv;
    job.envp = envp;
    rc = 1;
    if (das_overlay_call_v1(&das_stage_loader_v1, 5U, &job, &rc) != 0)
        rc = 1;
#else
    c->object_mode = das_object_mode;
    job.infile = infile;
    job.outfile = outfile;
    job.input_format = input_format;
    job.outfile_handle = 0;
    if (store_init(c, outfile) != 0)
        die("cannot create scratch files");
    if (ir_store_begin(c) != 0) {
        store_close(c);
        die("cannot initialize phase stream");
    }
    das_note_work(c, 0U);
#endif
#ifdef DAS_NATIVE_STAGE
    {
        unsigned int stage;
        for (stage = 0U; stage < 4U && rc == 0; ++stage)
            if (das_overlay_call_v1(&das_stage_loader_v1, stage, &job, &rc) != 0)
                rc = 1;
    }
#else
    rc = das_layout_entry_v1(&job);
    if (rc == 0)
        rc = das_prepare_entry_v1(&job);
    if (rc == 0)
        rc = das_emit_entry_v1(&job);
    if (rc == 0)
        rc = das_finish_entry_v1(&job);
#endif
    if (job.outfile_handle != 0) {
        if (fclose(job.outfile_handle) != 0) {
            perror(job.outfile);
            rc = 1;
        }
        if (rc != 0)
            remove(job.outfile);
    }
    store_close(c);
#ifdef DAS_NATIVE_STAGE
    if (das_overlay_close_v1(&das_stage_loader_v1) != 0)
        rc = 1;
#endif
    return rc;
}
#endif /* native stage */
#endif
#else
static int assemble_file(const char *infile, const char *outfile,
                         int input_format)
{
    FILE *o;
#ifndef DAS_NATIVE
    struct asmctx local_ctx;
#endif
    struct asmctx *c;
    struct sym entry_sym;
    struct das_output output;
    struct das_cond_state cond;
    int sec;
    int pass2_sec;
    int rc;
    unsigned int image_words;
    unsigned int reloc_words;
    unsigned int emit_loc[4];
    das_word_t *relmap;

#ifdef DAS_NATIVE
    c = &das_native_ctx;
#else
    c = &local_ctx;
#endif
    memset(c, 0, sizeof(*c));
    c->object_mode = das_object_mode;
    if (store_init(c, outfile) != 0)
        die("cannot create scratch files");
    if (ir_store_begin(c) != 0) {
        store_close(c);
        die("cannot initialize phase stream");
    }
    das_note_work(c, 0U);
    sec = DAS_SEC_TEXT;
    c->pass1_active = 1;
    memset(&cond, 0, sizeof(cond));
    opt_reset(c);
    if (pass1_file(c, infile, &sec, 0, input_format, &cond, 0U, 0, 0U, 0)
#if DAS_ENABLE_OPTIMIZER
        || pass1_replay_indexed_xct(c)
#endif
        || resolve_forward_assignments(c)) {
        store_close(c);
        return 1;
    }
#ifndef DAS_NATIVE
    if (c->object_mode) {
        if (c->entry_name[0] != 0 && !find_sym(c, c->entry_name, &entry_sym))
            die("undefined entry");
    } else
#endif
    if (c->entry_name[0]) {
        if (!find_sym(c, c->entry_name, &entry_sym))
            die("undefined entry");
        if (!c->object_mode &&
            (entry_sym.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_EXT)
            die("unresolved entry assignment");
        c->entry = sec_base(c, entry_sym.sec & DAS_SYM_SEC_MASK) +
            (unsigned int)(entry_sym.off & DAS_HALF_MASK);
    } else if (find_sym(c, "main", &entry_sym)) {
        if (!c->object_mode &&
            (entry_sym.sec & DAS_SYM_SEC_MASK) >= DAS_SEC_EXT)
            die("unresolved entry assignment");
        c->entry = sec_base(c, entry_sym.sec & DAS_SYM_SEC_MASK) +
            (unsigned int)(entry_sym.off & DAS_HALF_MASK);
    }
    image_words = text_total(c) + c->loc[DAS_SEC_DATA];
#ifndef DAS_NATIVE
    if (image_words == 0U && c->loc[DAS_SEC_BSS] == 0U && !c->object_mode)
        die("empty image");
#else
    if (image_words == 0U && c->loc[DAS_SEC_BSS] == 0U)
        die("empty image");
#endif
    if (!c->object_mode && image_words != 0U && c->entry >= image_words)
        die("entry outside image");
    reloc_words = (image_words + 35U) / 36U;
    c->relmap_words = reloc_words;
#ifdef DAS_NATIVE
    das_note_work(c, 0U);
#else
    das_note_work(c, reloc_words);
#endif
#ifdef DAS_NATIVE
    native_check_output_size_v1(c);
    relmap = 0;
    /* The expansion stack has unwound; its scratch file is now dead.
     * Retain symbols, literals and internal IR for direct replay. */
    if (fclose(c->rept_spill.file) != 0) {
        c->rept_spill.file = 0;
        scratch_remove(c, &c->rept_spill);
        store_close(c);
        return 1;
    }
    c->rept_spill.file = 0;
    scratch_remove(c, &c->rept_spill);
    if (scratch_open(c->object_mode ? &c->obj_reloc_spill :
            &c->relmap_spill, outfile,
            c->object_mode ? ".DOR" : ".DRM") != 0) {
        store_close(c);
        return 1;
    }
#else
    relmap = 0;
    if (!c->object_mode && reloc_words != 0U) {
        relmap = (das_word_t *)calloc(reloc_words, sizeof(*relmap));
        if (!relmap)
            die("out of memory");
    }
#endif
    o = fopen(outfile, "w+b");
    if (!o) {
        perror(outfile);
#ifndef DAS_NATIVE
        free(relmap);
#endif
        store_close(c);
        return 1;
    }
    if (c->object_mode)
        rc = output_begin_object(&output, o, c, image_words);
    else {
        rc = output_begin(&output, o, c->entry, image_words,
                          c->loc[DAS_SEC_BSS], relmap, reloc_words);
#ifdef DAS_NATIVE
        if (rc == 0)
            rc = output_begin_reloc_spill(&output, &c->relmap_spill);
#endif
    }
    if (rc != 0) {
        perror(outfile);
        fclose(o);
        remove(outfile);
#ifndef DAS_NATIVE
        free(relmap);
#endif
        store_close(c);
        return 1;
    }
    memset(emit_loc, 0, sizeof(emit_loc));
    pass2_sec = DAS_SEC_TEXT;
    memset(&cond, 0, sizeof(cond));
    c->set_serial = 0U;
    c->source_serial = 0U;
    opt_reset(c);
    rc = pass2_ir(c, &pass2_sec, emit_loc, &output);
    if (rc == 0)
        rc = fill_literals(c, &output);
    if (rc == 0 &&
        (emit_loc[DAS_SEC_TEXT] != c->loc[DAS_SEC_TEXT] ||
         emit_loc[DAS_SEC_DATA] != c->loc[DAS_SEC_DATA] ||
         emit_loc[DAS_SEC_BSS] != c->loc[DAS_SEC_BSS])) {
        fprintf(stderr, DAS_DIAG("das: source changed\n", "das: source changed between passes\n"));
        rc = 1;
    }
    if (rc == 0) {
        if (c->object_mode)
            rc = output_finish_object(&output);
        else
            rc = output_finish(&output);
        if (rc != 0)
            perror(outfile);
    }
    if (fclose(o) != 0) {
        perror(outfile);
        rc = 1;
    }
    if (rc != 0)
        remove(outfile);
#ifndef DAS_NATIVE
    if (rc == 0 && write_labels_file(c, das_labels_out) != 0)
        rc = 1;
    if (rc == 0 && das_memory_report) {
        unsigned int user_records;
        unsigned int visibility_records;

        sym_record_counts(c, &user_records, &visibility_records);
        fprintf(stderr, "das-memory: retained-statement-words=0\n");
        fprintf(stderr, "das-memory: retained-image-words=0\n");
        fprintf(stderr, "das-memory: symbol-bucket-words=%u\n",
                DAS_SYM_BUCKETS);
        fprintf(stderr, "das-memory: symbol-cache-words=%u\n",
                DAS_SYM_CACHE_ENTRIES * DAS_SYM_CACHE_SLOT_WORDS);
        fprintf(stderr, "das-memory: symbol-spill-records=%u\n",
                user_records);
        fprintf(stderr, "das-memory: symbol-visibility-records=%u\n",
                visibility_records);
        fprintf(stderr, "das-memory: symbol-lookups=%u\n",
                c->sym_store.lookups);
        fprintf(stderr, "das-memory: symbol-probes=%u\n",
                c->sym_store.probes);
        fprintf(stderr, "das-memory: literal-spill-records=%u\n",
                c->lit_store.records);
        fprintf(stderr, "das-memory: literal-spill-words=%u\n",
                c->lit_store.words);
        fprintf(stderr, "das-memory: parser-classifications=%u\n",
                c->parser_classifications);
        fprintf(stderr, "das-memory: parser-token-probes=%u\n",
                c->parser_token_probes);
        fprintf(stderr, "das-memory: relocation-bitmap-words=%u\n",
                reloc_words);
        fprintf(stderr, "das-memory: peak-work-words=%u\n",
                c->peak_work_words);
    }
    free(relmap);
    free(c->obj_globals);
    free(c->obj_relocs);
#endif
    store_close(c);
    return rc;
}
#endif /* DAS_NATIVE */
#endif

#if !defined(DAS_NATIVE) && !defined(DAS_PHASE2_PROGRAM)
static void usage(void)
{
    fprintf(stderr,
        "usage: das [-C] [-B|-K] [-A|-S] [-F] [-P] [-M] [-L out.labels] [-T dir] "
        "-O output in.s\n");
}
#endif

#ifndef DAS_NATIVE
#ifndef DAS_PHASE2_PROGRAM
static int phase_path_make(const char *outfile, char *path, size_t cap)
{
    return private_path_make_v1(outfile, path, cap, ".D2R");
}

#endif

#ifndef DAS_PHASE2_PROGRAM
static int run_phase2_host(const char *argv0, const char *phasefile,
                           const char *outfile)
{
    char prog[DAS_MAX_LINE * 2U];
    char *av[9];
    const char *slash;
    size_t dirlen;
    int n;

    slash = strrchr(argv0, '/');
    if (slash != 0) {
        dirlen = char_distance(argv0, slash + 1);
        if (dirlen + 5U >= sizeof(prog))
            return -1;
        memcpy(prog, argv0, dirlen);
        strcopy(prog + dirlen, "das2", sizeof(prog) - dirlen);
    } else {
        strcopy(prog, "das2", sizeof(prog));
    }
    n = 0;
    av[n++] = prog;
    if (das_memory_report)
        av[n++] = "-M";
    if (das_labels_out != 0) {
        av[n++] = "-L";
        av[n++] = (char *)das_labels_out;
    }
    av[n++] = "-O";
    av[n++] = (char *)outfile;
    av[n++] = (char *)phasefile;
    av[n] = 0;
    if (slash != 0)
        execv(prog, av);
    else
        execvp(prog, av);
    return -1;
}

static int run_phase2_pipe_host(const char *argv0, const char *infile,
                                const char *outfile, int input_format)
{
    int fds[2];
    pid_t pid;
    int status;
    FILE *phaseout;
    int rc;

    if (pipe(fds) != 0)
        return 1;
    pid = fork();
    if (pid < 0) {
        close(fds[0]);
        close(fds[1]);
        return 1;
    }
    if (pid == 0) {
        char prog[DAS_MAX_LINE * 2U];
        char *av[9];
        const char *slash;
        size_t dirlen;
        int n;

        close(fds[1]);
        if (dup2(fds[0], STDIN_FILENO) < 0)
            _exit(127);
        close(fds[0]);
        slash = strrchr(argv0, '/');
        if (slash != 0) {
            dirlen = char_distance(argv0, slash + 1);
            if (dirlen + 5U >= sizeof(prog))
                _exit(127);
            memcpy(prog, argv0, dirlen);
            strcopy(prog + dirlen, "das2", sizeof(prog) - dirlen);
        } else {
            strcopy(prog, "das2", sizeof(prog));
        }
        n = 0;
        av[n++] = prog;
        av[n++] = "-P";
        if (das_memory_report)
            av[n++] = "-M";
        if (das_labels_out != 0) {
            av[n++] = "-L";
            av[n++] = (char *)das_labels_out;
        }
        av[n++] = "-O";
        av[n++] = (char *)outfile;
        av[n] = 0;
        if (slash != 0)
            execv(prog, av);
        else
            execvp(prog, av);
        _exit(127);
    }
    close(fds[0]);
    phaseout = fdopen(fds[1], "wb");
    if (phaseout == 0) {
        close(fds[1]);
        rc = 1;
    } else {
        rc = assemble_phase1_stream(infile, outfile, phaseout, input_format);
        if (fclose(phaseout) != 0)
            rc = 1;
    }
    if (waitpid(pid, &status, 0) != pid)
        return 1;
    if (rc != 0)
        return rc;
    if (!WIFEXITED(status))
        return 1;
    return WEXITSTATUS(status);
}

#endif
#ifdef DAS_PHASE2_PROGRAM
static int das2_main_text(int argc, char **argv)
{
    const char *out;
    const char *in;
    int pipe_input;
    int i;

    out = 0;
    in = 0;
    pipe_input = 0;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-O") == 0 && i + 1 < argc) {
            out = argv[++i];
        } else if (strcmp(argv[i], "-P") == 0) {
            pipe_input = 1;
        } else if (strcmp(argv[i], "-M") == 0) {
            das_memory_report = 1;
        } else if (strcmp(argv[i], "-L") == 0 && i + 1 < argc) {
            das_labels_out = argv[++i];
        } else if (argv[i][0] == '-') {
            fprintf(stderr,
                "usage: das2 [-P] [-M] [-L out.labels] -O output [phase.d2r]\n");
            return 1;
        } else {
            in = argv[i];
        }
    }
    if (out == 0 || (pipe_input ? in != 0 : in == 0)) {
        fprintf(stderr,
            "usage: das2 [-P] [-M] [-L out.labels] -O output [phase.d2r]\n");
        return 1;
    }
    if (pipe_input)
        return assemble_phase2_stream(stdin, out);
    return assemble_phase2_file(in, out);
}

#else
static int das_main_text(int argc, char **argv)
{
    const char *out;
    const char *in;
    const char *prog;
    const char *scratch;
    struct stat scratch_stat;
    char phasefile[DAS_MAX_LINE * 2U];
    int input_format;
    int pipe_mode;
    int compat_as;
    int compat_legacy;
    int i;
    int rc;

    out = NULL;
    in = NULL;
    scratch = NULL;
    input_format = DAS_INPUT_AUTO;
    pipe_mode = 0;
    prog = strrchr(argv[0], '/');
    prog = prog != NULL ? prog + 1 : argv[0];
    compat_as = strcmp(prog, "pdp10-dec-none-as") == 0;
    compat_legacy = compat_as;
    for (i = 1; i < argc; i++)
        if (strcmp(argv[i], "-o") == 0)
            compat_legacy = 1;
    for (i = 1; i < argc; i++) {
        if (compat_legacy && strcmp(argv[i], "-c") == 0) {
            das_object_mode = 1;
        } else if (compat_legacy && strcmp(argv[i], "-b") == 0) {
            das_strict_base = 1;
        } else if (compat_legacy && strcmp(argv[i], "-k") == 0) {
            das_strict_base = 1;
            das_kernel_mode = 1;
        } else if (compat_legacy && strcmp(argv[i], "-O") == 0) {
            das_optimize = 1;
        } else if (compat_legacy && strcmp(argv[i], "-a") == 0) {
            input_format = DAS_INPUT_ASCII;
        } else if (compat_legacy && strcmp(argv[i], "-s") == 0) {
            input_format = DAS_INPUT_S6REC;
        } else if (compat_legacy && strcmp(argv[i], "-p") == 0) {
            pipe_mode = 1;
        } else if (compat_legacy && strcmp(argv[i], "-m") == 0) {
            das_memory_report = 1;
        } else if (compat_legacy && strcmp(argv[i], "-l") == 0 &&
                   i + 1 < argc) {
            das_labels_out = argv[++i];
        } else if (compat_legacy && strcmp(argv[i], "-o") == 0 &&
                   i + 1 < argc) {
            out = argv[++i];
        } else if (strcmp(argv[i], "-O") == 0 && i + 1 < argc) {
            out = argv[++i];
        } else if (strcmp(argv[i], "-T") == 0 && i + 1 < argc) {
            scratch = argv[++i];
        } else if (strcmp(argv[i], "-C") == 0) {
            das_object_mode = 1;
        } else if (strcmp(argv[i], "-B") == 0) {
            das_strict_base = 1;
        } else if (strcmp(argv[i], "-K") == 0) {
            das_strict_base = 1;
            das_kernel_mode = 1;
        } else if (strcmp(argv[i], "-F") == 0) {
            das_optimize = 1;
        } else if (strcmp(argv[i], "-A") == 0) {
            input_format = DAS_INPUT_ASCII;
        } else if (strcmp(argv[i], "-S") == 0) {
            input_format = DAS_INPUT_S6REC;
        } else if (strcmp(argv[i], "-P") == 0) {
            pipe_mode = 1;
        } else if (strcmp(argv[i], "-M") == 0) {
            das_memory_report = 1;
        } else if (strcmp(argv[i], "-L") == 0 && i + 1 < argc) {
            das_labels_out = argv[++i];
        } else if (argv[i][0] == '-') {
            usage();
            return 1;
        } else {
            in = argv[i];
        }
    }
    if (!out || !in) {
        usage();
        return 1;
    }
    if (scratch != NULL && setenv("DAS_SCRATCH", scratch, 1) != 0)
        return 1;
    scratch = getenv("DAS_SCRATCH");
    if (scratch != NULL && (!scratch[0] ||
            stat(scratch, &scratch_stat) != 0 ||
            !S_ISDIR(scratch_stat.st_mode) ||
            access(scratch, W_OK | X_OK) != 0)) {
        fprintf(stderr, "das: invalid scratch directory: %s\n", scratch);
        return 1;
    }
    if (das_object_mode && pipe_mode) {
        fprintf(stderr, "das: -P is not supported with -C\n");
        return 1;
    }
    if (das_object_mode)
        return assemble_file(in, out, input_format);
    if (pipe_mode)
        return run_phase2_pipe_host(argv[0], in, out, input_format);
    if (scratch != NULL) {
        int fd = host_scratch_create_v1(phasefile, sizeof(phasefile));
        if (fd < 0) {
            perror("das: phase scratch");
            return 1;
        }
        if (close(fd) != 0) {
            (void)remove(phasefile);
            return 1;
        }
    } else if (phase_path_make(out, phasefile, sizeof(phasefile)) != 0) {
        fprintf(stderr, "das: output path is too long for phase scratch\n");
        return 1;
    }
    if (scratch == NULL)
        (void)remove(phasefile);
    rc = assemble_phase1_file(in, out, phasefile, input_format);
    if (rc != 0) {
        (void)remove(phasefile);
        return rc;
    }
    if (run_phase2_host(argv[0], phasefile, out) != 0) {
        perror("das2");
        (void)remove(phasefile);
        return 1;
    }
    return 0;
}
#endif
#endif

#if defined(DAS_NATIVE) || defined(DAS_ARGV_SELFTEST)
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 6
static int das_counted_sixbit_arg_text(const das_word_t *arg, char *text,
                                       unsigned int cap)
{
    unsigned int n;
    unsigned int i;
    unsigned int slot;
    unsigned int pos;
    das_word_t word;
    unsigned int ch;

    if (arg == 0 || text == 0 || cap == 0U)
        return 1;
    n = (unsigned int)(arg[0] & DAS_HALF_MASK);
    if (n + 1U > cap)
        return 1;
    for (i = 0U; i < n; i++) {
        slot = 1U + i / 6U;
        pos = i % 6U;
        word = arg[slot];
        ch = (unsigned int)((word >> (30U - pos * 6U)) & DAS_W(077));
        ch += 040U;
        text[i] = (char)ch;
    }
    text[n] = 0;
    return 0;
}
#endif /* native stage */
#endif

#ifdef DAS_NATIVE
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0 || DAS_NATIVE_STAGE == 6

#if defined(DAS_NATIVE_PHASE1_ONLY)
/* A chained DAS1 atomically replaces itself with DAS2.  No driver or
 * other helper remains resident while phase 1 runs.  Standalone DAS1
 * invocations retain their existing one-pass behavior. */
static const kword_t das_phase2_exec_path[] = {
    29UL,
    PDP10_SIX6('/','O','P','T','I','O'),
    PDP10_SIX6('N','/','B','A','S','E'),
    PDP10_SIX6('/','L','I','B','E','X'),
    PDP10_SIX6('E','C','/','D','A','S'),
    PDP10_SIX6('/','D','A','S','2',' ')
};
static const kword_t das_phase2_exec_name[] = {
    4UL,
    PDP10_SIX6('D','A','S','2',' ',' ')
};
static const kword_t das_phase2_exec_option[] = {
    2UL,
    PDP10_SIX6('-','O',' ',' ',' ',' ')
};

#define DAS_PHASE2_EXEC_WORDS \
    (SYS_EXEC_V1_FIXED_WORDS + 6U + 2U + 2U + DAS_NATIVE_PATH_WORDS)

static int das_phase2_exec(const das_word_t *output_record)
{
    kword_t block[DAS_PHASE2_EXEC_WORDS];
    struct sys_exec_v1 *launch;
    unsigned int n;
    unsigned int words;
    unsigned int used;
    unsigned int i;

    if (output_record == 0)
        return 126;
    n = (unsigned int)(output_record[0] & DAS_HALF_MASK);
    if (n == 0U || n > SYS_RUN_ARG_MAX_CHARS)
        return 126;
    words = 1U + (n + 5U) / 6U;
    if (words > DAS_NATIVE_PATH_WORDS)
        return 126;

    used = SYS_EXEC_V1_FIXED_WORDS;
    for (i = 0U; i < sizeof(das_phase2_exec_path) /
            sizeof(das_phase2_exec_path[0]); ++i)
        block[used++] = das_phase2_exec_path[i];
    for (i = 0U; i < sizeof(das_phase2_exec_name) /
            sizeof(das_phase2_exec_name[0]); ++i)
        block[used++] = das_phase2_exec_name[i];
    for (i = 0U; i < sizeof(das_phase2_exec_option) /
            sizeof(das_phase2_exec_option[0]); ++i)
        block[used++] = das_phase2_exec_option[i];
    for (i = 0U; i < words; ++i)
        block[used++] = output_record[i];
    launch = (struct sys_exec_v1 *)block;
    launch->version_words = SYS_RUN_HEADER(SYS_EXEC_VERSION_1, used);
    launch->argc = 3UL;
    launch->envc = 0UL;
    return dsys_exec(launch) < 0 ? 126 : 1;
}
#endif

#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 6
#ifdef DAS_NATIVE_STAGE
static int das_scratch_error_v1(void)
{
    const char *s = "DAS SCRATCH ERROR\n";
    while (*s)
        (void)dsys_writechar(DSYS_STDERR, *s++);
    return 1;
}

int das_setup_entry_v1(void *arg)
{
    struct das_native_job_v1 *job = (struct das_native_job_v1 *)arg;
    int argc = job->argc;
    kword_t **argv = job->argv;
    char *out = job->output_path;
    char *in = job->input_path;
    char *scratch = job->scratch_stem;
    int have_scratch = 0;
    unsigned int n, j, pid;
    kword_t packed[DAS_NATIVE_PATH_WORDS];
    struct vfs_stat st;
#define DAS_IN_CAP sizeof(job->input_path)
#define DAS_OUT_CAP sizeof(job->output_path)
#else
int das_native_main(int argc, kword_t **argv)
{
    char out[SYS_RUN_ARG_MAX_CHARS + 1U];
    char in[SYS_RUN_ARG_MAX_CHARS + 1U];
#define DAS_IN_CAP sizeof(in)
#define DAS_OUT_CAP sizeof(out)
#endif
#if defined(DAS_NATIVE_PHASE1_ONLY)
    char phase[SYS_RUN_PATH_MAX_CHARS + 1U];
    const das_word_t *output_record;
    int chain_phase2;
    int rc;
#endif
    char argtext[SYS_RUN_ARG_MAX_CHARS + 1U];
    int have_out;
    int have_in;
    int i;
#if !defined(DAS_NATIVE_PHASE2_ONLY)
    int input_format;
#endif

    /*
     * Native phases use explicit files and compact stderr diagnostics.  Release
     * inherited standard descriptors before opening phase/input/output files;
     * DAIMOS intentionally keeps the per-process descriptor table small.
     */
#ifndef DAS_NATIVE_STAGE
    (void)dsys_close(DSYS_STDIN);
    (void)dsys_close(DSYS_STDOUT);
#endif

    if (argc <= 0 || argc > (int)SYS_RUN_ARG_MAX || argv == 0)
        return 1;
    have_out = 0;
    have_in = 0;
#if !defined(DAS_NATIVE_PHASE2_ONLY)
    input_format = DAS_INPUT_S6REC;
#endif
#if defined(DAS_NATIVE_PHASE1_ONLY)
    output_record = 0;
    chain_phase2 = das_counted_sixbit_arg_text(
        (const das_word_t *)argv[0], argtext, sizeof(argtext)) == 0 &&
        strcmp(argtext, "DAS1CHAIN") == 0;
#endif
    for (i = 1; i < argc; i++) {
        if (das_counted_sixbit_arg_text((const das_word_t *)argv[i],
                argtext, sizeof(argtext)) != 0)
            return 1;
        if (strcmp(argtext, "-O") == 0) {
            if (++i >= argc || das_counted_sixbit_arg_text(
                    (const das_word_t *)argv[i], out, DAS_OUT_CAP) != 0)
                return 1;
            have_out = 1;
#if defined(DAS_NATIVE_PHASE1_ONLY)
            output_record = (const das_word_t *)argv[i];
#endif
#if !defined(DAS_NATIVE_PHASE2_ONLY)
#ifdef DAS_NATIVE_STAGE
        } else if (strcmp(argtext, "-T") == 0) {
            if (++i >= argc || das_counted_sixbit_arg_text(
                    argv[i], scratch, sizeof(job->scratch_stem)) != 0)
                return 1;
            have_scratch = 1;
#endif
        } else if (strcmp(argtext, "-B") == 0) {
            das_strict_base = 1;
        } else if (strcmp(argtext, "-K") == 0) {
            das_strict_base = 1;
            das_kernel_mode = 1;
        } else if (strcmp(argtext, "-F") == 0) {
#if DAS_ENABLE_OPTIMIZER
            das_optimize = 1;
#endif
        } else if (strcmp(argtext, "-C") == 0) {
            das_object_mode = 1;
        } else if (strcmp(argtext, "-S") == 0) {
            input_format = DAS_INPUT_S6REC;
        } else if (strcmp(argtext, "-A") == 0) {
            input_format = DAS_INPUT_ASCII;
#endif
        } else {
            if (argtext[0] == '-')
                return 1;
            strcopy(in, argtext, DAS_IN_CAP);
            have_in = 1;
        }
    }
#if defined(DAS_NATIVE_PHASE2_ONLY)
    if (!have_out)
        return 1;
    if (!have_in) {
        if (private_path_make_v1(out, in, DAS_IN_CAP, ".D2R") != 0)
            return 1;
        have_in = 1;
    }
#else
    if (!have_out || !have_in)
        return 1;
#endif
#if defined(DAS_NATIVE_PHASE1_ONLY)
    if (private_path_make_v1(out, phase, sizeof(phase), ".D2R") != 0)
        return 1;
    (void)remove(phase);
    rc = assemble_phase1_file(in, out, phase, input_format);
    if (rc != 0 || !chain_phase2)
        return rc;
    return das_phase2_exec(output_record);
#elif defined(DAS_NATIVE_PHASE2_ONLY)
    return assemble_phase2_file(in, out);
#else
#ifdef DAS_NATIVE_STAGE
    if (!have_scratch) {
        for (j = 0U; job->envp != 0 && j < SYS_RUN_ENV_MAX &&
                job->envp[j] != 0; ++j) {
            if (das_counted_sixbit_arg_text(job->envp[j], argtext,
                    sizeof(argtext)) != 0)
                return 1;
            if (strlen(argtext) < 12U || argtext[11] != '=')
                continue;
            argtext[11] = 0;
            if (strcmp(argtext, "DAS_SCRATCH") == 0) {
                strcopy(scratch, argtext + 12U, sizeof(job->scratch_stem));
                have_scratch = 1;
                break;
            }
        }
        if (!have_scratch)
            strcopy(scratch, "/SCRATCH", sizeof(job->scratch_stem));
    }
    n = strlen(scratch);
    if (n == 0U || n + 9U > KPATH_MAX_CHARS ||
        das_native_pack_path(scratch, packed) != 0 ||
        dsys_stat(packed, &st) != 0 || st.type != VFS_TYPE_DIR)
        return das_scratch_error_v1();
    pid = (unsigned int)dsys_getpid();
    if (pid == 0U || pid > DAS_HALF_MASK)
        return das_scratch_error_v1();
    if (scratch[n-1U] != '/')
        scratch[n++] = '/';
    scratch[n++] = 'D';
    for (j = 18U; j != 0U; ) {
        j -= 3U;
        scratch[n++] = (char)('0' + ((pid >> j) & 7U));
    }
    scratch[n] = 0;
    job->infile = in;
    job->outfile = out;
    job->input_format = input_format;
    job->ctx->object_mode = das_object_mode;
    if (store_init(job->ctx, scratch) != 0 ||
        ir_store_begin(job->ctx) != 0)
        return das_scratch_error_v1();
    das_note_work(job->ctx, 0U);
    return 0;
#else
    return assemble_file(in, out, input_format);
#endif
#endif
}
#undef DAS_IN_CAP
#undef DAS_OUT_CAP
#endif /* native stage */

#if defined(DAS_NATIVE_STAGE) && DAS_NATIVE_STAGE == 0
int das_native_main(int argc, kword_t **argv)
{
    return assemble_staged_v2(argc, argv, 0);
}
#endif

#ifndef DAS_NO_MAIN
#if !defined(DAS_NATIVE_STAGE) || DAS_NATIVE_STAGE == 0
int main(int argc, kword_t **argv, kword_t **envp)
{
#ifdef DAS_NATIVE_STAGE
    return assemble_staged_v2(argc, argv, envp);
#else
    (void)envp;
    return das_native_main(argc, argv);
#endif
}
#endif /* native stage */
#endif
#endif /* resident native CLI */
#else
#ifndef DAS_NO_MAIN
int main(int argc, char **argv)
{
#ifdef DAS_PHASE2_PROGRAM
    return das2_main_text(argc, argv);
#else
    return das_main_text(argc, argv);
#endif
}
#endif
#endif
#endif /* DAS_NATIVE_CORE_ONLY */
