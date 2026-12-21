/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "../src/main.c"
static uint32_t now, held, pressed, kp, kr;
static int turns[ENC_COUNT];
static unsigned char flash[SETTINGS_MAX];static uint32_t flashlen;
uint32_t millis(void){return now;}
uint32_t keys(void){return 0;}
uint32_t master_knob(void){return 700;}
void led_key(int k,int on){(void)k;(void)on;}
void led_button(int k,int on){(void)k;(void)on;}
void led_backlight(int level){(void)level;}
int key_pressed(int k){return !!(kp&(1u<<k));}
int key_released(int k){return !!(kr&(1u<<k));}
int button_pressed(int b){return !!(pressed&(1u<<b));}
int button_held(int b){return !!(held&(1u<<b));}
int32_t encoder(int e){int n=turns[e];turns[e]=0;return n;}
int midi_read(uint8_t *s,uint8_t *d,uint8_t *v){(void)s;(void)d;(void)v;return 0;}
int settings_load(void *p,uint32_t n){if(n!=flashlen)return -1;memcpy(p,flash,n);return 0;}
int settings_save(const void *p,uint32_t n){assert(n<=sizeof(flash));memcpy(flash,p,n);flashlen=n;return 0;}
void rect(int a,int b,int c,int d,uint16_t e){assert(a>=0&&b>=0&&c>=0&&d>=0&&a+c<=240&&b+d<=240);(void)e;}
void line(int a,int b,int c,int d,uint16_t e){assert(a>=0&&a<240&&b>=0&&b<240&&c>=0&&c<240&&d>=0&&d<240);(void)e;}
int text(int a,int b,const char *c,uint16_t d,int e){(void)a;(void)b;(void)c;(void)d;(void)e;return 0;}
void format_int(char *b,int32_t n){snprintf(b,12,"%d",n);}
int32_t sine(uint32_t p){return (int32_t)(32767*sin((double)p*6.283185307179586/4294967296.0));}
uint32_t note_inc(int n){return (uint32_t)(440*pow(2,(n-69)/12.0)*4294967296.0/44100);}
static int32_t input[512];
const int32_t *audio_in(void){return input;}
static int32_t block[512];
static long energy(void){long s=0;memset(block,0,sizeof(block));audio(block,256);for(int i=0;i<512;i++){assert(block[i]>=-32767&&block[i]<=32767);s+=abs(block[i]);}return s;}
static void tick(void){now+=101;loop();pressed=kp=kr=0;}
static void press(int b){uint32_t prev=held;held|=1u<<b;pressed=1u<<b;tick();held=prev;tick();}
static void keytap(int k){kp=1u<<k;tick();kr=1u<<k;tick();}
static void turn(int e,int n){turns[e]=n;tick();}
static void check_controls(void){
 press(BTN_HOME);turn(ENC_PRESETS,-100);assert(selected==0);turn(ENC_SELECT,1);assert(selected==1);
 turn(ENC_ALGORITHM,1);assert(current_track==1);press(BTN_SEL);assert(track_preset[1]==1);
 press(BTN_ENV);assert(page==ENV);int a=patches[1].attack;turn(ENC_KNOB1,1);assert(patches[1].attack==a+5);
 int d=patches[1].decay;turn(ENC_KNOB2,1);assert(patches[1].decay==d+5);
 turn(ENC_KNOB3,-5);assert(patches[1].sustain==122);turn(ENC_KNOB4,1);assert(patches[1].release==presets[1].release+5);
 press(BTN_EDIT);turn(ENC_ALGORITHM,1);assert(patches[1].engine==BOW);turn(ENC_SELECT,1);assert(bank==1);turn(ENC_KNOB2,20);assert(patches[1].resonance==20);
 press(BTN_LFO);turn(ENC_KNOB3,1);turn(ENC_KNOB4,1);assert(patches[1].lfo_wave==1&&patches[1].lfo_target==1);
 press(BTN_FX);turn(ENC_KNOB1,5);turn(ENC_KNOB2,5);turn(ENC_KNOB3,5);turn(ENC_KNOB4,5);assert(fx==5&&delay_time==55&&feedback==47&&width==69);
 press(BTN_FX);turn(ENC_KNOB2,8);turn(ENC_KNOB3,4);assert(crush==8&&downsample==5);
 press(BTN_FX);turn(ENC_KNOB1,12);assert(tremolo==12);press(BTN_SEL);assert(page==SMP);turn(ENC_KNOB3,1);assert(sample_reverse==1);
 press(BTN_GLO);turn(ENC_KNOB3,2);turn(ENC_KNOB4,1);assert(transpose==14&&backlight==2);
 press(BTN_OCT_UP);assert(octave==1);press(BTN_OCT_DOWN);assert(octave==0);
 press(BTN_ARP);turn(ENC_KNOB1,1);turn(ENC_KNOB4,1);assert(arp_on&&arp_oct==2);energy();kp=1;tick();energy();assert(arp_count==1&&arp_last>=0);kr=1;tick();energy();assert(!arp_count);
 turn(ENC_KNOB1,-1);energy();
 press(BTN_SEQ);turn(ENC_KNOB1,-4);turn(ENC_KNOB2,10);turn(ENC_KNOB3,-25);turn(ENC_KNOB4,-10);assert(tracks[1].length==12&&swing==10&&tracks[1].chance==75&&tracks[1].gate==65);
 press(BTN_REC);assert(rec&&bank==1);keytap(white_keys[2]);assert(notes[1][2]!=0&&step_cursor==2);
 turn(ENC_KNOB2,2);turn(ENC_KNOB3,-10);assert(notes[1][2]==base_note+2&&velocity[1][2]==90);
 press(BTN_PLAY);assert(play);press(BTN_SAVE);assert(saved_status==2);press(BTN_HOME);assert(!play&&!rec);press(BTN_SAVE);assert(saved_status==1);
 patches[1].attack=1;tracks[1].length=16;crush=0;restore();validate();assert(patches[1].attack==a+5&&tracks[1].length==12&&crush==8);
 held=1u<<BTN_EDIT;press(BTN_SAVE);held=0;assert(patches[1].attack==presets[1].attack);
 held=1u<<BTN_FX;press(BTN_REC);held=0;assert(capture&&page==SMP);held=1u<<BTN_FX;press(BTN_REC);held=0;assert(!capture);
 // Stress all editor ranges and actual audio with extreme parameters.
 for(int p=0;p<=SMP;p++){page=p;for(bank=0;bank<banks();bank++)for(int k=0;k<4;k++){for(int j=0;j<90;j++)param(k,30);for(int j=0;j<90;j++)param(k,-30);}}
 validate();panic=1;energy();for(int i=0;i<NV;i++)post(1,1,50+i,127,1);for(int j=0;j<100;j++)energy();
 puts("PASS: all panel buttons, seven encoders, ADSR, filter, FM, effects, arp note lifecycle, track and step edits, save/restore, patch reset, bounds");
}
static void boundary(void){count=0;seq_step=(uint8_t)((bar_view+1)*16);seq_started=1;energy();}
static void check_projects(void){
 press(BTN_HOME);project_open(0);edit_pattern=0;active_pattern=0;project.pat[1].length=16;project.pat[2].length=16;
 page=SEQ;bank=3;turn(ENC_KNOB1,1);assert(edit_pattern==1&&active_pattern==1);
 // Editing a different pattern does not change playing pattern; pad launch is quantized.
 press(BTN_PLAY);energy();assert(active_pattern==1);
 turn(ENC_KNOB1,1);assert(edit_pattern==2&&active_pattern==1);
 keytap(white_keys[2]);assert(queued_pattern==2&&active_pattern==1);
 boundary();assert(active_pattern==2&&queued_pattern==NONE);
 press(BTN_HOME);energy();page=SEQ;bank=3;copy_target=5;pattern_action=1;press(BTN_SEL);
 assert(project.pat[5].note[0][0]==edit.note[0][0]&&project.pat[5].tr[2].mute==edit.tr[2].mute);
 pattern_action=2;press(BTN_SEL);assert(!populated(&project.pat[2])&&populated(&project.pat[5]));
 // 2 bars x 2 repeats followed by a one-bar second clip, then loop.
 project.chain_len=2;project.chain[0]=5;project.chain[1]=0;project.repeats[0]=2;project.repeats[1]=1;project.pat[5].length=32;
 page=SEQ;bank=4;song_mode=0;press(BTN_SEL);assert(song_mode);press(BTN_PLAY);energy();
 assert(active_pattern==5&&song_pos==0&&bar_view==0);
 boundary();assert(active_pattern==5&&bar_view==1);
 boundary();assert(active_pattern==5&&repeat_view==1&&bar_view==0);
 boundary();assert(active_pattern==5&&bar_view==1);
 boundary();assert(active_pattern==0&&song_pos==1);
 boundary();assert(active_pattern==5&&song_pos==0);
 int old=project.chain_len;turn(ENC_KNOB4,1);assert(project.chain_len==old);
 press(BTN_HOME);energy();
 // Slot copy, isolation, per-project tempo, persistence and v2 migration.
 bpm=123;page=SEQ;bank=5;project_target=1;project_action=1;press(BTN_SEL);
 assert(project_id==1&&bpm==123&&projects[1].pat[5].length==32);
 projects[1].pat[5].note[0][0]=77;assert(projects[0].pat[5].note[0][0]!=77);
 bpm=151;press(BTN_SAVE);assert(saved_status==1&&flashlen==sizeof(Settings));
 projects[1].pat[5].note[0][0]=0;restore();assert(project_id==1&&bpm==151&&projects[1].pat[5].note[0][0]==77);
 project_target=0;project_action=0;press(BTN_SEL);assert(project_id==0&&bpm==123);
 // all displays, extreme parameters and graph bounds
 for(int p=0;p<=SMP;p++){page=p;for(bank=0;bank<banks();bank++)draw();}
 LegacySettings old_data={.magic=0x44464d32,.tempo=91,.preset=4};
 for(int i=0;i<PRESET_COUNT;i++)old_data.patch[i]=patches[i];
 for(int t=0;t<TRACKS;t++){old_data.track[t]=(Track){16,75,100,127,0};old_data.pt[t]=default_sounds[t];for(int i=0;i<PAGE_STEPS;i++)old_data.vel[t][i]=100;}
 old_data.pat[0][0]=63;settings_save(&old_data,sizeof(old_data));restore();assert(project_id==0&&bpm==91&&notes[0][0]==63&&selected==4);
 printf("PASS: %d projects x %d patterns; beat-boundary launch, chain bars/repeats/loop, copy/clear, isolation, migration, all display bounds; settings %zu/%u bytes\n",PROJECTS,PATTERNS,sizeof(Settings),SETTINGS_MAX);
}
static void check_64(void){
 press(BTN_HOME);project_open(0);edit_pattern=0;active_pattern=0;current_track=0;pattern_init(&edit);edit.length=64;
 tracks[0].length=64;notes[0][63]=48;velocity[0][63]=87;
 press(BTN_PLAY);energy();assert(step_view==0);
 for(int i=1;i<64;i++){count=0;energy();assert(step_view==i&&track_playhead[0]==i);}
 assert(track_hit[0]==87);count=0;energy();assert(step_view==0);
 edit.length=7;for(int i=0;i<9;i++){count=0;energy();assert(step_view<7);}
 press(BTN_HOME);energy();edit.length=64;
 press(BTN_REC);for(int i=0;i<3;i++)press(BTN_OCT_UP);assert(step_page==3);
 keytap(white_keys[14]);assert(notes[0][62]!=0&&step_cursor==62);
 turn(ENC_KNOB1,1);assert(step_cursor==63&&step_page==3);
 press(BTN_HOME);page=SEQ;bank=6;page_target=1;page_action=0;press(BTN_SEL);assert(notes[0][31]==48&&velocity[0][31]==87);
 page_action=1;press(BTN_SEL);assert(!notes[0][63]&&notes[0][31]==48);
 // Restore full dense 64-step rows losslessly, including inactive step velocity.
 for(int i=0;i<STEPS;i++){notes[0][i]=i+1;velocity[0][i]=128-i-1;}notes[0][23]=0;
 save();assert(saved_status==1&&flashlen==SETTINGS_MAX);unsigned used=storage_used;
 notes[0][63]=1;velocity[0][23]=1;restore();assert(notes[0][63]==64&&velocity[0][23]==104&&notes[0][23]==0);
 // A full-capacity random-like project cannot fit; never write over the previous save.
 for(int q=0;q<PROJECTS;q++)for(int n=0;n<PATTERNS;n++)for(int t=0;t<TRACKS;t++)for(int i=0;i<STEPS;i++){projects[q].pat[n].note[t][i]=(i*17+n)%127+1;projects[q].pat[n].vel[t][i]=(i*11+t)%127+1;}
 save();assert(saved_status==4&&storage_used==used);restore();assert(notes[0][63]==64);
 // v3 exact old layout migration, length in bars converted to 16ths.
 static OldSettings old3;old3.common.magic=0x44464d33;old3.common.preset=3;old3.slot=1;
 for(int q=0;q<PROJECTS;q++){OldProject *p=&old3.slots[q];p->tempo=99;p->saved_pattern=5;p->chain_len=1;p->repeats[0]=1;for(int n=0;n<PATTERNS;n++){p->pat[n].bars=4;for(int t=0;t<TRACKS;t++){p->pat[n].tr[t]=(Track){16,75,100,127,0};for(int i=0;i<16;i++)p->pat[n].vel[t][i]=100;}}}
 old3.slots[1].pat[5].note[2][15]=92;old3.slots[1].pat[5].vel[2][15]=73;settings_save(&old3,sizeof(old3));restore();
 assert(project_id==1&&edit_pattern==5&&edit.length==64&&notes[2][15]==92&&velocity[2][15]==73&&notes[2][16]==0&&velocity[2][63]==100);
 printf("PASS: 64 steps, variable length, pages/REC/copy/clear, lossless compressed save, overflow preserves save, exact v3 migration; example %u/%u bytes\n",used,SETTINGS_MAX);
}
static void check_roll(void){
 press(BTN_HOME);project_open(0);page=SEQ;bank=7;current_track=3;track_preset[3]=16;step_cursor=48;step_page=3;roll_oct=3;follow_page=0;
 press(BTN_REC);assert(rec&&bank==7);kp=1;tick();assert(notes[3][48]==53&&step_cursor==49);kr=1;tick();
 press(BTN_REC);assert(!rec);press(BTN_SEL);assert(notes[3][49]==48);
 current_track=0;track_preset[0]=41;patch_default(41);assert(drum_engine(0)&&!strcmp(drum_code(0),"OH")&&drum_note(0)==46);press(BTN_REC);keytap(white_keys[15]);assert(notes[0][63]==46);keytap(white_keys[15]);assert(!notes[0][63]);draw();
 press(BTN_HOME);energy();
 patch_default(0);mix=100;master_drive=0;fx=0;crush=0;downsample=1;for(int e=TOM;e<=ENGINE_MAX;e++){patches[0].engine=e;patches[0].attack=1;patches[0].release=180;patches[0].level=110;update_rates(0);panic=1;energy();post(1,1,45,110,0);long sum=0;for(int i=0;i<8;i++)sum+=energy();assert(sum>1000);}
 puts("PASS: piano roll step input, percussion staff toggles, CH/OH and extended drum engines");
}
static void check_navigation(void){
 press(BTN_HOME);project_open(0);current_track=0;pattern_init(&edit);edit.length=64;tracks[0].length=64;patch_default(32);track_preset[0]=32;
 // SEL is a modifier on hold, not an accidental patch assignment or action.
 selected=16;held=1u<<BTN_SEL;pressed=held;tick();assert(shift_down&&track_preset[0]==32);for(int i=0;i<4;i++)tick();held=0;tick();assert(track_preset[0]==32);held=1u<<BTN_SEL;pressed=held;tick();
 press(BTN_SEQ);assert(page==SEQ&&bank==7&&!rec);held=0;tick();assert(!shift_down&&notes[0][0]==0&&track_preset[0]==32);
 held=1u<<BTN_SEL;pressed=held;tick();press(BTN_ENV);held=0;tick();assert(bank==1);
 press(BTN_REC);assert(rec);for(int i=0;i<16;i++){assert(white_step(white_keys[i])==i);keytap(white_keys[i]);assert(notes[0][i]==36);}
 // Black keys aren't notes in grid mode: page, track, mute, clear, audition, follow, undo.
 keytap(black_keys[1]);assert(step_page==1);
 keytap(white_keys[15]);assert(notes[0][31]==36);
 kp=1u<<white_keys[15];tick();assert(pad_active());turn(ENC_KNOB2,-10);assert(velocity[0][31]==90);kr=1u<<white_keys[15];tick();assert(notes[0][31]==36&&velocity[0][31]==90);
 keytap(black_keys[8]);assert(notes[0][31]==36&&velocity[0][31]==100);
 keytap(black_keys[5]);assert(!notes[0][31]);keytap(black_keys[8]);assert(notes[0][31]==36);
 keytap(black_keys[3]);assert(current_track==1);keytap(black_keys[4]);assert(tracks[1].mute);
 // Shift + white jumps cursor without toggling any note; shift+presets directly assigns.
 held=1u<<BTN_SEL;pressed=held;tick();keytap(white_keys[4]);assert(step_cursor==20&&!notes[1][20]);turn(ENC_PRESETS,1);assert(track_preset[1]==37);held=0;tick();assert(bank==1&&notes[1][20]==0);
 press(BTN_PLAY);energy();held=1u<<BTN_SEL;pressed=held;tick();press(BTN_HOME);held=0;tick();assert(page==HOME&&play);
 press(BTN_HOME);assert(!play);
 puts("PASS: physical white/black keys, deferred SEL, direct pages, held step edit, undo, mute, live navigation");
}
int main(void){
 setup();
 assert(PRESET_COUNT==49);
 for(int p=0;p<48;p++){
  panic=1;fx=0;selected=p;post(1,1,60,110,p); /* panic discards queue: clear first */
  energy();post(1,1,60,110,p);
  long total=0;for(int j=0;j<40;j++)total+=energy();
  assert(total>1000);
  post(0,1,60,0,0);for(int j=0;j<260;j++)energy();
  for(int j=0;j<NV;j++)assert(!voice[j].active);
 }
 panic=1;energy();for(int i=0;i<512;i++)input[i]=1500;
 capture=1;for(int i=0;i<400;i++)energy();assert(sample_len==SAMPLE_CAP);
 capture=0;energy();post(1,1,60,100,48);assert(energy()>0);
 panic=1;energy();play=1;for(int i=0;i<500;i++)energy();assert(step_view!=0);play=0;energy();
 for(int i=0;i<300;i++){post(1,1,60,100,0);}energy();assert(rd==wr);
 now=100;loop();puts("PASS: 48 presets, release, clipping, sample capture/playback, sequencer, queue overflow");
 check_controls();
 check_projects();
 check_64();
 check_roll();
 check_navigation();
}
