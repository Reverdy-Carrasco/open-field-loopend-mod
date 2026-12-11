// loopend-mod_core.h: the gesture and the jump, with no word of the unit in it. loopend-mod.cpp hands it the unit (the Io
// below: TE's words and two of TE's functions).
//
// The gesture: hold STOP, press SHIFT. The mirror of TE's hold-SHIFT + press-STOP (which steps the tape grid). TE uses
// the "hold STOP + arrow" family natively (STOP + <<: tape start, STOP + >>: tape end), but has no meaning for
// "hold STOP + SHIFT", so the gesture is free. Ideally we would read the keyboard controller's live state, but TE's
// bitmap of pressed keys is a firmware-internal symbol not exposed to third-party packs. So we approximate "STOP held"
// by an observer-only window: on a plain STOP down we arm, and on a SHIFT down within LE_WINDOW_MS (= 200 ms) we fire.
// At that timing scale, releasing STOP and pressing SHIFT in 200 ms by accident is not physically reachable, so a short
// observer window is operationally equivalent to tracking STOP's hold state and much simpler — no interception, no TE
// emulation, no dependency on private base symbols.
//
//   The STOP down itself is left to TE unchanged: on a rolling tape TE stops it, on a stopped tape TE seeks to the
//   loop's in. We only observe it and arm. The SHIFT down is also left to TE unchanged (we don't consume it, so TE's
//   shift-pressed state stays consistent). What we do is raise `asked`, so the frame function performs TE's
//   set-position to the loop's out as soon as the transport stands and the record state is idle.
//
//   SHIFT + STOP (shift held, then stop) stays TE's unchanged (grid-step on tape screen).
//   With REC held (record state 2, or 4: REC down while the tape plays) STOP is TE's affair and we don't arm.
//   Any key between STOP and SHIFT other than SHIFT itself cancels the watch.
//
// Where to: the loop's out, the loop on or off, as TE's own double STOP goes to the loop's in on or off. A loop of no
// length (in == out, TE's "no loop") or a turned one: the end of the last clip; a tape with no clip: nowhere.
// On a stopped tape, TE's STOP seeks the head to the loop's in at the STOP press; our SHIFT-triggered jump then goes
// to the out. A brief visible flash through the in is possible.
#ifndef LOOPEND_MOD_CORE_H
#define LOOPEND_MOD_CORE_H
typedef unsigned int le_u32;
enum { LE_KEY_STOP = 35, LE_KEY_SHIFT = 38, LE_WINDOW_MS = 200, LE_TRIES = 120, LE_MAX_POS = 0xf23fa0 };
// TE's record state: 0 idle, 1 stopping, 2 REC held, 3 6 recording, 4 recording with REC down
// while the tape played, 5 armed, 7 8 playing
static inline int le_rec_held(le_u32 rec) { return rec == 2u || rec == 4u; }

struct LeState {
    // the key thread's
    volatile le_u32 armed, armed_ms;             // a plain STOP down seen, and when
    volatile le_u32 asked;                       // jumps asked for (the frame compares it with `done`)
    // the display thread's
    le_u32 done, tries;
    le_u32 jumps, gave_up, nowhere;
};

// A key or a knob event, on the thread that handles keys. Answers 0 always (we observe, never consume).
template <class Io> static int le_event(LeState& s, Io& io, int is_key_down, int with_shift, le_u32 key, le_u32 now_ms) {
    if (!is_key_down) return 0;                                                       // ups and turns are not ours
    if (with_shift) { s.armed = 0; return 0; }                                        // any down-with-shift cancels
    if (key == (le_u32)LE_KEY_SHIFT) {                                                // plain SHIFT down
        if (s.armed && now_ms - s.armed_ms <= (le_u32)LE_WINDOW_MS && !le_rec_held(io.rec())) {
            s.asked = s.asked + 1u;
        }
        s.armed = 0;
        return 0;
    }
    if (key == (le_u32)LE_KEY_STOP) {                                                 // plain STOP down: arm
        s.armed = 1;
        s.armed_ms = now_ms;
        return 0;
    }
    s.armed = 0;                                                                      // any other key cancels
    return 0;
}

// Where the jump goes: -1 nowhere.
template <class Io> static int le_target(Io& io) {
    const int in = io.loop_in(), out = io.loop_out();
    int to = out > in ? out : io.clips_end();
    if (to < 0) return -1;
    if (to > (int)LE_MAX_POS) to = (int)LE_MAX_POS;
    return to;
}

// Once a frame, on the display thread. Answers 0 nothing, 1 jumped (*to), 2 gave up, 3 nowhere to go.
template <class Io> static int le_frame(LeState& s, Io& io, int* to) {
    const le_u32 asked = s.asked;
    if (asked == s.done) return 0;
    // Force TE's "stopping" (1) → "idle" (0), what TE's own STOP up handler does. Without this, the jump
    // would wait until the user releases STOP (whose up TE sees, not us), which looks like a delayed trigger.
    // Safe: a single volatile word write, same op TE's own handler makes.
    if (io.rec() == 1u) io.set_rec(0u);
    if (io.rec() != 0u || io.transport() != 0u) {                                     // TE still stops the tape
        if (++s.tries < (le_u32)LE_TRIES) return 0;
        s.done = asked; s.tries = 0; s.gave_up++;
        return 2;
    }
    s.done = asked; s.tries = 0;
    const int t = le_target(io);
    if (t < 0) { s.nowhere++; return 3; }
    *to = t;
    io.set_position(t);
    s.jumps++;
    return 1;
}
#endif
