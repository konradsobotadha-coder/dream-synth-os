// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../../modules/pedal-effects/glassynth-core.h"
#include "presets.generated.h"
#include "llfx.h"
#define N 48000
typedef struct {GlassState left,right;} Stereo;
static int32_t a[2*N],b[2*N],c[2*N];
static float input(unsigned n,unsigned channel,float sr){
 if(n<1000||n>sr*.75f)return 0.f;
 float t=n/sr;
 return .12f*sinf(6.2831853f*110.f*t)+.06f*sinf(6.2831853f*(channel?220.f:164.81f)*t);
}
static void check_preset(const uint8_t* v,float sr){
 GlassState s={0};double power=0,dist=0;float peak=0;unsigned clipped=0;
 for(unsigned n=0;n<(unsigned)sr;n++){
  float x=input(n,0,sr),y=gs_sample(&s,x,v,sr);
  assert(isfinite(y)&&fabsf(y)<=1.f);if(n<1000)assert(y==0);
  power+=y*y;dist+=(x-y)*(x-y);if(fabsf(y)>peak)peak=fabsf(y);if(fabsf(y)>=.99999f)clipped++;
 }
 assert(power>1&&dist>1&&clipped==0);
 printf("rate %.0f: peak %.4f rms %.4f delta %.4f clips %u\n",sr,peak,sqrt(power/sr),sqrt(dist/sr),clipped);
}
static void parity(const uint8_t* v){
 Stereo s8={0},s16={0};GlassState direct[2]={0};
 for(unsigned n=0;n<N;n++)for(unsigned j=0;j<2;j++)a[2*n+j]=(int32_t)(input(n,j,48000.f)*LLFX_FS);
 memcpy(b,a,sizeof a);memcpy(c,a,sizeof a);
 for(unsigned n=0;n<N;n+=8)llfx_process(&s8,v,b+2*n,8);
 for(unsigned n=0;n<N;n+=16)llfx_process(&s16,v,c+2*n,16);
 assert(!memcmp(b,c,sizeof b));
 for(unsigned n=0;n<N;n++)for(unsigned j=0;j<2;j++){
  float y=gs_sample(&direct[j],a[2*n+j]*(1.f/LLFX_FS),v,48000.f);
  assert(b[2*n+j]==llfx_audio_sample(y*LLFX_FS));
 }
}
int main(void){
 const float rates[]={44100.f,48000.f,96000.f};
 for(unsigned p=0;p<3;p++){
   printf("%s\n",ds_preset_names[p]);
   for(unsigned k=0;k<3;k++)check_preset(ds_presets[p],rates[k]);
   parity(ds_presets[p]);
 }
 GlassState dry={0};const uint8_t dryp[9]={0,50,50,50,50,50,50,50,50};
 for(unsigned n=0;n<100;n++){float x=.003f*n;assert(fabsf(gs_sample(&dry,x,dryp,48000)-x)<1e-6f);}
 // Every public knob must influence at least one sample of the same active signal.
 for(unsigned control=0;control<GS_COUNT;control++){
  uint8_t lo[GS_COUNT],hi[GS_COUNT];memcpy(lo,ds_presets[0],GS_COUNT);memcpy(hi,lo,GS_COUNT);lo[control]=0;hi[control]=100;
  GlassState sl={0},sh={0};double d=0;
  for(unsigned n=0;n<N;n++){float x=input(n,0,48000.f);float l=gs_sample(&sl,x,lo,48000),h=gs_sample(&sh,x,hi,48000);d+=(l-h)*(l-h);}
  assert(d>1.e-6);printf("control %s delta %.6f\n",ds_names[control],sqrt(d/N));
 }
 // Live parameter edits at block boundaries, worst-valued resonance, finite and bounded.
 GlassState s={0};uint8_t v[GS_COUNT];memcpy(v,ds_presets[0],GS_COUNT);
 for(unsigned n=0;n<N;n++){if(!(n%128))v[(n/128)%GS_COUNT]=(n/128)%2?100:0;float y=gs_sample(&s,input(n,0,48000.f),v,48000.f);assert(isfinite(y)&&fabsf(y)<=1.f);}
 puts("PASS: mono/stereo core parity, DMA8/16, all controls, silence, dry unity, live changes and 44.1/48/96 kHz.");
}
