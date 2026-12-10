// loopend-mod_core.h: the gesture and the jump, with no word of the unit in it. loopend-mod.cpp hands it the unit (the Io
// below: TE's words and two of TE's functions); loopend-mod_test.cpp hands it a model of TE's transport on a computer.
//
// The gesture: STOP twice WITHOUT shift, the two downs at most LE_WINDOW_MS apart, with no other key between.
//   Shift + STOP is left to TE unchanged (grid-step on tape screen, nothing elsewhere).
//   The first down is left to TE: on a rolling tape it stops the tape (TE's own STOP), on a stopped tape it seeks to the
//   loop's in (TE's own double-STOP from idle). The second down within the window is ours:
//     - a rolling tape (playing, recording) or an armed one is stopped by TE's own STOP function, as a plain STOP does;
//       and at that down's up the record state goes from "stopping" to idle, which is all TE's own handler of STOP's
//       up does (the up of a down we took comes to us, not to TE; left out, the state stays "stopping": a first
//       build waited 108 frames for it, until the next plain STOP);
//     - the frame function then puts the head at the loop's out with TE's set-position, once TE's record state is
//       idle and the transport stands. It asks at most LE_TRIES frames, then gives up and says so.
//   With REC held (record state 2, or 4: REC down while the tape plays) nothing is ours: TE's own STOP function
//   neither stops nor seeks there, so both downs go to TE.
// Where to: the loop's out, the loop on or off, as TE's own double STOP goes to the loop's in on or off. A loop of no
// length (in == out, TE's "no loop") or a turned one: the end of the last clip; a tape with no clip: nowhere.
// The timing window is 300 ms (shorter than the 400 ms of atticusmas's loopend) so a user tapping STOP twice slowly on
// a stopped tape still gets TE's seek to the loop's in; only a quick tap (<= 300 ms) triggers our seek to the out.
#ifndef LOOPEND_MOD_CORE_H
#define LOOPEND_MOD_CORE_H
typedef unsigned int le_u32;
enum { LE_KEY_STOP = 35, LE_KEY_SHIFT = 38, LE_WINDOW_MS = 300, LE_TRIES = 120, LE_MAX_POS = 0xf23fa0 };
// TE's record state: 0 idle, 1 stopping, 2 REC held, 3 6 recording, 4 recording with REC down
// while the tape played, 5 armed, 7 8 playing
static inline int le_rec_held(le_u32 rec) { return rec == 2u || rec == 4u; }
static inline int le_rolling(le_u32 rec) { return rec >= 3u && rec <= 8u && rec != 4u; }

struct LeState {
    // the key thread's
    volatile le_u32 tap, tap_ms;                 // a first down seen, its time
    volatile le_u32 asked;                       // jumps asked for (the frame compares it with `done`)
    volatile le_u32 stops;                       // TE's STOP called
    // the display thread's
    le_u32 done, tries;
    le_u32 jumps, gave_up, nowhere;
};

// A key or a knob event, on the thread that handles keys. `with_shift`: a key down with shift held. Answers 1 when the
// event is ours (TE does not see it).
// The up of a down we took (the base hands it to us and to nobody else): what TE's handler of STOP's up does.
template <class Io> static void le_up(LeState&, Io& io, le_u32 key) {
    if (key == (le_u32)LE_KEY_STOP && io.rec() == 1u) io.set_rec(0u);
}
template <class Io> static int le_event(LeState& s, Io& io, int is_key_down, int with_shift, le_u32 key, le_u32 now_ms) {
    if (!is_key_down) { if (key != (le_u32)LE_KEY_SHIFT) s.tap = 0; return 0; }      // a turn between the two: not a double
    if (key == (le_u32)LE_KEY_SHIFT) return 0;
    if (key != (le_u32)LE_KEY_STOP || with_shift) { s.tap = 0; return 0; }           // shift held: TE's grid-step
    const le_u32 rec = io.rec();
    if (le_rec_held(rec)) { s.tap = 0; return 0; }                                    // REC held: TE's
    if (s.tap && now_ms - s.tap_ms <= (le_u32)LE_WINDOW_MS) {
        s.tap = 0;
        if (le_rolling(rec)) { s.stops = s.stops + 1u; io.te_stop(); }
        s.asked = s.asked + 1u;
        return 1;
    }
    s.tap = 1; s.tap_ms = now_ms;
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
