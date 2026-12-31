// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <cstddef>

// A host can process audio during a bulk preset restore. Keep the last complete
// snapshot until every bulk writer has finished, without locks or spinning.
template<std::size_t N> class PresetLatch {
public:
    using Snapshot=std::array<uint8_t,N>;
    static_assert(std::atomic<uint32_t>::is_always_lock_free,"Preset atomics must be lock-free");
    class Write {
    public:
        explicit Write(PresetLatch& owner):l(owner){l.writers.fetch_add(1,std::memory_order_acq_rel);l.revision.fetch_add(1,std::memory_order_acq_rel);}
        ~Write(){l.revision.fetch_add(1,std::memory_order_release);l.writers.fetch_sub(1,std::memory_order_release);}
        Write(const Write&)=delete;Write& operator=(const Write&)=delete;
    private:PresetLatch& l;
    };
    void reset(const Snapshot& values){current=values;}
    template<class Read> const Snapshot& capture(Read&& read){
        if(writers.load(std::memory_order_acquire))return current;
        auto before=revision.load(std::memory_order_acquire);
        Snapshot next{};for(std::size_t i=0;i<N;++i)next[i]=read(i);
        if(!writers.load(std::memory_order_acquire)&&before==revision.load(std::memory_order_acquire))current=next;
        return current;
    }
private:
    std::atomic<uint32_t> writers{0},revision{0};
    Snapshot current{}; // audio thread only; prepareToPlay is called while stopped
};
