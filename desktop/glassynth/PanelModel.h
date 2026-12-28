// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../../modules/pedal-effects/glassynth-core.h"

namespace panel {
enum Page { Home, FX, AMP, MOD, DLY, REV, CAB };
constexpr int pageCount=7;
constexpr const char* keys[]={"HOME","FX","AMP","MOD","DLY","REV","CAB"};
constexpr const char* subtitles[]={"Live","Synth","Envelope","Chorus","Delay","Reverb","Output"};
constexpr const char* titles[]={"LIVE","SYNTH","ENVELOPE","CHORUS","DELAY","REVERB","OUTPUT"};
constexpr const char* parameterLabels[]={"MIX","DRIVE","OCTAVE","TONE","SWEEP","ATTACK","RELEASE","LEVEL","RESONANCE"};
constexpr int counts[]={0,4,3,0,0,0,2};
constexpr int rows[7][4]={{-1,-1,-1,-1},{GS_DRIVE,GS_OCTAVE,GS_TONE,GS_RESONANCE},{GS_SWEEP,GS_ATTACK,GS_RELEASE,-1},{-1,-1,-1,-1},{-1,-1,-1,-1},{-1,-1,-1,-1},{GS_MIX,GS_LEVEL,-1,-1}};
constexpr int wrapPreset(int index) { return ((index%3)+3)%3; }
struct Model {
    Page page=Home;
    int cursor=0, pending=0;
    bool editing=false;
    void go(Page p,int active) { page=p;cursor=0;pending=wrapPreset(active);editing=false; }
    int parameter() const { return counts[page] ? rows[page][cursor] : -1; }
    void select(int row) { if(row>=0 && row<counts[page]) {cursor=row;editing=false;} }
    bool canEdit() const {return counts[page]>0;}
    void push(){if(canEdit())editing=!editing;}
};
}
