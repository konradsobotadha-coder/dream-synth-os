#!/usr/bin/env python3
"""Exercise the actual production preset normalization with host structs."""
import pathlib, subprocess, sys, tempfile
p=pathlib.Path(sys.argv[1])/'firmware/core/m7_presets.h'
s=p.read_text();begin=s.index('static void dream_remove_retired('); end=s.index('static __attribute__((minsize)) unsigned llp_recall',begin)
h=r'''
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
enum {FX_SLOTS=16,LLP_SCENES=4};
typedef struct {uint32_t id;uint8_t params[16],count,name_char,reserved[2];} LlpInstance;
typedef struct {uint8_t used,cc,slot,control;} LlpMapping;
typedef struct {LlpMapping midi[8];LlpInstance slot[16];uint16_t enabled[4];uint8_t parallel,route_mode,extra[16][48];struct{uint16_t lo,hi;}range[8];uint8_t custom;} LlpPreset;
'''
main=r'''
int main(void){
 LlpPreset p={0};
 for(unsigned i=0;i<16;++i)p.slot[i].name_char='A'+i;
 p.slot[0].id=0x42575044;p.slot[1].id=0x4257465a;p.slot[2].id=0x42574348;p.slot[3].id=0x4257444c;p.slot[4].id=0x42575256;
 p.slot[2].params[0]=42;p.extra[2][0]=77;
 p.enabled[0]=31;p.enabled[1]=27;p.enabled[2]=16;p.enabled[3]=3;
 p.midi[0]=(LlpMapping){1,2,1,3};p.midi[1]=(LlpMapping){1,2,2,3};p.custom=3;p.range[0].hi=1;p.range[1].hi=25;
 dream_remove_retired(&p);
 assert(p.slot[0].id==0x42575044&&p.slot[1].id==0x42574348&&p.slot[2].id==0x4257444c&&p.slot[3].id==0x42575256&&!p.slot[4].id);
 assert(p.enabled[0]==15&&p.enabled[1]==13&&p.enabled[2]==8&&p.enabled[3]==1);
 assert(p.slot[1].params[0]==42&&p.extra[1][0]==77);
 assert(!p.midi[0].used&&p.midi[1].slot==1&&p.custom==2&&p.range[1].hi==25);
 for(unsigned i=0;i<16;++i)assert(p.slot[i].name_char=='A'+i);
 LlpPreset copy=p;dream_remove_retired(&p);assert(!memcmp(&copy,&p,sizeof p));
 p.parallel=1;p.slot[1].id=0x4257465a;p.enabled[0]=15;dream_remove_retired(&p);
 assert(p.slot[2].id==0x4257444c&&!p.slot[1].id&&p.enabled[0]==13);
 puts("PASS: retired module removed; names, other packed data, masks, MIDI mappings, idempotency and parallel positions preserved");
}
'''
with tempfile.TemporaryDirectory() as td:
 path=pathlib.Path(td)/'test.c';path.write_text(h+s[begin:end]+main);bin=path.with_suffix('')
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',str(path),'-o',str(bin)],check=True);subprocess.run([str(bin)],check=True)
