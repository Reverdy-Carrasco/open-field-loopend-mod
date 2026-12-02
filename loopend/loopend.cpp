// loopend: shift + STOP twice puts the tape's head at the loop's END, the mirror of TE's own double STOP (STOP on a
// stopped tape puts it at the loop's start). No page, no picture, no place of the firmware: a card with a frame and
// an input function. The gesture and its rules: loopend_core.h. What it uses of OS 1.7.3+0, all read in the author's
// own copy of the firmware:
//   0x8c0cd9e8(0)   TE's STOP function, as the global controller's handler of key 35 calls it (R0 = 0, answers
//                   nothing): a playing or recording tape stops, an armed one is disarmed; on an idle tape it puts the
//                   head at the loop's in. Called here only for a rolling or armed tape, from the input function: the
//                   thread and the moment at which TE's own handler would have run for a plain STOP.
//   0x8f01ff94(pos) TE's set-position, the one TE's double STOP makes (and its scrub; markers jumps with it on the
//                   display thread): 0 .. 0xf23fa0 samples; clears the loop's armed byte; on a standing transport
//                   clears the reader first. Called from the frame function, the tape idle and standing.
//   STOP's up       TE's handler of key 35's up (in the global controller's key-up function, at 0x8c0ce5d0) does one
//                   thing: a record state of 1 (stopping) becomes 0. The up of the down we took comes to us, so we
//                   do the same there.
//   0x848ce528      TE's record state (word): 0 idle, 1 stopping, 2 REC held, 3 6 recording, 4 recording with REC
//                   down while the tape played, 5 armed, 7 8 playing. TE's STOP leaves 2 and 4 as they are.
//   0x11905a04      the transport (word): 0 standing.
//   0x848ce520      the tape grid's level 0..3 (word): TE's shift + STOP on the tape screen adds 1 and masks with 3,
//                   nothing else; the first down of our gesture makes that step, the second puts the level back.
//   0x84c62220 / 0x84c62224   the loop's in and out, samples.   0x11905a4d the loop on (byte).
//   0x11905a18      the head, samples << 6.
//   [0x8401ebe4]    TE's clip store: 512 records of 28 bytes (+0x18 a clip's stop), which exist: bits at +0x3800.
#include "build_m2_card.h"
#include "loopend_core.h"
typedef unsigned int u32;
extern "C" const Op1fCard op1f_card_loopend OP1F_NAMED("op1f_card_loopend");
static const char LOG_FILE[] = "op1f/loopend.cpp";
struct Unit {
    static inline u32 w(u32 a) { return *(volatile u32*)a; }
    u32 rec() { return w(0x848ce528u); }
    void set_rec(u32 v) { *(volatile u32*)0x848ce528u = v; }
    u32 transport() { return w(0x11905a04u); }
    u32 grid() { return w(0x848ce520u); }
    void set_grid(u32 g) { *(volatile u32*)0x848ce520u = g & 3u; }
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

extern "C" int loopend_input(const Op1fInput* e) OP1F_NAMED("loopend_input");
extern "C" int loopend_input(const Op1fInput* e) {
    if (!e || e->bytes < 36u) return 0;
    if (e->what == (u32)OP1F_UP) { le_up(st, unit, e->key); return 0; }
    const int down = e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT;
    return le_event(st, unit, down, e->what == (u32)OP1F_DOWN_SHIFT, e->key, op1f_ms());
}

extern "C" void loopend_frame(const Op1fFrame* f) OP1F_NAMED("loopend_frame");
extern "C" void loopend_frame(const Op1fFrame* f) {
    static u32 said;
    if (!f) return;
    if (!said) { said = 1; op1f_log(3, LOG_FILE, 1, "loopend 1: shift + STOP twice puts the head at the loop's end"); }
    if (st.asked == st.done) return;
    const int before = (int)(Unit::w(0x11905a18u) >> 6);
    const u32 waited = st.tries;
    int to = 0;
    const int r = le_frame(st, unit, &to);
    if (r == 1) op1f_log(3, LOG_FILE, 2, "loopend: the head %d -> %d (the loop %d .. %d, %s; %u frame(s) waited; TE's STOP called %u time(s), %u jump(s) so far)",
                         before, to, unit.loop_in(), unit.loop_out(), *(volatile unsigned char*)0x11905a4du ? "on" : "off", waited, st.stops, st.jumps);
    else if (r == 2) op1f_log(2, LOG_FILE, 3, "loopend: the tape did not come to a stand in %u frames (record state %u, transport %u): no jump", (u32)LE_TRIES, unit.rec(), unit.transport());
    else if (r == 3) op1f_log(3, LOG_FILE, 4, "loopend: no loop (%d .. %d) and no clip on the tape: the head stays at %d", unit.loop_in(), unit.loop_out(), before);
}
