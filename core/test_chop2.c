#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "lofi_engine.h"
/* transient detection + lazy marking */
static int16_t pcm[48000]; static int32_t b[256];
int main(void){
  /* 3 s of quiet noise floor with 6 drum-like hits (decaying noise bursts) at known frames */
  static const uint32_t hits[6] = {0, 7000, 14000, 22000, 31000, 40000}; unsigned seed = 12345;
  for (int i = 0; i < 48000; i++) { seed = seed * 1103515245u + 12345u; pcm[i] = (int16_t)(((int)(seed >> 16) % 200) - 100); }
  for (int h = 0; h < 6; h++) for (int i = 0; i < 4000; i++) { seed = seed * 1103515245u + 12345u; int amp = 14000 * (4000 - i) / 4000; pcm[hits[h] + i] += (int16_t)((((int)(seed >> 16) % 2001) - 1000) * amp / 1000 / 2); }
  lfp_input_t in[2] = { {"kick",pcm,16000,0,LFP_NO_LOOP,53,53,53,4,0,0,0}, {"loop",pcm,48000,0,LFP_NO_LOOP,40,70,40,0,0,0,0} };   /* slot 1: 31 melodic keys */
  uint32_t bytes; uint8_t *img = lfp_build_ex("s", 0, 0, in, 2, &bytes); le_init(); assert(le_bind(img, bytes) == 0);
  for (unsigned i = 0; i < le_info()->n_slots; i++) { le_zone(i)->r = 40; le_zone(i)->oct = 0; }
  uint32_t s, e;
  assert(le_chop_transient(0, 8) == -2 && le_chop_transient(5, 8) == -1);
  int n = le_chop_transient(1, 16); printf("  transient: %d regions\n", n); assert(n == 6 && "6 hits found (no more, no less)");
  for (int i = 0; i < 6; i++) { assert(le_chop_get(i, &s, &e) == 0); printf("   %d: %u..%u\n", i, s, e); assert((int)s <= (int)hits[i] + 40 && (int)s >= (int)hits[i] - 400 && "region starts just before its hit"); }
  assert(le_chop_get(0, &s, &e) == 0 && s == 0); assert(le_chop_get(5, &s, &e) == 0 && e == 48000);
  n = le_chop_transient(1, 4); assert(n == 4 && le_chop_count() == 4 && "at most n regions"); le_chop_get(3, &s, &e); assert(e == 48000);
  /* trimmed zone: only its own range is searched */
  le_zone(1)->start = 12000; le_zone(1)->end = 36000; n = le_chop_transient(1, 16); le_chop_get(0, &s, &e); assert(s == 12000 && n == 4 && "hits at 14000 22000 31000 plus the start"); le_chop_get(n - 1, &s, &e); assert(e == 36000);
  le_zone(1)->start = 0; le_zone(1)->end = 0;
  /* silence: one region */
  static int16_t sil[16000]; lfp_input_t in2[1] = { {"sil",sil,16000,0,LFP_NO_LOOP,40,60,40,0,0,0,0} }; uint32_t by2; uint8_t *img2 = lfp_build_ex("q", 0, 0, in2, 1, &by2); assert(le_bind(img2, by2) == 0);
  assert(le_chop_transient(0, 16) == 1 && "nothing to cut in silence"); puts("transient ok");

  /* lazy marks: play, mark three times with gaps, end -> 3 regions starting at the marks */
  assert(le_bind(img, bytes) == 0); for (unsigned i = 0; i < le_info()->n_slots; i++) { le_zone(i)->r = 40; le_zone(i)->oct = 0; }
  assert(le_chop_marking() == 0 && le_chop_mark() == -1 && le_chop_mark_end() == -1);
  assert(le_chop_mark_begin(0) == -2 && le_chop_mark_begin(1) == 0 && le_chop_marking() == 1 && le_chop_count() == 1);
  assert(le_chop_mark() == -2 && "nothing is playing yet"); assert(le_chop_pos() == -1);
  le_note_on(40, 100); for (int i = 0; i < 4; i++) le_render(b, 128);
  int32_t p0 = le_chop_pos(); assert(p0 > 0 && "the playhead runs"); assert(le_chop_mark() == 1);
  assert(le_chop_mark() == 1 && "a second mark right away is ignored (too close)");
  for (int i = 0; i < 100; i++) le_render(b, 128); int32_t p1 = le_chop_pos(); assert(p1 > p0 + 1000 && le_chop_mark() == 2);
  for (int i = 0; i < 60; i++) le_render(b, 128); int32_t p2 = le_chop_pos(); assert(le_chop_mark() == 3);
  assert(le_chop_mark_count() == 3 && le_chop_marking()); int r = le_chop_mark_end(); assert(r == 3 && !le_chop_marking() && le_chop_count() == 3);
  le_chop_get(0, &s, &e); assert((int32_t)s == p0 && e == (uint32_t)p1); le_chop_get(1, &s, &e); assert((int32_t)s == p1 && e == (uint32_t)p2); le_chop_get(2, &s, &e); assert((int32_t)s == p2 && e == 48000);
  /* no marks: one whole region stays */
  assert(le_chop_mark_begin(1) == 0); assert(le_chop_mark_end() == 0 && le_chop_count() == 1); le_chop_get(0, &s, &e); assert(s == 0 && e == 48000);
  /* 16 marks end the take by themselves */
  assert(le_chop_mark_begin(1) == 0); le_note_on(40, 100); for (int i = 0; i < 4; i++) le_render(b, 128);
  int last = 0; for (int m = 0; m < 16; m++) { last = le_chop_mark(); for (int i = 0; i < 8; i++) le_render(b, 128); } assert(last == 16 && !le_chop_marking() && le_chop_count() == 16);
  le_chop_off(); assert(le_chop_count() == 0); puts("lazy marks ok");
  puts("chop2 tests passed"); return 0; }
