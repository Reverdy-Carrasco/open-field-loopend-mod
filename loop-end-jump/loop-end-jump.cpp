// loop-end jump: hold STOP, press SHIFT — the tape's head goes to the loop's END. The mirror of TE's own
// hold-SHIFT + press-STOP (which steps the grid). We take the plain STOP down, emulate TE's own STOP
// (rolling tape stops, idle tape seeks to the loop's in — through TE's own STOP function), then track
// STOP's hold state ourselves. Any SHIFT down during that hold raises the jump to the loop's out. At
// STOP's up we do what TE's own STOP up handler does. TE's hold-STOP + arrow seeks keep working because
// TE's arrow handler reads the keyboard controller's live bitmap, not our dispatched events. Level 6,
// one toggleable option `stop+shift` (default on) under PACKS (shift + COM, T1); when off, the pack does
// nothing and STOP passes to TE normally.
// No page, no picture, no place of the firmware: a card with a frame and an input function. The gesture and
// its rules: loop-end-jump_core.h. What it uses of OS 1.7.3+0, all read in the original author's own copy of
// the firmware:
//   0x8c0cd9e8(0)   TE's STOP function, as the global controller's handler of key 35 calls it (R0 = 0, answers
//                   nothing): a playing or recording tape stops, an armed one is disarmed; on an idle tape it puts the
//                   head at the loop's in.
//   0x8f01ff94(pos) TE's set-position, the one TE's double STOP makes.
//   0x848ce528      TE's record state (word): 0 idle, 1 stopping, 2 REC held, 3 6 recording, 4 recording with REC
//                   down while the tape played, 5 armed, 7 8 playing.
//   0x11905a04      the transport (word): 0 standing.
//   0x84c62220 / 0x84c62224   the loop's in and out, samples.   0x11905a4d the loop on (byte).
//   0x11905a18      the head, samples << 6.
//   [0x8401ebe4]    TE's clip store: 512 records of 28 bytes (+0x18 a clip's stop), which exist: bits at +0x3800.
#include "build_r6e_card.h"
#include "loop-end-jump_core.h"
typedef unsigned int u32;
extern "C" const Op1fCard op1f_card_loop_end_jump OP1F_NAMED("op1f_card_loop_end_jump");
static const char LOG_FILE[] = "op1f/loop-end-jump.cpp";
struct Unit {
    static inline u32 w(u32 a) { return *(volatile u32*)a; }
    u32 rec() { return w(0x848ce528u); }
    void set_rec(u32 v) { *(volatile u32*)0x848ce528u = v; }
    u32 transport() { return w(0x11905a04u); }
    int loop_in() { return (int)w(0x84c62220u); }
    int loop_out() { return (int)w(0x84c62224u); }
    void te_stop() { ((void (*)(int))0x8c0cd9e8u)(0); }
    void set_position(int p) { ((void (*)(int))0x8f01ff94u)(p); }
    int clips_end() {                                   // the latest stop of TE's clips (tracks 1-4), -1 none
        const unsigned char* inst = *(const unsigned char* volatile*)0x8401ebe4u;
        if (!inst) return -1;
        const volatile unsigned short* has = (const volatile unsigned short*)(inst + 0x3800);
        int end = -1;
        for (int i = 0; i < 512; ++i) {
            if (!((has[i >> 4] >> (i & 15)) & 1u)) continue;
            const int stop = *(const volatile int*)(inst + i * 28 + 0x18);
            if (stop > end && stop <= (int)LE_MAX_POS) end = stop;
        }
        return end;
    }
};
static LeState st;
static Unit unit;

// Reads the single toggle option `stop+shift` (index 0). Returns 1 (on) by default: a negative error from the
// base (ask ignored, out-of-range, before the settings file is read on the first frame) keeps the gesture live.
static inline int gesture_on() {
    const int p = op1f_option(&op1f_card_loop_end_jump, 0);
    return p < 0 ? 1 : p;
}

extern "C" int loop_end_jump_input(const Op1fInput* e) OP1F_NAMED("loop_end_jump_input");
extern "C" int loop_end_jump_input(const Op1fInput* e) {
    if (!e || e->bytes < 36u) return 0;
    // If the toggle is OFF and no STOP is currently held by us, do nothing. If a STOP IS held by us, still route
    // its up through le_up so we clear stop_held and the record state cleanly — otherwise TE never sees that up
    // and record state can stay at "stopping".
    if (!gesture_on() && !st.stop_held) return 0;
    if (e->what == (u32)OP1F_UP) { le_up(st, unit, e->key); return 0; }
    if (e->what == (u32)OP1F_TURN) return 0;
    if (!gesture_on()) return 0;                     // toggle OFF: block new STOP downs and SHIFT triggers
    const int down = e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT;
    const int with_shift = e->what == (u32)OP1F_DOWN_SHIFT;
    return le_event(st, unit, down, with_shift, e->key);
}

extern "C" void loop_end_jump_frame(const Op1fFrame* f) OP1F_NAMED("loop_end_jump_frame");
extern "C" void loop_end_jump_frame(const Op1fFrame* f) {
    static u32 said;
    if (!f) return;
    if (!said) { said = 1; op1f_log(3, LOG_FILE, 1, "loop-end jump 5: hold STOP + press SHIFT puts the head at the loop's end (toggle: PACKS > loop-end jump > stop+shift)"); }
    if (st.asked == st.done) return;
    const int before = (int)(Unit::w(0x11905a18u) >> 6);
    const u32 waited = st.tries;
    int to = 0;
    const int r = le_frame(st, unit, &to);
    if (r == 1) op1f_log(3, LOG_FILE, 2, "loop-end jump: the head %d -> %d (the loop %d .. %d, %s; %u frame(s) waited; %u STOP(s) taken, %u jump(s) so far)",
                         before, to, unit.loop_in(), unit.loop_out(), *(volatile unsigned char*)0x11905a4du ? "on" : "off", waited, st.stops, st.jumps);
    else if (r == 2) op1f_log(2, LOG_FILE, 3, "loop-end jump: the tape did not come to a stand in %u frames (record state %u, transport %u): no jump", (u32)LE_TRIES, unit.rec(), unit.transport());
    else if (r == 3) op1f_log(3, LOG_FILE, 4, "loop-end jump: no loop (%d .. %d) and no clip on the tape: the head stays at %d", unit.loop_in(), unit.loop_out(), before);
}
