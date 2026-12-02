// loopend_test.cpp: the gesture and the jump on a computer, against a model of TE's transport as read in OS 1.7.3+0
// and seen in an emulator of the unit.
//   sh loopend/tests/run_tests.sh
#include <cstdio>
#include <initializer_list>
#include "loopend_core.h"
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
struct Model {                       // TE: the words, its STOP, its set-position, its shift + STOP on the tape screen
    le_u32 rec_ = 0, tr_ = 0, grid_ = 0; int in_ = 0, out_ = 0, clips_ = -1, head = 0, stops = 0, sets = 0; bool tape_screen = true, stuck = false;
    le_u32 rec() { return rec_; } void set_rec(le_u32 v) { rec_ = v; } le_u32 transport() { return tr_; } le_u32 grid() { return grid_; }
    void set_grid(le_u32 g) { grid_ = g & 3; }
    int loop_in() { return in_; } int loop_out() { return out_; } int clips_end() { return clips_; }
    void te_stop() { ++stops; if (rec_ == 0) { head = in_; ++sets; } else if (rec_ != 2 && rec_ != 4) { tr_ = 0; rec_ = stuck ? rec_ : 1; } }   // idle again only at STOP's up
    void set_position(int p) { head = p; ++sets; }
    void te_shift_stop() { if (tape_screen) grid_ = (grid_ + 1) & 3; }               // what TE does with a down we leave it
};
struct Rig { LeState s = LeState(); Model m; le_u32 ms = 1000; int to = -1, last = 0;
    int held = 0;                                                                     // a down of ours whose up is still to come
    int shift_stop(int up_after = 5) { int t = le_event(s, m, 1, 1, LE_KEY_STOP, ms); if (!t) m.te_shift_stop(); else { held = 1; if (up_after >= 0) { frames(up_after); up(); } } return t; }
    void up() { if (held) { held = 0; le_up(s, m, LE_KEY_STOP); } }
    int key(le_u32 k, int shift = 0) { return le_event(s, m, 1, shift, k, ms); }
    void frames(int n) { for (int i = 0; i < n; ++i) { int r = le_frame(s, m, &to); if (r) last = r; ms += 16; } }
};
int main() {
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 4000;                       // stopped, on the tape screen
      CHECK(r.shift_stop() == 0); CHECK(r.m.grid_ == 1); r.frames(6); CHECK(r.m.head == 4000);
      CHECK(r.shift_stop() == 1); CHECK(r.m.grid_ == 0); CHECK(r.m.stops == 0);
      r.frames(1); CHECK(r.m.head == 9000 && r.last == 1 && r.m.sets == 1); r.frames(200); CHECK(r.m.sets == 1); }
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 4000;                       // too slow: two grid steps, TE's own
      r.shift_stop(); r.frames(26); CHECK(r.shift_stop() == 0); CHECK(r.m.grid_ == 2); r.frames(5); CHECK(r.m.head == 4000);
      r.frames(40); CHECK(r.shift_stop() == 0); CHECK(r.m.grid_ == 3); }             // and the late second is a new first
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 4000; r.frames(1);           // the window's edge: 400 ms yes, 416 no
      r.shift_stop(); r.frames(25); CHECK(r.shift_stop(0) == 1);
      r.frames(3); r.shift_stop(); r.frames(26); CHECK(r.shift_stop() == 0); }
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.grid_ = 3;                          // the grid's level wraps and comes back
      r.shift_stop(); CHECK(r.m.grid_ == 0); CHECK(r.shift_stop() == 1); CHECK(r.m.grid_ == 3); }
    { Rig r; r.m.tape_screen = false; r.m.in_ = 1000; r.m.out_ = 9000; r.m.grid_ = 2;  // another screen: TE steps nothing, we touch nothing
      r.shift_stop(); CHECK(r.shift_stop() == 1); CHECK(r.m.grid_ == 2); r.frames(1); CHECK(r.m.head == 9000); }
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 4000;                       // a key between: no double
      r.shift_stop(); r.key(34, 1); CHECK(r.shift_stop() == 0); r.frames(3); CHECK(r.m.head == 4000);
      r.frames(40); r.shift_stop(); le_event(r.s, r.m, 0, 0, 2, r.ms); CHECK(r.shift_stop() == 0); }   // a turn between
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 4000;                       // shift's own down between is no key
      r.shift_stop(); r.key(LE_KEY_SHIFT); CHECK(r.shift_stop() == 1); }
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000;                                          // plain STOP is never ours
      CHECK(r.key(LE_KEY_STOP) == 0); CHECK(r.key(LE_KEY_STOP) == 0); r.frames(3); CHECK(r.m.sets == 0 && r.s.asked == 0); }
    for (le_u32 rec : { 7u, 8u, 3u, 6u, 5u }) {                                        // rolling or armed: TE's STOP, then the jump
      Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 5000; r.m.rec_ = rec; r.m.tr_ = rec == 5 ? 0 : 1;
      r.shift_stop(); CHECK(r.shift_stop(-1) == 1); CHECK(r.m.stops == 1 && r.m.rec_ == 1);
      r.frames(4); CHECK(r.m.head == 5000);                                            // not while the key is down: TE's state is "stopping"
      r.up(); CHECK(r.m.rec_ == 0);                                                    // the up: idle, as TE's own up makes it
      r.frames(1); CHECK(r.m.head == 9000 && r.m.sets == 1 && r.s.stops == 1); }
    for (le_u32 rec : { 2u, 4u }) { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 5000; r.m.rec_ = rec;   // REC held: TE's, twice
      CHECK(r.shift_stop() == 0); CHECK(r.shift_stop() == 0); CHECK(r.m.grid_ == 2); r.frames(200); CHECK(r.m.sets == 0 && r.m.stops == 0); }
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000; r.m.head = 5000; r.m.rec_ = 7; r.m.stuck = true;   // a tape that never stands: a count, then nothing
      r.shift_stop(); r.shift_stop(-1); r.frames(LE_TRIES - 1); CHECK(r.last == 0); r.frames(1); CHECK(r.last == 2 && r.s.gave_up == 1);
      r.m.rec_ = 0; r.up(); r.frames(50); CHECK(r.m.head == 5000 && r.m.sets == 0); }   // and no late jump
    { Rig r; r.m.in_ = 0; r.m.out_ = 0; r.m.clips_ = 77000; r.m.head = 5;              // no loop: the last clip's end
      r.shift_stop(); r.shift_stop(); r.frames(1); CHECK(r.m.head == 77000); }
    { Rig r; r.m.in_ = 500; r.m.out_ = 500; r.m.clips_ = -1; r.m.head = 5;             // no loop, no clip: nowhere
      r.shift_stop(); r.shift_stop(); r.frames(1); CHECK(r.m.head == 5 && r.last == 3 && r.m.sets == 0); r.frames(50); CHECK(r.s.nowhere == 1); }
    { Rig r; r.m.in_ = 9000; r.m.out_ = 1000; r.m.clips_ = 4000;                       // a turned loop is no loop
      r.shift_stop(); r.shift_stop(); r.frames(1); CHECK(r.m.head == 4000); }
    { Rig r; r.m.in_ = 0; r.m.out_ = 0x7fffffff; r.shift_stop(); r.shift_stop(); r.frames(1); CHECK(r.m.head == LE_MAX_POS); }   // held to the tape
    { Rig r; r.m.in_ = 1000; r.m.out_ = 9000;                                          // twice in a row: two jumps, no third tap counted
      r.shift_stop(); r.shift_stop(); r.frames(2); CHECK(r.shift_stop() == 0); CHECK(r.shift_stop() == 1); r.frames(2); CHECK(r.s.jumps == 2 && r.m.grid_ == 0); }
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
