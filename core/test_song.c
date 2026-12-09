#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "lofi_engine.h"
/* song mode: a chain of (pattern, repeats) plays in order, loops, stops cleanly, is edited only while stopped, and survives save / load */
static int16_t pcm[32000]; static int32_t b[256];
static struct le_seq_status st(void){ struct le_seq_status s; le_seq_status_get(&s); return s; }
static void run(int n){ for(int i=0;i<n;i++) le_render(b,128); }
/* run until the loop wraps (tick goes backwards); returns the pattern that plays after the wrap */
static int next_pass(void){ unsigned prev=st().tick; int guard=0; while(guard++<20000){ run(1); unsigned t=st().tick; if(t<prev) return st().pattern; prev=t; } assert(!"no wrap"); return -1; }
int main(void){
  for(int i=0;i<32000;i++) pcm[i]=(int16_t)(6000*((i/40)%2?1:-1));
  lfp_input_t in[2]={ {"kick",pcm,16000,0,LFP_NO_LOOP,53,53,53,4,0,0,0}, {"keys",pcm,32000,0,LFP_NO_LOOP,60,71,60,0,0,0,0} };
  uint32_t bytes; uint8_t*img=lfp_build_ex("s",0,0,in,2,&bytes); le_init(); assert(le_bind(img,bytes)==0);
  le_seq_set_free(0); le_seq_set_bpm(120); run(1);
  le_seq_select(0); run(1); le_seq_set_bars(1); run(1); le_seq_select(1); run(1); le_seq_set_bars(2); run(1); le_seq_select(0); run(1);

  /* chain editing */
  assert(le_song_len()==0 && le_song_append(0,2)==0 && le_song_append(1,1)==0 && le_song_len()==2);
  assert(le_song_append(LS_PATTERNS,1)==-1 && "bad pattern refused");
  assert(le_song_append(1,0)==0 && le_song_remove(2)==0 && "repeats clamp to 1 and a step can be removed");
  unsigned p,r; assert(le_song_get(0,&p,&r)==0 && p==0 && r==2); assert(le_song_get(1,&p,&r)==0 && p==1 && r==1); assert(le_song_get(2,&p,&r)==-1);
  for(unsigned i=2;i<LS_SONG_MAX;i++) assert(le_song_append(0,1)==0); assert(le_song_append(0,1)==-1 && "chain is full at LS_SONG_MAX");
  while(le_song_len()>2) assert(le_song_remove(le_song_len()-1)==0);
  assert(le_song_set(1,2,3)==0 && le_song_get(1,&p,&r)==0 && p==2 && r==3); assert(le_song_set(1,1,1)==0 && le_song_set(5,0,1)==-1);
  puts("song edit ok");

  /* with song off, PLAY loops the selected pattern as before */
  le_seq_play(); run(1); assert(st().song_run==0 && st().pattern==0);
  assert(next_pass()==0 && next_pass()==0 && next_pass()==0); le_seq_stop(); run(2); puts("song off: plain loop ok");

  /* song on: 0 x2, 1 x1, then back to the start */
  le_song_set_on(1); le_seq_select(1); run(1); le_seq_play(); run(1);
  struct le_seq_status s=st(); assert(s.song_run==1 && s.song_pos==0 && s.pattern==0 && s.song_left==2 && "song starts at step 1 whatever pattern was selected");
  int want[6]={0,1,0,0,1,0}; /* the pattern that plays after each wrap: 0 (second pass), 1, 0, 0, 1, 0 */
  for(int i=0;i<6;i++){ int got=next_pass(); printf("  pass %d -> pattern %d (step %u)\n",i+1,got,st().song_pos); assert(got==want[i]); }
  assert(le_song_append(2,1)==-1 && le_song_remove(0)==-1 && le_song_set(0,1,1)==-1 && "no edits while the chain runs");
  le_song_set_on(0); assert(st().song_on==1 && "song on/off is locked too");
  /* the loop length follows the pattern: pattern 1 is two bars */
  while(st().pattern!=1) next_pass(); run(1); assert(st().loop_ticks==768);
  puts("song playback ok");

  /* stop ends the chain; choosing a pattern ends it too */
  le_seq_stop(); run(2); assert(st().song_run==0 && st().state==LS_STOP);
  assert(le_song_remove(0)==0 && le_song_append(0,1)==0 && le_song_len()==2 && "editable again after stop");
  le_seq_play(); run(1); assert(st().song_run==1); le_seq_select(1); run(1); assert(st().song_run==0 && "picking a pattern leaves song mode"); le_seq_stop(); run(2);
  puts("song stop/select ok");

  /* empty chain with song on just loops the pattern */
  le_song_clear(); assert(le_song_len()==0); le_seq_select(0); run(1); le_seq_play(); run(1); assert(st().song_run==0 && next_pass()==0); le_seq_stop(); run(2);

  /* save / load: chain and on-flag survive; a save from an older firmware (no trailer) loads with no song */
  assert(le_song_append(1,4)==0 && le_song_append(0,2)==0 && le_song_append(1,1)==0); le_song_set_on(1);
  static uint8_t buf[8192]; unsigned n=le_seq_export(buf,sizeof buf); printf("export %u bytes\n",n);
  unsigned trailer=4+2*3; assert(buf[n-trailer]=='S' && buf[n-trailer+1]=='G' && buf[n-trailer+2]==1 && buf[n-trailer+3]==3);
  le_song_set_on(0); le_song_clear(); assert(le_seq_import(buf,n)==0);
  assert(le_song_len()==3 && st().song_on==1); assert(le_song_get(0,&p,&r)==0 && p==1 && r==4); assert(le_song_get(1,&p,&r)==0 && p==0 && r==2); assert(le_song_get(2,&p,&r)==0 && p==1 && r==1);
  assert(le_seq_import(buf,n-trailer)==0 && le_song_len()==0 && st().song_on==0 && "old save: no song");
  assert(le_seq_import(buf,n-3)!=0 && "a cut trailer is rejected");
  buf[n-1]=0; assert(le_seq_import(buf,n)!=0 && "a zero repeat count is rejected");
  puts("song save/load ok");
  puts("song mode tests passed"); return 0; }
