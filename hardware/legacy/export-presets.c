// SPDX-License-Identifier: GPL-3.0-only
// Compile against the same table as the VST3 and AU.
#include <stdio.h>
#include "../../modules/pedal-effects/bowed-params.h"
_Static_assert(BP_COUNT==33 && BP_PROGRAMS==9,"Unexpected desktop preset schema");
int main(void) {
    puts("[");
    for(unsigned p=0;p<BP_PROGRAMS;++p){
        printf("%s[",p?",":"");
        for(unsigned i=0;i<BP_COUNT;++i)printf("%s%u",i?",":"",(unsigned)bp_presets[p][i]);
        puts("]");
    }
    puts("]");
    return 0;
}
