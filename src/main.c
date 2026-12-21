/* SPDX-License-Identifier: GPL-3.0-only */
#include "fm1.h"
#include "presets.h"
#define NV 12
#define TRACKS 4
#define STEPS 16
#define SAMPLE_CAP 44100u
#define DELAY_CAP 11025u
#define Q 32767
typedef struct { uint32_t phase,inc,age,pos; int32_t env,vel,lp; uint16_t attack,release; uint8_t id,note,preset,releasing,active; } Voice;
typedef struct { uint8_t kind,id,note,vel,preset; } Event;
static Voice voice[NV];
static Event queue[128];
static volatile uint8_t wr,rd;
static volatile uint8_t panic, play, capture, clear_sample, selected, step_view, fx, mix=70, current_track;
static volatile uint16_t bpm=88;
static volatile uint8_t track_preset[TRACKS]={32,36,40,20};
static volatile uint8_t notes[TRACKS][STEPS]={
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
 if(note>127||preset>=PRESET_COUNT||!vel)return;
 int k=0;
 for(int i=0;i<NV;i++){if(!voice[i].active){k=i;break;}if(voice[i].env<voice[k].env || (voice[i].env==voice[k].env&&voice[i].age>voice[k].age))k=i;}
 const Preset *p=&presets[preset];
 voice[k]=(Voice){.inc=note_inc(note),.vel=(int32_t)vel*258,.id=id,.note=note,.preset=preset,.attack=(uint16_t)clamp(32768/(1+p->attack*44),1,32767),.release=(uint16_t)clamp(32768/(1+p->release*44),1,32767),.active=1};
}
static int32_t render(Voice *v){
 const Preset *p=&presets[v->preset];
 uint32_t a=v->age++, ph=v->phase;
 if(v->releasing)v->env-=v->release;else v->env=clamp(v->env+v->attack,0,Q);
 if(v->env<=0&&v->releasing){v->active=0;return 0;}
 uint32_t inc=v->inc;
 if(p->vib){int32_t lfo=sine(a*486957u); int32_t bend=mul(lfo,p->vib*50);int32_t delta=mul((int32_t)(inc>>8),bend)*8;inc+=(uint32_t)delta;}
 if(p->engine==KICK)inc=note_inc(28)+(a<3500u? (3500u-a)*18000u:0);
 if(p->engine==BASS&&a<1500u)inc+=(1500u-a)*6000u;
 v->phase+=inc;
 int32_t s=sine(ph),n=noise(),x=0, b=p->bright;
 switch(p->engine){
 case FLUTE:x=s+mul(sine(ph*2u),b*115)+mul(sine(ph*3u),b*40);break;
 case BOW: case CELLO:x=s/2+sine(ph*2u)/4+mul(sine(ph*3u),b*110)+mul(sine(ph*4u),b*70)+mul(sine(ph*5u),b*60)+mul(sine(ph*7u),b*45);break;
 case REED:x=s/2+mul(sq(ph),b*190)+sine(ph*3u)/5+sine(ph+(uint32_t)(a*15000u))/4;break;
 case PIANO:x=s+mul(sine(ph*2u),b*120)+mul(sine(ph*3u+(uint32_t)(sine(ph)*p->mod*128)),b*120);if(a>2200u){v->env-=v->env>5000?6:1;if(v->env<0)v->env=0;}break;
 case BASS:x=s+mul(saw(ph),b*170)+mul(sine(ph*2u),p->mod*115);break;
 case PAD:x=s/2+sine(ph+(uint32_t)(a*27000u))/3+sine(ph-(uint32_t)(a*21000u))/3+mul(sine(ph*3u),b*60);break;
 case BELL:x=sine(ph+(uint32_t)(sine(ph*3u)*p->mod*256))/2+sine(ph*7u)/4+sine(ph*5u)/5;break;
 case KICK:x=s+mul(n,p->noise*100);break;
 case SNARE:x=mul(n,22000)+sine(ph*2u)/4;break;
 case HAT:x=(n-v->lp)/2+mul(sq(ph*11u)^sq(ph*7u),b*60);break;
 case NOISE:x=n/2+mul(sine(ph*13u),p->mod*140);break;
 case SAMPLE: {
   uint32_t idx=v->pos>>16;
   if(idx>=sample_len||capture){v->active=0;return 0;}
   x=samples[idx];uint32_t rate=(note_inc(v->note)>>5)/(note_inc(60)>>21);
   v->pos+=clamp(rate/2,1,262144);
   break;
 }
 }
 if(p->engine!=NOISE&&p->engine!=HAT&&p->engine!=SNARE)x+=mul(n,p->noise*100);
 int coef=clamp(1100+b*200,1000,30000);
 v->lp+=mul(clamp(x-v->lp,-65535,65535)/2,coef)*2;
 x=v->lp;
 if(p->engine==PIANO||p->engine==BELL||p->engine==KICK||p->engine==SNARE||p->engine==HAT){
  uint32_t life=(uint32_t)p->release*44u+100u;
  if(a>=life){v->active=0;return 0;}
  x=mul(clamp(x,-Q,Q),(int32_t)((life-a)*Q/life));
 }
 x=clamp(x,-Q,Q);x=clamp(x+x*p->drive/64,-Q,Q);
 return mul(mul(x,v->env),v->vel);
}
void audio(int32_t *out,uint32_t frames){
 if(panic){for(int i=0;i<NV;i++)voice[i].active=0;rd=wr;panic=0;}
 while(rd!=wr){__asm__ volatile("":::"memory");Event e=queue[rd];rd=(rd+1)&127;if(e.kind)on(e.id,e.note,e.vel,e.preset);else off(e.id,e.note);}
 if(clear_sample){sample_len=0;clear_sample=0;}
 if(capture&&!was_capture){sample_len=0;decim=0;}
 was_capture=capture;
#if FOMA_USB_AUDIO
 const int32_t *in=audio_in();
#endif
 if(play&&!was_play){count=0;seq_step=0;}
 if(!play&&was_play){for(int t=0;t<TRACKS;t++)off_track(32+t);}
 was_play=play;
 for(uint32_t f=0;f<frames;f++){
#if FOMA_USB_AUDIO
  if(capture&&in&&sample_len<SAMPLE_CAP){if(!(decim++&1))samples[sample_len++]=(int16_t)clamp((in[f*2]+in[f*2+1])/2,-32767,32767);}
#endif
  if(play){
   if(count==0){uint8_t st=seq_step;step_view=st;
    for(int t=0;t<TRACKS;t++){off_track(32+t);uint8_t nt=notes[t][st];if(nt)on(32+t,nt,100,track_preset[t]);}
    seq_step=(st+1)&15;count=(SAMPLE_RATE*60u)/(4u*bpm);
   }count--;
  }
  int32_t sum=0;for(int i=0;i<NV;i++)if(voice[i].active)sum+=render(&voice[i])/5;
  int32_t dry=clamp(sum,-Q,Q);int32_t wet=delay[delay_pos];
  delay[delay_pos]=(int16_t)clamp(dry/2+wet/3,-Q,Q);if(++delay_pos>=DELAY_CAP)delay_pos=0;
  /* Keep division power-of-two and clamp before master scaling; avoids PI32v2 ROM-range constants from saturation folding. */
  int32_t mixed=clamp(dry+wet*fx/128,-Q,Q);
  int32_t y=mixed*mix/128;
  out[f*2]+=y;out[f*2+1]+=y;
 }
}
typedef struct {uint32_t magic;uint8_t pat[TRACKS][STEPS],pt[TRACKS];uint16_t tempo;uint8_t preset,fx,mix;} Settings;
static void save(void){
 if(play||capture||keys())return;
 panic=1;Settings s={.magic=0x44464d31,.tempo=bpm,.preset=selected,.fx=fx,.mix=mix};
 for(int t=0;t<TRACKS;t++){s.pt[t]=track_preset[t];for(int i=0;i<STEPS;i++)s.pat[t][i]=notes[t][i];}
 settings_save(&s,sizeof(s));
}
static void draw(void){
 char b[12];uint16_t accent=RGB(240,110,86),muted=RGB(136,146,153);
 rect(0,0,240,240,RGB(14,17,20));text(12,9,"DARK FM",accent,FONT_BIG);
 text(12,51,presets[selected].name,WHITE,FONT_SMALL);
 format_int(b,bpm);text(12,76,b,WHITE,FONT_SMALL);text(47,76,"BPM",muted,FONT_SMALL);
 text(145,76,play?"PLAY":"STOP",accent,FONT_SMALL);
 for(int t=0;t<TRACKS;t++){int y=106+t*23;format_int(b,t+1);text(8,y,b,t==current_track?accent:muted,FONT_SMALL);
 for(int i=0;i<STEPS;i++)rect(29+i*13,y+2,11,14,notes[t][i]?(i==step_view&&play?WHITE:accent):(i==step_view&&play?muted:RGB(41,49,56)));}
 text(12,203,rec?"EDIT STEPS":capture?"CAPTURE USB": "SEL SOUND / PLAY",muted,FONT_SMALL);
 text(12,220,"FX+REC: SAMPLE",muted,FONT_SMALL);
}
void setup(void){
 Settings s;
 if(!settings_load(&s,sizeof(s))&&s.magic==0x44464d31){
  bpm=clamp(s.tempo,40,200);selected=clamp(s.preset,0,PRESET_COUNT-1);fx=clamp(s.fx,0,127);mix=clamp(s.mix,0,127);
  for(int t=0;t<TRACKS;t++){track_preset[t]=clamp(s.pt[t],0,PRESET_COUNT-1);for(int i=0;i<STEPS;i++)notes[t][i]=clamp(s.pat[t][i],0,127);}
 }
 draw();
}
void loop(void){
 int n=encoder(ENC_PRESETS)+encoder(ENC_SELECT);if(n){selected=clamp(selected+n,0,PRESET_COUNT-1);dirty=1;}
 n=encoder(ENC_ALGORITHM);if(n){current_track=clamp(current_track+n,0,TRACKS-1);dirty=1;}
 n=encoder(ENC_KNOB1);if(n){bpm=clamp(bpm+n,40,200);dirty=1;}
 n=encoder(ENC_KNOB2);if(n){fx=clamp(fx+n*3,0,127);dirty=1;}
 n=encoder(ENC_KNOB3);if(n){mix=clamp(mix+n*3,0,127);dirty=1;}
 if(button_pressed(BTN_SEL)){track_preset[current_track]=selected;dirty=1;}
 if(button_pressed(BTN_PLAY)){play=!play;dirty=1;}
 if(button_pressed(BTN_REC)){if(button_held(BTN_FX)){capture=!capture;dirty=1;}else{rec=!rec;dirty=1;}}
 if(button_pressed(BTN_OCT_UP))octave=clamp(octave+1,-3,3);
 if(button_pressed(BTN_OCT_DOWN))octave=clamp(octave-1,-3,3);
 if(button_pressed(BTN_HOME)){play=0;capture=0;rec=0;panic=1;dirty=1;}
 if(button_pressed(BTN_SAVE))save();
 for(int k=0;k<KEY_COUNT;k++){
  if(key_pressed(k)){
   if(rec&&k<STEPS){notes[current_track][k]=notes[current_track][k]?0:(uint8_t)clamp(KEY_FIRST_NOTE+12*octave,1,127);dirty=1;}
   else{key_notes[k]=clamp(KEY_FIRST_NOTE+k+12*octave,0,127);key_on[k]=1;post(1,1,key_notes[k],100,selected);}
  }
  if(key_released(k)&&key_on[k]){key_on[k]=0;post(0,1,key_notes[k],0,0);}
 }
 uint8_t st,d1,d2;for(int i=0;i<64&&midi_read(&st,&d1,&d2);i++){
  if(d1>127||d2>127)continue;
  uint8_t ch=st&15;
  if((st&240)==144&&d2){post(1,2+ch,d1,d2,selected);}
  else if((st&240)==128||((st&240)==144&&!d2)){post(0,2+ch,d1,0,0);}
  else if((st&240)==176&&(d1==120||d1==123)){panic=1;}
  else if((st&240)==192){selected=clamp(d1,0,PRESET_COUNT-1);dirty=1;}
 }
 if((dirty||(play&&step_view!=last_step))&&millis()-last_draw>=100){last_draw=millis();last_step=step_view;draw();dirty=0;}
}
