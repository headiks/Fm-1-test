/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "../src/main.c"
static uint32_t now;
uint32_t millis(void){return now;}
uint32_t keys(void){return 0;}
int key_pressed(int k){(void)k;return 0;}
int key_released(int k){(void)k;return 0;}
int button_pressed(int b){(void)b;return 0;}
int button_held(int b){(void)b;return 0;}
int32_t encoder(int e){(void)e;return 0;}
int midi_read(uint8_t *s,uint8_t *d,uint8_t *v){(void)s;(void)d;(void)v;return 0;}
int settings_load(void *p,uint32_t n){(void)p;(void)n;return -1;}
int settings_save(const void *p,uint32_t n){(void)p;(void)n;return 0;}
void rect(int a,int b,int c,int d,uint16_t e){(void)a;(void)b;(void)c;(void)d;(void)e;}
int text(int a,int b,const char *c,uint16_t d,int e){(void)a;(void)b;(void)c;(void)d;(void)e;return 0;}
void format_int(char *b,int32_t n){snprintf(b,12,"%d",n);}
int32_t sine(uint32_t p){return (int32_t)(32767*sin((double)p*6.283185307179586/4294967296.0));}
uint32_t note_inc(int n){return (uint32_t)(440*pow(2,(n-69)/12.0)*4294967296.0/44100);}
static int32_t input[512];
const int32_t *audio_in(void){return input;}
static int32_t block[512];
static long energy(void){long s=0;memset(block,0,sizeof(block));audio(block,256);for(int i=0;i<512;i++){assert(block[i]>=-32767&&block[i]<=32767);s+=abs(block[i]);}return s;}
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
}
