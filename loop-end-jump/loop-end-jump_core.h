// loop-end-jump_core.h: the gesture and the jump, with no word of the unit in it. loop-end-jump.cpp hands it the unit
// (the Io below: TE's words and two of TE's functions).
//
// The gesture: hold STOP, press SHIFT (any time while STOP is held). The mirror of TE's hold-SHIFT + press-STOP (which
// steps the tape grid). TE uses the "hold STOP + arrow" family natively (STOP + <<: tape start, STOP + >>: tape end),
// but has no meaning for "hold STOP + SHIFT", so the gesture is free. We take the plain STOP down ourselves, emulate
// what TE's STOP would have done (a rolling tape stops, an idle tape seeks to the loop's in — all through TE's own
// STOP function), then track STOP's hold between its down and its up. Any SHIFT down during that hold raises `asked`
// and the frame function makes the jump to the loop's out. At STOP's up we do what TE's own STOP up handler does
// (record state 1 -> 0). TE's own STOP + arrow seeks continue to work because TE's arrow handler reads the keyboard
// controller's live bitmap, not our dispatched events.
//
//   SHIFT + STOP (shift held, then stop) is left to TE unchanged (grid-step on tape screen).
//   With REC held (record state 2, or 4: REC down while the tape plays) STOP is TE's affair and we don't take it.
//
// Where to: the loop's out, the loop on or off, as TE's own double STOP goes to the loop's in on or off. A loop of no
// length (in == out, TE's "no loop") or a turned one: the end of the last clip; a tape with no clip: nowhere.
#ifndef LOOP_END_JUMP_CORE_H
#define LOOP_END_JUMP_CORE_H
typedef unsigned int le_u32;
enum { LE_KEY_STOP = 35, LE_KEY_SHIFT = 38, LE_TRIES = 120, LE_MAX_POS = 0xf23fa0 };
// TE's record state: 0 idle, 1 stopping, 2 REC held, 3 6 recording, 4 recording with REC down
// while the tape played, 5 armed, 7 8 playing
static inline int le_rec_held(le_u32 rec) { return rec == 2u || rec == 4u; }
static inline int le_rolling(le_u32 rec) { return rec >= 3u && rec <= 8u && rec != 4u; }

struct LeState {
    // the key thread's
    volatile le_u32 stop_held;                   // 1 between STOP's down and its up (STOP we took)
    volatile le_u32 asked;                       // jumps asked for (the frame compares it with `done`)
    volatile le_u32 stops;                       // TE's STOP calls made from the down
    // the display thread's
    le_u32 done, tries;
    le_u32 jumps, gave_up, nowhere;
};

// The up of a down we took (the base hands it to us and to nobody else): what TE's handler of STOP's up does.
template <class Io> static void le_up(LeState& s, Io& io, le_u32 key) {
    if (key == (le_u32)LE_KEY_STOP) {
        if (io.rec() == 1u) io.set_rec(0u);                                           // what TE's STOP up does
        s.stop_held = 0;
    }
}

// A key or a knob event, on the thread that handles keys. Answers 1 when we consume the event (TE doesn't see it).
template <class Io> static int le_event(LeState& s, Io& io, int is_key_down, int with_shift, le_u32 key) {
    if (!is_key_down) return 0;                                                       // ups go through le_up, turns ignored
    // Plain STOP down (no shift held): we take it, emulate TE's own STOP, and arm the hold watch.
    if (key == (le_u32)LE_KEY_STOP && !with_shift) {
        if (le_rec_held(io.rec())) return 0;                                          // REC held: TE's affair
        s.stops = s.stops + 1u;
        io.te_stop();                                                                 // rolling: stops. idle: seeks to the loop's in.
        s.stop_held = 1;
        return 1;                                                                     // consumed: TE doesn't see this STOP
    }
    // Plain SHIFT down while our STOP is held: raise the jump, let TE see the SHIFT (so its shift-held state stays
    // consistent for anything else).
    if (key == (le_u32)LE_KEY_SHIFT && !with_shift && s.stop_held && !le_rec_held(io.rec())) {
        s.asked = s.asked + 1u;
        return 0;
    }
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
    // Force TE's "stopping" (1) → "idle" (0), what TE's own STOP up handler does. Our STOP is still physically down
    // (the user is holding it), so TE's own up has not yet run; without this the jump would wait until the release.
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
