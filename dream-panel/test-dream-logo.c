// SPDX-License-Identifier: GPL-3.0-only
#include "dream_logo.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    unsigned n[2]={0,0};
    for(unsigned w=0;w<2;++w)for(unsigned y=0;y<8;++y)for(unsigned x=0;x<29;++x)n[w]+=dream_logo_word_pixel(w,x,y);
    assert(n[0]>50 && n[1]>50);
    for(unsigned x=0;x<5;++x)for(unsigned y=0;y<8;++y)assert(!dream_logo_pixel(5,x,y));
    assert(!dream_logo_word_pixel(2,0,0)&&!dream_logo_word_pixel(1,29,0)&&!dream_logo_pixel(11,0,0));
    assert(DREAM_LOGO_FULL_W*3<=240 && DREAM_LOGO_WORD_W*5<=240);
    puts("PASS shared Dream Synth pixel logo, bounds and word widths");
}
