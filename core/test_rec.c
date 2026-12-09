#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "lofi_engine.h"
#include "lofi_codec.h"
/* live recording from the USB-C audio: resample, encode, publish as a zone */
static int16_t pcm[16000]; static int32_t b[256];
static uint32_t ph; static double t44;
/* feed `sec` seconds of a sine (freq Hz, amp 0..1 of full scale) at 44.1 kHz stereo in 128-frame blocks, polling every 11 blocks like the control task */
static void feed(double sec, double freq, double amp, int poll) {
  int32_t blk[256]; unsigned nb = (unsigned)(sec * 44100 / 128);
  for (unsigned k = 0; k < nb; k++) { for (int i = 0; i < 128; i++) { int32_t v = (int32_t)(amp * 8388607 * sin(2 * M_PI * freq * t44)); t44 += 1.0 / 44100; blk[2 * i] = v; blk[2 * i + 1] = v; } le_rec_feed(blk, 128); if (poll && k % 11 == 10) le_rec_poll(); }
}
static void silence(double sec) { int32_t blk[256]; memset(blk, 0, sizeof blk); unsigned nb = (unsigned)(sec * 44100 / 128); for (unsigned k = 0; k < nb; k++) { le_rec_feed(blk, 128); if (k % 11 == 10) le_rec_poll(); } }
static double rms_of(int slot, double *zc_per_s) {
  const lfp_slot_t *s = &le_info()->slot[slot]; const uint8_t *d = le_slot_data(slot); static int16_t out[LOFI_SUPER]; double e = 0; unsigned n = 0, zc = 0; int prev = 0;
  for (unsigned sb = 0; sb * LOFI_SUPER < s->frames; sb++) { lofi_decode_super(d + sb * LOFI_SUPER_BYTES, out); for (unsigned i = 0; i < LOFI_SUPER && sb * LOFI_SUPER + i < s->frames; i++) { e += (double)out[i] * out[i]; n++; if ((out[i] >= 0) != (prev >= 0)) zc++; prev = out[i]; } }
  if (zc_per_s) *zc_per_s = zc * 16000.0 / n; return sqrt(e / n); }
int main(void){
  for (int i = 0; i < 16000; i++) pcm[i] = (int16_t)(8000 * sin(i * 0.05));
  lfp_input_t in[2] = { {"kick",pcm,16000,0,LFP_NO_LOOP,5,5,5,4,0,0,0}, {"keys",pcm,16000,0,LFP_NO_LOOP,32,58,32,0,0,0,0} };
  uint32_t bytes; uint8_t *img = lfp_build_ex("s", 0, 0, in, 2, &bytes); le_init();
  assert(le_rec_begin(0, 0) == -1 && "no pack, no recording"); assert(le_bind(img, bytes) == 0);
  for (unsigned i = 0; i < le_info()->n_slots; i++) { le_zone(i)->r = 40; le_zone(i)->oct = 0; }
  assert(le_rec_state() == 0 && le_rec_slot() == -1 && le_rec_stop() == -1);

  /* 2 s of a 440 Hz sine, recorded at once */
  assert(le_rec_begin(0, 0) == 0 && le_rec_state() == 2 && le_rec_begin(0, 0) == -2 && "busy");
  clock_t t0 = clock(); feed(2.0, 440, 0.5, 1); int slot = le_rec_stop(); double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
  printf("  2 s take encoded in %.3f s of host time (%.1f%% of real time)\n", secs, secs / 2 * 100);
  assert(slot == 2 && le_rec_slot() == 2 && le_info()->n_slots == 3 && le_rec_takes() == 1 && le_rec_state() == 0);
  const lfp_slot_t *s = &le_info()->slot[2]; printf("  REC zone: %u frames, keys %u..%u, name %s\n", s->frames, s->lo, s->hi, s->name);
  assert(s->frames > 31700 && s->frames < 32300 && s->lo == 64 && s->hi == 90 && strcmp(s->name, "REC") == 0 && "2 s at 16 kHz, in a bank of its own, 27 keys");
  double zc, r = rms_of(2, &zc); printf("  decoded: rms %.0f (input 11585), %.0f zero crossings/s (880 expected)\n", r, zc);
  assert(r > 9000 && r < 14000 && zc > 800 && zc < 960 && "the take is the sine we fed");
  assert(le_rec_level() > 0 && "level meter saw the signal"); assert(le_rec_level() == 0 && "and is reset when read");
  /* it plays and chops like any zone */
  le_note_on(64, 100); long en = 0; int guard = 0; do { le_render(b, 128); for (int i = 0; i < 256; i++) en += labs((long)b[i]); } while (le_voices_active() && guard++ < 3000); assert(en > 1000000 && guard < 3000 && "REC plays to its end"); le_note_off(64); le_render(b, 128);
  assert(le_chop_even(2, 16) == 16 && le_chop_count() == 16 && le_chop_slot() == 2); le_chop_off();
  puts("record ok");

  /* the zone is not saved with the settings, and the settings still load while a take exists */
  static uint8_t buf[4096]; unsigned n = le_settings_export(buf, sizeof buf); assert(n > 0 && buf[5] == 2 && "only the pack's two zones are exported"); assert(le_settings_import(buf, n) == 0 && "and they import with the REC zone present");
  assert(le_chop_even(2, 4) == 4); n = le_settings_export(buf, sizeof buf); assert(le_settings_import(buf, n) == 0 && le_chop_count() == 0 && "a chop of the REC zone is not saved"); 

  /* a new take replaces it: the zone is hidden while recording and chop on it ends */
  assert(le_chop_even(2, 4) == 4); assert(le_rec_begin(0, 0) == 0 && le_info()->n_slots == 2 && le_chop_count() == 0 && le_rec_slot() == -1 && "old take gone at once"); assert(le_rec_stop() == -2 && "nothing recorded: no zone");

  /* armed: waits for the sound, keeps the 0.1 s before it */
  assert(le_rec_begin(20, 0) == 0 && le_rec_state() == 1); silence(1.0); assert(le_rec_state() == 1 && le_rec_frames() == 0 && "still waiting"); feed(0.5, 440, 0.5, 1); assert(le_rec_state() == 2);
  assert(le_rec_stop() == 2); printf("  armed take: %u frames (0.5 s sound + 0.1 s pre-roll = 9600)\n", le_info()->slot[2].frames); assert(le_info()->slot[2].frames > 9000 && le_info()->slot[2].frames < 10400);
  /* a quiet signal under the threshold never starts it */
  assert(le_rec_begin(60, 0) == 0); feed(1.0, 440, 0.1, 1); assert(le_rec_state() == 1 && le_rec_frames() == 0); assert(le_rec_stop() == -2);

  /* SP-1200 grit: a 15 kHz tone is filtered away by the clean path, but aliases (to 1 kHz) in the unfiltered grit path */
  assert(le_rec_begin(0, 0) == 0); feed(1.0, 15000, 0.5, 1); assert(le_rec_stop() == 2); double clean = rms_of(2, 0);
  assert(le_rec_begin(0, 1) == 0); feed(1.0, 15000, 0.5, 1); assert(le_rec_stop() == 2); double grit = rms_of(2, 0); printf("  15 kHz tone: clean rms %.0f, SP-1200 grit rms %.0f\n", clean, grit);
  assert(grit > clean * 3 && "the grit path aliases like the machine");
  assert(le_rec_begin(0, 1) == 0); feed(1.0, 440, 0.5, 1); assert(le_rec_stop() == 2); zc = 0; r = rms_of(2, &zc); assert(r > 8000 && zc > 800 && zc < 960 && "grit still carries the signal (440 Hz, level kept)");

  /* the buffer fills: the take ends by itself at 10 s */
  assert(le_rec_begin(0, 0) == 0); feed(12.0, 300, 0.4, 1); assert(le_rec_state() == 0 && le_rec_slot() == 2 && le_info()->slot[2].frames == le_rec_max_frames() && le_rec_takes() >= 6);
  printf("  full take: %u frames (%.1f s)\n", le_info()->slot[2].frames, le_info()->slot[2].frames / 16000.0);
  /* the encoder falls behind: overrun flagged */
  assert(le_rec_begin(0, 0) == 0); feed(1.0, 440, 0.4, 0); assert(le_rec_overrun() == 1 && "no poll for 1 s: ring overran"); le_rec_stop();
  /* rebinding the pack drops the take */
  assert(le_bind(img, bytes) == 0 && le_rec_slot() == -1 && le_info()->n_slots == 2);
  puts("recording tests passed"); return 0; }
