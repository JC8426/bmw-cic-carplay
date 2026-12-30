/* CarPlay status bar only. Leave the CIC entertainment pane to BMW.
 *
 * How HmiMain does it itself (the same in every build of kMetaBuilds, offsets apart):
 *
 * Status bar. CMultimediaStatusbar::updateAuxInFront (source 17) sets its text through the status bar object
 * (a global, returned by sb_get) with sb_set(sb, text, &icon [, temporary]). The text shown is at sb+200 and its icon
 * at sb+0xc4. The newer builds (4 arguments) keep a base text beside it: a temporary text replaces only what is shown,
 * and an empty temporary text shows the base again. B1009-500-1019C's setter has no such mode (3 arguments): the
 * text found there is kept here and written back. B1003-500-0947B's has 3 arguments too, but takes the icon itself, not
 * a pointer to it: that build has no ResourceHandle, its ids are plain values, and -1 is no icon. Beside an icon HmiMain
 * gives the text 110 pixels, too few for "CarPlay", which it then cuts; without one 165. So it is written without an
 * icon (handle 0, ResourceHandleInvalid; -1 on 0947B), as HmiMain does for a station's name.
 *
 * THmiString<unsigned short> is one pointer to UTF-16 data, after a 12-byte header {refs, length, capacity}. Its
 * assignment shares the source's buffer when refs >= 0 and copies it when refs < 0. Every string handed to HmiMain
 * here is built with refs = -1 in our own static buffer: HmiMain copies it and never keeps or frees ours. */
#include "cpl_meta_hmi.h"
#include "cpl_meta.h"

/* A namespace of its own: cpl_hmi.cpp includes this file after its anonymous namespace, whose names (kExecVptr...)
 * would otherwise meet these. */
namespace cpl_meta_hmi_impl {

/* ---------------- per build ---------------- */
struct MetaBuild {
    const char* version;            /* the HmiMain profile's name: this, alone or before a space */
    unsigned long vt_label, vt_content;  /* CHmiLabel, CHmiContentData vptrs (vtable + 8) */
    unsigned long sb_get, sb_set;   /* status bar object getter, text setter */
    unsigned char sb_args;          /* 4: (sb, text, &icon, temporary); 3: (sb, text, &icon); 2: (sb, text, icon) */
    unsigned long cur_source;       /* (connection master, sink) -> the sink's current EAudioSource; 0947B's takes the
                                       connection master alone (sink 0) and leaves the second argument unread */
    /* The entertainment details page: its vptr (0: not supported in this build), the functions in its slots +0x34, +0x38,
     * +0 and +4, the function that places one line, the offset of its icon array (the text array is 0x10 and the source
     * 0x24 after it). */
    unsigned long vt_page, page_refresh, page_layout, page_dtor, page_dtor_del, page_place;
    unsigned short page_icons;
    /* First 16 bytes of sb_get, sb_set and cur_source as read; 0: the arrays below (by sb_args for sb_set). */
    const unsigned char *sig_sb_get, *sig_sb_set, *sig_cur_source;
    const unsigned char* sig_page;  /* 5 x 16 bytes, in the order of kPageSigs, then the two thunks' first 16; 0: the real ones */
};

/* B1003-500-0947B's setter and current source: their code is 1019C's (sb_set but for the icon taken by value), only
 * the offsets of their GOT pointer differ. */
const unsigned char kSig0947BSbSet[16] = {0x86,0x2f,0x96,0x2f,0xc6,0x2f,0xe6,0x2f,0x22,0x4f,0x0c,0xc7,0x0b,0xdc,0x0c,0x3c};
const unsigned char kSig0947BCurSource[16] = {0xc6,0x2f,0xe6,0x2f,0x22,0x4f,0x0e,0xc7,0x0d,0xdc,0x0c,0x3c,0xfc,0x7f,0x48,0x24};

/* Read in each build's HmiMain (static reading, nothing ran). Addresses as loaded (text 0x08040000). The first three
 * were read in a disassembler; the others were ported from them (1123S or 1019C) by matching each function the row
 * rests on byte for byte, the offsets included. The key is the start of the HmiMain profile's name (iba_profiles.h). */
const MetaBuild kMetaBuilds[] = {
    /* B1107-501-1123S Build 46 */
    {"B1107-501-1123S", 0x091bbfb8UL, 0x091bb928UL,
     0x089b61f4UL, 0x089b6bf4UL, 4, 0x0899e8fcUL,
     0x0917e874UL, 0x0898b818UL, 0x08991a68UL, 0x08247244UL, 0x0824728cUL, 0x08992650UL, 0x440, 0, 0, 0, 0},
    /* B1107-501-1121A Build 11 */
    {"B1107-501-1121A", 0x091ba670UL, 0x091b9fe0UL,
     0x089b5058UL, 0x089b5a58UL, 4, 0x0899d760UL,
     0x0917cf30UL, 0x0898a67cUL, 0x089908ccUL, 0x08247084UL, 0x082470ccUL, 0x089914b4UL, 0x440, 0, 0, 0, 0},
    /* B1009-500-1019C Build 91 */
    {"B1009-500-1019C", 0x08ef82b4UL, 0x08ef7c2cUL,
     0x088f2a90UL, 0x088f33c8UL, 3, 0x088debd8UL,
     0x08ebb5c4UL, 0x088cce38UL, 0x088d2a30UL, 0x08202f60UL, 0x08202fa8UL, 0x088d3504UL, 0x1a0, 0, 0, 0, 0},
    /* B1107-501-1123Q Build 41, ported by hmi_meta.py */
    {"B1107-501-1123Q", 0x091bbf98UL, 0x091bb908UL,
     0x089b61f4UL, 0x089b6bf4UL, 4, 0x0899e8fcUL,
     0x0917e854UL, 0x0898b818UL, 0x08991a68UL, 0x08247244UL, 0x0824728cUL, 0x08992650UL, 0x440, 0, 0, 0, 0},
    /* B1107-501-1123O Build 38, ported by hmi_meta.py */
    {"B1107-501-1123O", 0x091bbbc8UL, 0x091bb538UL,
     0x089b5ed8UL, 0x089b68d8UL, 4, 0x0899e5e0UL,
     0x0917e488UL, 0x0898b4fcUL, 0x0899174cUL, 0x082471a4UL, 0x082471ecUL, 0x08992334UL, 0x440, 0, 0, 0, 0},
    /* B1107-501-1123C Build 15, ported by hmi_meta.py */
    {"B1107-501-1123C", 0x091bad50UL, 0x091ba6c0UL,
     0x089b573cUL, 0x089b613cUL, 4, 0x0899de44UL,
     0x0917d610UL, 0x0898ad60UL, 0x08990fb0UL, 0x08247084UL, 0x082470ccUL, 0x08991b98UL, 0x440, 0, 0, 0, 0},
    /* B1107-501-1123I Build 23, ported by hmi_meta.py */
    {"B1107-501-1123I", 0x091baf34UL, 0x091ba8a4UL,
     0x089b5928UL, 0x089b6328UL, 4, 0x0899e030UL,
     0x0917d7f4UL, 0x0898af4cUL, 0x0899119cUL, 0x082470e4UL, 0x0824712cUL, 0x08991d84UL, 0x440, 0, 0, 0, 0},
    /* B1107-501-1123L Build 32 (profile "9283417A"), ported by hmi_meta.py */
    {"9283417A", 0x091bb7dcUL, 0x091bb14cUL,
     0x089b5df8UL, 0x089b67f8UL, 4, 0x0899e500UL,
     0x0917e09cUL, 0x0898b41cUL, 0x0899166cUL, 0x082471a4UL, 0x082471ecUL, 0x08992254UL, 0x440, 0, 0, 0, 0},
    /* B1203-490-1215A Build 105, ported by hmi_meta.py */
    {"B1203-490-1215A", 0x091ce738UL, 0x091ce0a8UL,
     0x089c117cUL, 0x089c1b7cUL, 4, 0x089a9878UL,
     0x09190eacUL, 0x0899678cUL, 0x0899c9dcUL, 0x082496fcUL, 0x08249744UL, 0x0899d5c4UL, 0x440, 0, 0, 0, 0},
    /* B1203-490-1135A Build 68, ported by hmi_meta.py */
    {"B1203-490-1135A", 0x091cbdb8UL, 0x091cb728UL,
     0x089c02a0UL, 0x089c0ca0UL, 4, 0x089a899cUL,
     0x0918e530UL, 0x089958b0UL, 0x0899bb00UL, 0x0824957cUL, 0x082495c4UL, 0x0899c6e8UL, 0x440, 0, 0, 0, 0},
    /* B1203-490-1143A Build 72, ported by hmi_meta.py */
    {"B1203-490-1143A", 0x091cd1a4UL, 0x091ccb14UL,
     0x089c0c74UL, 0x089c1674UL, 4, 0x089a9370UL,
     0x0918f91cUL, 0x08996284UL, 0x0899c4d4UL, 0x0824963cUL, 0x08249684UL, 0x0899d0bcUL, 0x440, 0, 0, 0, 0},
    /* CIC_L5 B1107-501-1121A Build 12, ported by hmi_meta.py */
    {"L5 B1107-501-1121A", 0x091b839cUL, 0x091b7d0cUL,
     0x089b4918UL, 0x089b5318UL, 4, 0x0899d020UL,
     0x0917ac5cUL, 0x08989f3cUL, 0x0899018cUL, 0x08246944UL, 0x0824698cUL, 0x08990d74UL, 0x440, 0, 0, 0, 0},
    /* CIC_L5 B1203-490-1207A Build 77, ported by hmi_meta.py */
    {"L5 B1203-490-1207A", 0x091cb978UL, 0x091cb2e8UL,
     0x089c09c4UL, 0x089c13c4UL, 4, 0x089a90c0UL,
     0x0918e0ecUL, 0x08995fd4UL, 0x0899c224UL, 0x08248fbcUL, 0x08249004UL, 0x0899ce0cUL, 0x440, 0, 0, 0, 0},
    /* B1009-500-1023B Build 103, ported by hmi_meta.py */
    {"B1009-500-1023B", 0x08ef71ccUL, 0x08ef6b44UL,
     0x088f28dcUL, 0x088f3214UL, 3, 0x088dea24UL,
     0x08eba4dcUL, 0x088ccc84UL, 0x088d287cUL, 0x08202d90UL, 0x08202dd8UL, 0x088d3350UL, 0x1a0, 0, 0, 0, 0},
    /* B1009-500-1023AJ Build 100, ported by hmi_meta.py */
    {"B1009-500-1023AJ", 0x08ef7ebcUL, 0x08ef7834UL,
     0x088f2aecUL, 0x088f3424UL, 3, 0x088dec34UL,
     0x08ebb1ccUL, 0x088cce94UL, 0x088d2a8cUL, 0x08202f9cUL, 0x08202fe4UL, 0x088d3560UL, 0x1a0, 0, 0, 0, 0},
    /* B1009-500-1023BJ Build 106, ported by hmi_meta.py */
    {"B1009-500-1023BJ", 0x08ef7e9cUL, 0x08ef7814UL,
     0x088f2aecUL, 0x088f3424UL, 3, 0x088dec34UL,
     0x08ebb1acUL, 0x088cce94UL, 0x088d2a8cUL, 0x08202f9cUL, 0x08202fe4UL, 0x088d3560UL, 0x1a0, 0, 0, 0, 0},
    /* B1009-500-1023C Build 107, ported by hmi_meta.py */
    {"B1009-500-1023C", 0x08ef71ccUL, 0x08ef6b44UL,
     0x088f28dcUL, 0x088f3214UL, 3, 0x088dea24UL,
     0x08eba4dcUL, 0x088ccc84UL, 0x088d287cUL, 0x08202d90UL, 0x08202dd8UL, 0x088d3350UL, 0x1a0, 0, 0, 0, 0},
    /* B1003-500-0947B Build 51, read in a disassembler. The status bar only: the entertainment page's lines take their
     * ids by value on this build, which the page code here does not do (vt_page 0). */
    {"B1003-500-0947B", 0x08ce08c0UL, 0x08ce024cUL,
     0x087c2820UL, 0x087c306cUL, 2, 0x087b1070UL,
     0, 0, 0, 0, 0, 0, 0, 0, kSig0947BSbSet, kSig0947BCurSource, 0},
};
/* First bytes of the functions called, the same in every row without its own (sb_set: by its argument count; a row with
 * sb_args 2 always has its own). */
const unsigned char kSigSbGet[16] = {0xc6,0x2f,0xe6,0x2f,0x22,0x4f,0x06,0xc7,0x05,0xdc,0x0c,0x3c,0xf3,0x6e,0x05,0xd0};
const unsigned char kSigCurSource[16] = {0xc6,0x2f,0xe6,0x2f,0x22,0x4f,0x13,0xc7,0x12,0xdc,0x0c,0x3c,0xf8,0x7f,0x48,0x24};
const unsigned char kSigSbSet4[16] = {0x86,0x2f,0x96,0x2f,0xa6,0x2f,0xb6,0x2f,0xc6,0x2f,0xd6,0x2f,0xe6,0x2f,0xcb,0xff};
const unsigned char kSigSbSet3[16] = {0x86,0x2f,0x96,0x2f,0xc6,0x2f,0xe6,0x2f,0x22,0x4f,0x0d,0xc7,0x0c,0xdc,0x0c,0x3c};
/* The table in use (the host tests point it at fake builds). */
const MetaBuild* g_meta_builds = kMetaBuilds;
unsigned g_meta_nbuilds = sizeof kMetaBuilds / sizeof kMetaBuilds[0];

const int kSourceAux = 17;          /* AS_Aux_IN_Stereo_HU: connection 0x80 */
/* Base-build addresses (iba_profiles.h translates them): current ProcUnit, executor add, executor vtable and loop,
 * connection master factory. */
const unsigned long kCurPu = 0x08d5c528UL, kExecAdd = 0x08d5f9a4UL, kExecVptr = 0x0922d2b8UL,
                    kExecLoop = 0x08d5fce4UL, kCmFactory = 0x08b9d1b0UL;
const unsigned kPuScanFrom = 0x100, kPuScanTo = 0x700;   /* inside the smallest ProcUnit (0x720 bytes) */
/* Status bar object: shown text and icon. */
const unsigned kSbText = 200, kSbIcon = 0xc4;
/* The status bar's text while CarPlay's sound is ours and current. */
const char* const kSbCarPlay = "CarPlay";
const unsigned long kSbNoIcon = 0, kSbNoIconId = 0xffffffffUL;   /* no icon: the handle, or the id (sb_args 2) */
enum { PAGE_LINES = 3 };

/* ---------------- THmiString<unsigned short> we own ---------------- */
enum { STR_UNITS = 128 };
struct HmiStr {
    int refs, len, cap;             /* refs -1: HmiMain copies it */
    unsigned short d[STR_UNITS + 1];
    unsigned short* p;              /* the THmiString object: a pointer to d */
};
void str_set(HmiStr* s, const unsigned short* u, unsigned n) {
    if (n > STR_UNITS) n = STR_UNITS;
    for (unsigned i = 0; i < n; ++i) s->d[i] = u[i];
    s->d[n] = 0; s->refs = -1; s->len = (int)n; s->cap = (int)n; s->p = s->d;
}
/* A copy of one of HmiMain's THmiStrings (its object: a pointer to the data, the length 8 bytes before it). */
void str_copy_from(HmiStr* s, const void* hmi_str) {
    const unsigned short* d = *(const unsigned short* const*)hmi_str;
    int n = d ? *(const int*)((const char*)d - 8) : 0;
    str_set(s, d, n < 0 ? 0 : (unsigned)n);
}
int str_same(const void* hmi_str, const HmiStr* s) {
    const unsigned short* d = *(const unsigned short* const*)hmi_str;
    if (!d) return s->len == 0;
    if (*(const int*)((const char*)d - 8) != s->len) return 0;
    for (int i = 0; i < s->len; ++i) if (d[i] != s->d[i]) return 0;
    return 1;
}

/* ---------------- state ---------------- */
CplMetaHmiHost g_mh;
const MetaBuild* g_mb = 0;
volatile int g_mh_on = 0, g_mh_stop = 0;

/* What should be shown: filled by the poll thread, read by the jobs (a job's buffer is not touched while it is queued). */
struct Want { int active; unsigned short text[PAGE_LINES][STR_UNITS]; unsigned n[PAGE_LINES]; };
struct Job {
    volatile int pending;
    Want want;
    unsigned long run[16], run_vt[12];   /* the runnable HmiMain's executor is given (all slots do nothing) */
};
Job g_job_sb;
int g_sb_on = 0;                    /* the status bar may be written */

/* Applied state (owned by the thread of each display). */
struct SbState { int written; int saved; HmiStr saved_text; unsigned long saved_icon; HmiStr text; };
SbState g_sb;
HmiStr g_empty;
/* ---------------- small helpers ---------------- */
unsigned m_put_str(char* b, unsigned n, const char* s) { while (*s) b[n++] = *s++; return n; }
unsigned m_put_hex(char* b, unsigned n, unsigned long v) {
    static const char d[] = "0123456789abcdef";
    b[n++] = '0'; b[n++] = 'x';
    for (int s = 28; s >= 0; s -= 4) b[n++] = d[(v >> s) & 15];
    return n;
}
unsigned m_put_int(char* b, unsigned n, int v) {
    char t[12]; unsigned k = 0; unsigned u = v < 0 ? (unsigned)-v : (unsigned)v;
    if (v < 0) b[n++] = '-';
    do { t[k++] = (char)('0' + u % 10); u /= 10; } while (u);
    while (k) b[n++] = t[--k];
    return n;
}
/* UTF-16 -> ASCII for the log ('?' for the rest). */
unsigned m_put_u16(char* b, unsigned n, const unsigned short* u, unsigned len, unsigned max) {
    for (unsigned i = 0; i < len && i < max; ++i) b[n++] = (char)(u[i] >= 0x20 && u[i] < 0x7f ? u[i] : '?');
    return n;
}
void mlog(const char* s) { if (g_mh.log) g_mh.log(s); }
void mlog2(const char* a, const char* b) { char t[200]; unsigned n = m_put_str(t, 0, a); n = m_put_str(t, n, b); t[n] = 0; mlog(t); }
void mlog_hex(const char* a, unsigned long v) { char t[160]; unsigned n = m_put_str(t, 0, a); n = m_put_hex(t, n, v); t[n] = 0; mlog(t); }
/* " (12 characters)": a text's length, in place of the text. */
unsigned m_put_len(char* b, unsigned n, const HmiStr* s) {
    n = m_put_str(b, n, " ("); n = m_put_int(b, n, (int)s->len); return m_put_str(b, n, " characters)");
}
void mlog_len(const char* a, const HmiStr* s) { char t[200]; unsigned n = m_put_str(t, 0, a); n = m_put_len(t, n, s); t[n] = 0; mlog(t); }
/* Only for a text of ours ("CarPlay"). */
void mlog_line(const char* a, const HmiStr* s) {
    char t[200]; unsigned n = m_put_str(t, 0, a); t[n++] = '"'; n = m_put_u16(t, n, s->d, (unsigned)s->len, 96); t[n++] = '"'; t[n] = 0; mlog(t);
}
/* s is p, or p followed by a space ("B1009-500-1023B" is not "B1009-500-1023BJ (Build 106)"). */
int is_version(const char* s, const char* p) { while (*p) if (*s++ != *p++) return 0; return *s == 0 || *s == ' '; }
int bytes_are(unsigned long a, const unsigned char* sig) {
    const unsigned char* c = (const unsigned char*)a;
    for (unsigned i = 0; i < 16; ++i) if (c[i] != sig[i]) return 0;
    return 1;
}
unsigned long word(const void* p, unsigned off) { return *(const unsigned long*)((const char*)p + off); }
void* ptr(const void* p, unsigned off) { return (void*)word(p, off); }
/* p is non-null and its vptr is vt. */
int is_a(const void* p, unsigned long vt) { return p && word(p, 0) == vt; }
typedef void* (*Fn0)();
typedef void* (*Fn1)(void*);
typedef void (*FnSetStr)(void*, const void*, int);
typedef void (*FnSetId)(void*, const unsigned long*, int);
void* vcall0(void* o, unsigned slot) { return ((Fn1)word((void*)word(o, 0), slot))(o); }

/* ---------------- executor ---------------- */
void run_noop(void*) {}
int exec_is(void* pu, unsigned off) {
    void* ex = ptr(pu, off);
    return (unsigned long)ex == g_mh.xlat(kExecVptr) && word(ex, 5 * 4) == g_mh.xlat(kExecLoop);
}
typedef void (*JobFn)(void*, int, void*);
/* Queues fn on the ProcUnit's executor with the job as its context; 0 if it was refused. */
int job_queue(Job* j, void* pu, unsigned exec_off, JobFn fn) {
    for (unsigned i = 0; i < 12; ++i) j->run_vt[i] = (unsigned long)&run_noop;
    for (unsigned i = 0; i < 16; ++i) j->run[i] = 0;
    j->run[0] = (unsigned long)j->run_vt;
    j->pending = 1;
    typedef int (*Add)(void*, void*, void*, int, void*);
    int id = ((Add)g_mh.xlat(kExecAdd))((char*)pu + exec_off, (void*)j, (void*)fn, 0, (void*)j->run);
    if (id == -1) j->pending = 0;
    return id != -1;
}
int on_pu(void* pu) { return ((Fn0)g_mh.xlat(kCurPu))() == pu; }

/* ---------------- status bar (HMI thread) ---------------- */
void* g_cm = 0;
int sb_source() {
    if (!g_cm) g_cm = ((Fn1)g_mh.xlat(kCmFactory))(0);
    typedef int (*Cur)(void*, int);
    return g_cm ? ((Cur)g_mb->cur_source)(g_cm, 0) : -1;
}
unsigned long sb_no_icon() { return g_mb->sb_args == 2 ? kSbNoIconId : kSbNoIcon; }
void sb_write(void* sb, const HmiStr* s, unsigned long icon) {
    if (g_mb->sb_args == 4) {
        typedef void (*Set4)(void*, const void*, const unsigned long*, int);
        ((Set4)g_mb->sb_set)(sb, &s->p, &icon, 1);   /* temporary: BMW's base text stays */
    } else if (g_mb->sb_args == 2) {
        typedef void (*Set2)(void*, const void*, unsigned long);
        ((Set2)g_mb->sb_set)(sb, &s->p, icon);
    } else {
        typedef void (*Set3)(void*, const void*, const unsigned long*);
        ((Set3)g_mb->sb_set)(sb, &s->p, &icon);
    }
}
int sb_text_ours(void* sb) { return str_same((char*)sb + kSbText, &g_sb.text); }
/* Text and icon: with our text but an icon again, HmiMain would cut it. */
int sb_ours(void* sb) { return sb_text_ours(sb) && word(sb, kSbIcon) == sb_no_icon(); }
/* Keeps what HmiMain has there, to put it back; never our own text, nor the missing icon that goes with it. */
void sb_save(void* sb) {
    unsigned long icon = word(sb, kSbIcon);
    if (sb_text_ours(sb)) { if (icon != sb_no_icon()) g_sb.saved_icon = icon; return; }
    if (g_sb.saved && icon == g_sb.saved_icon && str_same((char*)sb + kSbText, &g_sb.saved_text)) return;
    str_copy_from(&g_sb.saved_text, (char*)sb + kSbText);
    g_sb.saved_icon = icon; g_sb.saved = 1;
    char t[200]; unsigned n = m_put_str(t, 0, "meta: status bar before:");
    n = m_put_len(t, n, &g_sb.saved_text);
    n = m_put_str(t, n, " icon "); n = m_put_hex(t, n, g_sb.saved_icon); t[n] = 0; mlog(t);
}
void sb_job(void* ctx, int, void*) {
    Job* j = (Job*)ctx;
    if (g_mh_on && on_pu(g_mh.hmi_pu)) {
        void* sb = ((Fn0)g_mb->sb_get)();
        int src = sb_source();
        if (!sb) mlog("meta: status bar: no status bar object yet");
        else if (j->want.active && src == kSourceAux) {
            str_set(&g_sb.text, j->want.text[0], j->want.n[0]);   /* always kSbCarPlay */
            if (!sb_ours(sb)) {
                sb_save(sb);
                sb_write(sb, &g_sb.text, sb_no_icon());
                mlog_line("meta: status bar, no icon, ", &g_sb.text);
            }
            g_sb.written = 1;
        } else if (g_sb.written) {
            /* Another source wrote its own text when it became current: nothing to put back then. */
            if (src == kSourceAux) {
                if (!sb_text_ours(sb)) mlog("meta: status bar: HmiMain wrote its own text already");
                else if (g_mb->sb_args == 4) { sb_write(sb, &g_empty, g_sb.saved_icon); mlog("meta: status bar put back"); }   /* HmiMain's base text and icon */
                else if (g_sb.saved) { sb_write(sb, &g_sb.saved_text, g_sb.saved_icon); mlog("meta: status bar put back"); }
                else mlog("meta: status bar: HmiMain's own text was never seen, not put back");
            } else mlog("meta: status bar: another source is current, its own text stays");
            g_sb.written = 0;
        }
    }
    j->pending = 0;
}

/* ---------------- poll thread ---------------- */
int want_same(const Want* a, const Want* b) {
    if (a->active != b->active) return 0;
    for (unsigned l = 0; l < PAGE_LINES; ++l) {
        if (a->n[l] != b->n[l]) return 0;
        for (unsigned i = 0; i < a->n[l]; ++i) if (a->text[l][i] != b->text[l][i]) return 0;
    }
    return 1;
}
/* One text (the others 0) or the page's three. */
void want_fill(Want* w, int active, const char* a, const char* b, const char* c) {
    const char* s[PAGE_LINES]; s[0] = a; s[1] = b; s[2] = c;
    w->active = active;
    for (unsigned l = 0; l < PAGE_LINES; ++l) w->n[l] = active && s[l] ? cpl_meta_utf16(s[l], w->text[l], STR_UNITS) : 0;
}
/* Queues the job when what it should show changed, or with refresh while active (the status bar may have been
 * rewritten). */
void offer(Job* j, void* pu, unsigned exec_off, JobFn fn, const Want* w, int refresh, int* told) {
    if (!pu || j->pending) return;
    if (want_same(&j->want, w) && !(w->active && refresh)) return;
    j->want = *w;
    if (job_queue(j, pu, exec_off, fn)) return;
    j->want.active = -1;   /* not done: offered again next round */
    if (!(*told)++) mlog("meta: an executor refused the job (add returned -1)");
}
volatile int g_poll_running = 0;
void* meta_poll(void*) {
    static Want w;
    int tick = 0, told_sb = 0;
    g_poll_running = 1;
    g_job_sb.want.active = -1;
    while (!g_mh_stop) {
        int ours = g_mh.audio_ours && g_mh.audio_ours() ? 1 : 0;
        int refresh = (++tick % 4) == 0;
        /* Asked again each round until it is there: the source becomes ours a moment after the sound. */
        want_fill(&w, ours, kSbCarPlay, 0, 0);
        offer(&g_job_sb, g_sb_on ? g_mh.hmi_pu : 0, g_mh.hmi_exec_off, &sb_job, &w, refresh || !g_sb.written, &told_sb);
        g_mh.sleep_ms(500);
    }
    g_poll_running = 0;
    return 0;
}

/* ---------------- start / stop ---------------- */
void meta_start(const CplMetaHmiHost* host) {
    if (!host || (g_mh_on && !g_mh_stop)) return;
    /* Started again after a stop (plugin created again): the last poll thread ends within one round. */
    for (int i = 0; i < 4 && g_poll_running && host->sleep_ms; ++i) host->sleep_ms(500);
    if (g_poll_running) { if (host->log) host->log("meta: the last poll thread is still running: not started again"); return; }
    g_mh_on = 0; g_mb = 0;
    g_mh = *host;
    str_set(&g_empty, 0, 0);
    if (!g_mh.profile) { mlog("meta: no HmiMain profile: status bar off"); return; }
    for (unsigned i = 0; i < g_meta_nbuilds; ++i)
        if (is_version(g_mh.profile, g_meta_builds[i].version)) g_mb = &g_meta_builds[i];
    if (!g_mb) { mlog2("meta: this CIC version is not supported (no addresses): status bar off; profile ", g_mh.profile); return; }
    if (!g_mh.xlat || !g_mh.spawn || !g_mh.sleep_ms) { mlog("meta: host incomplete: off"); return; }
    int sb_ok = bytes_are(g_mb->sb_get, g_mb->sig_sb_get ? g_mb->sig_sb_get : kSigSbGet) &&
                bytes_are(g_mb->cur_source, g_mb->sig_cur_source ? g_mb->sig_cur_source : kSigCurSource) &&
                bytes_are(g_mb->sb_set, g_mb->sig_sb_set ? g_mb->sig_sb_set : g_mb->sb_args == 4 ? kSigSbSet4 : kSigSbSet3);
    if (!sb_ok) { mlog2("meta: status bar functions differ from the table: status bar off; build ", g_mb->version); }
    if (g_mh.hmi_pu && !exec_is(g_mh.hmi_pu, g_mh.hmi_exec_off)) { mlog("meta: HMI executor not where the plugin found it: status bar off"); g_mh.hmi_pu = 0; }
    g_sb_on = sb_ok && g_mh.hmi_pu;
    if (!g_sb_on) return;
    mlog2("meta: on for ", g_mb->version);
    g_mh_stop = 0; g_mh_on = 1;
    if (g_mh.spawn(&meta_poll) != 0) { mlog("meta: poll thread not started: off"); g_mh_on = 0; }
}
void meta_stop() {
    if (!g_mh_on) return;
    g_mh_stop = 1;
    if (g_sb_on && g_sb.written && !g_job_sb.pending) { want_fill(&g_job_sb.want, 0, 0, 0, 0); g_job_sb.pending = 1; sb_job(&g_job_sb, 0, 0); }
    mlog("meta: stopped");
}

}  /* namespace cpl_meta_hmi_impl */

/* ---------------- text ---------------- */
unsigned cpl_meta_utf16(const char* s, unsigned short* out, unsigned cap) {
    unsigned n = 0;
    const unsigned char* p = (const unsigned char*)(s ? s : "");
    while (*p && n + 1 < cap) {
        unsigned c = *p, need = 0, cp = 0;
        if (c < 0x80) { cp = c; need = 0; }
        else if ((c & 0xe0) == 0xc0) { cp = c & 0x1f; need = 1; }
        else if ((c & 0xf0) == 0xe0) { cp = c & 0x0f; need = 2; }
        else if ((c & 0xf8) == 0xf0) { cp = c & 0x07; need = 3; }
        else { out[n++] = '?'; ++p; continue; }
        ++p;
        unsigned k = 0;
        for (; k < need && (*p & 0xc0) == 0x80; ++k, ++p) cp = (cp << 6) | (*p & 0x3f);
        if (k < need || cp > 0xffff || (cp >= 0xd800 && cp <= 0xdfff)) cp = '?';
        out[n++] = (unsigned short)cp;
    }
    out[n] = 0;
    return n;
}

/* ---------------- start / stop ---------------- */
void cpl_meta_hmi_start(const CplMetaHmiHost* host) { cpl_meta_hmi_impl::meta_start(host); }
void cpl_meta_hmi_stop(void) { cpl_meta_hmi_impl::meta_stop(); }
