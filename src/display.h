/* SPDX-License-Identifier: GPL-3.0-only */
/* Original 240x240 UI; all graphs reflect the actual C engine state. */
#define BG RGB(12,17,20)
#define TILE RGB(25,34,38)
#define GRID RGB(42,54,59)
#define MUTED RGB(145,162,165)
#define ACC RGB(246,140,109)
#define GREEN RGB(101,221,176)
#define BLUE RGB(116,173,237)
static const uint16_t colors[TRACKS]={RGB(250,142,111),RGB(239,197,105),RGB(107,201,216),RGB(158,145,240)};
static void number(int x,int y,int n,uint16_t c){char b[12];format_int(b,n);text(x,y,b,c,FONT_SMALL);}
static void clipped(int x,int y,const char *s,int len,uint16_t c){
 char b[31];int n=0;while(n<len&&n<30&&s[n]){b[n]=s[n];n++;}b[n]=0;text(x,y,b,c,FONT_SMALL);
}
static void outline(int x,int y,int w,int h,uint16_t c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
static int populated(const Pattern *p){for(int t=0;t<TRACKS;t++)for(int s=0;s<STEPS;s++)if(p->note[t][s])return 1;return 0;}
static void graph_grid(int x,int y,int w,int h){
 rect(x,y,w,h,TILE);for(int i=1;i<4;i++){rect(x+i*w/4,y,1,h,GRID);rect(x,y+i*h/4,w,1,GRID);}
}
static void track_grid(void){
 for(int t=0;t<TRACKS;t++){
  int y=50+t*16;uint16_t c=colors[t];const Pattern *p=&edit;
  rect(4,y,48,14,t==current_track?c:TILE);
  number(8,y-1,t+1,t==current_track?BG:c);
  clipped(24,y-1,engines[patches[p->sound[t]].engine],3,t==current_track?BG:MUTED);
  for(int s=0;s<STEPS;s++){
   int x=56+s*11;uint16_t base=s<p->tr[t].length?GRID:TILE;
   rect(x,y,9,13,base);
   if(p->note[t][s]){int h=2+p->vel[t][s]*10/127;rect(x,y+13-h,9,h,p->tr[t].mute?MUTED:c);}
   if(play&&edit_pattern==active_pattern&&s==track_playhead[t])outline(x,y,9,13,WHITE);
   else if(rec&&t==current_track&&s==step_cursor)outline(x,y,9,13,ACC);
  }
  if(p->tr[t].mute)rect(4,y+11,48,2,MUTED);
 }
}
static void meter(int x,const char *name,int val){
 text(x,114,name,MUTED,FONT_SMALL);rect(x+15,120,92,6,GRID);
 int w=92*val/127;if(w)rect(x+15,120,w,6,val>113?ACC:GREEN);
}
static void pattern_grid(void){
 for(int n=0;n<PATTERNS;n++){
  int x=4+(n%8)*29,y=50+(n/8)*30;uint16_t c=populated(&project.pat[n])?TILE:BG;
  rect(x,y,27,27,c);outline(x,y,27,27,GRID);
  number(x+3,y+1,n,WHITE);
  if(populated(&project.pat[n]))rect(x+3,y+20,21,3,BLUE);
  if(n==edit_pattern)outline(x,y,27,27,ACC);
  if(n==active_pattern&&play){rect(x+19,y+3,5,5,GREEN);outline(x,y,27,27,GREEN);}
  if(n==queued_pattern)rect(x+3,y+24,21,2,WHITE);
 }
 text(4,113,"EDIT",ACC,FONT_SMALL);number(45,113,edit_pattern,WHITE);
 text(77,113,"PLAY",GREEN,FONT_SMALL);number(118,113,active_pattern,WHITE);
 text(150,113,"NEXT",MUTED,FONT_SMALL);if(queued_pattern!=NONE)number(191,113,queued_pattern,WHITE);else text(191,113,"--",WHITE,FONT_SMALL);
}
static void chain_grid(void){
 for(int n=0;n<CHAIN_MAX;n++){
  int x=4+(n%8)*29,y=50+(n/8)*30;
  rect(x,y,27,27,n<project.chain_len?TILE:BG);outline(x,y,27,27,GRID);
  number(x+2,y,project.chain[n],n<project.chain_len?WHITE:MUTED);
  number(x+2,y+12,project.repeats[n],BLUE);
  if(n==chain_cursor)outline(x,y,27,27,ACC);
  if(play&&song_mode&&n==song_pos)outline(x,y,27,27,GREEN);
 }
 text(4,113,song_mode?"SONG ON":"SONG OFF",song_mode?GREEN:MUTED,FONT_SMALL);text(92,113,"REPEAT",MUTED,FONT_SMALL);number(149,113,repeat_view+1,WHITE);
}
static void project_grid(void){
 for(int n=0;n<PROJECTS;n++){
  int x=4+n*78,filled=0;
  for(int j=0;j<PATTERNS;j++)filled+=populated(&projects[n].pat[j]);
  rect(x,50,74,60,TILE);outline(x,50,74,60,n==project_target?ACC:GRID);
  text(x+4,53,"PRJ",MUTED,FONT_SMALL);number(x+35,53,n,WHITE);
  number(x+4,74,filled,WHITE);text(x+28,74,"/16",MUTED,FONT_SMALL);
  if(n==project_id)rect(x+4,101,66,4,GREEN);
 }
 text(4,113,"SEL: OPEN/COPY/RESET",MUTED,FONT_SMALL);
}
static void envelope_graph(void){
 const Patch *p=&patches[selected];int total=p->attack+p->decay+p->release+250;
 int x0=9,x1=x0+215*p->attack/total,x2=x1+215*p->decay/total,x3=x2+215*250/total,x4=224;
 int y=127,top=53,sy=y-74*p->sustain/127;
 graph_grid(5,48,230,83);
 line(x0,y,x1,top,ACC);line(x1,top,x2,sy,ACC);line(x2,sy,x3,sy,GREEN);line(x3,sy,x4,y,ACC);
 rect(x1-1,top-1,3,3,WHITE);rect(x2-1,sy-1,3,3,WHITE);
}
static void lfo_graph(void){
 const Patch *p=&patches[selected];graph_grid(5,48,230,83);
 int last=89;
 for(int i=0;i<112;i++){
  uint32_t ph=(uint32_t)i*38347922u;
  int32_t w=p->lfo_wave==1?sq(ph):p->lfo_wave==2?saw(ph):sine(ph);
  int y=89-(w/256)*p->vib/460;
  if(i)line(9+(i-1)*2,last,9+i*2,y,BLUE);
  last=y;
 }
}
static void scope_graph(void){
 graph_grid(5,48,230,83);
 uint8_t pos=scope_pos;int last=89;
 for(int i=0;i<96;i++){
  int j=pos+i;if(j>=96)j-=96;int y=89-(scope[j]/1024);
  if(i)line(9+(i-1)*2,last,9+i*2,y,GREEN);
  last=y;
 }
 rect(5,127,230,3,GRID);if(voice_meter)rect(5,127,voice_meter*230/NV,3,ACC);
 number(207,49,voice_meter,WHITE);
}
static void sample_graph(void){
 graph_grid(5,48,230,83);uint32_t len=sample_len;
 if(!len){text(16,79,"NO SAMPLE / USB REC",MUTED,FONT_SMALL);return;}
 uint32_t start=len*sample_start/100,end=len*sample_end/100;
 for(int i=0;i<112;i++){
  uint32_t at=(uint32_t)i*len/112,next=(uint32_t)(i+1)*len/112;int lo=0,hi=0;
  for(int j=0;j<4;j++){uint32_t k=at+(next-at)*j/4;int v=samples[k];if(v<lo)lo=v;if(v>hi)hi=v;}
  int y=89-hi/1024,h=1+(hi-lo)/1024;rect(9+i*2,y,1,h,at>=start&&at<end?ACC:MUTED);
 }
}
static void param_tile(int k){
 Param p=param(k,0);int x=4+(k%2)*118,y=136+(k/2)*41;
 rect(x,y,114,37,TILE);number(x+3,y+1,k+1,ACC);
 clipped(x+17,y+1,p.name,12,MUTED);
 if(p.label)clipped(x+4,y+17,p.label,13,WHITE);else number(x+4,y+17,p.value,WHITE);
 int w=104*(p.value-p.lo)/(p.hi-p.lo?p.hi-p.lo:1);
 rect(x+4,y+34,104,2,GRID);if(w)rect(x+4,y+34,w,2,ACC);
}
static void draw(void){
 rect(0,0,240,240,BG);
 text(4,3,"DARK",ACC,FONT_SMALL);if(page!=SEQ)text(43,3,pages[page],WHITE,FONT_SMALL);
 if(page==SEQ){static const char *names[]={"GRID","STEP","MIX","PATTERN","SONG","PROJECT"};clipped(43,3,names[bank],9,BLUE);number(121,3,bank+1,MUTED);}
 else{number(117,3,bank+1,MUTED);text(129,3,"/",MUTED,FONT_SMALL);number(141,3,banks(),MUTED);}
 rect(174,2,62,18,play?GREEN:TILE);text(181,3,play?"PLAY":"STOP",play?BG:MUTED,FONT_SMALL);
 text(4,23,"P",MUTED,FONT_SMALL);number(13,23,project_id,WHITE);text(25,23,"A",MUTED,FONT_SMALL);number(35,23,edit_pattern,WHITE);
 clipped(61,23,presets[selected].name,14,WHITE);number(205,23,bpm,ACC);
 if(page==HOME||(page==SEQ&&bank<3)){track_grid();if(page==SEQ&&bank==1){text(4,114,"STEP",MUTED,FONT_SMALL);number(45,114,step_cursor,WHITE);text(79,114,"NOTE",MUTED,FONT_SMALL);number(119,114,notes[current_track][step_cursor],WHITE);text(161,114,"VEL",MUTED,FONT_SMALL);number(194,114,velocity[current_track][step_cursor],WHITE);}else{meter(5,"L",meter_l);meter(125,"R",meter_r);}}
 else if(page==SEQ&&bank==3)pattern_grid();
 else if(page==SEQ&&bank==4)chain_grid();
 else if(page==SEQ&&bank==5)project_grid();
 else if(page==ENV)envelope_graph();
 else if(page==LFO)lfo_graph();
 else if(page==SMP)sample_graph();
 else scope_graph();
 for(int k=0;k<4;k++)param_tile(k);
 const char *hint=saved_status==1?"SAVED ALL PROJECTS":saved_status==2?"STOP TO SAVE":saved_status==3?"SAVE ERROR":message==MSG_COPIED?"COPIED":message==MSG_CLEARED?"CLEARED":message==MSG_PROJECT?"PROJECT OPEN":message==MSG_STOP?"STOP FIRST":message==MSG_QUEUED?"LAUNCH REQUESTED":message==MSG_SONG?"SONG MODE CHANGED":capture?"CAPTURE USB":page==SEQ&&bank==3?"KEYS: LAUNCH / SEL: ACTION":page==SEQ&&bank==4?"SEL: SONG ON/OFF":page==SEQ&&bank==5?"SEL: CONFIRM / SAVE: STORE":rec?"REC: FIRST 16 KEYS":page==SMP?"FX+REC: USB CAPTURE":"SELECT: PAGE / ALGO: TRACK";
 clipped(4,220,hint,29,MUTED);
 led_backlight(backlight);
 for(int i=0;i<BTN_COUNT;i++)led_button(i,(i==BTN_PLAY&&play)||(i==BTN_REC&&rec)||(i==BTN_ARP&&arp_on)||(i==BTN_ENV&&page==ENV)||(i==BTN_LFO&&page==LFO)||(i==BTN_EDIT&&page==EDIT)||(i==BTN_FX&&(page==FX||page==SMP))||(i==BTN_GLO&&page==GLO)||(i==BTN_SEQ&&page==SEQ));
 for(int i=0;i<KEY_COUNT;i++){
  int lit=key_on[i];
  if(i<STEPS){if(page==SEQ&&bank==3)lit=i==edit_pattern||i==queued_pattern||(i==active_pattern&&play);else if(page==SEQ&&bank==4)lit=i==chain_cursor||(play&&song_mode&&i==song_pos);else if(rec)lit=notes[current_track][i]!=0;}
  led_key(i,lit);
 }
}
