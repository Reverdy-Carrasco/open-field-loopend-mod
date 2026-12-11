// loopend-mod: hold STOP, press SHIFT — the tape's head goes to the loop's END. The mirror of TE's own
// hold-SHIFT + press-STOP (which steps the grid). Uses the base's op1f_door_keys[] to test STOP's live hold
// state at the instant SHIFT is pressed, the same mechanism TE itself uses for its STOP + <<, STOP + >>
// family of transport seeks. Level 6, one toggleable option `stop+shift` (default on) under PACKS
// (shift + COM, T1); when off, the pack does nothing.
// No page, no picture, no place of the firmware: a card with a frame and an input function. The gesture and
// its rules: loopend-mod_core.h. What it uses of OS 1.7.3+0, all read in the original author's own copy of
// the firmware:
//   0x8f01ff94(pos) TE's set-position, the one TE's double STOP makes (and its scrub; markers jumps with it on the
//                   display thread): 0 .. 0xf23fa0 samples; clears the loop's armed byte; on a standing transport
//                   clears the reader first. Called from the frame function, the tape idle and standing.
//   0x848ce528      TE's record state (word): 0 idle, 1 stopping, 2 REC held, 3 6 recording, 4 recording with REC
//                   down while the tape played, 5 armed, 7 8 playing.
//   0x11905a04      the transport (word): 0 standing.
//   0x84c62220 / 0x84c62224   the loop's in and out, samples.   0x11905a4d the loop on (byte).
//   0x11905a18      the head, samples << 6.
//   [0x8401ebe4]    TE's clip store: 512 records of 28 bytes (+0x18 a clip's stop), which exist: bits at +0x3800.
// And from the base: op1f_door_keys[], updated by the base's op1f_door_keymap_entry hook on every keyboard
// controller report; bit N of word KEYS_HIGH is set while key (N + 32) is physically held. STOP = key 35, so
// the bit to test is (1 << 3) of op1f_door_keys[1].
#include "build_r6e_card.h"
#include "loopend-mod_core.h"
typedef unsigned int u32;
extern "C" const Op1fCard op1f_card_loopend_mod OP1F_NAMED("op1f_card_loopend_mod");

// Imported weakly from the base. If the symbol is absent (a base too old to carry the door's key map), the
// pointer is 0 and the gesture never fires — the pack simply does nothing.
extern "C" volatile u32 op1f_door_keys[4] OP1F_NAMED("op1f_door_keys") __attribute__((weak));
enum { DOOR_KEYS_LOW = 0, DOOR_KEYS_HIGH = 1 };

static const char LOG_FILE[] = "op1f/loopend-mod.cpp";
struct Unit {
    static inline u32 w(u32 a) { return *(volatile u32*)a; }
    u32 rec() { return w(0x848ce528u); }
    u32 transport() { return w(0x11905a04u); }
    int loop_in() { return (int)w(0x84c62220u); }
    int loop_out() { return (int)w(0x84c62224u); }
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
    const int p = op1f_option(&op1f_card_loopend_mod, 0);
    return p < 0 ? 1 : p;
}

// Tests whether STOP (key 35) is physically held right now, from the base's keyboard-report copy. If the base
// symbol is absent, answers 0 so the gesture never fires.
static inline int stop_held_now() {
    if (!op1f_door_keys) return 0;
    return (op1f_door_keys[DOOR_KEYS_HIGH] & (1u << (LE_KEY_STOP - 32))) != 0u;
}

extern "C" int loopend_mod_input(const Op1fInput* e) OP1F_NAMED("loopend_mod_input");
extern "C" int loopend_mod_input(const Op1fInput* e) {
    if (!e || e->bytes < 36u) return 0;
    if (!gesture_on()) return 0;
    if (e->what == (u32)OP1F_UP || e->what == (u32)OP1F_TURN) return 0;
    const int down = e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT;
    const int with_shift = e->what == (u32)OP1F_DOWN_SHIFT;
    return le_event(st, unit, down, with_shift, e->key, stop_held_now());
}

extern "C" void loopend_mod_frame(const Op1fFrame* f) OP1F_NAMED("loopend_mod_frame");
extern "C" void loopend_mod_frame(const Op1fFrame* f) {
    static u32 said;
    if (!f) return;
    if (!said) { said = 1; op1f_log(3, LOG_FILE, 1, "loopend-mod 2: hold STOP + press SHIFT puts the head at the loop's end (toggle: PACKS > loopend > stop+shift)%s",
                                     op1f_door_keys ? "" : " — op1f_door_keys missing, gesture inert"); }
    if (st.asked == st.done) return;
    const int before = (int)(Unit::w(0x11905a18u) >> 6);
    const u32 waited = st.tries;
    int to = 0;
    const int r = le_frame(st, unit, &to);
    if (r == 1) op1f_log(3, LOG_FILE, 2, "loopend-mod: the head %d -> %d (the loop %d .. %d, %s; %u frame(s) waited; %u jump(s) so far)",
                         before, to, unit.loop_in(), unit.loop_out(), *(volatile unsigned char*)0x11905a4du ? "on" : "off", waited, st.jumps);
    else if (r == 2) op1f_log(2, LOG_FILE, 3, "loopend-mod: the tape did not come to a stand in %u frames (record state %u, transport %u): no jump", (u32)LE_TRIES, unit.rec(), unit.transport());
    else if (r == 3) op1f_log(3, LOG_FILE, 4, "loopend-mod: no loop (%d .. %d) and no clip on the tape: the head stays at %d", unit.loop_in(), unit.loop_out(), before);
}
