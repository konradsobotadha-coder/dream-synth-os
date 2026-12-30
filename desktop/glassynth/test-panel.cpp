// SPDX-License-Identifier: GPL-3.0-only
#include "PanelModel.h"
#include <cstdlib>
#define CHECK(x) do { if(!(x)) {std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::exit(1);} } while(0)
#include <cstdio>
int main() {
    panel::Model m;
    int seen[BP_COUNT]={};
    for(int p=0;p<panel::pageCount;p++){
        m.go(static_cast<panel::Page>(p),2);
        CHECK(m.pending==2&&!m.editing);
        if(!m.canEdit()){CHECK(m.parameter()==-1);m.push();CHECK(!m.editing);continue;}
        for(int row=0;row<panel::counts[p];row++){
            m.select(row);CHECK(m.parameter()>=0&&m.parameter()<BP_COUNT);
            seen[m.parameter()]++;m.push();CHECK(m.editing);m.push();CHECK(!m.editing);
        }
        auto old=m.parameter();m.select(-1);CHECK(m.parameter()==old);
        m.select(99);CHECK(m.parameter()==old);
    }
    for(int i=0;i<BP_COUNT;i++)CHECK(seen[i]==1);
    CHECK(panel::wrapPreset(-1)==BP_TOTAL_PROGRAMS-1&&panel::wrapPreset(BP_TOTAL_PROGRAMS)==0);
    puts("PASS: pedal page mapping, all parameter indices, edit modes, unavailable blocks, preset wrapping.");
}
