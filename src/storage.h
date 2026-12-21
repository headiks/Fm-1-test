/* SPDX-License-Identifier: GPL-3.0-only */
/* Byte stream: bounded RLE per 64 values; no heap, no lossy quantization.
 * Fixed-size settings image so FOMA can validate length. Never write on overflow. */
static unsigned cursor;
static int codec_error;
static void put(uint8_t v){
 if(cursor>=sizeof(snapshot.data)){codec_error=1;return;}
 snapshot.data[cursor++]=v;
}
static uint8_t get(void){
 if(cursor>=snapshot.used){codec_error=1;return 0;}
 return snapshot.data[cursor++];
}
static void encode_row(const uint8_t *a){
 for(int i=0;i<STEPS;){
  int n=1;while(i+n<STEPS&&a[i+n]==a[i])n++;
  if(n>=3){put(128+n-1);put(a[i]);i+=n;}
  else{
   int from=i;i+=n;
   while(i<STEPS){int r=1;while(i+r<STEPS&&a[i+r]==a[i])r++;if(r>=3)break;i+=r;}
   put(i-from-1);for(int j=from;j<i;j++)put(a[j]);
  }
 }
}
static void decode_row(uint8_t *a,int apply){
 for(int i=0;i<STEPS&&!codec_error;){
  int code=get(),n=(code&127)+1;if(n>STEPS-i){codec_error=1;return;}
  if(code&128){uint8_t v=get();for(int j=0;j<n;j++)if(apply)a[i+j]=v;}
  else for(int j=0;j<n;j++){uint8_t v=get();if(apply)a[i+j]=v;}
  i+=n;
 }
}
static int encode_projects_version(int v6){
 cursor=0;codec_error=0;
 for(int q=0;q<PROJECTS;q++){
  const Project *p=&projects[q];
  put(p->chain_len);put(p->song);put(p->saved_pattern);put(p->swing);put(p->tempo&255);put(p->tempo>>8);
  for(int i=0;i<CHAIN_MAX;i++){put(p->chain[i]);put(p->repeats[i]);}
  for(int n=0;n<PATTERNS;n++){
   const Pattern *a=&p->pat[n];put(a->length);
   for(int t=0;t<TRACKS;t++){
    const Track *r=&a->tr[t];put(r->length);put(r->gate);put(r->chance);put(r->level);put(r->mute);put(a->sound[t]);
    encode_row(a->note[t]);encode_row(a->vel[t]);
   }
   if(v6)encode_row(a->drum_hi);
  }
 }
 return codec_error?-1:(int)cursor;
}
static int encode_projects(void){return encode_projects_version(1);}
static int decode_projects(int apply,int v6){
 cursor=0;codec_error=0;
 for(int q=0;q<PROJECTS&&!codec_error;q++){
  Project *p=&projects[q];uint8_t len=get(),song=get(),saved=get(),sw=get(),lo=get(),hi=get();
  if(apply){p->chain_len=len;p->song=song;p->saved_pattern=saved;p->swing=sw;p->tempo=lo|((uint16_t)hi<<8);}
  for(int i=0;i<CHAIN_MAX;i++){uint8_t c=get(),r=get();if(apply){p->chain[i]=c;p->repeats[i]=r;}}
  for(int n=0;n<PATTERNS&&!codec_error;n++){
   Pattern *a=&p->pat[n];uint8_t l=get();if(apply)a->length=l;
   for(int t=0;t<TRACKS;t++){
    uint8_t tl=get(),g=get(),ch=get(),lv=get(),m=get(),s=get();
    if(apply){a->tr[t]=(Track){tl,g,ch,lv,m};a->sound[t]=s;}
    decode_row(a->note[t],apply);decode_row(a->vel[t],apply);
   }
   if(v6)decode_row(a->drum_hi,apply);else if(apply)for(int i=0;i<STEPS;i++)a->drum_hi[i]=0;
  }
 }
 return !codec_error&&cursor==snapshot.used;
}
