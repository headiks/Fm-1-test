/* SPDX-License-Identifier: GPL-3.0-only */
/* Physical panel, patch editor and persistent project. Included by main.c. */
typedef struct {
 uint32_t magic;
 Patch patch[PRESET_COUNT];
 Track track[TRACKS];
 uint8_t pat[TRACKS][PAGE_STEPS],vel[TRACKS][PAGE_STEPS],pt[TRACKS];
 uint16_t tempo;
 uint8_t preset,fx,mix,swing,delay_time,feedback,drive,width,crush,downsample,tremolo,trem_rate,live_vel,transpose,backlight,arp_on,arp_order,arp_rate,arp_oct,arp_gate,sample_start,sample_end,sample_reverse,sample_level,base_note;
} LegacySettings;
/* Keep exact previous on-flash formats; new format is bounded and losslessly compressed. */
typedef struct {Track tr[TRACKS];uint8_t note[TRACKS][PAGE_STEPS],vel[TRACKS][PAGE_STEPS],sound[TRACKS],bars;} OldPattern;
typedef struct {OldPattern pat[PATTERNS];uint8_t chain[CHAIN_MAX],repeats[CHAIN_MAX],chain_len,song,saved_pattern,swing;uint16_t tempo;} OldProject;
typedef struct {LegacySettings common;OldProject slots[PROJECTS];uint8_t slot;} OldSettings;
typedef struct {LegacySettings common;uint16_t used;uint8_t slot,follow;uint8_t data[SETTINGS_MAX-sizeof(LegacySettings)-4];} Settings;
static union {Settings current;OldSettings v3;LegacySettings v2;} flash_image;
#define snapshot (flash_image.current)
_Static_assert(sizeof(Settings)==SETTINGS_MAX,"Project storage exceeds flash settings budget");
_Static_assert(sizeof(OldSettings)==8624,"v3 migration layout changed");
static uint16_t storage_used;
static void patch_default(int i){
 const Preset *p=&presets[i];
 patches[i]=(Patch){.attack=p->attack,.decay=200,.release=p->release,.engine=p->engine,.bright=p->bright,.mod=p->mod,.vib=p->vib,.noise=p->noise,.drive=p->drive,.sustain=127,.cutoff=100,.ratio=1,.lfo_rate=4,.level=110};
}
static void kit_init(void){
 for(int d=0;d<DRUM_LANES;d++){
  int i=PRESET_COUNT+d;const Preset *p=&presets[kit_source[d]];
  patches[i]=(Patch){.attack=1,.decay=200,.release=p->release,.engine=kit_engine[d],.bright=p->bright,.mod=p->mod,.noise=p->noise,.drive=p->drive,.sustain=127,.cutoff=100,.ratio=1,.lfo_rate=4,.level=105};
  if(d==7||d==8)patches[i].release=400;
  patches[i].attack=1;patches[i].level=105;patches[i].sustain=127;
  update_rates(i);
 }
}
static int allowed_patch(int t,int n){
 if(n<0||n>=PRESET_COUNT)return 0;
 if(t==DRUM_TRACK)return 0;
 int e=patches[n].engine;return t==BASS_TRACK?e==BASS&&n>=20&&n<=23:!is_drum_engine(e)&&e!=BASS;
}
static int next_patch(int t,int from,int delta){
 if(t==DRUM_TRACK)return default_sounds[0];
 int dir=delta<0?-1:1,rem=delta<0?-delta:delta,n=from;
 if(!allowed_patch(t,n))n=default_sounds[t];
 while(rem--){int j=n+dir;while(j>=0&&j<PRESET_COUNT&&!allowed_patch(t,j))j+=dir;if(j<0||j>=PRESET_COUNT)break;n=j;}
 return n;
}
static int engine_allowed(int slot,int e){
 if(slot>=20&&slot<=23)return e==BASS;
 return presets[slot].engine==BASS?e==BASS:is_drum_engine(presets[slot].engine)?is_drum_engine(e):!is_drum_engine(e)&&e!=BASS;
}
static void engine_change(int delta){
 int dir=delta<0?-1:1,rem=delta<0?-delta:delta,n=patches[selected].engine;
 while(rem--){int j=n+dir;while(j>=0&&j<=ENGINE_MAX&&!engine_allowed(selected,j))j+=dir;if(j<0||j>ENGINE_MAX)break;n=j;}
 patches[selected].engine=n;
}
static void pattern_init(Pattern *p){
 for(int t=0;t<TRACKS;t++){
  p->tr[t]=(Track){16,75,100,127,0};p->sound[t]=default_sounds[t];
  for(int j=0;j<STEPS;j++){p->note[t][j]=0;p->vel[t][j]=100;}
 }
 for(int j=0;j<STEPS;j++)p->drum_hi[j]=0;
 p->length=16;
}
static void project_init(Project *p){
 for(int n=0;n<PATTERNS;n++)pattern_init(&p->pat[n]);
 for(int n=0;n<CHAIN_MAX;n++){p->chain[n]=n%PATTERNS;p->repeats[n]=1;}
 p->chain_len=1;p->song=0;p->saved_pattern=0;p->swing=0;p->tempo=88;
}
static void project_sync(void){project.tempo=bpm;project.swing=swing;project.saved_pattern=edit_pattern;project.song=song_mode;}
static void project_open(int id){
 project_id=id;project_target=id;edit_pattern=project.saved_pattern;active_pattern=edit_pattern;
 bpm=project.tempo;swing=project.swing;song_mode=project.song;
 queued_pattern=NONE;chain_cursor=0;step_cursor=0;step_page=0;song_pos=0;bar_view=0;repeat_view=0;rec=0;panic=1;
}
static void launch(int n){
 edit_pattern=n;song_mode=0;
 if(play)queued_pattern=n;else{active_pattern=n;queued_pattern=NONE;}
}
static uint8_t message;
enum {MSG_NONE,MSG_COPIED,MSG_CLEARED,MSG_PROJECT,MSG_STOP,MSG_QUEUED,MSG_SONG};
static void pattern_execute(void){
 if(!pattern_action){launch(edit_pattern);message=MSG_QUEUED;return;}
 if(play){message=MSG_STOP;return;}
 if(pattern_action==1){project.pat[copy_target]=edit;message=MSG_COPIED;}
 else{pattern_init(&edit);message=MSG_CLEARED;}
 pattern_action=0;
}
static void project_execute(void){
 if(play||capture||keys()){message=MSG_STOP;return;}
 project_sync();
 if(project_action==1){projects[project_target]=project;message=MSG_COPIED;}
 else if(project_action==2){project_init(&projects[project_target]);message=MSG_CLEARED;}
 else message=MSG_PROJECT;
 project_open(project_target);project_action=0;
}
static void validate(void){
 for(int i=0;i<PRESET_COUNT;i++){
  Patch *p=&patches[i];
  p->engine=clamp(p->engine,0,ENGINE_MAX);if(!engine_allowed(i,p->engine))p->engine=presets[i].engine;p->attack=clamp(p->attack,1,2000);p->decay=clamp(p->decay,1,2000);p->release=clamp(p->release,1,2000);
  p->bright=clamp(p->bright,0,127);p->mod=clamp(p->mod,0,127);p->vib=clamp(p->vib,0,127);p->noise=clamp(p->noise,0,127);p->drive=clamp(p->drive,0,127);p->sustain=clamp(p->sustain,0,127);p->cutoff=clamp(p->cutoff,0,127);p->resonance=clamp(p->resonance,0,100);p->ratio=clamp(p->ratio,1,8);p->lfo_rate=clamp(p->lfo_rate,0,100);p->lfo_wave=clamp(p->lfo_wave,0,2);p->lfo_target=clamp(p->lfo_target,0,2);p->level=clamp(p->level,0,127);
  update_rates(i);
 }
 for(int q=0;q<PROJECTS;q++){
  Project *j=&projects[q];
  j->tempo=clamp(j->tempo,40,200);j->swing=clamp(j->swing,0,45);j->saved_pattern=clamp(j->saved_pattern,0,PATTERNS-1);j->song=!!j->song;
  j->chain_len=clamp(j->chain_len,1,CHAIN_MAX);
  for(int n=0;n<CHAIN_MAX;n++){j->chain[n]=clamp(j->chain[n],0,PATTERNS-1);j->repeats[n]=clamp(j->repeats[n],1,8);}
  for(int n=0;n<PATTERNS;n++){
   Pattern *a=&j->pat[n];a->length=clamp(a->length,1,STEPS);
   for(int t=0;t<TRACKS;t++){
    Track *p=&a->tr[t];p->length=clamp(p->length,1,STEPS);p->gate=clamp(p->gate,1,100);p->chance=clamp(p->chance,0,100);p->level=clamp(p->level,0,127);p->mute=!!p->mute;
    a->sound[t]=clamp(a->sound[t],0,PRESET_COUNT-1);if(!allowed_patch(t,a->sound[t]))a->sound[t]=default_sounds[t];
    for(int s=0;s<STEPS;s++){if(t)a->note[t][s]=clamp(a->note[t][s],0,127);else a->drum_hi[s]&=7;a->vel[t][s]=clamp(a->vel[t][s],1,127);}
   }
  }
 }
 bpm=clamp(bpm,40,200);selected=clamp(selected,0,PRESET_COUNT-1);fx=clamp(fx,0,127);mix=clamp(mix,0,127);swing=clamp(swing,0,45);delay_time=clamp(delay_time,1,100);feedback=clamp(feedback,0,115);master_drive=clamp(master_drive,0,127);width=clamp(width,0,127);crush=clamp(crush,0,12);downsample=clamp(downsample,1,32);tremolo=clamp(tremolo,0,127);trem_rate=clamp(trem_rate,0,100);live_vel=clamp(live_vel,1,127);transpose=clamp(transpose,0,24);backlight=clamp(backlight,0,2);
 arp_on=!!arp_on;arp_order=clamp(arp_order,0,3);arp_rate=clamp(arp_rate,0,3);arp_oct=clamp(arp_oct,1,4);arp_gate=clamp(arp_gate,1,100);
 sample_end=clamp(sample_end,1,100);sample_start=clamp(sample_start,0,sample_end-1);sample_reverse=!!sample_reverse;sample_level=clamp(sample_level,0,100);base_note=clamp(base_note,1,127);
}
#define GLOBALS(X) X(fx,fx) X(mix,mix) X(swing,swing) X(delay_time,delay_time) X(feedback,feedback) X(drive,master_drive) X(width,width) X(crush,crush) X(downsample,downsample) X(tremolo,tremolo) X(trem_rate,trem_rate) X(live_vel,live_vel) X(transpose,transpose) X(backlight,backlight) X(arp_on,arp_on) X(arp_order,arp_order) X(arp_rate,arp_rate) X(arp_oct,arp_oct) X(arp_gate,arp_gate) X(sample_start,sample_start) X(sample_end,sample_end) X(sample_reverse,sample_reverse) X(sample_level,sample_level) X(base_note,base_note)
static uint8_t saved_status;
#include "storage.h"
static void save(void){
 if(play||capture||keys()){saved_status=2;return;}
 panic=1;project_sync();LegacySettings *s=&snapshot.common;s->magic=0x44464d36;s->tempo=bpm;s->preset=selected;
 #define STORE(a,b) s->a=b;
 GLOBALS(STORE)
 #undef STORE
 for(int i=0;i<PRESET_COUNT;i++)s->patch[i]=patches[i];
 snapshot.slot=project_id;snapshot.follow=follow_page;
 int size=encode_projects();
 if(size<0){saved_status=4;return;}
 snapshot.used=size;
 for(unsigned i=size;i<sizeof(snapshot.data);i++)snapshot.data[i]=0;
 saved_status=settings_save(&snapshot,sizeof(snapshot))?3:1;
 if(saved_status==1)storage_used=sizeof(LegacySettings)+4+size;
}
static void migrate_pattern(Pattern *d,const OldPattern *p){
 pattern_init(d);d->length=clamp(p->bars,1,4)*PAGE_STEPS;
 for(int t=0;t<TRACKS;t++){d->tr[t]=p->tr[t];d->sound[t]=p->sound[t];for(int i=0;i<PAGE_STEPS;i++){d->note[t][i]=p->note[t][i];d->vel[t][i]=p->vel[t][i];}}
}
static int old_drum_lane(int n){
 if(n<0||n>=PRESET_COUNT)return -1;
 int e=patches[n].engine;
 if(e==KICK)return 0;
 if(e==SNARE)return n==38?4:1;
 if(e==HAT)return n==41?3:n==43?10:2;
 for(int d=0;d<DRUM_LANES;d++)if(e==kit_engine[d])return d;
 return -1;
}
static void migrate_roles(Pattern *p){
 Pattern old=*p;pattern_init(p);p->length=clamp(old.length,1,64);
 int bass=0,inst=2,used_drum=0;
 for(int t=0;t<TRACKS;t++){
  int n=old.sound[t];if(n>=PRESET_COUNT)continue;
  int lane=old_drum_lane(n);
  if(lane>=0){
   if(old.tr[t].mute)continue;
   if(!used_drum){p->tr[0]=old.tr[t];p->tr[0].length=p->length;used_drum=1;}
   int len=clamp(old.tr[t].length,1,64);
   for(int i=0;i<STEPS;i++){int j=i<p->length?i%len:i;if(!old.note[t][j])continue;
    uint16_t m=drum_mask(p,i);if(!m||old.vel[t][j]>p->vel[0][i])p->vel[0][i]=old.vel[t][j];
    drum_set(p,i,m|(1u<<lane));
   }
  }else if(patches[n].engine==BASS){
   if(!bass){p->tr[1]=old.tr[t];p->sound[1]=n;for(int i=0;i<STEPS;i++){p->note[1][i]=old.note[t][i];p->vel[1][i]=old.vel[t][i];}bass=1;}
  }else if(inst<4){
   p->tr[inst]=old.tr[t];p->sound[inst]=n;for(int i=0;i<STEPS;i++){p->note[inst][i]=old.note[t][i];p->vel[inst][i]=old.vel[t][i];}inst++;
  }
 }
}
static void restore(void){
 LegacySettings *s=&snapshot.common;
 int loaded=!settings_load(&snapshot,sizeof(snapshot));
 int v6=loaded&&s->magic==0x44464d36&&snapshot.used<=sizeof(snapshot.data)&&decode_projects(0,1);
 int v4=loaded&&s->magic==0x44464d34&&snapshot.used<=sizeof(snapshot.data)&&decode_projects(0,0);
 int v3=0;
 if(!v6&&!v4)v3=!settings_load(&flash_image.v3,sizeof(OldSettings))&&s->magic==0x44464d33;
 if(v6||v4||v3||(!settings_load(&flash_image.v2,sizeof(LegacySettings))&&s->magic==0x44464d32)){
  selected=s->preset;
  #define LOAD(a,b) b=s->a;
  GLOBALS(LOAD)
  #undef LOAD
  for(int i=0;i<PRESET_COUNT;i++)patches[i]=s->patch[i];
  if(v6||v4){decode_projects(1,v6);project_id=clamp(snapshot.slot,0,PROJECTS-1);follow_page=!!snapshot.follow;storage_used=sizeof(LegacySettings)+4+snapshot.used;}
  else if(v3){
   for(int q=0;q<PROJECTS;q++){
    Project *d=&projects[q];const OldProject *p=&flash_image.v3.slots[q];project_init(d);
    for(int n=0;n<PATTERNS;n++)migrate_pattern(&d->pat[n],&p->pat[n]);
    for(int n=0;n<CHAIN_MAX;n++){d->chain[n]=p->chain[n];d->repeats[n]=p->repeats[n];}
    d->chain_len=p->chain_len;d->song=p->song;d->saved_pattern=p->saved_pattern;d->swing=p->swing;d->tempo=p->tempo;
   }
   project_id=clamp(flash_image.v3.slot,0,PROJECTS-1);
  }else{
   project_id=0;edit_pattern=0;project_init(&projects[0]);
   for(int t=0;t<TRACKS;t++){tracks[t]=s->track[t];track_preset[t]=s->pt[t];for(int i=0;i<PAGE_STEPS;i++){notes[t][i]=s->pat[t][i];velocity[t][i]=s->vel[t][i];}}
   project.tempo=s->tempo;project.swing=s->swing;
  }
  if(!v6)for(int q=0;q<PROJECTS;q++)for(int n=0;n<PATTERNS;n++)migrate_roles(&projects[q].pat[n]);
  validate();project_open(project_id);
 }
}
static int drum_engine(int t){return t==DRUM_TRACK;}
static int step_on(int t,int s){return t?!!notes[t][s]:!!(drum_mask(&edit,s)&(1u<<drum_lane));}
/* F3–G5 at default octave 3; shift the entire 27-key window, never wrap pitch classes. */
#define ROLL_MAX_OCT ((127-(KEY_FIRST_NOTE-36)-(KEY_COUNT-1))/12)
static int roll_base(void){return KEY_FIRST_NOTE+12*((int)roll_oct-3);}
static uint8_t roll_pitch(int k){return roll_base()+k;}
static void pitch_label(char *b,int n){static const char *names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};const char *name=names[n%12];*b++=*name++;if(*name)*b++=*name;*b++='0'+n/12-1;*b=0;}
static uint8_t audition_note(void){return current_track==DRUM_TRACK?drum_notes[drum_lane]:notes[current_track][step_cursor]?notes[current_track][step_cursor]:roll_pitch(0);}
static uint8_t audition_patch(void){return current_track==DRUM_TRACK?PRESET_COUNT+drum_lane:track_preset[current_track];}
/* Physical keys are ordered chromatically by the SDK, not by white-key position. */
static const uint8_t white_keys[16]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static const uint8_t black_keys[11]={1,3,5,8,10,13,15,17,20,22,25};
static int white_step(int k){for(int i=0;i<16;i++)if(white_keys[i]==k)return i;return -1;}
static int black_command(int k){for(int i=0;i<11;i++)if(black_keys[i]==k)return i;return -1;}
static uint32_t shift_since;
static uint8_t shift_down,shift_used,pad_key=NONE,pad_edited,pad_project,pad_pattern,pad_track,pad_step;
static struct {uint8_t valid,slot,pattern,track,step,note,vel,hi;} undo_step;
static int step_context(void){return page==SEQ&&(bank<3||bank==7);}
static int grid_input(void){return rec&&step_context()&&(bank!=7||drum_engine(current_track));}
static void remember_step(void){
 undo_step.valid=1;undo_step.slot=project_id;undo_step.pattern=edit_pattern;undo_step.track=current_track;undo_step.step=step_cursor;
 undo_step.note=notes[current_track][step_cursor];undo_step.vel=velocity[current_track][step_cursor];undo_step.hi=edit.drum_hi[step_cursor];
}
static void undo_note(void){
 if(!undo_step.valid||undo_step.slot!=project_id||undo_step.pattern!=edit_pattern)return;
 current_track=undo_step.track;step_cursor=undo_step.step;step_page=step_cursor/PAGE_STEPS;follow_page=0;
 uint8_t n=notes[current_track][step_cursor],v=velocity[current_track][step_cursor];
 notes[current_track][step_cursor]=undo_step.note;velocity[current_track][step_cursor]=undo_step.vel;
 if(current_track==DRUM_TRACK){uint8_t h=edit.drum_hi[step_cursor];edit.drum_hi[step_cursor]=undo_step.hi;undo_step.hi=h;}undo_step.note=n;undo_step.vel=v;
}
static void move_page(int n){step_page=clamp(step_page+n,0,3);step_cursor=step_page*16+step_cursor%16;follow_page=0;pad_key=NONE;}
static void move_track(int n){current_track=clamp(current_track+n,0,TRACKS-1);pad_key=NONE;}
static void cursor_move(int n){step_cursor=clamp(step_cursor+n,0,63);step_page=step_cursor/16;follow_page=0;pad_key=NONE;}
static void toggle_step(void){
 remember_step();uint8_t *nt=&notes[current_track][step_cursor];
 if(current_track==DRUM_TRACK)drum_set(&edit,step_cursor,drum_mask(&edit,step_cursor)^(1u<<drum_lane));
 else *nt=*nt?0:(uint8_t)clamp(bank==7?roll_base():base_note+12*octave,1,127);
 
}
static void clear_step(void){remember_step();if(current_track==DRUM_TRACK)drum_set(&edit,step_cursor,drum_mask(&edit,step_cursor)&~(1u<<drum_lane));else notes[current_track][step_cursor]=0;}
static int pad_active(void){return pad_key!=NONE&&grid_input()&&pad_project==project_id&&pad_pattern==edit_pattern&&pad_track==current_track&&pad_step==step_cursor;}
static void shortcut(int c){
 pad_key=NONE;
 switch(c){
 case 0:move_page(-1);break;case 1:move_page(1);break;
 case 2:move_track(-1);break;case 3:move_track(1);break;
 case 4:tracks[current_track].mute^=1;break;
 case 5:clear_step();break;
 case 6:{post(1,30,audition_note(),live_vel,audition_patch());break;}
 case 7:follow_page^=1;break;case 8:undo_note();break;
 case 9:clear_step();cursor_move(1);break;
 case 10:cursor_move(-1);break;
 }
 dirty=1;
}
static int banks(void){return page==SEQ?8:page==EDIT||page==FX?3:page==ARP?2:1;}
typedef struct {const char *name; int value,lo,hi,step; const char *label;} Param;
#define PAR(label_,var,lo_,hi_,step_) do{int val=var;if(delta){var=clamp(val+delta*(step_),lo_,hi_);val=var;}return (Param){label_,val,lo_,hi_,step_,0};}while(0)
#define OPT(label_,var,lo_,hi_,names) do{int val=var;if(delta){var=clamp(val+delta,lo_,hi_);val=var;}return (Param){label_,val,lo_,hi_,1,names[val]};}while(0)
static const char *pactions[]={"LAUNCH","COPY","CLEAR"},*jactions[]={"OPEN","COPY","RESET"},*pageactions[]={"COPY","CLEAR"};
static const char *onoff[]={"OFF","ON"},*waves[]={"SINE","SQUARE","SAW"},*targets[]={"PITCH","AMP","FILTER"},*orders[]={"UP","DOWN","UP/DOWN","RANDOM"},*rates[]={"1/4","1/8","1/16","1/32"};
static Param patch_param(int delta){
 if(current_track==DRUM_TRACK){if(delta)drum_lane=clamp(drum_lane+delta,0,DRUM_LANES-1);return (Param){"DRUM LANE",drum_lane,0,DRUM_LANES-1,1,drum_codes[drum_lane]};}
 if(delta)track_preset[current_track]=next_patch(current_track,track_preset[current_track],delta);
 return (Param){"TRACK PATCH",track_preset[current_track],0,PRESET_COUNT-1,1,presets[track_preset[current_track]].name};
}
static Param roll_note_param(int delta){
 static char label[5];
 int base=roll_base(),n=notes[current_track][step_cursor],v=n>=base&&n<base+KEY_COUNT?n-base+1:0;
 if(delta){if(v||delta>0){v=clamp(v+delta,0,KEY_COUNT);notes[current_track][step_cursor]=v?base+v-1:0;}n=notes[current_track][step_cursor];}
 if(v)pitch_label(label,n);
 return (Param){"NOTE IN RANGE",v,0,KEY_COUNT,1,v?label:n?"OUT":"OFF"};
}
static Param param(int k,int delta){
 Patch *p=&patches[selected];Track *t=&tracks[current_track];int s=step_cursor;
 delta=clamp(delta,-30,30);if(play&&page==SEQ&&bank==4&&k>0){if(delta)message=MSG_STOP;delta=0;}
 if(pad_active())switch(k){
 case 0:if(current_track==DRUM_TRACK)return patch_param(delta);PAR("NOTE 0=OFF",notes[current_track][s],0,127,1);
 case 1:PAR("STEP VELOCITY",velocity[current_track][s],1,127,1);
 case 2:PAR("TRACK GATE %",t->gate,1,100,1);
 default:PAR("TRACK CHANCE",t->chance,0,100,1);
 }
 switch(page){
 case HOME: switch(k){case 0:PAR("TEMPO BPM",bpm,40,200,1);case 1:PAR("ECHO MIX",fx,0,127,3);case 2:PAR("MIX LEVEL",mix,0,127,2);default:PAR("LIVE VELOCITY",live_vel,1,127,1);}
 case EDIT:
  if(bank==0)switch(k){case 0:if(delta)engine_change(delta);return (Param){"ENGINE",p->engine,0,ENGINE_MAX,1,engines[p->engine]};case 1:PAR("BRIGHTNESS",p->bright,0,127,1);case 2:PAR("FM INDEX",p->mod,0,127,1);default:PAR("FM RATIO",p->ratio,1,8,1);}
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
  if(!bank)switch(k){case 0:PAR("TRACK LENGTH",t->length,1,64,1);case 1:PAR("SWING %",swing,0,45,1);case 2:PAR("CHANCE %",t->chance,0,100,1);default:PAR("GATE %",t->gate,1,100,1);}
  if(bank==1)switch(k){case 0:PAR("STEP 0-63",step_cursor,0,63,1);case 1:if(current_track==DRUM_TRACK)return patch_param(delta);PAR("NOTE 0=OFF",notes[current_track][s],0,127,1);case 2:PAR("STEP VELOCITY",velocity[current_track][s],1,127,1);default:if(current_track==DRUM_TRACK){int v=step_on(0,s);if(delta&&((delta>0)!=v))toggle_step();return (Param){"HIT",step_on(0,s),0,1,1,onoff[step_on(0,s)]};}PAR("NEW NOTE",base_note,1,127,1);}
  if(bank==2)switch(k){case 0:PAR("TRACK LEVEL",t->level,0,127,1);case 1:OPT("MUTE",t->mute,0,1,onoff);case 2:return patch_param(delta);default:PAR("TEMPO BPM",bpm,40,200,1);}
  if(bank==3)switch(k){case 0:PAR("PATTERN 0-15",edit_pattern,0,15,1);case 1:PAR("COPY TO 0-15",copy_target,0,15,1);case 2:OPT("ACTION",pattern_action,0,2,pactions);default:PAR("PAT LENGTH",edit.length,1,64,1);}
  if(bank==4)switch(k){case 0:PAR("SLOT 0-15",chain_cursor,0,15,1);case 1:PAR("PATTERN 0-15",project.chain[chain_cursor],0,15,1);case 2:PAR("REPEATS",project.repeats[chain_cursor],1,8,1);default:PAR("CHAIN LENGTH",project.chain_len,1,16,1);}
  if(bank==5)switch(k){case 0:PAR("PROJECT 0-2",project_target,0,2,1);case 1:OPT("ACTION",project_action,0,2,jactions);case 2:PAR("TEMPO BPM",bpm,40,200,1);default:PAR("SWING %",swing,0,45,1);}
  if(bank==6)switch(k){case 0:PAR("PAGE 0-3",step_page,0,3,1);case 1:OPT("FOLLOW",follow_page,0,1,onoff);case 2:PAR("COPY TO 0-3",page_target,0,3,1);default:OPT("ACTION",page_action,0,1,pageactions);}
  switch(k){case 0:PAR("STEP 0-63",step_cursor,0,63,1);case 1:if(current_track==DRUM_TRACK)return patch_param(delta);return roll_note_param(delta);case 2:PAR("VELOCITY",velocity[current_track][s],1,127,1);default:if(current_track==DRUM_TRACK){int v=step_on(0,s);if(delta&&((delta>0)!=v))toggle_step();return (Param){"HIT",step_on(0,s),0,1,1,onoff[step_on(0,s)]};}PAR("OCTAVE",roll_oct,0,ROLL_MAX_OCT,1);}
 case SMP:switch(k){case 0:PAR("START %",sample_start,0,sample_end-1,1);case 1:PAR("END %",sample_end,sample_start+1,100,1);case 2:OPT("REVERSE",sample_reverse,0,1,onoff);default:PAR("SAMPLE LEVEL",sample_level,0,100,1);}
 }
 return (Param){"",0,0,1,1,0};
}
#undef PAR
#undef OPT
#include "display.h"
void setup(void){
 for(int i=0;i<PRESET_COUNT;i++)patch_default(i);
 for(int q=0;q<PROJECTS;q++)project_init(&projects[q]);
 for(int i=0;i<PAGE_STEPS;i++){for(int d=0;d<3;d++)if(default_notes[d][i])drum_set(&projects[0].pat[0],i,drum_mask(&projects[0].pat[0],i)|(1u<<d));projects[0].pat[0].note[1][i]=default_notes[3][i];}
 projects[0].pat[1]=projects[0].pat[0];projects[0].pat[1].note[1][12]=43;drum_set(&projects[0].pat[1],14,drum_mask(&projects[0].pat[1],14)|1);
 projects[0].pat[2]=projects[0].pat[0];projects[0].pat[2].tr[2].mute=1;projects[0].pat[2].note[3][4]=0;
 projects[0].chain_len=3;
 restore();validate();kit_init();draw();
}
static void menu(uint8_t p){pad_key=NONE;if(page==p)bank=(bank+1)%banks();else{page=p;bank=0;}saved_status=0;message=MSG_NONE;dirty=1;}
static void sel_tap(void){
 pad_key=NONE;
  if(page==SEQ&&bank==3){if(pattern_action)undo_step.valid=0;pattern_execute();}
  else if(page==SEQ&&bank==4){if(play)message=MSG_STOP;else{song_mode=!song_mode;message=MSG_SONG;}}
  else if(page==SEQ&&bank==5){undo_step.valid=0;project_execute();}
  else if(page==SEQ&&bank==7){
   toggle_step();
  }
  else if(page==SEQ&&bank==6){
   if(play)message=MSG_STOP;
   else{
    undo_step.valid=0;
    for(int t=0;t<TRACKS;t++)for(int i=0;i<PAGE_STEPS;i++){
     int a=step_page*PAGE_STEPS+i,b=page_target*PAGE_STEPS+i;
     if(page_action){notes[t][a]=0;velocity[t][a]=100;if(!t)edit.drum_hi[a]=0;}else{notes[t][b]=notes[t][a];velocity[t][b]=velocity[t][a];if(!t)edit.drum_hi[b]=edit.drum_hi[a];}
    }
    message=page_action?MSG_CLEARED:MSG_COPIED;
   }
  }
  else{if((page==HOME||page==SEQ)&&allowed_patch(current_track,selected))track_preset[current_track]=selected;if(page==FX&&bank==2)menu(SMP);else if(page==SMP)menu(FX);else if(page!=HOME)bank=(bank+1)%banks();if(page==SEQ&&bank>=3&&bank!=7)rec=0;}
  dirty=1;
 }
static void jump_seq(int b){page=SEQ;bank=b;rec=0;pad_key=NONE;saved_status=0;message=MSG_NONE;dirty=1;}
void loop(void){
 int shift=button_held(BTN_SEL)||button_pressed(BTN_SEL);
 if(shift&&!shift_down){shift_down=1;shift_used=0;shift_since=millis();dirty=1;}
 if(!shift&&shift_down){shift_down=0;if(!shift_used&&millis()-shift_since<350)sel_tap();dirty=1;}
 int n=encoder(ENC_PRESETS);
 if(n){if(shift){shift_used=1;if(current_track==DRUM_TRACK)drum_lane=clamp(drum_lane+n,0,DRUM_LANES-1);else{selected=next_patch(current_track,track_preset[current_track],n);track_preset[current_track]=selected;}}else selected=clamp(selected+n,0,PRESET_COUNT-1);dirty=1;}
 n=encoder(ENC_SELECT);if(n){if(shift)shift_used=1;pad_key=NONE;if(page==HOME)selected=clamp(selected+n,0,PRESET_COUNT-1);else bank=clamp(bank+n,0,banks()-1);if(page==SEQ&&bank>=3&&bank!=7)rec=0;message=MSG_NONE;dirty=1;}
 n=encoder(ENC_ALGORITHM);if(n){if(shift)shift_used=1;if(page==EDIT&&!shift)engine_change(n);else{move_track(n);if(shift)selected=track_preset[current_track];}dirty=1;}
 for(int k=0;k<4;k++){n=encoder(ENC_KNOB1+k);if(n){
  message=MSG_NONE;if(shift){shift_used=1;n=clamp(n,-3,3)*8;}
  if(pad_active()){if(pad_edited!=1&&k<2)remember_step();if(k<2)pad_edited=1;else if(!pad_edited)pad_edited=2;param(k,n);}
  else{param(k,n);if(page==SEQ&&(bank==1||bank==7)&&k==0){step_page=step_cursor/PAGE_STEPS;follow_page=0;}if(page==SEQ&&bank==6&&k==0){step_cursor=step_page*PAGE_STEPS+(step_cursor%PAGE_STEPS);follow_page=0;}if(!play&&page==SEQ&&bank==3&&k==0)active_pattern=edit_pattern;}
  update_rates(selected);saved_status=0;dirty=1;
 }}
 if(shift){
  if(button_pressed(BTN_SEQ)){jump_seq(7);shift_used=1;}
  if(button_pressed(BTN_ENV)){jump_seq(1);shift_used=1;}
  if(button_pressed(BTN_EDIT)){jump_seq(2);shift_used=1;}
  if(button_pressed(BTN_LFO)){jump_seq(3);shift_used=1;}
  if(button_pressed(BTN_ARP)){jump_seq(4);shift_used=1;}
  if(button_pressed(BTN_GLO)){jump_seq(5);shift_used=1;}
  if(button_pressed(BTN_FX)){jump_seq(6);shift_used=1;}
  if(button_pressed(BTN_HOME)){page=HOME;bank=0;rec=0;pad_key=NONE;shift_used=1;dirty=1;}
  if(button_pressed(BTN_REC)){jump_seq(7);rec=1;shift_used=1;}
  if(button_pressed(BTN_PLAY)||button_pressed(BTN_SAVE)||button_pressed(BTN_OCT_UP)||button_pressed(BTN_OCT_DOWN))shift_used=1;
 }
 if(button_pressed(BTN_PLAY)){play=!play;if(!play){queued_pattern=NONE;active_pattern=edit_pattern;}dirty=1;}
 if(!shift&&button_pressed(BTN_FX))menu(FX);
 if(!shift&&button_pressed(BTN_REC)){if(button_held(BTN_FX)){capture=!capture;menu(SMP);selected=PRESET_COUNT-1;}else{rec=!rec;if(rec&&!(page==SEQ&&bank==7)){page=SEQ;bank=1;}}dirty=1;}
 if(!shift&&button_pressed(BTN_ENV))menu(ENV);
 if(!shift&&button_pressed(BTN_LFO))menu(LFO);
 if(!shift&&button_pressed(BTN_EDIT))menu(EDIT);
 
 if(!shift&&button_pressed(BTN_GLO))menu(GLO);
 if(!shift&&button_pressed(BTN_ARP))menu(ARP);
 if(!shift&&button_pressed(BTN_SEQ)){menu(SEQ);if(bank>=3&&bank!=7)rec=0;}
 int oct_move=button_pressed(BTN_OCT_UP)-button_pressed(BTN_OCT_DOWN);
 if(oct_move){if(shift&&page==SEQ&&bank==7&&current_track!=DRUM_TRACK){roll_oct=clamp(roll_oct+oct_move,0,ROLL_MAX_OCT);}else if(page==SEQ&&(bank<3||bank==6||bank==7)){move_page(oct_move);}else octave=clamp(octave+oct_move,-3,3);dirty=1;}
 if(!shift&&button_pressed(BTN_HOME)){for(int k=0;k<KEY_COUNT;k++)key_on[k]=0;page=HOME;bank=0;play=0;capture=0;rec=0;panic=1;queued_pattern=NONE;active_pattern=edit_pattern;dirty=1;}
 if(button_pressed(BTN_SAVE)){if(button_held(BTN_EDIT)){patch_default(selected);update_rates(selected);saved_status=0;}else save();dirty=1;}
 for(int k=0;k<KEY_COUNT;k++){
  int w=white_step(k),c=black_command(k);
  if(key_pressed(k)){
   if(shift)shift_used=1;
   if(shift&&step_context()){
    if(w>=0){step_cursor=step_page*16+w;follow_page=0;pad_key=NONE;}
    else if(c>=0){shortcut(c);if(c==6){key_notes[k]=audition_note();key_on[k]=2;}}
   }
   else if(page==SEQ&&bank==3&&w>=0){launch(w);dirty=1;}
   else if(page==SEQ&&bank==4&&w>=0){chain_cursor=w;dirty=1;}
   else if(grid_input()){
    if(w>=0){
     if(pad_active()&&!pad_edited)toggle_step();
     step_cursor=step_page*16+w;follow_page=0;pad_key=k;pad_edited=0;pad_project=project_id;pad_pattern=edit_pattern;pad_track=current_track;pad_step=step_cursor;
    }else if(c>=0){shortcut(c);if(c==6){key_notes[k]=audition_note();key_on[k]=2;}}
   }
   else if(page==SEQ&&bank==7&&rec){
    uint8_t nt=roll_pitch(k);remember_step();
    notes[current_track][step_cursor]=nt;velocity[current_track][step_cursor]=live_vel;key_notes[k]=nt;key_on[k]=1;
    post(1,1,nt,live_vel,track_preset[current_track]);
    step_cursor=(step_cursor+1)%STEPS;step_page=step_cursor/PAGE_STEPS;follow_page=0;
   }
   else if(!shift){
    if(page==SEQ&&bank==7){if(current_track==DRUM_TRACK){int d=white_step(k);if(d>=0&&d<DRUM_LANES){key_notes[k]=drum_notes[d];key_on[k]=2;post(1,30,key_notes[k],live_vel,PRESET_COUNT+d);}}else{key_notes[k]=roll_pitch(k);key_on[k]=1;post(1,1,key_notes[k],live_vel,track_preset[current_track]);}}
    else{key_notes[k]=clamp(KEY_FIRST_NOTE+k+12*octave+transpose-12,0,127);key_on[k]=1;post(1,1,key_notes[k],live_vel,selected);}
   }
   dirty=1;
  }
  if(key_released(k)){
   if(pad_key==k){if(pad_active()&&!pad_edited)toggle_step();pad_key=NONE;dirty=1;}
   if(key_on[k]){post(0,key_on[k]==2?30:1,key_notes[k],0,0);key_on[k]=0;dirty=1;}
  }
 }
 if(pad_key!=NONE&&!pad_active())pad_key=NONE;
 uint8_t st,d1,d2;for(int i=0;i<64&&midi_read(&st,&d1,&d2);i++){
  if(d1>127||d2>127)continue;
  uint8_t ch=st&15;
  if((st&240)==144&&d2){post(1,2+ch,d1,d2,selected);}
  else if((st&240)==128||((st&240)==144&&!d2)){post(0,2+ch,d1,0,0);}
  else if((st&240)==176){if(d1==120||d1==123)panic=1;else if(d1==7)mix=d2;else if(d1==1)patches[selected].vib=d2;else if(d1==74)patches[selected].cutoff=d2;else if(d1==91)fx=d2;dirty=1;}
  else if((st&240)==192){selected=clamp(d1,0,PRESET_COUNT-1);dirty=1;}
 }
 if(play&&follow_page&&!rec&&edit_pattern==active_pattern){uint8_t pg=step_view/PAGE_STEPS;if(step_page!=pg){step_page=pg;step_cursor=pg*PAGE_STEPS+(step_cursor%PAGE_STEPS);}}
 static uint32_t last_master=1024;uint32_t m=master_knob();if(m!=last_master){last_master=m;dirty=1;}
 if((dirty||play||voice_meter||meter_l||meter_r||page==HOME)&&millis()-last_draw>=100){last_draw=millis();last_step=step_view;draw();dirty=0;}
}
