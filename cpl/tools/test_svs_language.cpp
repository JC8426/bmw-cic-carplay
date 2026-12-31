// SPDX-License-Identifier: GPL-3.0
// Host test of the actual session policy, with a simulated CIC speech backend.
// The adapter's Asian firmware/profile checks are outside this policy.
#include <assert.h>
#include <stdio.h>
#include "../src/plugin/svs_language.h"

struct Car {
    SvsLanguage policy;
    SvsSnap state;
    int connected, disconnecting, want, free_audio, availability, accepted;
    unsigned requests, last;

    Car() : policy(), state(), connected(1), disconnecting(0), want(0),
            free_audio(1), availability(SVS_READ_OK), accepted(1), requests(0), last(0) {
        state.sam = 1;
        state.csvs = 2;
        // Simulate a Chinese menu with no corresponding speech language.
        state.menu = 11;
        state.count = 1;
        state.offered = 1;
    }
    int session() const { return connected; }
    int bye() const { return disconnecting; }
    int wanted() const { return want; }
    int idle() const { return free_audio; }
    void log(const char*) {}
    void log(const char*, int) {}
    int read(SvsSnap& out) const { out = state; return availability; }
    int set(const SvsSnap& s, unsigned value) {
        assert(availability == SVS_READ_OK && free_audio == 1 && !svs_dialog_runs(s.dialog));
        assert(s.sam == state.sam && s.csvs == state.csvs && s.menu == state.menu);
        if (value == SVS_LANG_EN_US)
            assert(connected && !disconnecting && s.offered && !s.cur && !s.data);
        else
            assert(value == SVS_LANG_NONE && !connected && s.cur == SVS_LANG_EN_US);
        ++requests;
        last = value;
        return accepted;
    }
    int step(long now) {
        policy.tick(*this, now);
        return policy.hold(*this, now);
    }
    void confirm(unsigned value) { state.cur = state.data = value; }
    void activate() {
        step(0);
        assert(requests == 1 && last == SVS_LANG_EN_US);
        confirm(last);
        step(10);
        assert(policy.owned && !policy.needs_tick(1, 0));
    }
};

static void restore_after_session() {
    Car c;
    c.activate();
    c.disconnecting = 1;
    c.step(20);
    assert(c.requests == 1);
    c.connected = 0;
    c.free_audio = -1; // A call can outlive the CarPlay session.
    c.step(30);
    c.step(30 + SVS_RESTORE_MS);
    c.free_audio = 1;
    c.state.dialog = 1;
    c.step(40 + SVS_RESTORE_MS);
    assert(c.requests == 1);
    c.state.dialog = 0;
    c.step(50 + SVS_RESTORE_MS);
    assert(c.requests == 2 && c.last == SVS_LANG_NONE);
    c.confirm(c.last);
    c.step(60 + SVS_RESTORE_MS);
    assert(!c.policy.owned && !c.policy.needs_tick(0, 0));
}

static void restore_timeout_and_reconnect() {
    Car c;
    c.activate();
    c.connected = 0;
    for (int ms = 0; ms <= SVS_RESTORE_MS; ms += 1000) c.step(100 + ms);
    assert(c.policy.st == SvsLanguage::KEPT && !c.policy.needs_tick(0, 0));
    assert(c.requests == 1 + SVS_RESTORE_MS / SVS_CONFIRM_MS);
    c.connected = 1;
    c.step(100 + SVS_RESTORE_MS + SVS_CONFIRM_MS);
    assert(c.policy.st == SvsLanguage::FINE && c.policy.owned);
    c.connected = 0;
    c.step(200 + SVS_RESTORE_MS + SVS_CONFIRM_MS);
    assert(c.last == SVS_LANG_NONE && c.requests == 2 + SVS_RESTORE_MS / SVS_CONFIRM_MS);
}

static void no_override() {
    for (int i = 0; i < 6; ++i) {
        Car c;
        if (i == 0) c.confirm(SVS_LANG_EN_US);
        if (i == 1) c.confirm(2);
        if (i == 2) c.state.offered = 0;
        if (i == 3) c.availability = SVS_READ_NEVER;
        if (i == 4) c.state.menu = 0;
        if (i == 5) c.state.count = 0;
        c.step(0);
        c.want = 1;
        assert(!c.step(SVS_LOOK_MAX_MS));
        c.connected = 0;
        c.step(SVS_LOOK_MAX_MS + 1);
        assert(!c.requests);
    }
    // Never restore a setting now owned by another user, language or speech object.
    for (int i = 0; i < 3; ++i) {
        Car c;
        c.activate();
        if (i == 0) ++c.state.menu;
        if (i == 1) ++c.state.csvs;
        if (i == 2) c.confirm(2);
        c.connected = 0;
        c.step(20);
        assert(c.requests == 1 && !c.policy.owned && !c.policy.needs_tick(0, 0));
    }
}

static void busy_or_starting() {
    Car c;
    c.free_audio = 0;
    c.step(0);
    c.free_audio = -1;
    c.want = 1;
    assert(!c.step(10)); // Never delay a call.
    c.free_audio = 1;
    c.want = 0;
    const unsigned dialogs[] = {1, 2, 5, 6};
    for (unsigned i = 0; i < sizeof dialogs / sizeof dialogs[0]; ++i) {
        c.state.dialog = dialogs[i];
        c.step(20 + i);
    }
    assert(c.requests == 0);
    c.state.dialog = 0;
    c.step(40);
    assert(c.requests == 1);

    Car boot;
    boot.state.target = 2;
    boot.step(0);
    boot.step(SVS_SETTLE_MS - SVS_LOOK_MS);
    assert(!boot.requests);
    boot.confirm(2);
    boot.step(SVS_SETTLE_MS);
    assert(!boot.requests && !boot.policy.owned);
}

static void retry_and_hold() {
    Car c;
    c.want = 1;
    assert(c.step(0));
    assert(c.step(SVS_HOLD_MS - 1));
    assert(c.requests == 1);
    assert(!c.step(SVS_HOLD_MS));
    assert(c.requests == 2);
    for (int i = 2; i <= SVS_ASKS; ++i)
        assert(!c.step(i * SVS_CONFIRM_MS));
    assert(c.requests == SVS_ASKS && c.policy.st == SvsLanguage::STUCK);
    c.want = 0;
    c.step(SVS_ASKS * SVS_CONFIRM_MS + 1);
    c.want = 1;
    assert(c.step(SVS_ASKS * SVS_CONFIRM_MS + 2));
    assert(c.requests == SVS_ASKS + 1);

    Car rejected;
    rejected.accepted = 0;
    rejected.step(0);
    rejected.step(SVS_RETRY_MS - 1);
    assert(rejected.requests == 1 && !rejected.policy.owned);
    rejected.step(SVS_RETRY_MS);
    assert(rejected.requests == 2 && !rejected.policy.owned);

    Car late;
    late.step(0);
    late.connected = 0;
    late.step(20);
    assert(late.policy.needs_tick(0, 0));
    late.confirm(SVS_LANG_EN_US);
    late.step(40);
    assert(late.requests == 2 && late.last == SVS_LANG_NONE);
}

int main() {
    restore_after_session();
    restore_timeout_and_reconnect();
    no_override();
    busy_or_starting();
    retry_and_hold();
    puts("SVS language: activation, busy audio, timeouts, ownership and restore OK");
}
