#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "lofi_engine.h"
/* chop: key i of a melodic zone plays region i at its own pitch; regions are nudged with clamps; saved with the settings */
static int16_t pcm[32000]; static int32_t b[256];
/* play a note until its voice ends: frames rendered and the summed |output| */
static void play(unsigned note, long *frames, long *energy){
  long fr = 0, en = 0; int guard = 0; le_note_on(note, 100);
  do { le_render(b, 128); fr += 128; for (int i = 0; i < 256; i++) en += labs((long)b[i]); } while (le_voices_active() && guard++ < 6000);
  assert(guard < 6000 && "voice never ended"); le_note_off(note); le_render(b, 128); *frames = fr; *energy = en; }
int main(void){
  for (int i = 0; i < 32000; i++) pcm[i] = (int16_t)(i < 16000 ? 0 : 6000 * ((i / 40) % 2 ? 1 : -1));     /* first half silent, second half loud */
  lfp_input_t in[2] = { {"kick",pcm,16000,0,LFP_NO_LOOP,53,53,53,4,0,0,0}, {"keys",pcm,32000,0,LFP_NO_LOOP,60,71,60,0,0,0,0} };   /* slot 0: one kit key, slot 1: 12 melodic keys 60..71 */
  uint32_t bytes; uint8_t *img = lfp_build_ex("s", 0, 0, in, 2, &bytes); le_init(); assert(le_bind(img, bytes) == 0);
  for (unsigned i = 0; i < le_info()->n_slots; i++) { le_zone(i)->r = 40; le_zone(i)->oct = 0; }
  long fr, en, fr0, en0, fr1, en1;

  assert(le_chop_slot() == -1 && le_chop_count() == 0);
  assert(le_chop_lazy(0, 4) == -2 && "a kit key cannot be chopped"); assert(le_chop_lazy(7, 4) == -1 && "no such zone");
  assert(le_chop_lazy(1, 2) == 2 && le_chop_slot() == 1 && le_chop_count() == 2);
  uint32_t s, e; assert(le_chop_get(0, &s, &e) == 0 && s == 0 && e == 16000); assert(le_chop_get(1, &s, &e) == 0 && s == 16000 && e == 32000); assert(le_chop_get(2, &s, &e) == -1);
  puts("lazy chop ok");

  /* key 0 plays the silent half, key 1 the loud half, both for about the same time (equal regions, own pitch) */
  play(60, &fr0, &en0); play(61, &fr1, &en1); printf("  key0: %ld frames energy %ld   key1: %ld frames energy %ld\n", fr0, en0, fr1, en1);
  assert(en1 > 100000 && en0 * 20 < en1 && "regions play their own audio");
  assert(fr0 > 2000 && fr1 > 2000 && labs(fr0 - fr1) * 20 < fr0 && "equal regions last equally long");
  play(62, &fr, &en); assert(fr == 128 && en == 0 && le_voices_active() == 0 && "a key past the last region is silent"); puts("region playback ok");

  /* nudging the end halves the loud region */
  assert(le_chop_nudge(1, 1, -8000) == 0 && le_chop_get(1, &s, &e) == 0 && s == 16000 && e == 24000);
  play(61, &fr, &en); printf("  key1 shortened: %ld frames (was %ld)\n", fr, fr1); assert(fr * 100 > fr1 * 45 && fr * 100 < fr1 * 55);
  /* nudging the start later shortens it again from the front */
  assert(le_chop_nudge(1, 0, 4000) == 0 && le_chop_get(1, &s, &e) == 0 && s == 20000 && e == 24000);
  play(61, &fr, &en); assert(fr * 100 > fr1 * 20 && fr * 100 < fr1 * 30);
  /* clamps: at least 32 frames, inside the sample, bad index refused */
  assert(le_chop_nudge(1, 0, 1000000) == 0 && le_chop_get(1, &s, &e) == 0 && s == e - 32);
  assert(le_chop_nudge(1, 1, -1000000) == 0 && le_chop_get(1, &s, &e) == 0 && e == s + 32);
  assert(le_chop_nudge(1, 1, 1000000) == 0 && le_chop_get(1, &s, &e) == 0 && e == 32000);
  assert(le_chop_nudge(1, 0, -1000000) == 0 && le_chop_get(1, &s, &e) == 0 && s == 0);
  assert(le_chop_nudge(5, 0, 1) == -1);
  assert(le_chop_step(0, 0) == 16000 / 64 && le_chop_step(0, 1) == 16000 / 2048 && le_chop_step(9, 0) == 1 + 0 * 1 + 15 && "step: 1/64 coarse (at least 16), 1/2048 fine, bad index = minimum");
  puts("nudge ok");

  /* count limits: at most the zone's keys (12) and LE_CHOPS */
  assert(le_chop_lazy(1, 99) == 12 && le_chop_count() == 12); assert(le_chop_lazy(1, 0) == 1 && le_chop_count() == 1);
  /* a trimmed zone is chopped inside its start..end */
  le_zone(1)->start = 8000; le_zone(1)->end = 24000; assert(le_chop_lazy(1, 4) == 4); assert(le_chop_get(0, &s, &e) == 0 && s == 8000 && e == 12000); assert(le_chop_get(3, &s, &e) == 0 && s == 20000 && e == 24000);
  le_zone(1)->start = 0; le_zone(1)->end = 0;
  puts("limits ok");

  /* off: the zone is melodic again, every key plays (pitched) */
  le_chop_off(); assert(le_chop_slot() == -1 && le_chop_count() == 0); play(62, &fr, &en); assert(fr > 128 && en > 0 && "chop off: the key plays the sample"); puts("chop off ok");

  /* save / load with the settings; an older save (no trailer) loads with no chop; a bad trailer is dropped and the rest loads */
  assert(le_chop_lazy(1, 4) == 4); assert(le_chop_nudge(2, 0, 321) == 0); assert(le_chop_nudge(3, 1, -77) == 0);
  uint32_t ss[4], ee[4]; for (unsigned i = 0; i < 4; i++) assert(le_chop_get(i, &ss[i], &ee[i]) == 0);
  static uint8_t buf[4096]; unsigned n = le_settings_export(buf, sizeof buf); printf("  settings %u bytes\n", n); unsigned trailer = 4 + 8 * 4;
  assert(buf[n - trailer] == 'C' && buf[n - trailer + 1] == 'H' && buf[n - trailer + 2] == 1 && buf[n - trailer + 3] == 4);
  le_chop_off(); assert(le_settings_import(buf, n) == 0 && le_chop_slot() == 1 && le_chop_count() == 4);
  for (unsigned i = 0; i < 4; i++) { assert(le_chop_get(i, &s, &e) == 0 && s == ss[i] && e == ee[i]); }
  assert(le_settings_import(buf, n - trailer) == 0 && le_chop_count() == 0 && le_chop_slot() == -1 && "old save: no chop");
  buf[n - trailer + 4] = 0xff; buf[n - trailer + 5] = 0xff; buf[n - trailer + 6] = 0xff; buf[n - trailer + 7] = 0x7f;    /* region 0 start far past its end */
  assert(le_settings_import(buf, n) == 0 && le_chop_count() == 0 && "bad chop trailer dropped, settings still load");
  assert(le_settings_import(buf, n - 3) == 0 && le_chop_count() == 0 && "cut trailer ignored");
  puts("chop save/load ok");

  /* a new pack drops the chop */
  assert(le_chop_lazy(1, 3) == 3); assert(le_bind(img, bytes) == 0); assert(le_chop_count() == 0 && le_chop_slot() == -1); puts("rebind clears chop");
  puts("chop tests passed"); return 0; }
