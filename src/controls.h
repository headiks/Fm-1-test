/* SPDX-License-Identifier: GPL-3.0-only */
/* Physical panel, patch editor and persistent project. Included by main.c. */
typedef struct {
 uint32_t magic;
 Patch patch[PRESET_COUNT];
 Track track[TRACKS];
 uint8_t pat[TRACKS][STEPS],vel[TRACKS][STEPS],pt[TRACKS];
 uint16_t tempo;
 uint8_t preset,fx,mix,swing,delay_time,feedback,drive,width,crush,downsample,tremolo,trem_rate,live_vel,transpose,backlight,arp_on,arp_order,arp_rate,arp_oct,arp_gate,sample_start,sample_end,sample_reverse,sample_level,base_note;
} Settings;
static void patch_default(int i){
 const Preset *p=&presets[i];
 patches[i]=(Patch){.attack=p->attack,.decay=200,.release=p->release,.engine=p->engine,.bright=p->bright,.mod=p->mod,.vib=p->vib,.noise=p->noise,.drive=p->drive,.sustain=127,.cutoff=100,.ratio=1,.lfo_rate=4,.level=110};
}
static void validate(void){
 for(int i=0;i<PRESET_COUNT;i++){
  Patch *p=&patches[i];
  p->engine=clamp(p->engine,0,SAMPLE);p->attack=clamp(p->attack,1,2000);p->decay=clamp(p->decay,1,2000);p->release=clamp(p->release,1,2000);
  p->bright=clamp(p->bright,0,127);p->mod=clamp(p->mod,0,127);p->vib=clamp(p->vib,0,127);p->noise=clamp(p->noise,0,127);p->drive=clamp(p->drive,0,127);p->sustain=clamp(p->sustain,0,127);p->cutoff=clamp(p->cutoff,0,127);p->resonance=clamp(p->resonance,0,100);p->ratio=clamp(p->ratio,1,8);p->lfo_rate=clamp(p->lfo_rate,0,100);p->lfo_wave=clamp(p->lfo_wave,0,2);p->lfo_target=clamp(p->lfo_target,0,2);p->level=clamp(p->level,0,127);
  update_rates(i);
 }
 for(int t=0;t<TRACKS;t++){
  Track *p=&tracks[t];p->length=clamp(p->length,1,16);p->gate=clamp(p->gate,1,100);p->chance=clamp(p->chance,0,100);p->level=clamp(p->level,0,127);p->mute=!!p->mute;
  track_preset[t]=clamp(track_preset[t],0,PRESET_COUNT-1);
  for(int j=0;j<STEPS;j++){notes[t][j]=clamp(notes[t][j],0,127);velocity[t][j]=clamp(velocity[t][j],1,127);}
 }
 bpm=clamp(bpm,40,200);selected=clamp(selected,0,PRESET_COUNT-1);fx=clamp(fx,0,127);mix=clamp(mix,0,127);swing=clamp(swing,0,45);delay_time=clamp(delay_time,1,100);feedback=clamp(feedback,0,115);master_drive=clamp(master_drive,0,127);width=clamp(width,0,127);crush=clamp(crush,0,12);downsample=clamp(downsample,1,32);tremolo=clamp(tremolo,0,127);trem_rate=clamp(trem_rate,0,100);live_vel=clamp(live_vel,1,127);transpose=clamp(transpose,0,24);backlight=clamp(backlight,0,2);
 arp_on=!!arp_on;arp_order=clamp(arp_order,0,3);arp_rate=clamp(arp_rate,0,3);arp_oct=clamp(arp_oct,1,4);arp_gate=clamp(arp_gate,1,100);
 sample_end=clamp(sample_end,1,100);sample_start=clamp(sample_start,0,sample_end-1);sample_reverse=!!sample_reverse;sample_level=clamp(sample_level,0,100);base_note=clamp(base_note,1,127);
}
#define GLOBALS(X) X(fx,fx) X(mix,mix) X(swing,swing) X(delay_time,delay_time) X(feedback,feedback) X(drive,master_drive) X(width,width) X(crush,crush) X(downsample,downsample) X(tremolo,tremolo) X(trem_rate,trem_rate) X(live_vel,live_vel) X(transpose,transpose) X(backlight,backlight) X(arp_on,arp_on) X(arp_order,arp_order) X(arp_rate,arp_rate) X(arp_oct,arp_oct) X(arp_gate,arp_gate) X(sample_start,sample_start) X(sample_end,sample_end) X(sample_reverse,sample_reverse) X(sample_level,sample_level) X(base_note,base_note)
static uint8_t saved_status;
static void save(void){
 if(play||capture||keys()){saved_status=2;return;}
 panic=1;Settings s={.magic=0x44464d32,.tempo=bpm,.preset=selected};
 #define STORE(a,b) s.a=b;
 GLOBALS(STORE)
 #undef STORE
 for(int i=0;i<PRESET_COUNT;i++)s.patch[i]=patches[i];
 for(int t=0;t<TRACKS;t++){s.track[t]=tracks[t];s.pt[t]=track_preset[t];for(int i=0;i<STEPS;i++){s.pat[t][i]=notes[t][i];s.vel[t][i]=velocity[t][i];}}
 saved_status=settings_save(&s,sizeof(s))?3:1;
}
static void restore(void){
 Settings s;
 if(!settings_load(&s,sizeof(s))&&s.magic==0x44464d32){
  bpm=s.tempo;selected=s.preset;
  #define LOAD(a,b) b=s.a;
  GLOBALS(LOAD)
  #undef LOAD
  for(int i=0;i<PRESET_COUNT;i++)patches[i]=s.patch[i];
  for(int t=0;t<TRACKS;t++){tracks[t]=s.track[t];track_preset[t]=s.pt[t];for(int i=0;i<STEPS;i++){notes[t][i]=s.pat[t][i];velocity[t][i]=s.vel[t][i];}}
 }
}
static int banks(void){return page==EDIT||page==SEQ||page==FX?3:page==ARP?2:1;}
typedef struct {const char *name; int value,lo,hi,step; const char *label;} Param;
#define PAR(label_,var,lo_,hi_,step_) do{int val=var;if(delta){var=clamp(val+delta*(step_),lo_,hi_);val=var;}return (Param){label_,val,lo_,hi_,step_,0};}while(0)
#define OPT(label_,var,lo_,hi_,names) do{int val=var;if(delta){var=clamp(val+delta,lo_,hi_);val=var;}return (Param){label_,val,lo_,hi_,1,names[val]};}while(0)
static const char *onoff[]={"OFF","ON"},*waves[]={"SINE","SQUARE","SAW"},*targets[]={"PITCH","AMP","FILTER"},*orders[]={"UP","DOWN","UP/DOWN","RANDOM"},*rates[]={"1/4","1/8","1/16","1/32"};
static Param param(int k,int delta){
 Patch *p=&patches[selected];Track *t=&tracks[current_track];int s=step_cursor;
 delta=clamp(delta,-30,30);
 switch(page){
 case HOME: switch(k){case 0:PAR("TEMPO BPM",bpm,40,200,1);case 1:PAR("ECHO MIX",fx,0,127,3);case 2:PAR("MIX LEVEL",mix,0,127,2);default:PAR("LIVE VELOCITY",live_vel,1,127,1);}
 case EDIT:
  if(bank==0)switch(k){case 0:OPT("ENGINE",p->engine,0,SAMPLE,engines);case 1:PAR("BRIGHTNESS",p->bright,0,127,1);case 2:PAR("FM INDEX",p->mod,0,127,1);default:PAR("FM RATIO",p->ratio,1,8,1);}
  if(bank==1)switch(k){case 0:PAR("CUTOFF",p->cutoff,0,127,1);case 1:PAR("RESONANCE",p->resonance,0,100,1);case 2:PAR("NOISE",p->noise,0,127,1);default:PAR("DRIVE",p->drive,0,127,1);}
  switch(k){case 0:PAR("PATCH LEVEL",p->level,0,127,1);case 1:PAR("BRIGHTNESS",p->bright,0,127,1);case 2:PAR("FM INDEX",p->mod,0,127,1);default:PAR("DRIVE",p->drive,0,127,1);}
 case ENV:switch(k){case 0:PAR("ATTACK ms",p->attack,1,2000,5);case 1:PAR("DECAY ms",p->decay,1,2000,5);case 2:PAR("SUSTAIN",p->sustain,0,127,1);default:PAR("RELEASE ms",p->release,1,2000,5);}
 case LFO:switch(k){case 0:PAR("RATE x0.1Hz",p->lfo_rate,0,100,1);case 1:PAR("DEPTH",p->vib,0,127,1);case 2:OPT("WAVE",p->lfo_wave,0,2,waves);default:OPT("TARGET",p->lfo_target,0,2,targets);}
 case FX:
  if(!bank)switch(k){case 0:PAR("ECHO MIX",fx,0,127,1);case 1:PAR("TIME %250ms",delay_time,1,100,1);case 2:PAR("FEEDBACK",feedback,0,115,1);default:PAR("STEREO WIDTH",width,0,127,1);}
  if(bank==1)switch(k){case 0:PAR("MASTER DRIVE",master_drive,0,127,1);case 1:PAR("BIT CRUSH",crush,0,12,1);case 2:PAR("DOWNSAMPLE",downsample,1,32,1);default:PAR("MIX LEVEL",mix,0,127,1);}
  switch(k){case 0:PAR("TREMOLO",tremolo,0,127,1);case 1:PAR("RATE x0.1Hz",trem_rate,0,100,1);case 2:PAR("ECHO MIX",fx,0,127,1);default:PAR("FEEDBACK",feedback,0,115,1);}
 case GLO:switch(k){case 0:PAR("MIX LEVEL",mix,0,127,1);case 1:PAR("VELOCITY",live_vel,1,127,1);case 2:PAR("TRANSPOSE +12",transpose,0,24,1);default:PAR("LED LIGHT",backlight,0,2,1);}
 case ARP:
  if(!bank)switch(k){case 0:OPT("ARP",arp_on,0,1,onoff);case 1:OPT("ORDER",arp_order,0,3,orders);case 2:OPT("RATE",arp_rate,0,3,rates);default:PAR("OCTAVES",arp_oct,1,4,1);}
  switch(k){case 0:PAR("GATE %",arp_gate,1,100,1);case 1:PAR("TEMPO BPM",bpm,40,200,1);case 2:PAR("VELOCITY",live_vel,1,127,1);default:OPT("ARP",arp_on,0,1,onoff);}
 case SEQ:
  if(!bank)switch(k){case 0:PAR("LENGTH",t->length,1,16,1);case 1:PAR("SWING %",swing,0,45,1);case 2:PAR("CHANCE %",t->chance,0,100,1);default:PAR("GATE %",t->gate,1,100,1);}
  if(bank==1)switch(k){case 0:PAR("STEP 0-15",step_cursor,0,15,1);case 1:PAR("NOTE 0=OFF",notes[current_track][s],0,127,1);case 2:PAR("STEP VELOCITY",velocity[current_track][s],1,127,1);default:PAR("NEW STEP NOTE",base_note,1,127,1);}
  switch(k){case 0:PAR("TRACK LEVEL",t->level,0,127,1);case 1:OPT("MUTE",t->mute,0,1,onoff);case 2:PAR("TRACK PATCH",track_preset[current_track],0,PRESET_COUNT-1,1);default:PAR("TEMPO BPM",bpm,40,200,1);}
 case SMP:switch(k){case 0:PAR("START %",sample_start,0,sample_end-1,1);case 1:PAR("END %",sample_end,sample_start+1,100,1);case 2:OPT("REVERSE",sample_reverse,0,1,onoff);default:PAR("SAMPLE LEVEL",sample_level,0,100,1);}
 }
 return (Param){"",0,0,1,1,0};
}
#undef PAR
#undef OPT
static void draw(void){
 char b[12];uint16_t accent=RGB(240,110,86),muted=RGB(136,146,153);
 rect(0,0,240,240,RGB(14,17,20));text(9,8,"DARK FM",accent,FONT_BIG);
 text(9,43,presets[selected].name,WHITE,FONT_SMALL);text(9,62,pages[page],accent,FONT_SMALL);
 format_int(b,bank+1);text(80,62,b,muted,FONT_SMALL);text(96,62,"/",muted,FONT_SMALL);format_int(b,banks());text(105,62,b,muted,FONT_SMALL);
 text(145,62,play?"PLAY":"STOP",accent,FONT_SMALL);
 for(int k=0;k<4;k++){
  Param p=param(k,0);int y=84+k*25;
  format_int(b,k+1);text(8,y,b,accent,FONT_SMALL);text(26,y,p.name,WHITE,FONT_SMALL);
  format_int(b,p.value);text(p.label?166:192,y,p.label?p.label:b,WHITE,FONT_SMALL);
  int w=202*(p.value-p.lo)/(p.hi-p.lo?p.hi-p.lo:1);
  rect(26,y+17,202,3,RGB(40,48,53));rect(26,y+17,w,3,accent);
 }
 if(page==SEQ||rec){for(int i=0;i<STEPS;i++)rect(8+i*14,187,12,12,notes[current_track][i]?(play&&i==step_view?WHITE:accent):(i==step_cursor?muted:RGB(41,49,56)));}
 else {text(9,187,"TRACK",muted,FONT_SMALL);format_int(b,current_track+1);text(58,187,b,WHITE,FONT_SMALL);text(82,187,"OCT",muted,FONT_SMALL);format_int(b,octave);text(114,187,b,WHITE,FONT_SMALL);text(143,187,"VOL",muted,FONT_SMALL);format_int(b,master_knob()*100/1023);text(177,187,b,WHITE,FONT_SMALL);}
 const char *hint=saved_status==1?"SAVED":saved_status==2?"STOP TO SAVE":saved_status==3?"SAVE ERROR":capture?"CAPTURE USB":rec?"REC: FIRST 16 KEYS":page==SMP?"FX+REC: USB CAPTURE":"SEL / SELECT: PAGE";
 text(8,215,hint,muted,FONT_SMALL);
 led_backlight(backlight);
 for(int i=0;i<BTN_COUNT;i++)led_button(i,(i==BTN_PLAY&&play)||(i==BTN_REC&&rec)||(i==BTN_ARP&&arp_on)||(i==BTN_ENV&&page==ENV)||(i==BTN_LFO&&page==LFO)||(i==BTN_EDIT&&page==EDIT)||(i==BTN_FX&&(page==FX||page==SMP))||(i==BTN_GLO&&page==GLO)||(i==BTN_SEQ&&page==SEQ));
 for(int i=0;i<KEY_COUNT;i++)led_key(i,(rec&&i<STEPS&&notes[current_track][i])||key_on[i]);
}
void setup(void){
 for(int i=0;i<PRESET_COUNT;i++)patch_default(i);
 for(int t=0;t<TRACKS;t++){tracks[t]=(Track){16,75,100,127,0};for(int i=0;i<STEPS;i++)velocity[t][i]=100;}
 restore();validate();draw();
}
static void menu(uint8_t p){if(page==p)bank=(bank+1)%banks();else{page=p;bank=0;}saved_status=0;dirty=1;}
void loop(void){
 int n=encoder(ENC_PRESETS);if(n){selected=clamp(selected+n,0,PRESET_COUNT-1);dirty=1;}
 n=encoder(ENC_SELECT);if(n){if(page==HOME)selected=clamp(selected+n,0,PRESET_COUNT-1);else bank=clamp(bank+n,0,banks()-1);dirty=1;}
 n=encoder(ENC_ALGORITHM);if(n){if(page==EDIT)patches[selected].engine=clamp(patches[selected].engine+n,0,SAMPLE);else current_track=clamp(current_track+n,0,TRACKS-1);dirty=1;}
 for(int k=0;k<4;k++){n=encoder(ENC_KNOB1+k);if(n){param(k,n);update_rates(selected);saved_status=0;dirty=1;}}
 if(button_pressed(BTN_SEL)){if(page==HOME||page==SEQ)track_preset[current_track]=selected;if(page==FX&&bank==2)menu(SMP);else if(page==SMP)menu(FX);else if(page!=HOME)bank=(bank+1)%banks();dirty=1;}
 if(button_pressed(BTN_PLAY)){play=!play;dirty=1;}
 if(button_pressed(BTN_FX))menu(FX);
 if(button_pressed(BTN_REC)){if(button_held(BTN_FX)){capture=!capture;menu(SMP);selected=PRESET_COUNT-1;}else{rec=!rec;if(rec){page=SEQ;bank=1;}}dirty=1;}
 if(button_pressed(BTN_ENV))menu(ENV);
 if(button_pressed(BTN_LFO))menu(LFO);
 if(button_pressed(BTN_EDIT))menu(EDIT);
 
 if(button_pressed(BTN_GLO))menu(GLO);
 if(button_pressed(BTN_ARP))menu(ARP);
 if(button_pressed(BTN_SEQ))menu(SEQ);
 if(button_pressed(BTN_OCT_UP)){octave=clamp(octave+1,-3,3);dirty=1;}
 if(button_pressed(BTN_OCT_DOWN)){octave=clamp(octave-1,-3,3);dirty=1;}
 if(button_pressed(BTN_HOME)){page=HOME;bank=0;play=0;capture=0;rec=0;panic=1;dirty=1;}
 if(button_pressed(BTN_SAVE)){if(button_held(BTN_EDIT)){patch_default(selected);update_rates(selected);saved_status=0;}else save();dirty=1;}
 for(int k=0;k<KEY_COUNT;k++){
  if(key_pressed(k)){
   if(rec&&k<STEPS){step_cursor=k;notes[current_track][k]=notes[current_track][k]?0:(uint8_t)clamp(base_note+12*octave,1,127);dirty=1;}
   else{key_notes[k]=clamp(KEY_FIRST_NOTE+k+12*octave+transpose-12,0,127);key_on[k]=1;post(1,1,key_notes[k],live_vel,selected);dirty=1;}
  }
  if(key_released(k)&&key_on[k]){key_on[k]=0;post(0,1,key_notes[k],0,0);dirty=1;}
 }
 uint8_t st,d1,d2;for(int i=0;i<64&&midi_read(&st,&d1,&d2);i++){
  if(d1>127||d2>127)continue;
  uint8_t ch=st&15;
  if((st&240)==144&&d2){post(1,2+ch,d1,d2,selected);}
  else if((st&240)==128||((st&240)==144&&!d2)){post(0,2+ch,d1,0,0);}
  else if((st&240)==176){if(d1==120||d1==123)panic=1;else if(d1==7)mix=d2;else if(d1==1)patches[selected].vib=d2;else if(d1==74)patches[selected].cutoff=d2;else if(d1==91)fx=d2;dirty=1;}
  else if((st&240)==192){selected=clamp(d1,0,PRESET_COUNT-1);dirty=1;}
 }
 static uint32_t last_master=1024;uint32_t m=master_knob();if(m!=last_master){last_master=m;dirty=1;}
 if((dirty||(play&&step_view!=last_step))&&millis()-last_draw>=100){last_draw=millis();last_step=step_view;draw();dirty=0;}
}
