// SPDX-License-Identifier: GPL-3.0
// Compile via test_voice_retry.py, which supplies the production code excerpts.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "cpl_paths.h"
#include "cpl_messages.h"
#include "../src/plugin/svs_language.h"

namespace audio {
enum { VQ_OUT_SDS = 0, INPUT_IDLE_MS = 150, WAIT_MAX_MS = 10000, BUSY_HOLD_MS = 500 };
struct vq_out { int index, busy; };
struct voice_stream {
    voice_stream *next;
    uint64_t last_enq_us, last_sound_us;
    unsigned count, expired;
    int out, closed, prompt, alert, telephony;
};
static struct {
    int started, mic_open, mic_telephony;
    vq_out out[1];
    voice_stream *streams;
} g_v;

static void ring_drop(voice_stream *s, unsigned n) { s->count -= n; }
#include "audio.inc"

static void check_queue(bool mic, bool call, bool connected, bool prompt, bool alert, bool drop) {
    voice_stream s = {};
    s.closed = 1;
    s.prompt = prompt;
    s.alert = alert;
    s.count = 80;
    s.last_enq_us = 1000;
    g_v.mic_open = mic;
    g_v.mic_telephony = call;
    g_v.streams = &s;
    voice_stream *dead = 0;
    survey result;
    survey_locked(g_v.out, 2000, connected, &result, &dead);
    assert(dead == (drop ? &s : 0));
    assert(s.expired == (drop ? 80u : 0u));
    assert(result.avail == (drop ? 0u : 80u));
    g_v.streams = 0;
}
} // namespace audio

enum { AUTO_IDLE, AUTO_PLAYING, AUTO_STARTING, AUTO_STOPPING, CONN_ENT = 0x80, CM_REMOVE, CM_BUILD };
static struct { int phase; } g_auto_player;
static struct {
    int ready, audio_later, stopping;
    bool pending() { return false; }
} g_iba;
static int g_iba_checked = 1, g_iba_suspended, g_iba_tid, g_ent_seen, g_ent_other;
static long g_ent_gone_ms, clock_ms;
static unsigned serial, requests, releases;
static int connected, listed;
static long mono_ms() { return clock_ms; }
static int iba_handle() { return ++serial; }
static int iba_before(const char *) { return 1; }
static void iba_check(void *) {}
static void *iba_cm(int) { return 0; }
static int request(void *, unsigned short, unsigned short conn) {
    assert(conn == 0x31);
    ++requests;
    return 1;
}
static int release(void *, unsigned short, unsigned short conn) {
    assert(conn == 0x31);
    ++releases;
    return 1;
}
// Intercept both BMW proxy entry points. No HMI address is called on the host.
typedef int (*ConnectionFn)(void *, unsigned short, unsigned short);
static ConnectionFn iba_a(unsigned long addr) {
    assert(addr == 0x08b9d308UL || addr == 0x08b9d460UL);
    return addr == 0x08b9d308UL ? request : release;
}
static int hsct_has(const unsigned short *, int, int, unsigned *state) { *state = 0; return listed; }
static void voice_hsct_report(const char *, int) {}
static void g_cp_voice_conn(int on) { connected = on; }
static int g_cp_voice_wanted() { return audio::cicplay_voice_wanted(); }
static int voice_lib() { return 1; }
static int session_active, g_bye;
static int voice_session() { return session_active; }
static int media_held() { return 0; }
static int ent_listed() { return 1; }
static int ent_other_listed() { return 0; }
static void clog(const char *) {}
static void clog_val(const char *, int) {}
static void clog_media(const char *, int) {}
static int prompt_in_flight() { return 0; }
#include "state.inc"

// Keep the real SvsCar idle and demand checks, replacing only BMW data access.
struct SvsBuild {};
static SvsBuild build;
static SvsLanguage g_svs;
static SvsSnap speech;
static unsigned language_writes, language_request;
static bool asian_profile;
static const SvsBuild *svs_build() { return asian_profile ? &build : 0; }
static int hsct_has(const unsigned short *, int, int) { return 0; }
static int voice_ptt_wanted(long);
struct SvsCar {
    const SvsBuild *b;
    long now;
    #include "car.inc"
    int read(SvsSnap& value) { value = speech; return SVS_READ_OK; }
    int set(const SvsSnap&, unsigned language) {
        assert(g_v.st == V_IDLE && !connected);
        ++language_writes;
        language_request = language;
        return 1;
    }
    void log(const char *) {}
    void log(const char *, int) {}
};
#define pthread_self() g_iba_tid
#include "voice.inc"
#undef pthread_self

static void reset(bool mic) {
    memset(&g_v, 0, sizeof(g_v));
    memset(&audio::g_v, 0, sizeof(audio::g_v));
    session_active = 1;
    g_bye = 0;
    asian_profile = false;
    g_svs.reset();
    audio::g_v.started = 1;
    audio::g_v.mic_open = mic;
    audio::g_v.out[0].busy = !mic;
    requests = releases = connected = listed = g_ent_gone_ms = 0;
    g_auto_player.phase = AUTO_PLAYING;
    g_iba.ready = 1;
}
static void tick(long ms) {
    clock_ms = ms;
    svs_tick(ms);
    voice_tick(0, ms);
}
static void reject_three(bool mic) {
    reset(mic);
    for (unsigned i = 0; i < 3; ++i) {
        long now = 1000 + 3000*i;
        if (i) { tick(now-1); assert(requests == i); }
        tick(now);
        assert(requests == i+1 && g_v.st == V_REQ);
        assert(voice_result(0, g_v.handle, 0));
    }
}

static void language_then_voice() {
    reset(true);
    asian_profile = true;
    speech = SvsSnap();
    speech.sam = 1;
    speech.csvs = 2;
    speech.menu = 11;
    speech.count = 1;
    speech.offered = 1;
    language_writes = 0;
    tick(1000);
    assert(language_writes == 1 && language_request == SVS_LANG_EN_US);
    tick(1300);
    assert(requests == 0 && g_v.st == V_IDLE);
    speech.cur = speech.data = language_request;
    for (unsigned i = 0; i < 3; ++i) {
        tick(1500 + 3000*i);
        assert(requests == i+1 && g_v.st == V_REQ);
        assert(voice_result(0, g_v.handle, 0));
    }
    tick(12499); assert(requests == 3);
    tick(12500); assert(requests == 4 && voice_result(0, g_v.handle, 1));
    assert(connected && g_svs.owned && language_writes == 1);
    audio::g_v.mic_open = session_active = 0;
    tick(12600);
    assert(g_v.st == V_REL && !connected && releases == 1 && language_writes == 1);
    assert(voice_result(1, g_v.handle, 1) && svs_needs_tick());
    tick(12700);
    assert(language_writes == 2 && language_request == SVS_LANG_NONE);
    speech.cur = speech.data = language_request;
    tick(12800);
    assert(!g_svs.owned && !svs_needs_tick() && speech.menu == 11);
}

int main() {
    language_then_voice();
    reject_three(true);
    tick(11999); assert(requests == 3);
    tick(12000); assert(requests == 4);
    assert(voice_result(0, g_v.handle, 0));
    tick(16999); assert(requests == 4);
    tick(17000); assert(requests == 5);
    assert(voice_result(0, g_v.handle, 1));
    assert(connected && g_v.st == V_ON && !g_v.tries);

    reject_three(false);
    tick(50000); assert(requests == 3);
    audio::g_v.mic_open = 1;
    tick(50001); assert(requests == 4);

    reject_three(true);
    g_ent_gone_ms = 9000;
    tick(12000); assert(requests == 3);
    g_ent_gone_ms = 0;
    tick(12001); assert(requests == 4);

    reset(true);
    for (unsigned i = 0; i < 3; ++i) {
        long t = 1000 + i*8001;
        tick(t); assert(requests == i+1);
        tick(t+5000); assert(g_v.st == V_REQ);
        tick(t+5001); assert(releases == i+1);
    }
    tick(50000); assert(requests == 3 && g_v.given_up);
    audio::g_v.mic_open = 0;
    assert(voice_needs_tick());
    tick(50001); assert(!voice_needs_tick());
    audio::g_v.mic_open = 1;
    tick(50002); assert(requests == 4 && !g_v.given_up);

    // A timed-out request from the previous episode must not block the next.
    reset(true);
    tick(1000);
    audio::g_v.mic_open = 0;
    tick(6001); assert(!g_v.tries && !g_v.retry_at);
    audio::g_v.mic_open = 1;
    tick(6002); assert(requests == 2);
    listed = 1;
    tick(11003); assert(connected && releases == 1);

    audio::check_queue(true, false, true, false, true, true);   // stale ring
    audio::check_queue(true, true, false, false, false, true);  // closed speech
    audio::check_queue(true, true, false, true, false, false);  // navigation
    audio::check_queue(false, false, false, false, true, false);
    puts("SVS to CIC microphone handoff, retry, timeout, episode reset and stale audio checks passed");
}
