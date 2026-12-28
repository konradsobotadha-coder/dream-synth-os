// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
/* RGB565 equivalents of the desktop's LCD, ink, dim track and amber. */
enum { DREAM_LCD=0xbe31, DREAM_INK=0x31e5, DREAM_TRACK=0x9d6f, DREAM_AMBER=0xdd2b };
/* PCM24 magnitudes; a sampled peak, not a calibrated true-peak meter. */
static inline unsigned dream_magnitude(int32_t sample) {
    return sample<0 ? (unsigned)(-(int64_t)sample) : (unsigned)sample;
}
static inline unsigned dream_meter_segments(unsigned peak) {
    /* Thresholds for 16 equal 3.75 dB intervals from -60 dBFS. */
    static const unsigned threshold[]={8389,12918,19892,30636,47173,72635,111874,172314,
        265271,408486,629148,968986,1492355,2298355,3539630,5451524};
    unsigned n=0;
    while(n<16 && peak>=threshold[n])++n;
    return n;
}
static inline unsigned dream_meter_decay(unsigned previous,unsigned peak) {
    unsigned held=previous-(previous>>2)-(previous!=0);
    return peak>held ? peak:held;
}
