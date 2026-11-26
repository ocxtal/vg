#ifndef VG_BENCH_PROBE_HPP_INCLUDED
#define VG_BENCH_PROBE_HPP_INCLUDED

/**
 * \file bench_probe.hpp
 * Per-thread timers and counters for the GSSW/dozeu benchmark. Compiled in only with
 * -DVG_BENCH_PROBE. Totals are written at exit when VG_PROBE is set (a path, or - for stderr).
 */

#include <cstdint>

#ifdef VG_BENCH_PROBE
#include <x86intrin.h>
#include <omp.h>
#endif

namespace vg {
namespace probe {

enum Id : int {
    MAP_ALIGN_MULTI,
    MAP_ALIGN_PAIRED,
    MAP_PAIR_CONSISTENT,
    MAP_PAIR_RESCUE,
    MAP_ALIGN_TO_GRAPH,
    GSSW_ALIGN,
    GSSW_GRAPH,
    GSSW_FILL,
    GSSW_TRACE,
    DZ_ALIGN,
    DZ_PACK,
    DZ_FILL,
    DZ_SCAN,
    DZ_TRACE,
    DZ_ORDER,
    NUM_IDS
};

enum Counter : int {
    GSSW_CELLS,         // GSSW fills every cell: query length * total node length
    GSSW_NODES,
    DZ_FILL_BASES,
    DZ_QUERY_BASES,
    DZ_CELL_VECTORS,    // 8 cells each
    DZ_RLEN_1,          // dz_extend/dz_scan calls by node length
    DZ_RLEN_2_4,
    DZ_RLEN_5_8,
    DZ_RLEN_9_16,
    DZ_RLEN_17_32,
    DZ_RLEN_33_UP,
    GSSW_ALIGN_QUERY_BASES,
    DZ_ALIGN_QUERY_BASES,
    NUM_COUNTERS
};

#ifdef VG_BENCH_PROBE

constexpr int MAX_THREADS = 1024;

struct alignas(64) Slot {
    uint64_t ticks[NUM_IDS];
    uint64_t calls[NUM_IDS];
    uint64_t counters[NUM_COUNTERS];
};

extern Slot slots[MAX_THREADS];

inline Slot& slot() {
    return slots[omp_get_thread_num() & (MAX_THREADS - 1)];
}

inline void add(Counter c, uint64_t v) {
    slot().counters[c] += v;
}

inline void add_rlen(int32_t rlen) {
    uint32_t n = rlen < 0 ? -rlen : rlen;
    add(DZ_FILL_BASES, n);
    add(n <= 1 ? DZ_RLEN_1 : n <= 4 ? DZ_RLEN_2_4 : n <= 8 ? DZ_RLEN_5_8 : n <= 16 ? DZ_RLEN_9_16 : n <= 32 ? DZ_RLEN_17_32 : DZ_RLEN_33_UP, 1);
}

struct Scope {
    Id id;
    uint64_t t0;
    explicit Scope(Id i) : id(i), t0(__rdtsc()) {}
    ~Scope() {
        Slot& s = slot();
        s.ticks[id] += __rdtsc() - t0;
        s.calls[id]++;
    }
};

#else

inline void add(Counter, uint64_t) {}
inline void add_rlen(int32_t) {}

struct Scope {
    explicit Scope(Id) {}
};

#endif

}
}

#endif
