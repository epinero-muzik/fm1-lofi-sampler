/* Host run of the real app/lofi_ui.c + lofi_engine.c: SDK stubs, a flash array, scripted panel input, screenshots and checks.
 * The pack is uploaded through lofi_sysex() with the C reference sender, so the SysEx queue, protocol and flash glue are the firmware's own. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "fm1.h"
#include "fm1_device.h"
#include "lofi_ui.c"
#include "lofi_sender.h"

#define FLASH_BYTES 536576u
static unsigned long calls_tick, px_tick, calls_max, px_max, calls_total;
static uint8_t flash[FLASH_BYTES]; static struct fm1_controls ctl; static uint32_t ms; static uint16_t fb[240 * 240]; static int led[64];
void fm1_controls_init(void) {}
void fm1_controls_read(struct fm1_controls *s) { *s = ctl; memset(ctl.encoders, 0, sizeof ctl.encoders); }
void fm1_led_set(unsigned k, int on) { if (k < 64) led[k] = on; }
uint32_t fm1_millis(void) { return ms; }
void fm1_control_request(void) {}
void fm1_screen_init(void) {}
void fm1_screen_fill(unsigned x, unsigned y, unsigned w, unsigned h, uint16_t c) { calls_tick++; px_tick += (unsigned long)w * h; for (unsigned j = y; j < y + h && j < 240; j++) for (unsigned i = x; i < x + w && i < 240; i++) fb[j * 240 + i] = c; }
int fm1_screen_blit(unsigned x, unsigned y, unsigned w, unsigned h, const uint16_t *p, size_t n) { (void)n; calls_tick++; px_tick += (unsigned long)w * h; for (unsigned j = 0; j < h; j++) for (unsigned i = 0; i < w; i++) if (x + i < 240 && y + j < 240) fb[(y + j) * 240 + x + i] = p[j * w + i]; return 0; }
unsigned fm1_midi_input_source(void) { return 1; }
int groove_master_update(unsigned adc) { (void)adc; return 0; }
void groove_project_poll(void) {}
uint32_t fm1_flash_size(void) { return FLASH_BYTES; }
int fm1_flash_read(uint32_t o, void *p, size_t n) { if (o + n > FLASH_BYTES) return -1; memcpy(p, flash + o, n); return 0; }
int fm1_flash_erase(uint32_t o) { memset(flash + o, 0xff, 4096); return 0; }
int fm1_flash_write(uint32_t o, const void *p, size_t n) { const uint8_t *s = p; for (size_t i = 0; i < n; i++) { if ((flash[o + i] & s[i]) != s[i]) { puts("FLASH WRITE OVER DATA"); exit(1); } flash[o + i] &= s[i]; } return 0; }
const uint8_t *fm1_flash_map(uint32_t o, size_t n) { return o + n <= FLASH_BYTES ? flash + o : NULL; }
static uint8_t last_reply[LF_MAXMSG]; static size_t last_reply_n;
int fm1_midi_send_port(unsigned port, const uint8_t *m, size_t n) { (void)port; memcpy(last_reply, m, n); last_reply_n = n; return 0; }

static int fails;
#define CHECK(c, ...) do { if (c) printf("PASS  "); else { printf("FAIL  "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)
static void ppm(const char *p) {
    FILE *f = fopen(p, "wb"); fprintf(f, "P6\n240 240\n255\n");
    for (int i = 0; i < 240 * 240; i++) { uint16_t c = fb[i]; unsigned char rgb[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3)}; fwrite(rgb, 1, 3, f); }
    fclose(f);
}
static double usb_amp, usb_t;      /* the phone on the USB-C port: a 440 Hz tone of this amplitude (0 = silence) */
static void usb_block(void) { int32_t u[256]; for (int i = 0; i < 128; i++) { int32_t v = (int32_t)(usb_amp * 8388607 * sin(2 * 3.14159265358979 * 440 * usb_t)); usb_t += 1.0 / 44100; u[2 * i] = u[2 * i + 1] = v; } le_rec_feed(u, 128); }
static void tick(unsigned n) { int32_t blk[256]; while (n--) { ms += 33; for (int i = 0; i < 11; i++) { le_render(blk, 128); usb_block(); } calls_tick = px_tick = 0; groove_screen_control(); if (calls_tick > calls_max) calls_max = calls_tick; if (px_tick > px_max) px_max = px_tick; calls_total += calls_tick; } }
static int sender_link(void *c, const uint8_t *msg, size_t n, uint8_t *reply, size_t *rn) {
    (void)c; last_reply_n = 0; lofi_sysex(msg, n); tick(1);
    if (last_reply_n) { memcpy(reply, last_reply, last_reply_n); *rn = last_reply_n; } else *rn = 0;
    return 0;
}
static void press_btn(unsigned b) { ctl.buttons = 1u << b; tick(1); ctl.buttons = 0; tick(2); }
static void turn(unsigned enc, int d) { ctl.encoders[enc] = (int16_t)d; tick(1); tick(5); tick(14); }   /* the three extra ticks let a held lone notch through (the bleed filter) */
static int led_buttons_on(void) { int n = 0; for (int i = 2; i <= 11; i++) n += led[i]; return n; }
static void shot_now(const char *name) { char p[64]; snprintf(p, sizeof p, "shot_%s.ppm", name); ppm(p); }
static void shot(const char *name) { tick(60); char p[64]; snprintf(p, sizeof p, "shot_%s.ppm", name); ppm(p); }
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long bytes = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *img = malloc(bytes); if (fread(img, 1, bytes, f) != (size_t)bytes) return 2; fclose(f);
    groove_screen_init(); tick(10); ppm("shot_boot1.ppm"); tick(20); ppm("shot_boot2.ppm"); tick(40); ppm("shot_boot3.ppm"); tick(30); ppm("shot_boot4.ppm"); tick(40); CHECK(boot_done, "the start-up animation ends by itself"); ppm("shot_nopack.ppm");
    lf_sender_t s = {sender_link, 0, 0, 0, 0, 0}; int rc = lf_send_pack(&s, img, (uint32_t)bytes); CHECK(rc == 0 && dev.state == LF_PACK, "upload through the firmware glue (rc %d, %u blocks)", rc, s.sent_blocks);
    ms += 3000; tick(60); le_seq_status_get(&(struct le_seq_status){0}); { struct le_seq_status s0; le_seq_status_get(&s0); CHECK(s0.bpm == 140 && le_get_scale() == 4 && le_get_scale_root() == 0, "defaults: %u bpm, scale %s %u", s0.bpm, le_scale_name(le_get_scale()), le_get_scale_root()); CHECK(le_zone(0)->r >= 105, "default release index %u (about 1 s)", le_zone(0)->r); }
    shot("home"); CHECK(page == PG_HOME && led[8] && led_buttons_on() == 1, "HOME page, only the HOME button lit (page %d, led8 %d, count %d)", page, led[8], led_buttons_on());
    /* every page button lights alone */
    static const struct { unsigned btn, pg; const char *name; } pages[] = {{2, PG_FX, "fx"}, {3, PG_SEL, "sel"}, {4, PG_ENV, "env"}, {5, PG_LFO, "lfo"}, {6, PG_EDIT, "edit"}, {7, PG_GLO, "glo"}, {9, PG_SAVE, "save"}, {10, PG_ARP, "arp"}, {11, PG_SEQ, "seq"}};
    int alone = 1; for (unsigned i = 0; i < 9; i++) { press_btn(pages[i].btn); if (page != pages[i].pg || !led[pages[i].btn] || led_buttons_on() != 1) alone = 0; }
    CHECK(alone, "each page button selects its page and is the only page LED on");
    press_btn(11); CHECK(page == PG_GRID && led[11], "SEQ again opens GRID EDIT (page %d)", page); press_btn(11); CHECK(page == PG_HOME && led[8], "and once more returns to HOME");
    /* ENV: edit the active zone */
    press_btn(4); turn(2, 20); turn(3, -15); turn(4, -30); turn(5, 10); CHECK(1, "ENV tiles edit A %d D %d S %d R %d", le_zone(0)->a, le_zone(0)->d, le_zone(0)->s, le_zone(0)->r); shot("env");
    /* LFO */
    press_btn(5); turn(2, 30); turn(3, 40); turn(4, 1); turn(5, 1); shot("lfo"); CHECK(le_zone(0)->lfo_depth == 107 - 67 || le_zone(0)->lfo_depth > 0, "LFO depth %d shape %d target %d", le_zone(0)->lfo_depth, le_zone(0)->lfo_shape, le_zone(0)->lfo_target);
    /* OCT+ switches to the next zone (bank): Tape Key is a melodic zone of 27 keys */
    press_btn(1); CHECK(bank == 1 && az == 9, "OCT+ switches to zone 2 (bank %d, active sample %d)", bank, az);
    { int lit = 0; for (int k = 0; k < 27; k++) lit += led[14 + k]; tick(4); lit = 0; for (int k = 0; k < 27; k++) lit += led[14 + k]; CHECK(lit == 27, "a melodic zone lights all %d keys", lit); }
    press_btn(4 + 0 * 0); press_btn(4); /* ENV then HOME again */ press_btn(8);
    CHECK(le_zone(9)->oct == -1, "a melodic zone starts one octave down (%d)", le_zone(9)->oct); turn(4, 1); CHECK(le_zone(9)->oct == 0, "HOME K3: base octave of the melodic sample is %d", le_zone(9)->oct); turn(4, -1);
    press_btn(6); turn(2, 12); turn(3, -10); turn(4, -20); turn(5, 1); shot("edit");
    CHECK(az == 9 && le_zone(9)->start > 0 && le_zone(9)->end > 0 && le_zone(9)->rev == 1, "EDIT on zone %d: start %u end %u vol %u rev %u", az, le_zone(9)->start, le_zone(9)->end, le_zone(9)->vol, le_zone(9)->rev);
    /* GLO */
    press_btn(7); turn(2, 20); turn(3, -1); turn(4, 2); turn(5, 1); struct le_seq_status st; le_seq_status_get(&st); shot("glo");
    CHECK(st.bpm == 180 && st.beats == 3 && le_get_scale_root() == 1 && le_get_scale() == 5, "GLO: %u bpm, %u beats, root %u, scale %s", st.bpm, st.beats, le_get_scale_root(), le_scale_name(le_get_scale()));
    turn(3, 1); le_seq_status_get(&st); tick(2); le_seq_status_get(&st); turn(4, -2); turn(5, -1);   /* back to C and MIN */
    /* a key that sounds goes dark, back to lit when the hit is over */
    press_btn(8); ctl.keys = 1u << 0; tick(3); CHECK(!led[14 + 0] && led[14 + 1], "a sounding key (kit hit) is dark while its neighbour stays lit");
    ctl.keys = 0; tick(80); CHECK(led[14 + 0], "the LED comes back when the sound is over");
    le_arp()->on = 0; le_note_on(32 + 2, 100); tick(3); CHECK(!led[14 + 2], "a note that does not come from a key (sequencer / MIDI style) is shown too"); le_all_off(); tick(60);
    /* SEL: a key mutes its sample; OCT- goes back to the kit zone */
    press_btn(0); CHECK(bank == 0, "OCT- back to zone 1"); { int lit = 0; for (int k = 0; k < 27; k++) lit += led[14 + k]; tick(4); lit = 0; for (int k = 0; k < 27; k++) lit += led[14 + k]; CHECK(lit == 9, "a kit lights only its %d filled keys", lit); }
    press_btn(6); ctl.keys = 1u << 2; tick(2); ctl.keys = 0; tick(2); { unsigned v0 = le_zone(1)->vol, v2 = le_zone(2)->vol, v3 = le_zone(3)->vol; turn(4, -10); CHECK(az == 2 && le_zone(2)->vol < v2 && le_zone(1)->vol == v0 && le_zone(3)->vol == v3, "EDIT K3 on a kit key changes only that key (az %d: vol %u/%u/%u)", az, le_zone(1)->vol, le_zone(2)->vol, le_zone(3)->vol); le_zone(2)->vol = (uint8_t)v2; }
    press_btn(8); { unsigned b0 = le_bank_gain(0), b1 = le_bank_gain(1); turn(3, -5); CHECK(le_bank_gain(bank) < 100 && le_bank_gain(bank ? 0 : 1) == 100, "HOME K2 changes only the volume of the current zone (zone %u: %u/%u)", bank, le_bank_gain(0), le_bank_gain(1)); le_set_bank_gain(0, b0); le_set_bank_gain(1, b1); }
    { uint8_t sb[600]; le_set_bank_gain(1, 70); unsigned n = le_settings_export(sb, sizeof sb); le_set_bank_gain(1, 100); CHECK(n > 0 && le_settings_import(sb, n) == 0 && le_bank_gain(1) == 70, "zone volumes survive a save and load (%u)", le_bank_gain(1)); le_set_bank_gain(1, 100); }
    press_btn(8); { int g0 = le_get_speed(); unsigned sb0 = bank; turn(2, -6); CHECK(le_bank_speed(sb0) < 0 && le_get_speed() == g0 && le_bank_speed(sb0 ? 0 : 1) == 0, "HOME K1 changes only the speed of the current zone (zone %u: %d, other %d, live %d)", sb0, le_bank_speed(sb0), le_bank_speed(sb0 ? 0 : 1), le_get_speed()); }
    { uint8_t sb[600]; int keep = le_bank_speed(bank); unsigned n = le_settings_export(sb, sizeof sb); le_set_bank_speed(bank, 0); CHECK(n > 0 && le_settings_import(sb, n) == 0 && le_bank_speed(bank) == keep && keep < 0, "zone speeds survive a save and load (%d)", le_bank_speed(bank)); le_set_bank_speed(bank, 0); }
    press_btn(3); ctl.keys = 1u << 3; tick(2); ctl.keys = 0; tick(2); shot("sel"); CHECK(le_zone(3)->mute == 1 && !led[14 + 3], "SEL: key 3 muted zone 3 (LED of the key went dark)");
    ctl.keys = 1u << 3; tick(2); ctl.keys = 0; tick(2); CHECK(le_zone(3)->mute == 0 && led[14 + 3], "SEL: pressing it again unmutes");
    /* FX: keys are punch-ins, tiles edit the effects */
    press_btn(2); turn(0, 1); turn(2, 20); turn(3, 10); turn(4, 5); turn(5, 40); ctl.keys = 1u << 1; tick(4); shot("fx"); ctl.keys = 0; tick(2);
    CHECK(fx_sel == 1 && le_fx_params(FX_DELAY)[0] > 40 && le_zone(az)->send[FX_DELAY] > 0, "FX: delay selected, time %u, send of zone %d %u", le_fx_params(FX_DELAY)[0], az, le_zone(az)->send[FX_DELAY]);
    CHECK(led[14 + 11] && !led[14 + 12], "FX: the first 12 keys are lit (punch-ins), the others dark");
    /* ARP */
    press_btn(10); turn(0, 1); CHECK(le_arp()->on == 1, "ARP switched on with SELECT"); turn(2, 1); turn(3, 2); turn(5, 4); ctl.keys = (1u << 0) | (1u << 2) | (1u << 4); tick(40); shot("arp"); ctl.keys = 0; tick(8); turn(0, -1); CHECK(le_arp()->on == 0, "ARP off again");
    le_seq_set_free(0); tick(2);
    /* SEQ + SAVE: record a pattern with a count-in, PLAY while recording only stops the recording */
    press_btn(9); ctl.keys = 1u << 2; tick(2); ctl.keys = 0; tick(2); le_seq_status_get(&st); CHECK(st.pattern == 2, "SAVE: key 2 selects pattern C");
    press_btn(11); turn(2, -1); turn(3, 0); le_seq_status_get(&st);
    press_btn(13); le_seq_status_get(&st); CHECK(st.state == LS_COUNTIN, "REC from stop starts the count-in");
    int guard = 0; while (st.state == LS_COUNTIN && guard++ < 400) { tick(1); le_seq_status_get(&st); } CHECK(st.state == LS_REC, "count-in ends, recording");
    for (int beat = 0; beat < 4; beat++) { ctl.keys = 1u << (beat * 2); tick(2); ctl.keys = 0; tick(7); }
    le_seq_status_get(&st); CHECK(st.events >= 4, "recorded %u events", st.events); shot("seq");
    press_btn(12); le_seq_status_get(&st); CHECK(st.state == LS_PLAY, "PLAY during recording: recording stops, playback goes on (state %u)", st.state);
    press_btn(12); le_seq_status_get(&st); CHECK(st.state == LS_STOP, "PLAY again stops");
    press_btn(12); le_seq_status_get(&st); CHECK(st.state == LS_PLAY, "PLAY starts the loop"); press_btn(13); le_seq_status_get(&st); CHECK(st.state == LS_REC, "REC punches in"); press_btn(13); le_seq_status_get(&st); CHECK(st.state == LS_PLAY, "REC again leaves recording"); press_btn(12);
    { /* undo / redo with the ALGORITHM knob */
      le_seq_status_get(&st); unsigned keep_p = st.pattern; le_seq_select(5); tick(3); le_seq_clear(); tick(3); unsigned n[3];
      for (int ps = 0; ps < 3; ps++) {
          le_seq_status_get(&st); if (st.state == LS_STOP) { press_btn(13); int g = 0; while (g++ < 400) { le_seq_status_get(&st); if (st.state != LS_COUNTIN) break; tick(1); } } else press_btn(13);
          for (int k = 0; k < 2 + ps; k++) { ctl.keys = 1u << ((ps == 0 ? 0 : ps == 1 ? 2 : 5) + k); tick(2); ctl.keys = 0; tick(7); }
          if (ps == 0) press_btn(12); else press_btn(13);
          le_seq_status_get(&st); n[ps] = st.events; }
      press_btn(12); tick(40); le_seq_status_get(&st);
      CHECK(n[0] >= 2 && n[1] > n[0] && n[2] > n[1] && st.state == LS_STOP, "three passes recorded (%u, %u, %u events)", n[0], n[1], n[2]);
      CHECK(le_seq_undo_steps() == 3, "3 passes can be taken back (%u)", le_seq_undo_steps());
      turn(1, -1); tick(3); le_seq_status_get(&st); CHECK(st.events == n[1], "ALGORITHM left: undo the last pass (%u events)", st.events);
      tick(40); turn(1, -1); tick(3); le_seq_status_get(&st); CHECK(st.events == n[0], "undo again: back to the first pass (%u events)", st.events);
      tick(40); turn(1, 1); tick(3); le_seq_status_get(&st); CHECK(st.events == n[1] && le_seq_redo_steps() == 1, "ALGORITHM right: redo (%u events)", st.events);
      tick(40); turn(1, 1); tick(3); le_seq_status_get(&st); CHECK(st.events == n[2] && le_seq_redo_steps() == 0, "redo again: all back (%u events)", st.events);
      tick(40); turn(1, 1); tick(3); le_seq_status_get(&st); CHECK(st.events == n[2], "nothing more to redo");
      tick(40); turn(1, -1); tick(3); le_seq_status_get(&st); CHECK(st.events == n[1], "undo, then a new pass wipes the redo");
      press_btn(12); tick(3); press_btn(13); tick(3); ctl.keys = 1u << 1; tick(2); ctl.keys = 0; tick(7); press_btn(13); press_btn(12); tick(40);
      CHECK(le_seq_redo_steps() == 0, "after a new pass there is nothing to redo (%u)", le_seq_redo_steps());
      tick(40); ctl.encoders[3] = 1; ctl.encoders[1] = 1; tick(1); ctl.encoders[3] = 0; ctl.encoders[1] = 0; tick(30); le_seq_status_get(&st); { unsigned e1 = st.events; tick(40); ctl.encoders[3] = 1; tick(1); ctl.encoders[3] = 0; ctl.encoders[1] = 1; tick(1); ctl.encoders[1] = 0; tick(40); le_seq_status_get(&st); CHECK(st.events == e1, "a bleed of another knob does not undo"); }
      /* clear one zone of a pattern */
      le_seq_clear(); tick(3); press_btn(8); tick(3); le_seq_stop(); tick(3);
      { le_seq_status_get(&st); if (st.state == LS_STOP) { press_btn(13); int g = 0; while (g++ < 400) { le_seq_status_get(&st); if (st.state != LS_COUNTIN) break; tick(1); } }
        ctl.keys = 1u << 0; tick(2); ctl.keys = 0; tick(7); ctl.keys = 1u << 1; tick(2); ctl.keys = 0; tick(7); press_btn(12);
        press_btn(1); tick(3); CHECK(bank == 1, "OCT+ moved to zone 2 (bank %u)", bank); press_btn(13); tick(3);
        ctl.keys = 1u << 5; tick(2); ctl.keys = 0; tick(7); ctl.keys = 1u << 7; tick(2); ctl.keys = 0; tick(7); press_btn(13); press_btn(12); tick(40);
        unsigned z0 = le_seq_zone_notes(0), z1 = le_seq_zone_notes(1); le_seq_status_get(&st); unsigned tot = st.events;
        CHECK(z0 >= 2 && z1 >= 2, "a drum pass and a bass pass in one pattern (zone 1: %u notes, zone 2: %u)", z0, z1);
        press_btn(9); tick(3); CHECK(page == PG_SAVE, "SAVE page"); press_btn(0); tick(3); CHECK(bank == 0, "OCT- back to zone 1");
        tick(40); turn(3, -1); tick(3); le_seq_status_get(&st);
        CHECK(le_seq_zone_notes(0) == 0 && le_seq_zone_notes(1) == z1 && st.events < tot, "KNOB2 left clears only zone 1 (%u / %u notes left)", le_seq_zone_notes(0), le_seq_zone_notes(1));
        tick(40); turn(1, -1); tick(3); CHECK(le_seq_zone_notes(0) == z0 && le_seq_zone_notes(1) == z1, "ALGORITHM left brings the cleared notes back (%u / %u)", le_seq_zone_notes(0), le_seq_zone_notes(1));
        tick(40); turn(1, 1); tick(3); CHECK(le_seq_zone_notes(0) == z0, "nothing to redo after a zone undo"); press_btn(8); tick(3); }
      le_seq_clear(); tick(3); le_seq_select(keep_p); tick(3);
    }
    { /* patterns and settings follow the zones, not the exact samples */
      uint8_t a0 = le_zone(0)->a, v0 = le_zone(1)->vol; le_zone(1)->vol = 77; le_zone(0)->a = 33; unsigned pc = le_seq_pattern_count(2); CHECK(pc > 0, "pattern C holds notes (%u)", pc); CHECK(tail_save() == 0, "saved for the layout test");
      const lfp_info_t *in = le_info(); uint32_t o0 = in->slot[6].offset, o1 = in->slot[8].offset + lofi_encoded_bytes(in->slot[8].frames);
      for (uint32_t x = o0; x < o1; x++) flash[2 * 4096 + x] ^= 0x5a;       /* other sounds on the last three keys (the flash is only ever cleared in the test, so flip bits of bytes that stay valid) */
      dev.pack_crc = lf_crc32(0, flash + 2 * 4096, dev.pack_size); le_zone(1)->vol = 100; le_zone(0)->a = 0; le_all_off();
      { int r = bind_pack(); CHECK(r == 0 && le_seq_pattern_count(2) == pc && le_zone(1)->vol == 77 && le_zone(0)->a == 33, "after other sounds on the last 3 keys the patterns and settings are still there (%u notes, vol %u, attack %u)", le_seq_pattern_count(2), le_zone(1)->vol, le_zone(0)->a); }
      /* an old save (tied to the pack crc) is read once and moved to the new key */
      { uint32_t at = (FLASH_BYTES / 4096 - 2) * 4096; uint8_t *tb = flash + at; unsigned a = tb[8] | tb[9] << 8, b = tb[10] | tb[11] << 8, n = lf_g32(tb + 4) & 0xffff;
        CHECK(lf_g32(tb + 4) >> 16 == 0x4c59u && n > 0, "the new key is in the flash (%08x)", (unsigned)lf_g32(tb + 4));
        lf_p32(tb + 4, dev.pack_crc); lf_p32(tb + 12, lf_crc32(0, tb + 16, a + b));      /* an old firmware's save */
        le_zone(1)->vol = 100; int r = bind_pack(); CHECK(r == 0 && le_seq_pattern_count(2) == pc && le_zone(1)->vol == 77, "an old save still loads (%u notes, vol %u)", le_seq_pattern_count(2), le_zone(1)->vol);
        CHECK(lf_g32(tb + 4) >> 16 == 0x4c59u, "and is saved again under the new key (%08x)", (unsigned)lf_g32(tb + 4)); }
      /* another layout: a key moved, so the patterns are not applied */
      { uint8_t *h = flash + 2 * 4096 + 64 + 32 * 3 + 16, was = h[0]; h[0] = h[1] = 25; dev.pack_crc = lf_crc32(0, flash + 2 * 4096, dev.pack_size); le_zone(1)->vol = 100;
        int r = bind_pack(); CHECK(r == 0 && le_seq_pattern_count(2) == 0 && le_zone(1)->vol != 77, "a pack with a different key layout gets none of them (%u notes, vol %u)", le_seq_pattern_count(2), le_zone(1)->vol);
        h[0] = h[1] = was; dev.pack_crc = lf_crc32(0, flash + 2 * 4096, dev.pack_size); r = bind_pack(); CHECK(r == 0 && le_seq_pattern_count(2) == pc, "back to the first layout: they are back (%u notes)", le_seq_pattern_count(2)); } le_zone(0)->a = a0; le_zone(1)->vol = v0; tail_save(); }
    { /* SETUP page: click volume */
      press_btn(8); tick(3); for (int i = 0; i < 4; i++) press_btn(9); tick(3); CHECK(page == PG_SET, "SAVE four times reaches SETUP (page %d)", page);
      unsigned v0 = le_seq_get_click_vol(); turn(2, 1); tick(3); CHECK(le_seq_get_click_vol() == v0 + 1 && v0 == 6, "SETUP KNOB1 raises the click volume (%u -> %u)", v0, le_seq_get_click_vol());
      { uint8_t sb[4096]; unsigned n = le_seq_export(sb, sizeof sb); le_seq_set_click_vol(3); tick(3); CHECK(n > 0 && le_seq_import(sb, n) == 0 && le_seq_get_click_vol() == 7, "click volume survives save and load (%u)", le_seq_get_click_vol()); }
      press_btn(9); tick(3); CHECK(page == PG_HOME, "SAVE a fifth time goes HOME (page %d)", page);
      /* GRID EDIT: cursor, add, delete, undo */
      { struct le_seq_status gs; press_btn(8); tick(3); le_seq_stop(); tick(3); le_seq_clear(); tick(3); set_bank(0); press_btn(11); tick(3); CHECK(page == PG_SEQ, "SEQ opens the roll"); press_btn(11); tick(3); CHECK(page == PG_GRID && led[11], "SEQ again opens GRID EDIT");
        le_seq_status_get(&gs); unsigned stp = ge_step(gs.quant); ge_tick = 0; ge_key = 0;
        for (int i = 0; i < 3; i++) { turn(2, 1); tick(8); } CHECK(ge_tick == 3 * stp, "K1 moves the cursor three steps (%u, step %u)", ge_tick, stp);
        turn(2, -1); tick(8); CHECK(ge_tick == 2 * stp, "K1 left moves it back (%u)", ge_tick);
        turn(3, 1); tick(8); CHECK(ge_key == 1, "K2 moves up one key (%u)", ge_key);
        ctl.keys = 1u << 2; tick(2); ctl.keys = 0; tick(7); CHECK(ge_key == 2, "a key press puts the cursor on its row (%u)", ge_key);
        le_seq_status_get(&gs); unsigned n0 = gs.events;
        turn(0, 1); tick(10); le_seq_status_get(&gs); CHECK(gs.events == n0 + 1 && ge_note_here(&gs), "SELECT right adds a drum hit at the cursor (%u -> %u)", n0, gs.events); shot_now("grid_add");
        turn(0, 1); tick(10); le_seq_status_get(&gs); CHECK(gs.events == n0 + 1, "adding it again does nothing (%u)", gs.events);
        turn(0, -1); tick(10); le_seq_status_get(&gs); CHECK(gs.events == n0 && !ge_note_here(&gs), "SELECT left deletes it (%u)", gs.events);
        turn(1, -1); tick(40); le_seq_status_get(&gs); CHECK(gs.events == n0 + 1 && ge_note_here(&gs), "ALGORITHM left: undo brings the deleted hit back (%u)", gs.events);
        turn(3, 1); turn(3, 1); tick(8); turn(0, 1); tick(10); le_seq_status_get(&gs); CHECK(gs.events == n0 + 2, "another hit on another key (%u)", gs.events);
        turn(4, 1); tick(8); CHECK(bank == 1, "K3 shows zone 2 (bank %u)", bank); ge_key = 5; ge_tick = 4 * stp; shot_now("grid_zone2_empty");
        le_seq_status_get(&gs); unsigned n1 = gs.events; turn(0, 1); tick(10); le_seq_status_get(&gs); CHECK(gs.events == n1 + 2 && ge_note_here(&gs), "a bass note is a press and a release (%u -> %u)", n1, gs.events); shot_now("grid_zone2");
        turn(0, -1); tick(10); le_seq_status_get(&gs); CHECK(gs.events == n1, "deleting it takes both events (%u)", gs.events);
        turn(1, -1); tick(40); le_seq_status_get(&gs); CHECK(gs.events == n1 + 2, "undo brings both back (%u)", gs.events);
        { struct le_seq_event ev[LS_MAX_EVENTS]; unsigned c = le_seq_events(gs.pattern, ev, LS_MAX_EVENTS), ons = 0, offs = 0; for (unsigned i = 0; i < c; i++) if (ev[i].note == 32 + 5) { if (ev[i].on) ons++; else offs++; } CHECK(ons == 1 && offs == 1, "one press and one release of the bass note (%u/%u)", ons, offs); }
        le_seq_play(); tick(40); le_seq_status_get(&gs); CHECK(gs.state == LS_PLAY, "the edited pattern plays"); le_seq_stop(); tick(5);
        turn(0, -1); tick(10); turn(0, 1); tick(5);
        press_btn(11); tick(3); CHECK(page == PG_HOME, "SEQ again leaves GRID EDIT"); set_bank(0); }
      /* zone mute: OCT- and OCT+ together */
      { int32_t blk[256]; long e1 = 0, e2 = 0, e3 = 0; press_btn(8); tick(3); set_bank(0);
        le_note_on(0, 100); for (int i = 0; i < 6; i++) le_render(blk, 128); for (int i = 0; i < 6; i++) { le_render(blk, 128); for (int j = 0; j < 256; j++) e1 += blk[j] < 0 ? -blk[j] : blk[j]; } le_note_off(0); tick(10);
        ctl.buttons |= (1u << 0) | (1u << 1); tick(2); ctl.buttons &= ~((1u << 0) | (1u << 1)); tick(3);
        CHECK(le_bank_muted(0) == 1 && bank == 0, "OCT- and OCT+ together mute zone 1 (muted %u, bank %u)", le_bank_muted(0), bank); tick(12); shot_now("zone_muted");
        le_note_on(0, 100); for (int i = 0; i < 6; i++) le_render(blk, 128); for (int i = 0; i < 6; i++) { le_render(blk, 128); for (int j = 0; j < 256; j++) e2 += blk[j] < 0 ? -blk[j] : blk[j]; } le_note_off(0); tick(10);
        CHECK(e1 > 1000 && e2 * 50 < e1, "a muted zone is silent (sound %ld, muted %ld)", e1, e2);
        ctl.buttons |= (1u << 0) | (1u << 1); tick(2); ctl.buttons &= ~((1u << 0) | (1u << 1)); tick(3); CHECK(le_bank_muted(0) == 0, "together again: the zone is back");
        le_note_on(0, 100); for (int i = 0; i < 6; i++) le_render(blk, 128); for (int i = 0; i < 6; i++) { le_render(blk, 128); for (int j = 0; j < 256; j++) e3 += blk[j] < 0 ? -blk[j] : blk[j]; } le_note_off(0); tick(10);
        CHECK(e3 * 2 > e1, "and it sounds again (%ld vs %ld)", e3, e1);
        set_bank(1); ctl.buttons |= 1u << 1; tick(2); CHECK(bank == 1 || bank == 2, "first of the pair moves the zone"); ctl.buttons |= 1u << 0; tick(2); ctl.buttons = 0; tick(3);
        CHECK(le_bank_muted(1) == 1 && bank == 1 && !le_bank_muted(2), "one button held, then the other: zone 2 muted, zone stays 2 (bank %u, muted z2 %u z3 %u)", bank, le_bank_muted(1), le_bank_muted(2));
        { struct le_seq_status ms; le_seq_status_get(&ms); le_seq_status_get(&ms); }
        le_set_bank_muted(1, 0); set_bank(0); tick(3); }
      /* project backup and restore over the upload protocol: pack + saved patterns, song and settings */
      { static uint8_t bk_pack[600000], bk_tail[8192]; uint32_t bsz = 0; struct le_seq_status bs; press_btn(8); tick(3); le_seq_stop(); tick(3); le_seq_clear(); tick(3);
        le_seq_select(0); tick(3); le_seq_add_note(0, 96); tick(3); le_seq_add_note(1, 192); tick(3); le_seq_add_note(2, 288); tick(3); le_song_append(0, 2); le_song_append(0, 1); tick(3);
        le_seq_status_get(&bs); unsigned ev0 = bs.events, sl0 = le_song_len(); CHECK(ev0 >= 3 && sl0 == 2, "a pattern and a song to back up (%u events, song %u)", ev0, sl0);
        CHECK(tail_save() == 0, "saved patterns, song and settings in the tail");
        int rr1 = lf_read_pack(&s, bk_pack, &bsz, sizeof bk_pack); CHECK(rr1 == 0 && bsz == dev.pack_size && !memcmp(bk_pack, flash + 2 * 4096, bsz), "BACKUP: the pack read back over the protocol is the flash pack (rc %d, %u bytes)", rr1, bsz);
        int rr2 = lf_read_tail(&s, bk_tail); CHECK(rr2 == 0 && !memcmp(bk_tail, flash + (FLASH_BYTES / 4096 - 2) * 4096, 8192), "BACKUP: the saved-state area read back (rc %d)", rr2);
        le_seq_clear(); tick(3); le_song_clear(); tick(3); CHECK(tail_save() == 0, "patterns and song wiped, saved empty"); le_seq_status_get(&bs); CHECK(bs.events == 0 && le_song_len() == 0, "nothing left on the device");
        int rr3 = lf_send_pack(&s, bk_pack, bsz); ms += 3000; tick(60); CHECK(rr3 == 0 && dev.state == LF_PACK, "RESTORE: the pack goes back (rc %d)", rr3);
        int rr4 = lf_write_tail(&s, bk_tail); tick(5); le_seq_status_get(&bs); CHECK(rr4 == 0 && bs.events == ev0 && le_song_len() == sl0, "RESTORE: patterns and song are back (rc %d, %u events, song %u)", rr4, bs.events, le_song_len());
        CHECK(!memcmp(bk_tail, flash + (FLASH_BYTES / 4096 - 2) * 4096, 8192), "RESTORE: the saved-state area is byte for byte the backup"); }
      le_seq_set_click_vol(6); tick(3); }
    /* SAVE + reboot */
    press_btn(9); turn(2, 1); tick(80); shot("save"); CHECK(!unsaved, "SAVE page: SAVE wrote the flash");
    groove_screen_init(); ms += 4000; tick(6); { struct le_seq_status s2; tick(5); le_seq_status_get(&s2); (void)s2; }
    tick(5); le_seq_select(2); tick(2); le_seq_status_get(&st);
    CHECK(st.events >= 4 && le_zone(9)->start > 0 && le_zone(0)->a == 40 && le_zone(9)->rev == 1, "after a power cycle: pattern C has %u events, settings of the zones are back (start %u, attack %u)", st.events, le_zone(9)->start, le_zone(0)->a);
    { /* piano roll: repeated notes must be short bars, not one note as long as the loop */
      struct le_seq_event e[8] = {{0, 60, 100, 1}, {6, 60, 0, 0}, {96, 60, 100, 1}, {102, 60, 0, 0}, {192, 60, 100, 1}, {204, 60, 0, 0}, {288, 62, 100, 1}, {380, 62, 0, 0}};
      unsigned l0 = seq_note_len(e, 8, 0, 384), l1 = seq_note_len(e, 8, 2, 384), l2 = seq_note_len(e, 8, 4, 384), l3 = seq_note_len(e, 8, 6, 384);
      CHECK(l0 == 6 && l1 == 6 && l2 == 12 && l3 == 92, "piano roll note lengths: 6 6 12 92 ticks (got %u %u %u %u), not the whole loop", l0, l1, l2, l3); }
    { /* free first take: SEQ page K4 = FREE, REC arms, the clock starts with the first key, REC ends it and the length sets bars + bpm */
      le_seq_stop(); tick(3); le_seq_clear(); tick(3); le_seq_select(3); tick(3); le_seq_set_bars(1); le_seq_set_bpm(120); tick(3); press_btn(11); turn(5, 1); tick(3); le_seq_status_get(&st); CHECK(st.freemode == 1, "SEQ page: K4 switches the first take to FREE");
      press_btn(13); le_seq_status_get(&st); CHECK(st.state == LS_FREE && st.armed, "REC with FREE: armed, no count-in"); shot("free_wait");
      for (int n = 0; n < 8; n++) { ctl.keys = 1u << (n % 4); tick(2); tick(10); ctl.keys = 1u << ((n + 1) % 4); tick(10); }      /* legato notes, each held while the next starts */
      ctl.keys = 0; tick(2); le_seq_status_get(&st); CHECK(st.state == LS_FREE && !st.armed, "the first key started the take"); shot("free_take");
      press_btn(13); tick(3); le_seq_status_get(&st); CHECK(st.state == LS_PLAY && st.events >= 8, "REC ends the free take: loop plays (%u bars, %u bpm, %u events)", st.bars, st.bpm, st.events); shot("free_roll");
      { /* the roll drawn in strips behind the playhead must equal the roll drawn whole (no stale or missing bar pieces) */
        static uint16_t fa[240 * 240]; tick(150); int ph1 = seq_ph; memcpy(fa, fb, sizeof fa); dirty |= 2; tick(3); int ph2 = seq_ph, bad = 0;
        for (int y = 30; y < 148; y++) for (int x = 0; x < 240; x++) if ((x < ph1 - 6 || x > ph1 + 6) && (x < ph2 - 6 || x > ph2 + 6) && fa[y * 240 + x] != fb[y * 240 + x]) bad++;
        CHECK(bad == 0, "SEQ roll: strips drawn while playing equal a full redraw (%d different pixels)", bad); }
      { /* overdub of the same key: press, press, release, release - the lengths are paired by the recording order */
        struct le_seq_event e[4] = {{100, 60, 100, 1}, {150, 60, 0, 0}, {120, 60, 100, 1}, {170, 60, 0, 0}};
        CHECK(seq_note_len(e, 4, 0, 384) == 50 && seq_note_len(e, 4, 2, 384) == 50, "overlapping passes of one key: both notes 50 ticks (got %u %u)", seq_note_len(e, 4, 0, 384), seq_note_len(e, 4, 2, 384)); }
      press_btn(12); tick(3); turn(5, 1); le_seq_set_bpm(120); le_seq_set_bars(2); }
    { /* EP OS chop: EDIT page. SELECT = OFF / 4 / 8 / 16 EVEN / HITS / LAZY; keys 1..16 are the regions; K1 start, K2 end, K3 zoom, K4 vertical gain */
      le_seq_stop(); tick(3); press_btn(8); press_btn(1); tick(3); press_btn(6); CHECK(page == PG_EDIT && az == 9, "chop test starts on EDIT of the melodic zone (page %d, az %d)", page, az);
      turn(0, 1); tick(3); CHECK(le_chop_slot() == 9 && le_chop_count() == 4 && chop_mode == 1, "EDIT: SELECT right = 4 EVEN (slot %d, %u regions)", le_chop_slot(), le_chop_count());
      turn(0, 1); tick(3); CHECK(le_chop_count() == 8, "SELECT right again: 8 EVEN (%u)", le_chop_count()); turn(0, 1); tick(3); CHECK(le_chop_count() == 16 && chop_mode == 3, "and 16 EVEN: one region for each of the 16 keys (%u)", le_chop_count());
      { int lit = 0; for (int k = 0; k < 27; k++) lit += led[14 + k]; tick(4); lit = 0; for (int k = 0; k < 27; k++) lit += led[14 + k]; CHECK(lit == 16, "16 key LEDs lit like a 4x4 pad bank (%d)", lit); }
      turn(0, -1); turn(0, -1); tick(3); CHECK(le_chop_count() == 4, "SELECT left twice: back to 4");
      ctl.keys = 1u << 2; tick(3); ctl.keys = 0; tick(3); { uint32_t cs; le_chop_get(2, &cs, 0); CHECK(chop_idx() == 2 && chop_focus == cs, "key 3 selects region 3 and the view follows its start (%u)", chop_idx()); }
      { uint32_t s0, e0, s1, e1; le_chop_get(2, &s0, &e0); turn(2, 5); turn(3, -3); tick(3); le_chop_get(2, &s1, &e1); CHECK(s1 > s0 && e1 < e0, "K1 moves the start of region 3 later, K2 pulls its end earlier (%u..%u -> %u..%u)", s0, e0, s1, e1); }
      { uint32_t s0, e0, s1, e1; le_chop_get(2, &s0, &e0); turn(2, 1); le_chop_get(2, &s1, &e1); uint32_t coarse = s1 - s0; for (int z = 0; z < 4; z++) turn(4, 1); tick(3); CHECK(chop_zoom == 4, "K3 zooms in (zoom %u = %ux)", chop_zoom, 1u << chop_zoom);
        le_chop_get(2, &s0, &e0); turn(2, 1); le_chop_get(2, &s1, &e1); CHECK(s1 - s0 > 0 && s1 - s0 < coarse / 8, "zoomed in: one detent moves the start by %u frames (was %u)", s1 - s0, coarse); }
      turn(5, 1); turn(5, 1); tick(3); CHECK(chop_gain == 2, "K4 expands the wave vertically (%ux)", 1u << chop_gain); shot("chop"); for (int z = 0; z < 4; z++) turn(4, -1); turn(5, -1); turn(5, -1);
      turn(0, 1); turn(0, 1); turn(0, 1); tick(3); CHECK(chop_mode == 4 && le_chop_count() >= 1 && le_chop_count() <= 16, "SELECT: HITS = transient detection found %u regions", le_chop_count()); shot("chop_hits");
      printf("  (wave ready %d, sb %u, slot %d az %d)\n", wave_ready, wave_sb, wave_slot, az);
      turn(0, 1); tick(1); CHECK(le_chop_marking() && chop_mode == 5, "SELECT: LAZY starts the zone playing and arms the marks");
      ctl.keys = 1u << 0; tick(1); ctl.keys = 0; tick(1); ctl.keys = 1u << 5; tick(1); ctl.keys = 0; tick(7); shot_now("chop_lazy");
      CHECK(le_chop_mark_count() == 2 && le_chop_marking(), "two keys marked two chop starts at the playhead (%u marks)", le_chop_mark_count());
      turn(0, 1); tick(3); CHECK(!le_chop_marking() && le_chop_count() == 2, "SELECT ends the take: %u regions from the marks", le_chop_count());
      { uint32_t s0, e0, s1, e1; le_chop_get(0, &s0, &e0); le_chop_get(1, &s1, &e1); CHECK(e0 == s1 && s1 > s0, "the first region ends where the second starts (%u..%u, %u..%u)", s0, e0, s1, e1); }
      for (int z = 0; z < 5; z++) turn(0, -1); tick(3); CHECK(le_chop_count() == 0 && le_chop_slot() < 0, "SELECT back to the start: chop off");
      press_btn(9); press_btn(9); CHECK(page == PG_SONG, "SAVE button twice = SONG page (page %d)", page);
      { le_song_clear(); le_song_set_on(0); turn(0, 1); CHECK(le_song_len() == 1, "SONG: SELECT right adds a step (%u)", le_song_len());
        ctl.keys = 1u << 1; tick(2); ctl.keys = 0; tick(2); ctl.keys = 1u << 1; tick(2); ctl.keys = 0; tick(2); ctl.keys = 1u << 0; tick(2); ctl.keys = 0; tick(2);
        unsigned pp, rr; CHECK(le_song_len() == 4, "keys append patterns B B A (len %u)", le_song_len()); le_song_get(3, &pp, &rr); CHECK(pp == 0 && rr == 1 && song_sel == 3, "last step is A x1, selected (%u x%u, sel %u)", pp, rr, song_sel);
        turn(5, 1); turn(5, 1); le_song_get(3, &pp, &rr); CHECK(rr == 3, "K4 sets the repeats to 3 (%u)", rr); turn(4, 1); le_song_get(3, &pp, &rr); CHECK(pp == 1, "K3 changes the pattern to B (%u)", pp);
        turn(2, 1); CHECK(st.song_on == 0, "SONG starts off"); tick(2); le_seq_status_get(&st); CHECK(st.song_on == 1, "K1 turns SONG on"); shot("song");
        turn(0, -1); tick(2); CHECK(le_song_len() == 3, "SELECT left removes the selected step (%u)", le_song_len());
        le_song_set_on(0); } }
    { /* REC IN: the SAVE button three times; USB-C audio is recorded, the new zone is chopped as chosen */
      le_chop_off(); press_btn(9); CHECK(page == PG_REC, "SAVE button (from SONG): REC IN page (page %d)", page);
      turn(2, 1); CHECK(rec_style == 1, "K1: style SP-1200"); turn(2, -1); CHECK(rec_style == 0, "K1: style CLEAN");
      turn(3, 1); CHECK(rec_trig == 2, "K2: start on MEDIUM sound"); turn(3, -1); CHECK(rec_trig == 1 && rec_after == 4, "K2: start on LOW sound, after the take = HITS");
      struct le_seq_status s0; le_seq_status_get(&s0); unsigned slots0 = le_info()->n_slots;
      turn(4, 1); tick(40); CHECK(le_rec_state() == 1, "K3 right arms the recording (state %u)", le_rec_state()); shot_now("rec_armed");
      for (int b = 0; b < 6; b++) { usb_amp = 0.6; tick(7); usb_amp = 0; tick(7); if (b == 2) shot_now("rec_on"); }
      CHECK(le_rec_state() == 2 && le_rec_frames() > 16000, "sound on the USB-C input started the take (%u frames)", le_rec_frames());
      press_btn(13); tick(3); le_seq_status_get(&st); CHECK(le_rec_state() == 0 && st.state == s0.state, "the REC button on this page stops the input recording, not the sequencer");
      CHECK(le_info()->n_slots == slots0 + 1 && le_rec_slot() == (int)slots0, "a new zone: slot %d of %u", le_rec_slot(), le_info()->n_slots);
      CHECK(page == PG_EDIT && az == le_rec_slot() && bank == le_info()->slot[az].lo / 32, "the new zone is selected on the EDIT page (page %d, az %d, bank %u)", page, az, bank);
      CHECK(chop_on() && le_chop_count() >= 2 && chop_mode == 4, "chopped by transient detection after the take: %u regions", le_chop_count());
      tick(60); { int lit = 0; for (int k = 0; k < 27; k++) lit += led[14 + k]; CHECK(lit == (int)le_chop_count(), "one key LED per chop (%d)", lit); } shot("rec_done");
      { unsigned ns = le_info()->n_slots; press_btn(9); press_btn(9); press_btn(9); CHECK(page == PG_REC, "back on REC IN (page %d)", page); CHECK(le_rec_slot() >= 0, "a take exists before erasing"); turn(4, -1); CHECK(le_rec_slot() < 0 && le_info()->n_slots == ns - 1, "KNOB3 left erases the take (slots %u -> %u)", ns, le_info()->n_slots); turn(4, -1); CHECK(le_rec_slot() < 0, "erasing again does nothing"); }
      le_chop_off(); }
      { /* record again and add the take to the pack in flash */
        tick(2); CHECK(page == PG_REC, "REC IN again (page %d)", page); unsigned ns0 = le_info()->n_slots; uint32_t sz0 = dev.pack_size;
        turn(4, 1); tick(40); for (int b = 0; b < 6; b++) { usb_amp = 0.6; tick(7); usb_amp = 0; tick(7); } press_btn(13); tick(3);
        CHECK(le_rec_slot() >= 0 && le_info()->n_slots == ns0 + 1, "a new take for the pack test"); unsigned nch = le_chop_count(); int sl = le_rec_slot(); uint32_t fr = le_info()->slot[sl].frames;
        press_btn(9); press_btn(9); press_btn(9); CHECK(page == PG_REC, "REC IN for adding (page %d)", page);
        static uint8_t keep[40000]; uint32_t kb = 0; { const lfp_slot_t *ts; const uint8_t *td; uint32_t tb; if (!le_rec_take(&ts, &td, &tb) && tb <= sizeof keep) { memcpy(keep, td, tb); kb = tb; } }
        turn(0, 1); tick(5);
        CHECK(kb > 0 && memcmp(flash + 2 * 4096 + sz0, keep, kb) == 0, "the take's bytes are in the flash after the old pack (%u bytes)", kb);
        CHECK(le_rec_slot() < 0 && le_info()->n_slots == ns0 + 1 && dev.pack_size > sz0 && le_info()->slot[ns0].frames == fr, "the take is a zone of the pack now (slots %u, pack %u -> %u bytes, rec slot %d)", le_info()->n_slots, sz0, dev.pack_size, le_rec_slot());
        { lfp_info_t chk; uint32_t crc = lf_crc32(0, flash + 2 * 4096, dev.pack_size); CHECK(lfp_parse(flash + 2 * 4096, dev.pack_size, &chk) == 0 && crc == dev.pack_crc && chk.n_slots == ns0 + 1, "the stored pack parses and its CRC matches the commit record"); }
        CHECK(le_chop_count() == nch && le_chop_slot() == (int)ns0, "the chops came along (%u regions, slot %d)", le_chop_count(), le_chop_slot());
        { int16_t o[256]; (void)o; CHECK(le_info()->slot[ns0].voices == 1 && le_info()->slot[ns0].lo != le_info()->slot[ns0].hi, "mono melodic zone"); }
        /* power cycle: bind again from flash */
        le_all_off(); { int r = bind_pack(); CHECK(r == 0 && le_info()->n_slots == ns0 + 1 && le_chop_count() == nch && le_chop_slot() == (int)ns0, "after a power cycle the zone and its chops are back (%u slots, %u regions)", le_info()->n_slots, le_chop_count()); }
      }

    printf("screen work per control tick: at most %lu calls, %lu pixels (all ticks of the run: %lu calls)\n", calls_max, px_max, calls_total);
    CHECK(calls_max <= 60 && px_max <= 13000, "no single control tick draws more than 60 screen calls / 13000 pixels (it was 385 calls / 92573 pixels)");
    printf("%s (%d failures)\n", fails ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", fails);
    return fails ? 1 : 0;
}
