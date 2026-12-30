#!/usr/bin/env python3
"""Exercise the actual production strike/restart functions with deterministic driver stubs."""
import subprocess, sys, tempfile
from pathlib import Path
src=Path(sys.argv[1])/'firmware'
ad=(src/'core/adaptive_dma.h').read_text()
audio=(src/'hardware/audio.h').read_text()
def section(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
strike=section(ad,'void adaptive_strike(','static __attribute__((noinline)) void adaptive_observe')
resume=section(audio,'static int store_resume_audio(int mode)\n{','// The stream watchdog')
recover=section(audio,'static void store_recover_audio(void)','#if COMPUTE_M7\nstatic __attribute__((noinline,minsize)) int park_audio')
harness=r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#define COMPUTE_M7 1
#define DMA48_128 3
#define FM1_TICKS_PER_US 1u
enum { DMA_BUDGET_PENDING=1,DMA_FAULT_PENDING=2,OPEN_RESUME=2,RESUME_ROUNDS=3 };
static unsigned strikes,clean_blocks,adaptive_pending;
static int active_mode=0,fixed_mode=-1,parked_mode=-1,resume_mode=-1;
static unsigned resume_rounds,resume_pressure,resume_failed_at,store_audio_restarted,opens,now,fail;
static struct {unsigned clean[4],faults,budget;} rec,*observing=&rec;
static struct {int owner,failed;} nam_lane;
static void nam_fail(const char *msg){(void)msg;}
static uint32_t fm1_ticks(void){return now;}
static int start_banks(unsigned id,unsigned policy,unsigned *fault_base){
  (void)policy;(void)fault_base;++opens;parked_mode=-1;active_mode=fail?-1:(int)id;return !fail;
}
'''
main=r'''
int main(void){
  for(int i=0;i<3;i++)adaptive_strike(0,1,91,100);
  assert(adaptive_pending==1);adaptive_pending=0;
  adaptive_strike(0,1,92,100);assert(!adaptive_pending);
  adaptive_strike(1,1,101,100);assert(adaptive_pending==2);
  adaptive_pending=0;adaptive_strike(1,1,101,100);assert(!adaptive_pending);
  strikes=0;for(int i=0;i<3;i++)adaptive_strike(1,1,101,100);
  assert(adaptive_pending==2);
  assert(store_resume_audio(0)&&opens==0);
  assert(!store_resume_audio(1)&&opens==0);
  active_mode=-1;parked_mode=0;assert(store_resume_audio(0)&&opens==1);
  active_mode=-1;fail=1;assert(!store_resume_audio(0)&&resume_rounds==1&&resume_mode==0);
  now=249999;store_recover_audio();assert(opens==2);
  now=250000;store_recover_audio();assert(opens==3&&resume_rounds==2);
  now=749999;store_recover_audio();assert(opens==3);
  now=750000;fail=0;store_recover_audio();assert(opens==4&&active_mode==0&&resume_mode==-1);
  active_mode=-1;fail=1;store_resume_audio(0);now+=250000;store_recover_audio();now+=500000;store_recover_audio();
  assert(active_mode<0&&resume_rounds==3);
  unsigned before=opens;now+=2000000;store_recover_audio();assert(opens==before);
  puts("PASS: fault escalation once per burst, idempotent restart, parked resume, bounded retries and retry exhaustion");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'test.c';p.write_text(harness+strike+resume+recover+main)
    binary=Path(d)/'test';subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',str(p),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
