/* SPDX-License-Identifier: GPL-3.0-only */
#include "fm1.h"
#include "presets.h"
#define NV 12
#define DRUM_LANES 11
#define DRUM_TRACK 0
#define BASS_TRACK 1
#define TRACKS 4
#define STEPS 64
#define PAGE_STEPS 16
#define STEP_PAGES 4
#define PATTERNS 16
#define PROJECTS 3
#define CHAIN_MAX 16
#define NONE 255
#define SAMPLE_CAP 44100u
#define DELAY_CAP 11025u
#define Q 32767
typedef struct {
 uint16_t attack,decay,release;
 uint8_t engine,bright,mod,vib,noise,drive,sustain,cutoff,resonance,ratio,lfo_rate,lfo_wave,lfo_target,level;
} Patch;
typedef struct {uint8_t length,gate,chance,level,mute;} Track;
typedef struct { uint32_t phase,inc,age,pos; int32_t env,vel,lp,z; uint8_t id,note,preset,releasing,active,stage; } Voice;
typedef struct { uint8_t kind,id,note,vel,preset; } Event;
static Voice voice[NV];
static Event queue[128];
static volatile uint8_t wr,rd;
static volatile uint8_t panic, play, capture, clear_sample, selected, step_view, fx, mix=70, current_track;
static Patch patches[PRESET_COUNT+DRUM_LANES];
static uint32_t envelope_rates[PRESET_COUNT+DRUM_LANES][3];
static void update_rates(int i){
 Patch *p=&patches[i];
 envelope_rates[i][0]=8388352u/(1+p->attack*44);if(!envelope_rates[i][0])envelope_rates[i][0]=1;
 envelope_rates[i][1]=8388352u/(1+p->decay*44);if(!envelope_rates[i][1])envelope_rates[i][1]=1;
 envelope_rates[i][2]=8388352u/(1+p->release*44);if(!envelope_rates[i][2])envelope_rates[i][2]=1;
}
typedef struct {Track tr[TRACKS];uint8_t note[TRACKS][STEPS],vel[TRACKS][STEPS],sound[TRACKS],length,drum_hi[STEPS];} Pattern;
typedef struct {Pattern pat[PATTERNS];uint8_t chain[CHAIN_MAX],repeats[CHAIN_MAX],chain_len,song,saved_pattern,swing;uint16_t tempo;} Project;
static Project projects[PROJECTS];
static volatile uint8_t project_id, edit_pattern, active_pattern, queued_pattern=NONE, song_mode, song_pos, bar_view, repeat_view;
static volatile uint8_t swing=0, step_cursor, base_note=53;
static uint8_t chain_cursor, copy_target=1, pattern_action, project_target, project_action;
static uint8_t step_page, follow_page=1, page_target, page_action, roll_oct=3,drum_lane;
#define project (projects[project_id])
#define edit (project.pat[edit_pattern])
#define tracks (edit.tr)
#define notes (edit.note)
#define velocity (edit.vel)
#define track_preset (edit.sound)
static volatile uint8_t scope_pos, meter_l,meter_r, voice_meter, track_playhead[TRACKS], track_hit[TRACKS];
static volatile int16_t scope[96];
static uint8_t scope_div;
static uint8_t chain_repeat, seq_started;
static volatile uint8_t delay_time=50, feedback=42, master_drive, width=64, crush, downsample=1, tremolo, trem_rate=4;
static uint32_t effect_phase;static uint8_t hold_count;static int32_t held_sample;
static volatile uint8_t live_vel=100, transpose=12, backlight=1;
static volatile uint8_t arp_on, arp_order, arp_rate=2, arp_oct=1, arp_gate=65;
static volatile uint8_t sample_start, sample_end=100, sample_reverse, sample_level=100;
static uint8_t arp_keys[27], arp_count, arp_index;
static uint32_t arp_countdown, arp_release, gate_count[TRACKS];
static uint8_t track_step[TRACKS];
static uint32_t seq_rng=0x12345678;
static int arp_last=-1;
static uint8_t arp_was_on;
enum {HOME,EDIT,ENV,LFO,FX,GLO,ARP,SEQ,SMP};
static uint8_t page,bank;
static const char *engines[]={"FLUTE","BOW","CELLO","REED","PIANO","BASS","PAD","BELL","KICK","SNARE","HAT","NOISE","SAMPLE","TOM","RIM","RIDE","CRASH","COWBELL","CLAP","SHAKER","OPENHAT"};
static const char *pages[]={"HOME","EDIT","ENV","LFO","FX","GLOBAL","ARP","SEQ","SAMPLE"};
static volatile uint16_t bpm=88;
static const uint8_t default_sounds[TRACKS]={32,20,16,0};
static const char *drum_codes[DRUM_LANES]={"BD","SD","CH","OH","CP","RS","TM","RD","CY","CB","SH"};
static const uint8_t drum_notes[DRUM_LANES]={36,38,42,46,39,37,45,51,49,56,70};
static const uint8_t kit_engine[DRUM_LANES]={KICK,SNARE,HAT,OPENHAT,CLAP,RIM,TOM,RIDE,CRASH,COWBELL,SHAKER};
static const uint8_t kit_source[DRUM_LANES]={32,36,40,41,38,37,33,41,41,30,43};
static uint16_t drum_mask(const Pattern *p,int step){return p->note[0][step]|((uint16_t)p->drum_hi[step]<<8);}
static void drum_set(Pattern *p,int step,uint16_t mask){p->note[0][step]=mask&255;p->drum_hi[step]=(mask>>8)&7;}
static int track_has(const Pattern *p,int t,int step){return t?!!p->note[t][step]:!!drum_mask(p,step);}

static const uint8_t default_notes[TRACKS][PAGE_STEPS]={
 {36,0,0,0,0,0,36,0,36,0,0,36,0,0,0,0},
 {0,0,0,0,38,0,0,0,0,0,0,0,38,0,0,0},
 {42,0,42,0,42,0,42,42,42,0,42,0,42,0,42,0},
 {36,0,0,0,36,0,0,0,39,0,0,0,34,0,0,0}};
static volatile uint32_t sample_len;
static int16_t samples[SAMPLE_CAP] POOL, delay[DELAY_CAP] POOL;
static uint32_t delay_pos, count, rnd=12345;
static uint8_t seq_step, was_play, was_capture, decim;
static int octave, rec, dirty=1;
static uint8_t key_notes[27],key_on[27];
static uint32_t last_draw;
static uint8_t last_step=255;
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
/* Prevent PI32v2 compiler saturation folding from emitting ROM-address literals. */
static __attribute__((noinline)) int32_t clip_q(int32_t x){
 volatile int32_t sample=x;
 return clamp(sample,-Q,Q);
}
static int32_t mul(int32_t x,int32_t y){return (x*y)/32768;}
static int32_t noise(void){rnd^=rnd<<13;rnd^=rnd>>17;rnd^=rnd<<5;return (int32_t)(rnd>>16)-32768;}
static int32_t sq(uint32_t p){return p&0x80000000u? -Q:Q;}
static int32_t saw(uint32_t p){return (int32_t)(p>>16)-32768;}
static void post(uint8_t kind,uint8_t id,uint8_t note,uint8_t vel,uint8_t preset){
 uint8_t next=(wr+1)&127;
 if(next==rd){panic=1;return;}
 queue[wr]=(Event){kind,id,note,vel,preset};
 __asm__ volatile("":::"memory");wr=next;
}
static void off(uint8_t id,uint8_t note){
 for(int i=0;i<NV;i++) if(voice[i].active && voice[i].id==id && voice[i].note==note)voice[i].releasing=1;
}
static void off_track(uint8_t id){for(int i=0;i<NV;i++)if(voice[i].active&&voice[i].id==id)voice[i].releasing=1;}
static void on(uint8_t id,uint8_t note,uint8_t vel,uint8_t preset){
 if(note>127||preset>=PRESET_COUNT+DRUM_LANES||!vel)return;
 int k=0;
 for(int i=0;i<NV;i++){if(!voice[i].active){k=i;break;}if(voice[i].env<voice[k].env || (voice[i].env==voice[k].env&&voice[i].age>voice[k].age))k=i;}
 voice[k]=(Voice){.inc=note_inc(note),.vel=(int32_t)vel*258,.id=id,.note=note,.preset=preset,.active=1};
}
static int is_drum_engine(int e){return (e>=KICK&&e<=HAT)||(e>=TOM&&e<=ENGINE_MAX);}
static int32_t render(Voice *v){
 const Patch *p=&patches[v->preset];
 uint32_t a=v->age++, ph=v->phase;
 int sustain=p->sustain*258*256;
 if(v->releasing)v->env-=(int32_t)envelope_rates[v->preset][2];
 else if(!v->stage){v->env=clamp(v->env+(int32_t)envelope_rates[v->preset][0],0,Q*256);if(v->env==Q*256)v->stage=1;}
 else if(v->env>sustain)v->env=clamp(v->env-(int32_t)envelope_rates[v->preset][1],sustain,Q*256);
 else v->env=sustain;
 if(v->env<=0&&v->releasing){v->active=0;return 0;}
 uint32_t inc=v->inc;
 uint32_t lph=a*(uint32_t)(p->lfo_rate+1)*97391u;
 int32_t lfo=p->lfo_wave==1?sq(lph):p->lfo_wave==2?saw(lph):sine(lph);
 if(p->vib&&p->lfo_target==0){int32_t bend=mul(lfo,p->vib*70);int32_t delta=mul((int32_t)(inc>>8),bend)*8;inc+=(uint32_t)delta;}
 if(p->engine==KICK)inc=note_inc(28)+(a<3500u? (3500u-a)*18000u:0);
 if(p->engine==TOM&&a<3000u)inc+=(3000u-a)*8000u;
 if(p->engine==BASS&&a<1500u)inc+=(1500u-a)*6000u;
 v->phase+=inc;
 int32_t s=sine(ph+(uint32_t)(sine(ph*(uint32_t)p->ratio)*p->mod*64)),n=noise(),x=0, b=p->bright;
 switch(p->engine){
 case FLUTE:x=s+mul(sine(ph*2u),b*115)+mul(sine(ph*3u),b*40);break;
 case BOW: case CELLO:x=s/2+sine(ph*2u)/4+mul(sine(ph*3u),b*110)+mul(sine(ph*4u),b*70)+mul(sine(ph*5u),b*60)+mul(sine(ph*7u),b*45);break;
 case REED:x=s/2+mul(sq(ph),b*190)+sine(ph*3u)/5+sine(ph+(uint32_t)(a*15000u))/4;break;
 case PIANO:x=s+mul(sine(ph*2u),b*120)+mul(sine(ph*3u+(uint32_t)(sine(ph)*p->mod*128)),b*120);break;
 case BASS:x=s+mul(saw(ph),b*170)+mul(sine(ph*2u),p->mod*115);break;
 case PAD:x=s/2+sine(ph+(uint32_t)(a*27000u))/3+sine(ph-(uint32_t)(a*21000u))/3+mul(sine(ph*3u),b*60);break;
 case BELL:x=sine(ph+(uint32_t)(sine(ph*3u)*p->mod*256))/2+sine(ph*7u)/4+sine(ph*5u)/5;break;
 case KICK:x=s+mul(n,p->noise*100);break;
 case SNARE:x=mul(n,22000)+sine(ph*2u)/4;break;
 case HAT:case OPENHAT:x=(n-v->lp)/2+mul(sq(ph*11u)^sq(ph*7u),b*60);break;
 case TOM:x=s+mul(sine(ph*2u),b*65)+mul(n,p->noise*65);break;
 case RIM:x=sine(ph*5u)/2+sine(ph*11u)/4+mul(n,12000);break;
 case RIDE:x=mul(sq(ph*11u)^sq(ph*17u),12000)+sine(ph*13u)/4+(n-v->lp)/5;break;
 case CRASH:x=(n-v->lp)/2+mul(sq(ph*23u)^sq(ph*17u),9000);break;
 case COWBELL:x=sq(ph*3u)/3+sq(ph*5u)/3;break;
 case CLAP:x=mul(n,a<800u?26000:a<1800u?15000:21000);break;
 case SHAKER:x=mul(n-v->lp,10000)+mul(sine(ph*17u),b*30);break;
 case NOISE:x=n/2+mul(sine(ph*13u),p->mod*140);break;
 case SAMPLE: {
   uint32_t start=sample_len*sample_start/100,end=sample_len*sample_end/100,idx=v->pos>>16;
   if(end<=start||idx>=end-start||capture){v->active=0;return 0;}
   x=samples[sample_reverse?end-1-idx:start+idx]*sample_level/100;
   uint32_t rate=(v->inc>>5)/(note_inc(60)>>21);
   v->pos+=clamp(rate/2,1,262144);
   break;
 }
 }
 if(p->engine!=NOISE&&!is_drum_engine(p->engine))x+=mul(n,p->noise*100);
 int coef=clamp(800+b*70+p->cutoff*155+(p->lfo_target==2?mul(lfo,p->vib*90):0),400,30000);
 int32_t res=mul(clip_q(v->lp-v->z),p->resonance*180);
 v->z=v->lp;v->lp=clip_q(v->lp+mul(clamp(x-v->lp+res,-65535,65535)/2,coef)*2);
 x=v->lp;
 if(p->lfo_target==1)x=mul(x,Q-mul((lfo+Q)/2,p->vib*220));
 if(p->engine==PIANO||p->engine==BELL||is_drum_engine(p->engine)){
  uint32_t life=(uint32_t)p->release*44u+100u;
  if(a>=life){v->active=0;return 0;}
  x=mul(clip_q(x),(int32_t)((life-a)*32767u/life));
 }
 x=clip_q(x);x=clip_q(x+x*p->drive/64);
 return mul(mul(mul(x,v->env/256),v->vel),p->level*258);
}
static void arp_event(Event e){
 if(e.kind){for(int i=0;i<arp_count;i++)if(arp_keys[i]==e.note)return;if(arp_count<27)arp_keys[arp_count++]=e.note;}
 else for(int i=0;i<arp_count;i++)if(arp_keys[i]==e.note){arp_keys[i]=arp_keys[--arp_count];break;}
}
static uint8_t arp_note(void){
 uint8_t sorted[27];for(int i=0;i<arp_count;i++){int j=i;while(j&&sorted[j-1]>arp_keys[i]){sorted[j]=sorted[j-1];j--;}sorted[j]=arp_keys[i];}
 int total=arp_count*arp_oct, ix=arp_index++%total;
 if(arp_order==1)ix=total-1-ix;
 else if(arp_order==2&&total>1){ix=(arp_index-1)%(total*2-2);if(ix>=total)ix=total*2-2-ix;}
 else if(arp_order==3)ix=(int)((uint32_t)(noise()+32768)%total);
 return (uint8_t)clamp(sorted[ix%arp_count]+12*(ix/arp_count),0,127);
}
static void activate_pattern(uint8_t p){
 active_pattern=p;bar_view=0;
 for(int t=0;t<TRACKS;t++){off_track(32+t);track_step[t]=0;gate_count[t]=0;}
}
static void transport_start(void){
 count=0;seq_step=0;seq_started=0;song_pos=0;chain_repeat=0;repeat_view=0;queued_pattern=NONE;
 activate_pattern(song_mode?project.chain[0]:edit_pattern);
}
static void pattern_boundary(void){
 if(queued_pattern!=NONE){uint8_t q=queued_pattern;queued_pattern=NONE;activate_pattern(q);chain_repeat=0;repeat_view=0;return;}
 if(song_mode){
  if(++chain_repeat>=project.repeats[song_pos]){
   chain_repeat=0;song_pos=(song_pos+1)%project.chain_len;
  }
  repeat_view=chain_repeat;activate_pattern(project.chain[song_pos]);
 }else activate_pattern(active_pattern);
}
void audio(int32_t *out,uint32_t frames){
 if(panic||arp_was_on!=arp_on){for(int i=0;i<NV;i++)voice[i].active=0;rd=wr;panic=0;arp_count=0;arp_last=-1;arp_index=0;arp_countdown=0;}
 arp_was_on=arp_on;
 while(rd!=wr){__asm__ volatile("":::"memory");Event e=queue[rd];rd=(rd+1)&127;if(arp_on&&e.id==1)arp_event(e);else if(e.kind)on(e.id,e.note,e.vel,e.preset);else off(e.id,e.note);}
 if(clear_sample){sample_len=0;clear_sample=0;}
 if(capture&&!was_capture){sample_len=0;decim=0;}
 was_capture=capture;
#if FOMA_USB_AUDIO
 const int32_t *in=audio_in();
#endif
 if(play&&!was_play)transport_start();
 if(!play&&was_play){for(int t=0;t<TRACKS;t++){off_track(32+t);gate_count[t]=0;track_hit[t]=0;}}
 was_play=play;
 uint32_t peak_l=0,peak_r=0;
 for(uint32_t f=0;f<frames;f++){
#if FOMA_USB_AUDIO
  if(capture&&in&&sample_len<SAMPLE_CAP){if(!(decim++&1))samples[sample_len++]=(int16_t)clamp((in[f*2]+in[f*2+1])/2,-32767,32767);}
#endif
  if(arp_on){
   if(arp_release&&!--arp_release&&arp_last>=0){off(31,arp_last);arp_last=-1;}
   if(!arp_count){if(arp_last>=0)off(31,arp_last);arp_last=-1;arp_countdown=0;arp_index=0;}
   else if(!arp_countdown){if(arp_last>=0)off(31,arp_last);arp_last=arp_note();on(31,arp_last,live_vel,selected);
    static const uint8_t divs[]={1,2,4,8};arp_countdown=SAMPLE_RATE*60u/(bpm*divs[arp_rate]);arp_release=arp_countdown*arp_gate/100;}
   if(arp_countdown)arp_countdown--;
  }
  if(play){
   for(int t=0;t<TRACKS;t++)if(gate_count[t]&&!--gate_count[t])off_track(32+t);
   if(count==0){
    if(seq_started&&(seq_step>=project.pat[active_pattern].length||(queued_pattern!=NONE&&!(seq_step%PAGE_STEPS)))){pattern_boundary();seq_step=0;}
    uint8_t st=seq_step;step_view=st;bar_view=st/PAGE_STEPS;seq_started=1;
    const Pattern *p=&project.pat[active_pattern];
    uint32_t beat=(SAMPLE_RATE*60u)/(4u*bpm);
    count=beat+(st&1?-(int32_t)(beat*swing/100):(int32_t)(beat*swing/100));
    for(int t=0;t<TRACKS;t++){
     off_track(32+t);uint8_t ts=track_step[t]%p->tr[t].length,nt=p->note[t][ts];track_playhead[t]=ts;track_hit[t]=0;
     seq_rng^=seq_rng<<13;seq_rng^=seq_rng>>17;seq_rng^=seq_rng<<5;
     if(track_has(p,t,ts)&&!p->tr[t].mute&&seq_rng%100<p->tr[t].chance){
      uint8_t vel=p->vel[t][ts]*p->tr[t].level/127;
      if(t==DRUM_TRACK){uint16_t mask=drum_mask(p,ts);for(int d=0;d<DRUM_LANES;d++)if(mask&(1u<<d))on(32+t,drum_notes[d],vel,PRESET_COUNT+d);}
      else on(32+t,nt,vel,p->sound[t]);
      gate_count[t]=count*p->tr[t].gate/100;track_hit[t]=p->vel[t][ts];
     }
     track_step[t]=(ts+1)%p->tr[t].length;
    }
    seq_step=st+1;
   }count--;
  }
  int32_t sum=0;for(int i=0;i<NV;i++)if(voice[i].active)sum+=render(&voice[i])/5;
  int32_t dry=clip_q(sum);
  dry=clip_q(dry+dry*master_drive/64);
  if(!hold_count){held_sample=(dry/(1<<crush))*(1<<crush);hold_count=downsample;}
  hold_count--;dry=held_sample;
  effect_phase+=(uint32_t)(trem_rate+1)*97391u;
  if(tremolo)dry=mul(dry,Q-mul((sine(effect_phase)+Q)/2,tremolo*220));
  uint32_t distance=1+(uint32_t)delay_time*(DELAY_CAP-1)/100;
  uint32_t tap=delay_pos+DELAY_CAP-distance;if(tap>=DELAY_CAP)tap-=DELAY_CAP;
  int32_t wet=delay[tap];
  delay[delay_pos]=(int16_t)clip_q(dry/2+wet*feedback/128);if(++delay_pos>=DELAY_CAP)delay_pos=0;
  int32_t l=clip_q(dry+wet*fx/128)*mix/128;
  int32_t r=clip_q(dry+wet*fx*(128-width)/16384)*mix/128;
  out[f*2]+=l;out[f*2+1]+=r;
  uint32_t al=l<0?-l:l,ar=r<0?-r:r;if(al>peak_l)peak_l=al;if(ar>peak_r)peak_r=ar;
  if(++scope_div==16){scope_div=0;scope[scope_pos]=(int16_t)l;if(++scope_pos==96)scope_pos=0;}
 }
 uint8_t ml=peak_l>>8,mr=peak_r>>8;
 meter_l=ml>meter_l?ml:(meter_l>1?meter_l-1:0);meter_r=mr>meter_r?mr:(meter_r>1?meter_r-1:0);
 uint8_t voices=0;for(int i=0;i<NV;i++)voices+=voice[i].active;voice_meter=voices;
}
#include "controls.h"
