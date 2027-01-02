#include "../blackbox/native/firmware/core/dream_footswitch.h"
#include <assert.h>
#include <stdio.h>
#define EVENT(f,r,t) dream_footswitch(&g,f,r,t,350,1)
int main(void){
 DreamFootswitch g={0};
 for(unsigned k=1;k<=2;++k)for(unsigned dur=20;dur<=2020;dur+=500){
  assert(EVENT(k,k,100)==DF_CONSUMED);
  assert(EVENT(k,k,100+dur)==DF_CONSUMED);
  assert(EVENT(k,0,101+dur)==DF_CONSUMED);
  assert(EVENT(0,0,102+dur)==(k==1?DF_PREV:DF_NEXT));
  assert(EVENT(0,0,103+dur)==DF_NONE);
 }
 for(unsigned k=1;k<=2;++k){
  assert(EVENT(k,k,0)==DF_CONSUMED);
  assert(EVENT(3,3,200)==DF_CONSUMED);
  assert(EVENT(3,3,549)==DF_CONSUMED);
  assert(EVENT(3,3,550)==DF_TUNER);
  assert(EVENT(3,3,9000)==DF_CONSUMED);
  assert(EVENT(k,k,9001)==DF_CONSUMED);
  assert(EVENT(0,0,9002)==DF_CONSUMED);
  assert(EVENT(0,0,9003)==DF_NONE);
 }
 assert(EVENT(3,3,0)==DF_CONSUMED);
 assert(EVENT(1,1,349)==DF_CONSUMED);
 assert(EVENT(0,0,350)==DF_CONSUMED);
 assert(EVENT(0,0,351)==DF_NONE);
 assert(dream_footswitch(&g,1,1,0,350,0)==DF_CONSUMED);
 assert(EVENT(1,1,1000)==DF_CONSUMED);
 assert(EVENT(0,0,1001)==DF_CONSUMED);
 assert(EVENT(0,0,1002)==DF_NONE);
 puts("PASS: left/right short and long, exactly one step; both orders, hold/release, early release and blocked chord");
}
