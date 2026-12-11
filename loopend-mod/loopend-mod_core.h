// loopend-mod_core.h: the gesture and the jump, with no word of the unit in it. loopend-mod.cpp hands it the unit (the Io
// below: TE's words and two of TE's functions) and the live "STOP key held" bit read from the base's op1f_door_keys.
//
// The gesture: hold STOP, press SHIFT. The mirror of TE's hold-SHIFT + press-STOP (which steps the tape grid). TE uses
// the "hold STOP + arrow" family natively (STOP + <<: tape start, STOP + >>: tape end), but has no meaning for
// "hold STOP + SHIFT", so the gesture is free. We implement it by reading the keyboard controller's live state through
// the base's op1f_door_keys[]: on a SHIFT down we test whether STOP is currently held in the bitmap; if yes, we raise
// `asked` so the frame function performs TE's set-position to the loop's out as soon as the transport stands and the
// record state is idle. No window, no watch state — the test is a single-word read, the same mechanism TE itself uses
// for its STOP + arrow seeks.
//
//   SHIFT + STOP (shift held then stop pressed) is left to TE unchanged (grid-step on tape screen, nothing elsewhere).
//   The STOP down itself is left to TE unchanged — we never intercept it. The SHIFT down we observe is also left to TE
//   (we don't consume it, so TE's shift-pressed state stays consistent).
//   With REC held (record state 2, or 4: REC down while the tape plays) STOP is TE's affair and we don't fire.
//
// Where to: the loop's out, the loop on or off, as TE's own double STOP goes to the loop's in on or off. A loop of no
// length (in == out, TE's "no loop") or a turned one: the end of the last clip; a tape with no clip: nowhere.
#ifndef LOOPEND_MOD_CORE_H
#define LOOPEND_MOD_CORE_H
typedef unsigned int le_u32;
enum { LE_KEY_STOP = 35, LE_KEY_SHIFT = 38, LE_TRIES = 120, LE_MAX_POS = 0xf23fa0 };
// TE's record state: 0 idle, 1 stopping, 2 REC held, 3 6 recording, 4 recording with REC down
// while the tape played, 5 armed, 7 8 playing
static inline int le_rec_held(le_u32 rec) { return rec == 2u || rec == 4u; }

struct LeState {
    // the key thread's
    volatile le_u32 asked;                       // jumps asked for (the frame compares it with `done`)
    // the display thread's
    le_u32 done, tries;
    le_u32 jumps, gave_up, nowhere;
};

// A key or a knob event, on the thread that handles keys. `stop_held`: STOP's bit in op1f_door_keys at this instant,
// read by the caller. Answers 0 always (we observe, never consume).
template <class Io> static int le_event(LeState& s, Io& io, int is_key_down, int with_shift, le_u32 key, int stop_held) {
    if (!is_key_down) return 0;                                                       // ups and turns are not ours
    if (with_shift) return 0;                                                         // SHIFT + X (not plain SHIFT) is TE's
    if (key != (le_u32)LE_KEY_SHIFT) return 0;                                        // only the SHIFT key's down matters
    if (!stop_held) return 0;                                                         // STOP must be physically held
    if (le_rec_held(io.rec())) return 0;                                              // REC held: TE's
    s.asked = s.asked + 1u;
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
