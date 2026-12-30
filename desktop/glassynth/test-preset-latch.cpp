// SPDX-License-Identifier: GPL-3.0-only
#include "PresetLatch.h"
#include <iostream>
int main(){
    using Latch=PresetLatch<4>;Latch latch;Latch::Snapshot a{1,2,3,4},b{5,6,7,8};
    latch.reset(a);
    {Latch::Write w(latch);if(latch.capture([&](auto n){return b[n];})!=a)return 1;}
    if(latch.capture([&](auto n){return b[n];})!=b)return 2;
    // A complete concurrent write starts and finishes mid-capture.
    auto mixed=latch.capture([&](auto n){if(n==1){Latch::Write w(latch);}return a[n];});
    if(mixed!=b)return 3;
    if(latch.capture([&](auto n){return a[n];})!=a)return 4;
    std::cout<<"PASS: coherent nonblocking bulk preset snapshot and rollback\n";
}
