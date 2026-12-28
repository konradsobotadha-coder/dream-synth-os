// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../../modules/pedal-effects/bowed-params.h"

namespace panel {
enum Page { Home, FX, AMP, MOD, DLY, REV, CAB, FILTER };
constexpr int pageCount=8;
constexpr const char* keys[]={"HOME","FX","AMP","MOD","DLY","REV","CAB","FILTER"};
constexpr const char* subtitles[]={"Live","Synth","Envelope","Chorus","Delay","Reverb","Output","Color"};
constexpr const char* titles[]={"LIVE","SYNTH","ENVELOPE","CHORUS","DELAY","REVERB","OUTPUT","FILTER"};
constexpr const char* parameterLabels[]={"MIX","TEXTURE","OVERTONE","TONE","SWEEP","ATTACK","RELEASE","LEVEL","RESONANCE","ON","MIX","RATE","DEPTH","ON","MIX","DECAY","DAMP","MODE","ON","MIX","TIME","FEEDBACK","SENSITIVITY","VELVET","BALANCE","LEGATO","SUSTAIN"};
constexpr int counts[]={0,4,4,4,4,4,4,3};
constexpr int rows[8][4]={{-1,-1,-1,-1},{BP_MODE,GS_DRIVE,GS_OCTAVE,BP_BALANCE},{GS_ATTACK,GS_RELEASE,BP_SUSTAIN,BP_LEGATO},{BP_CH_ON,BP_CH_MIX,BP_CH_RATE,BP_CH_DEPTH},{BP_DL_ON,BP_DL_MIX,BP_DL_TIME,BP_DL_FEEDBACK},{BP_RV_ON,BP_RV_MIX,BP_RV_DECAY,BP_RV_DAMP},{GS_MIX,GS_LEVEL,BP_SENS,BP_VELVET},{GS_TONE,GS_SWEEP,GS_RESONANCE,-1}};
constexpr int wrapPreset(int index) { return ((index%BP_PROGRAMS)+BP_PROGRAMS)%BP_PROGRAMS; }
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
